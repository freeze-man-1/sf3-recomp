// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// The world map screens, part 1: 82136528..82141188. The Eq. Room's member list (WSArrange) and the
// party select's Equip menu (WSArrangeSelect), changing equipment (WSChangeEquip), a nation's
// characters (WSCharList), Converse (WSCharTalk) and the start of a nation's status
// (WSCountryStatus). How the screens work and their fields: NOTES.md ("World map, title and party
// select").
//
// Fields shared by several of these screens:
// - a member row (0x50 bytes, WSArrange from +0x210, WSCharList from +0x10): +0 class name, +4
//   level, +8 max HP, +C max SP, +10 experience, +14 six attributes, +2C six resistances, +44 the
//   character's key (roster status +38), +48 order (short), +4A leader flag (WSCharList), +4C name.
// - a scroll list (8212F4A0): +0 old cursor, +4 cursor, +8 count, +14 top row, +18 row on screen,
//   +20 rows shown.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C8F70)  // Roster_Count(game)
SF3_GUEST(sub_820C8FE0)  // Roster_At(game, index): a character's roster status
SF3_GUEST(sub_820C9028)  // Roster_GetStatus(game, key)
SF3_GUEST(sub_820C9368)  // CharName(game, character id): a wide string
SF3_GUEST(sub_820C93F8)  // ClassName(game, class): a wide string
SF3_GUEST(sub_820C9700)  // NationName(game, nation): a wide string
SF3_GUEST(sub_820C9C60)  // Tables_FindEquip(game, id)
SF3_GUEST(sub_820C9D00)  // Nation_Get(game, nation): its record (+2 the leader's character id)
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId(status)
SF3_GUEST(sub_820D1A60)  // CharStatus_Order(status)
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class(status)
SF3_GUEST(sub_820D1FD8)  // CharStatus_Resistance(status, n)
SF3_GUEST(sub_820D20D8)  // CharStatus_Attribute(status, n)
SF3_GUEST(sub_820D2AA0)  // CharStatus_MaxHp(status)
SF3_GUEST(sub_820D2B10)  // CharStatus_MaxSp(status)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, kind, id, binding, 0)
SF3_GUEST(sub_820DD580)  // Transition_Start([825E1FB8], kind)
SF3_GUEST(sub_820FC558)  // (vector, capacity): reserves a pointer vector
SF3_GUEST(sub_8212F4E0)  // ScrollList_Next(list, wrap)
SF3_GUEST(sub_8212F558)  // ScrollList_Prev(list, wrap)
SF3_GUEST(sub_82136310)  // WSArrange_BuildMemberList(screen)
SF3_GUEST(sub_821365C8)  // WSArrange_ShowCursorFace(screen)
SF3_GUEST(sub_82137410)  // WSArrange_GetInstance()
SF3_GUEST(sub_8213BCF8)  // WSChangeEquip_GetInstance()
SF3_GUEST(sub_8213BE00)  // WSChangeEquip_LoadCharacter(screen, key)
SF3_GUEST(sub_82145940)  // WSEquipCustomize_GetInstance()
SF3_GUEST(sub_821464B8)  // WSEquipList_GetInstance()
SF3_GUEST(sub_8216DB10)  // WSCharDetail_GetInstance()
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetTime(arrow, f1): the 'Arrow' animation's time
SF3_GUEST(sub_821753A0)  // StateNode_AddChild(node, child)
SF3_GUEST(sub_821753D8)  // StateNode_Constructor(node)
SF3_GUEST(sub_821F70A0)  // UIAnimSet_SetPosition(set, r6 name, f1 x, f2 y)
SF3_GUEST(sub_821F7150)  // UIAnimSet_Step(set, r5 name, r6 backwards, f1 dt): nonzero while moving
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE270)  // UINode_SetTexture(node, binding)
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_820D8FD8)  // Talk_IsSeen(talk manager, id)
SF3_GUEST(sub_820D9278)  // Talk_ListOpen(talk manager, out, max): how many
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw(bar, pairs, count)
SF3_GUEST(sub_8212F4A0)  // ScrollList_Init(list, count, cursor, rows shown, top)
SF3_GUEST(sub_8212F5D0)  // ScrollList_Fraction(list): f1, the scroll position 0..1
SF3_GUEST(sub_8212F618)  // ScrollList_Input(list, f1 dt): 0x7FFFFFFF when it did not move
SF3_GUEST(sub_8213EEA8)  // WSCharList_ReleaseNameImage(list)
SF3_GUEST(sub_8213EF00)  // WSCharList_ReadScrollbar(list)
SF3_GUEST(sub_8213F128)  // WSCharList_Open(list, flag, nation)
SF3_GUEST(sub_8213FE00)  // WSCharTalk_ShowFaces(talk)
SF3_GUEST(sub_82141AA8)  // WSCountryStatus_ReturnFromCharList(status)
SF3_GUEST(sub_821548E8)  // WSMainMap_ReturnFromChild(map)
SF3_GUEST(sub_82170440)  // WSCharDetail_Open(detail, source, key, unit, 1)
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7, r8 colour, f1-f8 position, scale, size)
SF3_GUEST(sub_82179048)  // (box draw: r3 drawer, r8/r9 colours, f1-f4 x, y, width, height)
SF3_GUEST(sub_82201DF8)  // UIScene_PlayIn(scene, f1 dt): nonzero while it moves
SF3_GUEST(sub_82201E18)  // UIScene_PlayOut(scene, f1 dt): nonzero while it moves
SF3_GUEST(sub_8220AE40)  // qsort(base, count, size, compare)
#undef SF3_GUEST

namespace {

// ================================================================================================
// Shared helpers (Sa = this part)
// ================================================================================================

constexpr uint32_t kSaTransition = 0x825E1FB8;  // the screen transition (820DD580)
constexpr uint32_t kSaZero = 0x82000CDC;        // 0.0f
constexpr uint32_t kSaCurFace = 0x82004F94;     // "CurFace"
constexpr uint32_t kSaPlayerArmy = 0xC;         // the player's nation in the roster
constexpr uint32_t kSaWSArrange = 0x825E2138;   // the singletons
constexpr uint32_t kSaWSArrangeSelect = 0x825E213C;

uint32_t SaGame(PPCContext& ctx, u8* base) { return Load32(base, GM(ctx, base) + 0xC0); }

// fmadds of a list row: float(row * height + top), the row converted from a signed word.
double SaRowY(int32_t row, double height, double top) {
  return double(float(std::fma(double(float(double(row))), height, top)));
}

// Puts the arrow object `arrow` at (x, y): ArrowSystem_SetPosition.
void SaArrowAt(PPCContext& ctx, u8* base, uint32_t arrow, double x, double y) {
  ctx.r3.u64 = arrow;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
}
// ArrowSystem_SetTime(arrow, 0): restarts the arrow's animation.
void SaArrowRestart(PPCContext& ctx, u8* base, uint32_t arrow) {
  ctx.r3.u64 = arrow;
  ctx.f1.f64 = LoadF32(base, kSaZero);
  CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
}

// WSArrange (0x2990 bytes): the arrow (+0x8C) to the cursor's row: x +0x90, y +0x94 + row (+0x54)
// * the row height (+0x98).
void SaArrangeArrowToRow(PPCContext& ctx, u8* base, uint32_t screen) {
  const double y = SaRowY(S32(Load32(base, screen + 0x54)), LoadF32(base, screen + 0x98), LoadF32(base, screen + 0x94));
  SaArrowAt(ctx, base, Load32(base, screen + 0x8C), LoadF32(base, screen + 0x90), y);
}
// The key (+0x44) of the member under WSArrange's cursor: the sorted pointers from +0x2790.
uint32_t SaArrangeCursorKey(const u8* base, uint32_t screen) {
  return Load32(base, Load32(base, screen + (0x9E4 + Load32(base, screen + 0x40)) * 4) + 0x44);
}

// A WSChangeEquip screen in full (0x19FD4 bytes): its functions read back much of what they and the
// functions they call write.
void SaWatchChangeEquip(std::vector<Range>& w, uint32_t screen) { w.push_back({screen, 0x19FD4}); }
// WSArrange's list (+0x3C), which the cursor steps move.
void W_WSArrange_List(std::vector<Range>& w, const PPCContext& c, const u8*) { w.push_back({c.r3.u32 + 0x3C, 0x28}); }

// ================================================================================================
// WSArrange (the Eq. Room's member list, [825E2138])
// ================================================================================================

// WSArrange_ReturnFromChild(screen, phase): back from a child screen: a screen transition, the
// member list rebuilt, the arrow restarted at the cursor's row; phases below 4 make the list
// current again (+0x30 = 1).
void W_WSArrange_ReturnFromChild(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x2C, 0x80});  // the phase and the list, which BuildMemberList sets up
}
void Native_WSArrange_ReturnFromChild(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, phase = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  G(820DD580, Load32(base, kSaTransition), 8);
  G(82136310, screen);
  if (Load32(base, screen + 0x8C) != 0) {
    SaArrowRestart(ctx, base, Load32(base, screen + 0x8C));
    SaArrangeArrowToRow(ctx, base, screen);
  }
  if (phase < 4) Store32(base, screen + 0x30, 1);
}

// WSArrange_ShowCursorFace(screen): the face of the member under the cursor (icon kind 0) on the
// node +0xA0, and the 'CurFace' animation of the set +0x9C moved to the cursor's row (x +0xA8, y
// +0xAC + row * +0x98) and stepped once.
void Native_WSArrange_ShowCursorFace(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x4C0);
  const uint32_t binding = frame.At(0x60);
  G(821FDF08, binding);
  const uint32_t cursor = Load32(base, screen + 0x40);
  const uint32_t gm = GM(ctx, base);
  const uint32_t key = Load32(base, Load32(base, screen + (0x9E4 + cursor) * 4) + 0x44);
  G(820DCF08, Load32(base, gm + 0x114), 0, key, binding, 0);
  G(821FE270, Load32(base, screen + 0xA0), binding);
  ctx.r3.u64 = Load32(base, screen + 0x9C);
  ctx.r6.u64 = kSaCurFace;
  ctx.f1.f64 = LoadF32(base, screen + 0xA8);
  ctx.f2.f64 = SaRowY(S32(Load32(base, screen + 0x54)), LoadF32(base, screen + 0x98), LoadF32(base, screen + 0xAC));
  CallSet(ctx, base, 0x821F70A0, sub_821F70A0, kR3 | kR6, kF1 | kF2);
  ctx.r3.u64 = Load32(base, screen + 0x9C);
  ctx.r5.u64 = kSaCurFace;
  ctx.r6.u64 = 0;
  ctx.f1.f64 = LoadF32(base, kSaZero);
  CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1);
  G(821FDB18, binding);
}

// WSArrange_SelectNext / SelectPrev(screen): moves the list cursor (+0x3C) one member on (or
// back), shows the new member's face and moves the arrow; returns the member's key. The detail
// and equipment screens use them for L/R.
void SaArrangeStep(PPCContext& ctx, u8* base, bool next) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  if (next)
    G(8212F4E0, screen + 0x3C, 1);
  else
    G(8212F558, screen + 0x3C, 1);
  G(821365C8, screen);
  SaArrangeArrowToRow(ctx, base, screen);
  Ret(ctx, SaArrangeCursorKey(base, screen));
}
void Native_WSArrange_SelectNext(PPCContext& ctx, u8* base) { SaArrangeStep(ctx, base, true); }
void Native_WSArrange_SelectPrev(PPCContext& ctx, u8* base) { SaArrangeStep(ctx, base, false); }

// A node with children (StateNode_Constructor), its table set, and the children got from their
// singleton getters (in this order) added after reserving room for them.
struct SaChild {
  uint32_t address;
  GuestFn fn;
};
void SaConstructParent(PPCContext& ctx, u8* base, uint32_t vtable, std::initializer_list<SaChild> children) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  G(821753D8, node);
  Store32(base, node, vtable);
  uint32_t i = 0;
  for (const SaChild& child : children) {
    Store32(base, frame.At(0x50 + 4 * i++), uint32_t(CallG(ctx, base, child.address, child.fn)));
  }
  G(820FC558, node + 0x18, uint32_t(children.size()));
  Store32(base, node + 0x24, 0);
  for (i = 0; i < children.size(); ++i) G(821753A0, node, Load32(base, frame.At(0x50 + 4 * i)));
  Ret(ctx, node);
}

// WSArrange_Constructor(screen): children WSChangeEquip, WSEquipCustomize and WSCharDetail.
void Native_WSArrange_Constructor(PPCContext& ctx, u8* base) {
  SaConstructParent(ctx, base, 0x82004F7C,
                    {{0x8213BCF8, sub_8213BCF8}, {0x82145940, sub_82145940}, {0x8216DB10, sub_8216DB10}});
}

// ================================================================================================
// WSArrangeSelect (party select's Equip menu, [825E213C])
// ================================================================================================

// WSArrangeSelect_Constructor(menu): children WSArrange and WSEquipList.
void Native_WSArrangeSelect_Constructor(PPCContext& ctx, u8* base) {
  SaConstructParent(ctx, base, 0x82005054, {{0x82137410, sub_82137410}, {0x821464B8, sub_821464B8}});
}

// ================================================================================================
// WSChangeEquip (changing equipment, [825E2144], 0x19FD4 bytes)
// Fields: +0x44 the phase (1 choose a slot, 2 choose an item), +0x19C38 the slot being changed,
// +0x19C3C the cost capacity, +0x19C40 the cost of what is worn, +0x19C6C the character's key,
// +0x19C70 the item chosen, +0x19C74 the item now in the slot, +0x19C78 the item under the
// cursor; the figures as shown at +0x19C0C (cost) and +0x19C28 (capacity), +0x19CA4 their ratio.
// ================================================================================================

// WSChangeEquip_CalcEquipCost(screen): the cost of what the character wears: for a member of the
// player's army, the cost byte (+4) of each of the ten equipped items (status record +0x10..+0x34)
// added up into +0x19C40. The total and the capacity are copied for display, and their ratio
// (a float) feeds the gauge.
void W_WSChangeEquip_CalcEquipCost(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x19C0C, 4});
  w.push_back({c.r3.u32 + 0x19C28, 4});
  w.push_back({c.r3.u32 + 0x19C40, 4});
  w.push_back({c.r3.u32 + 0x19CA4, 4});
}
void Native_WSChangeEquip_CalcEquipCost(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t total = screen + 0x19C40;
  Frame frame(ctx, base, 0x90);
  Store32(base, total, 0);
  const uint32_t game = SaGame(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x19C6C)));
  if ((Load8(base, Load32(base, status) + 1) & 0x7F) == kSaPlayerArmy) {
    for (uint32_t slot = 0; slot < 10; ++slot) {
      if (Load32(base, Load32(base, status) + 0x10 + 4 * slot) == 0) continue;
      const uint32_t item = uint32_t(G(820C9C60, game, Load32(base, Load32(base, status) + 0x10 + 4 * slot)));
      Store32(base, total, Load32(base, total) + uint32_t(int32_t(int8_t(Load8(base, item + 4)))));
    }
  }
  const int32_t cost = S32(Load32(base, total));
  const int32_t capacity = S32(Load32(base, screen + 0x19C3C));
  Store32(base, screen + 0x19C0C, uint32_t(cost));
  Store32(base, screen + 0x19C28, uint32_t(capacity));
  StoreF32(base, screen + 0x19CA4, float(Fdivs(double(float(double(cost))), double(float(double(capacity))))));
}

// WSChangeEquip_ResetSelection(screen): forgets the slot, the item chosen and the figures of the
// comparison, then reloads the character's texts (WSChangeEquip_LoadCharacter).
void W_WSChangeEquip_ResetSelection(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x19C38, 0x68});
}
void Native_WSChangeEquip_ResetSelection(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  for (uint32_t at : {0x19C70u, 0x19C38u, 0x19C3Cu, 0x19C68u, 0x19C44u, 0x19C7Cu}) Store32(base, screen + at, 0);
  for (uint32_t i = 0; i < 2; ++i) {
    Store32(base, screen + 0x19C80 + 4 * i, 0);
    Store32(base, screen + 0x19C48 + 4 * i, 0);
  }
  for (uint32_t i = 0; i < 3; ++i) {
    const uint32_t at = screen + 0x19C50 + 4 * i;
    Store32(base, at + 0x38, 0);
    Store32(base, at, 0);
    Store32(base, at + 0x44, 0);
    Store32(base, at + 0xC, 0);
  }
  G(8213BE00, screen, Load32(base, screen + 0x19C6C));
}

// ================================================================================================
// WSCharList (a nation's characters, [825E2148], 0x2908 bytes)
// Fields: +0x10 the member rows, +0x2590 pointers to them in display order, +0x2770 the CharList
// scene, +0x2778 the name picture, +0x27A8 the nation's name, +0x28B8 opened from elsewhere,
// +0x28BC the nation, +0x28C0/+0x28C4 the phase (now / next), +0x28C8 the number of rows, +0x28CC
// the scroll list, +0x28F0.. the scroll bar's geometry.
// ================================================================================================

// WSCharList_CompareEntries(a, b): the qsort order of the row pointers: the word at +0x48 (order,
// then leader flag) from high to low; equal words by address.
void Native_WSCharList_CompareEntries(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  const int32_t x = S32(Load32(base, Load32(base, a) + 0x48)), y = S32(Load32(base, Load32(base, b) + 0x48));
  if (x < y) return void(Ret(ctx, 1));
  if (x > y) return void(Ret(ctx, uint32_t(-1)));
  Ret(ctx, a < b ? 1 : a == b ? 0 : uint32_t(-1));
}

// WSCharList_BuildList(list, nation): a row for every roster member of the nation (see the top of
// this file; +0x4A says the member leads the nation), then the row pointers sorted for display.
void W_WSCharList_BuildList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x10, 0x2590 - 0x10 + 0x1E0});
  w.push_back({c.r3.u32 + 0x27A8, 4});
  w.push_back({c.r3.u32 + 0x28C8, 4});
}
void Native_WSCharList_BuildList(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, nation = ctx.r4.u32;
  const uint32_t count_at = list + 0x28C8;
  Frame frame(ctx, base, 0xA0);
  const uint32_t game = SaGame(ctx, base);
  const uint32_t record = uint32_t(G(820C9D00, game, nation));
  Store32(base, list + 0x27A8, uint32_t(G(820C9700, game, nation)));
  const int32_t members = S32(uint32_t(G(820C8F70, game)));
  Store32(base, count_at, 0);
  const auto row = [&] { return list + Load32(base, count_at) * 0x50; };  // +0x10 is the row's start
  for (int32_t i = 0; i < members; ++i) {
    const uint32_t status = uint32_t(G(820C8FE0, game, uint32_t(i)));
    const uint32_t rec = Load32(base, status);
    if (S32(Load8(base, rec + 1) & 0x7F) != S32(nation)) continue;
    const bool leader = S32(int16_t(Load16(base, record + 2))) == S32(Load32(base, rec + 0x38));
    Store16(base, row() + 0x5A, leader ? 1 : 0);
    const uint32_t order = uint32_t(G(820D1A60, status));
    Store16(base, row() + 0x58, uint16_t(order));
    Store32(base, row() + 0x54, Load32(base, Load32(base, status) + 0x38));
    const int32_t id = int16_t(uint16_t(G(820D1A40, status)));
    Store32(base, row() + 0x5C, uint32_t(G(820C9368, game, id)));
    const int32_t cls = int8_t(uint8_t(G(820D1AA0, status)));
    Store32(base, row() + 0x10, uint32_t(G(820C93F8, game, cls)));
    Store32(base, row() + 0x14, uint32_t(int32_t(int8_t(Load8(base, Load32(base, status))))));
    Store32(base, row() + 0x18, uint32_t(G(820D2AA0, status)));
    Store32(base, row() + 0x1C, uint32_t(G(820D2B10, status)));
    Store32(base, row() + 0x20, Load32(base, Load32(base, status) + 4));
    for (uint32_t k = 0; k < 6; ++k) {
      Store32(base, row() + 0x24 + 4 * k, uint32_t(G(820D20D8, status, k)));
      Store32(base, row() + 0x3C + 4 * k, uint32_t(G(820D1FD8, status, k)));
    }
    Store32(base, count_at, Load32(base, count_at) + 1);
  }
  const uint32_t order = list + 0x2590;
  CallPure(ctx, base, 0x82209D60, sub_82209D60, order, 0, 0x1E0);
  for (int32_t i = 0; i < S32(Load32(base, count_at)); ++i) Store32(base, order + 4 * i, list + 0x10 + 0x50 * i);
  CallPure(ctx, base, 0x8220AE40, sub_8220AE40, order, Load32(base, count_at), 4, 0x8213EB18);
}

// ================================================================================================
// WSCharTalk (Converse in the HQ menu, [825E214C], 0x800 bytes)
// Fields: +0x10/+0x14 the phase (now / next), +0x18 the scroll list (cursor +0x1C, top row +0x2C,
// rows shown +0x28, row on screen +0x30), +0x3C a picture binding, +0x478 the conversations
// (pointers to their records: +0 the id, +4 the title; the new ones first), +0x608 one flag per
// conversation: not seen yet, +0x798 how many, +0x79C the CharTalk scene, +0x7A0.. the four rows'
// face nodes, +0x7B0 the conversation chosen, +0x7B4.. the cursor box (x, y, width, height at
// +0x7B4, +0x7B8, +0x7C0, +0x7C4; row step +0x7BC), +0x7C8.. the scroll bar, +0x7E0/+0x7E4 the help
// bar's texts.
// ================================================================================================

constexpr uint32_t kSaHelpBar = 0x825E1FBC;  // UIHelpBar (820DE2B0)

// The text drawer 821788B8: `text` at (x, y) in `colour`, scale 1, size 5000; `align` 1 centres it
// on x.
void SaDrawText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t colour, double x, double y,
                uint32_t align = 0) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CEC);  // 1
  ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);  // 5000
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, kSaZero);
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}

// WSCharTalk_ShowFaces(talk): each row on screen gets the face (icon kind 0) of the speaker of its
// conversation (the record's +0x84), when there are conversations at all.
void Native_WSCharTalk_ShowFaces(PPCContext& ctx, u8* base) {
  const uint32_t talk = ctx.r3.u32;
  Frame frame(ctx, base, 0x4C0);
  const uint32_t binding = frame.At(0x50);
  G(821FDF08, binding);
  if (Load32(base, talk + 0x798) != 0) {
    const uint32_t first = talk + (0x11E + Load32(base, talk + 0x2C)) * 4;
    for (int32_t i = 0; i < S32(Load32(base, talk + 0x28)); ++i) {
      const uint32_t gm = GM(ctx, base);
      const int32_t speaker = int16_t(Load16(base, Load32(base, first + 4 * i) + 0x84));
      G(820DCF08, Load32(base, gm + 0x114), 0, speaker, binding, 0);
      G(821FE270, Load32(base, talk + 0x7A0 + 4 * i), binding);
    }
  }
  G(821FDB18, binding);
}

// WSCharTalk_BuildList(talk): the conversations open now (up to 100, from the talk manager at
// GlobalManager +0xF4), those not seen yet first (flag 1), then the seen ones; the scroll list (4
// rows), the four rows' face nodes 0_DUMMY3, 0_DUMMY31, 0_DUMMY311, 0_DUMMY3111 (pictures cleared),
// then the faces.
void W_WSCharTalk_BuildList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18, 0x24});  // the list
  w.push_back({c.r3.u32 + 0x478, 0x798 + 4 - 0x478});
  w.push_back({c.r3.u32 + 0x7A0, 0x10});
}
void Native_WSCharTalk_BuildList(PPCContext& ctx, u8* base) {
  const uint32_t talk = ctx.r3.u32;
  Frame frame(ctx, base, 0x660);
  const uint32_t found = frame.At(0x50), binding = frame.At(0x1E0);
  const uint32_t manager = Load32(base, GM(ctx, base) + 0xF4);
  Store32(base, talk + 0x798, uint32_t(G(820D9278, manager, found, 100)));
  // pass 0: the ones not seen yet (flag 1); pass 1: the seen ones (flag 0)
  uint32_t n = 0;
  for (int pass = 0; pass < 2; ++pass) {
    for (int32_t i = 0; i < S32(Load32(base, talk + 0x798)); ++i) {
      const uint32_t conversation = Load32(base, found + 4 * i);
      const bool seen = G(820D8FD8, manager, Load32(base, conversation)) != 0;
      if (seen != (pass == 1)) continue;
      Store32(base, talk + 0x608 + 4 * n, pass == 0 ? 1 : 0);
      Store32(base, talk + 0x478 + 4 * n, conversation);
      ++n;
    }
  }
  if (const uint32_t count = Load32(base, talk + 0x798); count != 0) G(8212F4A0, talk + 0x18, count, 0, 4, 0);
  G(821FDF08, binding);
  static constexpr uint32_t kRows[4] = {0x82003348, 0x820052B4, 0x820052A8, 0x8200529C};  // "0_DUMMY3" .. "0_DUMMY3111"
  for (uint32_t k = 0; k < 4; ++k) {
    const uint32_t node = FindChild(ctx, base, Load32(base, talk + 0x79C), kRows[k]);
    Store32(base, talk + 0x7A0 + 4 * k, node);
    G(821FE270, node, 0);
  }
  G(8213FE00, talk);
  G(821FDB18, binding);
}

// WSCharTalk_InputList(talk, f1 dt): B leaves (phase 4); with conversations, A picks the one under
// the cursor (+0x7B0, phase 2), else the list scrolls (faces again when it moved) and the scroll
// bar's knob follows.
void W_WSCharTalk_InputList(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x14, 0x28});  // the phase and the list (+0x18)
  w.push_back({c.r3.u32 + 0x7B0, 4});
  w.push_back({c.r3.u32 + 0x7D4, 4});
}
void Native_WSCharTalk_InputList(PPCContext& ctx, u8* base) {
  const uint32_t talk = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x70);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (G(820C70E0, input, kButtonB, 0) != 0) {
    Store32(base, talk + 0x14, 4);
    return;
  }
  const bool ok = G(820C70E0, input, kButtonA, 0) != 0;
  if (Load32(base, talk + 0x798) == 0) return;
  if (ok) {
    const uint32_t conversation = Load32(base, talk + (0x11E + Load32(base, talk + 0x1C)) * 4);
    Store32(base, talk + 0x14, 2);
    Store32(base, talk + 0x7B0, Load32(base, conversation));
    return;
  }
  ctx.r3.u64 = talk + 0x18;
  ctx.f1.f64 = dt;
  if (uint32_t(CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1)) != 0x7FFFFFFF) G(8213FE00, talk);
  G(8212F5D0, talk + 0x18);
  const double y = double(float(std::fma(ctx.f1.f64, LoadF32(base, talk + 0x7DC), LoadF32(base, talk + 0x7C8))));
  StoreF32(base, talk + 0x7D4, float(y));
  StoreF32(base, FindChild(ctx, base, Load32(base, talk + 0x79C), 0x82004F9C) + 0x20, float(y));  // "botton_scroll"
}

// WSCharTalk_DrawCursor(talk): with conversations, the cursor box at the cursor's row (colours
// 00643219 / FF643219) and the titles of the rows on screen (white when new, grey when seen),
// then the help bar: (0, +0x7E0) (1, +0x7E4), or only (1, +0x7E4) when the list is empty.
void Native_WSCharTalk_DrawCursor(PPCContext& ctx, u8* base) {
  const uint32_t talk = ctx.r3.u32;
  Frame frame(ctx, base, 0xD0);
  const uint32_t pairs = frame.At(0x70);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  double y = LoadF32(base, talk + 0x7B8);
  uint32_t count;
  if (Load32(base, talk + 0x798) != 0) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFF643219;
    ctx.r9.u64 = 0x00643219;
    ctx.f1.f64 = LoadF32(base, talk + 0x7B4);
    ctx.f2.f64 = SaRowY(S32(Load32(base, talk + 0x30)), LoadF32(base, talk + 0x7BC), y);
    ctx.f3.f64 = LoadF32(base, talk + 0x7C0);
    ctx.f4.f64 = LoadF32(base, talk + 0x7C4);
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
    const uint32_t first = talk + (0x11E + Load32(base, talk + 0x2C)) * 4;
    for (int32_t i = 0; i < S32(Load32(base, talk + 0x28)); ++i) {
      const uint32_t colour = Load32(base, first + 4 * i + 0x190) != 0 ? 0xFFFFFFFF : 0xFF808080;
      SaDrawText(ctx, base, drawer, Load32(base, first + 4 * i) + 4, colour, LoadF32(base, talk + 0x7B4), y);
      y = Fadds(y, LoadF32(base, talk + 0x7BC));
    }
    Store32(base, pairs + 8, 1);
    Store32(base, pairs, 0);
    Store32(base, pairs + 0xC, Load32(base, talk + 0x7E4));
    Store32(base, pairs + 4, Load32(base, talk + 0x7E0));
    count = 2;
  } else {
    Store32(base, pairs, 1);
    Store32(base, pairs + 4, Load32(base, talk + 0x7E4));
    count = 1;
  }
  G(820DE2B0, Load32(base, kSaHelpBar), pairs, count);
}

// ================================================================================================
// Screen updates that step a child screen or a scene animation
// ================================================================================================

constexpr uint32_t kSaWorldMapStage = 0x825E2128;  // +8: the map is shown
constexpr uint32_t kSaWSCharList = 0x825E2148;
constexpr uint32_t kSaWSCountryStatus = 0x825E2150;
constexpr uint32_t kSaWSMainMap = 0x825E2164;
constexpr uint32_t kSaWSCharDetail = 0x825E2214;
constexpr uint32_t kSaScrollKnob = 0x82004F9C;  // "botton_scroll"

// A screen's Update (slot 0x10) with f1 = dt.
void SaUpdateScreen(PPCContext& ctx, u8* base, uint32_t screen, double dt) {
  const uint32_t target = Load32(base, Load32(base, screen) + 0x10);
  ctx.ctr.u64 = target;
  ctx.r3.u64 = screen;
  ctx.f1.f64 = dt;
  CallSet(ctx, base, target, rex::ppc::ResolveFunction(target), kR3, kF1);
}
// UIAnimSet_Step(set, name, backwards, f1 dt): nonzero while the animation still moves.
bool SaStepAnim(PPCContext& ctx, u8* base, uint32_t set, uint32_t name, uint32_t backwards, double dt) {
  ctx.r3.u64 = set;
  ctx.r5.u64 = name;
  ctx.r6.u64 = backwards;
  ctx.f1.f64 = dt;
  return S32(uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1))) != 0;
}
// A scene's play-in (82201DF8) or play-out (82201E18) step with f1 = dt: nonzero while it moves.
bool SaStepScene(PPCContext& ctx, u8* base, uint32_t address, GuestFn fn, uint32_t scene, double dt) {
  ctx.r3.u64 = scene;
  ctx.f1.f64 = dt;
  return S32(uint32_t(CallSet(ctx, base, address, fn, kR3, kF1))) != 0;
}

// WSCharList: the scroll bar's knob to the list's scroll position (+0x28FC, and the knob node's
// +0x20): top +0x28F0 + fraction * travel +0x2904.
void SaCharListKnob(PPCContext& ctx, u8* base, uint32_t list) {
  G(8212F5D0, list + 0x28CC);
  const double y = double(float(std::fma(ctx.f1.f64, LoadF32(base, list + 0x2904), LoadF32(base, list + 0x28F0))));
  StoreF32(base, list + 0x28FC, float(y));
  StoreF32(base, FindChild(ctx, base, Load32(base, list + 0x2770), kSaScrollKnob) + 0x20, float(y));
}

// WSCharList_Update(list, f1 dt): the phase (+0x28C0, taken from +0x28C4):
//   3 the list slides in (the Group4 animation forwards), then the list (1);
//   1 the list: scrolling, B closes (4), A or Y opens the character's detail (WSCharDetail, from
//     the list) with the map hidden ([825E2128]+8 = 0) after a screen transition (2);
//   2 the detail screen runs;
//   4 the list slides out, then (when opened from the nation's status, +0x28B8 = 0) its name
//     picture is released and WSCountryStatus takes over again.
// (The knob node's +0x20 is a node found here, written with the same value: not watched.)
void W_WSCharList_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x28B8, 0x50});  // the phases, the list (+0x28CC), the knob
  w.push_back({Load32(base, kSaWorldMapStage) + 8, 4});
}
void Native_WSCharList_Update(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, list + 0x28C0) != Load32(base, list + 0x28C4)) Store32(base, list + 0x28C0, Load32(base, list + 0x28C4));
  switch (S32(Load32(base, list + 0x28C0))) {
    case 4:
      G(8213EF00, list);
      SaCharListKnob(ctx, base, list);
      if (SaStepAnim(ctx, base, Load32(base, list + 0x2774), 0x82002A50, 1, dt)) return;  // "Group4"
      if (Load32(base, list + 0x28B8) != 0) return;
      G(8213EEA8, list);
      G(82141AA8, Load32(base, kSaWSCountryStatus));
      return;
    case 3:
      G(8213EF00, list);
      SaCharListKnob(ctx, base, list);
      if (SaStepAnim(ctx, base, Load32(base, list + 0x2774), 0x82002A50, 0, dt)) return;  // "Group4"
      G(8213EF00, list);
      Store32(base, list + 0x28C4, 1);
      return;
    case 2:
      SaUpdateScreen(ctx, base, Load32(base, kSaWSCharDetail), dt);
      return;
    case 1: {
      ctx.r3.u64 = list + 0x28CC;
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1);
      SaCharListKnob(ctx, base, list);
      if (G(820C70E0, input, kButtonB, 0) != 0) {
        Store32(base, list + 0x28C4, 4);
        return;
      }
      if (G(820C70E0, input, 4, 0) == 0 && G(820C70E0, input, kButtonA, 0) == 0) return;
      Store32(base, Load32(base, kSaWorldMapStage) + 8, 0);
      G(820DD580, Load32(base, kSaTransition), 8);
      const uint32_t key = Load32(base, Load32(base, list + (0x964 + Load32(base, list + 0x28D0)) * 4) + 0x44);
      G(82170440, Load32(base, kSaWSCharDetail), 0, key, 0, 1);
      Store32(base, list + 0x28C4, 2);
      return;
    }
    default:
      return;
  }
}

// WSCountryStatus_Update(status, f1 dt): the phase (+0x70; +0x74 keeps the one before when the
// character list opens):
//   3 the scene plays in, then 1;
//   1 B closes (4), A or Y opens the nation's characters (5);
//   5 the panel's Group1 and 0_DUMMY animations backwards, then WSCharList opens for the nation
//     (+0x18) and runs (2);
//   6 (back from the list) the same animations forwards, then the list is set up again and 1;
//   2 the character list runs;
//   4 the scene plays out, then the world map takes over (WSMainMap_ReturnFromChild).
void W_WSCountryStatus_Update(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x70, 8});
}
void Native_WSCountryStatus_Update(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x70);
  const uint32_t input = Load32(base, GM(ctx, base));
  const auto open_list = [&](uint32_t backwards, uint32_t next) {
    const bool group = SaStepAnim(ctx, base, Load32(base, status + 0x14), 0x8200274C, backwards, dt);  // "Group1"
    const bool dummy = SaStepAnim(ctx, base, Load32(base, status + 0x14), 0x82002270, backwards, dt);  // "0_DUMMY"
    if (group || dummy) return;
    G(8213F128, Load32(base, kSaWSCharList), 0, Load32(base, status + 0x18));
    Store32(base, status + 0x74, Load32(base, status + 0x70));
    Store32(base, status + 0x70, next);
  };
  switch (S32(Load32(base, status + 0x70))) {
    case 6:
      open_list(0, 1);
      return;
    case 5:
      open_list(1, 2);
      return;
    case 4:
      if (!SaStepScene(ctx, base, 0x82201E18, sub_82201E18, Load32(base, status + 0x10), dt))
        G(821548E8, Load32(base, kSaWSMainMap));
      return;
    case 3:
      if (!SaStepScene(ctx, base, 0x82201DF8, sub_82201DF8, Load32(base, status + 0x10), dt))
        Store32(base, status + 0x70, 1);
      return;
    case 2:
      SaUpdateScreen(ctx, base, Load32(base, kSaWSCharList), dt);
      return;
    case 1:
      if (G(820C70E0, input, kButtonB, 0) != 0) {
        Store32(base, status + 0x70, 4);
      } else if (G(820C70E0, input, kButtonA, 0) != 0 || G(820C70E0, input, 4, 0) != 0) {
        Store32(base, status + 0x70, 5);
      }
      return;
    default:
      return;
  }
}

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C70E0)  // Input_IsPressed(input, button, 0)
SF3_GUEST(sub_820C8B18)  // Date_Months(game): the in-game date, months counted from 1
SF3_GUEST(sub_820C95E0)  // ItemName(game, item)
SF3_GUEST(sub_820C9738)  // NationName(game, nation)
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id)
SF3_GUEST(sub_820C9AB8)  // Ability_Get(game, id)
SF3_GUEST(sub_820C9B10)  // Skill_Get(game, id)
SF3_GUEST(sub_820D1920)  // CharStatus_SetEquip(status, slot, item)
SF3_GUEST(sub_820D1948)  // CharStatus_BattleStartSp(status)
SF3_GUEST(sub_820D1AB0)  // CharStatus_Element(status)
SF3_GUEST(sub_820D1AD0)  // CharStatus_Jump(status)
SF3_GUEST(sub_820D1EE0)  // CharStatus_Cost(status)
SF3_GUEST(sub_820D27D0)  // CharStatus_BuildSkills(status)
SF3_GUEST(sub_820D2A40)  // CharStatus_Move(status)
SF3_GUEST(sub_820D2DB8)  // CharStatus_Accuracy(status): f1
SF3_GUEST(sub_820D2E58)  // CharStatus_Evasion(status): f1
SF3_GUEST(sub_820EB138)  // ArrowSystem_Draw(arrow)
SF3_GUEST(sub_820EF030)  // SkillList_Add(list, skill)
SF3_GUEST(sub_82138250)  // WSChangeEquip_LoadItemDetail(screen)
SF3_GUEST(sub_82138530)  // WSChangeEquip_CalcEquipCost(screen)
SF3_GUEST(sub_8213C400)  // WSChangeEquip_Open(screen, key)
SF3_GUEST(sub_82144528)  // WSCustomize_Open(screen, key, 0, 0)
SF3_GUEST(sub_82155910)  // WSMenu_ReturnFromChild(menu, phase)
SF3_GUEST(sub_8215E638)  // MSTopMenu_Draw(menu, 1)
SF3_GUEST(sub_8215EC70)  // MSTopMenu_ReturnFromChild(menu, phase)
SF3_GUEST(sub_821602C8)  // ArrowSystem_Update(arrow, f1 dt)
SF3_GUEST(sub_821752C0)  // StateNode_JumpTo(node, child)
SF3_GUEST(sub_821752D0)  // StateMachine_Update(node, f1 dt)
SF3_GUEST(sub_821F5A70)  // UIScene_FindNode(scene, layer, sub-layer, name)
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scene, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821F6FF8)  // UIAnimSet_SetTime(set, r5 name, f1 time)
SF3_GUEST(sub_821F7720)  // UIAnimSet_Play(set, how, name)
SF3_GUEST(sub_821FDE20)  // UITexture_Set(binding, texture)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_8220B540)  // ceil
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
SF3_GUEST(sub_820C9BC0)  // (game, index): the item record at an index
SF3_GUEST(sub_820CA310)  // (inventory, index): the inventory slot of an item index
SF3_GUEST(sub_820D2BD8)  // CharStatus_Attack(status): f1
SF3_GUEST(sub_820D2C38)  // CharStatus_MagicAttack(status): f1
SF3_GUEST(sub_820D2CC8)  // CharStatus_Defense(status): f1
SF3_GUEST(sub_820D2D28)  // CharStatus_MagicDefense(status): f1
SF3_GUEST(sub_820E4648)  // (x, y, ability record, 0, colour, 1): draws an ability's text
SF3_GUEST(sub_820EEAF0)  // (skill text block, colour): draws a skill's text
SF3_GUEST(sub_821F66C8)  // (scene, 1): plays the scene's animation; its state (alpha at +30)
SF3_GUEST(sub_820C7170)  // Input_IsHeld(input, button, 0)
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(x, y, icon, mark, level, colour, 0)
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(r5 sprite, r6 colour, r7 align, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_820E0158)  // (link, node, 2, -1): ties a node to one of the screen's four links
SF3_GUEST(sub_820EEBB0)  // SkillText_Bind(text block, node)
SF3_GUEST(sub_820EEEA0)  // SkillText_Reset(text block)
SF3_GUEST(sub_8212F340)  // ListCursor_UpdateVertical(cursor, f1 dt): nonzero when it moved
SF3_GUEST(sub_82136528)  // WSArrange_ReturnFromChild(list, child)
SF3_GUEST(sub_82137270)  // WSArrange_SelectNext(list): the key of the next member
SF3_GUEST(sub_821372F0)  // WSArrange_SelectPrev(list): the key of the member before
SF3_GUEST(sub_82137AA8)  // ?
SF3_GUEST(sub_82138668)  // ?
SF3_GUEST(sub_8213CE58)  // ?
SF3_GUEST(sub_8213D0D0)  // ?
SF3_GUEST(sub_82160168)  // (arrow): takes its present place as the start of a glide
SF3_GUEST(sub_82160180)  // ArrowSystem_SetMoveSpeed(arrow, f1)
SF3_GUEST(sub_82160190)  // ArrowSystem_MoveTo(arrow, f1 x, f2 y, f3 time)
SF3_GUEST(sub_82160208)  // ArrowSystem_UpdateMove(arrow, f1 dt): nonzero while gliding
SF3_GUEST(sub_82201080)  // (layer data, name): the texture of that name
SF3_GUEST(sub_822020E0)  // (layer, name): its data of that name
SF3_GUEST(sub_82202190)  // UIScene: draws a layer's backdrop
#undef SF3_GUEST

namespace {

// ================================================================================================
// WSArrangeSelect's menu
// ================================================================================================

constexpr uint32_t kSaWorld = 0x82004E50;      // "World": the world map's UI layer
constexpr uint32_t kSaWorldSub = 0x8200506C;   // its sub-layer ("03")
constexpr uint32_t kSaWSMSTopMenu = 0x825E21B8;

// UILayer_FindNode(GlobalManager +0xE8 scene, layer, sub-layer, name).
uint32_t SaFindNode(PPCContext& ctx, u8* base, uint32_t layer, uint32_t sub, uint32_t name) {
  return uint32_t(G(821F5A70, Load32(base, GM(ctx, base) + 0xE8), layer, sub, name));
}

// WSArrangeSelect_DrawMenu(menu): the party select screen under it (MSTopMenu's draw, 8215E638),
// then the three choices (texts +0x2C..+0x34) centred in the box of the World layer's 0_DUMMY2
// (x, y, width, height), one row (0_DUMMY4's y less 0_DUMMY2's) apart, with the highlight box on
// the cursor's row (+0x3C) after the Group node's scene.
void Native_WSArrangeSelect_DrawMenu(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0xE0);
  G(8215E638, Load32(base, kSaWSMSTopMenu), 1);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  constexpr uint32_t kBox = 0x820023F8, kNext = 0x820022DC;  // "0_DUMMY2", "0_DUMMY4"
  const double x = LoadF32(base, SaFindNode(ctx, base, kSaWorld, kSaWorldSub, kBox) + 0x1C);
  double y = LoadF32(base, SaFindNode(ctx, base, kSaWorld, kSaWorldSub, kBox) + 0x20);
  const double width = LoadF32(base, SaFindNode(ctx, base, kSaWorld, kSaWorldSub, kBox) + 0x44);
  const double height = LoadF32(base, SaFindNode(ctx, base, kSaWorld, kSaWorldSub, kBox) + 0x48);
  SaFindNode(ctx, base, kSaWorld, kSaWorldSub, kNext);
  const double step = Fsubs(LoadF32(base, SaFindNode(ctx, base, kSaWorld, kSaWorldSub, kNext) + 0x20), y);
  const int32_t cursor = S32(Load32(base, menu + 0x3C));
  const double centre = double(float(double(Fctiwz(double(float(std::fma(width, LoadF32(base, 0x82000E0C), x)))))));  // 0.5
  G(821FE0D8, SaFindNode(ctx, base, kSaWorld, kSaWorldSub, 0x82001F28));  // "Group"
  ctx.r3.u64 = drawer;
  ctx.r8.u64 = 0xFF643219;
  ctx.r9.u64 = 0x00643219;
  ctx.f1.f64 = x;
  ctx.f2.f64 = SaRowY(cursor, step, y);
  ctx.f3.f64 = width;
  ctx.f4.f64 = height;
  CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  for (uint32_t i = 0; i < 3; ++i) {
    SaDrawText(ctx, base, drawer, Load32(base, menu + 0x2C + 4 * i), 0xFFFFFFFF, centre, y, 1);
    y = Fadds(y, step);
  }
}

// ================================================================================================
// WSChangeEquip: switching character
// ================================================================================================

constexpr uint32_t kSaSlotOfRow = 0x825C078C;  // the equipment slot (CharStatus_SetEquip) of each row

// The comparison's "no figure" marks (-1) from +0x19BA4 to +0x19BFC and the selection fields the
// character switch clears (the same as ResetSelection except the slot and the item chosen).
void SaChangeEquipClear(u8* base, uint32_t screen) {
  for (uint32_t at : {0x19C3Cu, 0x19C7Cu, 0x19C44u, 0x19C68u}) Store32(base, screen + at, 0);
  for (uint32_t i = 0; i < 2; ++i) {
    Store32(base, screen + 0x19C80 + 4 * i, 0);
    Store32(base, screen + 0x19C48 + 4 * i, 0);
  }
  for (uint32_t i = 0; i < 3; ++i) {
    const uint32_t at = screen + 0x19C50 + 4 * i;
    Store32(base, at + 0x38, 0);
    Store32(base, at, 0);
    Store32(base, at + 0x44, 0);
    Store32(base, at + 0xC, 0);
  }
  for (uint32_t at = 0x19BA4; at < 0x19C00; at += 4) Store32(base, screen + at, 0xFFFFFFFF);
}

// WSChangeEquip_SwitchCharacter(screen, key): shows another character (L/R): the comparison
// cleared, the character's texts (WSChangeEquip_LoadCharacter), its portrait (icon kind 0xA) on
// the status layer's (+0x19CAC) 0_DUMMY4 node (kept in +0x19CCC), and when the row under the cursor
// (+0x14) holds an item: that item (+0x19C74), its name (+0x19D68), its slot (+0x19C38) and its
// details (WSChangeEquip_LoadItemDetail).
void W_WSChangeEquip_SwitchCharacter(std::vector<Range>& w, const PPCContext& c, const u8*) { SaWatchChangeEquip(w, c.r3.u32); }
void Native_WSChangeEquip_SwitchCharacter(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, key = ctx.r4.u32;
  Frame frame(ctx, base, 0x920);
  const uint32_t unused = frame.At(0x490), binding = frame.At(0x50);
  SaChangeEquipClear(base, screen);
  Store32(base, screen + 0x19C6C, key);
  Store32(base, screen + 0x19C78, 0);
  G(8213BE00, screen, key);
  Store32(base, screen + 0x19CFC, 0);
  Store32(base, screen + 0x19D00, 0);
  const uint32_t status = uint32_t(G(820C9028, SaGame(ctx, base), key));
  G(821FDF08, unused);
  G(821FDF08, binding);
  const uint32_t icons = Load32(base, GM(ctx, base) + 0x114);
  const int32_t id = int16_t(uint16_t(G(820D1A40, status)));
  G(820DCF08, icons, 0xA, id, binding, 0);
  const uint32_t node = FindChild(ctx, base, Load32(base, screen + 0x19CAC), 0x820022DC);  // "0_DUMMY4"
  Store32(base, screen + 0x19CCC, node);
  G(821FE270, node, binding);
  const uint32_t row = Load32(base, screen + 0x14);
  if (const uint32_t item = Load32(base, screen + 0x19C44 + 4 * row); item != 0) {
    Store32(base, screen + 0x19C74, item);
    Store32(base, screen + 0x19D68, Load32(base, screen + 0x19D40 + 4 * row));
    Store32(base, screen + 0x19C38, Load32(base, kSaSlotOfRow + 4 * row));
    G(82138250, screen);
  }
  G(821FDB18, binding);
  G(821FDB18, unused);
}

// ================================================================================================
// WSChangeEquip: the item under the cursor
// ================================================================================================

// WSChangeEquip_LoadItemDetail(screen): with a slot chosen (+0x19C38), the details of the item
// under the cursor (+0x19C78 while choosing an item, else the one worn, +0x19C74), after the
// character's skills are rebuilt:
// - its ability (+0x18 of the row, 1..1000: the row at +0x19D14, flag +0x19CFC) or skill (past
//   1000: its text into the skill list at +0x4C, flag +0x19D00);
// - for the first three rows (+0x14 < 3) the figures are shown (+0x19D08 = 1; rows 3..8 clear it,
//   later rows leave it): the cost and stat bonuses (+0x19AA8..), and the accuracy (+0x19AC8) and
//   evasion (+0x19ACC) the worn item adds (CharStatus with the slot empty, then with it back), and
//   six attribute and six resistance bonuses (+0x19AD0, +0x19AE8).
// Without such an item all three flags are cleared.
void W_WSChangeEquip_LoadItemDetail(std::vector<Range>& w, const PPCContext& c, const u8*) { SaWatchChangeEquip(w, c.r3.u32); }
void Native_WSChangeEquip_LoadItemDetail(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t slot_at = screen + 0x19C38;
  Frame frame(ctx, base, 0xB0);
  if (Load32(base, slot_at) == 0) return;
  const uint32_t game = SaGame(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x19C6C)));
  G(820D27D0, status);
  const uint32_t id = Load32(base, screen + (S32(Load32(base, screen + 0x44)) == 2 ? 0x19C78 : 0x19C74));
  const uint32_t equip = uint32_t(G(820C9C60, game, id));
  if (equip == 0) {
    for (uint32_t at : {0x19D08u, 0x19CFCu, 0x19D00u}) Store32(base, screen + at, 0);
    return;
  }
  const int32_t ability = S32(Load32(base, equip + 0x18));
  if (ability <= 1000 && ability > 0) {
    Store32(base, screen + 0x19D14, uint32_t(G(820C9AB8, game, uint32_t(ability))));
    Store32(base, screen + 0x19CFC, 1);
  } else {
    Store32(base, screen + 0x19CFC, 0);
  }
  const int32_t skill = S32(Load32(base, equip + 0x18));
  if (skill > 1000) {
    G(820EF030, screen + 0x4C, uint32_t(G(820C9B10, game, uint32_t(skill))));
    Store32(base, screen + 0x19D00, 1);
  } else {
    Store32(base, screen + 0x19D00, 0);
  }
  const uint32_t row = Load32(base, screen + 0x14);
  if (row < 3)
    Store32(base, screen + 0x19D08, 1);
  else if (row < 9)
    Store32(base, screen + 0x19D08, 0);
  if (Load32(base, screen + 0x19D08) == 0) return;
  const auto s8 = [&](uint32_t at) { return uint32_t(int32_t(int8_t(Load8(base, equip + at)))); };
  const auto s16 = [&](uint32_t at) { return uint32_t(int32_t(int16_t(Load16(base, equip + at)))); };
  const uint32_t slot = Load32(base, slot_at);
  Store32(base, screen + 0x19AA8, s8(4));
  Store32(base, screen + 0x19AAC, s16(6));
  Store32(base, screen + 0x19AB0, s16(8));
  Store32(base, screen + 0x19AB4, s8(5));
  Store32(base, screen + 0x19AB8, s16(0xA));
  Store32(base, screen + 0x19ABC, s16(0xC));
  Store32(base, screen + 0x19AC0, s16(0xE));
  Store32(base, screen + 0x19AC4, s16(0x10));
  G(820D1920, status, slot, 0);
  G(820D2DB8, status);
  const double accuracy = ctx.f1.f64;
  G(820D2E58, status);
  const double evasion = ctx.f1.f64;
  G(820D1920, status, Load32(base, slot_at), Load32(base, screen + 0x19C74));
  G(820D2DB8, status);
  Store32(base, screen + 0x19AC8, uint32_t(Fctiwz(Fsubs(ctx.f1.f64, accuracy))));
  G(820D2E58, status);
  Store32(base, screen + 0x19ACC, uint32_t(Fctiwz(Fsubs(ctx.f1.f64, evasion))));
  for (uint32_t k = 0; k < 6; ++k) {
    Store32(base, screen + 0x19AD0 + 4 * k, s8(0x1C + k));
    Store32(base, screen + 0x19AE8 + 4 * k, s8(0x22 + k));
  }
}

// ================================================================================================
// WSCountryStatus: opening
// ================================================================================================

// WSCountryStatus_Open(status, nation): the World layer's CStatus node (+0x10) for the nation
// (+0x18), mode 3 (+0x70): its flag (icon kind 0xB) on 0_DUMMY1; texts: the year (+0x1C, +0x20 the
// figure, 1000 + (month - 1) / 12), the month (+0x30, +0x34), +0x44, +0x5C, +0x60, +0x4C..+0x54,
// the nation's name (+0x48); the number of the nation's characters (+0x64) and, for its leader, the
// roster status (+0x68), the name (+0x58) and the face (icon kind 0xA) on 0_DUMMY; the nation's
// name image ICON\CNAME\NAMEnn (+0x6C) on 0_DUMMY4; then the layout CStatus.uia (node +0x510 = 0
// first), played in from the start, and the node's +0x770 into +0x14.
void W_WSCountryStatus_Open(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x10, 0x64});
  // The CStatus node (the same each time): +0x510 cleared here, +0x770 read after its layout loads.
  if (const uint32_t node = Load32(base, c.r3.u32 + 0x10); node != 0) {
    w.push_back({node + 0x510, 4});
    w.push_back({node + 0x770, 4});
  }
}
void Native_WSCountryStatus_Open(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32, nation = ctx.r4.u32;
  Frame frame(ctx, base, 0xE60);
  const uint32_t flag = frame.At(0x9D0), face = frame.At(0x150), name_image = frame.At(0x590);
  const uint32_t path = frame.At(0x50);
  const uint32_t game = SaGame(ctx, base);
  const uint32_t record = uint32_t(G(820C9D00, game, nation));
  const int32_t month = S32(uint32_t(G(820C8B18, game)));
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), kSaWorld));
  const uint32_t node = uint32_t(G(821F64F0, layer, 0x820052F0));
  Store32(base, status + 0x10, node);
  Store32(base, status + 0x18, nation);
  Store32(base, status + 0x70, 3);
  G(821FDF08, flag);
  G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xB, nation, flag, 0);
  G(821FE270, FindChild(ctx, base, Load32(base, status + 0x10), 0x8200229C), flag);  // "0_DUMMY1"
  constexpr uint32_t kNumber = 0x82001838;
  Store32(base, status + 0x1C, uint32_t(G(820C9770, game, 0x27B8)));
  G(820C8758, status + 0x20, kNumber, uint32_t(DivW(month - 1, 12) + 1000));
  Store32(base, status + 0x30, uint32_t(G(820C9770, game, 0x27B9)));
  G(820C8758, status + 0x34, kNumber, uint32_t(month - 1 - DivW(month - 1, 12) * 12 + 1));
  Store32(base, status + 0x44, uint32_t(G(820C9770, game, 0x27BA)));
  Store32(base, status + 0x5C, uint32_t(G(820C9770, game, 0x2721)));
  Store32(base, status + 0x60, uint32_t(G(820C9770, game, 0x3F0)));
  Store32(base, status + 0x4C, uint32_t(G(820C9770, game, 0x2762)));
  Store32(base, status + 0x50, uint32_t(G(820C9770, game, 0x2763)));
  Store32(base, status + 0x54, uint32_t(G(820C9770, game, 0x2764)));
  Store32(base, status + 0x48, uint32_t(G(820C9738, game, nation)));
  const int32_t count = S32(uint32_t(G(820C8F70, game)));
  Store32(base, status + 0x64, 0);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t member = uint32_t(G(820C8FE0, game, uint32_t(i)));
    if (uint32_t(Load8(base, Load32(base, member) + 1) & 0x7F) != nation) continue;
    Store32(base, status + 0x64, Load32(base, status + 0x64) + 1);
    if (S32(Load32(base, Load32(base, member) + 0x38)) != int16_t(Load16(base, record + 2))) continue;
    Store32(base, status + 0x68, member);
    Store32(base, status + 0x58, uint32_t(G(820C9368, game, uint32_t(int32_t(int16_t(Load16(base, record + 2)))))));
    G(821FDF08, face);
    const uint32_t dummy = FindChild(ctx, base, Load32(base, status + 0x10), 0x82002270);  // "0_DUMMY"
    G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xA, uint32_t(int32_t(int16_t(Load16(base, record + 2)))), face, 0);
    G(821FE270, dummy, face);
    G(821FDB18, face);
  }
  G(821FDF08, name_image);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004D74, 0x82005244, nation);  // "%s%02d", "ICON\CNAME\NAME"
  const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
  Store32(base, status + 0x6C, texture);
  G(821FDE20, name_image, texture);
  G(821FE270, FindChild(ctx, base, Load32(base, status + 0x10), 0x820022DC), name_image);  // "0_DUMMY4"
  Store32(base, Load32(base, status + 0x10) + 0x510, 0);
  CallVirtual(ctx, base, Load32(base, status + 0x10), 0x24, 0x820052E4);  // "CStatus.uia"
  ctx.f1.f64 = LoadF32(base, kSaZero);
  ctx.r3.u64 = Load32(base, status + 0x10);
  CallSet(ctx, base, 0x82201DF8, sub_82201DF8, kR3, kF1);
  Store32(base, status + 0x14, Load32(base, Load32(base, status + 0x10) + 0x770));
  G(821FDB18, name_image);
  G(821FDB18, flag);
}

// ================================================================================================
// The date panel
// ================================================================================================

// WSCharTalk_DrawList (named so from where it is called; it draws the date): on the World layer's
// node 0x82001BC4, after its Group2 scene, "year" (text 0x27B8) at 0_DUMMY2, the year (1000 +
// month / 12: the date counts months from 1, so December shows the next year) right-aligned at the
// end of 0_DUMMY21, "month" (0x27B9) at 0_DUMMY211, the month right-aligned at the end of
// 0_DUMMY2111, and text 0x27BA at 0_DUMMY21111.
void Native_WSCharTalk_DrawList(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x130);
  const uint32_t year = frame.At(0x70), month_text = frame.At(0x80);
  const uint32_t game = SaGame(ctx, base);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const int32_t month = S32(uint32_t(G(820C8B18, game)));
  const uint32_t year_label = uint32_t(G(820C9770, game, 0x27B8));
  G(820C9770, game, 0x27B9);
  G(820C9770, game, 0x27BA);
  constexpr uint32_t kNumber = 0x82001838;
  G(820C8758, year, kNumber, uint32_t(DivW(month, 12) + 1000));
  const uint32_t month_label = uint32_t(G(820C9770, game, 0x27B9));
  G(820C8758, month_text, kNumber, uint32_t(month - 1 - DivW(month - 1, 12) * 12 + 1));
  const uint32_t last_label = uint32_t(G(820C9770, game, 0x27BA));
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), kSaWorld));
  const uint32_t node = uint32_t(G(821F64F0, layer, 0x82001BC4));
  G(821FE0D8, FindChild(ctx, base, node, 0x8200260C));  // "Group2"
  const auto at = [&](uint32_t name, uint32_t field) { return LoadF32(base, FindChild(ctx, base, node, name) + field); };
  constexpr uint32_t k2 = 0x820023F8, k21 = 0x8200263C, k211 = 0x82002630, k2111 = 0x82002624, k21111 = 0x82005254;
  const double x0 = at(k2, 0x1C), y0 = at(k2, 0x20);
  const double x1 = at(k21, 0x1C), y1 = at(k21, 0x20), w1 = at(k21, 0x44);
  const double x2 = at(k211, 0x1C), y2 = at(k211, 0x20);
  const double x3 = at(k2111, 0x1C), y3 = at(k2111, 0x20), w3 = at(k2111, 0x44);
  const double x4 = at(k21111, 0x1C), y4 = at(k21111, 0x20);
  SaDrawText(ctx, base, drawer, year_label, 0xFFFFFFFF, x0, y0);
  SaDrawText(ctx, base, drawer, year, 0xFFFFFFFF, Fadds(w1, x1), y1, 2);
  SaDrawText(ctx, base, drawer, month_label, 0xFFFFFFFF, x2, y2);
  SaDrawText(ctx, base, drawer, month_text, 0xFFFFFFFF, Fadds(w3, x3), y3, 2);
  SaDrawText(ctx, base, drawer, last_label, 0xFFFFFFFF, x4, y4);
}

// ================================================================================================
// WSArrange: the update
// ================================================================================================

// WSArrange_Update(screen, f1 dt): the phase (+0x2C, taken from +0x30) after the +0x88 object's
// slot 0x50 call:
//   1 the list (+0x3C): the scroll knob (+0x2984 = top +0x2978 + fraction * travel +0x298C, and
//     the botton_scroll node of +0x74); a page down (0xD, 9) or up (0xC, 8) that moved the cursor
//     restarts the arrow at the cursor's row and plays CurFace (+0xA4 while it moves); any move
//     shows the cursor's face; then the arrow and CurFace step. B leaves (by +0x2974: 0 the world
//     map's menu, 1 the party select's); Y opens the member's detail (WSCharDetail), A the member's
//     equipment (WSChangeEquip, mode +0x70 = 0) or customizing (+0x70 = 1), as child screens (2);
//   2 the child screen runs (StateMachine_Update).
// (The knob node's +0x20 is a node found here, written with the knob's value: not watched.)
void W_WSArrange_Update(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x2C, 0x80});  // the phases, the list (+0x3C), the arrow's place, +0xA4
  w.push_back({c.r3.u32 + 0x2970, 0x20});
}
void Native_WSArrange_Update(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xA0);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, screen + 0x2C) != Load32(base, screen + 0x30)) Store32(base, screen + 0x2C, Load32(base, screen + 0x30));
  CallVirtual(ctx, base, Load32(base, screen + 0x88), 0x50);
  const int32_t phase = S32(Load32(base, screen + 0x2C));
  if (phase == 2) {
    ctx.r3.u64 = screen;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821752D0, sub_821752D0, kR3, kF1);
    return;
  }
  if (phase != 1) return;
  const int32_t cursor = S32(Load32(base, screen + 0x40));
  ctx.r3.u64 = screen + 0x3C;
  ctx.f1.f64 = dt;
  const int32_t moved = S32(uint32_t(CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1)));
  G(8212F5D0, screen + 0x3C);
  const double knob = double(float(std::fma(ctx.f1.f64, LoadF32(base, screen + 0x298C), LoadF32(base, screen + 0x2978))));
  StoreF32(base, screen + 0x2984, float(knob));
  StoreF32(base, FindChild(ctx, base, Load32(base, screen + 0x74), kSaScrollKnob) + 0x20, float(knob));
  if (moved != 0x7FFFFFFF) {
    uint32_t play = 0;
    if ((moved == 0xD || moved == 9) && cursor < S32(Load32(base, screen + 0x44)) - 1)
      play = 1;
    else if ((moved == 0xC || moved == 8) && cursor > 0)
      play = 2;
    if (play != 0) {
      SaArrowRestart(ctx, base, Load32(base, screen + 0x8C));
      SaArrangeArrowToRow(ctx, base, screen);
      Store32(base, screen + 0xA4, 1);
      ctx.r3.u64 = Load32(base, screen + 0x9C);
      ctx.r5.u64 = kSaCurFace;
      ctx.f1.f64 = LoadF32(base, kSaZero);
      CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
      G(821F7720, Load32(base, screen + 0x9C), play, kSaCurFace);
    }
    G(821365C8, screen);
  }
  ctx.r3.u64 = Load32(base, screen + 0x8C);
  ctx.f1.f64 = dt;
  CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
  if (Load32(base, screen + 0xA4) != 0) {
    ctx.r3.u64 = Load32(base, screen + 0x9C);
    ctx.r5.u64 = kSaCurFace;
    ctx.r6.u64 = 0;
    ctx.f1.f64 = dt;
    Store32(base, screen + 0xA4, uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1)));
  }
  if (G(820C70E0, input, kButtonB, 0) != 0) {
    const uint32_t from = Load32(base, screen + 0x2974);
    if (from == 0)
      G(82155910, Load32(base, 0x825E2168), 4);  // WSMenu
    else if (from == 1)
      G(8215EC70, Load32(base, kSaWSMSTopMenu), 4);
    return;
  }
  uint32_t child;
  if (G(820C70E0, input, 4, 0) != 0) {
    PlayCue(ctx, base, kCueOk);
    G(820DD580, Load32(base, kSaTransition), 0);
    G(82170440, Load32(base, kSaWSCharDetail), 1, SaArrangeCursorKey(base, screen), 0, 1);
    child = Load32(base, kSaWSCharDetail);
  } else {
    if (G(820C70E0, input, kButtonA, 0) == 0) return;
    PlayCue(ctx, base, kCueOk);
    const uint32_t mode = Load32(base, screen + 0x70);
    if (mode == 0) {
      G(820DD580, Load32(base, kSaTransition), 8);
      G(8213C400, Load32(base, 0x825E2144), SaArrangeCursorKey(base, screen));  // WSChangeEquip
      child = Load32(base, 0x825E2144);
    } else if (mode == 1) {
      G(820DD580, Load32(base, kSaTransition), 8);
      G(82144528, Load32(base, 0x825E2158), SaArrangeCursorKey(base, screen), 0, 0);  // WSCustomize
      child = Load32(base, 0x825E2158);
    } else {
      return;
    }
  }
  G(821752C0, screen, child);
  Store32(base, screen + 0x30, 2);
}

// ================================================================================================
// WSChangeEquip: the character's texts
// ================================================================================================

// WSChangeEquip_LoadCharacter(screen, key): the character's element (+0x19CF4), move and jump
// (texts +0x19DD0, +0x19DE0), experience to the next level (+0x19CA0: 500 - experience, 500 when
// that is negative; text +0x19DF0, or the "--" 820050B0 past level 98), name (+0x19DC4), class
// name (+0x19DC8), cost (+0x19C3C), level, max HP, max SP and starting SP (texts +0x19EA0,
// +0x19EB0, +0x19ED0, +0x19FB0; the figures at most 9999), and the ten equipment slots: slot k
// (the status record's +0x10 + 4k) goes to row (k + 9) % 10: its item (+0x19C44 + 4 * row), the
// item's name (+0x19D40 + 4 * row), its cost (+0x19C7C + 4 * row, not for slot 0) and that cost as
// a text (rows 1..8 at +0x19E00, +0x19E10, +0x19E30 .. +0x19E80, row 0 at +0x19E20, row 9 at
// +0x19E90); then the total cost (WSChangeEquip_CalcEquipCost).
void W_WSChangeEquip_LoadCharacter(std::vector<Range>& w, const PPCContext& c, const u8*) { SaWatchChangeEquip(w, c.r3.u32); }
void Native_WSChangeEquip_LoadCharacter(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, key = ctx.r4.u32;
  Frame frame(ctx, base, 0xB0);
  constexpr uint32_t kNumber = 0x82001838;
  const uint32_t game = SaGame(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, key));
  const uint32_t move = uint32_t(G(820D2A40, status));
  const uint32_t jump = uint32_t(int32_t(int8_t(uint8_t(G(820D1AD0, status)))));
  Store32(base, screen + 0x19CF4, uint32_t(G(820D1AB0, status)));
  G(820C8758, screen + 0x19DD0, kNumber, move);
  G(820C8758, screen + 0x19DE0, kNumber, jump);
  GM(ctx, base);
  const uint32_t next_at = screen + 0x19CA0;
  const int32_t next = 500 - S32(Load32(base, Load32(base, status) + 4));
  Store32(base, next_at, uint32_t(next < 0 ? 500 : next));
  Store32(base, screen + 0x19DC4,
          uint32_t(G(820C9368, game, uint32_t(int32_t(int16_t(uint16_t(G(820D1A40, status))))))));
  Store32(base, screen + 0x19DC8,
          uint32_t(G(820C93F8, game, uint32_t(int32_t(int8_t(uint8_t(G(820D1AA0, status))))))));
  Store32(base, screen + 0x19C3C, uint32_t(G(820D1EE0, status)));
  const int32_t level = int8_t(Load8(base, Load32(base, status)));
  const int32_t hp = std::min(S32(uint32_t(G(820D2AA0, status))), 9999);
  const int32_t sp = std::min(S32(uint32_t(G(820D2B10, status))), 9999);
  const int32_t start_sp = std::min(S32(uint32_t(G(820D1948, status))), 9999);
  if (level > 98)
    CallPure(ctx, base, 0x8220B288, sub_8220B288, screen + 0x19DF0, 0x820050B0);
  else
    G(820C8758, screen + 0x19DF0, kNumber, Load32(base, next_at));
  G(820C8758, screen + 0x19EA0, kNumber, uint32_t(level));
  G(820C8758, screen + 0x19EB0, kNumber, uint32_t(hp));
  G(820C8758, screen + 0x19ED0, kNumber, uint32_t(sp));
  G(820C8758, screen + 0x19FB0, kNumber, uint32_t(start_sp));
  // Slot k into its row; the cost kept unless it is slot 0.
  const auto slot = [&](uint32_t k, uint32_t text) {
    const uint32_t row = (k + 9) % 10;
    const uint32_t item = Load32(base, Load32(base, status) + 0x10 + 4 * k);
    Store32(base, screen + 0x19C44 + 4 * row, item);
    if (item == 0) return;
    Store32(base, screen + 0x19D40 + 4 * row, uint32_t(G(820C95E0, game, item)));
    const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, screen + 0x19C44 + 4 * row)));
    const uint32_t cost = uint32_t(int32_t(int8_t(Load8(base, equip + 4))));
    if (k != 0) Store32(base, screen + 0x19C7C + 4 * row, cost);
    G(820C8758, screen + text, kNumber, cost);
  };
  slot(1, 0x19E20);
  slot(2, 0x19E00);
  slot(3, 0x19E10);
  for (uint32_t j = 0; j < 3; ++j) {
    slot(4 + j, 0x19E30 + 0x10 * j);
    slot(7 + j, 0x19E60 + 0x10 * j);
  }
  slot(0, 0x19E90);
  G(82138530, screen);
}

// ================================================================================================
// WSArrange: drawing
// ================================================================================================

// The text drawer 821788B8 with every parameter: scale (sx, sy), box (w, h), colour.
void SaText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t align, double x, double y, double sx,
            double sy, double w, double h, uint32_t colour = 0xFFFFFFFF) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = sx;
  ctx.f4.f64 = sy;
  ctx.f5.f64 = w;
  ctx.f6.f64 = h;
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, kSaZero);
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}
// ceil (a CRT hook: not journaled), rounded to single.
double SaCeil(PPCContext& ctx, u8* base, double v) {
  ctx.f1.f64 = v;
  GuestCall(0x8220B540, sub_8220B540, ctx, base, 0, kF1, true);
  return double(float(ctx.f1.f64));
}

// WSArrange_DrawList(screen): the face node (+0xA0) and the list's layer (+0x74); the title
// (+0xCC) centred on 0_DUMMY9 in the drawer's font 2 at scale 1.3; then, with the list shown
// (+0x2970), the highlight box on the cursor's row (in 0_README: rows of ceil(height / 9), from
// its y - 1) and the rows from the top one (+0x50; +0x4C rows): unless only names are shown
// (+0x34), class name, level, max HP and max SP (texts +0x1A0, +0x1B0, +0x1D0; right-aligned at
// the ends of 0_DUMMY1111, 0_DUMMY11112, 0_DUMMY11111) and the name in 0_DUMMY11's box; the arrow;
// the help bar: pairs (button, text) (0, the title), (1, text 0x2743), (4, text 0x2748).
void W_WSArrange_DrawList(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, 0x825E16E4) + 0x38, 4});  // the drawer's font
}
void Native_WSArrange_DrawList(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x190);
  const uint32_t layer_at = screen + 0x74;
  const uint32_t name_box = FindChild(ctx, base, Load32(base, layer_at), 0x82002290);  // "0_DUMMY11"
  const uint32_t title_box = FindChild(ctx, base, Load32(base, layer_at), 0x820029B0);  // "0_DUMMY9"
  const uint32_t list_box = FindChild(ctx, base, Load32(base, layer_at), 0x82002404);  // "0_README"
  const double one = LoadF32(base, 0x82000CEC);
  double y = Fsubs(LoadF32(base, list_box + 0x20), one);
  const double box_x = LoadF32(base, list_box + 0x1C), box_w = LoadF32(base, list_box + 0x44);
  const double row_h = SaCeil(ctx, base, Fmuls(LoadF32(base, list_box + 0x48), LoadF32(base, 0x82004FC0)));  // 1/9
  const double name_x = LoadF32(base, name_box + 0x1C), name_w = LoadF32(base, name_box + 0x44);
  const double name_h = LoadF32(base, name_box + 0x48);
  const double title_x = LoadF32(base, title_box + 0x1C), title_y = LoadF32(base, title_box + 0x20);
  const double title_w = LoadF32(base, title_box + 0x44);
  G(821FE0D8, Load32(base, screen + 0xA0));
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  G(821FE0D8, Load32(base, layer_at));
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 2);
  const double big = LoadF32(base, 0x82004FBC);  // 1.3
  const double size = LoadF32(base, 0x82001834);
  SaText(ctx, base, drawer, Load32(base, screen + 0xCC), 1,
         double(float(std::fma(title_w, double(LoadF32(base, 0x82000E0C)), title_x))), title_y, big, big, size, size);
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
  const uint32_t top = Load32(base, screen + 0x50);
  if (Load32(base, screen + 0x2970) != 0) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFF643219;
    ctx.r9.u64 = 0x00643219;
    ctx.f1.f64 = box_x;
    ctx.f2.f64 = Fsubs(SaRowY(S32(Load32(base, screen + 0x54)), row_h, y), one);
    ctx.f3.f64 = box_w;
    ctx.f4.f64 = row_h;
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
    const double two = LoadF32(base, 0x82001664);
    constexpr uint32_t kNumber = 0x82001838;
    for (int32_t i = 0; i < S32(Load32(base, screen + 0x4C)); ++i) {
      const uint32_t row_at = screen + (top + 0x9E4) * 4 + 4 * uint32_t(i);
      if (Load32(base, screen + 0x34) == 0) {
        const uint32_t layer = Load32(base, layer_at);
        const uint32_t c1 = FindChild(ctx, base, layer, 0x82002284);  // "0_DUMMY111"
        const uint32_t c2 = FindChild(ctx, base, Load32(base, layer_at), 0x82002278);  // "0_DUMMY1111"
        const uint32_t c3 = FindChild(ctx, base, Load32(base, layer_at), 0x82004FAC);  // "0_DUMMY11112"
        const uint32_t c4 = FindChild(ctx, base, Load32(base, layer_at), 0x8200346C);  // "0_DUMMY11111"
        G(820C8758, screen + 0x1A0, kNumber, Load32(base, Load32(base, row_at) + 4));
        G(820C8758, screen + 0x1B0, kNumber, Load32(base, Load32(base, row_at) + 8));
        G(820C8758, screen + 0x1D0, kNumber, Load32(base, Load32(base, row_at) + 0xC));
        const double text_y = Fadds(y, two);
        SaText(ctx, base, drawer, Load32(base, Load32(base, row_at)), 0, LoadF32(base, c1 + 0x1C), text_y, one, one, size, size);
        SaText(ctx, base, drawer, screen + 0x1A0, 2, Fadds(LoadF32(base, c2 + 0x44), LoadF32(base, c2 + 0x1C)), text_y, one,
               one, size, size);
        SaText(ctx, base, drawer, screen + 0x1B0, 2, Fadds(LoadF32(base, c3 + 0x44), LoadF32(base, c3 + 0x1C)), text_y, one,
               one, size, size);
        SaText(ctx, base, drawer, screen + 0x1D0, 2, Fadds(LoadF32(base, c4 + 0x44), LoadF32(base, c4 + 0x1C)), text_y, one,
               one, size, size);
      }
      SaText(ctx, base, drawer, Load32(base, Load32(base, row_at) + 0x4C), 0, name_x, Fadds(y, two), one, one, name_w, name_h);
      y = Fadds(row_h, y);
    }
  }
  G(820EB138, Load32(base, screen + 0x8C));
  const uint32_t pairs = frame.At(0x80);
  Store32(base, pairs, 0);
  Store32(base, pairs + 4, Load32(base, screen + 0xCC));
  Store32(base, pairs + 8, 1);
  Store32(base, pairs + 0xC, Text(ctx, base, SaGame(ctx, base), 0x2743));
  Store32(base, pairs + 0x10, 4);
  Store32(base, pairs + 0x14, Text(ctx, base, SaGame(ctx, base), 0x2748));
  G(820DE2B0, Load32(base, kSaHelpBar), pairs, 3);
}

// ================================================================================================
// WSChangeEquip: the preview of an item
// ================================================================================================

constexpr uint32_t kSaUp = 0xFF00DE3C, kSaSame = 0xFFFFFFFF, kSaDown = 0xC8E6000A;  // figure colours
uint32_t SaCompareColour(int32_t now, int32_t before) { return now > before ? kSaUp : now == before ? kSaSame : kSaDown; }

// WSChangeEquip_ComputePreviewStats(screen): the character's (+0x19C6C) figures with the item
// worn in the slot (+0x19C38, item +0x19C70) kept (+0x19B48 .. +0x19BA0), then with the item under
// the cursor (+0x19C78) in its place: that item's ability / skill (as LoadItemDetail), the new
// figures (+0x19B00 ..) and their colours against the kept ones (+0x19BA4 ..: up, same, down), and
// the character's texts as LoadCharacter writes them (the experience to the next level 0 from level
// 99); then the worn item back.
void W_WSChangeEquip_ComputePreviewStats(std::vector<Range>& w, const PPCContext& c, const u8*) { SaWatchChangeEquip(w, c.r3.u32); }
void Native_WSChangeEquip_ComputePreviewStats(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x100);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  const auto set = [&](uint32_t at, uint32_t v) { Store32(base, screen + at, v); };
  const uint32_t game = SaGame(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, field(0x19C6C)));
  const uint32_t worn = field(0x19C70);
  G(820D1920, status, field(0x19C38), worn);
  // The figure getters (f1) in the order the function reads them, and where each goes: kept, new,
  // colour.
  struct Figure {
    uint32_t address;
    GuestFn fn;
    uint32_t kept, now, colour;
  };
  const Figure kFigures[] = {
      {0x820D2BD8, sub_820D2BD8, 0x19B5C, 0x19B00, 0x19BB8},  // attack
      {0x820D2CC8, sub_820D2CC8, 0x19B64, 0x19B08, 0x19BC0},  // defense
      {0x820D2C38, sub_820D2C38, 0x19B60, 0x19B04, 0x19BBC},  // magic attack
      {0x820D2D28, sub_820D2D28, 0x19B68, 0x19B0C, 0x19BC4},  // magic defense
      {0x820D2DB8, sub_820D2DB8, 0x19B6C, 0x19B10, 0x19BC8},  // accuracy
      {0x820D2E58, sub_820D2E58, 0x19B70, 0x19B14, 0x19BCC},  // evasion
  };
  const auto figure = [&](const Figure& f) {
    ctx.r3.u64 = status;
    CallSet(ctx, base, f.address, f.fn, kR3, 0);
    return uint32_t(Fctiwz(ctx.f1.f64));
  };
  if (status != 0) {
    for (const Figure& f : kFigures) set(f.kept, figure(f));
    for (uint32_t i = 0; i < 6; ++i) {
      set(0x19B74 + 4 * i, uint32_t(G(820D20D8, status, i)));
      set(0x19B8C + 4 * i, uint32_t(G(820D1FD8, status, i)));
    }
    set(0x19B58, uint32_t(G(820D2A40, status)));
    set(0x19B54, uint32_t(int32_t(int8_t(uint8_t(G(820D1AD0, status))))));
    set(0x19B48, uint32_t(G(820D2AA0, status)));
    set(0x19B4C, uint32_t(G(820D2B10, status)));
    set(0x19B50, uint32_t(G(820D1948, status)));
  }
  G(820D1920, status, field(0x19C38), field(0x19C78));
  G(820D27D0, status);
  if (const uint32_t equip = uint32_t(G(820C9C60, game, field(0x19C78))); equip != 0) {
    const int32_t ability = S32(Load32(base, equip + 0x18));
    if (ability <= 1000 && ability > 0) {
      set(0x19D14, uint32_t(G(820C9AB8, game, uint32_t(ability))));
      set(0x19CFC, 1);
    } else {
      set(0x19CFC, 0);
    }
    const int32_t skill = S32(Load32(base, equip + 0x18));
    if (skill > 1000) {
      G(820EF030, screen + 0x4C, uint32_t(G(820C9B10, game, uint32_t(skill))));
      set(0x19D00, 1);
    } else {
      set(0x19D00, 0);
    }
  }
  if (status != 0) {
    for (const Figure& f : kFigures) {
      const uint32_t v = figure(f);
      set(f.now, v);
      set(f.colour, SaCompareColour(S32(v), S32(field(f.kept))));
    }
    for (uint32_t i = 0; i < 6; ++i) {
      const uint32_t a = uint32_t(G(820D20D8, status, i));
      set(0x19B18 + 4 * i, a);
      set(0x19BD0 + 4 * i, SaCompareColour(S32(a), S32(field(0x19B74 + 4 * i))));
      const uint32_t r = uint32_t(G(820D1FD8, status, i));
      set(0x19B30 + 4 * i, r);
      set(0x19BE8 + 4 * i, SaCompareColour(S32(r), S32(field(0x19B8C + 4 * i))));
    }
    const int32_t move = S32(uint32_t(G(820D2A40, status)));
    const int32_t jump = int8_t(uint8_t(G(820D1AD0, status)));
    set(0x19BB4, SaCompareColour(move, S32(field(0x19B58))));
    set(0x19BB0, SaCompareColour(jump, S32(field(0x19B54))));
    set(0x19CF4, uint32_t(G(820D1AB0, status)));
    constexpr uint32_t kNumber = 0x82001838;
    G(820C8758, screen + 0x19DD0, kNumber, uint32_t(move));
    G(820C8758, screen + 0x19DE0, kNumber, uint32_t(jump));
    GM(ctx, base);
    const int32_t next = 500 - S32(Load32(base, Load32(base, status) + 4));
    set(0x19CA0, uint32_t(next < 0 ? 500 : next));
    if (int8_t(Load8(base, Load32(base, status))) >= 99) set(0x19CA0, 0);
    set(0x19DC4, uint32_t(G(820C9368, game, uint32_t(int32_t(int16_t(uint16_t(G(820D1A40, status))))))));
    set(0x19DC8, uint32_t(G(820C93F8, game, uint32_t(int32_t(int8_t(uint8_t(G(820D1AA0, status))))))));
    set(0x19C3C, uint32_t(G(820D1EE0, status)));
    const int32_t level = int8_t(Load8(base, Load32(base, status)));
    const int32_t hp = std::min(S32(uint32_t(G(820D2AA0, status))), 9999);
    const int32_t sp = std::min(S32(uint32_t(G(820D2B10, status))), 9999);
    const int32_t start_sp = std::min(S32(uint32_t(G(820D1948, status))), 9999);
    set(0x19BAC, SaCompareColour(start_sp, S32(field(0x19B50))));
    set(0x19BA4, SaCompareColour(hp, S32(field(0x19B48))));
    set(0x19BA8, SaCompareColour(sp, S32(field(0x19B4C))));
    if (level > 98)
      CallPure(ctx, base, 0x8220B288, sub_8220B288, screen + 0x19DF0, 0x820050B0);
    else
      G(820C8758, screen + 0x19DF0, kNumber, field(0x19CA0));
    G(820C8758, screen + 0x19EA0, kNumber, uint32_t(level));
    G(820C8758, screen + 0x19EB0, kNumber, uint32_t(hp));
    G(820C8758, screen + 0x19ED0, kNumber, uint32_t(sp));
    G(820C8758, screen + 0x19FB0, kNumber, uint32_t(start_sp));
  }
  G(820D1920, status, field(0x19C38), field(0x19C70));
}

// ================================================================================================
// WSChangeEquip: the item list
// ================================================================================================

// WSChangeEquip_BuildItemList(screen, kind, worn, cursor, top, freed cost): the items of a kind
// (0..4: the item index range from 820C9130 .. 820C9298) that the party owns, as entries of 0x7C
// bytes from +0x3C8 (count +0x19CF8; entry 0 is "none", text 0x1F41), each: +0 +4 attack and
// defence, +8 item, +C in use, +10 free (owned - in use), +14 owned, +18 name, +1C six attributes,
// +34 six resistances, +4C cost, +50..+5C four stats, +60 a figure (byte 5), +64/+68/+6C colours
// (the name, the cost, the figures), +70 the character's class may use it, +74 can be chosen, +78
// worn by this character. Then the uses by the player's characters (roster nation 0xC): an item
// in use by others and none free is greyed (or red when this character wears it elsewhere), the
// worn item yellow. Then the list (+0x20) set up with the count, cursor, 9 rows and top row.
void W_WSChangeEquip_BuildItemList(std::vector<Range>& w, const PPCContext& c, const u8*) { SaWatchChangeEquip(w, c.r3.u32); }
void Native_WSChangeEquip_BuildItemList(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, kind = ctx.r4.u32, worn = ctx.r5.u32, cursor = ctx.r6.u32;
  const uint32_t top = ctx.r7.u32, freed = ctx.r8.u32;
  Frame frame(ctx, base, 0xF0);
  // The arguments spilled into the caller's parameter area, as the original does.
  Store32(base, frame.At(0x114), worn);
  Store32(base, frame.At(0x11C), cursor);
  Store32(base, frame.At(0x124), top);
  constexpr uint32_t kGrey = 0xC8E6000A, kWhite = 0xFFFFFFFF, kWorn = 0xFFDEEE29, kMine = 0xFF00DE3C;
  constexpr uint32_t kOthers = 0xFF3B3C3D;
  G(82138530, screen);
  const uint32_t count_at = screen + 0x19CF8;
  Store32(base, count_at, 0);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, screen + 0x3C8, 0, 0x196E0);
  const uint32_t game = SaGame(ctx, base);
  const uint32_t key_at = screen + 0x19C6C;
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, key_at)));
  int32_t first = 0, last = 0;
  switch (kind) {
    case 0: first = S32(uint32_t(G(820C9130, game))); last = S32(uint32_t(G(820C9158, game))); break;
    case 1: first = S32(uint32_t(G(820C9180, game))); last = S32(uint32_t(G(820C91A8, game))); break;
    case 2: first = S32(uint32_t(G(820C91D0, game))); last = S32(uint32_t(G(820C91F8, game))); break;
    case 3: first = S32(uint32_t(G(820C9220, game))); last = S32(uint32_t(G(820C9248, game))); break;
    case 4: first = S32(uint32_t(G(820C9270, game))); last = S32(uint32_t(G(820C9298, game))); break;
    default: break;
  }
  const auto entry = [&]() { return screen + 0x3C8 + 0x7C * Load32(base, count_at); };
  Store32(base, entry() + 0x18, Text(ctx, base, game, 0x1F41));
  Store32(base, entry() + 0x8, 0);
  Store32(base, entry() + 0x64, kWhite);
  Store32(base, entry() + 0x68, 0);
  Store32(base, entry() + 0x6C, 0);
  Store32(base, entry() + 0x74, 1);
  Store32(base, count_at, 1);
  for (int32_t index = first; index < last + 1; ++index) {
    const uint32_t owned = Load8(base, uint32_t(G(820CA310, game + 0x3834, uint32_t(index))));
    if (owned == 0) continue;
    Store32(base, entry() + 0x14, owned);
    Store32(base, entry() + 0x10, Load32(base, entry() + 0x14));
    Store32(base, entry() + 0x8, Load32(base, uint32_t(G(820C9BC0, game, uint32_t(index)))));
    const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, entry() + 0x8)));
    const auto s8 = [&](uint32_t at) { return uint32_t(int32_t(int8_t(Load8(base, equip + at)))); };
    const auto s16 = [&](uint32_t at) { return uint32_t(int32_t(int16_t(Load16(base, equip + at)))); };
    for (uint32_t k = 0; k < 6; ++k) {
      Store32(base, entry() + 0x1C + 4 * k, s8(0x1C + k));
      Store32(base, entry() + 0x34 + 4 * k, s8(0x22 + k));
    }
    Store32(base, entry() + 0x0, s16(6));
    Store32(base, entry() + 0x4, s16(8));
    Store32(base, entry() + 0x50, s16(0xA));
    Store32(base, entry() + 0x54, s16(0xC));
    Store32(base, entry() + 0x58, s16(0xE));
    Store32(base, entry() + 0x5C, s16(0x10));
    Store32(base, entry() + 0x60, s8(5));
    const int32_t cls = int8_t(uint8_t(G(820D1AA0, status)));
    Store32(base, entry() + 0x70, cls >= 1 && cls <= 19 ? (1u << cls) & Load32(base, equip + 0x14) : 0);
    Store32(base, entry() + 0x4C, s8(4));
    const uint32_t e = entry();
    if (Load32(base, e + 0x70) != 0) {
      Store32(base, e + 0x64, kWhite);
      Store32(base, e + 0x6C, kWhite);
      const int32_t cost = S32(Load32(base, e + 0x4C)) + S32(Load32(base, screen + 0x19C40)) - S32(freed);
      if (cost > S32(Load32(base, screen + 0x19C3C))) {
        Store32(base, e + 0x68, kGrey);
        Store32(base, e + 0x74, 0);
      } else {
        Store32(base, e + 0x68, kWhite);
        Store32(base, e + 0x74, 1);
        Store32(base, e + 0x78, 0);
      }
    } else {
      Store32(base, e + 0x64, kGrey);
      Store32(base, e + 0x6C, kGrey);
      Store32(base, e + 0x74, 0);
      Store32(base, e + 0x78, 0);
    }
    Store32(base, entry() + 0x18, uint32_t(G(820C95E0, game, Load32(base, entry() + 0x8))));
    Store32(base, count_at, Load32(base, count_at) + 1);
  }
  const int32_t members = S32(uint32_t(G(820C8F70, game)));
  if (Load32(base, count_at) == 0) return;
  for (int32_t m = 0; m < members; ++m) {
    const uint32_t member = uint32_t(G(820C8FE0, game, uint32_t(m)));
    if ((Load8(base, Load32(base, member) + 1) & 0x7F) != kSaPlayerArmy) continue;
    for (uint32_t slot = 0; slot < 10; ++slot) {
      if (Load32(base, Load32(base, member) + 0x10 + 4 * slot) == 0) continue;
      for (uint32_t i = 0; i < 0x348; ++i) {
        const uint32_t e = screen + 0x3C8 + 0x7C * i;
        const auto set = [&](uint32_t at, uint32_t v) { Store32(base, e + at, v); };
        const uint32_t item = Load32(base, Load32(base, member) + 0x10 + 4 * slot);
        if (item != Load32(base, e + 0x8)) continue;
        const uint32_t in_use = Load32(base, e + 0xC) + 1;
        const int32_t free = S32(Load32(base, e + 0x14) - in_use);
        set(0xC, in_use);
        set(0x10, uint32_t(free));
        if (item == worn) {
          set(0x64, kWorn);
          set(0x68, kWorn);
          set(0x6C, kWorn);
          set(0x78, 1);
          set(0x74, 0);
          continue;
        }
        if (free > 0 && S32(Load32(base, e + 0x74)) == 1) {
          set(0x64, kWhite);
          set(0x68, kWhite);
          set(0x6C, kWhite);
          set(0x78, 0);
          continue;
        }
        if (S32(Load32(base, e + 0x74)) != 1 && Load32(base, e + 0x68) != kGrey) continue;
        const uint32_t owner = Load32(base, Load32(base, member) + 0x38);
        set(0x74, 0);
        if (S32(Load32(base, key_at)) == S32(owner)) {
          set(0x64, kMine);
          set(0x6C, kMine);
          set(0x78, 1);
        } else {
          set(0x64, kOthers);
          set(0x6C, kOthers);
          set(0x78, 0);
          for (uint32_t k = 0; k < 10; ++k) {
            const uint32_t st = uint32_t(G(820C9028, game, Load32(base, key_at)));
            if (Load32(base, Load32(base, st) + 0x10 + 4 * k) == Load32(base, e + 0x8)) {
              set(0x64, kMine);
              set(0x6C, kMine);
              set(0x74, 0);
              set(0x78, 1);
            }
          }
          if (S32(Load32(base, e + 0x10)) <= 0) continue;
        }
        if (free > 0) {
          set(0x78, 0);
          set(0x6C, kWhite);
          set(0x64, kWhite);
          set(0x74, 0);
        }
      }
    }
  }
  G(8212F4A0, screen + 0x20, Load32(base, count_at), Load32(base, frame.At(0x11C)), 9, Load32(base, frame.At(0x124)));
}

// ================================================================================================
// WSCharList: drawing
// ================================================================================================

// WSCharList_DrawList(list): the list's layer (+0x2770): the nation's figures (texts +0x277C,
// +0x2780 right-aligned, +0x2790, +0x2794 right-aligned, +0x27A4 at 0_DUMMY2 .. 0_DUMMY21111), the
// title (+0x28AC) at 0_DUMMY9 in font 2 at scale 1.3, faded with the Group animation (+0x2774: the
// alpha its 821F66C8 gives at +0x30); with the list shown (+0x28C8) the highlight box on the
// cursor's row (+0x28E4; rows of ceil(0_README's height / 9)) and the rows from the top one
// (+0x28E0; +0x28DC rows): the name in 0_DUMMY11's box, then level, class name, max HP, max SP
// (texts +0x27BC, +0x27CC, +0x27DC) faded too; the help bar (0, 82001F30), (4, +0x28B0), (1,
// +0x28B4).
void W_WSCharList_DrawList(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, 0x825E16E4) + 0x38, 4});  // the drawer's font
}
void Native_WSCharList_DrawList(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x1A0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t top = Load32(base, list + 0x28E0);
  const uint32_t fade = uint32_t(G(821F66C8, Load32(base, list + 0x2774), 1));
  const auto layer = [&]() { return Load32(base, list + 0x2770); };
  const uint32_t box = FindChild(ctx, base, layer(), 0x82002404);  // "0_README"
  const double box_x = LoadF32(base, box + 0x1C), box_w = LoadF32(base, box + 0x44);
  double y = LoadF32(base, box + 0x20);
  const double row_h = SaCeil(ctx, base, Fmuls(LoadF32(base, box + 0x48), LoadF32(base, 0x82004FC0)));  // 1/9
  const uint32_t name_box = FindChild(ctx, base, layer(), 0x82002290);   // "0_DUMMY11"
  const uint32_t title_box = FindChild(ctx, base, layer(), 0x820029B0);  // "0_DUMMY9"
  const double name_x = LoadF32(base, name_box + 0x1C), name_w = LoadF32(base, name_box + 0x44);
  const double name_h = LoadF32(base, name_box + 0x48);
  const double title_x = LoadF32(base, title_box + 0x1C), title_y = LoadF32(base, title_box + 0x20);
  G(821FE0D8, layer());
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
  const double one = LoadF32(base, 0x82000CEC), size = LoadF32(base, 0x82001834);
  const auto plain = [&](uint32_t text, uint32_t align, double x, double y, uint32_t colour) {
    SaText(ctx, base, drawer, text, align, x, y, one, one, size, size, colour);
  };
  // A text at a node (x, y), or right-aligned at its end (x + w, y): the node found once per value.
  const auto at_node = [&](uint32_t name, uint32_t text, bool right) {
    const double x = LoadF32(base, FindChild(ctx, base, layer(), name) + 0x1C);
    const uint32_t node = FindChild(ctx, base, layer(), name);
    const double ny = LoadF32(base, node + 0x20);
    if (!right) return plain(text, 0, x, ny, 0xFFFFFFFF);
    const double w = LoadF32(base, FindChild(ctx, base, layer(), name) + 0x44);
    plain(text, 2, Fadds(w, x), ny, 0xFFFFFFFF);
  };
  at_node(0x820023F8, Load32(base, list + 0x277C), false);  // "0_DUMMY2"
  at_node(0x8200263C, list + 0x2780, true);                  // "0_DUMMY21"
  at_node(0x82002630, Load32(base, list + 0x2790), false);  // "0_DUMMY211"
  at_node(0x82002624, list + 0x2794, true);                  // "0_DUMMY2111"
  at_node(0x82005254, Load32(base, list + 0x27A4), false);  // "0_DUMMY21111"
  const uint32_t colour = uint32_t(Load8(base, fade + 0x30)) << 24 | 0x00FFFFFF;
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 2);
  const double big = LoadF32(base, 0x82004FBC);  // 1.3
  SaText(ctx, base, drawer, Load32(base, list + 0x28AC), 0, title_x, title_y, big, big, size, size, colour);
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
  if (Load32(base, list + 0x28C8) != 0) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFF643219;
    ctx.r9.u64 = 0x00643219;
    ctx.f1.f64 = box_x;
    ctx.f2.f64 = Fsubs(SaRowY(S32(Load32(base, list + 0x28E4)), row_h, y), one);
    ctx.f3.f64 = box_w;
    ctx.f4.f64 = row_h;
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
    constexpr uint32_t kNumber = 0x82001838;
    for (int32_t i = 0; i < S32(Load32(base, list + 0x28DC)); ++i) {
      const uint32_t row = Load32(base, list + (top + 0x964) * 4 + 4 * uint32_t(i));
      SaText(ctx, base, drawer, Load32(base, row + 0x4C), 0, name_x, y, one, one, name_w, name_h);
      const uint32_t level_node = FindChild(ctx, base, layer(), 0x82002278);  // "0_DUMMY1111"
      const uint32_t class_node = FindChild(ctx, base, layer(), 0x82002284);  // "0_DUMMY111"
      const uint32_t hp_node = FindChild(ctx, base, layer(), 0x82004FAC);     // "0_DUMMY11112"
      const uint32_t sp_node = FindChild(ctx, base, layer(), 0x8200346C);     // "0_DUMMY11111"
      const auto end = [&](uint32_t node) { return Fadds(LoadF32(base, node + 0x44), LoadF32(base, node + 0x1C)); };
      const double class_x = LoadF32(base, class_node + 0x1C);
      const double level_x = end(level_node), hp_x = end(hp_node), sp_x = end(sp_node);
      G(820C8758, list + 0x27BC, kNumber, Load32(base, row + 4));
      G(820C8758, list + 0x27CC, kNumber, Load32(base, row + 8));
      G(820C8758, list + 0x27DC, kNumber, Load32(base, row + 0xC));
      plain(list + 0x27BC, 2, level_x, y, colour);
      plain(Load32(base, row), 0, class_x, y, colour);
      plain(list + 0x27CC, 2, hp_x, y, colour);
      plain(list + 0x27DC, 2, sp_x, y, colour);
      y = Fadds(row_h, y);
    }
  }
  const uint32_t pairs = frame.At(0x80);
  Store32(base, pairs, 0);
  Store32(base, pairs + 4, 0x82001F30);
  Store32(base, pairs + 8, 4);
  Store32(base, pairs + 0xC, Load32(base, list + 0x28B0));
  Store32(base, pairs + 0x10, 1);
  Store32(base, pairs + 0x14, Load32(base, list + 0x28B4));
  ctx.r3.u64 = Load32(base, kSaHelpBar);
  ctx.r4.u64 = pairs;
  ctx.r5.u64 = 3;
  // Without r4: right behind the pairs the original has saved a register, which a check would compare.
  CallSet(ctx, base, 0x820DE2B0, sub_820DE2B0, kR3 | kR5, 0);
}

// ================================================================================================
// WSChangeEquip: the character's panel
// ================================================================================================

// fmadds: float(a * b + c).
double SaFma(double a, double b, double c) { return double(float(std::fma(a, b, c))); }

// WSChangeEquip_DrawCharPanel(screen, with Group1): the status layer (+0x19CAC; its backdrop, the
// portrait node +0x19CCC, Group): the name (+0x19DC4) centred on 0_DUMMY1 in font 2 at scale 1.3;
// the experience bar (the "Red" node of +0x19CB4 at width +0x19CA4 * +0x19CA8 while Group4 is
// drawn, then back to +0x19CA8); W_next and W_EXP_02 (their +0x25C cleared), Group2; the texts in
// a grid of 0_README (columns of ceil(width / 4), rows of ceil(height / 4)): labels +0x19D18 ..
// +0x19D24, class name, level, HP and SP ("/" between, the figures in their colours
// +0x19BA4..+0x19BAC), move and jump labels and figures, +0x19DCC and the experience to the next
// level; the element's icon (kind 1) at 0_icon_water3; Group1 when asked; then the equipment slots:
// a row each (0_README4's rows of ceil(height / 9), the cursor's row +0x14 highlighted) with the
// slot's icon (weapon, shields 2, armour 3, accessories 4; lit when an item is worn) at
// 0_icon_sword, 29 lower each row, and the item's name at 0_DUMMY.
// (The nodes' +0x44 and +0x25C are written with the same values each time: not watched.)
void W_WSChangeEquip_DrawCharPanel(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, 0x825E16E4) + 0x38, 4});  // the drawer's font
}
void Native_WSChangeEquip_DrawCharPanel(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, group1 = ctx.r4.u32;
  Frame frame(ctx, base, 0x5A0);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  GM(ctx, base);
  G(82202190, field(0x19CAC));
  G(821FE0D8, field(0x19CCC));
  const auto find = [&](uint32_t name) { return FindChild(ctx, base, field(0x19CAC), name); };
  G(821FE0D8, find(0x82001F28));  // "Group"
  const uint32_t d1 = find(0x8200229C);  // "0_DUMMY1"
  const double one = 1.0, size = 5000.0;
  const auto text = [&](uint32_t t, uint32_t align, double x, double y, uint32_t colour) {
    SaText(ctx, base, drawer, t, align, x, y, one, one, size, size, colour);
  };
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 2);
  const double big = LoadF32(base, 0x82004FBC);  // 1.3
  SaText(ctx, base, drawer, field(0x19DC4), 1, SaFma(LoadF32(base, d1 + 0x44), 0.5, LoadF32(base, d1 + 0x1C)),
         LoadF32(base, d1 + 0x20), big, big, size, size);
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
  const uint32_t bar = FindChild(ctx, base, field(0x19CB4), 0x82005180);  // "Red"
  StoreF32(base, bar + 0x44, float(Fmuls(LoadF32(base, screen + 0x19CA4), LoadF32(base, screen + 0x19CA8))));
  G(821FE0D8, FindChild(ctx, base, field(0x19CB4), 0x82002A50));  // "Group4"
  Store32(base, bar + 0x44, field(0x19CA8));
  Store32(base, find(0x82005178) + 0x25C, 0);  // "W_next"
  Store32(base, find(0x8200516C) + 0x25C, 0);  // "W_EXP_02"
  G(821FE0D8, find(0x8200260C));               // "Group2"
  const uint32_t grid = find(0x82002404);      // "0_README"
  const double x0 = LoadF32(base, grid + 0x1C), y0 = LoadF32(base, grid + 0x20);
  const double col = SaCeil(ctx, base, Fmuls(LoadF32(base, grid + 0x44), 0.25));
  const double row = SaCeil(ctx, base, Fmuls(LoadF32(base, grid + 0x48), 0.25));
  const double y1 = Fadds(row, y0), y2 = SaFma(row, 2.0, y0), y3 = SaFma(row, 3.0, y0);
  text(field(0x19D18), 0, x0, y0, 0xFFFFFFFF);
  text(field(0x19D1C), 0, x0, y1, 0xFFFFFFFF);
  text(field(0x19D20), 0, x0, y2, 0xFFFFFFFF);
  text(field(0x19D24), 0, x0, y3, 0xFFFFFFFF);
  text(field(0x19DC8), 0, Fsubs(SaFma(col, 2.0, x0), 24.0), y0, 0xFFFFFFFF);
  const double left = Fsubs(Fadds(col, x0), 24.0);
  text(screen + 0x19EA0, 2, Fsubs(Fadds(left, 52.0), 4.0), y1, 0xFFFFFFFF);
  const double now_x = Fadds(Fsubs(Fadds(left, 132.0), 4.0), 11.0);
  const double slash_x = Fadds(left, 64.0);
  const double max_x = Fadds(left, 62.0);
  constexpr uint32_t kSlash = 0x82002794;  // "/"
  text(screen + 0x19EB0, 2, now_x, y2, field(0x19BA4));
  text(kSlash, 0, slash_x, y2, 0xFFFFFFFF);
  text(screen + 0x19EB0, 2, max_x, y2, field(0x19BA4));
  text(screen + 0x19ED0, 2, now_x, y3, field(0x19BA8));
  text(kSlash, 0, slash_x, y3, 0xFFFFFFFF);
  text(screen + 0x19FB0, 2, max_x, y3, field(0x19BAC));
  const double label_x = Fsubs(SaFma(col, 3.0, x0), 16.0);
  text(field(0x19D70), 0, label_x, y2, 0xFFFFFFFF);
  text(field(0x19DA4), 0, label_x, y3, 0xFFFFFFFF);
  const double right = Fadds(Fsubs(SaFma(col, 4.0, x0), 8.0), 8.0);
  text(screen + 0x19DD0, 2, right, y2, field(0x19BB4));
  text(screen + 0x19DE0, 2, right, y3, field(0x19BB0));
  text(field(0x19DCC), 0, slash_x, y1, 0xFFFFFFFF);
  text(screen + 0x19DF0, 2, right, y1, 0xFFFFFFFF);

  const uint32_t binding = frame.At(0xA0);
  G(821FDF08, binding);
  const uint32_t element = find(0x82005148);  // "0_icon_water3"
  const double ex = LoadF32(base, element + 0x1C), ey = LoadF32(base, element + 0x20);
  const uint32_t image = uint32_t(G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 1, field(0x19CF4), binding, 0));
  ctx.r3.u64 = image;
  ctx.r5.u64 = image;
  ctx.r6.u64 = 0xFFFFFFFF;
  ctx.r7.u64 = 0;
  ctx.f1.f64 = ex;
  ctx.f2.f64 = ey;
  ctx.f3.f64 = ctx.f4.f64 = -1.0;
  CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
  if (group1 != 0) G(821FE0D8, find(0x8200274C));  // "Group1"

  const uint32_t worn = frame.At(0x70);  // a flag per slot: an item is worn
  for (uint32_t i = 0; i < 9; ++i) Store32(base, worn + 4 * i, 0);
  for (uint32_t i = 0; i < 9; ++i)
    if (field(0x19C44 + 4 * i) != 0) Store32(base, worn + 4 * i, 1);
  const double name_x = LoadF32(base, find(0x82002270) + 0x1C);  // "0_DUMMY"
  const uint32_t rows = find(0x8200513C);                          // "0_README4"
  double y = Fsubs(LoadF32(base, rows + 0x20), 2.0);
  const double rows_w = LoadF32(base, rows + 0x44);
  const double row_h = SaCeil(ctx, base, Fmuls(LoadF32(base, rows + 0x48), LoadF32(base, 0x82004FC0)));  // 1/9
  const uint32_t sword = find(0x82005124);  // "0_icon_sword"
  const double sword_w = LoadF32(base, sword + 0x44), icon_x = LoadF32(base, sword + 0x1C);
  double icon_y = LoadF32(base, sword + 0x20);
  ctx.r3.u64 = drawer;
  ctx.r8.u64 = 0xFF643219;
  ctx.r9.u64 = 0x00643219;
  ctx.f1.f64 = Fadds(sword_w, icon_x);
  ctx.f2.f64 = SaRowY(S32(field(0x14)), row_h, y);
  ctx.f3.f64 = Fadds(sword_w, rows_w);
  ctx.f4.f64 = Fsubs(row_h, one);
  CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  for (int32_t i = 0; i < S32(field(0x18)); ++i) {
    uint32_t kind = 0;
    if (i == 0) kind = 1;
    else if (i <= 2) kind = 2;
    else if (i <= 5) kind = 3;
    else if (i <= 8) kind = 4;
    if (kind != 0) {
      ctx.r5.u64 = kind;
      ctx.r6.u64 = Load32(base, worn + 4 * uint32_t(i));
      ctx.r7.u64 = 0;
      ctx.r8.u64 = 0xFFFFFFFF;
      ctx.r9.u64 = 0;
      ctx.f1.f64 = icon_x;
      ctx.f2.f64 = icon_y;
      CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
      if (field(0x19C44 + 4 * uint32_t(i)) != 0) text(field(0x19D40 + 4 * uint32_t(i)), 0, name_x, Fadds(y, 2.0), 0xFFFFFFFF);
    }
    y = Fadds(row_h, y);
    icon_y = Fadds(icon_y, 29.0);
  }
  G(821FDB18, binding);
}

// ================================================================================================
// WSChangeEquip: the item list and the comparison
// ================================================================================================

// Sprite_Draw 820DBB68(r5 sprite, r6 colour, r7 align, f1 x, f2 y, f3 w, f4 h), here with
// colour -1, align 0 and its own size (-1, -1).
void SaSprite(PPCContext& ctx, u8* base, uint32_t sprite, double x, double y) {
  ctx.r3.u64 = sprite;
  ctx.r5.u64 = sprite;
  ctx.r6.u64 = 0xFFFFFFFF;
  ctx.r7.u64 = 0;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = -1.0;
  CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
}
// Icon_DrawType2WithMark 820DC3D0 (r5 kind, r6 lit, r7 0, r8 -1, r9 0, f1 x, f2 y): a slot icon.
void SaSlotIcon(PPCContext& ctx, u8* base, uint32_t kind, uint32_t lit, double x, double y) {
  ctx.r5.u64 = kind;
  ctx.r6.u64 = lit;
  ctx.r7.u64 = 0;
  ctx.r8.u64 = 0xFFFFFFFF;
  ctx.r9.u64 = 0;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
}
// The slot icon kind of an equipment row: weapon 1, shields 2, armour 3, accessories 4; 0 none.
uint32_t SaSlotKind(int32_t row) { return row == 0 ? 1 : row >= 1 && row <= 2 ? 2 : row >= 3 && row <= 5 ? 3 : row >= 6 && row <= 8 ? 4 : 0; }

// WSChangeEquip_DrawComparison(screen, in colour): the item list's layer (+0x19CB4; Group1 and
// Group3) and the list's rows (+0x30 from the top one +0x34; the cursor's row +0x38 highlighted
// in 0_README, narrower by the scroll bar when +0x24): row 0 ("none") at the 8200230C node, the others
// with their name, the number free, the slot's icon lit when worn, and the "CP_ne" mark of the
// 01 node when the item costs too much; the colours the entries' own (+0x64, +0x68, +0x6C) or
// grey (0xFF7F7F7F) without colour. Then the figures with the item under the cursor (+0x19B00 ..,
// their colours +0x19BB8 ..) beside their labels (+0x19D74 ..) at 0_DUMMY and 0_DUMMY4, six
// attributes, and the six resistances with their element icons (kind 1).
void Native_WSChangeEquip_DrawComparison(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, in_colour = ctx.r4.u32;
  Frame frame(ctx, base, 0x710);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  const auto a = [&](uint32_t name) { return FindChild(ctx, base, field(0x19CB4), name); };
  const auto b = [&](uint32_t name) { return FindChild(ctx, base, field(0x19CBC), name); };
  const auto fx = [&](uint32_t node) { return double(LoadF32(base, node + 0x1C)); };
  const auto fy = [&](uint32_t node) { return double(LoadF32(base, node + 0x20)); };
  const auto fw = [&](uint32_t node) { return double(LoadF32(base, node + 0x44)); };
  constexpr uint32_t kDummy = 0x82002270, kDummy4 = 0x820022DC;  // "0_DUMMY", "0_DUMMY4"
  const double left_x = fx(a(kDummy)), top_y = fy(a(kDummy));
  const double left_end = Fadds(fw(a(kDummy)), left_x);
  const double right_x = fx(a(kDummy4));
  const double right_end = Fadds(fw(a(kDummy4)), right_x);
  b(0x820029D4);
  b(0x820029D4);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t group3 = a(0x82002604);  // "Group3"
  const uint32_t group1 = a(0x8200274C);  // "Group1"
  b(0x82002A50);                          // "Group4"
  b(0x82002808);                          // "Group5"
  G(821FE0D8, group1);
  G(821FE0D8, group3);
  const uint32_t box = a(0x820023EC);  // "0_README"
  double y = Fadds(fy(box), 2.0);
  const double box_x = fx(box), box_w = fw(box);
  const double row_h = SaCeil(ctx, base, Fmuls(LoadF32(base, box + 0x48), LoadF32(base, 0x82004FC0)));  // 1/9
  const double none_x = fx(a(0x8200230C)), none_y = fy(a(0x8200230C));
  const uint32_t mark_at = frame.At(0x70);
  StoreF32(base, mark_at, LoadF32(base, a(0x82005134) + 0x1C));  // "CP_ne"
  const double name_x = fx(a(0x82002300));
  const double free_x = fx(a(0x820027DC));
  const double free_w = fw(a(0x820027DC));
  const double icon_x = fx(a(0x82005124));  // "0_icon_sword"
  a(0x82005124);
  const double bar_w = fw(a(0x82005124));
  constexpr uint32_t kNumber = 0x82001838;
  static constexpr uint32_t kFigureText[6] = {0xD0, 0xC0, 0xB0, 0x90, 0xE0, 0xA0};  // +0x19B00 .. +0x19B14
  for (uint32_t i = 0; i < 6; ++i) G(820C8758, frame.At(kFigureText[i]), kNumber, field(0x19B00 + 4 * i));
  for (uint32_t k = 0; k < 6; ++k) {
    G(820C8758, frame.At(0x150 + 0x10 * k), kNumber, field(0x19B18 + 4 * k));
    G(820C8758, frame.At(0xF0 + 0x10 * k), kNumber, field(0x19B30 + 4 * k));
  }
  const int32_t first = S32(field(0x34));
  ctx.r3.u64 = drawer;
  ctx.r8.u64 = 0xFF643219;
  ctx.r9.u64 = 0x00643219;
  ctx.f2.f64 = SaRowY(S32(field(0x38)), row_h, y);
  if (field(0x24) == 0) {
    ctx.f3.f64 = box_w;
    ctx.f1.f64 = box_x;
  } else {
    ctx.f3.f64 = Fsubs(box_w, bar_w);
    ctx.f1.f64 = Fadds(bar_w, box_x);
  }
  ctx.f4.f64 = Fsubs(row_h, 1.0);
  CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  const auto text = [&](uint32_t t, uint32_t align, double x, double ty, uint32_t colour) {
    SaText(ctx, base, drawer, t, align, x, ty, 1.0, 1.0, 5000.0, 5000.0, colour);
  };
  constexpr uint32_t kDim = 0xFF7F7F7F;
  for (int32_t i = 0; i < S32(field(0x30)); ++i) {
    const uint32_t e = screen + 0x3C8 + 0x7C * uint32_t(first + i);
    const uint32_t name_colour = in_colour != 0 ? Load32(base, e + 0x64) : kDim;
    const uint32_t cost_colour = in_colour != 0 ? Load32(base, e + 0x68) : kDim;
    const uint32_t free_colour = in_colour != 0 ? Load32(base, e + 0x6C) : kDim;
    G(820C8758, frame.At(0x1B0), kNumber, Load32(base, e + 0x4C));
    G(820C8758, frame.At(0x80), kNumber, Load32(base, e + 0x10));
    if (i + first == 0) {
      text(Load32(base, e + 0x18), 0, none_x, none_y, 0xFFFFFFFF);
    } else {
      text(Load32(base, e + 0x18), 0, name_x, y, name_colour);
      text(frame.At(0x80), 2, Fadds(free_w, free_x), y, free_colour);
      if (const uint32_t kind = SaSlotKind(S32(field(0x14))); kind != 0)
        SaSlotIcon(ctx, base, kind, Load32(base, e + 0x78), icon_x, Fadds(y, 3.0));
      if (cost_colour == 0xC8E6000A) {
        const uint32_t node = uint32_t(G(822020E0, field(0x19CB4), 0x82005028));  // "01"
        const uint32_t sprite = uint32_t(G(82201080, node, 0x82005134));        // "CP_ne"
        SaSprite(ctx, base, sprite, LoadF32(base, mark_at), Fsubs(y, 1.0));
      }
    }
    y = Fadds(row_h, y);
  }
  // The figures: label, value with the item, at 0_DUMMY (left) and 0_DUMMY4 (right), 29 apart.
  static constexpr struct {
    uint32_t left_label, left_text, left_colour, right_label, right_text, right_colour;
  } kRows[6] = {
      {0x19D74, 0x150, 0x19BD0, 0x19D8C, 0xD0, 0x19BB8}, {0x19D78, 0x160, 0x19BD4, 0x19D90, 0xB0, 0x19BC0},
      {0x19D7C, 0x170, 0x19BD8, 0x19D94, 0xC0, 0x19BBC}, {0x19D80, 0x180, 0x19BDC, 0x19D98, 0x90, 0x19BC4},
      {0x19D84, 0x190, 0x19BE0, 0x19D9C, 0xE0, 0x19BC8}, {0x19D88, 0x1A0, 0x19BE4, 0x19DA0, 0xA0, 0x19BCC},
  };
  for (uint32_t r = 0; r < 6; ++r) {
    const double ry = r == 0 ? top_y : Fadds(top_y, 29.0 * r);
    text(field(kRows[r].left_label), 0, left_x, ry, 0xFFFFFFFF);
    text(frame.At(kRows[r].left_text), 2, left_end, ry, field(kRows[r].left_colour));
    text(field(kRows[r].right_label), 0, right_x, ry, 0xFFFFFFFF);
    text(frame.At(kRows[r].right_text), 2, right_end, ry, field(kRows[r].right_colour));
  }
  // The resistances: element icon (kind 1, element n) and the figure, two to a row.
  const uint32_t binding = frame.At(0x1C0);
  G(821FDF08, binding);
  static constexpr struct {
    uint32_t element, text, colour;
    bool right;
    float icon_dy, text_dy;
  } kResist[6] = {
      {2, 0x110, 0x19BF0, false, 177.0f, 174.0f}, {0, 0xF0, 0x19BE8, true, 177.0f, 174.0f},
      {1, 0x100, 0x19BEC, false, 206.0f, 203.0f}, {3, 0x120, 0x19BF4, true, 206.0f, 203.0f},
      {4, 0x130, 0x19BF8, false, 235.0f, 232.0f}, {5, 0x140, 0x19BFC, true, 235.0f, 232.0f},
  };
  for (const auto& r : kResist) {
    const double iy = Fadds(top_y, r.icon_dy);
    const uint32_t image = uint32_t(G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 1, r.element, binding, 0));
    SaSprite(ctx, base, image, r.right ? right_x : left_x, iy);
    text(frame.At(r.text), 2, r.right ? right_end : left_end, Fadds(top_y, r.text_dy), field(r.colour));
  }
  G(821FDB18, binding);
}

// ================================================================================================
// WSChangeEquip: opening
// ================================================================================================

// WSChangeEquip_Open(screen, key): the character's figures cleared and loaded
// (WSChangeEquip_LoadCharacter), the slot list (+0x10, 9 rows) and the selection reset; the
// Status scene's layers: +0x19CAC (the status), +0x19CBC (the choices, layout ChangeE..), +0x19CC0
// (the skills, layout ChangeES..), +0x19CB4 (the items, the cost bars +0x19C00 and +0x19C1C); the
// labels (texts 0x271A .., 0x2725 .., 0x1F42 .. 0x1F4F, 0x515, 0xFA4); the character's face
// (kind 0xA) on 0_DUMMY4 (+0x19CCC); the skill list (+0x4C) on Group6; the scroll bar (+0x19DA8
// top, +0x19DAC .. +0x19DBC), the experience bar's width (+0x19CA8); Group3, Group4 and Group6
// shown in full; the animation sets (+0x19CD0, +0x19CD4) at the start; the two arrows' places
// (+0x19CDC .., +0x19CE4 ..) with the shared arrow (GlobalManager +0x10C) on the first; the row
// steps (+0x19CEC, +0x19CF0).
void W_WSChangeEquip_Open(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  SaWatchChangeEquip(w, c.r3.u32);
  // The layers' animation sets (+0x770), read after their layouts are loaded: the layers as they
  // were (the Status scene's layers stay the same).
  for (uint32_t at : {0x19CBCu, 0x19CC0u})
    if (const uint32_t node = Load32(base, c.r3.u32 + at); node != 0) w.push_back({node + 0x770, 4});
}
void Native_WSChangeEquip_Open(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, key = ctx.r4.u32;
  Frame frame(ctx, base, 0x940);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  const auto set = [&](uint32_t at, uint32_t v) { Store32(base, screen + at, v); };
  const auto setf = [&](uint32_t at, double v) { StoreF32(base, screen + at, float(v)); };
  SaChangeEquipClear(base, screen);
  set(0x19C6C, key);
  set(0x19C78, 0);
  G(8213BE00, screen, key);
  set(0x44, 0);
  for (uint32_t at : {0x19CFCu, 0x19D00u, 0x19FD0u, 0x19D04u, 0x19D08u, 0x19D0Cu, 0x19D10u}) set(at, 0);
  set(0x48, 1);
  G(8212F320, screen + 0x10, 9, 0);
  const uint32_t game = SaGame(ctx, base);
  constexpr uint32_t kStatus = 0x820051E8;  // "Status"
  const auto layer = [&](uint32_t name) {
    return uint32_t(G(821F64F0, uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), kStatus)), name));
  };
  set(0x19CAC, layer(0x820051E4));
  set(0x19CBC, layer(0x82004E4C));
  set(0x19CC0, layer(0x82002410));
  constexpr uint32_t kGroup6 = 0x82002A48;
  const uint32_t group6 = FindChild(ctx, base, field(0x19CC0), kGroup6);
  const auto text = [&](uint32_t at, uint32_t id) { set(at, Text(ctx, base, game, id)); };
  text(0x19D28, 0x271A);
  text(0x19D2C, 0xBB9);
  text(0x19D30, 0x1F41);
  text(0x19D34, 0xBBA);
  text(0x19D38, 0xBBB);
  text(0x19D3C, 0xBBC);
  for (uint32_t i = 0; i < 4; ++i) text(0x19D18 + 4 * i, 0x2725 + i);
  set(0x19CB4, layer(0x82004ECC));
  G(820E0158, screen + 0x19C00, FindChild(ctx, base, field(0x19CB4), 0x820051DC), 2, 0xFFFFFFFF);  // "0_9_02"
  G(820E0158, screen + 0x19C1C, FindChild(ctx, base, field(0x19CB4), 0x820051D4), 2, 0xFFFFFFFF);  // "0_9_021"
  for (uint32_t i = 0; i < 14; ++i) text(0x19D6C + 4 * i, 0x1F42 + i);
  text(0x19DA4, 0x515);
  const uint32_t status = uint32_t(G(820C9028, game, key));
  const uint32_t unused = frame.At(0x490), binding = frame.At(0x50);
  G(821FDF08, unused);
  G(821FDF08, binding);
  const uint32_t icons = Load32(base, GM(ctx, base) + 0x114);
  G(820DCF08, icons, 0xA, uint32_t(int32_t(int16_t(uint16_t(G(820D1A40, status))))), binding, 0);
  const uint32_t face = FindChild(ctx, base, field(0x19CAC), 0x820022DC);  // "0_DUMMY4"
  set(0x19CCC, face);
  G(821FE270, face, binding);
  G(820EEEA0, screen + 0x4C);
  G(820EEBB0, screen + 0x4C, group6);
  text(0x19DCC, 0xFA4);
  const auto items = [&](uint32_t name) { return FindChild(ctx, base, field(0x19CB4), name); };
  set(0x19CA8, Load32(base, items(0x82005180) + 0x44));  // "Red": the experience bar's width
  setf(0x19DA8, Fadds(LoadF32(base, items(0x82004FF0) + 0x20), 8.0));
  constexpr uint32_t kTrack = 0x82004FD8;
  set(0x19DAC, Load32(base, items(kTrack) + 0x20));
  set(0x19DB0, Load32(base, items(kTrack) + 0x48));
  const float knob_h = LoadF32(base, items(kSaScrollKnob) + 0x48);
  const double travel = Fsubs(Fsubs(Fadds(Fsubs(LoadF32(base, screen + 0x19DAC), LoadF32(base, screen + 0x19DA8)),
                                          LoadF32(base, screen + 0x19DB0)),
                                    knob_h),
                              LoadF32(base, 0x82001BBC));  // 9
  StoreF32(base, screen + 0x19DB8, knob_h);
  setf(0x19DBC, travel);
  constexpr uint32_t kGroup3 = 0x82002604, kGroup4 = 0x82002A50;
  CallVirtual(ctx, base, FindChild(ctx, base, field(0x19CBC), kGroup3), 0x54, 0xFF, 0xFF, 0xFF, 0xFF);
  CallVirtual(ctx, base, FindChild(ctx, base, field(0x19CBC), kGroup4), 0x54, 0xFF, 0xFF, 0xFF, 0xFF);
  CallVirtual(ctx, base, FindChild(ctx, base, field(0x19CC0), kGroup6), 0x54, 0xFF, 0xFF, 0xFF, 0xFF);
  CallVirtual(ctx, base, field(0x19CBC), 0x24, 0x820051C8);  // its layout
  const auto at_start = [&](uint32_t set_at, uint32_t name) {
    ctx.r3.u64 = field(set_at);
    ctx.r5.u64 = name;
    ctx.f1.f64 = LoadF32(base, kSaZero);
    CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
  };
  constexpr uint32_t kAbility = 0x820051C0, kSkill = 0x820051A8;
  set(0x19CD0, Load32(base, field(0x19CBC) + 0x770));
  at_start(0x19CD0, kGroup3);
  at_start(0x19CD0, kAbility);
  SaStepAnim(ctx, base, field(0x19CD0), kGroup3, 0, LoadF32(base, kSaZero));
  SaStepAnim(ctx, base, field(0x19CD0), kAbility, 0, LoadF32(base, kSaZero));
  CallVirtual(ctx, base, field(0x19CC0), 0x24, 0x820051B0);  // its layout
  set(0x19CD4, Load32(base, field(0x19CC0) + 0x770));
  at_start(0x19CD4, kSkill);
  SaStepAnim(ctx, base, field(0x19CD4), kSkill, 0, LoadF32(base, kSaZero));
  set(0x19CD8, 0);
  constexpr uint32_t kArrow = 0x82004FD0;
  const uint32_t arrow1 = FindChild(ctx, base, field(0x19CAC), kArrow);
  set(0x19CDC, Load32(base, arrow1 + 0x1C));
  set(0x19CE0, Load32(base, arrow1 + 0x20));
  const uint32_t arrow2 = items(kArrow);
  set(0x19CE4, Load32(base, arrow2 + 0x1C));
  set(0x19CE8, Load32(base, arrow2 + 0x20));
  SaArrowRestart(ctx, base, Load32(base, GM(ctx, base) + 0x10C));
  SaArrowAt(ctx, base, Load32(base, GM(ctx, base) + 0x10C), LoadF32(base, screen + 0x19CDC), LoadF32(base, screen + 0x19CE0));
  const double d3 = LoadF32(base, FindChild(ctx, base, field(0x19CAC), 0x82003348) + 0x20);  // "0_DUMMY3"
  setf(0x19CEC, Fsubs(d3, LoadF32(base, FindChild(ctx, base, field(0x19CAC), 0x82002270) + 0x20)));  // "0_DUMMY"
  const double d61 = LoadF32(base, items(0x820050F4) + 0x20);
  setf(0x19CF0, Fsubs(d61, LoadF32(base, items(0x82002300) + 0x20)));
  G(821FDB18, binding);
  G(821FDB18, unused);
}

// ================================================================================================
// WSChangeEquip: the update
// ================================================================================================

// The shared arrow (GlobalManager +0x10C): ArrowSystem_UpdateMove(arrow, 0, f1 dt), nonzero while
// it glides.
uint32_t SaArrowGlide(PPCContext& ctx, u8* base, double dt) {
  ctx.r3.u64 = Load32(base, GM(ctx, base) + 0x10C);
  ctx.r5.u64 = 0;
  ctx.f1.f64 = dt;
  return uint32_t(CallSet(ctx, base, 0x82160208, sub_82160208, kR3 | kR5, kF1));
}
// The shared arrow glides to (x, y): its place kept as the start, speed 0, ArrowSystem_MoveTo
// with time 0.2.
void SaArrowGlideTo(PPCContext& ctx, u8* base, double x, double y) {
  G(82160168, Load32(base, GM(ctx, base) + 0x10C));
  ctx.r3.u64 = Load32(base, GM(ctx, base) + 0x10C);
  ctx.f1.f64 = LoadF32(base, kSaZero);
  CallSet(ctx, base, 0x82160180, sub_82160180, kR3, kF1);
  ctx.r3.u64 = Load32(base, GM(ctx, base) + 0x10C);
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = LoadF32(base, 0x82000E88);  // 0.2
  CallSet(ctx, base, 0x82160190, sub_82160190, kR3, kF1 | kF2 | kF3);
}
// UIAnimSet_Play(set, how, name), then the animation at its start and stepped once.
void SaPlayFromStart(PPCContext& ctx, u8* base, uint32_t set, uint32_t how, uint32_t name) {
  G(821F7720, set, how, name);
  ctx.r3.u64 = set;
  ctx.r5.u64 = name;
  ctx.f1.f64 = LoadF32(base, kSaZero);
  CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
  SaStepAnim(ctx, base, set, name, 0, LoadF32(base, kSaZero));
}

// WSChangeEquip_Update(screen, f1 dt): the phase (+0x44, taken from +0x48):
//   1 the slots (list +0x10): the arrow glides first (+0x19CD8); moving shows the slot's item
//     (+0x19C38 slot, +0x19C74 item, +0x19D68 name); the ability/skill panels slide (+0x19FD0,
//     +0x19D04 shown); B closes them or returns to WSArrange; A opens the slot's item list (phase
//     2); X takes the slot's item off; L/R the previous/next member (SwitchCharacter); Y shows the
//     ability/skill panels;
//   2 the item list (+0x20): the arrow glides first; moving previews the item (+0x19C78);
//     B back to the slots; Y the item's ability/skill; A equips it (when it can be chosen,
//     +0x74 of the entry) and builds the list again;
//   4 the ability/skill panels of an item: B or Y back to the list (2); X held shows the
//     ability (+0x19D0C) or skill (+0x19D10) text.
// (The knob node's +0x20 is a node found here, written with the knob's value: not watched.)
void W_WSChangeEquip_Update(std::vector<Range>& w, const PPCContext& c, const u8*) { SaWatchChangeEquip(w, c.r3.u32); }
void Native_WSChangeEquip_Update(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x110);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  const auto set = [&](uint32_t at, uint32_t v) { Store32(base, screen + at, v); };
  const uint32_t input = Load32(base, GM(ctx, base));
  const auto pressed = [&](uint32_t b) { return G(820C70E0, input, b, 0) != 0; };
  const auto held = [&](uint32_t b) { return G(820C7170, input, b, 0) != 0; };
  const auto entry = [&]() { return screen + 0x3C8 + 0x7C * field(0x24); };
  const auto arrow = [&]() { return Load32(base, GM(ctx, base) + 0x10C); };
  const auto clear_colours = [&]() {
    for (uint32_t at = 0x19BA4; at < 0x19C00; at += 4) set(at, 0xFFFFFFFF);
  };
  // The slot of the row under the cursor (+0x14) and its item, for rows 0..8.
  const auto take_slot = [&]() {
    const uint32_t row = field(0x14);
    if (row > 8) return;
    set(0x19C38, row + 1);
    set(0x19C70, field(0x19C44 + 4 * row));
  };
  constexpr uint32_t kGroup3 = 0x82002604, kAbility = 0x820051C0, kSkill = 0x820051A8;
  constexpr uint32_t kCueBack = 0x820020F4;    // "5020007"
  constexpr uint32_t kCueBuzz = 0x82002990;    // "5020004"
  constexpr uint32_t kCueSwitch = 0x82001A9C;  // "5020002"
  const auto step_into = [&](uint32_t at, uint32_t anim_set, uint32_t name, uint32_t back) {
    ctx.r3.u64 = anim_set;
    ctx.r5.u64 = name;
    ctx.r6.u64 = back;
    ctx.f1.f64 = dt;
    set(at, uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1)));
  };
  // The ability/skill panels slide (backwards when shown); at the end the shown flag flips.
  // Returns true while they move.
  const auto slide_panels = [&]() {
    if (field(0x19FD0) == 0) return false;
    const uint32_t back = field(0x19D04) != 0;
    SaStepAnim(ctx, base, field(0x19CD0), kGroup3, back, dt);
    SaStepAnim(ctx, base, field(0x19CD0), kAbility, back, dt);
    step_into(0x19FD0, field(0x19CD4), kSkill, back);
    if (field(0x19FD0) != 0) return true;
    set(0x19D04, field(0x19D04) == 0);
    return false;
  };
  const auto arrow_y = [&](uint32_t step_at, int32_t row, uint32_t top_at) {
    return SaFma(LoadF32(base, screen + step_at), double(float(double(row))), LoadF32(base, screen + top_at));
  };
  const auto list_arrow_x = [&]() { return Fsubs(LoadF32(base, screen + 0x19CE4), 20.0); };

  if (field(0x44) != field(0x48)) set(0x44, field(0x48));
  switch (S32(field(0x44))) {
    case 4: {
      set(0x19C78, Load32(base, entry() + 0x8));
      take_slot();
      if (S32(field(0x19C78)) >= 0) {
        clear_colours();
        set(0x19D68, Load32(base, entry() + 0x18));
        G(82138250, screen);
        G(82137AA8, screen);
      }
      if (field(0x19FD0) != 0) {
        const uint32_t back = field(0x19D04) != 0;
        const uint32_t row = field(0x14);
        if (row < 3) {
          SaStepAnim(ctx, base, field(0x19CD0), kGroup3, back, dt);
          step_into(0x19FD0, field(0x19CD0), kAbility, back);
        } else if (row < 6) {
          step_into(0x19FD0, field(0x19CD0), kAbility, back);
        } else if (row < 9) {
          step_into(0x19FD0, field(0x19CD4), kSkill, back);
        }
        if (field(0x19FD0) == 0) set(0x19D04, field(0x19D04) == 0);
      }
      if (pressed(4) || pressed(kButtonB)) {
        set(0x48, 2);
        set(0x19FD0, 0);
        for (uint32_t at : {0x19D0Cu, 0x19D10u, 0x19CFCu, 0x19D00u}) set(at, 0);
        return;
      }
      if (held(5)) {
        if (field(0x14) > 2 || Load32(base, entry() + 0x8) == 0) return;
        if (field(0x19CFC) != 0)
          set(0x19D0C, 1);
        else if (field(0x19D00) != 0)
          set(0x19D10, 1);
        return;
      }
      if (held(5) || field(0x14) > 2) return;
      set(0x19D0C, 0);
      set(0x19D10, 0);
      return;
    }

    case 2: {
      if (field(0x19CD8) != 0) set(0x19CD8, SaArrowGlide(ctx, base, dt));
      int32_t moved = 0x7FFFFFFF;
      set(0x19CFC, 0);
      set(0x19D00, 0);
      if (field(0x19CD8) == 0) {
        ctx.r3.u64 = screen + 0x20;
        ctx.f1.f64 = dt;
        moved = S32(uint32_t(CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1)));
      }
      G(8212F5D0, screen + 0x20);
      const double knob = SaFma(ctx.f1.f64, LoadF32(base, screen + 0x19DBC), LoadF32(base, screen + 0x19DA8));
      StoreF32(base, screen + 0x19DB4, float(knob));
      StoreF32(base, FindChild(ctx, base, field(0x19CB4), kSaScrollKnob) + 0x20, float(knob));
      const uint32_t cursor_entry = entry();
      set(0x19C78, Load32(base, cursor_entry + 0x8));
      take_slot();
      if (moved != 0x7FFFFFFF) {
        set(0x19D68, Load32(base, cursor_entry + 0x18));
        G(82138250, screen);
        SaArrowRestart(ctx, base, arrow());
        const int32_t row = S32(field(0x38));
        const double x = field(0x24) == 0 ? list_arrow_x() : double(LoadF32(base, screen + 0x19CE4));
        SaArrowAt(ctx, base, arrow(), x, arrow_y(0x19CF0, row, 0x19CE8));
      }
      if (S32(field(0x19C78)) >= 0) G(82137AA8, screen);
      ctx.r3.u64 = arrow();
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      if (slide_panels()) return;
      if (pressed(kButtonB)) {
        PlayCue(ctx, base, kCueBack);
        if (field(0x24) != 0 && field(0x19D04) != 0) {
          set(0x19FD0, 1);
          return;
        }
        if (field(0x24) == 0) set(0x19D04, 0);
        set(0x48, 1);
        G(8213BE00, screen, field(0x19C6C));
        set(0x19CD8, 1);
        for (uint32_t at : {0x19BA4u, 0x19BA8u, 0x19BB0u, 0x19BB4u, 0x19BACu}) set(at, 0xFFFFFFFF);
        SaArrowGlideTo(ctx, base, LoadF32(base, screen + 0x19CDC), arrow_y(0x19CEC, S32(field(0x14)), 0x19CE0));
        return;
      }
      if (pressed(4)) {
        if (Load32(base, entry() + 0x8) == 0) {
          set(0x19CFC, 0);
          set(0x19D0C, 0);
          set(0x19D10, 0);
          set(0x19D00, 0);
          return;
        }
        PlayCue(ctx, base, kCueBack);
        set(0x19D68, Load32(base, entry() + 0x18));
        G(82138250, screen);
        const uint32_t row = field(0x14);
        if (row >= 3 && row <= 5)
          set(0x19D0C, 1);
        else if (row >= 6 && row <= 8)
          set(0x19D10, 1);
        const uint32_t shown = field(0x19D04);
        set(0x19FD0, 1);
        if (shown != 0) return;
        SaPlayFromStart(ctx, base, field(0x19CD0), 1, kGroup3);
        SaPlayFromStart(ctx, base, field(0x19CD0), 2, kAbility);
        SaPlayFromStart(ctx, base, field(0x19CD4), 1, kSkill);
        return;
      }
      if (!pressed(kButtonA)) return;
      if (S32(Load32(base, entry() + 0x74)) != 1) {
        PlayCue(ctx, base, kCueBuzz);
        return;
      }
      PlayCue(ctx, base, kCueOk);
      const uint32_t status = uint32_t(G(820C9028, SaGame(ctx, base), field(0x19C6C)));
      const uint32_t cursor = field(0x24), top = field(0x34);
      const uint32_t row = field(0x14);
      const uint32_t item = cursor == 0 ? 0 : Load32(base, entry() + 0x8);
      if (row <= 8) {
        G(820D1920, status, row + 1, item);
        if (cursor != 0 && row >= 6) G(820D27D0, status);
        set(0x19C38, row + 1);
      }
      G(8213D0D0, screen);
      set(0x19C70, item);
      if (row > 8) return;
      G(82138668, screen, SaSlotKind(S32(row)), item, cursor, top, field(0x19C7C + 4 * row));
      return;
    }

    case 1: {
      if (field(0x19CD8) != 0) {
        set(0x19CD8, SaArrowGlide(ctx, base, dt));
        if (field(0x19CD8) != 0) return;
      }
      ctx.r3.u64 = screen + 0x10;
      ctx.f1.f64 = dt;
      const uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1));
      bool has_item = false;
      if (const uint32_t row = field(0x14); row <= 8 && field(0x19C44 + 4 * row) != 0) {
        set(0x19C38, row + 1);
        set(0x19C74, field(0x19C44 + 4 * row));
        set(0x19D68, field(0x19D40 + 4 * row));
        has_item = true;
      }
      if (moved != 0) {
        if (has_item) G(82138250, screen);
        SaArrowRestart(ctx, base, arrow());
        SaArrowAt(ctx, base, arrow(), LoadF32(base, screen + 0x19CDC), arrow_y(0x19CEC, S32(field(0x14)), 0x19CE0));
      }
      ctx.r3.u64 = arrow();
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      if (slide_panels()) return;
      if (pressed(kButtonB)) {
        if (field(0x19D04) != 0)
          set(0x19FD0, 1);
        else
          G(82136528, Load32(base, kSaWSArrange), 2);
        return;
      }
      if (pressed(kButtonA)) {
        PlayCue(ctx, base, kCueBack);
        set(0x19D04, 0);
        clear_colours();
        const uint32_t row = field(0x14);
        if (row <= 8) G(82138668, screen, SaSlotKind(S32(row)), field(0x19C44 + 4 * row), 0, 0, field(0x19C7C + 4 * row));
        set(0x19CD8, 1);
        SaArrowGlideTo(ctx, base, list_arrow_x(), arrow_y(0x19CF0, S32(field(0x38)), 0x19CE8));
        set(0x48, 2);
        return;
      }
      if (pressed(5)) {
        const uint32_t status = uint32_t(G(820C9028, SaGame(ctx, base), field(0x19C6C)));
        const uint32_t row = field(0x14);
        if (row > 8 || field(0x19C44 + 4 * row) == 0) return;
        G(820D1920, status, row + 1, 0);
        set(0x19C38, row + 1);
        PlayCue(ctx, base, kCueCancel);
        G(8213D0D0, screen);
        set(0x19C70, 0);
        G(82138668, screen, SaSlotKind(S32(row)), 0, 0, 0, field(0x19C7C + 4 * row));
        return;
      }
      const bool prev = pressed(8);
      if (prev || pressed(9)) {
        const uint32_t row = field(0x14);
        const uint32_t key = prev ? uint32_t(G(821372F0, Load32(base, kSaWSArrange)))
                                  : uint32_t(G(82137270, Load32(base, kSaWSArrange)));
        if (field(0x19C6C) != key) {
          PlayCue(ctx, base, kCueSwitch);
          G(8213CE58, screen, key);
          set(0x44, 1);
        } else {
          PlayCue(ctx, base, kCueBuzz);
        }
        G(8212F320, screen + 0x10, 9, row);
        SaArrowAt(ctx, base, arrow(), LoadF32(base, screen + 0x19CDC), arrow_y(0x19CEC, S32(row), 0x19CE0));
        return;
      }
      if (!pressed(4)) return;
      if (!has_item) {
        PlayCue(ctx, base, kCueBuzz);
        return;
      }
      const uint32_t shown = field(0x19D04);
      set(0x19FD0, 1);
      if (shown == 0) {
        G(82138250, screen);
        SaPlayFromStart(ctx, base, field(0x19CD0), 3, kGroup3);
        SaPlayFromStart(ctx, base, field(0x19CD0), 4, kAbility);
        SaPlayFromStart(ctx, base, field(0x19CD4), 2, kSkill);
      }
      PlayCue(ctx, base, kCueBack);
      return;
    }
    default:
      return;
  }
}

// WSChangeEquip_DrawItemDetail(screen, worn): the detail panel (layer +0x19CBC) of the item in the
// slot +0x14 (`worn`) or under the list's cursor. A weapon or shield shows its figures: slot icon,
// ATK, DEF and the other values (0 as "--"), the six elements' resistances. An item with an
// ability (+0x19CFC) or a skill (+0x19D00) then shows its text, armour and accessories with their
// cost first. The colour of each part is that of its layer in the animation sets +0x19CD0 and
// +0x19CD4, so it fades with it.
void W_WSChangeEquip_DrawItemDetail(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x19AA8, 4});  // the cost
}
void Native_WSChangeEquip_DrawItemDetail(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const bool worn = ctx.r4.u32 != 0;
  Frame frame(ctx, base, 0x720);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  constexpr uint32_t kPanel = 0x19CBC, kSkillPanel = 0x19CC0, kSet = 0x19CD0, kSkillSet = 0x19CD4;
  constexpr uint32_t kCost = 0x19AA8, kCostLabel = 0x19D6C, kHasFigures = 0x19D08;
  constexpr uint32_t kNumber = 0x82001838;  // L"%d"
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const auto panel = [&](uint32_t name) { return FindChild(ctx, base, field(kPanel), name); };
  const auto x_of = [&](uint32_t node) { return double(LoadF32(base, node + 0x1C)); };
  const auto y_of = [&](uint32_t node) { return double(LoadF32(base, node + 0x20)); };
  const auto constant = [&](uint32_t at) { return double(LoadF32(base, at)); };
  const auto colour_of = [&](uint32_t set, uint32_t layer) {
    return Load32(base, uint32_t(G(821F66C8, field(set), layer)) + 0x30);
  };
  const uint32_t figures_group = panel(0x82002604);  // "Group3"
  const uint32_t ability_group = panel(0x82002A50);  // "Group4"
  const uint32_t skill_group = panel(0x82002808);    // "Group5"

  // Every figure starts as "--".
  const uint32_t dashes = Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27CF);
  const auto clear = [&](uint32_t at) { CallPure(ctx, base, 0x8220B288, sub_8220B288, frame.At(at), dashes); };
  static constexpr uint32_t kSingles[10] = {0x70, 0xB0, 0xF0, 0xC0, 0xE0, 0xD0, 0x90, 0xA0, 0x100, 0x110};
  for (uint32_t i = 0; i < 6; ++i) clear(0x120 + 0x10 * i);
  for (uint32_t i = 0; i < 6; ++i) clear(0x180 + 0x10 * i);
  for (const uint32_t at : kSingles) clear(at);

  const double price_x = x_of(panel(0x8200230C)), price_y = y_of(panel(0x8200230C));  // "0_DUMMY6"
  const double left_x = x_of(panel(0x82002300)), top_y = y_of(panel(0x82002300));     // "0_DUMMY61"
  const double width = LoadF32(base, panel(0x82002300) + 0x44);
  const double left_end = Fadds(width, left_x);
  const double right_x = x_of(panel(0x820050F4));  // "0_DUMMY612"
  const double right_end = Fadds(right_x, width);
  const double icon_x = x_of(panel(0x820050E4)), icon_y = y_of(panel(0x820050E4));  // "0_icon_sword1"
  const double ability_x = x_of(panel(0x820029D4)), ability_y = y_of(panel(0x820029D4));  // "0_DUMMY8"

  // Slot 0 is the weapon, 1 and 2 the shields: only these have figures.
  uint32_t colour = Load32(base, frame.At(0x80));  // the original draws with an unset one, but then nothing
  uint32_t slot = 0;
  bool shown = false, figures = false, with_cost = true;
  const auto open_figures = [&] {
    G(821FE0D8, figures_group);
    ctx.r5.u64 = slot == 0 ? 1 : 2;
    ctx.r6.u64 = 0;
    ctx.r7.u64 = 0;
    ctx.r8.u64 = colour;
    ctx.r9.u64 = 0;
    ctx.f1.f64 = icon_x;
    ctx.f2.f64 = icon_y;
    CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
    figures = true;
  };
  if (worn) {
    colour = colour_of(kSet, 3);
    slot = field(0x14);
    if (slot <= 2) with_cost = false;
    if (slot <= 8 && field(0x19C44 + 4 * slot) != 0) {
      if (slot <= 2) open_figures();
      shown = true;
    }
  } else if (field(kHasFigures) != 0) {
    colour = colour_of(kSet, 1);
    slot = field(0x14);
    shown = true;
    if (slot <= 2) {
      with_cost = false;
      open_figures();
    }
  }

  const auto text = [&](uint32_t t, uint32_t align, double x, double y) {
    SaText(ctx, base, drawer, t, align, x, y, constant(0x82000CEC), constant(0x82000CEC), constant(0x82001834),
           constant(0x82001834), colour);
  };
  if (field(kHasFigures) != 0 && shown && figures) {
    const auto format = [&](uint32_t at, uint32_t value_at) {
      if (const uint32_t v = field(value_at); v != 0) G(820C8758, frame.At(at), kNumber, v);
    };
    for (uint32_t i = 0; i < 6; ++i) format(0x120 + 0x10 * i, 0x19AD0 + 4 * i);
    for (uint32_t i = 0; i < 6; ++i) format(0x180 + 0x10 * i, 0x19AE8 + 4 * i);
    for (uint32_t i = 0; i < 10; ++i) format(kSingles[i], kCost + 4 * i);

    text(field(0x19D68), 0, price_x, price_y);
    // Rows of label and value, left and right; the row's offset from the top.
    static constexpr struct {
      uint32_t offset, left_label, left, right_label, right;
    } kRows[8] = {
        {0, kCostLabel, 0x70, 0x19D70, 0xC0},        {0x82002768, 0x19D20, 0xB0, 0x19D24, 0xF0},
        {0x820050E0, 0x19D74, 0x120, 0x19D8C, 0xE0}, {0x820050DC, 0x19D78, 0x130, 0x19D90, 0x90},
        {0x820050D8, 0x19D7C, 0x140, 0x19D94, 0xD0}, {0x820050D4, 0x19D80, 0x150, 0x19D98, 0xA0},
        {0x820050D0, 0x19D84, 0x160, 0, 0},          {0x820050CC, 0x19D88, 0x170, 0, 0},
    };
    for (const auto& row : kRows) {
      const double y = row.offset != 0 ? Fadds(top_y, constant(row.offset)) : top_y;
      text(field(row.left_label), 0, left_x, y);
      text(frame.At(row.left), 2, left_end, y);
      if (row.right_label == 0) continue;
      text(field(row.right_label), 0, right_x, y);
      text(frame.At(row.right), 2, right_end, y);
    }
    // The resistances: element icon (kind 1) and value, two to a row.
    const uint32_t binding = frame.At(0x1E0);
    G(821FDF08, binding);
    static constexpr struct {
      uint32_t element, text;
      bool right;
      uint32_t icon_offset, text_offset;
    } kResist[6] = {
        {2, 0x1A0, false, 0x820050C8, 0x820050C4}, {0, 0x180, true, 0x820050C8, 0x820050C4},
        {1, 0x190, false, 0x82001998, 0x820050C0}, {3, 0x1B0, true, 0x82001998, 0x820050C0},
        {4, 0x1C0, false, 0x820050BC, 0x820050B8}, {5, 0x1D0, true, 0x820050BC, 0x820050B8},
    };
    for (const auto& r : kResist) {
      const uint32_t image =
          uint32_t(G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 1, r.element, binding, 0));
      ctx.r5.u64 = image;
      ctx.r6.u64 = colour;
      ctx.r7.u64 = 0;
      ctx.f1.f64 = r.right ? right_x : left_x;
      ctx.f2.f64 = Fadds(top_y, constant(r.icon_offset));
      ctx.f3.f64 = ctx.f4.f64 = constant(0x82000CE0);  // -1
      CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
      text(frame.At(r.text), 2, r.right ? right_end : left_end, Fadds(top_y, constant(r.text_offset)));
    }
    G(821FDB18, binding);
  }

  // The ability or skill. `ready`: there is an item to show.
  const auto ready = [&] { return worn ? shown : field(0x7C * field(0x24) + 0x3D0) != 0; };
  const auto store_cost = [&] {
    const uint32_t cost = worn ? field((field(0x14) + 0x671F) * 4) : field(0x7C * field(0x24) + 0x414);
    Store32(base, screen + kCost, cost);
    G(820C8758, frame.At(0x70), kNumber, cost);
  };
  if (field(0x19CFC) != 0 && ready()) {
    colour = colour_of(kSet, worn ? 4 : 2);
    if (with_cost) {
      store_cost();
      const auto node = [&](uint32_t name) { return FindChild(ctx, base, skill_group, name); };
      const double label_x = x_of(node(0x820023F8)), label_y = y_of(node(0x820023F8));  // "0_DUMMY2"
      const double cost_x = x_of(node(0x8200263C)), cost_y = y_of(node(0x8200263C));    // "0_DUMMY21"
      G(821FE0D8, skill_group);
      text(field(kCostLabel), 0, label_x, label_y);
      text(frame.At(0x70), 0, cost_x, cost_y);
    }
    G(821FE0D8, ability_group);
    ctx.r5.u64 = field(0x19D14);
    ctx.r6.u64 = 0;
    ctx.r7.u64 = colour;
    ctx.r8.u64 = 1;
    ctx.f1.f64 = ability_x;
    ctx.f2.f64 = ability_y;
    CallSet(ctx, base, 0x820E4648, sub_820E4648, kR5 | kR6 | kR7 | kR8, kF1 | kF2);
  } else if (field(0x19D00) != 0 && ready()) {
    colour = colour_of(kSkillSet, worn ? 2 : 1);
    if (with_cost) {
      store_cost();
      const auto node = [&](uint32_t name) { return FindChild(ctx, base, field(kSkillPanel), name); };
      const double label_x = x_of(node(0x82002A34)), label_y = y_of(node(0x82002A34));  // "0_DUMMY7"
      const double cost_x = x_of(node(0x82002A28)), cost_y = y_of(node(0x82002A28));    // "0_DUMMY71"
      G(821FE0D8, node(0x82002808));  // "Group5"
      text(field(kCostLabel), 0, label_x, label_y);
      text(frame.At(0x70), 0, cost_x, cost_y);
    }
    G(820EEAF0, screen + 0x4C, colour);
  }
}
