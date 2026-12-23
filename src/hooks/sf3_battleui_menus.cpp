// sf3 - the battle UI, native (retail build): 820E9F00..820EE600.
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

constexpr float kZero = 0.0f;
constexpr float kHalf = 0.5f;
constexpr float kOne = 1.0f;
constexpr uint32_t kGrey = 0xFF7F7F7Fu;        // a greyed (refused) entry
constexpr uint32_t kWhite = 0xFFFFFFFFu;

constexpr uint32_t kHelpBar = 0x825E1FBCu;     // the help bar drawn under windows
constexpr uint32_t kTextures = 0x825E89E0u;    // the texture manager: +40 load (name, 0), +44 release

constexpr uint32_t kStrBattlePage = 0x8200241Cu;  // "BattlePage"
constexpr uint32_t kStrGroup = 0x82001F28u;       // "Group"
constexpr uint32_t kStrDummy = 0x82002270u;       // "0_DUMMY"
constexpr uint32_t kStrPctD = 0x820017BCu;        // "%d"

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

namespace {

constexpr uint32_t kIdentity = 0x825E7F80u;     // an identity matrix
constexpr uint32_t kFormatInt = 0x82001838u;    // L"%d"
constexpr uint32_t kNodeCallback = 0x264, kNodeContext = 0x268;
constexpr uint32_t kNodeX = 0x1C, kNodeY = 0x20, kNodeWidth = 0x44, kNodeHeight = 0x48;

// A blend mode set over the present one, which is put back at the end.
void SetBlend(Env g, uint32_t source, uint32_t dest) {
  g.Call(fn::D3DDevice_SetRenderState_SrcBlend, g.L32(kDevice), source);
  g.Call(fn::D3DDevice_SetRenderState_DestBlend, g.L32(kDevice), dest);
}
void GetBlend(Env g, uint32_t source, uint32_t dest) {
  g.Call(fn::f_820CD020, 72u, source);
  g.Call(fn::f_820CD020, 76u, dest);
}
constexpr uint32_t kBlendSrcAlpha = 6, kBlendOne = 1;

// The transform at 'link' (its node first) set to a scale about the centre of rectangle node 'around':
// the centre to the origin, the scale, and back.
void ScaleAbout(Env g, uint32_t link, uint32_t around, float sx, float sy, uint32_t offset, uint32_t scale) {
  constexpr uint32_t kTranslate = 0x20, kSet = 0, kAppend = 2;
  const auto to_origin = [&](uint32_t size, uint32_t place) {
    return float(-std::fma(double(g.LF(around + size)), double(kHalf), double(g.LF(around + place))));
  };
  const float y = to_origin(kNodeHeight, kNodeY), x = to_origin(kNodeWidth, kNodeX);
  PutVector(g, offset, x, y, 0.0f, 0.0f);
  g.Virtual(g.L32(link), kTranslate, offset, kSet);
  PutVector(g, scale, sx, sy, 1.0f, 0.0f);
  g.Call(fn::UINode_SetBasisTransform, link, scale, kAppend);
  PutVector(g, offset, -g.LF(offset), -g.LF(offset + 4), 0.0f, 0.0f);
  g.Virtual(g.L32(link), kTranslate, offset, kAppend);
}

// A pulse's place in its four-second period: the timer (seconds) goes on by dt, 0..1 comes back, and at 1
// the timer starts again.
float PulseTime(Env g, uint32_t timer, float dt) {
  const float time = dt + g.LF(timer);
  g.SF(timer, time);
  float part = time * 0.25f;
  if (part > 1.0f) part = 1.0f;
  if (part == 1.0f) g.SF(timer, 0.0f);
  return part;
}
// 0 at either end of 0..1 and 1 in the middle, a parabola.
float Bump(float part) {
  const float off = part - kHalf;
  const float square = off * off;
  return float(-std::fma(double(square), 4.0, -1.0));
}

}  // namespace

// (board, units, count): the order now, ten at most. The slots whose unit changed get their new face and
// play their animation from the start, the mask over it showing the old face: the whole row when the order
// moved on, the slot that left and those after it when one was removed, all that differ when several were,
// and the new ones when the order grew.
void Native_UHBoard_SetOrder(Env g) {
  const uint32_t self = g.ctx.r3.u32, units = g.ctx.r4.u32;
  const int32_t count = g.ctx.r5.s32;
  Frame frame(g, 0x4F0);
  constexpr uint32_t kShownUnits = 0x78, kFaceBefore = 0xB0, kFaceNow = 0xD8, kMaskNodes = 0x100;
  constexpr uint32_t kCount = 0x128, kCountBefore = 0x12C, kShown = 0x130, kUnitBefore = 0x134, kUnitNow = 0x15C;
  constexpr uint32_t kMask = 0xA8, kFirstFrame = 0, kPlayIn = 4, kPlayMove = 3;
  constexpr int32_t kMax = 10;
  const uint32_t image = frame.At(0x50);
  g.Call(fn::f_821FDF08, image);

  const auto word = [&](uint32_t array, int32_t i) { return self + array + uint32_t(i) * 4; };
  const auto slot = [](int32_t i) { return kUhSlotAnims + uint32_t(i) * 16; };
  const auto mask = [](int32_t i) { return kUhMaskAnims + uint32_t(i) * 16; };
  const auto restart = [&](uint32_t name) { g.Call(fn::f_821F6FF8, g.L32(self + kUhTimeline), kZero, name); };
  const auto select = [&](uint32_t mode, uint32_t name) {
    g.Call(fn::f_821F7720, g.L32(self + kUhTimeline), mode, name);
  };
  const auto put_old_face = [&](int32_t i, uint32_t node_field) {
    g.Call(fn::Icons_Lookup, kFirstFrame, g.L32(word(kFaceBefore, i)), image);
    g.Call(fn::f_821FE270, g.L32(node_field), image);
  };
  const auto moving = [&] { g.S32(self + kUhAnimating, 1); };
  const auto changed = [&](int32_t i) { return g.L32(word(kUnitNow, i)) != g.L32(word(kUnitBefore, i)); };
  const auto same_as_left = [&](int32_t i) {  // two turns of one unit side by side
    return i > 0 && g.L32(word(kUnitNow, i)) == g.L32(word(kUnitNow, i - 1));
  };
  const auto finish = [&] { g.Call(fn::f_821FDB18, image); };

  const int32_t shown = std::min(count, kMax);
  if (g.LS32(self + kShown) == shown) {
    bool same = true;
    for (int32_t i = 0; i < shown && same; ++i)
      same = g.L32(word(kShownUnits, i)) == g.L32(units + uint32_t(i) * 4);
    if (same) return finish();
  }
  const uint32_t count_before = g.L32(self + kCount);
  g.S32(self + kShown, uint32_t(shown));
  g.S32(self + kCount, uint32_t(count));
  g.S32(self + kCountBefore, count_before);
  for (int32_t i = 0; i < kMax; ++i) {
    g.S32(word(kShownUnits, i), i < g.LS32(self + kShown) ? g.L32(units + uint32_t(i) * 4) : 0);
    if (i > 0 && count <= i) Show(g, Child(g, Child(g, g.L32(self), 0), uint32_t(i)), false);
  }
  for (int32_t i = 0; i < kMax; ++i) {
    const uint32_t unit = i < count ? g.L32(units + uint32_t(i) * 4) : 0;
    g.S32(word(kFaceBefore, i), g.L32(word(kFaceNow, i)));
    g.S32(word(kUnitBefore, i), g.L32(word(kUnitNow, i)));
    g.S32(word(kFaceNow, i), unit ? g.Call(fn::BattleUnit_CharId, unit) : kNone);
    g.S32(word(kUnitNow, i), unit ? g.Call(fn::BattleUnit_RecordCharId, unit) : kNone);
    g.Call(fn::UHBoard_SetFace, self, i, unit);
  }

  const int32_t before = g.LS32(self + kCountBefore), now = g.LS32(self + kCount);
  if (before == 0) {
    select(kPlayIn, slot(g.LS32(self + kShown) - 1));
    return finish();
  }

  if (now == before || (now > before && before >= kMax)) {  // the next turn
    for (int32_t i = 0; i < g.LS32(self + kShown); ++i) {
      if (changed(i)) {
        if (now == before) {
          restart(slot(i));
          g.S32(word(kUhSlotDone, i), 0);
        } else {
          g.S32(word(kUhSlotDone, i), 0);
          restart(slot(i));
        }
        if (i == 0) {
          put_old_face(0, self + kMask);
          if (now > before) g.S32(self + kUhMaskDone, 0);
          restart(kStrUhMask);
          if (now == before) g.S32(self + kUhMaskDone, 0);
        }
        moving();
      } else if (now == before && same_as_left(i)) {
        restart(slot(i));
        g.S32(word(kUhSlotDone, i), 0);
        moving();
      }
    }
    return finish();
  }

  if (now + 1 == before) {  // one left the order
    if (g.LS32(self + kShown) < kMax) select(kPlayIn, slot(g.LS32(self + kShown) - 1));
    bool found = false;
    for (int32_t i = 0; i < g.LS32(self + kShown); ++i) {
      if (changed(i)) {
        if (!found) {
          found = true;
          g.S32(word(kUhMaskSlotDone, i), 0);
          restart(mask(i));
          put_old_face(i, word(kMaskNodes, i));
        }
        g.S32(word(kUhSlotDone, i), 0);
        restart(slot(i));
        moving();
      } else if (same_as_left(i)) {
        restart(slot(i));
        g.S32(word(kUhSlotDone, i), 0);
        moving();
      }
    }
    const int32_t last = g.LS32(self + kShown);
    if (!found && last < kMax) {
      g.S32(word(kUhMaskSlotDone, last), 0);
      restart(mask(last));
      put_old_face(last, word(kMaskNodes, last));
      moving();
    }
    return finish();
  }

  if (now < before) {  // several left it
    if (g.LS32(self + kShown) < kMax) select(kPlayIn, slot(g.LS32(self + kShown) - 1));
    const int32_t olds = std::min(g.LS32(self + kCountBefore), kMax);
    const int32_t news = std::min(g.LS32(self + kCount), kMax);
    for (int32_t i = 0; i < olds; ++i) {
      const uint32_t unit = g.L32(word(kUnitBefore, i));
      bool stays = false;
      for (int32_t j = 0; j < news && !stays; ++j) stays = g.L32(word(kUnitNow, j)) == unit;
      if (!stays) {
        g.S32(word(kUhMaskSlotDone, i), 0);
        restart(mask(i));
        put_old_face(i, word(kMaskNodes, i));
      } else if (!changed(i) && !same_as_left(i)) {
        continue;
      }
      g.S32(word(kUhSlotDone, i), 0);
      restart(slot(i));
      moving();
    }
    return finish();
  }

  const int32_t last = std::min(now, kMax) - 1;  // it grew
  select(kPlayIn, slot(last));
  restart(slot(last));
  g.S32(word(kUhSlotDone, last), 0);
  for (int32_t i = g.LS32(self + kCountBefore) - 1; i < last; ++i) {
    select(kPlayMove, slot(i));
    restart(slot(i));
    g.S32(word(kUhSlotDone, i), 0);
  }
  moving();
  finish();
}

// --- The unit info panel (status and target panels) ---------------------------------------------------

// (node, panel): the callback of the panel's text node: its children 0..11 are the name, the element's
// icon, and level, HP and SP with their labels, the first row aligned another way than the figures.
void Native_UnitInfoPanel_DrawLabels(Env g) {
  const uint32_t node = g.ctx.r3.u32, panel = g.ctx.r4.u32;
  Frame frame(g, 0x700);
  enum { kName, kElement, kLevelLabel, kLevel, kHpLabel, kHp, kSlash, kMaxHp, kSpLabel, kSp, kSlash2, kMaxSp, kParts };
  constexpr uint32_t kStrSlash = 0x82002794u;  // L"/"
  constexpr uint32_t kLeft = 16, kRight = 17, kIconElement = 1;
  const uint32_t rect = frame.At(0x50), number = frame.At(0x60), image = frame.At(0x260);
  const uint32_t unit = g.L32(panel + kInfoUnit);
  uint32_t value = 0;  // each part without a number of its own still formats the last one
  PutVector(g, rect, 0.0f, 0.0f, 0.0f, 0.0f);
  for (uint32_t i = 0; i < kParts; ++i) {
    const uint32_t child = Child(g, node, i);
    if (child == 0) continue;
    g.Call(fn::f_821FFC88, child, rect);
    const uint32_t align = i < kHp || i == kSpLabel ? kLeft : kRight;
    uint32_t text = number;
    switch (i) {
      case kName: {
        const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
        text = g.Call(fn::f_820C9368, texts, g.Call(fn::BattleUnit_CharId, unit));
        break;
      }
      case kLevelLabel: text = Text(g, 0x2726); break;
      case kHpLabel: text = Text(g, 0x2727); break;
      case kSpLabel: text = Text(g, 0x2728); break;
      case kSlash:
      case kSlash2: text = kStrSlash; break;
      case kLevel: value = g.Call(fn::BattleUnit_Level, unit); break;
      case kHp: value = g.L32(unit + kUnitHp); break;
      case kMaxHp: value = g.L32(unit + kUnitMaxHp); break;
      case kSp: value = g.L32(unit + kUnitSp); break;
      case kMaxSp: value = g.L32(unit + kUnitMaxSp); break;
      default: break;
    }
    g.Call(fn::swprintf_, number, kFormatInt, value);
    if (i == kElement) {
      g.Call(fn::f_821FDF08, image);
      const uint32_t icons = g.L32(g.Call(fn::GlobalManager_Get) + 0x114);
      const uint32_t element = g.Call(fn::BattleUnit_Element, unit);
      g.Call(fn::IconManager_ApplyIcon, icons, kIconElement, element, image, 0u);
      g.Call(fn::Sprite_DrawInRect, rect, image, kWhite, 0u, -1.0f, -1.0f);
      g.Call(fn::f_821FDB18, image);
    } else {
      g.Call(fn::Text_DrawMultilineInRect, rect, text, kWhite, 0u, align, kZero);
    }
  }
  g.Virtual(node, 0x3C);
}

// (panel, root): the text node (child 0) with the callback above, the gauges on children 1 and 2, and the
// five numbers on the text node's children 20..24.
void Native_UnitInfoPanel_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32, root = g.ctx.r4.u32;
  Frame frame(g, 0x80);
  constexpr uint32_t kDrawLabels = 0x820EBDE0u, kBarSize = 0x2C, kBarKind = 0x20, kNumbers = 0x60;
  g.S32(self, root);
  const uint32_t labels = Child(g, root, 0);
  g.S32(self + 4, labels);
  g.S32(labels + kNodeContext, self);
  g.S32(labels + kNodeCallback, kDrawLabels);
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t bar = self + kInfoHpBar + i * kBarSize;
    g.Call(fn::LightBar_Attach, bar, Child(g, g.L32(self), i + 1));
    g.S32(bar + kBarKind, i);
  }
  for (uint32_t i = 0; i < 5; ++i) {
    const uint32_t node = Child(g, g.L32(self + 4), i + 20);
    if (node == 0) continue;
    const uint32_t style = i == 2 || i == 4 ? 16 : 18;
    g.Call(fn::UINumber_Attach, self + kNumbers + i * kNumberSize, node, style, kNone);
  }
}

// --- The command wheel ----------------------------------------------------------------------------------
// +0 its group, +4..+18 the nodes of the A, B, Y, X, LB and RB buttons, +1C Group_ButtonLR, +20
// Group_ButtonState, +24 0_DUMMY_StateText, +28 six button slots of 0x1C bytes.

void Native_CommandWheel_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  static constexpr uint32_t kButtons[6] = {
      0x820027F8u,  // "0_DUMMY61112"
      0x820027E8u,  // "0_DUMMY61111"
      0x820027DCu,  // "0_DUMMY611"
      0x820027D0u,  // "0_DUMMY6111"
      0x8200230Cu,  // "0_DUMMY6"
      0x82002300u,  // "0_DUMMY61"
  };
  g.S32(self, FindHudGroup(g, 0x82002808u));  // "Group5"
  for (uint32_t i = 0; i < 6; ++i) g.S32(self + 4 + i * 4, FindChild(g, g.L32(self), kButtons[i]));
  g.S32(self + 0x1C, FindChild(g, g.L32(self), 0x820027C0u));  // "Group_ButtonLR"
  g.S32(self + 0x20, FindChild(g, g.L32(self), 0x820027ACu));  // "Group_ButtonState"
  g.S32(self + 0x24, FindChild(g, g.L32(self), 0x82002798u));  // "0_DUMMY_StateText"
}

// (wheel, rectangle, slot): a button's label by the slot's kind: 1 a text (+8), 2 an element's icon (+C),
// 4 a count and its kind (+10, +12), 8 a face (+14), none the text 1000; grey unless +4. A mixed kind draws
// its icon or count (when there is one) in the right half and the face or text in the left, or in the whole.
void Native_CommandWheel_DrawButton(Env g) {
  const uint32_t self = g.ctx.r3.u32, rect = g.ctx.r4.u32, slot = g.ctx.r5.u32;
  Frame frame(g, 0x510);
  constexpr uint32_t kText = 1, kIcon = 2, kCount = 4, kFace = 8, kSlotSize = 0x1C, kNoElement = 6;
  constexpr uint32_t kRed = 0xFFFF0000u, kRight = 17;
  const uint32_t half = frame.At(0x60), part = frame.At(0x80), image = frame.At(0xA0);
  const auto colour = [&] { return g.L32(slot + 4) ? kWhite : kGrey; };
  g.Call(fn::f_821FDF08, image);
  const uint32_t kind = g.L32(slot);
  switch (kind) {
    case 0:
      g.Call(fn::Text_DrawMultilineInRect, rect, Text(g, 1000), kGrey, 0u, kRight, kZero);
      break;
    case kText:
      g.Call(fn::Text_DrawMultilineInRect, rect, g.L32(slot + 8), colour(), 0u, kRight, kZero);
      break;
    case kIcon: {
      const uint32_t tint = colour();
      const uint32_t icon = g.Call(fn::Icons_Lookup, 1u, g.L32(slot + 0xC), image);
      g.Call(fn::Sprite_DrawInRect, rect, icon, tint, kRight, -1.0f, -1.0f);
      break;
    }
    case kCount: {
      const uint32_t tint = colour();
      const uint32_t x = frame.At(0x70), y = frame.At(0x74), height = frame.At(0x78), width = frame.At(0x7C);
      g.Call(fn::Icon_GetSize5, width, height, kOne);
      g.Call(fn::Align_InRect, rect, g.LF(width), g.LF(height), kRight, x, y);
      const float left = g.LF(x) + 5.0f;
      g.Call(fn::Icon_DrawType5WithOverlay, left, g.LF(y), g.LS16(slot + 0x10), g.LS8(slot + 0x12), tint, 0u, kOne);
      break;
    }
    case kFace: {
      const uint32_t tint = g.L32(slot + 0x18) == 0 ? kRed : colour();
      const uint32_t face = g.Call(fn::Icons_Lookup, 0u, g.L32(slot + 0x14), image);
      g.Call(fn::Sprite_DrawInRect, rect, face, tint, kRight, 32.0f, 32.0f);
      break;
    }
    default: {
      g.Call(fn::memcpy_, part, slot, kSlotSize);
      const float x = g.LF(rect), y = g.LF(rect + 4), height = g.LF(rect + 0xC);
      const float width = g.LF(rect + 8) * kHalf;
      PutVector(g, half, x + width, y, width, height);
      const uint32_t right = kind & kIcon ? kIcon : kind & kCount ? kCount : 0;
      const bool split = (right == kIcon && g.L32(slot + 0xC) != kNoElement) ||
                         (right == kCount && g.LS16(slot + 0x10) != 0);
      if (split) {
        g.S32(part, right);
        g.Call(fn::CommandWheel_DrawButton, self, half, part);
        const float left_width = g.LF(rect + 8) * kHalf;
        PutVector(g, half, g.LF(rect), g.LF(rect + 4), left_width, g.LF(rect + 0xC));
      } else {
        for (uint32_t i = 0; i < 16; i += 4) g.S32(half + i, g.L32(rect + i));
      }
      const uint32_t kinds = g.L32(slot);
      const uint32_t left = kinds & kText ? kText : kinds & kFace ? kFace : 0;
      if (left != 0) {
        g.S32(part, left);
        g.Call(fn::CommandWheel_DrawButton, self, half, part);
      }
      break;
    }
  }
  g.Call(fn::f_821FDB18, image);
}

// The six labels on their buttons; LB's and RB's only while Group_ButtonLR shows.
void Native_CommandWheel_DrawButtons(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  const uint32_t rect = frame.At(0x50);
  PutVector(g, rect, 0.0f, 0.0f, 0.0f, 0.0f);
  for (uint32_t i = 0; i < 6; ++i) {
    if (i >= 4 && g.L32(g.L32(self + 0x1C) + kNodeVisible) == 0) continue;
    const uint32_t node = g.L32(self + 4 + i * 4);
    PutVector(g, rect, g.LF(node + kNodeX), g.LF(node + kNodeY), g.LF(node + kNodeWidth), g.LF(node + kNodeHeight));
    g.Call(fn::CommandWheel_DrawButton, self, rect, self + 0x28 + i * 0x1C);
  }
}

// --- The counter panel: two counters of 0xB8 bytes from +20 ---------------------------------------------

namespace {
constexpr uint32_t kCounters = 0x20, kCounterStride = 0xB8;
}  // namespace

void Native_CounterPanel_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x70);
  for (uint32_t i = 0; i < 2; ++i) g.Call(fn::UIGhost_AgeHistory, self + kCounters + i * kCounterStride, dt);
}

void Native_CounterPanel_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  for (uint32_t i = 2; i-- > 0;) g.Call(fn::UIGhost_Destructor, self + kCounters + i * kCounterStride);
}

void Native_CounterPanel_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  for (uint32_t i = 0; i < 2; ++i) g.Call(fn::UIGhost_Constructor, self + kCounters + i * kCounterStride);
  g.Ret(self);
}

// --- The turn panel ---------------------------------------------------------------------------------------
// +0 two labels {node, text, .., kind}, +20 the turn shown, +24 the last turn, +28 its text, +70 the group,
// +74 the arrow, +78 the bar it runs along, +7C the number of turns.

// (panel, turn)
void Native_TurnPanel_SetBarTurn(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t turn = g.ctx.r4.s32;
  Frame frame(g, 0x70);
  if (turn == g.LS32(self + 0x20)) return;
  g.Call(fn::swprintf_, self + 0x28, kFormatInt, turn);
  g.S32(self + 0x20, uint32_t(turn));
  const uint32_t bar = g.L32(self + 0x78);
  const float left = g.LF(bar + kNodeX), right = g.LF(bar + kNodeWidth) + left;
  const double x = g.CallF(fn::f_821754C8, left, right, Ratio(turn, g.LS32(self + 0x24)));
  g.SF(g.L32(self + 0x74) + kNodeX, float(x));
}

void Native_TurnPanel_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  for (uint32_t i = 0; i < 2; ++i) {
    for (uint32_t k = 0; k < 12; k += 4) g.S32(self + i * 0x10 + k, 0);
    g.S32(self + i * 0x10 + 12, kNone);
  }
  g.S32(self + 0x20, kNone);
  ClearNumber(g, self + 0x7C);
  g.Ret(self);
}

void Native_TurnPanel_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  static constexpr uint32_t kLabels[2] = {0x820022DCu, 0x820022D0u};  // "0_DUMMY4", "0_DUMMY41"
  g.S32(self + 0x70, FindHudGroup(g, 0x82002604u));                   // "Group3"
  g.S32(self + 0x74, FindChild(g, g.L32(self + 0x70), 0x82002838u));  // "Mbar_arrow"
  g.S32(self + 0x78, FindChild(g, g.L32(self + 0x70), 0x82002824u));  // "Mbar_arrow_range"
  for (uint32_t i = 0; i < 2; ++i) g.S32(self + i * 0x10, FindChild(g, g.L32(self + 0x70), kLabels[i]));
  g.S32(self + 4, Text(g, 0x2767));
  g.S32(self + 0x14, self + 0x28);
  g.S32(self + 0x18, 2);
  g.Call(fn::TurnPanel_SetBarTurn, self, 0u);
  const uint32_t number = FindChild(g, g.L32(self + 0x70), 0x82002818u);  // "num_turn"
  g.Call(fn::UINumber_Attach, self + 0x7C, number, 18u, kNone);
}

// --- The status panel: the info panel of the unit whose turn it is, its action points and its level -------
// +F0 action points a bar, +100 the AP bars' group, +104 the AP gauge (+108 its value, in bars), +114 two
// bars of 0xF8 bytes, +304 the level.

namespace {
constexpr uint32_t kInfoNumbers = 0x60, kInfoBarSize = 0x2C;
constexpr uint32_t kApPerBar = 0xF0, kApGroup = 0x100, kApGauge = 0x104, kApBars = 0x114, kStatusLevel = 0x304;
constexpr uint32_t kUnitAp = 0x190;
constexpr uint32_t kFillBarSize = 0xF8, kFillBarVtable = 0x8200286Cu, kFillBarClip = 0x84, kNodeTimeline = 0xC;
}  // namespace

void Native_UnitInfoPanel_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  for (uint32_t i = 5; i-- > 0;) g.S32(self + kInfoNumbers + i * kNumberSize, kNumberBaseVtable);
  for (uint32_t i = 2; i-- > 0;) g.Call(fn::LightBar_dtor, self + kInfoHpBar + i * kInfoBarSize);
}

void Native_StatusPanel_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xA0);
  const uint32_t name = frame.At(0x50);
  const uint32_t group = FindHudGroup(g, 0x8200260Cu);     // "Group2"
  g.S32(self + kApGroup, FindHudGroup(g, 0x82002864u));    // "Group7"
  for (uint32_t i = 0; i < 2; ++i) {
    g.Call(fn::sprintf_, name, 0x82002850u, i + 1);  // "clip_apbarin_%02d"
    g.Call(fn::UIFollow_Attach, self + kApBars + i * kFillBarSize, FindChild(g, g.L32(self + kApGroup), name));
  }
  g.Call(fn::UINumber_Attach, self + kStatusLevel, FindChild(g, group, 0x82002844u), 18u, kNone);  // "num_level"
  g.Call(fn::UnitInfoPanel_Build, self, group);
}

// (panel, unit): with the AP gauge at once at the unit's points, in whole pairs of bars.
void Native_StatusPanel_SetUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x70);
  g.Call(fn::UnitInfoPanel_SetUnit, self, unit);
  const int32_t points = g.LS32(g.L32(self + kInfoUnit) + kUnitAp);
  const int32_t full = g.LS32(self + kApPerBar) * 2;
  g.Call(fn::FloatTween_SetTarget, self + kApGauge, float(points / full), 1u);
}

void Native_StatusPanel_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x80);
  if (g.L32(self + kInfoUnit) == 0) return;
  g.Call(fn::UnitInfoPanel_Update, self, dt);
  const int32_t full = g.LS32(self + kApPerBar) * 2;
  g.Call(fn::FloatTween_SetTarget, self + kApGauge, Ratio(g.LS32(g.L32(self + kInfoUnit) + kUnitAp), full), 0u);
  g.Call(fn::FloatTween_Step, self + kApGauge, dt);
}

void Native_StatusPanel_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xA0);
  if (g.L32(self + kInfoUnit) == 0) return;
  float left = g.LF(self + kApGauge + 4);  // half a unit a bar
  for (uint32_t i = 0; i < 2; ++i) {
    float fill = left * 2.0f;
    if (!(fill < kOne)) fill = kOne;
    g.Call(fn::UIFollow_UpdateTransform, self + kApBars + i * kFillBarSize, fill, kOne);
    const float rest = left - kHalf;
    left = rest >= 0.0f ? rest : 0.0f;
  }
  g.S32(self + kStatusLevel + 0xC, g.Call(fn::BattleUnit_Level, g.L32(self + kInfoUnit)));
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(self));
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(self + kApGroup));
}

void Native_UnitInfoPanel_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  g.S32(self, 0);
  g.S32(self + 4, 0);
  for (uint32_t i = 0; i < 2; ++i) g.Call(fn::LightBar_ctor, self + kInfoHpBar + i * kInfoBarSize);
  for (uint32_t i = 0; i < 5; ++i) ClearNumber(g, self + kInfoNumbers + i * kNumberSize);
  g.S32(self + kInfoUnit, 0);
  g.Ret(self);
}

namespace {

// A fill bar (0xF8 bytes): a UI node with a second one at +84 for the clipped part.
void MakeFillBar(Env g, uint32_t bar) {
  g.Call(fn::UIGhostChild_Constructor, bar);
  g.S32(bar, kFillBarVtable);
  g.Call(fn::f_822017B8, bar + kFillBarClip);
}
// A node's timeline released and the node back to its base.
void DestroyNode(Env g, uint32_t node) {
  g.Call(fn::f_82201660, node + kNodeTimeline);
  g.S32(node, kNumberBaseVtable);
}
void DestroyFillBar(Env g, uint32_t bar) {
  g.Call(fn::f_82201660, bar + kFillBarClip);
  DestroyNode(g, bar);
}

}  // namespace

void Native_StatusPanel_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  g.S32(self + kStatusLevel, kNumberBaseVtable);
  for (uint32_t i = 2; i-- > 0;) DestroyFillBar(g, self + kApBars + i * kFillBarSize);
  g.Call(fn::UnitInfoPanel_dtor, self);
}

void Native_StatusPanel_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  g.Call(fn::UnitInfoPanel_ctor, self);
  g.Call(fn::FloatTween_Reset, self + kApGauge);
  for (uint32_t i = 0; i < 2; ++i) MakeFillBar(g, self + kApBars + i * kFillBarSize);
  ClearNumber(g, self + kStatusLevel);
  g.Ret(self);
}

// --- The dragon panel: the dragon gauge with its level, and the row of pips -------------------------------
// The gauge: +18 its own node (+20 the layout node), +24 the effect, glow nodes of 0x80 bytes at +138, +1B8,
// +238 (four segments), +438 and +4B8, numbers at +538, +554 and +570, +58C the level, +590 the pulse, +594
// the level animation's time and +598 its length.
// The pips: +8 their node, +C eight fill bars, +7CC eight glow nodes, +BCC the points, +BD0 the most there
// can be (100 a pip), +BD4 the pulse.

namespace {

constexpr uint32_t kGlowSize = 0x80, kGlowVtable = 0x82002878u;
constexpr uint32_t kGaugeNode = 0x18, kGaugeLayout = 0x20, kGaugeEffect = 0x24, kGaugeBack = 0x138, kGaugeBody = 0x1B8;
constexpr uint32_t kGaugeSegments = 0x238, kGaugeGlow = 0x438, kGaugeGlow2 = 0x4B8;
constexpr uint32_t kGaugeNumber = 0x538, kGaugeNumber2 = 0x554, kGaugeNumber3 = 0x570;
constexpr uint32_t kGaugeLevel = 0x58C, kGaugePulse = 0x590, kGaugeAnimTime = 0x594, kGaugeAnimLength = 0x598;
constexpr uint32_t kPipBars = 0xC, kPipGlows = 0x7CC, kPips = 8;
constexpr uint32_t kSetTransform = 0x2C;  // UI node vtable slot: the whole matrix

}  // namespace

void Native_DragonGauge_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  for (const uint32_t number : {kGaugeNumber3, kGaugeNumber2, kGaugeNumber}) g.S32(self + number, kNumberBaseVtable);
  DestroyNode(g, self + kGaugeGlow2);
  DestroyNode(g, self + kGaugeGlow);
  for (uint32_t i = 4; i-- > 0;) DestroyNode(g, self + kGaugeSegments + i * kGlowSize);
  DestroyNode(g, self + kGaugeBody);
  DestroyNode(g, self + kGaugeBack);
  g.Call(fn::DragonEffect_dtor, self + kGaugeEffect);
  g.S32(self + kGaugeNode, kNumberBaseVtable);
}

void Native_DragonPips_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  for (uint32_t i = kPips; i-- > 0;) DestroyNode(g, self + kPipGlows + i * kGlowSize);
  for (uint32_t i = kPips; i-- > 0;) DestroyFillBar(g, self + kPipBars + i * kFillBarSize);
  g.S32(self, kNumberBaseVtable);
}

// (pips, node)
void Native_DragonPips_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32, node = g.ctx.r4.u32;
  Frame frame(g, 0x80);
  g.Call(fn::UINode_LinkParentChild, self, node);
  for (uint32_t i = 0; i < kPips; ++i) {
    g.Call(fn::UIFollow_Attach, self + kPipBars + i * kFillBarSize, Child(g, Child(g, g.L32(self + 8), i), 0));
    g.Call(fn::UINode_LinkParentChild, self + kPipGlows + i * kGlowSize, Child(g, Child(g, g.L32(self + 8), i), 1));
  }
}

void Native_DragonPips_SetVisibleCount(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t count = g.ctx.r4.s32;
  Frame frame(g, 0x80);
  for (uint32_t i = 0; i < kPips; ++i) Show(g, Child(g, g.L32(self + 8), i), int32_t(i) < count);
}

// The battle's units (+9FC, count +9F4) that are not out (flag 10000000).
void Native_Battle_CountActiveUnits(Env g) {
  constexpr uint32_t kUnitOut = 0x10000000u;
  const uint32_t state = g.L32(g.L32(kBattle) + 0xC);
  const uint32_t count = g.L32(state + 0x9F4);
  uint32_t active = 0;
  for (uint32_t i = 0; i < count; ++i)
    if (!(g.L32(g.L32(state + 0x9FC + i * 4) + 0x30) & kUnitOut)) ++active;
  g.Ret(active);
}

// (glow node, scale): the node +C scaled about the centre of its rectangle.
void Native_GlowNode_ApplyScale(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float scale = float(g.ctx.f1.f64);
  Frame frame(g, 0xB0);
  g.SF(frame.At(0xCC), scale);  // the argument's place in the caller's frame
  const uint32_t rect = g.Virtual(self, 8);
  ScaleAbout(g, self + 0xC, rect, scale, scale, frame.At(0x60), frame.At(0x70));
}

// Drawn once in full colour, then its own colour (+60..+6C) added on top.
void Native_GlowNode_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  const uint32_t source = frame.At(0x50), dest = frame.At(0x54), colour = frame.At(0x60);
  for (uint32_t i = 0; i < 16; i += 4) {
    g.S32(colour + i, g.L32(self + 0x60 + i));
    g.SF(self + 0x60 + i, 255.0f);
  }
  g.Call(fn::UINumber_Render, self);
  g.Call(fn::UINode_SetClipRect, self + 0xC, colour);
  g.Call(fn::GlowNode_ApplyScale, self, kOne);
  GetBlend(g, source, dest);
  SetBlend(g, kBlendSrcAlpha, kBlendOne);
  g.Call(fn::UINumber_Render, self);
  g.Call(fn::D3DDevice_SetRenderState_SrcBlend, g.L32(kDevice), g.L32(source));
  g.Call(fn::D3DDevice_SetRenderState_DestBlend, g.L32(kDevice), g.L32(dest));
  g.Virtual(g.L32(self + 0xC), kSetTransform, kIdentity, 0u);
}

// For the first half second of +110 the node once more, growing to three times its size and fading out.
void Native_DragonEffect_DrawFade(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xF0);
  const uint32_t faded = frame.At(0x50), colour = frame.At(0x60), matrix = frame.At(0x70);
  const uint32_t glow = self + 0xC, link = self + 0x18;
  const float part = g.LF(self + 0x110) * 2.0f;
  if (part > kOne) return;
  const uint32_t now = g.Virtual(g.L32(link), 4);
  for (uint32_t i = 0; i < 64; i += 8) g.S64(matrix + i, g.L64(now + i));
  for (uint32_t i = 0; i < 16; i += 4) {
    const uint32_t c = g.L32(self + 0x6C + i);
    g.S32(faded + i, c);
    g.S32(colour + i, c);
  }
  const float left = kOne - part;
  g.SF(faded + 12, left * g.LF(faded + 12));
  g.Call(fn::GlowNode_ApplyScale, glow, float(std::fma(double(part), 2.0, 1.0)));
  g.Call(fn::UINode_SetClipRect, link, faded);
  g.Call(fn::UINode_GetRootAndDispatch, glow);
  g.Virtual(g.L32(link), kSetTransform, matrix, 0u);
  g.Call(fn::UINode_SetClipRect, link, colour);
}

// (effect, dt): the first second of every four, the light (+98) runs from child 1 to child 2 of +8.
void Native_DragonEffect_UpdateSweep(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0xA0);
  const float part = PulseTime(g, self + 0x10C, dt);
  if (part < 0.0f || part > 0.25f) return;
  const uint32_t node = g.L32(self + 8);
  const float whole = g.LF(Child(g, node, 2) + kNodeWidth);
  const float way = whole - g.LF(Child(g, node, 1) + kNodeWidth);
  const float done = part * 4.0f;
  const uint32_t offset = frame.At(0x60);
  PutVector(g, offset, way * done, 0.0f, 0.0f, 0.0f);
  g.Virtual(g.L32(self + 0x98), 0x20, offset, 0u);
}

void Native_DragonGauge_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  g.Call(fn::f_821DDD10, self, 0u);
  g.S32(self + 0x1C, 0);
  g.S32(self + kGaugeLayout, 0);
  g.S32(self, 0x820028B0u);
  g.S32(self + kGaugeNode, 0x820028A4u);
  g.Call(fn::DragonEffect_ctor, self + kGaugeEffect);
  g.Call(fn::UIGhostChild_Constructor, self + kGaugeBack);
  g.Call(fn::UIGhostChild_Constructor, self + kGaugeBody);
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t segment = self + kGaugeSegments + i * kGlowSize;
    g.Call(fn::UIGhostChild_Constructor, segment);
    g.S32(segment, kGlowVtable);
  }
  g.Call(fn::UIGhostChild_Constructor, self + kGaugeGlow);
  g.Call(fn::UIGhostChild_Constructor, self + kGaugeGlow2);
  g.S32(self + kGaugeGlow2, kGlowVtable);
  for (const uint32_t number : {kGaugeNumber, kGaugeNumber2, kGaugeNumber3}) ClearNumber(g, self + number);
  g.SF(self + kGaugePulse, 0.0f);
  g.S32(self + kGaugeLevel, 0);
  g.Ret(self);
}

// (gauge, level 0..4): 0 shows the empty gauge, else the level's number (one and a half times as wide at
// 4) and that many segments. A higher level than before starts the effect with its sound.
void Native_DragonGauge_SetLevel(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t level = g.ctx.r4.s32;
  Frame frame(g, 0xC0);
  constexpr int32_t kMaxLevel = 4;
  constexpr uint32_t kCueLevelUp = 0x8200210Cu;  // "5020012"
  const uint32_t number = g.L32(self + 0x540);
  Show(g, number, level != 0);
  Show(g, Child(g, g.L32(self + kGaugeLayout), 2), level == 0);
  if (level != 0) {
    const uint32_t link = self + kGaugeGlow + 0xC;
    g.S32(self + 0x544, uint32_t(level - 1));
    if (level == kMaxLevel)
      ScaleAbout(g, link, g.L32(self + 0x540), 1.5f, 1.0f, frame.At(0x60), frame.At(0x70));
    else
      g.Virtual(g.L32(link), kSetTransform, kIdentity, 0u);
  }
  for (int32_t i = 0; i < kMaxLevel; ++i)
    for (const uint32_t first : {1u, 21u})
      Show(g, Child(g, Child(g, g.L32(self + kGaugeLayout), 1), first + uint32_t(i)), i < level);
  if (level > g.LS32(self + kGaugeLevel)) {
    g.SF(self + 0x134, 0.0f);
    g.Call(fn::Sf3Audio_PlayCue, g.L32(kSounds), kCueLevelUp, 0u, 0u);
  }
  g.S32(self + kGaugeLevel, uint32_t(level));
  g.Call(fn::DragonGauge_LoadLevelParam, self);
}

void Native_DragonPips_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  g.S32(self, 0x820028D0u);
  g.S32(self + 4, 0);
  g.S32(self + 8, 0);
  for (uint32_t i = 0; i < kPips; ++i) MakeFillBar(g, self + kPipBars + i * kFillBarSize);
  for (uint32_t i = 0; i < kPips; ++i) g.Call(fn::UIGhostChild_Constructor, self + kPipGlows + i * kGlowSize);
  g.S32(self + 0xBCC, 0);
  g.S32(self + 0xBD0, 0);
  g.SF(self + 0xBD4, 0.0f);
  g.Ret(self);
}

// (pips, dt): the glow of all eight, once every four seconds.
void Native_DragonPips_UpdateGlow(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0x80);
  const uint32_t colour = frame.At(0x50);
  const float glow = Bump(PulseTime(g, self + 0xBD4, dt));
  PutVector(g, colour, 255.0f, 255.0f, 255.0f, glow * 255.0f);
  for (uint32_t i = 0; i < kPips; ++i) g.Call(fn::UINode_SetClipRect, self + kPipGlows + i * kGlowSize + 0xC, colour);
}

// Children 3 and 0 of +8, then child 1's light added where child 0's rectangle lets it through.
void Native_DragonEffect_DrawClipped(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x140);
  const uint32_t dest = frame.At(0x50), clip = frame.At(0x60), source = frame.At(0x84);
  const uint32_t rect = frame.At(0x90), saved = frame.At(0xA0), quad = frame.At(0xD0);
  const uint32_t node = g.L32(self + 8);
  const auto draw_child = [&](uint32_t i) { g.Call(fn::UINode_GetRootAndDispatch, Child(g, node, i)); };
  draw_child(3);
  draw_child(0);
  g.Call(fn::f_821F50C8, g.L32(kUiDrawer), saved, 1u);
  g.Call(fn::f_821F5248, g.L32(kUiDrawer));
  g.S32(clip, 0x82001FC0u);
  for (uint32_t i = 4; i <= 0x20; i += 4) g.SF(clip + i, 0.0f);
  PutVector(g, rect, 0.0f, 0.0f, 0.0f, 0.0f);
  g.Call(fn::DrawQuad_Constructor, quad);
  const uint32_t bounds = g.Call(fn::f_821FFC88, node, rect);
  for (uint32_t i = 0; i < 16; i += 4) {
    const float v = g.LF(bounds + i);
    g.SF(clip + 4 + i, v);
    g.SF(clip + 0x14 + i, v);
  }
  g.Call(fn::DrawQuad_SetColor, quad, 255u, 255u, 255u, 255u);
  g.Call(fn::UIImage_DrawClipped, g.L32(kUiDrawer), clip, quad);
  g.Call(fn::f_821F52B8, g.L32(kUiDrawer));
  draw_child(0);
  g.Call(fn::f_821F5328, g.L32(kUiDrawer));
  GetBlend(g, source, dest);
  SetBlend(g, kBlendSrcAlpha, kBlendOne);
  draw_child(1);
  g.Call(fn::D3DDevice_SetRenderState_SrcBlend, g.L32(kDevice), g.L32(source));
  g.Call(fn::D3DDevice_SetRenderState_DestBlend, g.L32(kDevice), g.L32(dest));
  g.Call(fn::f_821F5198, g.L32(kUiDrawer), saved);
}

// (gauge, layout node)
void Native_DragonGauge_Build(Env g) {
  const uint32_t self = g.ctx.r3.u32, node = g.ctx.r4.u32;
  Frame frame(g, 0x90);
  constexpr uint32_t kDrawSegment = 0x820ED740u;  // DragonGauge_DrawSegmentAdditive
  const auto link = [&](uint32_t part, uint32_t to) { g.Call(fn::UINode_LinkParentChild, self + part, to); };
  link(kGaugeNode, node);
  link(kGaugeBody, Child(g, node, 1));
  g.Call(fn::UINumber_Attach, self + kGaugeNumber, Child(g, Child(g, node, 1), 11), 0u, kNone);
  link(kGaugeGlow2, self + kGaugeNumber);
  link(kGaugeGlow, self + kGaugeGlow2);
  for (uint32_t i = 0; i < 4; ++i) {
    link(kGaugeSegments + i * kGlowSize, Child(g, Child(g, node, 1), i + 1));
    const uint32_t light = Child(g, Child(g, g.L32(self + kGaugeLayout), 1), i + 21);
    g.S32(light + kNodeContext, self);
    g.S32(light + kNodeCallback, kDrawSegment);
  }
  const uint32_t points = Child(g, node, 3);
  g.Call(fn::UINumber_Attach, self + kGaugeNumber2, Child(g, points, 0), 18u, kNone);
  g.Call(fn::UINumber_Attach, self + kGaugeNumber3, Child(g, points, 2), 18u, kNone);
  g.Call(fn::DragonEffect_Link, self + kGaugeEffect, Child(g, node, 4));
  g.Call(fn::DragonGauge_SetLevel, self, 0u);
  Show(g, Child(g, node, 4), true);
}

// (gauge, dt): the segments' and the number's glow, in the middle two of every four seconds, and the
// level's own animation (RGDragonLevel_<level>), which repeats.
void Native_DragonLevel_Animate(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0xC0);
  const uint32_t scratch = frame.At(0x60);  // the colour, then the animation's name
  const float part = PulseTime(g, self + kGaugePulse, dt);
  float glow = 0.0f;
  if (!(double(part) < 0.25) && part < 0.75f) glow = Bump(float((double(part) - 0.25) * 2.0));
  const float alpha = glow * 127.5f;
  PutVector(g, scratch, 255.0f, 255.0f, 255.0f, alpha);
  const uint8_t light_alpha = uint8_t(int64_t(alpha));
  for (uint32_t i = 0; i < 4; ++i) {
    g.Call(fn::UINode_SetClipRect, self + kGaugeSegments + i * kGlowSize + 0xC, scratch);
    g.S8(Child(g, Child(g, g.L32(self + kGaugeLayout), 1), i + 21) + 0x40, light_alpha);
  }
  g.Call(fn::UINode_SetClipRect, self + kGaugeGlow2 + 0xC, scratch);

  float time = g.LF(self + kGaugeAnimTime) + dt;
  const float length = g.LF(self + kGaugeAnimLength);
  g.SF(self + kGaugeAnimTime, time);
  if (!(time < length)) {
    g.SF(self + kGaugeAnimTime, 0.0f);
    time = length;
  }
  g.Call(fn::sprintf_, scratch, 0x82002884u, g.L32(self + kGaugeLevel));  // "RGDragonLevel_%d"
  const uint32_t animation = g.Call(fn::f_821F6718, g.L32(kUiDrawer) + 0x190, scratch);
  g.Call(fn::f_821FF238, animation, time);
  g.Call(fn::DragonEffect_Update, self + kGaugeEffect, dt);
}

// (pips, dt): one pip a hundred points of the most (+BD0), filled by the points there are (+BCC), the full
// ones with their light.
void Native_LevelGauge_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0xC0);
  constexpr int32_t kPointsPerPip = 100;
  constexpr float kPerPoint = 0.01f;
  const int32_t points = g.LS32(self + 0xBCC), pips = g.LS32(self + 0xBD0) / kPointsPerPip;
  const int32_t full = points / kPointsPerPip;
  const float rest = float(points % kPointsPerPip) * kPerPoint;
  g.Call(fn::DragonPips_SetVisibleCount, self, pips);
  for (int32_t i = 0; i < pips; ++i) {
    const float fill = i < full ? kOne : i == full ? rest : kZero;
    g.Call(fn::UIFollow_UpdateTransform, self + kPipBars + uint32_t(i) * kFillBarSize, fill, kOne);
    Show(g, Child(g, Child(g, g.L32(self + 8), uint32_t(i)), 1), fill == kOne);
  }
  g.Call(fn::DragonPips_UpdateGlow, self, dt);
}

// (gauge, dt): the level, four for the full gauge (+560 of +57C).
void Native_DragonLevel_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x70);
  const int32_t most = g.LS32(self + 0x57C);
  float part = kZero;
  if (most > 0) part = Ratio(g.LS32(self + 0x560), most) * 4.0f;
  const int32_t level = ToInt(double(part));
  if (level != g.LS32(self + kGaugeLevel)) g.Call(fn::DragonGauge_SetLevel, self, level);
  g.Call(fn::DragonLevel_Animate, self, dt);
}

// --- The skill's description window: +0 its group, +4 ten parts of 0x58 bytes {node, hidden, count, kind of
// count, colour, text, text buffer} ------------------------------------------------------------------------

namespace {
constexpr uint32_t kInfoParts = 10, kInfoPartSize = 0x58;
}  // namespace

// (window, colour or -1 for each part's own)
void Native_SkillInfo_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32, colour = g.ctx.r4.u32;
  Frame frame(g, 0x80);
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(self));
  for (uint32_t i = 0; i < kInfoParts; ++i) {
    const uint32_t part = self + 4 + i * kInfoPartSize;
    if (g.L32(part + 4) != 0) continue;
    const uint32_t node = g.L32(part);
    if (const uint32_t kind = g.L32(part + 0xC)) {
      g.Call(fn::Icon_DrawType5WithOverlay, g.LF(node + kNodeX), g.LF(node + kNodeY), g.L32(part + 8), kind, colour, 0u, 0.625f);
    } else {
      uint32_t text = g.L32(part + 0x14);
      if (text == 0) text = part + 0x18;
      g.Call(fn::Text_DrawInRect, node, text, 0u, colour == kNone ? g.L32(part + 0x10) : colour);
    }
  }
}

// (window, group or 0 for the one of the page "Battle", layout "0000004")
void Native_SkillInfo_Load(Env g) {
  const uint32_t self = g.ctx.r3.u32, group = g.ctx.r4.u32;
  Frame frame(g, 0xA0);
  static constexpr uint32_t kNames[kInfoParts] = {
      0x8200230Cu,  // "0_DUMMY6"
      0x82002930u,  // "0_DUMMY62"
      0x82002920u,  // "0_icon_water"
      0x820023F8u,  // "0_DUMMY2"
      0x82002914u,  // "0_DUMMY6211"
      0x82002904u,  // "0_DUMMY62111"
      0x820028F8u,  // "0_DUMMY621"
      0x82002300u,  // "0_DUMMY61"
      0x820028ECu,  // "0_DUMMY6121"
      0x820027DCu,  // "0_DUMMY611"
  };
  g.S32(self, group ? group : FindChild(g, FindLayout(g, kStrBattle, 0x8200293Cu), kStrGroup));  // "0000004"
  for (uint32_t i = 0; i < kInfoParts; ++i)
    g.S32(self + 4 + i * kInfoPartSize, FindChild(g, g.L32(self), kNames[i]));
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
