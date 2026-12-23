// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// The world map screens, part 3: 82145940..8214B388. The Eq. Room's item list (WSEquipList,
// [825E215C]) and the first half of the Smithy (WSForge, [825E2160]): its lists and list popups.
//
// Fields used below (more in NOTES.md, "World map, title and party select"):
// - WSEquipList: the item rows from +0x10 (0x68 bytes each, see ScItemRow), +0x15934 the row count,
//   +0x159E8 the category (0 weapons .. 4 plain items), +0x159EC the phase, +0x159F0 the phase
//   asked for, +0x159F4 the scroll list (+4 the selected row, +0x10 rows on screen, +0x14 the top
//   row, +0x18 the cursor's row on screen), +0x15A18 the category cursor (+4 the category),
//   +0x15968 1 while the detail panel is open.
// - WSForge: the forge rows from +0x70 (0x114 bytes each, see ScForgeRow), +0x763BC their count,
//   +0x763B8 the money, +0x720D0 the owned items (0x14 bytes each: +0 id, +4 free, +8 worn, +C
//   total, +10 name) and +0x763C0 their count, +0x76284 the mode (0 upgrade a weapon, else a
//   category; 5 sells), +0x76294 the selected row, +0x762A0 the rows on screen, +0x762A4 the top row.
// - An item id's digit at 10000 is its kind (0: a weapon), the digit at 10 a weapon's level.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C8F70)  // Roster_Count(game)
SF3_GUEST(sub_820C8FE0)  // Roster_At(game, index): a character's roster status
SF3_GUEST(sub_820C9028)  // Roster_GetStatus(game, key)
SF3_GUEST(sub_820C9130)  // (game): the first item index of the weapons a character owns
SF3_GUEST(sub_820C9158)  // (game): the last of them
SF3_GUEST(sub_820C9180)  // (game): category 0, first item index
SF3_GUEST(sub_820C91A8)  // (game): category 0, last
SF3_GUEST(sub_820C91D0)  // (game): category 1, first
SF3_GUEST(sub_820C91F8)  // (game): category 1, last
SF3_GUEST(sub_820C9220)  // (game): category 2, first
SF3_GUEST(sub_820C9248)  // (game): category 2, last
SF3_GUEST(sub_820C9270)  // (game): category 3, first
SF3_GUEST(sub_820C9298)  // (game): category 3, last
SF3_GUEST(sub_820C92C0)  // (game): category 4, first
SF3_GUEST(sub_820C92E8)  // (game): category 4, last
SF3_GUEST(sub_820C9368)  // CharName(game, character id): a wide string
SF3_GUEST(sub_820C95E0)  // ItemName(game, id): a wide string
SF3_GUEST(sub_820C9BC0)  // (game, index): the item record at an index
SF3_GUEST(sub_820C9C08)  // (game, id): the item record of an id
SF3_GUEST(sub_820C9C60)  // Tables_FindEquip(game, id)
SF3_GUEST(sub_820CA310)  // (inventory, index): the inventory slot of an item index
SF3_GUEST(sub_820CA490)  // (inventory, id): the inventory slot of an item id
SF3_GUEST(sub_820CA5A8)  // (inventory, id): the slot's "new" flag
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId(status)
SF3_GUEST(sub_820D1A60)  // CharStatus_Order(status)
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class(status)
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(x, y, w, h, sprite, colour, align)
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(x, y, icon, mark, level, colour, 0)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, kind, index, binding, 0)
SF3_GUEST(sub_820E4648)  // (x, y, ability record, 0, colour, 1): draws an ability's text
SF3_GUEST(sub_820EEAF0)  // (skill text block, colour): draws a skill's text
SF3_GUEST(sub_8212F340)  // ListCursor_UpdateVertical(cursor, f1 dt): nonzero when it moved
SF3_GUEST(sub_8212F4A0)  // ScrollList_Init(list, index, count, page size, top)
SF3_GUEST(sub_8212F5D0)  // ScrollList_ScrollFraction(list): f1
SF3_GUEST(sub_8212F618)  // ScrollList_HandleInput(list, f1 dt): the button or 0x7FFFFFFF
SF3_GUEST(sub_82145A40)  // WSEquipList_LoadSelectedSkillInfo(screen)
SF3_GUEST(sub_82145F18)  // WSEquipList_BuildList(screen, category)
SF3_GUEST(sub_82149068)  // WSForge_UpdateRowColors(forge)
SF3_GUEST(sub_82149420)  // WSForge_CheckMaterials(forge, ids, counts, row)
SF3_GUEST(sub_82155910)  // WSMenu_ReturnToPhase(menu, phase)
SF3_GUEST(sub_8215EC70)  // MSTopMenu_SetPhase(menu, phase)
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_82160168)  // (arrow): keeps its position as the start of a move
SF3_GUEST(sub_82160180)  // ArrowSystem_SetMoveSpeed(arrow, f1)
SF3_GUEST(sub_82160190)  // ArrowSystem_MoveTo(arrow, f1 x, f2 y, f3 time)
SF3_GUEST(sub_82160208)  // ArrowSystem_UpdateMove(arrow)
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetTime(arrow, f1)
SF3_GUEST(sub_821602C8)  // ArrowSystem_AnimateIdle(arrow, f1 dt)
SF3_GUEST(sub_821681C8)  // SLCharTable_IndexOf(character key): its place in the 41 portraits, or -1
SF3_GUEST(sub_821788B8)  // Font_DrawText(drawer, r6 text, r7 align, r8 colour, f1-f8 x, y, scale, box, 0)
SF3_GUEST(sub_82179048)  // (drawer, r8 r9 colours, f1-f4 x, y, w, h): the cursor's bar
SF3_GUEST(sub_821F66C8)  // UIAnimSet: the layer with that number
SF3_GUEST(sub_821F6790)  // UIAnimSet: the layer with that name
SF3_GUEST(sub_821F6FF8)  // UIAnimSet_SetTime(set, r5 name, f1)
SF3_GUEST(sub_821F7150)  // UIAnimSet_Step(set, r5 name, r6 backwards, f1 dt): nonzero while moving
SF3_GUEST(sub_821F7720)  // UIAnimSet: (set, layer number, name) picks the layer an animation runs on
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_8220A7E0)  // wcsncpy
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_8220AE40)  // qsort(base, count, size, compare)
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_8220B540)  // ceil
#undef SF3_GUEST

namespace {

// ================================================================================================
// Shared helpers (Sc = this part)
// ================================================================================================

constexpr uint32_t kScWhite = 0xFFFFFFFF, kScGrey = 0xFF3B3C3D;  // a row that can / cannot be chosen
constexpr int32_t kScPlayerNation = 12;
constexpr uint32_t kScMaxRows = 0x348;    // 840: one per item index
constexpr uint32_t kScFormatInt = 0x82001838;  // L"%d"
constexpr uint32_t kScFormatStr = 0x82002350;  // L"%s"

// Node names.
constexpr uint32_t kScDummy = 0x82002270;      // "0_DUMMY"
constexpr uint32_t kScDummy1 = 0x8200229C;     // "0_DUMMY1"
constexpr uint32_t kScDummy2 = 0x820023F8;     // "0_DUMMY2"
constexpr uint32_t kScDummy3 = 0x82003348;     // "0_DUMMY3"
constexpr uint32_t kScReadme = 0x82002404;     // "0_README"
constexpr uint32_t kScIconSword = 0x82005124;  // "0_icon_sword"
constexpr uint32_t kScGroup2 = 0x8200260C;     // "Group2"
constexpr uint32_t kScGroup3 = 0x82002604;     // "Group3"
constexpr uint32_t kScGroup4 = 0x82002A50;     // "Group4"
constexpr uint32_t kScGroup6 = 0x82002A48;     // "Group6"

// A guest function with its address, for tables.
struct ScFn {
  uint32_t address;
  GuestFn fn;
};

int32_t ScS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
int32_t ScS16(const u8* base, uint32_t a) { return int16_t(Load16(base, a)); }
void ScAdd(u8* base, uint32_t a, int32_t v) { Store32(base, a, Load32(base, a) + uint32_t(v)); }

// The game's tables, with the inventory at +0x3834.
uint32_t ScGame(PPCContext& ctx, u8* base) { return Load32(base, GM(ctx, base) + 0xC0); }
uint32_t ScItemName(PPCContext& ctx, u8* base, uint32_t game, uint32_t id) { return uint32_t(G(820C95E0, game, id)); }
// The first and last item index of the categories 0 (weapons) .. 4 (plain items).
const ScFn kScFirstIndex[5] = {{0x820C9180, sub_820C9180}, {0x820C91D0, sub_820C91D0}, {0x820C9220, sub_820C9220},
                               {0x820C9270, sub_820C9270}, {0x820C92C0, sub_820C92C0}};
const ScFn kScLastIndex[5] = {{0x820C91A8, sub_820C91A8}, {0x820C91F8, sub_820C91F8}, {0x820C9248, sub_820C9248},
                              {0x820C9298, sub_820C9298}, {0x820C92E8, sub_820C92E8}};
int32_t ScFirstIndex(PPCContext& ctx, u8* base, uint32_t game, uint32_t category) {
  return S32(uint32_t(CallG(ctx, base, kScFirstIndex[category].address, kScFirstIndex[category].fn, game)));
}
int32_t ScLastIndex(PPCContext& ctx, u8* base, uint32_t game, uint32_t category) {
  return S32(uint32_t(CallG(ctx, base, kScLastIndex[category].address, kScLastIndex[category].fn, game)));
}
int32_t ScItemKind(int32_t id) { return id / 10000 % 10; }

// A roster entry points at the character's status: +1 the nation (7 bits), +0x10 ten worn item
// ids (0: none, the first the weapon), +0x38 the character's key.
bool ScIsPlayers(const u8* base, uint32_t status) { return (Load8(base, status + 1) & 0x7F) == kScPlayerNation; }

// Calls f(id) for every item the player's characters wear.
template <typename F>
void ScForEachWornItem(PPCContext& ctx, u8* base, uint32_t game, int32_t roster_count, F f) {
  for (int32_t i = 0; i < roster_count; ++i) {
    const uint32_t entry = uint32_t(G(820C8FE0, game, i));
    if (!ScIsPlayers(base, Load32(base, entry))) continue;
    for (uint32_t slot = 0; slot < 10; ++slot) {
      const uint32_t id = Load32(base, Load32(base, entry) + 0x10 + 4 * slot);
      if (id != 0) f(id);
    }
  }
}

double ScF32(const u8* base, uint32_t a) { return LoadF32(base, a); }
double ScX(const u8* base, uint32_t node) { return ScF32(base, node + 0x1C); }
double ScY(const u8* base, uint32_t node) { return ScF32(base, node + 0x20); }
double ScW(const u8* base, uint32_t node) { return ScF32(base, node + 0x44); }
double ScH(const u8* base, uint32_t node) { return ScF32(base, node + 0x48); }

// fmadds: row * height + top, the row converted from a signed word.
double ScRowY(int32_t row, double height, double top) {
  return double(float(std::fma(double(float(row)), height, top)));
}
// ceil, rounded to single.
double ScCeil(PPCContext& ctx, u8* base, double v) {
  ctx.f1.f64 = v;
  GuestCall(0x8220B540, sub_8220B540, ctx, base, 0, kF1, true);
  return double(float(ctx.f1.f64));
}

// Text at (x, y) in a box of w * h, scale 1. align 0 left, 2 right.
void ScText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t align, uint32_t colour, double x,
            double y, double w = 5000.0, double h = 5000.0) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = 1.0;
  ctx.f5.f64 = w;
  ctx.f6.f64 = h;
  ctx.f7.f64 = ctx.f8.f64 = 0.0;
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}
// The bar behind the list row under the cursor.
void ScCursorBar(PPCContext& ctx, u8* base, uint32_t drawer, double x, double y, double w, double h) {
  ctx.r3.u64 = drawer;
  ctx.r8.u64 = 0xFF643219;
  ctx.r9.u64 = 0x00643219;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = w;
  ctx.f4.f64 = h;
  CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
}
// The icon of an item kind, with the level mark when level is not 0.
void ScKindIcon(PPCContext& ctx, u8* base, uint32_t kind, uint32_t level, uint32_t colour, double x, double y) {
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.r5.u64 = kind;
  ctx.r6.u64 = 0;
  ctx.r7.u64 = level;
  ctx.r8.u64 = colour;
  ctx.r9.u64 = 0;
  CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
}
// Icon `index` of kind 1 (elements) at (x, y) in its own size, through `binding` on the stack.
void ScElementIcon(PPCContext& ctx, u8* base, uint32_t index, uint32_t binding, uint32_t colour, double x, double y) {
  const uint32_t icons = Load32(base, GM(ctx, base) + 0x114);
  const uint64_t sprite = G(820DCF08, icons, 1, index, binding, 0);
  ctx.r5.u64 = sprite;
  ctx.r6.u64 = colour;
  ctx.r7.u64 = 0;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = -1.0;
  CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
}
void ScDrawNode(PPCContext& ctx, u8* base, uint32_t node) { G(821FE0D8, node); }
void ScFormat(PPCContext& ctx, u8* base, uint32_t out, uint32_t value) {
  CallPure(ctx, base, 0x820C8758, sub_820C8758, out, kScFormatInt, value);
}

// UI animations.
bool ScStep(PPCContext& ctx, u8* base, uint32_t set, uint32_t name, uint32_t backwards, double dt) {
  ctx.r3.u64 = set;
  ctx.r5.u64 = name;
  ctx.r6.u64 = backwards;
  ctx.f1.f64 = dt;
  return uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1)) != 0;
}
// Puts the animation `name` on a layer, at its start. [set_at] holds the set.
void ScStartOnLayer(PPCContext& ctx, u8* base, uint32_t set_at, uint32_t layer, uint32_t name) {
  G(821F7720, Load32(base, set_at), layer, name);
  ctx.r3.u64 = Load32(base, set_at);
  ctx.r5.u64 = name;
  ctx.f1.f64 = 0.0;
  CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
  ScStep(ctx, base, Load32(base, set_at), name, 0, 0.0);
}

// ================================================================================================
// WSEquipList: the Eq. Room's item list
// ================================================================================================

// A row of the item list, offsets from the screen + 0x68 * index.
namespace ScItemRow {
constexpr uint32_t kSize = 0x68;
constexpr uint32_t kId = 0x10, kWorn = 0x14, kFree = 0x18, kOwned = 0x1C, kName = 0x20;
constexpr uint32_t kStats = 0x24;                          // four of the equipment's values (+A, +C, +E, +10)
constexpr uint32_t kStat5 = 0x34, kStat6 = 0x38, kStat8 = 0x3C, kStat4 = 0x70;  // the values at +5, +6, +8, +4
constexpr uint32_t kAttributes = 0x40, kResistances = 0x58;  // six each (+1C.., +22..)
constexpr uint32_t kCategory = 0x74;
}  // namespace ScItemRow

namespace ScEq {
constexpr uint32_t kIconKind = 0x15550;      // category + 1
constexpr uint32_t kSkillText = 0x15554;     // the selected item's skill text block
constexpr uint32_t kDetailRoot = 0x15910;    // UI root of the detail panel
constexpr uint32_t kDetailSet = 0x15914;     // its animations
constexpr uint32_t kSkillSet = 0x1591C;      // the skill panel's animations
constexpr uint32_t kHasAbility = 0x15920, kHasSkill = 0x15924;    // what the selected item gives
constexpr uint32_t kShowAbility = 0x15928, kShowSkill = 0x1592C;  // and what of it is shown
constexpr uint32_t kAbility = 0x15930;       // the ability's record
constexpr uint32_t kCount = 0x15934;
constexpr uint32_t kWornText = 0x15938, kFreeText = 0x15948, kStatText = 0x15958;  // number buffers
constexpr uint32_t kDetailOpen = 0x15968;
constexpr uint32_t kRoot = 0x1596C, kSet = 0x15970;  // UI root ('Arrange') and its animations
constexpr uint32_t kScrollTop = 0x159AC, kScrollY = 0x159B8, kScrollRange = 0x159C0;
constexpr uint32_t kArrow = 0x159C4;
constexpr uint32_t kCategoryArrow = 0x159C8, kListArrow = 0x159D4;  // x, y, row height
constexpr uint32_t kFromPartySelect = 0x159E0;
constexpr uint32_t kTabMoving = 0x159E4;
constexpr uint32_t kCategory = 0x159E8, kPhase = 0x159EC, kNextPhase = 0x159F0;
constexpr uint32_t kList = 0x159F4, kSelected = 0x159F8, kVisibleRows = 0x15A04, kTopRow = 0x15A08, kCursorRow = 0x15A0C;
constexpr uint32_t kCategoryCursor = 0x15A18, kCategoryIndex = 0x15A1C;
enum Phase { kCategories = 1, kItems = 2, kToItems = 3, kToCategories = 4, kDetailOpening = 5, kDetailClosing = 6 };
}  // namespace ScEq

uint32_t ScSelectedItem(const u8* base, uint32_t screen) {
  return screen + Load32(base, screen + ScEq::kSelected) * ScItemRow::kSize;
}

// WSEquipList_DrawColumnHeaders(screen): the bar over the category under the cursor (0_README1 cut
// into five rows) and the names of the five categories (+0x15980..) at their nodes.
void Native_WSEquipList_DrawColumnHeaders(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x120);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t colour = Load32(base, uint32_t(G(821F66C8, Load32(base, screen + ScEq::kSet), 1)) + 0x30);
  const auto find = [&](uint32_t name) { return FindChild(ctx, base, Load32(base, screen + ScEq::kRoot), name); };
  // "0_DUMMY4", "0_DUMMY41", "0_DUMMY411", "0_DUMMY4111", "0_DUMMY41111"
  static constexpr uint32_t kNodes[5] = {0x820022DC, 0x820022D0, 0x820023E0, 0x8200333C, 0x82005400};
  double x[5], y[5];
  for (int i = 0; i < 5; ++i) {
    x[i] = ScX(base, find(kNodes[i]));
    y[i] = ScY(base, find(kNodes[i]));
  }
  const uint32_t box = find(0x820023EC);  // "0_README1"
  const double height = Fmuls(ScH(base, box), LoadF32(base, 0x82000E88));  // 0.2f
  const double bar_x = ScX(base, box), bar_y = ScY(base, box), bar_w = ScW(base, box);
  ScDrawNode(ctx, base, find(kScGroup3));
  ScCursorBar(ctx, base, drawer, bar_x, ScRowY(S32(Load32(base, screen + ScEq::kCategoryIndex)), height, bar_y), bar_w,
              height);
  for (uint32_t i = 0; i < 5; ++i)
    ScText(ctx, base, drawer, Load32(base, screen + 0x15980 + 4 * i), 0, colour, x[i], y[i]);
}

// WSEquipList_BuildList(screen, category): the rows of every item of a category that the player
// has: id, name, count and the equipment's values. Then the copies the player's characters wear
// are counted (not for category 4, which cannot be worn) and taken off the free ones, and the
// scroll list starts at its first row with 9 rows on screen.
void W_WSEquipList_BuildList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x10, 0x15540});
  w.push_back({c.r3.u32 + ScEq::kCount, 4});
  w.push_back({c.r3.u32 + 0x15978, 8});
  w.push_back({c.r3.u32 + ScEq::kCategory, 4});
}
void Native_WSEquipList_BuildList(PPCContext& ctx, u8* base) {
  namespace R = ScItemRow;
  const uint32_t screen = ctx.r3.u32, category = ctx.r4.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t count_at = screen + ScEq::kCount;
  Store32(base, count_at, 0);
  Store32(base, screen + ScEq::kCategory, category);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, screen + 0x10, 0, 0x15540);
  const uint32_t game = ScGame(ctx, base);
  const int32_t roster_count = S32(uint32_t(G(820C8F70, game)));

  int32_t first = 0, last = 0;
  if (const uint32_t c = Load32(base, screen + ScEq::kCategory); c < 5) {
    // The category's two header texts.
    static constexpr uint32_t kHeaders[5][2] = {
        {0x271B, 0x271D}, {0x271C, 0x271E}, {0x2724, 0x271C}, {0x271E, 0x271B}, {0x271D, 0x2724}};
    first = ScFirstIndex(ctx, base, game, c);
    last = ScLastIndex(ctx, base, game, c);
    Store32(base, screen + 0x15978, Text(ctx, base, game, kHeaders[c][0]));
    Store32(base, screen + 0x1597C, Text(ctx, base, game, kHeaders[c][1]));
  }

  const int32_t end = S32(uint32_t(last) + 1);
  for (int32_t i = first; i < end; ++i) {
    const uint32_t owned = Load8(base, uint32_t(G(820CA310, game + 0x3834, i)));
    if (owned == 0) continue;
    const uint32_t row = screen + Load32(base, count_at) * R::kSize;
    Store32(base, row + R::kOwned, owned);
    Store32(base, row + R::kFree, owned);
    const uint32_t item = uint32_t(G(820C9BC0, game, i));
    Store32(base, row + R::kId, Load32(base, item));
    Store32(base, row + R::kName, ScItemName(ctx, base, game, Load32(base, row + R::kId)));
    const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, item)));
    Store32(base, row + R::kCategory, category);
    if (equip != 0) {
      for (uint32_t n = 0; n < 6; ++n) {
        Store32(base, row + R::kAttributes + 4 * n, ScS8(base, equip + 0x1C + n));
        Store32(base, row + R::kResistances + 4 * n, ScS8(base, equip + 0x22 + n));
      }
      for (uint32_t n = 0; n < 4; ++n) Store32(base, row + R::kStats + 4 * n, ScS16(base, equip + 0xA + 2 * n));
      Store32(base, row + R::kStat5, ScS8(base, equip + 5));
      Store32(base, row + R::kStat6, ScS16(base, equip + 6));
      Store32(base, row + R::kStat8, ScS16(base, equip + 8));
      Store32(base, row + R::kStat4, ScS8(base, equip + 4));
    }
    ScAdd(base, count_at, 1);
  }

  if (Load32(base, count_at) == 0) return;
  if (Load32(base, screen + ScEq::kCategory) != 4) {
    ScForEachWornItem(ctx, base, game, roster_count, [&](uint32_t id) {
      for (uint32_t n = 0; n < kScMaxRows; ++n) {
        const uint32_t row = screen + n * R::kSize;
        if (Load32(base, row + R::kId) != id) continue;
        ScAdd(base, row + R::kWorn, 1);
        Store32(base, row + R::kFree, Load32(base, row + R::kOwned) - Load32(base, row + R::kWorn));
      }
    });
  }
  G(8212F4A0, screen + ScEq::kList, Load32(base, count_at), 0, 9, 0);
}

// ------------------------------------------------------------------------------------------------
// WSEquipList_Update(screen, f1 dt)
// ------------------------------------------------------------------------------------------------

// ArrowSystem calls on the screen's arrow (+0x159C4).
void ScArrowCall(PPCContext& ctx, u8* base, uint32_t screen, uint32_t address, GuestFn fn, double f1) {
  ctx.r3.u64 = Load32(base, screen + ScEq::kArrow);
  ctx.f1.f64 = f1;
  CallSet(ctx, base, address, fn, kR3, kF1);
}
// The arrow's place for a row of the categories or of the list: {x, y, row height} at `place`.
double ScArrowY(const u8* base, uint32_t screen, uint32_t place, uint32_t row_at) {
  return ScRowY(S32(Load32(base, screen + row_at)), LoadF32(base, screen + place + 8), LoadF32(base, screen + place + 4));
}
// Puts the arrow at a row at once, its idle animation restarted.
void ScArrowJump(PPCContext& ctx, u8* base, uint32_t screen, uint32_t place, uint32_t row_at) {
  ScArrowCall(ctx, base, screen, 0x821602B8, sub_821602B8, 0.0);
  ctx.r3.u64 = Load32(base, screen + ScEq::kArrow);
  ctx.f1.f64 = LoadF32(base, screen + place);
  ctx.f2.f64 = ScArrowY(base, screen, place, row_at);
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
}
// Sends the arrow gliding to a row in 0.2 s.
void ScArrowGlide(PPCContext& ctx, u8* base, uint32_t screen, uint32_t place, uint32_t row_at) {
  G(82160168, Load32(base, screen + ScEq::kArrow));
  ctx.r3.u64 = Load32(base, screen + ScEq::kArrow);
  ctx.f1.f64 = LoadF32(base, screen + place);
  ctx.f2.f64 = ScArrowY(base, screen, place, row_at);
  ctx.f3.f64 = LoadF32(base, 0x82000E88);  // 0.2f
  CallSet(ctx, base, 0x82160190, sub_82160190, kR3, kF1 | kF2 | kF3);
  ScArrowCall(ctx, base, screen, 0x82160180, sub_82160180, 0.0);
}
// The scroll bar's button at the list's scroll position.
void ScPlaceScrollBar(PPCContext& ctx, u8* base, uint32_t screen) {
  ctx.r3.u64 = screen + ScEq::kList;
  CallSet(ctx, base, 0x8212F5D0, sub_8212F5D0, kR3, 0);
  const double y = double(float(std::fma(ctx.f1.f64, double(LoadF32(base, screen + ScEq::kScrollRange)),
                                         double(LoadF32(base, screen + ScEq::kScrollTop)))));
  StoreF32(base, screen + ScEq::kScrollY, float(y));
  const uint32_t button = FindChild(ctx, base, Load32(base, screen + ScEq::kRoot), 0x82004F9C);  // "botton_scroll"
  StoreF32(base, button + 0x20, float(y));
}
uint32_t ScListInput(PPCContext& ctx, u8* base, uint32_t screen, double dt) {
  ctx.r3.u64 = screen + ScEq::kList;
  ctx.f1.f64 = dt;
  return uint32_t(CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1));
}

// The phases that slide between the category tabs and the item list: the list still scrolls, the
// arrow glides, and Group3 and Group2 run (backwards on the way back to the tabs).
void ScEqSlide(PPCContext& ctx, u8* base, uint32_t screen, double dt, bool to_categories) {
  ScListInput(ctx, base, screen, dt);
  ctx.r5.u64 = 0;
  ScArrowCall(ctx, base, screen, 0x82160208, sub_82160208, dt);
  ScPlaceScrollBar(ctx, base, screen);
  const bool moving3 = ScStep(ctx, base, Load32(base, screen + ScEq::kSet), kScGroup3, to_categories, dt);
  const bool moving2 = ScStep(ctx, base, Load32(base, screen + ScEq::kSet), kScGroup2, to_categories, dt);
  // On the way back only Group3 counts.
  if (moving3 || (moving2 && !to_categories)) return;
  Store32(base, screen + ScEq::kNextPhase, to_categories ? ScEq::kCategories : ScEq::kItems);
}

// The detail panel of the item opens or closes: weapons and category 1 use Group3 (values) and
// Group4 (ability), category 2 only Group4, category 3 Group6 (skill). Back to the list when done.
void ScEqDetailMoves(PPCContext& ctx, u8* base, uint32_t screen, double dt, bool closing) {
  bool moving;
  switch (Load32(base, screen + ScEq::kCategory)) {
    case 0:
    case 1: {
      const bool moving3 = ScStep(ctx, base, Load32(base, screen + ScEq::kDetailSet), kScGroup3, closing, dt);
      const bool moving4 = ScStep(ctx, base, Load32(base, screen + ScEq::kDetailSet), kScGroup4, closing, dt);
      moving = moving3 || moving4;
      break;
    }
    case 2: moving = ScStep(ctx, base, Load32(base, screen + ScEq::kDetailSet), kScGroup4, closing, dt); break;
    case 3: moving = ScStep(ctx, base, Load32(base, screen + ScEq::kSkillSet), kScGroup6, closing, dt); break;
    default: return;
  }
  if (!moving) Store32(base, screen + ScEq::kNextPhase, ScEq::kItems);
}

constexpr uint32_t kScCueAccept = 0x820020F4;  // "5020007"
constexpr uint32_t kScCueBuzzer = 0x82002990;  // "5020004"
constexpr uint32_t kScButtonDetail = 4;

// The item list has the cursor: the detail button opens or closes the panel, B closes it or goes
// back to the categories; while the panel is open it follows the cursor.
void ScEqItems(PPCContext& ctx, u8* base, uint32_t screen, uint32_t pad, double dt) {
  namespace R = ScItemRow;
  if (ScListInput(ctx, base, screen, dt) != 0x7FFFFFFF)
    ScArrowJump(ctx, base, screen, ScEq::kListArrow, ScEq::kCursorRow);
  ScArrowCall(ctx, base, screen, 0x821602C8, sub_821602C8, dt);
  ScPlaceScrollBar(ctx, base, screen);

  const auto has_detail = [&] {  // an item that can be worn
    const uint32_t row = ScSelectedItem(base, screen);
    return Load32(base, row + R::kId) != 0 && Load32(base, row + R::kCategory) != 4;
  };
  const uint32_t open_at = screen + ScEq::kDetailOpen;
  if (uint32_t(G(820C70E0, pad, kScButtonDetail, 0)) != 0 && Load32(base, screen + ScEq::kCount) != 0) {
    if (has_detail()) {
      PlayCue(ctx, base, kScCueAccept);
      const int32_t open = S32(Load32(base, open_at) + 1) % 2;
      Store32(base, open_at, uint32_t(open));
      if (open == 0) {
        Store32(base, screen + ScEq::kNextPhase, ScEq::kDetailClosing);
      } else {
        const uint32_t layer = Load32(base, ScSelectedItem(base, screen) + R::kCategory) == 2 ? 3 : 2;
        ScStartOnLayer(ctx, base, screen + ScEq::kDetailSet, layer, kScGroup4);
        Store32(base, screen + ScEq::kNextPhase, ScEq::kDetailOpening);
      }
    }
  } else if (uint32_t(G(820C70E0, pad, kButtonB, 0)) != 0) {
    if (Load32(base, open_at) != 1) {
      ScArrowGlide(ctx, base, screen, ScEq::kCategoryArrow, ScEq::kCategoryIndex);
      Store32(base, screen + ScEq::kNextPhase, ScEq::kToCategories);
      PlayCue(ctx, base, kScCueAccept);
    } else if (has_detail()) {
      Store32(base, open_at, 0);
      Store32(base, screen + ScEq::kNextPhase, ScEq::kDetailClosing);
    }
  }

  // The panel of the selected item: its ability or its skill.
  if (Load32(base, open_at) != 1 || Load32(base, screen + ScEq::kCount) == 0) return;
  if (Load32(base, ScSelectedItem(base, screen) + R::kId) == 0) return;
  if (Load32(base, screen + ScEq::kCategory) != 4) {
    Store32(base, screen + ScEq::kShowAbility, 0);
    Store32(base, screen + ScEq::kShowSkill, 0);
    Store32(base, screen + ScEq::kHasAbility, 0);
    Store32(base, screen + ScEq::kHasSkill, 0);
    G(82145A40, screen);
  }
  const uint32_t category = Load32(base, ScSelectedItem(base, screen) + R::kCategory);
  if (category <= 2 && Load32(base, screen + ScEq::kHasAbility) != 0)
    Store32(base, screen + ScEq::kShowAbility, 1);
  else if ((category <= 1 || category == 3) && Load32(base, screen + ScEq::kHasSkill) != 0)
    Store32(base, screen + ScEq::kShowSkill, 1);
}

// The category tabs have the cursor: the list shows the category under it (rebuilt each frame), A
// goes into the list, B leaves to the HQ menu or to party select.
void ScEqCategories(PPCContext& ctx, u8* base, uint32_t screen, uint32_t pad, double dt) {
  ctx.r3.u64 = screen + ScEq::kCategoryCursor;
  ctx.f1.f64 = dt;
  const bool moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1)) != 0;
  if (moved) ScArrowJump(ctx, base, screen, ScEq::kCategoryArrow, ScEq::kCategoryIndex);
  ScArrowCall(ctx, base, screen, 0x821602C8, sub_821602C8, dt);
  if (const uint32_t c = Load32(base, screen + ScEq::kCategoryIndex); c < 5) {
    Store32(base, screen + ScEq::kCategory, c);
    Store32(base, screen + ScEq::kIconKind, c + 1);
  }
  G(82145F18, screen, Load32(base, screen + ScEq::kCategory));

  // A new category: the list slides in (Group2 on layer 2).
  const uint32_t moving_at = screen + ScEq::kTabMoving;
  if (moved && Load32(base, moving_at) == 0) {
    ScStartOnLayer(ctx, base, screen + ScEq::kSet, 2, kScGroup2);
    Store32(base, moving_at, 1);
  }
  if (Load32(base, moving_at) != 0 && !ScStep(ctx, base, Load32(base, screen + ScEq::kSet), kScGroup2, 0, dt))
    Store32(base, moving_at, 0);

  if (Load32(base, moving_at) == 0) {
    if (uint32_t(G(820C70E0, pad, kButtonB, 0)) != 0) {
      if (Load32(base, screen + ScEq::kDetailOpen) != 1) {
        if (Load32(base, screen + ScEq::kFromPartySelect) != 0) {
          Store32(base, screen + ScEq::kFromPartySelect, 0);
          G(8215EC70, Load32(base, 0x825E21B8), 4);
        } else {
          G(82155910, Load32(base, 0x825E2168), 4);
        }
      }
    } else if (uint32_t(G(820C70E0, pad, kButtonA, 0)) != 0) {
      if (S32(Load32(base, screen + ScEq::kCount)) > 0) {
        ScArrowGlide(ctx, base, screen, ScEq::kListArrow, ScEq::kCursorRow);
        ScStartOnLayer(ctx, base, screen + ScEq::kSet, 3, kScGroup2);
        Store32(base, screen + ScEq::kNextPhase, ScEq::kToItems);
        PlayCue(ctx, base, kScCueAccept);
      } else {
        PlayCue(ctx, base, kScCueBuzzer);
      }
    }
  }
  ScPlaceScrollBar(ctx, base, screen);
}

// Runs the phase (+0x159EC), after taking over the one asked for. The scroll bar's node (found
// inside, its y at +0x20) is not watched: a plain store of the same value.
void W_WSEquipList_Update(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScEq::kIconKind, 4});
  w.push_back({c.r3.u32 + ScEq::kHasAbility, 0x15A28 - ScEq::kHasAbility});
}
void Native_WSEquipList_Update(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xD0);
  const uint32_t pad = Load32(base, GM(ctx, base));
  Store32(base, screen + ScEq::kPhase, Load32(base, screen + ScEq::kNextPhase));
  switch (Load32(base, screen + ScEq::kPhase)) {
    case ScEq::kCategories: return ScEqCategories(ctx, base, screen, pad, dt);
    case ScEq::kItems: return ScEqItems(ctx, base, screen, pad, dt);
    case ScEq::kToItems: return ScEqSlide(ctx, base, screen, dt, false);
    case ScEq::kToCategories: return ScEqSlide(ctx, base, screen, dt, true);
    case ScEq::kDetailOpening: return ScEqDetailMoves(ctx, base, screen, dt, false);
    case ScEq::kDetailClosing: return ScEqDetailMoves(ctx, base, screen, dt, true);
    default: return;
  }
}

// ------------------------------------------------------------------------------------------------
// WSEquipList_DrawList(screen)
// ------------------------------------------------------------------------------------------------

// The values of the selected item, on the detail panel (nodes under +0x15910): its name, then
// lines of label and value in two columns, then six element icons with the resistances. A value of
// 0 shows as the text +0x15994.
void ScEqDrawValues(PPCContext& ctx, u8* base, const Frame& frame, uint32_t screen, uint32_t drawer, uint32_t group3,
                    double name_x, double name_y, const double (&x)[4], double y) {
  namespace R = ScItemRow;
  const auto format = [&](uint32_t out, uint32_t field) {
    const uint32_t value = Load32(base, ScSelectedItem(base, screen) + field);
    if (value == 0)
      CallPure(ctx, base, 0x820C8758, sub_820C8758, frame.At(out), kScFormatStr, Load32(base, screen + 0x15994));
    else
      ScFormat(ctx, base, frame.At(out), value);
  };
  // The number buffers on the stack: 0x70 + 0x10 * n for eight values, then the two groups of six.
  constexpr uint32_t kAttributeText = 0xF0, kResistanceText = 0x150;
  for (uint32_t n = 0; n < 6; ++n) {
    format(kAttributeText + 0x10 * n, R::kAttributes + 4 * n);
    format(kResistanceText + 0x10 * n, R::kResistances + 4 * n);
  }
  format(0x70, R::kStat4);
  format(0xA0, R::kStat6);
  format(0xD0, R::kStat8);
  format(0xE0, R::kStat5);
  format(0xC0, R::kStats);
  format(0x90, R::kStats + 4);
  format(0x80, R::kStats + 8);
  format(0xB0, R::kStats + 0xC);

  // White, as opaque as the panel's layer 1.
  const uint32_t layer = uint32_t(G(821F66C8, Load32(base, screen + ScEq::kDetailSet), 1));
  const uint32_t colour = uint32_t(Load8(base, layer + 0x30)) << 24 | 0xFFFFFF;
  ScDrawNode(ctx, base, group3);
  const auto text = [&](uint32_t string, uint32_t align, double tx, double ty) {
    ScText(ctx, base, drawer, string, align, colour, tx, ty);
  };
  text(Load32(base, ScSelectedItem(base, screen) + R::kName), 0, name_x, name_y);

  // {label field, value buffer} of the left and the right column, 28 apart.
  struct Line {
    uint32_t label[2], value[2];
  };
  static constexpr Line kLines[8] = {
      {{0x158D8, 0x158DC}, {0x70, 0xE0}},  {{0x158D0, 0x158D4}, {0xA0, 0xD0}},  {{0x158E0, 0x158F8}, {0xF0, 0xC0}},
      {{0x158E4, 0x158FC}, {0x100, 0x80}}, {{0x158E8, 0x15900}, {0x110, 0x90}}, {{0x158EC, 0x15904}, {0x120, 0xB0}},
      {{0x158F0, 0}, {0x130, 0}},          {{0x158F4, 0}, {0x140, 0}}};
  for (int line = 0; line < 8; ++line) {
    const double line_y = line == 0 ? y : Fadds(y, 28.0 * line);
    for (int side = 0; side < 2 && kLines[line].label[side] != 0; ++side) {
      text(Load32(base, screen + kLines[line].label[side]), 0, x[2 * side], line_y);
      text(frame.At(kLines[line].value[side]), 2, x[2 * side + 1], line_y);
    }
  }

  const uint32_t binding = frame.At(0x1B0);
  G(821FDF08, binding);
  static constexpr uint32_t kElements[3][2] = {{2, 0}, {1, 3}, {4, 5}};
  for (int line = 0; line < 3; ++line) {
    for (int side = 0; side < 2; ++side) {
      const uint32_t element = kElements[line][side];
      ScElementIcon(ctx, base, element, binding, colour, x[2 * side], Fadds(y, 227.0 + 28.0 * line));
      text(frame.At(kResistanceText + 0x10 * element), 2, x[2 * side + 1], Fadds(y, 224.0 + 28.0 * line));
    }
  }
  G(821FDB18, binding);
}

// The rows on screen (kind icon, name, and the counts: free, worn, and the value +0x70), the bar
// under the cursor, then the selected item's detail panel with its values and its ability or
// skill. Nodes are looked up by name each time, as the original does (some of them twice).
void W_WSEquipList_DrawList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScEq::kWornText, 0x30});  // the three number buffers
}
void Native_WSEquipList_DrawList(PPCContext& ctx, u8* base) {
  namespace R = ScItemRow;
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x6F0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t top_row = Load32(base, screen + ScEq::kTopRow);
  const uint32_t colour = Load32(base, uint32_t(G(821F66C8, Load32(base, screen + ScEq::kSet), 3)) + 0x30);
  const auto find = [&](uint32_t name) { return FindChild(ctx, base, Load32(base, screen + ScEq::kRoot), name); };
  const uint32_t name_node = find(kScDummy), stat_node = find(kScDummy1);
  const uint32_t worn_node = find(0x82002A34);  // "0_DUMMY7"
  const uint32_t free_node = find(kScDummy2), box = find(kScReadme);
  const double box_x = ScX(base, box), box_w = ScW(base, box);
  double y = ScY(base, box);
  const double row_height = ScCeil(ctx, base, Fmuls(ScH(base, box), LoadF32(base, 0x82004FC0)));  // 1/9
  const double name_x = ScX(base, name_node), name_w = ScW(base, name_node), name_h = ScH(base, name_node);
  const double stat_x = Fadds(ScW(base, stat_node), ScX(base, stat_node));
  const double worn_x = Fadds(ScW(base, worn_node), ScX(base, worn_node));
  const double free_x = Fadds(ScW(base, free_node), ScX(base, free_node));
  const double icon_x = ScX(base, find(kScIconSword));
  const double icon_w = ScW(base, find(kScIconSword));
  ScDrawNode(ctx, base, find(kScGroup2));

  if (Load32(base, screen + ScEq::kCount) != 0) {
    const uint32_t phase = Load32(base, screen + ScEq::kPhase);
    if (phase == ScEq::kItems || phase == ScEq::kDetailOpening || phase == ScEq::kDetailClosing) {
      const int32_t cursor = S32(Load32(base, screen + ScEq::kCursorRow));
      // The original converts the row through the stack slot that is a text buffer later.
      Store64(base, frame.At(0x70), uint64_t(int64_t(cursor)));
      ScCursorBar(ctx, base, drawer, Fadds(icon_w, box_x), ScRowY(cursor, row_height, y), Fsubs(box_w, icon_w),
                  row_height);
    }
    for (int32_t i = 0; i < S32(Load32(base, screen + ScEq::kVisibleRows)); ++i) {
      const uint32_t row = screen + (top_row + uint32_t(i)) * R::kSize;
      ScFormat(ctx, base, screen + ScEq::kWornText, Load32(base, row + R::kWorn));
      ScFormat(ctx, base, screen + ScEq::kFreeText, Load32(base, row + R::kFree));
      ScFormat(ctx, base, screen + ScEq::kStatText, Load32(base, row + R::kStat4));
      const double text_y = Fadds(y, 2.0);
      ScText(ctx, base, drawer, Load32(base, row + R::kName), 0, colour, name_x, text_y, name_w, name_h);
      ScKindIcon(ctx, base, Load32(base, screen + ScEq::kIconKind), 0, colour, icon_x, text_y);
      if (Load32(base, screen + ScEq::kCategory) != 4) {
        ScText(ctx, base, drawer, screen + ScEq::kStatText, 2, colour, stat_x, text_y);
        ScText(ctx, base, drawer, screen + ScEq::kWornText, 2, colour, worn_x, text_y);
      }
      ScText(ctx, base, drawer, screen + ScEq::kFreeText, 2, colour, free_x, text_y);
      y = Fadds(row_height, y);
    }
  }

  // The detail panel's nodes.
  const auto find_detail = [&](uint32_t name) {
    return FindChild(ctx, base, Load32(base, screen + ScEq::kDetailRoot), name);
  };
  const uint32_t group3 = find_detail(kScGroup3), group4 = find_detail(kScGroup4);
  constexpr uint32_t kDummy6 = 0x8200230C, kDummy61 = 0x82002300;  // "0_DUMMY6", "0_DUMMY61"
  constexpr uint32_t kDummy612 = 0x820050F4, kDummy8 = 0x820029D4;  // "0_DUMMY612", "0_DUMMY8"
  const double title_x = ScX(base, find_detail(kDummy6));
  const double title_y = ScY(base, find_detail(kDummy6));
  double column[4];  // the left column's labels and values, the right column's
  column[0] = ScX(base, find_detail(kDummy61));
  const double line_y = ScY(base, find_detail(kDummy61));
  const double column_w = ScW(base, find_detail(kDummy61));
  column[1] = Fadds(column_w, column[0]);
  column[2] = ScX(base, find_detail(kDummy612));
  column[3] = Fadds(column[2], column_w);
  find_detail(0x820050E4);  // "0_icon_sword1", twice, not used
  find_detail(0x820050E4);
  const double ability_x = ScX(base, find_detail(kDummy8));
  const double ability_y = ScY(base, find_detail(kDummy8));

  // Categories 0 and 1 have values; 2 only an ability, 3 only a skill.
  const uint32_t category = Load32(base, ScSelectedItem(base, screen) + R::kCategory);
  if (category != 3 && category != 2 && category != 4)
    ScEqDrawValues(ctx, base, frame, screen, drawer, group3, title_x, title_y, column, line_y);
  if (Load32(base, ScSelectedItem(base, screen) + R::kCategory) == 4) return;
  if (Load32(base, screen + ScEq::kHasAbility) != 0 && Load32(base, screen + ScEq::kShowAbility) != 0) {
    const uint32_t layer = uint32_t(G(821F6790, Load32(base, screen + ScEq::kDetailSet), kScGroup4));
    const uint32_t white = uint32_t(Load8(base, layer + 0x30)) << 24 | 0xFFFFFF;
    ScDrawNode(ctx, base, group4);
    ctx.f1.f64 = ability_x;
    ctx.f2.f64 = ability_y;
    ctx.r5.u64 = Load32(base, screen + ScEq::kAbility);
    ctx.r6.u64 = 0;
    ctx.r7.u64 = white;
    ctx.r8.u64 = 1;
    CallSet(ctx, base, 0x820E4648, sub_820E4648, kR5 | kR6 | kR7 | kR8, kF1 | kF2);
  } else if (Load32(base, screen + ScEq::kHasSkill) != 0 && Load32(base, screen + ScEq::kShowSkill) != 0) {
    const uint32_t layer = uint32_t(G(821F66C8, Load32(base, screen + ScEq::kSkillSet), 1));
    G(820EEAF0, screen + ScEq::kSkillText, uint32_t(Load8(base, layer + 0x30)) << 24 | 0xFFFFFF);
  }
}

// ================================================================================================
// WSForge: the Smithy's lists
// ================================================================================================

// A row of the forge list, offsets from the forge + 0x114 * index (the rows start at +0x70).
namespace ScForgeRow {
constexpr uint32_t kSize = 0x114;
constexpr uint32_t kId = 0x70, kWorn = 0x74, kFree = 0x78, kOwned = 0x7C, kName = 0x80;
constexpr uint32_t kCharName = 0x84, kCharKey = 0x88;  // whose weapon it is (upgrade list)
constexpr uint32_t kAttributes = 0x8C, kResistances = 0xA4;  // six each
constexpr uint32_t kStat4 = 0xBC;
constexpr uint32_t kPrice = 0xC0;
constexpr uint32_t kStats = 0xC4, kStat5 = 0xD4;
constexpr uint32_t kNextLevel = 0xD8;
constexpr uint32_t kMaterials = 0xDC, kNeeded = 0xE8;  // three ids, three counts
constexpr uint32_t kColour = 0xF4;
constexpr uint32_t kMaterialState = 0xF8;   // per material: 0 too few, 1 enough, 2 not needed
constexpr uint32_t kMaterialOwned = 0x104;  // per material: how many the player has
constexpr uint32_t kElement = 0x110;        // the character's element icon
constexpr uint32_t kStat6 = 0x114, kStat8 = 0x118;
constexpr uint32_t kKind = 0x11C;    // the category it is listed under (3, 4, 7 on the sell list)
constexpr uint32_t kOrder = 0x120;   // the character's place in the roster
constexpr uint32_t kUnknown = 0x124;  // 1: the player has never seen the next weapon
constexpr uint32_t kOldStats = 0x128, kOldStat5 = 0x138, kOldAttributes = 0x13C, kOldResistances = 0x154;
constexpr uint32_t kOldStat6 = 0x16C, kOldStat8 = 0x170;  // the weapon now worn
constexpr uint32_t kOldId = 0x174, kLevel = 0x178;
constexpr uint32_t kGlow = 0x17C, kGlowAlpha = 0x180;  // the "new" mark fades with this
}  // namespace ScForgeRow

namespace ScFg {
constexpr uint32_t kRows = 0x70, kRowsSize = kScMaxRows * ScForgeRow::kSize;
constexpr uint32_t kSortRows = kRows + kRowsSize;           // 0x38A10: a copy of the rows, for sorting
constexpr uint32_t kSortPointers = kSortRows + kRowsSize;   // 0x713B0: a pointer to each
constexpr uint32_t kOwned = kSortPointers + 4 * kScMaxRows;  // 0x720D0: the owned items
constexpr uint32_t kMode = 0x76284, kSelected = 0x76294, kVisibleRows = 0x762A0, kTopRow = 0x762A4;
constexpr uint32_t kMoney = 0x763B8, kRowCount = 0x763BC, kOwnedCount = 0x763C0;
constexpr uint32_t kCharTexture = 0x76950;  // the 41 small portraits
constexpr uint32_t kCharKeys = 0x76954;     // the character key at each portrait's place, or -1
constexpr uint32_t kCanEquip = 0x769F8;     // per portrait: can wear the item
constexpr uint32_t kPortraits = 41;
constexpr uint32_t kNewMark = 0x76F44;      // the sprite of the "new" mark
constexpr uint32_t kLongestName = 0x773FC;  // the name of the most expensive item (20 characters)
}  // namespace ScFg

// An entry of the owned items (forge + 0x14 * index).
namespace ScOwned {
constexpr uint32_t kSize = 0x14;
constexpr uint32_t kId = ScFg::kOwned, kFree = kId + 4, kWorn = kId + 8, kTotal = kId + 0xC, kName = kId + 0x10;
}  // namespace ScOwned

// WSForge_CompareRowsByKeyDesc(a, b): qsort order of two row pointers, by the character's roster
// place (+0xB0 of a row, 0x120 above), larger first; equal ones by the pointers' addresses.
void Native_WSForge_CompareRowsByKeyDesc(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  const int32_t key_a = S32(Load32(base, Load32(base, a) + 0xB0)), key_b = S32(Load32(base, Load32(base, b) + 0xB0));
  int32_t order;
  if (key_a != key_b)
    order = key_a < key_b ? 1 : -1;
  else
    order = a < b ? 1 : a == b ? 0 : -1;
  ctx.r3.s64 = order;
}

// WSForge_LoadCharIcons(forge): loads the texture of the small portraits, and sets which character
// of the player's is at which portrait. The characters come from a copy of the saved progress
// ([GlobalManager+C4] + 4, 0x3798 bytes): 120 records of 0x3C bytes from +0x1B79, +0 the nation, +0x37
// the key.
void W_WSForge_LoadCharIcons(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScFg::kCharTexture, 4 + 4 * ScFg::kPortraits});
}
void Native_WSForge_LoadCharIcons(PPCContext& ctx, u8* base) {
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x3910);
  const uint32_t path = frame.At(0x50), progress = frame.At(0x150);
  const uint32_t saved = Load32(base, GM(ctx, base) + 0xC4);
  CallPure(ctx, base, 0x8220A910, sub_8220A910, progress, saved != 0 ? saved + 4 : 0, 0x3798);
  Store32(base, forge + ScFg::kCharTexture, 0);
  // "%sICON\CHAR\SMALL\UH000" with the data root
  CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82005488, Load32(base, Load32(base, 0x825E2840) + 0x40));
  const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
  Store32(base, forge + ScFg::kCharTexture, texture);
  for (uint32_t i = 0; i < ScFg::kPortraits; ++i) Store32(base, forge + ScFg::kCharKeys + 4 * i, 0xFFFFFFFF);
  for (uint32_t i = 0; i < 0x78; ++i) {
    const uint32_t record = progress + 0x1B79 + 0x3C * i;
    const uint32_t key = Load32(base, record + 0x37);
    if (S32(key) <= 0 || (Load8(base, record) & 0x7F) != kScPlayerNation) continue;
    const int32_t place = S32(uint32_t(G(821681C8, key)));
    if (place >= 0 && place < S32(ScFg::kPortraits)) Store32(base, forge + ScFg::kCharKeys + 4 * uint32_t(place), key);
  }
}

// WSForge_MarkCharsWhoCanEquip(forge, item id): which portraits light up. Upgrading a weapon: the
// one of the character whose weapon is selected; else every character whose class (1..19) is in the
// equipment's class bits (+0x14).
void W_WSForge_MarkCharsWhoCanEquip(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScFg::kCanEquip, 4 * ScFg::kPortraits});
}
void Native_WSForge_MarkCharsWhoCanEquip(PPCContext& ctx, u8* base) {
  const uint32_t forge = ctx.r3.u32, id = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t game = ScGame(ctx, base);
  for (uint32_t i = 0; i < ScFg::kPortraits; ++i) Store32(base, forge + ScFg::kCanEquip + 4 * i, 0);
  if (Load32(base, forge + ScFg::kMode) == 0) {
    const uint32_t row = forge + Load32(base, forge + ScFg::kSelected) * ScForgeRow::kSize;
    const int32_t place = S32(uint32_t(G(821681C8, Load32(base, row + ScForgeRow::kCharKey))));
    if (place >= 0 && place < S32(ScFg::kPortraits)) Store32(base, forge + ScFg::kCanEquip + 4 * uint32_t(place), 1);
    return;
  }
  const uint32_t equip = uint32_t(G(820C9C60, game, id));
  if (equip == 0) return;
  for (uint32_t i = 0; i < ScFg::kPortraits; ++i) {
    const uint32_t key = Load32(base, forge + ScFg::kCharKeys + 4 * i);
    if (S32(key) <= 0) continue;
    const uint32_t status = uint32_t(G(820C9028, game, key));
    const int32_t character_class = int8_t(G(820D1AA0, status));
    const bool valid = character_class >= 1 && character_class <= 19;
    Store32(base, forge + ScFg::kCanEquip + 4 * i, valid ? (1u << character_class) & Load32(base, equip + 0x14) : 0);
  }
}

// WSForge_UpdateRowColors(forge): white for a row the player can make: enough of all three
// materials (or none needed), the money for it, a weapon below level 9 and a known result.
void W_WSForge_Rows(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScFg::kRows, ScFg::kRowsSize});
}
void Native_WSForge_UpdateRowColors(PPCContext& ctx, u8* base) {
  namespace R = ScForgeRow;
  const uint32_t forge = ctx.r3.u32;
  for (uint32_t i = 0; i < kScMaxRows; ++i) {
    const uint32_t row = forge + i * R::kSize;
    const auto value = [&](uint32_t field) { return S32(Load32(base, row + field)); };
    const bool can = value(R::kMaterialState) != 0 && value(R::kMaterialState + 4) != 0 &&
                     value(R::kMaterialState + 8) != 0 && S32(Load32(base, forge + ScFg::kMoney)) >= value(R::kPrice) &&
                     value(R::kLevel) < 9 && value(R::kUnknown) != 1;
    Store32(base, row + R::kColour, can ? kScWhite : kScGrey);
  }
}

// WSForge_BuildOwnedList(forge): appends everything the player has to the owned items: first the
// weapons the characters wear (one entry each: worn 1, total 1), then the items with an inventory
// count. Worn copies of anything but weapons are then counted and taken off the free ones.
void W_WSForge_BuildOwnedList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScFg::kOwned, kScMaxRows * ScOwned::kSize});
  w.push_back({c.r3.u32 + ScFg::kOwnedCount, 4});
}
void Native_WSForge_BuildOwnedList(PPCContext& ctx, u8* base) {
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0xC0);
  const uint32_t game = ScGame(ctx, base);
  const int32_t first = S32(uint32_t(G(820C9130, game)));
  const int32_t weapons_end = S32(uint32_t(G(820C9158, game)) + 1);
  const int32_t end = S32(uint32_t(G(820C92E8, game)) + 1);
  const int32_t roster_count = S32(uint32_t(G(820C8F70, game)));
  const uint32_t count_at = forge + ScFg::kOwnedCount;
  const auto next_entry = [&] { return forge + Load32(base, count_at) * ScOwned::kSize; };
  const auto finish = [&](uint32_t entry) {
    Store32(base, entry + ScOwned::kName, ScItemName(ctx, base, game, Load32(base, entry + ScOwned::kId)));
    ScAdd(base, count_at, 1);
  };

  for (int32_t i = first; i < end; ++i) {
    const uint32_t slot = uint32_t(G(820CA310, game + 0x3834, i));
    if (i < weapons_end) {
      const uint32_t item = uint32_t(G(820C9BC0, game, i));
      for (int32_t n = 0; n < roster_count; ++n) {
        const uint32_t status = Load32(base, uint32_t(G(820C8FE0, game, n)));
        const uint32_t id = Load32(base, item);
        if (!ScIsPlayers(base, status) || Load32(base, status + 0x10) != id) continue;
        const uint32_t entry = next_entry();
        Store32(base, entry + ScOwned::kId, id);
        Store32(base, entry + ScOwned::kWorn, 1);
        Store32(base, entry + ScOwned::kTotal, 1);
        finish(entry);
      }
    } else if (Load8(base, slot) != 0) {
      const uint32_t entry = next_entry();
      Store32(base, entry + ScOwned::kWorn, 0);
      Store32(base, entry + ScOwned::kTotal, Load8(base, slot));
      Store32(base, entry + ScOwned::kFree, Load32(base, entry + ScOwned::kTotal));
      Store32(base, entry + ScOwned::kId, Load32(base, uint32_t(G(820C9BC0, game, i))));
      finish(entry);
    }
  }

  ScForEachWornItem(ctx, base, game, roster_count, [&](uint32_t id) {
    if (ScItemKind(S32(id)) == 0) return;
    for (uint32_t n = 0; n < kScMaxRows; ++n) {
      const uint32_t entry = forge + n * ScOwned::kSize;
      if (Load32(base, entry + ScOwned::kId) != id) continue;
      ScAdd(base, entry + ScOwned::kWorn, 1);
      Store32(base, entry + ScOwned::kFree, Load32(base, entry + ScOwned::kTotal) - Load32(base, entry + ScOwned::kWorn));
    }
  });
}

// WSForge_CheckMaterials(forge, three ids, three counts, row): how many of each material the
// player has, and whether that is enough. A weapon counts when it is worn, other items when free.
void W_WSForge_CheckMaterials(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + c.r6.u32 * ScForgeRow::kSize + ScForgeRow::kMaterialState, 0x18});
}
void Native_WSForge_CheckMaterials(PPCContext& ctx, u8* base) {
  const uint32_t forge = ctx.r3.u32, ids = ctx.r4.u32, needed = ctx.r5.u32;
  const uint32_t row = forge + ctx.r6.u32 * ScForgeRow::kSize;
  for (uint32_t m = 0; m < 3; ++m) {
    const uint32_t owned_at = row + ScForgeRow::kMaterialOwned + 4 * m, state_at = row + ScForgeRow::kMaterialState + 4 * m;
    bool found = false;  // (only set for items that are not weapons)
    for (int32_t i = 0; i < S32(Load32(base, forge + ScFg::kOwnedCount)); ++i) {
      const uint32_t entry = forge + uint32_t(i) * ScOwned::kSize;
      const uint32_t id = Load32(base, ids + 4 * m);
      if (Load32(base, entry + ScOwned::kId) == id) {
        const bool weapon = ScItemKind(S32(id)) == 0;
        if (!weapon) found = true;
        const uint32_t have = Load32(base, entry + (weapon ? ScOwned::kWorn : ScOwned::kFree));
        Store32(base, owned_at, have);
        Store32(base, state_at, S32(have) >= S32(Load32(base, needed + 4 * m)) ? 1 : 0);
      } else if (id == 0) {
        Store32(base, state_at, 2);
      }
    }
    if (ScItemKind(S32(Load32(base, ids + 4 * m))) != 0 && !found) {
      Store32(base, owned_at, 0);
      Store32(base, state_at, 0);
    }
  }
}

// What an item needs, from its record: three materials (+8..) and their counts (+14..).
void ScCopyMaterials(u8* base, uint32_t row, uint32_t item) {
  for (uint32_t m = 0; m < 3; ++m) {
    Store32(base, row + ScForgeRow::kMaterials + 4 * m, Load32(base, item + 8 + 4 * m));
    Store32(base, row + ScForgeRow::kNeeded + 4 * m, Load32(base, item + 0x14 + 4 * m));
  }
}
// The values of an equipment record on a forge row.
void ScCopyStats(u8* base, uint32_t row, uint32_t equip) {
  namespace R = ScForgeRow;
  for (uint32_t n = 0; n < 6; ++n) {
    Store32(base, row + R::kAttributes + 4 * n, ScS8(base, equip + 0x1C + n));
    Store32(base, row + R::kResistances + 4 * n, ScS8(base, equip + 0x22 + n));
  }
  for (uint32_t n = 0; n < 4; ++n) Store32(base, row + R::kStats + 4 * n, ScS16(base, equip + 0xA + 2 * n));
  Store32(base, row + R::kStat5, ScS8(base, equip + 5));
  Store32(base, row + R::kStat6, ScS16(base, equip + 6));
  Store32(base, row + R::kStat8, ScS16(base, equip + 8));
  Store32(base, row + R::kStat4, ScS8(base, equip + 4));
}
void ScCheckRowMaterials(PPCContext& ctx, u8* base, uint32_t forge) {
  const uint32_t index = Load32(base, forge + ScFg::kRowCount);
  const uint32_t row = forge + index * ScForgeRow::kSize;
  G(82149420, forge, row + ScForgeRow::kMaterials, row + ScForgeRow::kNeeded, index);
}

// WSForge_BuildRecipeList(forge, list): lists 1 to 4 are what the smith can make of the item
// categories 0 to 3 (inventory flag 0x80: known), at the full price; list 5 is everything the
// player can sell (free copies, a price), at half the price. Worn copies are taken off the free
// ones. The name of the most expensive item made is kept at +0x773FC.
void W_WSForge_BuildRecipeList(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  W_WSForge_Rows(w, c, base);
  w.push_back({c.r3.u32 + ScFg::kRowCount, 4});
  w.push_back({c.r3.u32 + ScFg::kLongestName, 0x28});
}
void Native_WSForge_BuildRecipeList(PPCContext& ctx, u8* base) {
  namespace R = ScForgeRow;
  constexpr uint32_t kSell = 5;
  const uint32_t forge = ctx.r3.u32, list = ctx.r4.u32;
  Frame frame(ctx, base, 0xF0);
  const uint32_t count_at = forge + ScFg::kRowCount;
  Store32(base, count_at, 0);
  const uint32_t game = ScGame(ctx, base);
  const int32_t roster_count = S32(uint32_t(G(820C8F70, game)));

  // The items to go through; on the sell list also where categories 2, 3 and 4 are in them.
  struct IndexRange {
    int32_t first = 0, last = 0;
    bool Has(int32_t i) const { return i > S32(uint32_t(first) - 1) && i < S32(uint32_t(last) + 1); }
  };
  IndexRange all, category2, category3, category4;
  const auto range = [&](uint32_t first, uint32_t last) {
    IndexRange r;
    r.first = ScFirstIndex(ctx, base, game, first);
    r.last = ScLastIndex(ctx, base, game, last);
    return r;
  };
  if (list == kSell) {
    all = range(0, 4);
    category2 = range(2, 2);
    category3 = range(3, 3);
    category4 = range(4, 4);
  } else if (list >= 1 && list <= 4) {
    all = range(list - 1, list - 1);
  } else {  // never asked for; the original then uses a stack word it has not set
    all.first = all.last = S32(Load32(base, frame.At(0x50)));
  }

  int32_t highest_price = 0;
  const int32_t end = S32(uint32_t(all.last) + 1);
  for (int32_t i = all.first; i < end; ++i) {
    const uint32_t row = forge + Load32(base, count_at) * R::kSize;
    Store32(base, row + R::kGlow, 0);
    Store32(base, row + R::kGlowAlpha, 0xFF);
    const uint32_t item = uint32_t(G(820C9BC0, game, i));
    const uint32_t slot = uint32_t(G(820CA310, game + 0x3834, i));
    if (list == kSell ? Load8(base, slot) == 0 : (Load8(base, slot + 1) & 0x80) == 0) continue;
    Store32(base, row + R::kWorn, 0);
    Store32(base, row + R::kOwned, Load8(base, slot));
    Store32(base, row + R::kFree, Load32(base, row + R::kOwned));
    ScCopyMaterials(base, row, item);
    if (list == kSell && category4.Has(i)) {
      Store32(base, row + R::kId, Load32(base, item));
      Store32(base, row + R::kName, ScItemName(ctx, base, game, Load32(base, row + R::kId)));
      Store32(base, row + R::kKind, 7);
    } else {
      const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, item)));
      Store32(base, row + R::kId, Load32(base, equip));
      Store32(base, row + R::kName, ScItemName(ctx, base, game, Load32(base, row + R::kId)));
      ScCopyStats(base, row, equip);
      uint32_t kind = list;
      if (list == kSell && category2.Has(i))
        kind = 3;
      else if (list == kSell && category3.Has(i))
        kind = 4;
      Store32(base, row + R::kKind, kind);
      ScCheckRowMaterials(ctx, base, forge);
    }
    const int32_t price = S32(Load32(base, item + 4));
    if (list == kSell) {
      Store32(base, row + R::kColour, kScWhite);
      Store32(base, row + R::kPrice, uint32_t(price / 2));
    } else {
      Store32(base, row + R::kPrice, uint32_t(price));
      if (price > highest_price) {
        highest_price = price;
        CallPure(ctx, base, 0x8220A7E0, sub_8220A7E0, forge + ScFg::kLongestName, Load32(base, row + R::kName), 0x14);
      }
    }
    ScAdd(base, count_at, 1);
  }

  ScForEachWornItem(ctx, base, game, roster_count, [&](uint32_t id) {
    for (uint32_t n = 0; n < kScMaxRows; ++n) {
      const uint32_t row = forge + n * R::kSize;
      if (Load32(base, row + R::kId) != id) continue;
      ScAdd(base, row + R::kWorn, 1);
      Store32(base, row + R::kFree, Load32(base, row + R::kOwned) - Load32(base, row + R::kWorn));
    }
  });

  if (list != kSell) return;
  // Nothing free, or no price: off the sell list, the rows after it moved up.
  const auto count = [&] { return S32(Load32(base, count_at)); };
  for (int32_t i = 0; i < count(); ++i) {
    const uint32_t row = forge + uint32_t(i) * R::kSize;
    while ((Load32(base, row + R::kFree) == 0 || Load32(base, row + R::kPrice) == 0) && i < count()) {
      for (int32_t n = i; n < count(); ++n) {
        const uint32_t to = forge + ScFg::kRows + uint32_t(n) * R::kSize;
        CallPure(ctx, base, 0x8220A910, sub_8220A910, to, to + R::kSize, R::kSize);
      }
      ScAdd(base, count_at, -1);
    }
  }
}

// WSForge_BuildUpgradeList(forge): in spite of its name, the weapon upgrades: a row for every
// character of the player's, with the weapon worn now (level = its id's tens digit), the one of
// the next level (up to 9), what that one costs, and the values of both. The rows are then sorted
// by the characters' roster places, through the copy at +0x38A10 and the pointers at +0x713B0.
void W_WSForge_BuildUpgradeList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + ScFg::kRows, ScFg::kOwned - ScFg::kRows});
  w.push_back({c.r3.u32 + ScFg::kRowCount, 4});
}
void Native_WSForge_BuildUpgradeList(PPCContext& ctx, u8* base) {
  namespace R = ScForgeRow;
  constexpr uint32_t kCompare = 0x82148C20;  // WSForge_CompareRowsByKeyDesc
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0xD0);
  const uint32_t count_at = forge + ScFg::kRowCount;
  Store32(base, count_at, 0);
  const uint32_t game = ScGame(ctx, base);
  const int32_t roster_count = S32(uint32_t(G(820C8F70, game)));
  for (int32_t i = 0; i < roster_count; ++i) {
    const uint32_t entry = uint32_t(G(820C8FE0, game, i));
    const uint32_t status = Load32(base, entry);
    if (!ScIsPlayers(base, status)) continue;
    const int32_t weapon = S32(Load32(base, status + 0x10));
    const int32_t level = weapon / 10 % 10, next_level = std::min(level + 1, 9);
    const uint32_t old_id = (uint32_t(weapon / 100) * 10 + uint32_t(level)) * 10;
    const uint32_t new_id = (uint32_t(weapon / 100) * 10 + uint32_t(next_level)) * 10;
    const uint32_t slot = uint32_t(G(820CA490, game + 0x3834, new_id));
    if (slot == 0) continue;

    const uint32_t row = forge + Load32(base, count_at) * R::kSize;
    Store32(base, row + R::kUnknown, (Load8(base, slot + 1) & 0x80) != 0 ? 0 : 1);
    Store32(base, row + R::kElement, ScS8(base, Load32(base, entry) + 3));
    Store32(base, row + R::kCharKey, Load32(base, Load32(base, entry) + 0x38));
    Store32(base, row + R::kOrder, int16_t(G(820D1A60, entry)));
    Store32(base, row + R::kFree, Load8(base, slot));
    Store32(base, row + R::kWorn, Load8(base, slot));
    const int16_t character = int16_t(G(820D1A40, entry));
    Store32(base, row + R::kCharName, uint32_t(G(820C9368, game, int64_t(character))));
    Store32(base, row + R::kOldId, old_id);
    Store32(base, row + R::kId, new_id);
    Store32(base, row + R::kLevel, level);
    Store32(base, row + R::kNextLevel, next_level);
    Store32(base, row + R::kName, ScItemName(ctx, base, game, Load32(base, row + R::kId)));
    const uint32_t new_equip = uint32_t(G(820C9C60, game, Load32(base, row + R::kId)));
    const uint32_t old_equip = uint32_t(G(820C9C60, game, old_id));
    ScCopyStats(base, row, new_equip);
    for (uint32_t n = 0; n < 6; ++n) {
      Store32(base, row + R::kOldAttributes + 4 * n, ScS8(base, old_equip + 0x1C + n));
      Store32(base, row + R::kOldResistances + 4 * n, ScS8(base, old_equip + 0x22 + n));
    }
    for (uint32_t n = 0; n < 4; ++n) Store32(base, row + R::kOldStats + 4 * n, ScS16(base, old_equip + 0xA + 2 * n));
    Store32(base, row + R::kOldStat5, ScS8(base, old_equip + 5));
    Store32(base, row + R::kOldStat6, ScS16(base, old_equip + 6));
    Store32(base, row + R::kOldStat8, ScS16(base, old_equip + 8));
    const uint32_t item = uint32_t(G(820C9C08, game, Load32(base, row + R::kId)));
    ScCopyMaterials(base, row, item);
    Store32(base, row + R::kPrice, Load32(base, item + 4));
    ScCheckRowMaterials(ctx, base, forge);
    ScAdd(base, count_at, 1);
  }
  G(82149068, forge);

  const uint32_t copies = forge + ScFg::kSortRows, pointers = forge + ScFg::kSortPointers;
  CallPure(ctx, base, 0x82209D60, sub_82209D60, copies, 0, ScFg::kRowsSize);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, pointers, 0, 4 * kScMaxRows);
  const auto count = [&] { return S32(Load32(base, count_at)); };
  for (int32_t i = 0; i < count(); ++i) {
    const uint32_t offset = uint32_t(i) * R::kSize;
    CallPure(ctx, base, 0x8220A910, sub_8220A910, copies + offset, forge + ScFg::kRows + offset, R::kSize);
  }
  for (int32_t i = 0; i < count(); ++i) Store32(base, pointers + 4 * uint32_t(i), copies + uint32_t(i) * R::kSize);
  CallPure(ctx, base, 0x8220AE40, sub_8220AE40, pointers, Load32(base, count_at), 4, kCompare);
  for (int32_t i = 0; i < count(); ++i)
    CallPure(ctx, base, 0x8220A910, sub_8220A910, forge + ScFg::kRows + uint32_t(i) * R::kSize,
             Load32(base, pointers + 4 * uint32_t(i)), R::kSize);
}

// WSForge_BuildMaterialDetail(forge, stone, cursor): the panel of six special materials (item ids
// 0x149AEC..): their names (+0x76410..), and for `stone` (0..5) how many are free (+0x763DC..) and
// whether it can be used: at least one, and 3000 of money. It is white then (+0x763C4.., the count
// +0x763F4..), else grey; the one under the cursor yellow.
void W_WSForge_BuildMaterialDetail(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x763C4, 0x80});
}
void Native_WSForge_BuildMaterialDetail(PPCContext& ctx, u8* base) {
  static constexpr uint32_t kStones[6] = {0x149AEC, 0x149AF6, 0x149AE2, 0x149B00, 0x149B0A, 0x149B14};
  const uint32_t forge = ctx.r3.u32, stone = ctx.r4.u32, cursor = ctx.r5.u32;
  Frame frame(ctx, base, 0x100);
  const uint32_t game = ScGame(ctx, base);
  for (uint32_t i = 0; i < 6; ++i) Store32(base, forge + 0x76410 + 4 * i, ScItemName(ctx, base, game, kStones[i]));
  const auto affordable = [&] { return S32(Load32(base, forge + ScFg::kMoney)) >= 3000 ? kScWhite : kScGrey; };
  Store32(base, forge + 0x7640C, affordable());
  Store32(base, forge + 0x76440, Text(ctx, base, game, 0x7DB));
  if (stone >= 6) return;
  const uint32_t name_colour = forge + 0x763C4 + 4 * stone, count_colour = forge + 0x763F4 + 4 * stone;
  const int32_t count = S32(Load32(base, forge + ScFg::kOwnedCount));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t entry = forge + uint32_t(i) * ScOwned::kSize;
    bool usable = false;
    if (Load32(base, entry + ScOwned::kId) == kStones[stone]) {
      const uint32_t free = Load32(base, entry + ScOwned::kFree);
      Store32(base, forge + 0x763DC + 4 * stone, free);
      usable = S32(free) > 0;
    }
    Store32(base, name_colour, usable ? affordable() : kScGrey);
    Store32(base, count_colour, usable ? kScWhite : kScGrey);
    if (cursor == stone) Store32(base, name_colour, 0xFFDEEE29);
    if (usable) break;
  }
}

// ------------------------------------------------------------------------------------------------
// The list popups
// ------------------------------------------------------------------------------------------------

// A colour 0xAARRGGBB dimmed by the colour bytes at `layer`: its alpha, the others multiplied.
uint32_t ScDim(const u8* base, uint32_t colour, uint32_t layer) {
  uint32_t out = Load8(base, layer);
  for (int i = 1; i < 4; ++i) out = out << 8 | (colour >> (24 - 8 * i) & 0xFF) * Load8(base, layer + i) / 0xFF;
  return out;
}
// The layer an open list popup is on: 3 of its animations while +0x76904 is set, else 2.
uint32_t ScPopupLayer(PPCContext& ctx, u8* base, uint32_t forge, uint32_t set_at) {
  const uint32_t number = Load32(base, forge + 0x76904) != 0 ? 3 : 2;
  return uint32_t(G(821F66C8, Load32(base, forge + set_at), number));
}

// WSForge_DrawItemPopup(forge): the list of weapon upgrades (+0x76924 == 1): per row the weapon
// icon with its next level, the character's element icon, the name, the price ("--" when it
// cannot be raised) and the character's name.
void W_WSForge_DrawItemPopup(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x768D4, 4});
}
void Native_WSForge_DrawItemPopup(PPCContext& ctx, u8* base) {
  namespace R = ScForgeRow;
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x590);
  if (Load32(base, forge + 0x76924) != 1) return;
  ScDrawNode(ctx, base, Load32(base, forge + 0x768F4));
  const uint32_t layer = ScPopupLayer(ctx, base, forge, 0x768B4);
  Store32(base, forge + 0x768D4, layer);
  const uint32_t colour = Load32(base, layer + 0x30);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t price_text = frame.At(0x70), binding = frame.At(0x80);
  G(821FDF08, binding);
  const auto find = [&](uint32_t name) { return FindChild(ctx, base, Load32(base, forge + 0x76464), name); };
  const double element_x = ScX(base, find(0x82002920));  // "0_icon_water"
  const uint32_t box = find(kScReadme);
  double row_y = Fsubs(ScY(base, box), 2.0);
  const double row_height = ScCeil(ctx, base, Fmuls(ScH(base, box), LoadF32(base, 0x82004FC0)));  // 1/9
  const double icon_x = ScX(base, find(kScIconSword));
  const double name_x = ScX(base, find(kScDummy));
  const uint32_t price_node = find(kScDummy2);
  const double price_x = Fadds(ScW(base, price_node), ScX(base, price_node));
  const double character_x = ScX(base, find(kScDummy3));
  const uint32_t top = forge + Load32(base, forge + ScFg::kTopRow) * R::kSize;
  for (int32_t i = 0; i < S32(Load32(base, forge + ScFg::kVisibleRows)); ++i) {
    const uint32_t row = top + uint32_t(i) * R::kSize;
    const double y = Fadds(row_y, 4.0);
    ScKindIcon(ctx, base, 0, Load32(base, row + R::kLevel) + 1, colour, icon_x, y);
    ScElementIcon(ctx, base, Load32(base, row + R::kElement), binding, colour, element_x, y);
    const uint32_t text_colour = ScDim(base, Load32(base, row + R::kColour), layer + 0x30);
    ScText(ctx, base, drawer, Load32(base, row + R::kName), 0, text_colour, name_x, y);
    // (the original looks at the top row's kUnknown for every row)
    if (S32(Load32(base, row + R::kLevel)) < 9 && Load32(base, top + R::kUnknown) != 1)
      ScFormat(ctx, base, price_text, Load32(base, row + R::kPrice));
    else
      CallPure(ctx, base, 0x8220B288, sub_8220B288, price_text, 0x820050B0);  // L"--"
    ScText(ctx, base, drawer, price_text, 2, text_colour, price_x, y);
    ScText(ctx, base, drawer, Load32(base, row + R::kCharName), 0, text_colour, character_x, y);
    row_y = Fadds(row_height, row_y);
  }
  G(821FDB18, binding);
}

// WSForge_DrawItemPopupCounts(forge): the list of things to make or sell (+0x76924 == 2): per row
// the kind icon, the name, the price, the value +0xBC, and the worn and free counts. Except when
// selling, a mark in front of new items; one that fades out (+0x17C, +0x180) after that.
void W_WSForge_DrawItemPopupCounts(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x768D8, 4});
  w.push_back({c.r3.u32 + ScFg::kNewMark + 0x1C, 8});
}
void Native_WSForge_DrawItemPopupCounts(PPCContext& ctx, u8* base) {
  namespace R = ScForgeRow;
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0x1B0);
  if (Load32(base, forge + 0x76924) != 2) return;
  ScDrawNode(ctx, base, Load32(base, forge + 0x768F8));
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t layer = ScPopupLayer(ctx, base, forge, 0x768B8);
  Store32(base, forge + 0x768D8, layer);
  const uint32_t colour = Load32(base, layer + 0x30);
  const auto find = [&](uint32_t name) { return FindChild(ctx, base, Load32(base, forge + 0x76468), name); };
  const uint32_t box = find(kScReadme);
  double row_y = Fsubs(ScY(base, box), 2.0);
  const double row_height = ScCeil(ctx, base, Fmuls(ScH(base, box), LoadF32(base, 0x82004FC0)));  // 1/9
  const double icon_x = ScX(base, find(kScIconSword));
  const double name_x = ScX(base, find(kScDummy));
  const uint32_t top = forge + Load32(base, forge + ScFg::kTopRow) * R::kSize;
  // The four numbers, aligned to the right edges of their nodes: field, node, text buffer.
  struct Number {
    uint32_t field, node, text;
  };
  static constexpr Number kNumbers[4] = {{R::kPrice, 0x8200229C, 0x70},   // "0_DUMMY1"
                                         {R::kStat4, 0x820023F8, 0x80},   // "0_DUMMY2"
                                         {R::kWorn, 0x82003348, 0x90},    // "0_DUMMY3"
                                         {R::kFree, 0x820054A4, 0xA0}};   // "0_DUMMY32"
  double right[4];
  for (int n = 0; n < 4; ++n) {
    const double x = ScX(base, find(kNumbers[n].node));
    right[n] = Fadds(ScW(base, find(kNumbers[n].node)), x);
  }

  const uint32_t mark = forge + ScFg::kNewMark;
  const auto draw_mark = [&](double x, double y, uint32_t alpha) {
    StoreF32(base, mark + 0x1C, float(x));
    StoreF32(base, mark + 0x20, float(y));
    CallVirtual(ctx, base, mark, 0x54, 0xFF, 0xFF, 0xFF, alpha & 0xFF);
    ScDrawNode(ctx, base, mark);
  };
  for (int32_t i = 0; i < S32(Load32(base, forge + ScFg::kVisibleRows)); ++i) {
    const uint32_t row = top + uint32_t(i) * R::kSize;
    const double y = Fadds(row_y, 4.0);
    ScKindIcon(ctx, base, uint32_t(ScItemKind(S32(Load32(base, row + R::kId)))), 0, colour, icon_x, y);
    const uint32_t text_colour = ScDim(base, Load32(base, row + R::kColour), layer + 0x30);
    ScText(ctx, base, drawer, Load32(base, row + R::kName), 0, text_colour, name_x, y);
    if (Load32(base, forge + ScFg::kMode) != 5) {
      const uint32_t game = ScGame(ctx, base);
      if (uint32_t(G(820CA5A8, game + 0x3834, Load32(base, row + R::kId))) != 0)
        draw_mark(Fsubs(icon_x, 30.0), row_y, colour);
      else if (Load32(base, row + R::kGlow) != 0)
        draw_mark(Fsubs(icon_x, 38.0), row_y, Load32(base, row + R::kGlowAlpha) * colour / 0xFF);
    }
    for (const Number& n : kNumbers) ScFormat(ctx, base, frame.At(n.text), Load32(base, row + n.field));
    for (int n = 0; n < 4; ++n) ScText(ctx, base, drawer, frame.At(kNumbers[n].text), 2, text_colour, right[n], y);
    row_y = Fadds(row_height, row_y);
  }
}
