// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// The world map screens, part 4: 8214B388..82150000. The Smithy (WSForge, [825E2160], about 0x77630
// bytes): the drawing of its list and side panels, and its update. The lists themselves are built in
// part 3; the small drawing helpers (Sc...) are from there too.
//
// The screen: a menu of six modes on the left (+76284: 0 improves a character's own weapon, 1..4
// forge an equipment category, 5 sells), the list of the mode's rows, and panels that slide in: the
// item's values (LB), who can equip it (LT), its materials (RT) and, for mode 0, the elements a
// weapon can be given (RB). Every sliding panel has a "moving" flag, set to start it and cleared when
// its animation ends, and an "open" flag that says which way it goes next.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C8CF8)  // Game_Money(game)
SF3_GUEST(sub_820C8D20)  // Game_AddMoney(game, amount)
SF3_GUEST(sub_820C9028)  // Roster_GetStatus(game, character key): a roster entry
SF3_GUEST(sub_820C95E0)  // ItemName(game, id): a wide string
SF3_GUEST(sub_820CA4F0)  // Inventory_AddItem(inventory, id, count)
SF3_GUEST(sub_820CA5A8)  // (inventory, id): the slot's "new" flag
SF3_GUEST(sub_820CA5E0)  // (inventory, id, value): sets the slot's "new" flag
SF3_GUEST(sub_820D76E8)  // MsgBox_SetSelected(box, index)
SF3_GUEST(sub_820D8D38)  // MsgBoxManager_OpenV(manager, choices, texts, callback, owner, title): the box
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(x, y, icon, mark, level, colour, 0)
SF3_GUEST(sub_820E4648)  // (x, y, ability record, 0, colour, 1): draws an ability's text
SF3_GUEST(sub_820EEAF0)  // (skill text block, colour): draws a skill's text
SF3_GUEST(sub_8212F340)  // ListCursor_UpdateVertical(cursor, f1 dt): nonzero when it moved
SF3_GUEST(sub_8212F4A0)  // ScrollList_Init(list, count, current, rows on screen, top)
SF3_GUEST(sub_8212F4E0)  // ScrollList_Next(list, 1)
SF3_GUEST(sub_8212F558)  // ScrollList_Prev(list, 1)
SF3_GUEST(sub_8212F5D0)  // ScrollList_ScrollFraction(list): f1
SF3_GUEST(sub_8212F618)  // ScrollList_HandleInput(list, f1 dt): 0x7FFFFFFF when it did not move
SF3_GUEST(sub_82130EB0)  // EventManager_RunAll(events)
SF3_GUEST(sub_82132250)  // MissionManager_RefreshStoryJobs(missions)
SF3_GUEST(sub_82148C68)  // WSForge_FreeCharIcons(forge)
SF3_GUEST(sub_82148DD8)  // WSForge_MarkCharsWhoCanEquip(forge, equipment id)
SF3_GUEST(sub_82148EE8)  // WSForge_LoadSelectedSkillInfo(forge)
SF3_GUEST(sub_82149068)  // WSForge_UpdateRowColors(forge)
SF3_GUEST(sub_821490F0)  // WSForge_BuildOwnedList(forge)
SF3_GUEST(sub_82149570)  // WSForge_BuildRecipeList(forge, mode)
SF3_GUEST(sub_82149C28)  // WSForge_BuildUpgradeList(forge): the rows of mode 0
SF3_GUEST(sub_8214A508)  // WSForge_BuildMaterialDetail(forge, element, value)
SF3_GUEST(sub_8214A9E8)  // WSForge_DrawItemPopup(forge)
SF3_GUEST(sub_8214ADD0)  // WSForge_DrawItemPopupCounts(forge)
SF3_GUEST(sub_8214B7A0)  // WSForge_DrawStatPanelForgeWeapon(forge)
SF3_GUEST(sub_8214C680)  // WSForge_DrawStatPanelForge(forge)
SF3_GUEST(sub_8214E688)  // WSForge_FormatMaterialTexts(forge)
SF3_GUEST(sub_8214FBD8)  // WSForge_ResetLists(forge)
SF3_GUEST(sub_82155910)  // WSMenu_ReturnToPhase(menu, phase)
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_82160168)  // (arrow): keeps its position as the start of a move
SF3_GUEST(sub_82160180)  // ArrowSystem_SetMoveSpeed(arrow, f1)
SF3_GUEST(sub_82160190)  // ArrowSystem_MoveTo(arrow, f1 x, f2 y, f3 time)
SF3_GUEST(sub_82160208)  // ArrowSystem_UpdateMove(arrow, f1 dt): nonzero while moving
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetTime(arrow, f1)
SF3_GUEST(sub_821602C8)  // ArrowSystem_AnimateIdle(arrow, f1 dt)
SF3_GUEST(sub_82179048)  // (drawer, r8 r9 colours, f1-f4 x, y, w, h): a bar
SF3_GUEST(sub_821F59E0)  // (UI scene, layer name, group name): draws that group
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scene, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821F66C8)  // UIAnimSet: the layer with that number
SF3_GUEST(sub_821F6FF8)  // UIAnimSet_SetTime(set, r5 name, f1)
SF3_GUEST(sub_821F7050)  // UIAnimSet: (set, name) puts an animation at its end
SF3_GUEST(sub_821F70F8)  // UIAnimSet: (set, r5 name, f1) sets the animation's y offset
SF3_GUEST(sub_821F7150)  // UIAnimSet_Step(set, r5 name, r6 backwards, f1 dt): nonzero while moving
SF3_GUEST(sub_821F7720)  // UIAnimSet: (set, layer number, name) picks the layer an animation runs on
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_82202190)  // UIScene: draws a layer's backdrop
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220A650)  // rand
SF3_GUEST(sub_8220A7E0)  // wcsncpy
SF3_GUEST(sub_8220B288)  // wcscpy
#undef SF3_GUEST

namespace {

// The Smithy's fields.
namespace SdForge {
constexpr uint32_t kPhase = 0x10, kNextPhase = 0x14;  // see SdPhase
constexpr uint32_t kBox = 0x20, kAnswer = 0x24;       // the open message box; its answer (1 yes, 2 no)
constexpr uint32_t kDealMode = 0x2C;                  // the mode of the last deal
constexpr uint32_t kRows = 0x70, kRowsSize = 0x389A0;          // 840 rows, see SdRow
constexpr uint32_t kOwned = 0x720D0, kOwnedSize = 0x41A0;      // the owned items
constexpr uint32_t kModeCursor = 0x76280, kMode = 0x76284;     // the cursor of the mode menu
constexpr uint32_t kList = 0x76290, kSelected = 0x76294;       // the scroll list: its current row,
constexpr uint32_t kListTop = 0x762A4, kListLine = 0x762A8;    // top row, the cursor's line on screen
constexpr uint32_t kListPlace = 0x76298;                       // (its +8, the count)
constexpr uint32_t kSavedSelected = 0x762B4, kSavedTop = 0x762B8, kSavedCount = 0x762BC;  // before a sale
constexpr uint32_t kComment = 0x762F0;           // the smith's line
constexpr uint32_t kModeNames = 0x762F4;         // six texts
constexpr uint32_t kTitle = 0x7631C;
constexpr uint32_t kMaterialNames = 0x76310;     // for each of the three materials: its name,
constexpr uint32_t kMaterialKinds = 0x76330;     // its icon,
constexpr uint32_t kMaterialOwned = 0x7633C;     // how many are owned and needed as text (0x10 each)
constexpr uint32_t kMaterialNeeded = 0x7636C;
constexpr uint32_t kMoneyText = 0x7639C;
constexpr uint32_t kMaterialColours = 0x763AC;   // and its colour (0: no such material)
constexpr uint32_t kMoney = 0x763B8, kRowCount = 0x763BC, kOwnedCount = 0x763C0;
constexpr uint32_t kElementColours = 0x763C4;    // for each of the six elements: white if it can be given,
constexpr uint32_t kElementCounts = 0x763DC;     // how many of its crystal are owned,
constexpr uint32_t kCrystalColours = 0x763F4;    // the colour of its cost line,
constexpr uint32_t kPriceColour = 0x7640C;       // (the seventh: of the price)
constexpr uint32_t kCrystalNames = 0x76410;      // the crystal's name
constexpr uint32_t kElementNames = 0x76428;      // and its own
constexpr uint32_t kNoElementText = 0x76440, kPriceText = 0x76448;
constexpr uint32_t kElement = 0x7644C;           // the element cursor, 6 on "none"
constexpr uint32_t kChosenElement = 0x76450, kChosenCrystal = 0x76454;
constexpr uint32_t kRoot = 0x76458;              // the screen's UI root
constexpr uint32_t kBoardRoots = 0x76464;        // the list board's roots: mode 0, the other modes
constexpr uint32_t kSkillText = 0x764A0;         // the selected item's skill text block
constexpr uint32_t kDetailRoot = 0x7685C;        // UI root of the value panel
constexpr uint32_t kHasAbility = 0x76864, kHasSkill = 0x76868;  // what the selected item gives
constexpr uint32_t kOnPlainItem = 0x76874;       // the selected row cannot be worn
constexpr uint32_t kHasOldAbility = 0x76878;     // the same for the weapon before it is improved
constexpr uint32_t kAbility = 0x7687C, kOldAbility = 0x76880;
constexpr uint32_t kModeX = 0x76888, kModeY = 0x7688C, kModeStep = 0x768A0;  // arrow positions: the mode menu,
constexpr uint32_t kListX = 0x76890, kListY = 0x76894, kListStep = 0x768A4;  // the list
constexpr uint32_t kElementX = 0x76898, kElementY = 0x7689C, kElementStep = 0x768A8;  // and the elements
constexpr uint32_t kArrow = 0x768AC;
constexpr uint32_t kMenuSet = 0x768B0;           // animation sets: the mode menu,
constexpr uint32_t kBoardSets = 0x768B4;         // the list board (mode 0, the other modes),
constexpr uint32_t kDetailSet = 0x768BC;         // the value panel,
constexpr uint32_t kCharSet = 0x768C0;           // who can equip it,
constexpr uint32_t kSkillSet = 0x768C4;          // the skill text,
constexpr uint32_t kMaterialSet = 0x768C8;       // the materials
constexpr uint32_t kElementSet = 0x768CC;        // and the elements
constexpr uint32_t kMenuLayer = 0x768D0, kBoardLayers = 0x768D4;  // the layers last drawn
constexpr uint32_t kCharLayer = 0x768DC, kPanelLayer = 0x768E0;
constexpr uint32_t kOldMode = 0x768EC, kNewMode = 0x768F0;
constexpr uint32_t kBoardSwapping = 0x76900;     // moving flags: the board after a change of mode,
constexpr uint32_t kBoardMoving = 0x76904;       // the menu and the board,
constexpr uint32_t kArrowMoving = 0x76908;       // the arrow,
constexpr uint32_t kDetailMoving = 0x7690C;      // and the panels
constexpr uint32_t kCharMoving = 0x76910;
constexpr uint32_t kMaterialMoving = 0x76918;
constexpr uint32_t kElementMoving = 0x7691C;
constexpr uint32_t kArrowToElements = 0x76920;
constexpr uint32_t kBoardShown = 0x76924, kBoardKept = 0x76928;  // which board: 1 mode 0, 2 the others
constexpr uint32_t kDetailOpen = 0x76930, kMaterialOpen = 0x76934;
constexpr uint32_t kElementOpen = 0x76938;
constexpr uint32_t kConfirming = 0x7693C;        // the question about improving a weapon is asked
constexpr uint32_t kOldLayer = 0x76940, kNewLayer = 0x76944;  // the value panels' layer numbers
constexpr uint32_t kElementNode = 0x76948;       // the node the arrow starts at in the element panel
constexpr uint32_t kCharOpen = 0x7694C;
constexpr uint32_t kCharNode = 0x76A9C;
constexpr uint32_t kCharX = 0x773E8, kCharY = 0x773EC, kCharAlpha = 0x773F8;
constexpr uint32_t kPlayerName = 0x773FC;
constexpr uint32_t kTyped = 0x77424;             // the smith's line, typed out letter by letter:
constexpr uint32_t kTypedCount = 0x77624, kTypedTime = 0x77628;  // letters shown, time since the last
constexpr uint32_t kFieldsAt = 0x76280, kFieldsSize = 0x13B0;    // the fields after the lists
}  // namespace SdForge

// A row of the list, offsets from the screen + 0x114 * index. For mode 0 the "new" values are the
// improved weapon's and the "old" ones the weapon's as it is.
namespace SdRow {
constexpr uint32_t kSize = 0x114, kMax = 0x348;
constexpr uint32_t kId = 0x70, kName = 0x80, kCharacter = 0x88;
constexpr uint32_t kStats = 0x8C, kElements = 0xA4;        // six each
constexpr uint32_t kPrice = 0xC0, kLevel = 0xD8;
constexpr uint32_t kMaterials = 0xDC, kNeeded = 0xE8;      // three each: item ids, counts,
constexpr uint32_t kStates = 0xF8, kOwned = 0x104;         // 1 enough / 0 too few / 2 none, owned
constexpr uint32_t kColour = 0xF4;                         // white when it can be chosen
constexpr uint32_t kElementBase = 0x110;
constexpr uint32_t kKind = 0x11C;                          // 0 a weapon .. 7 a plain item
constexpr uint32_t kOldStats = 0x13C, kOldElements = 0x154;
constexpr uint32_t kOldLevel = 0x178;
constexpr uint32_t kFlash = 0x17C, kFlashAlpha = 0x180;    // the "new" mark fading out
}  // namespace SdRow

constexpr uint32_t kSdPlainItem = 7;       // SdRow::kKind of an item that cannot be worn
constexpr uint32_t kSdSell = 5;            // the last mode
constexpr uint32_t kSdNoElement = 6;       // the element cursor on "none"
constexpr int32_t kSdElementPrice = 3000;

// Names in the UI files.
constexpr uint32_t kSdBoard = 0x8200562C;      // "Board"
constexpr uint32_t kSdMoney = 0x820054B0;      // "Money"
constexpr uint32_t kSdMenu = 0x82005614;       // "Menu"
constexpr uint32_t kSdCharBoard = 0x82005620;  // "CharBoard"
constexpr uint32_t kSdForgeLayer = 0x8200551C; // "Forge"
constexpr uint32_t kSdGroup = 0x82001F28;      // "Group"
constexpr uint32_t kSdGroup2 = 0x8200260C;     // "Group2"
constexpr uint32_t kSdGroup3 = 0x82002604;     // "Group3": the values
constexpr uint32_t kSdGroup31 = 0x82004D38;    // "Group31": the old weapon's values
constexpr uint32_t kSdGroup4 = 0x82002A50;     // "Group4": the ability
constexpr uint32_t kSdGroup41 = 0x820054BC;    // "Group41": the old weapon's ability
constexpr uint32_t kSdGroup6 = 0x82002A48;     // "Group6": the skill
constexpr uint32_t kSdDummy11 = 0x82002290;    // "0_DUMMY11"
constexpr uint32_t kSdDummy111 = 0x82002284;   // "0_DUMMY111"
constexpr uint32_t kSdDummy1111 = 0x82002278;  // "0_DUMMY1111"

uint32_t SdRowAt(const u8* base, uint32_t forge) {
  return forge + Load32(base, forge + SdForge::kSelected) * SdRow::kSize;
}
// A field of the selected row.
uint32_t SdRowField(const u8* base, uint32_t forge, uint32_t field) {
  return Load32(base, SdRowAt(base, forge) + field);
}
// 0 for mode 0, 4 for the others: which of the two boards a pair of fields is about.
uint32_t SdBoard(const u8* base, uint32_t forge) { return Load32(base, forge + SdForge::kMode) == 0 ? 0 : 4; }

uint32_t SdLayer(PPCContext& ctx, u8* base, uint32_t set_at, uint32_t number) {
  return uint32_t(G(821F66C8, Load32(base, set_at), number));
}
// The colour of a layer (+0x30, its alpha first).
uint32_t SdColour(const u8* base, uint32_t layer) { return Load32(base, layer + 0x30); }
uint32_t SdFaded(uint32_t colour, uint32_t alpha_from) { return (colour & 0x00FFFFFF) | (alpha_from & 0xFF000000); }

// The panel's layer: found, kept in +768E0 and returned.
uint32_t SdPanelLayer(PPCContext& ctx, u8* base, uint32_t forge, uint32_t set, uint32_t number) {
  const uint32_t layer = SdLayer(ctx, base, forge + set, number);
  Store32(base, forge + SdForge::kPanelLayer, layer);
  return layer;
}
void W_SdPanelLayer(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + SdForge::kPanelLayer, 4});
}

// The "Forge" layer's group of that name, drawn and found.
uint32_t SdForgeGroup(PPCContext& ctx, u8* base, uint32_t name) {
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), kSdForgeLayer));
  return uint32_t(G(821F64F0, layer, name));
}
void SdDrawForgeGroup(PPCContext& ctx, u8* base, uint32_t name) {
  G(821F59E0, Load32(base, GM(ctx, base) + 0xE8), kSdForgeLayer, name);
}

// ================================================================================================
// The list and the mode menu
// ================================================================================================

// WSForge_DrawList(forge): the backdrop, in phase 1 the popup of the row, the mode menu (six names at
// "0_README", the bar on the current one, the title at "0_DUMMY3"), the smith's line as far as it is
// typed out (at most 255 letters) at "0_DUMMY", and, while the board slides in phase 1, the money.
void W_WSForge_DrawList(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t forge = c.r3.u32;
  w.push_back({forge + SdForge::kMenuLayer, 12});
  w.push_back({forge + SdForge::kTypedCount, 4});
  w.push_back({Load32(base, forge + SdForge::kRoot) + 0x510, 4});
}
void Native_WSForge_DrawList(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x330);
  const uint32_t root_at = forge + F::kRoot, line = frame.At(0x80);
  G(82202190, Load32(base, root_at));
  Store32(base, Load32(base, root_at) + 0x510, 0);
  if (Load32(base, forge + F::kPhase) == 1) {
    G(8214A9E8, forge);
    G(8214ADD0, forge);
  }

  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t menu_layer = SdLayer(ctx, base, forge + F::kMenuSet, 1);
  Store32(base, forge + F::kMenuLayer, menu_layer);
  const uint32_t menu_colour = SdColour(base, menu_layer);
  const uint32_t title = FindChild(ctx, base, Load32(base, root_at), 0x82003348);  // "0_DUMMY3"
  const double title_x = ScX(base, title), title_y = ScY(base, title);
  const uint32_t comment = FindChild(ctx, base, Load32(base, root_at), 0x82002270);  // "0_DUMMY"
  const double comment_x = ScX(base, comment), comment_y = ScY(base, comment);
  const uint32_t menu = FindChild(ctx, base, Load32(base, root_at), 0x82002404);  // "0_README"
  const double height = Fmuls(ScH(base, menu), LoadF32(base, 0x820054B8));  // 1 / 6
  const double x = ScX(base, menu), width = ScW(base, menu);
  double y = ScY(base, menu);
  const int32_t mode = S32(Load32(base, forge + F::kMode));
  ScDrawNode(ctx, base, Load32(base, root_at));
  ScCursorBar(ctx, base, drawer, x, ScRowY(mode, height, y), width, height);
  for (uint32_t i = 0; i < 6; ++i) {
    ScText(ctx, base, drawer, Load32(base, forge + F::kModeNames + 4 * i), 0, menu_colour, x, Fadds(y, 2.0));
    y = Fadds(height, y);
  }

  const uint32_t typed_at = forge + F::kTypedCount;
  if (S32(Load32(base, typed_at)) > 0xFF) Store32(base, typed_at, 0xFF);
  CallPure(ctx, base, 0x8220A7E0, sub_8220A7E0, line, forge + F::kTyped, Load32(base, typed_at));
  Store16(base, line + 2 * Load32(base, typed_at), 0);
  const uint32_t text_layer = SdLayer(ctx, base, forge + F::kMenuSet, 2);
  Store32(base, forge + F::kMenuLayer, text_layer);
  const uint32_t text_colour = SdColour(base, text_layer);
  ScText(ctx, base, drawer, line, 0, text_colour, comment_x, comment_y);
  ScText(ctx, base, drawer, Load32(base, forge + F::kTitle), 0, text_colour, title_x, title_y);

  if (Load32(base, forge + F::kPhase) != 1 || Load32(base, forge + F::kBoardMoving) == 0) return;
  const uint32_t board = SdBoard(base, forge);
  const uint32_t layer = SdLayer(ctx, base, forge + F::kBoardSets + board, 4);
  Store32(base, forge + F::kBoardLayers + board, layer);
  ScDrawNode(ctx, base, FindChild(ctx, base, Load32(base, forge + F::kBoardRoots + board), kSdMoney));
  const uint32_t money = FindChild(ctx, base, Load32(base, forge + F::kBoardRoots + board), 0x82002A34);  // "0_DUMMY7"
  ScText(ctx, base, drawer, forge + F::kMoneyText, 2, SdColour(base, layer), Fadds(ScW(base, money), ScX(base, money)),
         ScY(base, money));
}

// ================================================================================================
// The value panel
// ================================================================================================

// How a value panel is laid out. The number texts are made in the frame, 0x10 bytes each; the single
// values are in the order of kSdSingles.
struct SdValuePanel {
  uint32_t icon, name, left, right;  // nodes: the item's icon, its name, the two columns
  uint32_t stat_texts, element_texts, single_texts[8];  // frame offsets
  uint32_t binding;                  // of the element icons, frame offset
  bool old_values;                   // shows the weapon before it is improved
  bool compare;                      // an improved value is green
};
// The row fields of the eight single values, new and old. The first is the same for both.
constexpr uint32_t kSdSingles[8][2] = {{0xBC, 0xBC},   {0xD4, 0x138}, {0x114, 0x16C}, {0x118, 0x170},
                                       {0xC4, 0x128},  {0xC8, 0x12C}, {0xCC, 0x130},  {0xD0, 0x134}};
constexpr uint32_t kSdPanelNodes[4] = {0x820050E4, 0x8200230C, 0x82002300, 0x820050F4};
// "0_icon_sword1", "0_DUMMY6", "0_DUMMY61", "0_DUMMY612"

// Draws a value panel up to the element values: finds its nodes, writes `dashes` as every number and
// then the ones that are not 0, draws the group (`group()` gives its node), the name, eight lines of
// labels and numbers and the six elements. Returns where the item's icon goes.
struct SdPoint {
  double x, y;
};
template <typename Group>
SdPoint SdDrawValues(PPCContext& ctx, u8* base, const Frame& frame, uint32_t forge, const SdValuePanel& p,
                     uint32_t dashes, uint32_t drawer, uint32_t colour, Group group) {
  const uint32_t root_at = forge + SdForge::kDetailRoot;
  auto find = [&](uint32_t name) { return FindChild(ctx, base, Load32(base, root_at), name); };
  const uint32_t icon_node = find(p.icon);
  const SdPoint icon{ScX(base, icon_node), ScY(base, icon_node)};
  const uint32_t name_node = find(p.name);
  const double name_x = ScX(base, name_node), name_y = ScY(base, name_node);
  const uint32_t left_node = find(p.left);
  const double left = ScX(base, left_node), top = ScY(base, left_node), width = ScW(base, left_node);
  const double right = ScX(base, find(p.right));

  auto stat_text = [&](uint32_t i) { return frame.At(p.stat_texts + 0x10 * i); };
  auto element_text = [&](uint32_t i) { return frame.At(p.element_texts + 0x10 * i); };
  auto single_text = [&](uint32_t i) { return frame.At(p.single_texts[i]); };
  auto clear = [&](uint32_t text) { CallPure(ctx, base, 0x8220B288, sub_8220B288, text, dashes); };
  for (uint32_t i = 0; i < 6; ++i) {
    clear(stat_text(i));
    clear(element_text(i));
  }
  for (uint32_t i : {0, 2, 3, 1, 4, 5, 6, 7}) clear(single_text(i));

  auto format = [&](uint32_t text, uint32_t field) {
    if (const uint32_t value = SdRowField(base, forge, field)) ScFormat(ctx, base, text, value);
  };
  for (uint32_t i = 0; i < 6; ++i) {
    format(stat_text(i), (p.old_values ? SdRow::kOldStats : SdRow::kStats) + 4 * i);
    format(element_text(i), (p.old_values ? SdRow::kOldElements : SdRow::kElements) + 4 * i);
  }
  for (uint32_t i = 0; i < 8; ++i) format(single_text(i), kSdSingles[i][p.old_values ? 1 : 0]);

  ScDrawNode(ctx, base, group());
  ScText(ctx, base, drawer, SdRowField(base, forge, SdRow::kName), 0, colour, name_x, name_y);

  // A number, green when the panel compares and the new value is higher than the old.
  auto number = [&](uint32_t text, double x, double y, uint32_t new_field, uint32_t old_field) {
    const bool better = p.compare && old_field != 0 &&
                        S32(SdRowField(base, forge, new_field)) > S32(SdRowField(base, forge, old_field));
    ScText(ctx, base, drawer, text, 2, better ? SdFaded(0x00DE3C, colour) : colour, Fadds(x, width), y);
  };
  // The lines: the label (a field of the screen) and the number of each column. The first line and
  // the first four stats are never marked green.
  constexpr uint32_t kNone = 0xFF;
  struct Line {
    uint32_t left_label, left_single, left_stat, right_label, right_single;
  };
  constexpr Line kLines[8] = {
      {0x76824, 0, kNone, 0x76828, 1}, {0x7681C, 2, kNone, 0x76820, 3}, {0x7682C, kNone, 0, 0x76844, 4},
      {0x76830, kNone, 1, 0x76848, 6}, {0x76834, kNone, 2, 0x7684C, 5}, {0x76838, kNone, 3, 0x76850, 7},
      {0x7683C, kNone, 4, 0, kNone},   {0x76840, kNone, 5, 0, kNone},
  };
  auto single = [&](uint32_t i, double x, double y) {
    number(single_text(i), x, y, kSdSingles[i][0], i < 2 ? 0 : kSdSingles[i][1]);
  };
  for (uint32_t n = 0; n < 8; ++n) {
    const Line& l = kLines[n];
    const double y = Fadds(top, 28.0 * n);
    ScText(ctx, base, drawer, Load32(base, forge + l.left_label), 0, colour, left, y);
    if (l.left_stat == kNone)
      single(l.left_single, left, y);
    else
      number(stat_text(l.left_stat), left, y, SdRow::kStats + 4 * l.left_stat,
             l.left_stat < 4 ? 0 : SdRow::kOldStats + 4 * l.left_stat);
    if (l.right_label == 0) continue;
    ScText(ctx, base, drawer, Load32(base, forge + l.right_label), 0, colour, right, y);
    single(l.right_single, right, y);
  }

  // The elements, two on a line, the icons 3 lower than the numbers.
  const uint32_t binding = frame.At(p.binding);
  G(821FDF08, binding);
  constexpr uint32_t kElementOrder[6] = {2, 0, 1, 3, 4, 5};
  for (uint32_t n = 0; n < 6; ++n) {
    const uint32_t element = kElementOrder[n];
    const double x = n % 2 == 0 ? left : right, y = 224.0 + 28.0 * (n / 2);
    ScElementIcon(ctx, base, element, binding, colour, x, Fadds(top, y + 3.0));
    number(element_text(element), x, Fadds(top, y), SdRow::kElements + 4 * element, SdRow::kOldElements + 4 * element);
  }
  return icon;
}

// L"--", put on the stack as the original does (three characters with the end).
uint32_t SdDashes(u8* base, uint32_t at) {
  for (uint32_t i = 0; i < 6; i += 2) Store16(base, at + i, Load16(base, 0x820050B0 + i));
  return at;
}

// The ability's text in its group: at the x and y of one node, which the original looks up twice.
void SdDrawAbility(PPCContext& ctx, u8* base, uint32_t forge, uint32_t group_name, uint32_t node_name,
                   auto layer_number, uint32_t ability) {
  const uint32_t root_at = forge + SdForge::kDetailRoot;
  const uint32_t group = FindChild(ctx, base, Load32(base, root_at), group_name);
  const double x = ScX(base, FindChild(ctx, base, Load32(base, root_at), node_name));
  const double y = ScY(base, FindChild(ctx, base, Load32(base, root_at), node_name));
  const uint32_t colour =
      SdColour(base, SdPanelLayer(ctx, base, forge, SdForge::kDetailSet, layer_number()));
  ScDrawNode(ctx, base, group);
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.r5.u64 = Load32(base, forge + ability);
  ctx.r6.u64 = 0;
  ctx.r7.u64 = colour;
  ctx.r8.u64 = 1;
  CallSet(ctx, base, 0x820E4648, sub_820E4648, kR5 | kR6 | kR7 | kR8, kF1 | kF2);
}
bool SdDetailVisible(const u8* base, uint32_t forge) {
  return Load32(base, forge + SdForge::kDetailOpen) != 0 || Load32(base, forge + SdForge::kDetailMoving) != 0;
}

// WSForge_DrawStatPanelForgeWeapon(forge): mode 0, the character's weapon as it is now ("Group31"),
// with its icon and level and, when it has one, its ability ("Group41").
void Native_WSForge_DrawStatPanelForgeWeapon(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  static constexpr SdValuePanel kPanel = {
      0x820054D0, 0x82002930, 0x820054C4, 0x820028EC,  // "0_icon_sword11", "0_DUMMY62", "0_DUMMY613", "0_DUMMY6121"
      0x100, 0x160, {0xD0, 0xF0, 0xB0, 0xE0, 0x80, 0xA0, 0x90, 0xC0}, 0x1C0, true, false};
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x6C0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t dashes = SdDashes(base, frame.At(0x70));
  const uint32_t colour =
      SdColour(base, SdPanelLayer(ctx, base, forge, F::kDetailSet, Load32(base, forge + F::kOldLayer)));
  const SdPoint icon = SdDrawValues(ctx, base, frame, forge, kPanel, dashes, drawer, colour, [&] {
    return FindChild(ctx, base, Load32(base, forge + F::kDetailRoot), kSdGroup31);
  });
  // The weapon icon (kind 0) with its level, marked.
  ctx.f1.f64 = icon.x;
  ctx.f2.f64 = icon.y;
  ctx.r5.u64 = 0;
  ctx.r6.u64 = 1;
  ctx.r7.u64 = SdRowField(base, forge, SdRow::kOldLevel) + 1;
  ctx.r8.u64 = colour;
  ctx.r9.u64 = 0;
  CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);

  if (SdRowField(base, forge, SdRow::kKind) != kSdPlainItem && Load32(base, forge + F::kHasOldAbility) != 0 &&
      SdDetailVisible(base, forge))
    SdDrawAbility(ctx, base, forge, kSdGroup41, 0x82002A1C, [] { return 6u; }, F::kOldAbility);  // "0_DUMMY82"
  G(821FDB18, frame.At(0x1C0));
}

// WSForge_DrawStatPanelForge(forge): the values of what the row makes ("Group3"); those higher than
// the old weapon's are green.
void Native_WSForge_DrawStatPanelForge(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  static constexpr SdValuePanel kPanel = {
      kSdPanelNodes[0], kSdPanelNodes[1], kSdPanelNodes[2], kSdPanelNodes[3],
      0x160, 0x100, {0xE0, 0xF0, 0xB0, 0xD0, 0xC0, 0x80, 0xA0, 0x90}, 0x1C0, false, true};
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x6C0);
  const uint32_t group = FindChild(ctx, base, Load32(base, forge + F::kDetailRoot), kSdGroup3);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t dashes = SdDashes(base, frame.At(0x70));
  const uint32_t colour =
      SdColour(base, SdPanelLayer(ctx, base, forge, F::kDetailSet, Load32(base, forge + F::kNewLayer)));
  const SdPoint icon =
      SdDrawValues(ctx, base, frame, forge, kPanel, dashes, drawer, colour, [&] { return group; });
  if (Load32(base, forge + F::kMode) == 0)
    ScKindIcon(ctx, base, 0, SdRowField(base, forge, SdRow::kLevel) + 1, colour, icon.x, icon.y);
  else
    ScKindIcon(ctx, base, SdRowField(base, forge, SdRow::kKind), 0, colour, icon.x, icon.y);
  G(821FDB18, frame.At(0x1C0));
}

// WSForge_DrawStatPanel(forge): the value panel of the selected row. In mode 0 it is one of the two
// above: the weapon as it is until the player is asked to confirm, then the improved one. In the
// other modes it draws the values itself (kinds 3, 4 and 7 have none), numbers that are 0 as the text
// 0x27CF. Below them the item's ability ("Group4") or else its skill.
void Native_WSForge_DrawStatPanel(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  static constexpr SdValuePanel kPanel = {
      kSdPanelNodes[0], kSdPanelNodes[1], kSdPanelNodes[2], kSdPanelNodes[3],
      0xF0, 0x150, {0x80, 0xE0, 0xA0, 0xD0, 0xC0, 0x90, 0x70, 0xB0}, 0x1B0, false, false};
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x6D0);
  const uint32_t group = FindChild(ctx, base, Load32(base, forge + F::kDetailRoot), kSdGroup3);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t dashes = Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27CF);
  auto mode = [&] { return Load32(base, forge + F::kMode); };
  auto kind = [&] { return SdRowField(base, forge, SdRow::kKind); };

  if (mode() == 0 && Load32(base, forge + F::kConfirming) == 0 && kind() == 0) {
    G(8214B7A0, forge);
    return;
  }
  if (mode() == 0) {
    G(8214C680, forge);
  } else if (kind() != 4 && kind() != 3 && kind() != kSdPlainItem) {
    const uint32_t colour =
        SdColour(base, SdPanelLayer(ctx, base, forge, F::kDetailSet, Load32(base, forge + F::kNewLayer)));
    const SdPoint icon =
        SdDrawValues(ctx, base, frame, forge, kPanel, dashes, drawer, colour, [&] { return group; });
    if (mode() == 0)
      ScKindIcon(ctx, base, 0, SdRowField(base, forge, SdRow::kLevel) + 1, colour, icon.x, icon.y);
    else if (mode() == kSdSell)
      ScKindIcon(ctx, base, uint32_t(ScItemKind(S32(SdRowField(base, forge, SdRow::kId)))), 0, colour, icon.x, icon.y);
    else
      ScKindIcon(ctx, base, kind(), 0, colour, icon.x, icon.y);
    G(821FDB18, frame.At(0x1B0));
  }

  if (kind() == kSdPlainItem || !SdDetailVisible(base, forge)) return;
  if (Load32(base, forge + F::kHasAbility) != 0) {
    SdDrawAbility(ctx, base, forge, kSdGroup4, 0x820029D4,  // "0_DUMMY8"
                  [&] { return mode() == 3 || (mode() == kSdSell && kind() == 3) ? 3u : 2u; }, F::kAbility);
  } else if (Load32(base, forge + F::kHasSkill) != 0) {
    const uint32_t layer = SdPanelLayer(ctx, base, forge, F::kSkillSet, 1);
    G(820EEAF0, forge + F::kSkillText, SdColour(base, layer));
  }
}

// ================================================================================================
// The material panel and the element panel
// ================================================================================================

// WSForge_FormatMaterialTexts(forge): the texts of the selected row's three materials: name, icon,
// how many are owned and needed, and the colour: grey for too few, white for enough, 0 (nothing is
// drawn) for no material.
void W_WSForge_FormatMaterialTexts(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + SdForge::kMaterialNames, SdForge::kMoney - SdForge::kMaterialNames});
}
void Native_WSForge_FormatMaterialTexts(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  if (S32(Load32(base, forge + F::kRowCount)) <= 0) return;
  for (uint32_t i = 0; i < 3; ++i) {
    const uint32_t game = ScGame(ctx, base);
    const uint32_t name = ScItemName(ctx, base, game, SdRowField(base, forge, SdRow::kMaterials + 4 * i));
    Store32(base, forge + F::kMaterialNames + 4 * i, name);
    Store32(base, forge + F::kMaterialKinds + 4 * i,
            uint32_t(ScItemKind(S32(SdRowField(base, forge, SdRow::kMaterials + 4 * i)))));
    ScFormat(ctx, base, forge + F::kMaterialOwned + 0x10 * i, SdRowField(base, forge, SdRow::kOwned + 4 * i));
    ScFormat(ctx, base, forge + F::kMaterialNeeded + 0x10 * i, SdRowField(base, forge, SdRow::kNeeded + 4 * i));
    const uint32_t state = SdRowField(base, forge, SdRow::kStates + 4 * i);
    Store32(base, forge + F::kMaterialColours + 4 * i, state == 0 ? kScGrey : state == 2 ? 0 : kScWhite);
  }
}

// WSForge_DrawMaterialPanel(forge): the "Forge" layer's group "06" with a line for each material: its
// icon (one that is itself a weapon shows its level), its name, and how many are needed and owned.
// While the panel slides everything takes the alpha of its layer.
void Native_WSForge_DrawMaterialPanel(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  constexpr uint32_t kGroupName = 0x820026FC;  // "06"
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x100);
  SdDrawForgeGroup(ctx, base, kGroupName);
  const uint32_t root = SdForgeGroup(ctx, base, kGroupName);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);

  uint32_t icon_colour = kScWhite, colours[3];
  const bool moving = Load32(base, forge + F::kMaterialMoving) != 0;
  if (moving) icon_colour = SdColour(base, SdPanelLayer(ctx, base, forge, F::kMaterialSet, 1));
  for (uint32_t i = 0; i < 3; ++i) {
    const uint32_t colour = Load32(base, forge + F::kMaterialColours + 4 * i);
    colours[i] = moving ? SdFaded(colour, icon_colour) : colour;
  }

  // Nodes of each line: the icon, the name (the needed count at its right end), the owned count.
  constexpr uint32_t kNodes[3][3] = {
      {0x82005124, kSdDummy11, 0x8200550C},    // "0_icon_sword", "0_DUMMY11", "0_DUMMY112211"
      {0x820050E4, kSdDummy111, 0x820054FC},   // "0_icon_sword1", "0_DUMMY111", "0_DUMMY11221"
      {0x820054EC, kSdDummy1111, 0x820054E0},  // "0_icon_sword2", "0_DUMMY1111", "0_DUMMY1122"
  };
  for (uint32_t i = 0; i < 3; ++i) {
    if (Load32(base, forge + F::kMaterialColours + 4 * i) == 0) continue;
    const uint32_t icon = FindChild(ctx, base, root, kNodes[i][0]);
    const uint32_t kind = Load32(base, forge + F::kMaterialKinds + 4 * i);
    const uint32_t level = kind != 0 ? 0 : SdRowField(base, forge, SdRow::kOldLevel) + 1;
    ScKindIcon(ctx, base, kind, level, icon_colour, ScX(base, icon), ScY(base, icon));
    const uint32_t name = FindChild(ctx, base, root, kNodes[i][1]);
    const double x = ScX(base, name), y = ScY(base, name), end = Fadds(ScW(base, name), x);
    ScText(ctx, base, drawer, Load32(base, forge + F::kMaterialNames + 4 * i), 0, colours[i], x, y);
    ScText(ctx, base, drawer, forge + F::kMaterialNeeded + 0x10 * i, 2, colours[i], end, y);
    const uint32_t owned = FindChild(ctx, base, root, kNodes[i][2]);
    ScText(ctx, base, drawer, forge + F::kMaterialOwned + 0x10 * i, 2, colours[i],
           Fadds(ScW(base, owned), ScX(base, owned)), ScY(base, owned));
  }
}

// WSForge_DrawCharacterPanel(forge): the element panel (RB in mode 0), the "Forge" layer's group "11":
// "none" and the six elements in a row with a bar on the chosen one, the crystal it takes (one of
// those owned), and the price of 3000. While it slides, the colours take its layer's alpha and the
// bar is left out.
void Native_WSForge_DrawCharacterPanel(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x600);
  const uint32_t group = frame.At(0x70), element_x = frame.At(0x80), binding = frame.At(0xD0);
  const uint32_t count_text = frame.At(0xA0), crystal_text = frame.At(0xB0);
  auto moving = [&] { return Load32(base, forge + F::kElementMoving) != 0; };
  auto element = [&] { return Load32(base, forge + F::kElement); };

  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  for (uint32_t i = 0; i < 3; ++i) Store8(base, group + i, Load8(base, 0x82004ECC + i));  // "11"
  uint32_t layer = 0, faded_white = kScWhite, faded_crystal = kScWhite;
  if (moving()) {
    layer = SdPanelLayer(ctx, base, forge, F::kElementSet, 1);
    faded_white = SdFaded(kScWhite, SdColour(base, layer));
    faded_crystal = SdFaded(Load32(base, forge + F::kCrystalColours + 4 * element()), SdColour(base, layer));
  }
  SdDrawForgeGroup(ctx, base, group);
  const uint32_t root = SdForgeGroup(ctx, base, group);

  // The six elements' places; the first gives the line and the size of the bar.
  constexpr uint32_t kElementNodes[6] = {kSdDummy11, kSdDummy111, kSdDummy1111, 0x8200346C, 0x8200345C, 0x820055E0};
  // "0_DUMMY11" .. "0_DUMMY1111111"
  double x[6], y = 0, width = 0, height = 0;
  for (uint32_t i = 0; i < 6; ++i) {
    const uint32_t node = FindChild(ctx, base, root, kElementNodes[i]);
    x[i] = ScX(base, node);
    StoreF32(base, element_x + 4 * i, float(x[i]));
    if (i == 0) y = ScY(base, node), width = ScW(base, node), height = ScH(base, node);
  }
  struct Place {
    double x, y, w;
  };
  auto place = [&](uint32_t name) {
    const uint32_t node = FindChild(ctx, base, root, name);
    return Place{ScX(base, node), ScY(base, node), ScW(base, node)};
  };
  const double none_x = place(0x8200229C).x;     // "0_DUMMY1"
  const Place crystal = place(0x820055D0);       // "0_DUMMY11111111"
  const Place count = place(0x820055BC);         // "0_DUMMY111111111"
  const Place price = place(0x820055A8);         // "0_DUMMY1111111111"

  const bool none = element() == kSdNoElement;
  const uint32_t line_colour = moving() ? (none ? faded_white : faded_crystal)
                               : none   ? kScWhite
                                        : Load32(base, forge + F::kCrystalColours + 4 * element());
  auto bar = [&](double at) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = ctx.r9.u64 = 0xFF643219;
    ctx.f1.f64 = at;
    ctx.f2.f64 = Fsubs(y, 1.0);
    ctx.f3.f64 = Fadds(width, 2.0);
    ctx.f4.f64 = height;
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  };
  if (none) {
    if (!moving()) bar(none_x);
    ScText(ctx, base, drawer, 0x82005598, 0, line_colour,  // L"-------"
           double(float(std::fma(crystal.w, 0.5, crystal.x))), crystal.y);
  } else {
    ScFormat(ctx, base, count_text, Load32(base, forge + F::kElementCounts + 4 * element()));
    CallPure(ctx, base, 0x820C8758, sub_820C8758, crystal_text, kScFormatStr,
             Load32(base, forge + F::kCrystalNames + 4 * element()));
    if (!moving()) bar(ScF32(base, element_x + 4 * element()));
    ScText(ctx, base, drawer, crystal_text, 0, line_colour, crystal.x, crystal.y);
    ScText(ctx, base, drawer, 0x82005590, 2, line_colour, Fadds(crystal.w, crystal.x), crystal.y);  // L" 1"
    ScText(ctx, base, drawer, count_text, 2, line_colour, Fadds(count.w, count.x), count.y);
  }
  const uint32_t white = moving() ? faded_white : kScWhite;
  ScText(ctx, base, drawer, Load32(base, forge + F::kPriceText), 0, white, price.x, price.y);

  // The element icons; the first is the "none" one.
  G(821FDF08, binding);
  const uint32_t icons = SdForgeGroup(ctx, base, group);
  constexpr std::pair<uint32_t, uint32_t> kIcons[7] = {
      {6, 0x82002920}, {0, 0x82005580}, {1, 0x82005570}, {2, 0x82005148},  // "0_icon_water" .. "0_icon_water3"
      {3, 0x82005560}, {4, 0x82005550}, {5, 0x82005540}};                  // .. "0_icon_water6"
  for (const auto& [icon, name] : kIcons) {
    const uint32_t node = FindChild(ctx, base, icons, name);
    const double icon_x = ScX(base, node), icon_y = ScY(base, node);
    ScElementIcon(ctx, base, icon, binding, white, icon_x, icon_y);
  }

  const double price_x = double(float(std::fma(price.w, ScF32(base, 0x82005524), price.x)));  // 2 / 3 of its width
  if (element() == kSdNoElement)
    ScText(ctx, base, drawer, 0x82005534, 0, white, price_x, price.y);  // L"-----"
  else
    ScText(ctx, base, drawer, 0x82005528, 0, moving() ? faded_crystal : Load32(base, forge + F::kPriceColour), price_x,
           price.y);  // L"3000"

  // The names, centred over their places.
  const double half = Fmuls(Fadds(width, 2.0), 0.5);
  ScText(ctx, base, drawer, Load32(base, forge + F::kNoElementText), 1, moving() ? faded_white : kScWhite,
         Fadds(none_x, half), y);
  const bool fading = moving();
  uint32_t colours[6];
  for (uint32_t i = 0; i < 6; ++i) {
    colours[i] = Load32(base, forge + F::kElementColours + 4 * i);
    if (fading) colours[i] = SdFaded(colours[i], SdColour(base, layer));
  }
  for (uint32_t i = 0; i < 6; ++i)
    ScText(ctx, base, drawer, Load32(base, forge + F::kElementNames + 4 * i), 1, colours[i], Fadds(x[i], half), y);
  G(821FDB18, binding);
}

// ================================================================================================
// WSForge_Update
// ================================================================================================

namespace SdPhase {
constexpr uint32_t kModes = 1;           // choosing the mode in the menu
constexpr uint32_t kRows = 2;            // choosing a row of its list
constexpr uint32_t kWait = 3;            // (only B and RT, back to the rows)
constexpr uint32_t kConfirmDeal = 4;     // "buy / improve / sell this?"
constexpr uint32_t kElements = 5;        // choosing an element for the weapon
constexpr uint32_t kConfirmElement = 6;  // "add this element?"
}  // namespace SdPhase

// The game's button numbers used only here.
constexpr uint32_t kSdLB = 4, kSdRB = 5, kSdLT = 6, kSdRT = 7, kSdLeft = 0xE, kSdRight = 0xF;
constexpr uint32_t kSdCueDeal = 0x82004E90;    // "5020011"
constexpr uint32_t kSdCueSelect = 0x820020F4;  // "5020007"
constexpr uint32_t kSdCueNo = 0x82002990;      // "5020004"
constexpr uint32_t kSdPairAt = 0x70;           // the two answers, on the stack

// One update of the Smithy: the screen, the input as it was at the start and the time step, with the
// steps the phases share.
struct SdUpdate {
  PPCContext& ctx;
  u8* base;
  const Frame& frame;
  uint32_t forge, input, manager;
  double dt;

  uint32_t Get(uint32_t field) const { return Load32(base, forge + field); }
  void Set(uint32_t field, uint32_t v) { Store32(base, forge + field, v); }
  double GetF(uint32_t field) const { return LoadF32(base, forge + field); }
  void SetF(uint32_t field, double v) { StoreF32(base, forge + field, float(v)); }
  uint32_t Row(uint32_t field) const { return SdRowField(base, forge, field); }
  uint32_t Mode() const { return Get(SdForge::kMode); }
  // A plain item in the sell list: it has no values, no ability and nobody can wear it.
  bool SellingPlainItem() const { return Mode() == kSdSell && Row(SdRow::kKind) == kSdPlainItem; }

  // repeat 3 also takes the button held down.
  bool Button(uint32_t button, uint32_t repeat = 0) { return uint32_t(G(820C70E0, input, button, repeat)) != 0; }
  void Cue(uint32_t cue) { PlayCue(ctx, base, cue); }

  // --- animations. `set` is the field holding the set.
  uint32_t Step(uint32_t set, uint32_t name, bool backwards, double time) {
    ctx.r3.u64 = Get(set);
    ctx.r5.u64 = name;
    ctx.r6.u64 = backwards ? 1 : 0;
    ctx.f1.f64 = time;
    return uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1));
  }
  void SetTime(uint32_t set, uint32_t name, double time) {
    ctx.r3.u64 = Get(set);
    ctx.r5.u64 = name;
    ctx.f1.f64 = time;
    CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
  }
  void Restart(uint32_t set, uint32_t name) {
    SetTime(set, name, 0.0);
    Step(set, name, false, 0.0);
  }
  void SetLayer(uint32_t set, uint32_t number, uint32_t name) { G(821F7720, Get(set), number, name); }
  // The board at the end of its layer's animation, about to run backwards (sliding out).
  void BoardAtEnd(uint32_t board) {
    SetTime(SdForge::kBoardSets + board, kSdBoard, LoadF32(base, Get(SdForge::kBoardLayers + board) + 0x164));
    Step(SdForge::kBoardSets + board, kSdBoard, true, 0.0);
  }

  // --- the arrow
  uint32_t Arrow() const { return Get(SdForge::kArrow); }
  void ArrowTime0() {
    ctx.r3.u64 = Arrow();
    ctx.f1.f64 = 0.0;
    CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
  }
  void ArrowStop() {  // its place is the start of the next move, with no speed yet
    G(82160168, Arrow());
    ctx.r3.u64 = Arrow();
    ctx.f1.f64 = 0.0;
    CallSet(ctx, base, 0x82160180, sub_82160180, kR3, kF1);
  }
  void ArrowIdle() {
    ctx.r3.u64 = Arrow();
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
  }
  void ArrowMoveTo(double x, double y, uint32_t time_at) {
    ctx.r3.u64 = Arrow();
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = LoadF32(base, time_at);
    CallSet(ctx, base, 0x82160190, sub_82160190, kR3, kF1 | kF2 | kF3);
  }
  void ArrowPut(double x, double y) {
    ctx.r3.u64 = Arrow();
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  }
  // Steps the arrow's move; `flag` keeps whether it is still moving.
  uint32_t ArrowStep(uint32_t flag) {
    ctx.r3.u64 = Arrow();
    ctx.r5.u64 = 0;
    ctx.f1.f64 = dt;
    Set(flag, uint32_t(CallSet(ctx, base, 0x82160208, sub_82160208, kR3 | kR5, kF1)));
    return Get(flag);
  }
  double ListArrowY() const {
    return ScRowY(S32(Get(SdForge::kListLine)), GetF(SdForge::kListStep), GetF(SdForge::kListY));
  }
  double ModeArrowY() const { return ScRowY(S32(Mode()), GetF(SdForge::kModeStep), GetF(SdForge::kModeY)); }

  // --- the lists
  void InitList(uint32_t count, uint32_t current, uint32_t top) {
    G(8212F4A0, forge + SdForge::kList, count, int64_t(S32(current)), 9, top);
  }
  void MarkChars() { G(82148DD8, forge, Row(SdRow::kId)); }
  void LoadSkill() { G(82148EE8, forge); }
  // Builds the rows of the mode, with the colours for those that are bought. Returns the mode.
  uint32_t BuildRows() {
    const uint32_t mode = Mode();
    if (mode == 0) {
      G(82149C28, forge);
    } else if (mode < kSdSell) {
      G(82149570, forge, mode);
      G(82149068, forge);
    } else if (mode == kSdSell) {
      G(82149570, forge, kSdSell);
    }
    return mode;
  }
  // After a deal: rows and owned items emptied, the owned items counted again, and the money.
  void RefreshOwned(uint32_t game) {
    Set(SdForge::kOwnedCount, 0);
    CallPure(ctx, base, 0x82209D60, sub_82209D60, forge + SdForge::kRows, 0, SdForge::kRowsSize);
    CallPure(ctx, base, 0x82209D60, sub_82209D60, forge + SdForge::kOwned, 0, SdForge::kOwnedSize);
    G(821490F0, forge);
    const uint32_t money = uint32_t(G(820C8CF8, game));
    Set(SdForge::kMoney, money);
    ScFormat(ctx, base, forge + SdForge::kMoneyText, money);
  }
  // Takes the "new" mark off the selected item once it has been looked at; the row fades it out.
  void ClearNewMark() {
    const uint32_t id = Row(SdRow::kId);
    if (uint32_t(G(820CA5A8, ScGame(ctx, base) + 0x3834, id)) == 0) return;
    const uint32_t seen = Row(SdRow::kId);
    G(820CA5E0, ScGame(ctx, base) + 0x3834, seen, 0);
    Store32(base, SdRowAt(base, forge) + SdRow::kFlash, 1);
    Store32(base, SdRowAt(base, forge) + SdRow::kFlashAlpha, 0xFF);
  }
  // The scroll bar's button at the list's place: each board has its own start, position and length.
  void PlaceScrollBar() {
    const uint32_t board = SdBoard(base, forge), fields = board == 0 ? 0x762C0 : 0x762D8;
    G(8212F5D0, forge + SdForge::kList);
    const double y = double(float(std::fma(ctx.f1.f64, GetF(fields + 0x14), GetF(fields))));
    SetF(fields + 0xC, y);
    const uint32_t bar = FindChild(ctx, base, Get(SdForge::kBoardRoots + board), 0x82004F9C);  // "botton_scroll"
    StoreF32(base, bar + 0x20, float(y));
  }

  // Asks a yes / no question (WSForge_OnMessageBoxClosed puts the answer in +24).
  void Ask(bool deal) {
    auto text = [&](uint32_t id) { return Text(ctx, base, ScGame(ctx, base), id); };
    const uint32_t answers = frame.At(kSdPairAt);
    Store32(base, answers, text(0x27B7));
    Store32(base, answers + 4, text(0x27B6));
    const uint32_t question = deal && Mode() == kSdSell ? 0x27CA : 0x27C9;
    const uint32_t game = ScGame(ctx, base);
    const uint32_t boxes = Load32(base, GM(ctx, base) + 0xF8);
    const uint32_t title = Text(ctx, base, game, question);
    const uint32_t box = uint32_t(G(820D8D38, boxes, 2, answers, 0x82148AE8, forge, title));
    Set(SdForge::kBox, box);
    G(820D76E8, box, 0);
  }
  bool NotAsked() const { return Get(SdForge::kAnswer) == 0 && Get(SdForge::kBox) == 0; }

  void FadeNewMarks();
  void Modes();
  void ModesSliding();
  void TypeComment();
  void ModeChanged(uint32_t old_mode);
  void EnterRows();
  void LeaveRows();
  void Rows();
  void RowsSliding();
  void StepPanels();
  void RowMoved();
  void RowsInput();
  void ShowDetail();
  void ConfirmDeal();
  void RestoreSellList();
  void Elements();
  void EnterElements();
  void MoveElement(int32_t by);
  void ConfirmElement();
};

// The "new" marks of the rows that were looked at fade out in half a second.
void SdUpdate::FadeNewMarks() {
  for (uint32_t i = 0; i < SdRow::kMax; ++i) {
    const uint32_t row = forge + SdRow::kSize * i;
    if (Load32(base, row + SdRow::kFlash) == 0) continue;
    const double alpha = double(int64_t(S32(Load32(base, row + SdRow::kFlashAlpha))));
    const int32_t left = Fctiwz(-std::fma(Fmuls(dt, 255.0), 2.0, -alpha));
    Store32(base, row + SdRow::kFlashAlpha, uint32_t(left));
    if (left > 0) continue;
    Store32(base, row + SdRow::kFlashAlpha, 0);
    Store32(base, row + SdRow::kFlash, 0);
  }
}

// --- phase 1, the mode menu ---------------------------------------------------------------------

// The menu, the board and the money slide in (coming back from the list), and the arrow goes to the
// mode.
void SdUpdate::ModesSliding() {
  namespace F = SdForge;
  if (Get(F::kBoardMoving) != 0) {
    const uint32_t set = F::kBoardSets + SdBoard(base, forge);
    Step(set, kSdBoard, true, dt);
    Step(set, kSdMoney, true, dt);
    Step(F::kMenuSet, kSdGroup2, true, dt);
    Set(F::kBoardMoving, Step(F::kMenuSet, kSdMenu, true, dt));
  }
  if (Get(F::kBoardMoving) == 0) {
    const uint32_t board = SdBoard(base, forge);
    SetLayer(F::kBoardSets + board, 2, kSdBoard);
    BoardAtEnd(board);
  }
  if (Get(F::kArrowMoving) != 0) {
    ArrowMoveTo(GetF(F::kModeX), ModeArrowY(), 0x82000E88);  // 0.2 s
    ArrowStep(F::kArrowMoving);
  }
}

// The smith's line gets one more letter every 0.03 s.
void SdUpdate::TypeComment() {
  namespace F = SdForge;
  const double letter = LoadF32(base, 0x82005610);  // 0.03
  const double time = Fadds(GetF(F::kTypedTime), dt);
  SetF(F::kTypedTime, time);
  if (time < letter) return;
  SetF(F::kTypedTime, Fsubs(time, letter));
  Set(F::kTypedCount, Get(F::kTypedCount) + 1);
}

// Another mode: its board swaps in, its rows are built, and the smith says something: a line about
// buying (one of 4, with the player's name) when there is something to buy, else one of 25.
void SdUpdate::ModeChanged(uint32_t old_mode) {
  namespace F = SdForge;
  const uint32_t mode = Mode();
  ArrowTime0();
  Set(F::kBoardSwapping, 1);
  Set(F::kOldMode, old_mode);
  Set(F::kNewMode, mode);
  Set(F::kBoardShown, mode == 0 ? 1 : 2);
  const uint32_t shown = F::kBoardSets + (mode == 0 ? 0 : 4), hidden = F::kBoardSets + (mode == 0 ? 4 : 0);
  Restart(shown, kSdBoard);
  Restart(hidden, kSdBoard);
  G(8214FBD8, forge);
  BuildRows();
  const uint32_t count = Get(F::kRowCount);
  InitList(count, count != 0 ? 0 : uint32_t(-1), 0);
  SetF(F::kTypedTime, 0.0);
  Set(F::kTypedCount, 0);
  if (Mode() != 0 && Mode() != kSdSell && Get(F::kRowCount) != 0) {
    const int32_t n = S32(uint32_t(G(8220A650)));
    const uint32_t text = Text(ctx, base, ScGame(ctx, base), uint32_t(0x27E9 + n % 4));
    Set(F::kComment, text);
    CallPure(ctx, base, 0x820C8758, sub_820C8758, forge + F::kTyped, text, forge + F::kPlayerName);
  } else {
    const int32_t n = S32(uint32_t(G(8220A650)));
    const uint32_t text = Text(ctx, base, ScGame(ctx, base), uint32_t(0x27D0 + n % 25));
    Set(F::kComment, text);
    CallPure(ctx, base, 0x8220B288, sub_8220B288, forge + F::kTyped, text);
  }
}

// A on a mode with rows: the menu slides out and the list takes over.
void SdUpdate::EnterRows() {
  namespace F = SdForge;
  Cue(kSdCueSelect);
  Set(F::kNextPhase, SdPhase::kRows);
  Set(F::kBoardMoving, 1);
  Restart(F::kMenuSet, kSdMenu);
  Restart(F::kMenuSet, kSdGroup2);
  const uint32_t set = F::kBoardSets + SdBoard(base, forge);
  SetLayer(set, 3, kSdBoard);
  Restart(set, kSdBoard);
  Restart(set, kSdMoney);
  Set(F::kArrowMoving, 1);
  Set(F::kBoardKept, Get(F::kBoardShown));
  ArrowStop();
  ArrowTime0();
  if (!SellingPlainItem()) LoadSkill();
  if (S32(Mode()) > 0 && S32(Mode()) <= 4) G(82149068, forge);
  Set(0x18, 0);
}

void SdUpdate::Modes() {
  namespace F = SdForge;
  if (Get(F::kBoardMoving) != 0 || Get(F::kArrowMoving) != 0) return ModesSliding();
  TypeComment();
  const uint32_t old_mode = Mode();
  ctx.r3.u64 = forge + F::kModeCursor;
  ctx.f1.f64 = dt;
  if (uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1)) != 0) ModeChanged(old_mode);
  ArrowPut(GetF(F::kModeX), ModeArrowY());
  ArrowIdle();
  if (Get(F::kBoardSwapping) != 0) {
    const uint32_t shown = Get(F::kBoardShown);
    if (shown == 1 || shown == 2)
      Set(F::kBoardSwapping, Step(F::kBoardSets + 4 * (shown - 1), kSdBoard, false, dt));
  }
  if (Button(kButtonA)) {
    if (S32(Get(F::kRowCount)) <= 0) return Cue(kSdCueNo);
    EnterRows();
  } else if (Button(kButtonB)) {
    G(82148C68, forge);
    G(82155910, Load32(base, 0x825E2168), 1);  // WSMenu
    return;
  }
  PlaceScrollBar();
}

// --- phase 2, the list ---------------------------------------------------------------------------

// The menu slides out, the board and the money to their places, and the arrow goes to the row.
void SdUpdate::RowsSliding() {
  namespace F = SdForge;
  if (Get(F::kBoardMoving) != 0) {
    const uint32_t set = F::kBoardSets + SdBoard(base, forge);
    Step(set, kSdBoard, false, dt);
    Step(set, kSdMoney, false, dt);
    Step(F::kMenuSet, kSdGroup2, false, dt);
    Set(F::kBoardMoving, Step(F::kMenuSet, kSdMenu, false, dt));
  }
  if (Get(F::kArrowMoving) != 0) {
    ArrowMoveTo(GetF(F::kListX), ListArrowY(), 0x82000E88);  // 0.2 s
    ArrowStep(F::kArrowMoving);
  }
  if (Get(F::kBoardMoving) != 0 || Get(F::kArrowMoving) != 0) return;
  if (S32(Get(F::kSelected)) >= 0) MarkChars();
}

// Steps the panels that move; at the end of its animation a panel is open or closed.
void SdUpdate::StepPanels() {
  namespace F = SdForge;
  auto settle = [&](uint32_t moving, uint32_t open, bool was_open, uint32_t still) {
    Set(moving, still);
    if (still == 0) Set(open, was_open ? 0 : 1);
  };
  if (Get(F::kCharMoving) != 0) {
    Set(F::kCharLayer, SdLayer(ctx, base, forge + F::kCharSet, 1));
    const bool open = Get(F::kCharOpen) != 0;
    settle(F::kCharMoving, F::kCharOpen, open, Step(F::kCharSet, kSdCharBoard, open, dt));
    const uint32_t node = Get(F::kCharNode);
    Set(F::kCharX, uint32_t(Fctiwz(ScX(base, node))));
    Set(F::kCharY, uint32_t(Fctiwz(ScY(base, node))));
    Set(F::kCharAlpha, Load8(base, Get(F::kCharLayer) + 0x30));
  }
  if (Get(F::kDetailMoving) != 0) {
    const bool open = Get(F::kDetailOpen) != 0;
    Step(F::kSkillSet, kSdGroup6, open, dt);
    Step(F::kDetailSet, kSdGroup41, open, dt);
    Step(F::kDetailSet, kSdGroup4, open, dt);
    Step(F::kDetailSet, kSdGroup31, open, dt);
    settle(F::kDetailMoving, F::kDetailOpen, open, Step(F::kDetailSet, kSdGroup3, open, dt));
  }
  if (Get(F::kMaterialMoving) != 0) {
    const bool open = Get(F::kMaterialOpen) != 0;
    settle(F::kMaterialMoving, F::kMaterialOpen, open, Step(F::kMaterialSet, kSdGroup, open, dt));
  }
}

// Another row: the scroll bar, who can equip the item, the arrow and the open panels follow.
void SdUpdate::RowMoved() {
  namespace F = SdForge;
  PlaceScrollBar();
  if (S32(Get(F::kSelected)) >= 0) MarkChars();
  ArrowTime0();
  if (S32(Get(F::kSelected)) >= 0) ArrowPut(GetF(F::kListX), ListArrowY());
  if (!SellingPlainItem()) LoadSkill();
  if (Mode() != kSdSell) {
    if (Get(F::kMaterialOpen) != 0) G(8214E688, forge);
    if (Get(F::kDetailOpen) != 0) ClearNewMark();
  }
  if (Get(F::kDetailOpen) != 0 && Mode() == kSdSell && Row(SdRow::kKind) != kSdPlainItem) {
    SetLayer(F::kDetailSet, Row(SdRow::kKind) == 3 ? 3 : 2, kSdGroup4);
    G(821F7050, Get(F::kDetailSet), kSdGroup4);
    Step(F::kDetailSet, kSdGroup4, false, 0.0);
  }
}

// Back to the mode menu: the board slides back.
void SdUpdate::LeaveRows() {
  namespace F = SdForge;
  Set(F::kNextPhase, SdPhase::kModes);
  Set(F::kBoardMoving, 1);
  Set(F::kBoardShown, Get(F::kBoardKept));
  BoardAtEnd(SdBoard(base, forge));
  Set(F::kArrowMoving, 1);
  ArrowStop();
  ArrowTime0();
}

// LB: the value panel opens or closes; when it opens, its groups start on the layers of the mode.
void SdUpdate::ShowDetail() {
  namespace F = SdForge;
  Cue(kSdCueSelect);
  LoadSkill();
  Set(F::kDetailMoving, 1);
  if (Get(F::kDetailOpen) != 0) return;
  if (Mode() != kSdSell) ClearNewMark();
  Set(F::kNewLayer, 1);
  SetLayer(F::kDetailSet, 1, kSdGroup3);
  Restart(F::kDetailSet, kSdGroup3);
  Set(F::kOldLayer, 5);
  SetLayer(F::kDetailSet, 5, kSdGroup31);
  Restart(F::kDetailSet, kSdGroup31);
  if (Mode() == 0) Restart(F::kDetailSet, kSdGroup41);
  const bool third = Mode() == 3 || (Mode() == kSdSell && Row(SdRow::kKind) == 3);
  SetLayer(F::kDetailSet, third ? 3 : 2, kSdGroup4);
  Restart(F::kDetailSet, kSdGroup4);
  Restart(F::kSkillSet, kSdGroup6);
}

// RB in mode 0: the element panel slides in 30 below the row, or 155 above it for the lower rows.
void SdUpdate::EnterElements() {
  namespace F = SdForge;
  Cue(kSdCueSelect);
  Set(F::kNextPhase, SdPhase::kElements);
  Set(F::kElement, kSdNoElement);
  for (uint32_t i = 0; i < 6; ++i) G(8214A508, forge, i, Row(SdRow::kElementBase));
  const double y = ListArrowY();
  ctx.r3.u64 = Get(F::kElementSet);
  ctx.r5.u64 = kSdGroup;
  ctx.f1.f64 = S32(Get(F::kListLine)) < 5 ? Fadds(y, 30.0) : Fsubs(y, 155.0);
  CallSet(ctx, base, 0x821F70F8, sub_821F70F8, kR3 | kR5, kF1);
  Set(F::kArrowToElements, 1);
  Set(F::kElementMoving, 1);
  const uint32_t node = Get(F::kElementNode);
  SetF(F::kElementX, ScX(base, node));
  SetF(F::kElementY, ScY(base, node));
  G(82160168, Arrow());
  ArrowMoveTo(GetF(F::kElementX), GetF(F::kElementY), 0x82000E88);  // 0.2 s
  ctx.r3.u64 = Arrow();
  ctx.f1.f64 = 0.0;
  CallSet(ctx, base, 0x82160180, sub_82160180, kR3, kF1);
}

void SdUpdate::RowsInput() {
  namespace F = SdForge;
  if (Button(kButtonB)) {  // closes the open panels first
    if (Get(F::kMaterialOpen) == 0 && Get(F::kDetailOpen) == 0 && Get(F::kCharOpen) == 0) {
      Cue(kSdCueSelect);
      Set(F::kTypedCount, 0);
      SetF(F::kTypedTime, 0.0);
      return LeaveRows();
    }
    if (Get(F::kMaterialOpen) != 0) Set(F::kMaterialMoving, 1);
    if (Get(F::kDetailOpen) != 0) Set(F::kDetailMoving, 1);
    if (Get(F::kCharOpen) != 0) Set(F::kCharMoving, 1);
    return;
  }
  if (Button(kButtonA)) {
    if (Mode() == kSdSell && Get(F::kRowCount) != 0) {
      Set(F::kSavedCount, 0);
    } else if (Row(SdRow::kColour) != kScWhite) {
      return Cue(kSdCueNo);
    } else if (Mode() == 0) {
      Set(F::kConfirming, 1);
    }
    Set(F::kNextPhase, SdPhase::kConfirmDeal);
    return;
  }
  if (Button(kSdRT) && Mode() != kSdSell) {
    if (Get(F::kRowCount) == 0) return;
    Set(F::kMaterialMoving, 1);
    G(8214E688, forge);
    return;
  }
  if (Button(kSdRB)) {
    if (Mode() == 0) EnterElements();
    return;
  }
  if (Button(kSdLT)) {
    Set(F::kCharMoving, Row(SdRow::kKind) != kSdPlainItem ? 1 : 0);
    return;
  }
  if (Button(kSdRT) || !Button(kSdLB)) return;
  if (S32(Row(SdRow::kId)) > 0 && S32(Get(F::kRowCount)) > 0 && !SellingPlainItem()) ShowDetail();
}

void SdUpdate::Rows() {
  namespace F = SdForge;
  if (Get(F::kRowCount) != 0) Set(F::kOnPlainItem, Row(SdRow::kKind) == kSdPlainItem ? 1 : 0);
  if (Get(F::kBoardMoving) != 0 || Get(F::kArrowMoving) != 0) return RowsSliding();
  StepPanels();
  ArrowIdle();
  if (Get(F::kDetailMoving) != 0 || Get(F::kCharMoving) != 0 || Get(F::kMaterialMoving) != 0) return;
  ctx.r3.u64 = forge + F::kList;
  ctx.f1.f64 = dt;
  if (uint32_t(CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1)) != 0x7FFFFFFF) RowMoved();
  RowsInput();
}

// --- phase 4, the deal ---------------------------------------------------------------------------

// After a sale the list is shorter: the cursor goes back to where it was as far as it can (+762B4 the
// row, +762B8 the top row, +762BC the count before).
void SdUpdate::RestoreSellList() {
  namespace F = SdForge;
  auto count = [&] { return S32(Get(F::kRowCount)); };
  auto saved = [&] { return S32(Get(F::kSavedSelected)); };
  auto to_last = [&] {
    InitList(count(), 0, 0);
    for (int32_t i = 0; i < count(); ++i) G(8212F4E0, forge + F::kList, 1);
  };
  if (S32(Get(F::kSavedTop)) > saved()) Set(F::kSavedTop, uint32_t(saved()));
  const int32_t old_count = S32(Get(F::kSavedCount));
  if (count() <= saved()) {
    to_last();
  } else if (S32(uint32_t(old_count) - uint32_t(saved())) <= 9 && old_count != 0 && old_count > count()) {
    to_last();
    for (int32_t i = 0; i < S32(Get(F::kSavedCount) - uint32_t(saved()) - 1); ++i) G(8212F558, forge + F::kList, 1);
  } else {
    InitList(count(), uint32_t(saved()), Get(F::kSavedTop));
  }
}

void SdUpdate::ConfirmDeal() {
  namespace F = SdForge;
  if (NotAsked()) return Ask(true);
  if (Get(F::kAnswer) == 1) {
    Set(F::kAnswer, 0);
    Set(F::kNextPhase, SdPhase::kRows);
    Set(F::kDealMode, Mode());
    const uint32_t game = Load32(base, manager + 0xC0), inventory = game + 0x3834;
    if (Mode() == kSdSell) {
      G(820CA4F0, inventory, Row(SdRow::kId), -1);
      G(820C8D20, game, Row(SdRow::kPrice));
      Set(F::kSavedSelected, Get(F::kSelected));
      Set(F::kSavedTop, Get(F::kListTop));
      Set(F::kSavedCount, Get(F::kListPlace));
    } else {
      Cue(kSdCueDeal);
      for (uint32_t i = 0; i < 3; ++i) {
        if (const uint32_t material = Row(SdRow::kMaterials + 4 * i))
          G(820CA4F0, inventory, material, -int64_t(Row(SdRow::kNeeded + 4 * i)));
      }
      G(820CA4F0, inventory, Row(SdRow::kId), 1);
      G(820C8D20, game, -int64_t(Row(SdRow::kPrice)));
      if (Mode() == 0) {
        // The improved weapon goes to its owner's hand. The write is to the character's status, found
        // here: it is a plain store, so the check does not need to watch it.
        const uint32_t entry = uint32_t(G(820C9028, game, Row(SdRow::kCharacter)));
        Store32(base, Load32(base, entry) + 0x10, Row(SdRow::kId));
      }
      G(82130EB0, Load32(base, GM(ctx, base) + 0xB8));
      G(82132250, Load32(base, GM(ctx, base) + 0xBC));
    }
    RefreshOwned(game);
    if (BuildRows() == kSdSell) {
      if (Get(F::kRowCount) != 0) {
        RestoreSellList();
        MarkChars();
      } else {  // nothing left to sell
        InitList(0, uint32_t(-1), 0);
        LeaveRows();
      }
      if (S32(Get(F::kSelected)) >= 0) ArrowPut(GetF(F::kListX), ListArrowY());
      ArrowIdle();
    }
    if (Mode() == kSdSell) {
      if (Row(SdRow::kKind) != kSdPlainItem && S32(Get(F::kRowCount)) > 0) LoadSkill();
    } else {
      if (S32(Get(F::kRowCount)) > 0) {
        LoadSkill();
        G(8214E688, forge);
      }
      ClearNewMark();
    }
  } else if (Get(F::kAnswer) == 2) {
    Set(F::kAnswer, 0);
    Set(F::kNextPhase, SdPhase::kRows);
  } else {
    return;
  }
  if (Mode() == 0) Set(F::kConfirming, 0);
}

// --- phases 5 and 6, the elements ------------------------------------------------------------------

// Left and right: 0..5 the elements, 6 "none", in a ring. The arrow goes to its place.
void SdUpdate::MoveElement(int32_t by) {
  namespace F = SdForge;
  Cue(kCueCursor);
  const int32_t element = S32(Get(F::kElement) + uint32_t(by));
  Set(F::kElement, uint32_t(element));
  if (by > 0 && element > 6) Set(F::kElement, 0);
  if (by < 0 && element < 0) Set(F::kElement, kSdNoElement);
  Set(F::kArrowMoving, 1);
  ArrowStop();
  const uint32_t at = Get(F::kElement);
  const double x = at == kSdNoElement ? GetF(F::kElementX)
                                      : ScRowY(S32(at) + 1, GetF(F::kElementStep), GetF(F::kElementX));
  ArrowMoveTo(x, GetF(F::kElementY), 0x82001120);  // 0.1 s
}

void SdUpdate::Elements() {
  namespace F = SdForge;
  if (Get(F::kArrowMoving) != 0) {
    if (ArrowStep(F::kArrowMoving) == 0) ArrowTime0();
  } else if (Get(F::kArrowToElements) != 0) {  // the arrow follows its node while the panel slides
    const uint32_t node = Get(F::kElementNode);
    SetF(F::kElementX, ScX(base, node));
    SetF(F::kElementY, ScY(base, node));
    ArrowMoveTo(GetF(F::kElementX), GetF(F::kElementY), 0x82000E88);  // 0.2 s
    if (ArrowStep(F::kArrowToElements) == 0) ArrowTime0();
  }
  if (Get(F::kElementMoving) != 0) {
    const bool open = Get(F::kElementOpen) != 0;
    const uint32_t still = Step(F::kElementSet, kSdGroup, open, dt);
    Set(F::kElementMoving, still);
    if (still == 0) {
      Set(F::kElementOpen, open ? 0 : 1);
      if (open) Set(F::kNextPhase, SdPhase::kRows);
    }
  }
  if (Get(F::kArrowMoving) != 0 || Get(F::kElementMoving) != 0) return;
  ArrowIdle();
  if (Button(kButtonB) || Button(kSdRB)) {  // the panel closes, the arrow goes back to the row
    Cue(kSdCueSelect);
    Set(F::kElementMoving, 1);
    Set(F::kArrowMoving, 1);
    ArrowStop();
    ArrowMoveTo(GetF(F::kListX), ListArrowY(), 0x82000E88);  // 0.2 s
  } else if (Button(kSdRight, 3)) {
    MoveElement(1);
  } else if (Button(kSdLeft, 3)) {
    MoveElement(-1);
  } else if (Button(kButtonA)) {
    const uint32_t element = Get(F::kElement);
    if (Load32(base, forge + F::kElementColours + 4 * element) != kScWhite) return Cue(kSdCueNo);
    if (element >= 6) return;
    constexpr uint32_t kCrystals[6] = {0x149AEC, 0x149AF6, 0x149AE2, 0x149B00, 0x149B0A, 0x149B14};  // item ids
    Set(F::kNextPhase, SdPhase::kConfirmElement);
    Set(F::kChosenElement, element);
    Set(F::kChosenCrystal, kCrystals[element]);
  }
}

// The element goes into the character's status (+3) for a crystal and 3000.
void SdUpdate::ConfirmElement() {
  namespace F = SdForge;
  if (NotAsked()) return Ask(false);
  if (Get(F::kAnswer) == 1) {
    Cue(kSdCueDeal);
    const uint32_t game = ScGame(ctx, base);
    const uint32_t entry = uint32_t(G(820C9028, game, Row(SdRow::kCharacter)));
    Set(F::kAnswer, 0);
    Set(F::kPhase, SdPhase::kElements);
    Set(F::kNextPhase, SdPhase::kElements);
    Set(F::kDealMode, Mode());
    // (outside the check's watch: the status is found here, and the store is a plain one)
    Store8(base, Load32(base, entry) + 3, uint8_t(Get(F::kChosenElement)));
    G(820C8D20, game, int64_t(-kSdElementPrice));
    G(820CA4F0, game + 0x3834, Get(F::kChosenCrystal), -1);
    RefreshOwned(game);
    G(82149C28, forge);
    for (uint32_t i = 0; i < 6; ++i) Set(F::kElementCounts + 4 * i, 0);
    for (uint32_t i = 0; i < 6; ++i) G(8214A508, forge, i, Row(SdRow::kElementBase));
  } else if (Get(F::kAnswer) == 2) {
    Set(F::kAnswer, 0);
    Set(F::kNextPhase, SdPhase::kElements);
  }
}

// WSForge_Update(forge, dt): takes the phase asked for, fades the "new" marks and runs the phase (see
// SdPhase). The watch: the state fields and the rows; all fields after the lists, with the mode's
// cursor and the scroll list that the calls move; and the nodes that the panels' animations move and
// that are read here: the places of the element panel's arrow and of the character board, and the
// board's layer (its alpha). The writes into a character's status and the scroll bar's node (+20) are
// plain stores to objects found inside and stay out of it.
void W_WSForge_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t forge = c.r3.u32;
  w.push_back({forge + SdForge::kPhase, SdForge::kRows + SdForge::kRowsSize - SdForge::kPhase});
  w.push_back({forge + SdForge::kFieldsAt, SdForge::kFieldsSize});
  w.push_back({Load32(base, forge + SdForge::kElementNode) + 0x1C, 8});
  w.push_back({Load32(base, forge + SdForge::kCharNode) + 0x1C, 8});
  w.push_back({Load32(base, forge + SdForge::kCharLayer) + 0x30, 4});
}
void Native_WSForge_Update(PPCContext& ctx, u8* base) {
  namespace F = SdForge;
  const uint32_t forge = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x130);
  const uint32_t input = Input(ctx, base);
  SdUpdate u{ctx, base, frame, forge, input, GM(ctx, base), dt};
  if (u.Get(F::kPhase) != u.Get(F::kNextPhase)) u.Set(F::kPhase, u.Get(F::kNextPhase));
  u.FadeNewMarks();
  switch (u.Get(F::kPhase)) {
    case SdPhase::kModes: return u.Modes();
    case SdPhase::kRows: return u.Rows();
    case SdPhase::kWait:
      if (u.Button(kButtonB) || u.Button(kSdRT)) u.Set(F::kNextPhase, SdPhase::kRows);
      return;
    case SdPhase::kConfirmDeal: return u.ConfirmDeal();
    case SdPhase::kElements: return u.Elements();
    case SdPhase::kConfirmElement: return u.ConfirmElement();
    default: return;
  }
}

// WSForge_LoadSelectedSkillInfo (82148EE8): the skill and ability of the selected row (+0x76294) for
// the panels. The row's item (+0x70) gives the ability (+0x7687C, shown flag +0x76864) or, with a
// number above 1000, the skill (text block +0x764A0, flag +0x76868); when upgrading a weapon (mode 0)
// the upgraded one (+0x174) gives its ability too (+0x76880, flag +0x76878).
void Native_WSForge_LoadSelectedSkillInfo(PPCContext& ctx, u8* base) {
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t game = Load32(base, GM(ctx, base) + 0xC0);
  const auto row = [&] { return forge + 0x114 * Load32(base, forge + 0x76294); };
  // The ability of an item, if it has one: abilities are 1..1000, skills above.
  const auto ability = [&](uint32_t item, uint32_t ability_at, uint32_t flag_at) {
    const int32_t id = item != 0 ? S32(Load32(base, item + 0x18)) : 0;
    if (id > 0 && id <= 1000) {
      const uint32_t record = uint32_t(G(820C9AB8, game, uint32_t(id)));
      Store32(base, forge + ability_at, record);
      Store32(base, forge + flag_at, 1);
    } else {
      Store32(base, forge + flag_at, 0);
    }
  };
  const uint32_t item = uint32_t(G(820C9C60, game, Load32(base, row() + 0x70)));
  if (Load32(base, forge + 0x76284) == 0)
    ability(uint32_t(G(820C9C60, game, Load32(base, row() + 0x174))), 0x76880, 0x76878);
  if (item != 0 && S32(Load32(base, item + 0x18)) > 1000) {
    G(820EF030, forge + 0x764A0, uint32_t(G(820C9B10, game, Load32(base, item + 0x18))));
    Store32(base, forge + 0x76868, 1);
  } else {
    Store32(base, forge + 0x76868, 0);
  }
  ability(item, 0x7687C, 0x76864);
}
void W_WSForge_LoadSelectedSkillInfo(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x76864, 0x20});
}
