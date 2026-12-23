// sf3 - the battle UI, native (retail build): 820E9F00..820EE600.
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

constexpr float kZero = 0.0f;
constexpr float kHalf = 0.5f;
constexpr float kOne = 1.0f;
constexpr float kTextMax = 5000.0f;            // 82001834: the text box the draws allow
constexpr uint32_t kGrey = 0xFF7F7F7Fu;        // a greyed (refused) entry
constexpr uint32_t kWhite = 0xFFFFFFFFu;

constexpr uint32_t kBattle = 0x825E1FC4u;      // the battle object
constexpr uint32_t kHelpBar = 0x825E1FBCu;     // the help bar drawn under windows
constexpr uint32_t kTextures = 0x825E89E0u;    // the texture manager: +40 load (name, 0), +44 release
constexpr uint32_t kNodeVisible = 0x25C;       // a layout node's visibility word

constexpr uint32_t kStrBattle = 0x8200215Cu;      // "Battle"
constexpr uint32_t kStrBattlePage = 0x8200241Cu;  // "BattlePage"
constexpr uint32_t kStrGroup = 0x82001F28u;       // "Group"
constexpr uint32_t kStrDummy = 0x82002270u;       // "0_DUMMY"
constexpr uint32_t kStrPctD = 0x820017BCu;        // "%d"

// The layout 'layout' of the page 'page' (a root node).
uint32_t FindLayout(Env g, uint32_t page, uint32_t layout) {
  const uint32_t pages = g.L32(g.Call(fn::GlobalManager_Get) + 0xE8);
  return g.Call(fn::f_821F64F0, g.Call(fn::f_821F5B20, pages, page), layout);
}

// A node's child by name (node vtable +14).
uint32_t FindChild(Env g, uint32_t node, uint32_t name) { return g.Virtual(node, 0x14, name); }

// A string of the game's text table by id.
uint32_t Text(Env g, uint32_t id) { return g.Call(fn::f_820C9770, g.L32(g.Call(fn::GlobalManager_Get) + 0xC0), id); }

// 821788B8: one line of text at (x, y) on the text device, scale 1, in the usual box.
void DrawLine(Env g, uint32_t device, float x, float y, uint32_t text, uint32_t align, uint32_t colour) {
  g.Call(fn::f_821788B8, device, x, y, text, align, colour, kOne, kOne, kTextMax, kTextMax, kZero, kZero);
}

}  // namespace

// Page 'BattlePage', layout "02": the root at +C, Group/0_DUMMY at +10, Group2 +14, Group3 +18, and the text
// anchors 0_README (in Group2) at +1C and 0_README1 (in Group3) at +20.
void Native_BattleNotice_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  constexpr uint32_t kStr02 = 0x82001BC4u, kStrGroup2 = 0x8200260Cu, kStrGroup3 = 0x82002604u;
  constexpr uint32_t kStrReadme = 0x82002404u, kStrReadme1 = 0x820023ECu;
  const uint32_t root = FindLayout(g, kStrBattlePage, kStr02);
  g.S32(self + 0xC, root);
  g.S32(self + 0x10, FindChild(g, FindChild(g, root, kStrGroup), kStrDummy));
  g.S32(self + 0x14, FindChild(g, g.L32(self + 0xC), kStrGroup2));
  g.S32(self + 0x18, FindChild(g, g.L32(self + 0xC), kStrGroup3));
  g.S32(self + 0x1C, FindChild(g, g.L32(self + 0x14), kStrReadme));
  g.S32(self + 0x20, FindChild(g, g.L32(self + 0x18), kStrReadme1));
}

// The three texts (+24 title centred on the 0_DUMMY node +10, +28 at 0_README +1C, +2C at 0_README1 +20),
// then the help bar [825E1FBC] with text 0x2719.
void Native_BattleNotice_DrawText(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xB0);
  const uint32_t device = g.L32(g.Call(fn::GlobalManager_Get) + 4);
  const uint32_t title = g.L32(self + 0x10);
  const float x = float(std::fma(double(g.LF(title + 0x44)), double(kHalf), double(g.LF(title + 0x1C))));
  DrawLine(g, device, x, g.LF(title + 0x20), g.L32(self + 0x24), 1, kWhite);
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t node = g.L32(self + 0x1C + i * 4);
    DrawLine(g, device, g.LF(node + 0x1C), g.LF(node + 0x20), g.L32(self + 0x28 + i * 4), 0, kWhite);
  }
  const uint32_t help = frame.At(0x70);
  g.S32(help, 0);
  g.S32(help + 4, Text(g, 0x2719));
  g.Call(fn::UIHelpBar_Draw, g.L32(kHelpBar), help, 1u);
}

// Ten words from +0, and +30, cleared.
void Native_FightBanner_Init(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  g.S32(self + 0x30, 0);
  for (uint32_t i = 0; i < 10; ++i) g.S32(self + i * 4, 0);
}

// The ten textures (+0..+24) given back to the texture manager.
void Native_FightBanner_ReleaseTextures(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  for (uint32_t i = 0; i < 10; ++i) {
    const uint32_t texture = g.L32(self + i * 4);
    if (!texture) continue;
    g.Virtual(g.L32(kTextures), 0x44, texture);
    g.S32(self + i * 4, 0);
  }
}

// Page 'BattlePage' layout "06" at +30; the nine banner textures ICON\WORD\fight01..04, fightlbg, Lfight01..04
// loaded into +0..+20 and each put on its node (0_DUMMY, 0_DUMMY1, ...), then BUIStart.uia loaded.
void Native_FightBanner_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x4B0);
  constexpr uint32_t kStr06 = 0x820026FCu, kStrUia = 0x82002614u;  // "06", "BUIStart.uia"
  static constexpr uint32_t kFiles[9] = {0x820026E8u, 0x820026D4u, 0x820026C0u, 0x820026ACu, 0x82002698u,
                                         0x82002684u, 0x82002670u, 0x8200265Cu, 0x82002648u};
  static constexpr uint32_t kNodes[9] = {0x82002270u, 0x8200229Cu, 0x82002290u, 0x82002284u, 0x82002278u,
                                         0x820023F8u, 0x8200263Cu, 0x82002630u, 0x82002624u};
  g.S32(self + 0x30, FindLayout(g, kStrBattlePage, kStr06));
  for (uint32_t i = 0; i < 9; ++i) g.S32(self + i * 4, g.Virtual(g.L32(kTextures), 0x40, kFiles[i], 0u));
  const uint32_t image = frame.At(0x50);
  g.Call(fn::f_821FDF08, image);
  for (uint32_t i = 0; i < 9; ++i) {
    g.Call(fn::f_821FDE20, image, g.L32(self + i * 4));
    g.Call(fn::f_821FE270, FindChild(g, g.L32(self + 0x30), kNodes[i]), image);
  }
  g.Virtual(g.L32(self + 0x30), 0x24, kStrUia);
  g.Call(fn::f_821FDB18, image);
}

// The menu's opening and closing: state +0 1 (opening) becomes 2 when the layout's (+14) timeline stops,
// 3 (closing) becomes 0 when it has ended. 1 while a transition still runs.
void Native_AbilityMenu_UpdateTransition(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  const uint32_t state = g.L32(self);
  bool busy = false;
  if (state == 1) {
    busy = g.Call(fn::f_82201DF8, g.L32(self + 0x14)) != 0;
    if (!busy) g.S32(self, 2);
  } else if (state == 3) {
    busy = g.Call(fn::f_82201E18, g.L32(self + 0x14)) != 0;
    if (!busy) g.S32(self, 0);
  }
  g.Ret(uint32_t(busy));
}

// Page 'Battle' layout "0000003" (+14) with Skill.uia: Group1 +30, Group +2C, 0_DUMMY_AbilityMenu +18,
// 0_DUMMY_AbilityInfo +28, on_button01..03 at +1C..+24 (hidden), and 0_DUMMY_Text01 (+4) drawing the
// string 0x2797 (+8) through the callback 820DCAC8 with +4 as its context.
void Native_AbilityMenu_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xA0);
  constexpr uint32_t kStr3 = 0x82002760u, kStrUia = 0x82002754u, kStrGroup1 = 0x8200274Cu;
  constexpr uint32_t kStrMenu = 0x82002738u, kStrInfo = 0x82002724u;
  constexpr uint32_t kStrButton = 0x82002714u, kStrText = 0x82002700u;  // "on_button%02d", "0_DUMMY_Text%02d"
  constexpr uint32_t kTextCallback = 0x820DCAC8u;
  const uint32_t root = FindLayout(g, kStrBattle, kStr3);
  g.S32(self + 0x14, root);
  g.Virtual(root, 0x24, kStrUia);
  g.S32(self + 0x30, FindChild(g, g.L32(self + 0x14), kStrGroup1));
  g.S32(self + 0x2C, FindChild(g, g.L32(self + 0x14), kStrGroup));
  g.S32(self + 0x18, FindChild(g, g.L32(self + 0x14), kStrMenu));
  g.S32(self + 0x28, FindChild(g, g.L32(self + 0x14), kStrInfo));
  const uint32_t name = frame.At(0x50);
  for (uint32_t i = 1; i <= 3; ++i) {
    g.Call(fn::sprintf_, name, kStrButton, i);
    const uint32_t node = FindChild(g, g.L32(self + 0x14), name);
    g.S32(self + 0x18 + i * 4, node);
    g.S32(node + kNodeVisible, 0);
  }
  const uint32_t string = Text(g, 0x2797);
  g.Call(fn::sprintf_, name, kStrText, 1u);
  const uint32_t text = FindChild(g, g.L32(self + 0x14), name);
  g.S32(self + 8, string);
  g.S32(self + 4, text);
  g.S32(text + 0x268, self + 4);
  g.S32(text + 0x264, kTextCallback);
  g.S32(self + 0xC, 1);
}

// The list: the cursor bar (82179048) on the selected row (+58), then each ability's name at the
// 0_DUMMY_AbilityMenu node (+18), 29 pixels a row, grey when the battle refuses it (82114B90), and the row's
// on_button mark (+1C..) shown when the unit has the ability's condition on.
void Native_AbilityMenu_DrawList(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x100);
  constexpr int32_t kRow = 29;
  constexpr float kBarWidth = 150.0f, kBarHeight = 28.0f;
  constexpr uint32_t kBarColour = 0xB9EB231Eu, kBarEdge = 0x00643219u;
  const uint32_t anchor = g.L32(self + 0x18);
  const int32_t count = g.LS32(g.L32(self + 0x54) + 0x14);
  const int32_t selected = g.LS32(self + 0x58);
  const int32_t y = ToInt(double(g.LF(anchor + 0x20)));
  const int32_t x = ToInt(double(g.LF(anchor + 0x1C)));
  const float left = float(double(x));
  g.Call(fn::f_82179048, g.L32(g.Call(fn::GlobalManager_Get) + 4), left, float(double(selected * kRow + y)),
         kBarWidth, kBarHeight, kBarColour, kBarEdge);
  for (uint32_t i = 0; i < 3; ++i) g.S32(g.L32(self + 0x1C + i * 4) + kNodeVisible, 0);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t unit = g.L32(self + 0x38);
    const uint32_t ability = g.Call(fn::BattleUnit_Ability, unit, uint32_t(i));
    const uint32_t refused = g.Call(fn::f_82114B90, g.L32(g.L32(kBattle) + 0xC), g.L32(self + 0x38), ability);
    const uint32_t colour = refused ? kGrey : kWhite;
    const uint32_t def = g.Call(fn::MenuTable_GetDef, self + 0x3C, 0u);
    const uint32_t name = g.L32(g.L32(def + 0x10) + uint32_t(i) * 12 + 8);
    const uint32_t device = g.L32(g.Call(fn::GlobalManager_Get) + 4);
    DrawLine(g, device, left, float(double(y + i * kRow)), name, 0, colour);
    if (g.Call(fn::BattleUnit_HasCondition, g.L32(self + 0x38), g.LS8(ability + 1))) {
      const uint32_t mark = self + 0x1C + uint32_t(i) * 4;
      g.S32(g.L32(mark) + kNodeVisible, 1);
      g.Call(fn::UINode_GetRootAndDispatch, g.L32(mark));
    }
  }
}

// (menu, unit): +38 = unit; the list +3C refilled with the names (820C9488) of the unit's active abilities,
// its first menu chosen, the cursor on row 0 when there are rows, then the selected ability refreshed.
void Native_AbilityMenu_SetUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x90);
  const uint32_t list = self + 0x3C;
  g.S32(self + 0x38, unit);
  g.Call(fn::MenuDef_ClearItems, g.Call(fn::MenuTable_GetDef, list, 0u));
  const int32_t count = int32_t(g.Call(fn::BattleUnit_ActiveCount, unit));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
    const uint32_t ability = g.Call(fn::BattleUnit_ActiveAbility, unit, uint32_t(i));
    const uint32_t name = g.Call(fn::f_820C9488, texts, g.LS8(ability + 1));
    g.Call(fn::MenuDef_AddItem, g.Call(fn::MenuTable_GetDef, list, 0u), 0u, name, 0u);
  }
  g.Call(fn::SelectMenu_SetMenu, list, 0u);
  if (g.L32(g.L32(self + 0x54) + 0x14)) g.Call(fn::SelectMenu_SetCursor, list, 0u);
  g.Call(fn::AbilityMenu_RefreshSelected, self);
}

// The cursor of the ability list (+3C) on the first ability the battle does not refuse (82114B90), or on
// row 0 when it refuses them all; nothing when the list is empty.
void Native_AbilityMenu_SelectFirstUsable(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  const int32_t count = g.LS32(g.L32(self + 0x54) + 0x14);
  if (count == 0) return;
  uint32_t row = 0;
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t ability = g.Call(fn::BattleUnit_Ability, g.L32(self + 0x38), uint32_t(i));
    if (!g.Call(fn::f_82114B90, g.L32(g.L32(kBattle) + 0xC), g.L32(self + 0x38), ability)) {
      row = uint32_t(i);
      break;
    }
  }
  g.Call(fn::SelectMenu_SetCursor, self + 0x3C, row);
  g.Call(fn::AbilityMenu_RefreshSelected, self);
}

// The action-order board (UH board). Layout: +0 its group, +4..+2C the nodes 0_UH01..0_UH11 (the eleventh shows
// the current unit), +A0 the layout's timeline, +A4 the layout, +A8 0_UHmask, +AC set while slots animate,
// per slot i (0..9): +B0 the old char id, +D8 the new one, +100 its mask node, +134/+15C old/new record ids,
// +188 and +1B0 its two animations finished; +184 the mask animation finished.
namespace {
constexpr uint32_t kUhAnimating = 0xAC, kUhTimeline = 0xA0, kUhLayout = 0xA4, kUhMaskDone = 0x184;
constexpr uint32_t kUhSlotDone = 0x188, kUhMaskSlotDone = 0x1B0, kUhSlots = 10;
constexpr uint32_t kStrUhMask = 0x8200276Cu;      // "0_UHmask"
constexpr uint32_t kUhSlotAnims = 0x825C03B8u;    // the slots' animation names, 16 bytes each ("0_UH01", ...)
constexpr uint32_t kUhMaskAnims = 0x825C0458u;    // their masks' animation names, 16 bytes each
}  // namespace

// (board, dt) while slots animate: the mask's and each slot's two animations (821F7150) advance until they
// report the end, each then marked finished; when all are, +AC is cleared.
void Native_UHBoard_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0xA0);
  if (!g.L32(self + kUhAnimating)) return;
  bool done = true;
  if (!g.L32(self + kUhMaskDone)) {
    if (g.Call(fn::f_821F7150, g.L32(self + kUhTimeline), dt, kStrUhMask, 0u) == 0)
      g.S32(self + kUhMaskDone, 1);
    else
      done = false;
  }
  for (uint32_t i = 0; i < kUhSlots; ++i) {
    const uint32_t flags[2] = {self + kUhSlotDone + i * 4, self + kUhMaskSlotDone + i * 4};
    const uint32_t names[2] = {kUhSlotAnims + i * 16, kUhMaskAnims + i * 16};
    for (int k = 0; k < 2; ++k) {
      if (g.L32(flags[k])) continue;
      if (g.Call(fn::f_821F7150, g.L32(self + kUhTimeline), dt, names[k], 0u) == 0) g.S32(flags[k], 1);
      if (!g.L32(flags[k])) done = false;
    }
  }
  if (done) g.S32(self + kUhAnimating, 0);
}

// (board, unit): the unit's index in the shown list (+78, count +130), or -1 (also for no unit).
void Native_UHBoard_IndexOfUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  int32_t found = -1;
  if (unit) {
    const int32_t count = g.LS32(self + 0x130);
    for (int32_t i = 0; i < count; ++i) {
      if (g.L32(self + 0x78 + uint32_t(i) * 4) == unit) {
        found = i;
        break;
      }
    }
  }
  g.Ret(found);
}

// Three records of four words from +30 (0, 0, 0, -1), +74 = 0, the text "0" at +60. Returns the board.
void Native_UHBoard_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  constexpr uint32_t kStrWideD = 0x82001838u;  // L"%d"
  for (uint32_t r = self + 0x30; r < self + 0x60; r += 0x10) {
    g.S32(r + 0x0, 0);
    g.S32(r + 0x4, 0);
    g.S32(r + 0x8, 0);
    g.S32(r + 0xC, 0xFFFFFFFFu);
  }
  g.S32(self + 0x74, 0);
  g.Call(fn::swprintf_, self + 0x60, kStrWideD, 0u);
  g.Ret(self);
}

// Page 'Battle', layout "0000002", 'Group' at +0 with its nodes 0_UH01..0_UH11 (+4..+2C); texts 0x278B and
// 0x278C looked up; +48 = 2; the layout (+A4), its timeline (+A0), 0_UHmask (+A8, shown); counts and flags
// cleared, every slot's ids -1, its mask node found and its animations marked finished; slots 1..9 hidden.
void Native_UHBoard_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xB0);
  constexpr uint32_t kStr2 = 0x8200248Cu, kStrNode = 0x82002778u;  // "0000002", "0_UH%02d"
  const uint32_t pages = g.L32(g.Call(fn::GlobalManager_Get) + 0xE8);
  g.S32(self, g.Call(fn::f_821F5A70, pages, kStrBattle, kStr2, kStrGroup));
  const uint32_t name = frame.At(0x50);
  for (uint32_t i = 1; i <= 11; ++i) {
    g.Call(fn::sprintf_, name, kStrNode, i);
    g.S32(self + i * 4, FindChild(g, g.L32(self), name));
  }
  Text(g, 0x278B);
  Text(g, 0x278C);
  g.S32(self + 0x48, 2);
  const uint32_t layout = FindLayout(g, kStrBattle, kStr2);
  g.S32(self + kUhLayout, layout);
  g.S32(self + kUhTimeline, g.L32(layout + 0x770));
  const uint32_t mask = FindChild(g, layout, kStrUhMask);
  g.S32(self + 0xA8, mask);
  g.S32(mask + kNodeVisible, 1);
  g.S32(self + 0x128, 0);
  g.S32(self + 0x12C, 0);
  g.S32(self + 0x130, 0);
  g.S32(self + kUhAnimating, 0);
  g.S32(self + kUhMaskDone, 1);
  for (uint32_t i = 0; i < kUhSlots; ++i) {
    const uint32_t node = FindChild(g, g.L32(self + kUhLayout), kUhMaskAnims + i * 16);
    const uint32_t s = self + 0xB0 + i * 4;
    g.S32(s + 0x50, node);
    g.S32(s + 0x00, 0xFFFFFFFFu);
    g.S32(s + 0x28, 0xFFFFFFFFu);
    g.S32(s + 0x84, 0xFFFFFFFFu);
    g.S32(s + 0xAC, 0xFFFFFFFFu);
    g.S32(s + 0xD8, 1);
    g.S32(s + 0x100, 1);
  }
  for (uint32_t i = 1; i < 10; ++i)
    g.S32(g.Call(fn::f_821FFCB0, g.Call(fn::f_821FFCB0, g.L32(self), 0u), i) + kNodeVisible, 0);
}

// The info panel shared by the status and target panels: +8 the HP gauge, +34 the SP gauge (0x2C each),
// +60 five number nodes (0x1C each), +EC the unit. HP +4 of max HP +278, SP +194 of max SP +27C.
namespace {
constexpr uint32_t kInfoUnit = 0xEC, kInfoHpBar = 0x8, kInfoSpBar = 0x34;
constexpr uint32_t kUnitHp = 0x4, kUnitMaxHp = 0x278, kUnitSp = 0x194, kUnitMaxSp = 0x27C;

// a / b as the game does it: both rounded to floats, divided, rounded again.
float Ratio(int32_t a, int32_t b) { return float(double(float(double(a))) / double(float(double(b)))); }

// The two gauges set to the unit's HP and SP shares (820F1F78; at once when 'snap').
void SetGauges(Env g, uint32_t self, uint32_t snap) {
  uint32_t unit = g.L32(self + kInfoUnit);
  g.Call(fn::LightBar_SetValue, self + kInfoHpBar, Ratio(g.LS32(unit + kUnitHp), g.LS32(unit + kUnitMaxHp)), snap);
  unit = g.L32(self + kInfoUnit);
  g.Call(fn::LightBar_SetValue, self + kInfoSpBar, Ratio(g.LS32(unit + kUnitSp), g.LS32(unit + kUnitMaxSp)), snap);
}
}  // namespace

// (panel, unit): a new unit is kept at +EC and its gauges jump to its HP and SP.
void Native_UnitInfoPanel_SetUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x70);
  if (g.L32(self + kInfoUnit) == unit) return;
  g.S32(self + kInfoUnit, unit);
  if (!unit) return;
  SetGauges(g, self, 1);
}

// (panel, dt) with a unit: both gauges step (820F1F28) toward the unit's HP and SP; the numbers: level +6C,
// HP +88, max HP +A4, SP +C0, max SP +DC, each held to 9999.
void Native_UnitInfoPanel_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x90);
  if (!g.L32(self + kInfoUnit)) return;
  for (uint32_t i = 0; i < 2; ++i) g.Call(fn::LightBar_Update, self + kInfoHpBar + i * 0x2C, dt);
  SetGauges(g, self, 0);
  g.S32(self + 0x6C, g.Call(fn::BattleUnit_Level, g.L32(self + kInfoUnit)));
  const uint32_t unit = g.L32(self + kInfoUnit);
  static constexpr uint32_t kFields[4] = {kUnitHp, kUnitMaxHp, kUnitSp, kUnitMaxSp};
  for (uint32_t i = 0; i < 4; ++i) g.S32(self + 0x88 + i * 0x1C, uint32_t(std::min(g.LS32(unit + kFields[i]), 9999)));
}

// The wheel's six button slots (0x1C bytes each from +28): their type at +0 cleared.
void Native_CommandWheel_ClearButtons(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  for (uint32_t i = 0; i < 6; ++i) g.S32(self + 0x28 + i * 0x1C, 0);
}

// The same, and the count at +D0.
void Native_CommandWheel_Reset(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  g.S32(self + 0xD0, 0);
  for (uint32_t i = 0; i < 6; ++i) g.S32(self + 0x28 + i * 0x1C, 0);
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
