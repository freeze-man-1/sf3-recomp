// sf3 - the battle UI, native (retail build): 820E5610..820E9F00.
// The battle UI object (battle+84) and its panels, the victory rank board, the per-unit billboards and
// the projected layer of numbers and sprites, and the target marker.
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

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

namespace {

constexpr uint32_t kFormatInt = 0x82001838;  // L"%d"
constexpr uint32_t kWhite = 0xFFFFFFFF, kBlack = 0xFF000000;
constexpr uint32_t kNodeX = 0x1C, kNodeY = 0x20, kNodeWidth = 0x44, kNodeHeight = 0x48;

uint32_t FindNode(Env g, uint32_t layout, uint32_t name) { return g.Virtual(layout, kLayoutFindNode, name); }
uint32_t LoadTexture(Env g, uint32_t path) { return g.Virtual(g.L32(kTextures), kTextureLoad, path, 0u); }
void PlayCue(Env g, uint32_t cue) { g.Call(fn::Sf3Audio_PlayCue, g.L32(kSounds), cue, 0u, 0u); }
void PlayCueAlone(Env g, uint32_t cue) {
  g.Call(fn::f_8217D650, g.L32(kSounds));  // stops the cues that play
  PlayCue(g, cue);
}
// A float cut to a whole number, as a float.
float Whole(float v) { return float(ToInt(double(v))); }

// A line of text with a one-pixel shadow (82178B10), placed as DrawLine does.
void DrawShadowed(Env g, uint32_t device, float x, float y, uint32_t text, uint32_t align, uint32_t colour,
                  uint32_t shadow) {
  g.Call(fn::f_82178B10, device, x, y, text, align, colour, shadow, 1.0f, 1.0f, 5000.0f, 5000.0f, 0.0f, 0.0f);
}

// The rank board's texts and counters.
constexpr uint32_t kRankState = 0x0, kRankStep = 0x4, kRankRewardStep = 0x8, kRankClosing = 0xC;
constexpr uint32_t kRankScreen = 0x10, kRankTick = 0x14, kRankPause = 0x40, kRankRank = 0xA0;
constexpr uint32_t kRankItems = 0xC8, kRankItemCount = 0xD4, kRankItemsShown = 0xE0;
constexpr uint32_t kRankLetterIn = 0xE4, kRankBoardIn = 0xE8, kRankTimeline = 0xF8;
constexpr uint32_t kCueCount = 0x82002104;   // "5030058"
constexpr uint32_t kCueCounted = 0x82002340;  // "5010018"
constexpr uint32_t kCueItem = 0x82002348;     // "5020006"
constexpr uint32_t kCueNext = 0x820020F4;     // "5020007"
constexpr uint32_t kCueRank = 0x820020FC;     // "5030043"
constexpr uint32_t kStrDummy4 = 0x820022DC, kStrDummy41 = 0x820022D0;  // the rank's letter and its "+" sign
constexpr uint32_t kStrDummy5 = 0x820022F4, kStrDummy51 = 0x820022E8;  // the same for rank 3 (A)

// Counts the counter at 'shown' on toward its total at 'total' (all of it in a second, at least 1 a
// frame). True once it is there.
bool CountUp(Env g, uint32_t total, uint32_t shown, float dt) {
  const int32_t goal = g.LS32(total);
  const float amount = float(goal) * dt;
  const int32_t now = int32_t(g.L32(shown) + uint32_t(std::max(ToInt(double(amount)), 1)));
  g.S32(shown, uint32_t(now));
  if (now < goal) return false;
  g.S32(shown, uint32_t(goal));
  return true;
}

// The ticking sound while a counter runs, every tenth of a second.
void CountTick(Env g, uint32_t board, float dt) {
  constexpr double kPeriod = 0.1;
  const float time = g.LF(board + kRankTick) + dt;
  g.SF(board + kRankTick, time);
  if (double(time) < kPeriod) return;
  PlayCue(g, kCueCount);
  g.SF(board + kRankTick, float(double(g.LF(board + kRankTick)) - kPeriod));
}

}  // namespace

// (board, dt): 1 once it is closed. State +0: 0 the title plays (+F4), 1 the statistics (steps +4: seven
// counters, then the rank's letter and the board), 2 the rewards (steps +8: two counters, then an item
// every half second, 3 all shown). A finishes the running step; at the end it closes the board.
void Native_RankBoard_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0xA0);
  const uint32_t input = g.L32(g.Call(fn::GlobalManager_Get));
  const auto pressed = [&] { return g.Call(fn::Input_IsPressed, input, 0u, 0u) != 0; };
  const auto play = [&](uint32_t node) { return g.Call(fn::f_821F7150, g.L32(self + kRankTimeline), dt, node, 0u); };
  const uint32_t state = g.L32(self + kRankState);

  if (state == 2) {
    if (pressed()) {
      if (g.L32(self + kRankRewardStep) == 3) {
        const uint32_t old = g.L32(self + kRankScreen);  // the colour the screen had, given back
        g.S32(self + kRankClosing, 1);
        const uint32_t green = g.L8(self + kRankScreen + 2), red = g.L8(self + kRankScreen + 1);
        g.Call(fn::f_8217AF30, g.Call(fn::f_8217ADF0), red, green, old & 0xFF, old >> 24);
        PlayCueAlone(g, kCueNext);
        return g.Ret(1u);
      }
      for (uint32_t i = 0; i < 3; ++i) g.S32(self + 0xD8 + i * 4, g.L32(self + 0xCC + i * 4));
      g.S32(self + kRankRewardStep, 3);
      g.SF(self + kRankPause, 0.5f);
      PlayCueAlone(g, kCueItem);
      return g.Ret(0u);
    }
    play(g.L32(self + kRankRank) == 3 ? kStrDummy51 : kStrDummy41);
    switch (g.L32(self + kRankRewardStep)) {
      case 0:
        if (!CountUp(g, self + 0xCC, self + 0xD8, dt)) {
          CountTick(g, self, dt);
          break;
        }
        g.S32(self + kRankRewardStep, 1);
        PlayCueAlone(g, kCueCounted);
        break;
      case 1:
        if (!CountUp(g, self + 0xD0, self + 0xDC, dt)) {
          CountTick(g, self, dt);
          break;
        }
        g.S32(self + kRankRewardStep, g.LS32(self + kRankItemCount) > 0 ? 2 : 3);
        PlayCueAlone(g, kCueCounted);
        break;
      case 2: {
        if (g.LS32(self + kRankItemsShown) >= g.LS32(self + kRankItemCount)) {
          g.S32(self + kRankRewardStep, 3);
          break;
        }
        if (g.LF(self + kRankPause) == 0.0f) PlayCue(g, kCueItem);
        const float time = g.LF(self + kRankPause) + dt;
        g.SF(self + kRankPause, time);
        if (!(time > 0.5f)) break;
        const int32_t shown = g.LS32(self + kRankItemsShown) + 1;
        g.S32(self + kRankItemsShown, uint32_t(shown));
        if (shown < g.LS32(self + kRankItemCount)) g.SF(self + kRankPause, 0.0f);
        break;
      }
      default:
        break;
    }
    return g.Ret(0u);
  }

  if (state != 1) {
    if (g.Call(fn::f_82201DF8, g.L32(self + kRankTitleLayout), dt) == 0) {
      g.S32(self + kRankState, 1);
      g.Call(fn::UITransition_Start, g.L32(0x825E1FB8), 4u);
      g.Call(fn::f_8217AF30, g.Call(fn::f_8217ADF0), 240u, 240u, 128u, 0u);
    }
    return g.Ret(0u);
  }

  const uint32_t step = g.L32(self + kRankStep);
  if (step < 7) {
    static constexpr uint32_t kCounters[7][2] = {{0x68, 0x84}, {0x6C, 0x88}, {0x70, 0x8C}, {0x80, 0x9C},
                                                 {0x74, 0x90}, {0x78, 0x94}, {0x7C, 0x98}};  // total, shown
    const uint32_t total = self + kCounters[step][0], shown = self + kCounters[step][1];
    const bool last = step == 6;
    if (pressed()) {
      g.S32(self + kRankStep, step + 1);
      g.S32(shown, g.L32(total));
      if (last) {
        g.S32(g.L32(self + 0xFC) + kNodeVisible, 1);
        g.S32(g.L32(self + 0x100) + kNodeVisible, 1);
        return g.Ret(0u);
      }
    } else {
      if (!CountUp(g, total, shown, dt)) {
        CountTick(g, self, dt);
        return g.Ret(0u);
      }
      if (last) return g.Ret(0u);  // waits for A
      g.S32(self + kRankStep, step + 1);
    }
    PlayCueAlone(g, kCueCounted);
    return g.Ret(0u);
  }
  if (step > 7) return g.Ret(0u);

  const uint32_t rank = g.L32(self + kRankRank);
  const uint32_t letter = rank == 3 ? kStrDummy5 : kStrDummy4;
  if (g.L32(self + kRankLetterIn) == 0) {
    const bool done = play(letter) == 0;
    g.S32(self + kRankLetterIn, done);
    if (done) {
      g.Call(fn::f_821F7720, g.L32(self + kRankTimeline), 4u, letter);
      g.Call(fn::f_821F6FF8, g.L32(self + kRankTimeline), 0.0f, letter);
      PlayCueAlone(g, kCueRank);
    }
  } else if (g.L32(self + kRankBoardIn) == 0) {
    play(letter);
    g.S32(self + kRankBoardIn, play(0x82002328) == 0);  // "GroupRankBoard"
  } else if (rank == 3) {
    play(kStrDummy51);
  } else if (rank == 4) {
    play(kStrDummy41);
  }
  if (g.L32(self + kRankLetterIn) != 0 && g.L32(self + kRankBoardIn) != 0 && pressed()) {
    g.S32(self + kRankState, 2);
    PlayCue(g, kCueNext);
  }
  g.Ret(0u);
}

// The rewards: two counters (+D8, +DC) and the items won so far (+C8: {item, count}), the newest fading in.
void Native_RankBoard_DrawRewards(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x1C0);
  constexpr uint32_t kLeft = 0, kRight = 2, kFormatText = 0x82002350;  // L"%s"
  const uint32_t text = frame.At(0xA0);
  const uint32_t device = g.L32(g.Call(fn::GlobalManager_Get) + 4);
  const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
  const auto number = [&](uint32_t value, float x, float y, uint32_t colour, uint32_t shadow) {
    g.Call(fn::swprintf_, text, kFormatInt, value);
    DrawShadowed(g, device, x, y, text, kRight, colour, shadow);
  };
  number(g.L32(self + 0xD8), Whole(Whole(g.LF(self + 0xA4)) + g.LF(self + 0xAC)), Whole(g.LF(self + 0xA8)), kWhite,
         kBlack);
  const float left = Whole(g.LF(self + 0xB0)), line = Whole(g.LF(self + 0xB4));
  const float right = Whole(left + g.LF(self + 0xC0));
  DrawShadowed(g, device, left, line, g.L32(self + 0x128), kLeft, kWhite, kBlack);
  number(g.L32(self + 0xDC), right, line, kWhite, kBlack);

  if (g.LS32(self + kRankItemCount) <= 0) return;
  const float x = Whole(g.LF(self + 0xB8));
  float y = Whole(g.LF(self + 0xBC));
  const float item_right = Whole(x + g.LF(self + 0xC0));
  for (int32_t i = 0; i < g.LS32(self + kRankItemsShown) + 1; ++i) {
    if (i >= g.LS32(self + kRankItemCount)) return;
    uint32_t colour = kWhite, shadow = kBlack;
    if (i == g.LS32(self + kRankItemsShown)) {
      const float part = g.LF(self + kRankPause) * 255.0f;
      shadow = uint32_t(int64_t(double(part) * 2.0)) << 24;
      colour = shadow | 0xFFFFFF;
    }
    const uint32_t offset = uint32_t(i) * 8;
    const uint32_t name = g.Call(fn::f_820C95E0, texts, g.L32(g.L32(self + kRankItems) + offset));
    g.Call(fn::swprintf_, text, kFormatText, name);
    DrawShadowed(g, device, x, y, text, kLeft, colour, shadow);
    number(g.L32(g.L32(self + kRankItems) + offset + 4), item_right, y, colour, shadow);
    y = Whole(g.LF(self + 0xC4) + y);
  }
}

// The title and the seven statistics, a line (+2C) apart, and the help bar's A.
void Native_RankBoard_DrawStats(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x130);
  constexpr uint32_t kLeft = 0, kCentre = 1, kRight = 2;
  static constexpr uint32_t kRows[7][2] = {{0x110, 0x84}, {0x114, 0x88}, {0x118, 0x8C}, {0x12C, 0x9C},
                                           {0x11C, 0x90}, {0x120, 0x94}, {0x124, 0x98}};  // label, value
  const uint32_t help = frame.At(0x80), text = frame.At(0x90);
  const uint32_t device = g.L32(g.Call(fn::GlobalManager_Get) + 4);
  const float x = Whole(g.LF(self + 0x20));
  const float right = Whole(g.LF(self + 0x28) + x);
  float y = Whole(g.LF(self + 0x24));
  DrawLine(g, device, g.LF(self + 0x18), g.LF(self + 0x1C), g.L32(self + 0x108), kCentre, kWhite);
  for (const auto& [label, value] : kRows) {
    if (label != kRows[0][0]) y = Whole(g.LF(self + 0x2C) + y);
    DrawShadowed(g, device, x, y, g.L32(self + label), kLeft, kWhite, kBlack);
    g.Call(fn::swprintf_, text, kFormatInt, g.L32(self + value));
    DrawShadowed(g, device, right, y, text, kRight, kWhite, kBlack);
  }
  g.S32(help, 0);
  g.S32(help + 4, g.L32(self + 0x10C));
  g.Call(fn::UIHelpBar_Draw, g.L32(0x825E1FBC), help, 1u);
}

// The board's texts, the BattlePage layouts "15" (the board, +EC), "16" (the rewards, +F0) and "14" (the
// title, +F4), where their texts go, and the textures; the two animations started.
void Native_RankBoard_Load(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x4D0);
  static constexpr uint32_t kTexts[][2] = {{0x10C, 10009}, {0x108, 10088}, {0x110, 10136}, {0x114, 10137},
                                           {0x118, 10138}, {0x11C, 10139}, {0x120, 10140}, {0x124, 10141},
                                           {0x128, 10069}, {0x12C, 10190}};
  static constexpr uint32_t kLayouts[][2] = {{kRankBoardLayout, 0x82002418},    // "15"
                                             {kRankResultLayout, 0x82002414},   // "16"
                                             {kRankTitleLayout, 0x82002410}};   // "14"
  static constexpr uint32_t kImages[][2] = {{0x50, 0x820023CC},   // "ICON\RANK\rank_bg2"
                                            {0x54, 0x820023BC},   // "ICON\WORD\win01"
                                            {0x58, 0x820023AC},   // "ICON\WORD\win02"
                                            {0x5C, 0x8200239C},   // "ICON\WORD\win03"
                                            {0x60, 0x8200238C},   // "ICON\WORD\win04"
                                            {0x64, 0x82002378}};  // "ICON\WORD\win_line"
  constexpr uint32_t kLoadAnimation = 0x24, kLayoutBackground = 120;
  constexpr uint32_t kStrDummy1 = 0x8200229C;
  const uint32_t image = frame.At(0x50);
  const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
  for (const auto& [field, id] : kTexts) g.S32(self + field, g.Call(fn::f_820C9770, texts, id));
  for (const auto& [field, layout] : kLayouts) {
    const uint32_t pages = g.L32(g.Call(fn::GlobalManager_Get) + 0xE8);
    const uint32_t page = g.Call(fn::f_821F5B20, pages, 0x8200241Cu);  // "BattlePage"
    g.S32(self + field, g.Call(fn::f_821F64F0, page, layout));
  }

  g.Call(fn::f_821FDF08, image);
  g.S32(self + 0xFC, FindNode(g, g.L32(self + kRankBoardLayout), kStrDummy1));
  const uint32_t textures = g.L32(kTextures);
  const uint32_t path = g.Call(fn::Icon_FormatRankPath, g.L32(g.Call(fn::GlobalManager_Get) + 0x114), kLayoutBackground);
  const uint32_t background = g.Virtual(textures, kTextureLoad, path, 0u);
  g.S32(self + kRankFrameTexture, background);
  g.Call(fn::f_821FDE20, image, background);
  g.Call(fn::f_821FE270, g.L32(self + 0xFC), image);
  g.S32(g.L32(self + 0xFC) + kNodeVisible, 1);

  // Copies fields of the layout's node, when it is there.
  struct Field {
    uint32_t to, from;
  };
  const auto place = [&](uint32_t layout, uint32_t name, std::initializer_list<Field> fields) {
    const uint32_t node = FindNode(g, g.L32(self + layout), name);
    if (node == 0) return;
    for (const Field& f : fields) g.SF(self + f.to, g.LF(node + f.from));
  };
  const uint32_t group = FindNode(g, g.L32(self + kRankBoardLayout), 0x82001F28);  // "Group"
  if (const uint32_t title = FindNode(g, group, 0x82002270)) {                     // "0_DUMMY"
    g.SF(self + 0x18, float(std::fma(double(g.LF(title + kNodeWidth)), 0.5, double(g.LF(title + kNodeX)))));
    g.SF(self + 0x1C, g.LF(title + kNodeY));
  }
  place(kRankBoardLayout, 0x82002404, {{0x20, kNodeX}, {0x24, kNodeY}, {0x28, kNodeWidth}});  // "0_README"
  place(kRankBoardLayout, 0x820023F8, {{0x2C, kNodeHeight}});                                 // "0_DUMMY2"
  place(kRankBoardLayout, kStrDummy1, {{0x30, kNodeX}, {0x34, kNodeY}});
  place(kRankBoardLayout, kStrDummy4, {{0x38, kNodeX}, {0x3C, kNodeY}});
  place(kRankResultLayout, kStrDummy4, {{0xA4, kNodeX}, {0xA8, kNodeY}, {0xAC, kNodeWidth}});
  place(kRankResultLayout, kStrDummy41, {{0xB0, kNodeX}, {0xB4, kNodeY}});
  place(kRankResultLayout, 0x820023EC, {{0xB8, kNodeX}, {0xBC, kNodeY}, {0xC0, kNodeWidth}});  // "0_README1"
  if (const uint32_t row = FindNode(g, g.L32(self + kRankResultLayout), 0x820023E0))           // "0_DUMMY411"
    g.SF(self + 0xC4, float(g.CallF(fn::ceil_, g.LF(row + kNodeHeight))));

  for (const auto& [field, name] : kImages) g.S32(self + field, LoadTexture(g, name));
  g.Virtual(g.L32(self + kRankTitleLayout), kLoadAnimation, 0x8200236Cu);  // "BUIWin.uia"
  g.Call(fn::f_82201DF8, g.L32(self + kRankTitleLayout), 0.0f);
  g.Virtual(g.L32(self + kRankBoardLayout), kLoadAnimation, 0x82002360u);  // "Rank.uia"
  g.Call(fn::f_82201DF8, g.L32(self + kRankBoardLayout), 0.0f);
  g.Call(fn::f_821FDB18, image);
}

// --- The battle UI (battle+84, vtable 82002428): its parts and which of them run, by the mode at +4 ---

namespace {

constexpr uint32_t kUiNotice = 0x18, kUiFightBanner = 0x48, kUiPanels = 0x7C, kUiCounterPanel = 0x76C;
constexpr uint32_t kUiCursorPanel = 0x1FBC, kUiOverlay = 0x23D0, kUiRankBoard = 0x275C, kUiCutInTextures = 0x288C;

enum UiMode : uint32_t {
  kModeCounter = 0,
  kModePanels = 1,
  kModeCursor = 2,
  kModeNotice = 3,
  kModeFightBanner = 4,
  kModeRankBoard = 5,
  kModeNoticeOverlay = 6,
};

}  // namespace

void Native_BattleUI_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  g.S32(self, 0x82002428);
  for (uint32_t i = 0; i < 4; ++i) ReleaseTexture(g, self + kUiCutInTextures + i * 4);
  g.Call(fn::RankBoard_FreeTextures, self + kUiRankBoard);
  g.Call(fn::UIOverlay_dtor, self + kUiOverlay);
  g.Call(fn::CursorPanel_dtor, self + kUiCursorPanel);
  g.Call(fn::BattlePanels_dtor, self + kUiPanels);
  g.Call(fn::FightBanner_ReleaseTextures, self + kUiFightBanner);
  g.Call(fn::EmptyFunction, self + kUiNotice);
}

// (UI, dt)
void Native_BattleUI_Tick(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x70);
  constexpr uint32_t kPanelUpdate = 0x1C;
  switch (g.L32(self + 4)) {
    case kModeCounter:
      g.Call(fn::CounterPanel_Update, self + kUiCounterPanel, dt);
      break;
    case kModePanels:
      g.Virtual(self + kUiPanels, kPanelUpdate, dt);
      break;
    case kModeCursor:
      g.Virtual(self + kUiCursorPanel, kPanelUpdate, dt);
      break;
    case kModeNotice:
    case kModeNoticeOverlay:
      break;
    default:
      return;
  }
  g.Call(fn::UIOverlay_Update, self + kUiOverlay, dt);
}

// The mode's parts, then the cut-in (GM+104) while one runs.
void Native_BattleUI_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  switch (g.L32(self + 4)) {
    case kModeCounter:
      g.Call(fn::UIOverlay_Draw, self + kUiOverlay);
      g.Call(fn::CounterPanel_Draw, self + kUiCounterPanel);
      break;
    case kModePanels:
      g.Call(fn::UIOverlay_Draw, self + kUiOverlay);
      g.Call(fn::BattlePanels_Draw, self + kUiPanels);
      break;
    case kModeCursor:
      g.Call(fn::UIOverlay_Draw, self + kUiOverlay);
      g.Call(fn::CursorPanel_Draw, self + kUiCursorPanel);
      break;
    case kModeNotice:
      g.Virtual(g.L32(kBattleFlowNode), 0x14);
      g.Call(fn::BattleNotice_Draw, self + kUiNotice);
      break;
    case kModeFightBanner:
      g.Call(fn::FightBanner_Draw, self + kUiFightBanner);
      break;
    case kModeRankBoard:
      g.Call(fn::RankBoard_Draw, self + kUiRankBoard);
      break;
    case kModeNoticeOverlay:
      g.Call(fn::UIOverlay_Draw, self + kUiOverlay);
      g.Call(fn::BattleNotice_Draw, self + kUiNotice);
      break;
    default:
      break;
  }
  constexpr uint32_t kCutIn = 0x104;
  if (g.L32(g.L32(g.Call(fn::GlobalManager_Get) + kCutIn) + 0x10) != 0)
    g.Call(fn::CutIn_Draw, g.L32(g.Call(fn::GlobalManager_Get) + kCutIn));
}

// The page "Battle", layout "0000002" with BAction.uia, every part's own loading, and the cut-in's
// textures from ICON\CUTIN\.
void Native_BattleUI_Load(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x180);
  static constexpr uint32_t kCutInFiles[4] = {
      0x82002474,  // "fire_BG.png"
      0x82002464,  // "fastline01.png"
      0x82002454,  // "fastline02.png"
      0x82002448,  // "light.png"
  };
  const uint32_t pages = g.L32(g.Call(fn::GlobalManager_Get) + 0xE8);
  const uint32_t page = g.Call(fn::f_821F5B20, pages, 0x8200215Cu);        // "Battle"
  const uint32_t layout = g.Call(fn::f_821F64F0, page, 0x8200248Cu);       // "0000002"
  g.Virtual(layout, 0x24, 0x82002480u);                                    // "BAction.uia"
  g.Call(fn::BattleNotice_Build, self + kUiNotice);
  g.Call(fn::BattlePanels_Load, self + kUiPanels);
  g.Call(fn::CursorPanel_Load, self + kUiCursorPanel);
  g.Call(fn::UIOverlay_LoadBillboards, self + kUiOverlay);
  g.Call(fn::FightBanner_Build, self + kUiFightBanner);
  g.Call(fn::RankBoard_Load, self + kUiRankBoard);
  g.Call(fn::f_820FEF40, g.L32(0x825E1FD4));
  const uint32_t path = frame.At(0x50);
  for (uint32_t i = 0; i < 4; ++i) {
    g.Call(fn::sprintf_, path, 0x82000B40u, 0x82001B38u, kCutInFiles[i]);  // "%s%s", "ICON\CUTIN\"
    g.S32(self + kUiCutInTextures + i * 4, LoadTexture(g, path));
  }
}

// --- The projected layer (vtable 820024BC): three pools of things drawn over the map -----------------
// +5C 30 sprites (0x80 bytes), +60 50 numbers (0x40), +64 30 counters (0x48). A pool: +8 its items, +C
// their number in use, +10 allocated; an item: its vtable, +4 active.

namespace {

constexpr uint32_t kSpriteSize = 0x80, kProjNumberSize = 0x40, kCounterSize = 0x48;
constexpr uint32_t kLayerSprites = 0x5C, kLayerNumbers = 0x60, kLayerCounters = 0x64;
constexpr uint32_t kItemActive = 4;

void ClearPool(Env g, uint32_t item_size) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  if (g.L32(self + 8) == 0) return;
  for (int32_t i = 0; i < g.LS32(self + 0x10); ++i) g.Virtual(g.L32(self + 8) + uint32_t(i) * item_size, 0, 0u);
  HeapFree(g, g.L32(self + 8));
  g.S32(self + 8, 0);
  g.S32(self + 0x10, 0);
}

void ResizePool(Env g, const Guest& clear, const Guest& construct, uint32_t item_size) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t n = g.ctx.r4.s32;
  Frame frame(g, 0x80);
  g.Call(clear, self);
  if (n != 0) {
    g.S32(self + 8, HeapAlloc(g, uint32_t(n) * item_size, kStrAgstl, 0xF));
    for (int32_t i = 0; i < n; ++i) {
      const uint32_t item = g.L32(self + 8) + uint32_t(i) * item_size;
      if (item) g.Call(construct, item, 0u, 0u, 0u);
    }
  }
  g.S32(self + 0x10, uint32_t(n));
}

}  // namespace

void Native_ProjSpritePool_Clear(Env g) { ClearPool(g, kSpriteSize); }

void Native_ProjNumberPool_Clear(Env g) { ClearPool(g, kProjNumberSize); }

void Native_ProjCounterPool_Clear(Env g) { ClearPool(g, kCounterSize); }

void Native_ProjSpritePool_Resize(Env g) {
  ResizePool(g, fn::ProjSpritePool_Clear, fn::ProjSprite_ctor, kSpriteSize);
}

void Native_ProjNumberPool_Resize(Env g) {
  ResizePool(g, fn::ProjNumberPool_Clear, fn::ProjNumber_ctor, kProjNumberSize);
}

void Native_ProjCounterPool_Resize(Env g) {
  ResizePool(g, fn::ProjCounterPool_Clear, fn::ProjCounter_ctor, kCounterSize);
}

void Native_BattleUIProjectiveLayer_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  g.S32(self, 0x820024BC);
  for (int32_t i = 0; i < g.LS32(g.L32(self + kLayerSprites) + 0xC); ++i)
    g.Call(fn::f_82175C00, g.L32(g.L32(self + kLayerSprites) + 8) + uint32_t(i) * kSpriteSize);
  g.Call(fn::f_82175C00, self);
  for (const uint32_t pool : {kLayerCounters, kLayerNumbers, kLayerSprites})
    g.Call(fn::Sf3_ReleaseAndFree, g.L32(self + pool));
  g.Call(fn::f_82175DF0, self);
}

// The layer's children again, in the order of the active sprites' depth (+78).
void Native_BattleUIProjectiveLayer_SortSprites(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x160);
  constexpr uint32_t kCompareDepth = 0x820E8A40;
  const uint32_t list = frame.At(0x50);  // {sprite, depth}
  const uint32_t pool = g.L32(self + kLayerSprites);
  uint32_t n = 0;
  for (int32_t i = 0; i < g.LS32(pool + 0xC); ++i) {
    const uint32_t sprite = g.L32(pool + 8) + uint32_t(i) * kSpriteSize;
    if (g.L32(sprite + kItemActive) == 0) continue;
    g.S32(list + n * 8, sprite);
    g.SF(list + n * 8 + 4, g.LF(sprite + 0x78));
    ++n;
  }
  g.Call(fn::qsort, list, n, 8u, kCompareDepth);
  g.Call(fn::f_82175C00, self);
  for (uint32_t i = 0; i < n; ++i) g.Call(fn::f_82175B90, self, g.L32(list + i * 8));
}

void Native_BattleUIProjectiveLayer_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  constexpr uint32_t kSource = 0x820024F0;  // ".\Stage\Battle\BattleUIProjectiveLayer.cpp"
  g.Call(fn::f_82176008, self, 0u, 0u, 0u);
  g.S32(self, 0x820024BC);
  const auto make_pool = [&](uint32_t field, uint32_t line, const Guest& ctor, uint32_t items) {
    const uint32_t p = HeapAlloc(g, 0x14, kSource, line);
    g.S32(self + field, p != 0 ? g.Call(ctor, p, items) : 0u);
  };
  const auto deactivate = [&](uint32_t field, uint32_t offset) {
    g.S32(g.L32(g.L32(self + field) + 8) + offset + kItemActive, 0);
  };
  const auto count = [&](uint32_t field) { return g.LS32(g.L32(self + field) + 0xC); };
  make_pool(kLayerSprites, 34, fn::ProjSpritePool_ctor, 30);
  for (int32_t i = 0; i < count(kLayerSprites); ++i) {
    deactivate(kLayerSprites, uint32_t(i) * kSpriteSize);
    g.Call(fn::f_82175EE0, g.L32(g.L32(self + kLayerSprites) + 8) + uint32_t(i) * kSpriteSize, 30u);
  }
  make_pool(kLayerNumbers, 48, fn::ProjNumberPool_ctor, 50);
  for (int32_t i = 0; i < count(kLayerNumbers); ++i) deactivate(kLayerNumbers, uint32_t(i) * kProjNumberSize);
  make_pool(kLayerCounters, 55, fn::ProjCounterPool_ctor, 30);
  for (int32_t i = 0; i < count(kLayerCounters); ++i) deactivate(kLayerCounters, uint32_t(i) * kCounterSize);
  g.Call(fn::f_82175EE0, self, 30u);
  g.Ret(self);
}

// --- The target marker (battle+28, vtable 8200251C) --------------------------------------------------
// +C/+10 its centre on the screen, +18 eight points round it, +178 a pool of six nodes {next, .., +C the
// target, +10/+14 its place on the screen}, +184 the nodes in use.

// (marker, dt): each node's place, above its target; the longest frame of every two seconds at +1A0.
void Native_TargetMarker_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0xD0);
  constexpr float kHead = 15.0f, kAbove = 20.0f, kPeriod = 2.0f;
  constexpr uint32_t kLongest = 0x19C, kLongestShown = 0x1A0, kTime = 0x1A4;
  const uint32_t world = frame.At(0x80);
  for (uint32_t node = g.L32(self + 0x184); node != 0; node = g.L32(node)) {
    const uint32_t position = g.L32(node + 0xC) + 0x10;
    g.SF(world, 0.0f + g.LF(position));
    const float head = g.LF(position + 4) + kHead;
    g.SF(world + 4, kAbove + head);
    g.SF(world + 8, 0.0f + g.LF(position + 8));
    g.Call(fn::f_82177C28, world);
    const Vec screen = VectorRegister(g.ctx.v1);
    g.SF(node + 0x10, screen.F(0));
    g.SF(node + 0x14, screen.F(1));
  }
  const float time = g.LF(self + kTime) + dt;
  g.SF(self + kTime, time);
  if (dt > g.LF(self + kLongest)) g.SF(self + kLongest, dt);
  if (time < kPeriod) return;
  g.SF(self + kTime, 0.0f);
  g.SF(self + kLongestShown, g.LF(self + kLongest));
  g.SF(self + kLongest, 0.0f);
}

// The lists emptied, every node of the pool (+8, 0x38 bytes each) put in the free one.
void Native_MarkerNodePool_Reset(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  constexpr uint32_t kNodeSize = 0x38, kFree = 0x14;
  for (const uint32_t offset : {0xCu, 0x10u, 0x14u, 0x18u}) g.S32(self + offset, 0);
  for (int32_t i = 0; i < g.LS32(self + 0x20); ++i)
    g.Call(fn::List_InsertAfter, self + kFree, g.L32(self + 8) + uint32_t(i) * kNodeSize, g.L32(self + kFree + 4));
  g.S32(self + 0x1C, 0);
}

void Native_TargetMarker_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xB0);
  constexpr float kCentreX = 530.0f, kCentreY = 360.0f;
  constexpr uint32_t kPool = 0x178, kPoolVtable = 0x820067C4, kPointSize = 0x2C;
  static constexpr float kPoints[8][2] = {{50.0f, -10.0f},  {-10.0f, 30.0f}, {-10.0f, -50.0f},  {-70.0f, -10.0f},
                                          {-60.0f, -80.0f}, {40.0f, -80.0f}, {-60.0f, -130.0f}, {40.0f, -130.0f}};
  g.S32(self, 0x8200251C);
  g.S32(self + kPool, kPoolVtable);
  g.S32(self + 0x180, 0);
  for (uint32_t offset = 0x184; offset <= 0x198; offset += 4) g.S32(self + offset, 0);
  g.SF(self + 0xC, kCentreX);
  g.SF(self + 0x10, kCentreY);
  g.Call(fn::MarkerNodePool_Alloc, self + kPool, 6u);
  g.Call(fn::MarkerNodePool_Reset, self + kPool);
  for (uint32_t i = 0; i < 8; ++i) {
    g.SF(self + 0x18 + i * kPointSize, kPoints[i][0] + g.LF(self + 0xC));
    g.SF(self + 0x1C + i * kPointSize, g.LF(self + 0x10) + kPoints[i][1]);
  }
  g.Ret(self);
}

// --- The items of the projected layer -----------------------------------------------------------------

// (number, dt): a second long, it rises by 100, fast at first, and fades out.
void Native_ProjNumber_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x90);
  constexpr float kRise = -100.0f;
  const uint32_t offset = frame.At(0x50);
  float time = float(dt) + g.LF(self + 0x3C);
  g.SF(self + 0x3C, time);
  if (!(time < 1.0f)) time = 1.0f;
  const float past = time - 1.0f, left = 1.0f - time;
  const float part = float(-(std::fma(double(past), double(past), -1.0)));
  const float alpha = left * 255.0f;
  g.SF(offset, part * 0.0f);
  g.SF(offset + 4, part * kRise);
  const uint32_t colour = g.Call(fn::f_821738F8, ToInt(double(alpha)), 255u, 255u, 255u);
  g.Call(fn::f_82175800, self, offset);
  g.Call(fn::f_82175860, self, colour);
  if (time == 1.0f) g.S32(self + kItemActive, 0);
  g.Call(fn::f_82175688, self, dt);
}

// (sprite, dt): over its anchor (+5C) at the anchor's place on the screen, until its animation ends.
void Native_ProjSprite_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x90);
  constexpr uint32_t kWorld = 0x60, kScreen = 0x70;
  constexpr float kAbove = 20.0f;
  const uint32_t place = frame.At(0x50), world = frame.At(0x60);
  if (const uint32_t anchor = g.L32(self + 0x5C)) g.SV(self + kWorld, g.LV(anchor + 0x10));
  g.SF(world, g.LF(self + kWorld) + 0.0f);
  g.SF(world + 4, g.LF(self + kWorld + 4) + kAbove);
  g.SF(world + 8, g.LF(self + kWorld + 8) + 0.0f);
  g.Call(fn::f_82177C28, world);
  g.SV(self + kScreen, VectorRegister(g.ctx.v1));
  g.SF(place, g.LF(self + kScreen));
  g.SF(place + 4, g.LF(self + kScreen + 4));
  g.Call(fn::f_82175800, self, place);
  g.Call(fn::f_82175F18, self, dt);
  g.Call(fn::f_82175FA0, self);
  if (g.Call(fn::f_821759B0, self) == 0) g.S32(self + kItemActive, 0);
}

// (counter, dt): gone at a count of 0; new, it pops up to 1.2 times its size and back in a tenth of a second.
void Native_ProjCounter_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0x70);
  constexpr uint32_t kCount = 0x3C, kScale = 0x40, kTime = 0x44;
  g.Call(fn::f_82175688, self, dt);
  if (g.LS32(self + kCount) <= 0) g.S32(self + kItemActive, 0);
  if (!(g.LF(self + kTime) < 0.1f)) return;
  const float time = g.LF(self + kTime) + dt;
  g.SF(self + kTime, time);
  float part = time * 10.0f;
  if (!(part < 1.0f)) part = 1.0f;
  double scale;
  if (part < 0.5f)
    scale = std::fma(double(part), double(0.4f), 1.0);
  else
    scale = std::fma(-std::fma(double(part) - 0.5, 2.0, -1.0), double(0.2f), 1.0);
  g.SF(self + kScale, float(scale));
}

void Native_ProjSprite_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32, a = g.ctx.r4.u32, b = g.ctx.r5.u32, c = g.ctx.r6.u32;
  Frame frame(g, 0x70);
  g.Call(fn::f_82176008, self, a, b, c);
  g.S32(self, 0x82002588);
  g.SV(self + 0x70, Vec{});
  g.SV(self + 0x60, Vec{});
  g.Ret(self);
}

// The count (+3C) and the word after it on the sprite sheet, in the colour +34, scaled by +40.
void Native_ProjCounter_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xF0);
  constexpr uint32_t kSheet = 8;
  constexpr float kRow = 164.0f, kDigitWidth = 14.0f, kLineHeight = 19.0f, kWordLeft = 152.0f, kWordWidth = 44.0f;
  const float x = g.LF(self + 0x20), y = g.LF(self + 0x24);
  if (g.LS32(self + 0x3C) <= 0) return;
  const uint32_t colour = g.L32(self + 0x34), drawer = g.L32(0x825E17FC);
  const uint32_t c3 = g.Call(fn::f_82173940, colour);
  const uint32_t c2 = g.Call(fn::f_82173930, colour);
  const uint32_t c1 = g.Call(fn::f_82173920, colour);
  const uint32_t c0 = g.Call(fn::f_82173910, colour);
  g.Call(fn::f_82178720, drawer, c0, c1, c2, c3);
  for (const uint32_t offset : {0x74u, 0x84u, 0x8Cu}) g.S32(frame.At(offset), 0);  // arguments past r10
  g.Call(fn::f_82179268, drawer, kSheet, 1.0f, kRow, kDigitWidth, kLineHeight, 1.0f, g.L32(self + 0x3C), x, y,
         kDigitWidth, g.LF(self + 0x40) * kLineHeight, 0.0f);
  g.S32(frame.At(0x64), 0);
  g.Call(fn::f_82178F28, drawer, kSheet, kWordLeft, kRow, kWordWidth, kLineHeight, x, y, kWordWidth,
         g.LF(self + 0x40) * kLineHeight);
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
