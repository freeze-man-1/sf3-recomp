// sf3 - the battle UI, native (retail build): 820E5610..820E9F00.
// The battle UI object (battle+84) and its panels, the victory rank board, the per-unit billboards and
// the projected layer of numbers and sprites, and the target marker.
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

constexpr uint32_t kBattle = 0x825E1FC4;          // the battle object; +84 the battle UI
constexpr uint32_t kBattleFlowNode = 0x825E2074;  // the battle flow's current node
constexpr uint32_t kTextures = 0x825E89E0;        // texture manager: vtable +40 load by name, +44 release
constexpr uint32_t kHeap = 0x825C8DB0;            // [+0] alloc(size, 0, file, line), [+4] free(block)
constexpr uint32_t kStrAgstl = 0x820019B8;        // ".\Utility\AGSTL.h"

constexpr uint32_t kTextureLoad = 0x40;
constexpr uint32_t kTextureRelease = 0x44;
constexpr uint32_t kLayoutFindNode = 0x14;  // UI layout vtable slot: the child node named r4

uint32_t HeapAlloc(Env g, uint32_t size, uint32_t file, uint32_t line) {
  return g.Pointer(g.L32(kHeap), size, 0u, file, line);
}
void HeapFree(Env g, uint32_t block) { g.Pointer(g.L32(kHeap + 4), block); }

// Releases the texture at field (when set) through the texture manager and clears the field.
void ReleaseTexture(Env g, uint32_t field) {
  const uint32_t texture = g.L32(field);
  if (!texture) return;
  g.Virtual(g.L32(kTextures), kTextureRelease, texture);
  g.S32(field, 0);
}

// --- Billboard slot arrays (UI+24D0): +8 the 0x1B0-byte slots, +10 their count ---

constexpr uint32_t kSlotSize = 0x1B0;
constexpr uint32_t kSlotBaseVtable = 0x82002220;

}  // namespace

// Destroys every slot (its members at +48, then the base vtable 82002220) and frees the array.
void Native_BillboardSlotArray_Clear(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  if (!g.L32(self + 8)) return;
  for (int32_t i = 0; i < g.LS32(self + 0x10); ++i) {
    const uint32_t slot = g.L32(self + 8) + uint32_t(i) * kSlotSize;
    g.Call(fn::BillboardLayer_dtorMembers, slot + 0x48);
    g.S32(slot, kSlotBaseVtable);
  }
  HeapFree(g, g.L32(self + 8));
  g.S32(self + 8, 0);
  g.S32(self + 0x10, 0);
}

// (array, n): clears it, allocates n slots and constructs each; the count at +10.
void Native_BillboardSlotArray_Resize(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t n = g.ctx.r4.s32;
  Frame frame(g, 0x80);
  g.Call(fn::BillboardSlotArray_Clear, self);
  if (n != 0) {
    g.S32(self + 8, HeapAlloc(g, uint32_t(n) * kSlotSize, kStrAgstl, 0xF));
    for (int32_t i = 0; i < n; ++i) {
      const uint32_t slot = g.L32(self + 8) + uint32_t(i) * kSlotSize;
      if (slot) g.Call(fn::BillboardSlot_ctor, slot);
    }
  }
  g.S32(self + 0x10, uint32_t(n));
}

// (manager, n): n slots, +C = the count, and the pointer list at +14 sized for n and filled with them.
void Native_BillboardManager_Setup(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t n = g.ctx.r4.s32;
  Frame frame(g, 0x80);
  const uint32_t list = self + 0x14;
  g.Call(fn::BillboardSlotArray_Resize, self, n);
  g.S32(self + 0xC, g.L32(self + 0x10));
  g.Call(fn::f_82175A10, list, n);  // reserve
  g.Call(fn::ObjectPool_Reset, list);
  const uint32_t item = frame.At(0x50);
  for (int32_t i = 0; i < n; ++i) {
    g.S32(item, g.L32(self + 8) + uint32_t(i) * kSlotSize);
    g.Call(fn::f_822005B8, list, item);  // append
  }
}

// --- BattlePanels (battle UI +7C, vtable 82002250): the HUD panels, the wheel and the menus ---

namespace {

constexpr uint32_t kPanelsVtable = 0x82002250;
constexpr uint32_t kUnitList = 0x18;       // the units' HP faces (0_UH%02d)
constexpr uint32_t kTurnPanel = 0x1F0;     // Mbar_arrow, num_turn
constexpr uint32_t kStatusPanel = 0x288;   // the AP bar, num_level
constexpr uint32_t kTargetPanel = 0x5A8;   // Group4
constexpr uint32_t kCounterPanel = 0x6F0;  // Group5
constexpr uint32_t kDragonPanel = 0x880;   // Group1
constexpr uint32_t kWheel = 0x19F8;        // the command wheel
constexpr uint32_t kGuide = 0x1ACC;        // Group6, 0_DUMMY7
constexpr uint32_t kSkillMenu = 0x1AE0;
constexpr uint32_t kSkillBanner = 0x1ECC;
constexpr uint32_t kAbilityMenu = 0x1EDC;

}  // namespace

// Base 821DDD10(0), the vtable, every panel's constructor, then their first settings: the turn bar's
// maximum 150, the status panel's 7 AP per bar, the skill menu's info cleared.
void Native_BattlePanels_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xB0);
  g.Call(fn::f_821DDD10, self, 0u);
  g.S32(self, kPanelsVtable);
  g.Call(fn::UHBoard_ctor, self + kUnitList);
  g.Call(fn::TurnPanel_ctor, self + kTurnPanel);
  g.Call(fn::StatusPanel_ctor, self + kStatusPanel);
  g.Call(fn::TargetPanel_ctor, self + kTargetPanel);
  g.Call(fn::CounterPanel_ctor, self + kCounterPanel);
  g.Call(fn::DragonPanel_ctor, self + kDragonPanel);
  g.Call(fn::CommandWheel_Reset, self + kWheel);
  g.Call(fn::EmptyFunction, self + kGuide);
  g.Call(fn::SkillMenu_ctor, self + kSkillMenu);
  g.Call(fn::f_82530EC0, self + kSkillBanner);
  g.Call(fn::AbilityMenu_ctor, self + kAbilityMenu);
  g.Call(fn::EmptyFunction, self + kUnitList);
  g.Call(fn::TurnPanel_SetMaxTurns, self + kTurnPanel, 0x96u);
  g.Call(fn::StatusPanel_SetApPerBar, self + kStatusPanel, 7u);
  g.Call(fn::EmptyFunction, self + kTargetPanel);
  g.Call(fn::EmptyFunction, self + kDragonPanel);
  g.Call(fn::EmptyFunction, self + kWheel);
  g.Call(fn::EmptyFunction, self + kGuide);
  g.Call(fn::SkillMenu_ClearInfo, self + kSkillMenu);
  g.Call(fn::EmptyFunction, self + kSkillBanner);
  g.Call(fn::EmptyFunction, self + kAbilityMenu);
  g.Ret(self);
}

// The flow node's draw (vtable +14) while a battle runs, then by the mode at +4: 0 the wheel screen,
// 1 the skill menu, 2 the ability menu, 3 the dragon and counter panels, 5 the HUD and the guide.
void Native_BattlePanels_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  if (g.L32(kBattle)) g.Virtual(g.L32(kBattleFlowNode), 0x14);
  switch (g.L32(self + 4)) {
    case 0:
      g.Call(fn::DragonPanel_Draw, self + kDragonPanel);
      g.Call(fn::BattlePanels_DrawHud, self);
      g.Call(fn::Group6Label_Draw, self + kGuide);
      g.Call(fn::CommandWheel_Draw, self + kWheel);
      break;
    case 1:
      g.Call(fn::DragonPanel_Draw, self + kDragonPanel);
      g.Call(fn::BattlePanels_DrawHud, self);
      g.Call(fn::SkillMenu_Draw, self + kSkillMenu);
      break;
    case 2:
      g.Call(fn::DragonPanel_Draw, self + kDragonPanel);
      g.Call(fn::BattlePanels_DrawHud, self);
      g.Call(fn::AbilityMenu_Draw, self + kAbilityMenu);
      break;
    case 3:
      g.Call(fn::DragonPanel_Draw, self + kDragonPanel);
      g.Call(fn::CounterPanel_Draw, self + kCounterPanel);
      break;
    case 5:
      g.Call(fn::BattlePanels_DrawHud, self);
      g.Call(fn::Group6Label_Draw, self + kGuide);
      break;
    default:
      break;
  }
}

// --- The rank board (battle UI +275C): the victory screen's rank and results ---

namespace {

constexpr uint32_t kRankFrameTexture = 0x44;  // four textures +44..+50
constexpr uint32_t kRankNodeTextures = 0x54;  // five textures +54..+64 for the 0_DUMMY nodes
constexpr uint32_t kRankBoardLayout = 0xEC;
constexpr uint32_t kRankResultLayout = 0xF0;
constexpr uint32_t kRankTitleLayout = 0xF4;

}  // namespace

// Releases the four textures at +44..+50 and the five at +54..+64.
void Native_RankBoard_FreeTextures(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  for (uint32_t i = 0; i < 4; ++i) ReleaseTexture(g, self + kRankFrameTexture + i * 4);
  for (uint32_t i = 0; i < 5; ++i) ReleaseTexture(g, self + kRankNodeTextures + i * 4);
}

// State +0/+4/+8/+C = 0 and +14 = 0.0; the five textures +54..+64 go on the title layout's nodes
// 0_DUMMY1, 0_DUMMY11, 0_DUMMY111, 0_DUMMY1111 and 0_DUMMY (an image description built on the stack);
// +10 = 8217BB80 of the current screen object.
void Native_RankBoard_Reset(Env g) {
  static constexpr uint32_t kNodeNames[5] = {
      0x8200229C,  // "0_DUMMY1"
      0x82002290,  // "0_DUMMY11"
      0x82002284,  // "0_DUMMY111"
      0x82002278,  // "0_DUMMY1111"
      0x82002270,  // "0_DUMMY"
  };
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x4B0);
  const uint32_t image = frame.At(0x50);
  g.SF(self + 0x14, 0.0f);
  g.S32(self + 0xC, 0);
  g.S32(self + 0, 0);
  g.S32(self + 4, 0);
  g.S32(self + 8, 0);
  g.Call(fn::f_821FDF08, image);
  for (uint32_t i = 0; i < 5; ++i) {
    g.Call(fn::f_821FDE20, image, g.L32(self + kRankNodeTextures + i * 4));
    const uint32_t layout = g.L32(self + kRankTitleLayout);
    const uint32_t node = g.Virtual(layout, kLayoutFindNode, kNodeNames[i]);
    g.Call(fn::f_821FE270, node, image);
  }
  const uint32_t screen = g.Call(fn::f_8217ADF0);
  g.S32(self + 0x10, g.Call(fn::f_8217BB80, screen));
  g.Call(fn::f_821FDB18, image);
}

// (board, item count, item list, value a, value b): keeps the four arguments (+D4, +C8, +CC, +D0), the
// battle's rank (Battle_Rank, 0..4) at +A0 and its letter's ICON\RANK\rank_<dcbas> texture at +48 on the
// 0_DUMMY41 or (rank 3) 0_DUMMY51 node, shown with the 0_DUMMY6/61 images; ranks 3 and 4 also get
// rank_la / rank_ls at +4C on the second node, made visible (+25C). The battle results ([battle+C]+8E0)
// go to +68..+80; the counted values +84..+9C and +D8..+E0 start at 0.
void Native_RankBoard_Open(Env g) {
  static constexpr char kRankLetters[5] = {'d', 'c', 'b', 'a', 's'};
  constexpr uint32_t kNodeVisible = 0x25C;
  const uint32_t self = g.ctx.r3.u32;
  const uint32_t item_count = g.ctx.r4.u32, items = g.ctx.r5.u32, value_a = g.ctx.r6.u32, value_b = g.ctx.r7.u32;
  Frame frame(g, 0x4E0);
  const uint32_t image = frame.At(0x60);
  g.S32(self + 0xC8, items);
  g.S32(self + 0xD4, item_count);
  g.S32(self + 0xCC, value_a);
  g.S32(self + 0xD0, value_b);
  g.Call(fn::f_821FDF08, image);
  const uint32_t battle_state = g.L32(g.L32(kBattle) + 0xC);
  g.S32(self + 0xA0, g.Call(fn::Battle_Rank, battle_state));

  const auto find = [&](uint32_t name) { return g.Virtual(g.L32(self + kRankBoardLayout), kLayoutFindNode, name); };
  g.Call(fn::f_821FDE20, image, g.L32(self + 0x50));
  g.Call(fn::f_821FE270, find(0x8200230C), image);  // "0_DUMMY6"
  g.Call(fn::f_821FE270, find(0x82002300), image);  // "0_DUMMY61"

  const int32_t rank = g.LS32(self + 0xA0);
  g.S32(self + 0xE4, 0);
  g.S32(self + 0xE8, 0);
  if (rank == 3) {
    g.S32(self + 0x100, find(0x820022F4));  // "0_DUMMY5"
    g.S32(self + 0x104, find(0x820022E8));  // "0_DUMMY51"
  } else {
    g.S32(self + 0x100, find(0x820022DC));  // "0_DUMMY4"
    g.S32(self + 0x104, find(0x820022D0));  // "0_DUMMY41"
  }

  const uint32_t textures = g.L32(kTextures);
  const uint32_t path = g.Call(fn::Icon_FormatRankPath, g.L32(g.Call(fn::GlobalManager_Get) + 0x114),
                               uint32_t(uint8_t(kRankLetters[g.LS32(self + 0xA0)])));
  g.S32(self + 0x48, g.Virtual(textures, kTextureLoad, path, 0u));
  g.Call(fn::f_821FDE20, image, g.L32(self + 0x48));
  g.Call(fn::f_821FE270, g.L32(self + 0x100), image);
  g.S32(g.L32(self + 0x100) + kNodeVisible, 0);
  g.S32(g.L32(self + 0x104) + kNodeVisible, 0);

  const int32_t rank_now = g.LS32(self + 0xA0);
  if (rank_now == 3 || rank_now == 4) {
    const uint32_t name = rank_now == 3 ? 0x820022A8u   // "ICON\RANK\rank_la"
                                        : 0x820022BCu;  // "ICON\RANK\rank_ls"
    g.S32(self + 0x4C, g.Virtual(g.L32(kTextures), kTextureLoad, name, 0u));
    g.Call(fn::f_821FDE20, image, g.L32(self + 0x4C));
    g.Call(fn::f_821FE270, g.L32(self + 0x104), image);
    g.S32(g.L32(self + 0x104) + kNodeVisible, 1);
  }

  g.S32(self + 0xF8, g.L32(g.L32(self + kRankBoardLayout) + 0x770));
  const auto results = [&] { return g.L32(battle_state + 0x8E0); };
  g.S32(self + 0x68, uint32_t(g.LS16(results() + 0x92)));
  {
    const uint32_t r = results();
    g.S32(self + 0x6C, uint32_t(g.LS16(r + 0x9C) + g.LS16(r + 0x9A)));
  }
  g.S32(self + 0x70, g.L32(results() + 0xB4));
  g.S32(self + 0x74, g.L32(results() + 0xAC));
  g.S32(self + 0x78, g.L32(results() + 0xB0));
  g.S32(self + 0x7C, uint32_t(g.LS16(results() + 0x9E)));
  g.S32(self + 0x80, g.L32(results() + 0xA8));
  for (uint32_t off : {0x9Cu, 0x98u, 0x94u, 0x90u, 0x8Cu, 0x88u, 0x84u, 0xE0u, 0xDCu, 0xD8u}) g.S32(self + off, 0);
  g.Call(fn::f_821FDB18, image);
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
