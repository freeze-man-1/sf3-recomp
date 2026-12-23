// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// The world map screens, part 5: 82150000..82159168. The Smithy's drawing and setup (WSForge),
// the world map itself (WSMainMap), the HQ menu (WSMenu), the Captain's Room mission list
// (WSMission) and the world map flow's constructor and start (WSWorldMapFlow).
//
// Each screen is a state node with one instance in a global (825E2160 WSForge, 825E2164 WSMainMap,
// 825E2168 WSMenu, 825E216C WSMission, 825E2194 WSWorldMapFlow); nodes with children keep them in
// a vector at +0x18 (data +0x20, count +0x24, capacity +0x28) and run the current one at +0x10.

}  // namespace

#include <array>

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820C70E0)  // Input_IsPressed(input, button, 0)
SF3_GUEST(sub_820FC558)  // (vector, capacity): reserves a pointer vector
SF3_GUEST(sub_8212F5D0)  // ScrollList_ScrollFraction(list): f1 = first visible row / hidden rows
SF3_GUEST(sub_8212F618)  // ScrollList_HandleInput(list, f1 dt)
SF3_GUEST(sub_8212F4A0)  // ScrollList_Init(list, count, current, visible rows, top)
SF3_GUEST(sub_82131528)  // (mission manager, index): the mission
SF3_GUEST(sub_82135D10)  // WS2DMap_Create
SF3_GUEST(sub_82137410)  // (a world map screen's Create)
SF3_GUEST(sub_82140130)  // (a world map screen's Create)
SF3_GUEST(sub_82141BB0)  // WSCountryStatus_Create
SF3_GUEST(sub_821464B8)  // WSEquipList_Create
SF3_GUEST(sub_8214FAC8)  // WSForge_Create
SF3_GUEST(sub_821548E8)  // WSMainMap_ReturnToMap(map)
SF3_GUEST(sub_821553F0)  // WSMenu_Open(menu)
SF3_GUEST(sub_82155380)  // WSMainMap_Create
SF3_GUEST(sub_82155910)  // WSMenu_ReturnToPhase(menu, phase)
SF3_GUEST(sub_821571F0)  // WSMenu_Create
SF3_GUEST(sub_821581D0)  // WSMission_Create
SF3_GUEST(sub_82158450)  // WSPerformance1_Create
SF3_GUEST(sub_82158528)  // WSPerformance2_Create
SF3_GUEST(sub_82158668)  // WSPerformance3_Create
SF3_GUEST(sub_82158E28)  // WSRoundOpen_Create
SF3_GUEST(sub_82162AC0)  // MissionDetail_Init(detail, 1, mission)
SF3_GUEST(sub_82163B28)  // (a world map screen's Create)
SF3_GUEST(sub_82168A88)  // (a world map screen's Create)
SF3_GUEST(sub_821752C0)  // StateNode_JumpTo(node, child)
SF3_GUEST(sub_821752D0)  // StateMachine_Update(node, f1 dt)
SF3_GUEST(sub_82175328)  // StateNode_DestroyChildren (the child-list base's destructor)
SF3_GUEST(sub_821753A0)  // StateNode_AddChild(node, child)
SF3_GUEST(sub_821753D8)  // StateNode_Constructor (the child-list base)
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_8212F340)  // ListCursor_UpdateVertical(cursor, f1 dt)
SF3_GUEST(sub_82134E00)  // WorldSceneManager_ShowSelectionEffects(scene, on)
SF3_GUEST(sub_82135468)  // WorldSceneManager_FocusNation(scene, army, 0)
SF3_GUEST(sub_82135E38)  // WS2DMap_Open(map2d, location)
SF3_GUEST(sub_82140C48)  // WSCountryStatus_Open(status, army)
SF3_GUEST(sub_821575B8)  // WSMission_Open(list, location, from)
SF3_GUEST(sub_820DD580)  // UITransition_Start(transition, type)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, kind, id, binding, 0)
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetAnimFrame(arrow, f1 frame)
SF3_GUEST(sub_821752A0)  // StateNode_ExitChild(node)
SF3_GUEST(sub_821FE270)  // UINode_SetTexture(node, binding)
SF3_GUEST(sub_82201DF8)  // UINode_SetTime(node, f1 dt): 0 once its animation has ended (slide out)
SF3_GUEST(sub_82201E18)  // (node, f1 dt): 0 once its animation has ended (slide in)
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C8B18)  // (database): the in-game date, months counted from 1
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id): a wide string
SF3_GUEST(sub_82157428)  // WSMission_CollectMissions(list)
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scene, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821FDE20)  // UITexture_Set(binding, texture)
SF3_GUEST(sub_822020F0)  // (layer, file name): sets the layer's background picture
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_820CAD88)  // Progress_ArmyFlag(progress, army - 1): nonzero once the army is gone
SF3_GUEST(sub_8212F320)  // ListCursor_Init(cursor, count, current)
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_820C8C00)  // Game_PlayTime(database)
SF3_GUEST(sub_820C8C28)  // (database): the current area
SF3_GUEST(sub_820C8C90)  // (database): the current place
SF3_GUEST(sub_820C8F70)  // (database): the number of roster entries
SF3_GUEST(sub_820C8FE0)  // (database, index): the roster entry
SF3_GUEST(sub_820C9848)  // PlaceName(text table, area, place): a wide string
SF3_GUEST(sub_821F66C8)  // (animation list, id): the animation with that id
SF3_GUEST(sub_820C9700)  // (text table, army): the army's name
SF3_GUEST(sub_820DE2B0)  // HelpBar_Draw(bar, entries {button, text}, count)
SF3_GUEST(sub_82179048)  // (drawer, x, y, w, h, colour, colour): a filled bar, the cursor row
SF3_GUEST(sub_821788B8)  // Font_DrawText(drawer, r6 text, r7 align, r8 colour, f1-f8 x, y, scale, size, ...)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(layer): draws the layer
SF3_GUEST(sub_820D3908)  // (stage objects, client, mission): the reward
SF3_GUEST(sub_8220B540)  // ceil
SF3_GUEST(sub_820C8CF8)  // Game_Money(database)
SF3_GUEST(sub_820D76E8)  // MsgBox_SetSelected(box, row)
SF3_GUEST(sub_820D8D38)  // MsgBoxManager_OpenV(manager, rows, texts, callback, owner, question)
SF3_GUEST(sub_82136F48)  // WSArrange_Open(arrange, 0, mode)
SF3_GUEST(sub_82140558)  // WSCharTalk_Open(talk)
SF3_GUEST(sub_821465C0)  // WSEquipList_Open(list, 0)
SF3_GUEST(sub_82153220)  // WSForge_Open(forge, -1, -1, -1, -1)
SF3_GUEST(sub_82154480)  // WSMainMap_Open(map)
SF3_GUEST(sub_82160168)  // ArrowSystem_CopyVec2_0x14_to_0x24(arrow)
SF3_GUEST(sub_82160180)  // ArrowSystem_SetMoveSpeed(arrow, f1)
SF3_GUEST(sub_82160190)  // ArrowSystem_MoveTo(arrow, f1 x, f2 y, f3 speed)
SF3_GUEST(sub_82160208)  // ArrowSystem_UpdateMove(arrow, f1 dt, 0): nonzero while moving
SF3_GUEST(sub_821602C8)  // ArrowSystem_AnimateIdle(arrow, f1 dt)
SF3_GUEST(sub_82163BB8)  // OptionMenu_Init(menu, 1)
SF3_GUEST(sub_82163C50)  // OptionMenu_BuildLayout(menu)
SF3_GUEST(sub_821682B8)  // SLCheckDevice_Start(check, 0, load)
SF3_GUEST(sub_821F6FF8)  // UIAnimList_SetTime(list, r5 name, f1 time)
SF3_GUEST(sub_821F7150)  // UIAnimList_Step(list, r5 name, r6 backwards, f1 dt): nonzero while playing
SF3_GUEST(sub_821F7720)  // UIAnimList_Select(list, id, name)
SF3_GUEST(sub_820EB138)  // ArrowSystem_Draw(arrow)
SF3_GUEST(sub_82202190)  // UILayer_DrawBackground(layer): its picture (+0x26C), if any
SF3_GUEST(sub_820CA5A8)  // (inventory, id): the item's "new" flag
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(r5 sprite, r6 colour, r7 align, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(f1 x, f2 y, r5 icon, r6 mark, r7 level, r8 colour, r9 0)
SF3_GUEST(sub_8214B388)  // WSForge_DrawList(forge)
SF3_GUEST(sub_8214D620)  // WSForge_DrawStatPanel(forge)
SF3_GUEST(sub_8214E7D0)  // WSForge_DrawMaterialPanel(forge)
SF3_GUEST(sub_8214ED80)  // WSForge_DrawCharacterPanel(forge)
SF3_GUEST(sub_8214F828)  // WSForge_DrawButtonGuide(forge)
SF3_GUEST(sub_821F59E0)  // UILayer_Show(scene, layer, sub-layer): draws it
SF3_GUEST(sub_821F5A70)  // UIScene_FindNode(scene, layer, sub-layer, name)
SF3_GUEST(sub_820EEBB0)  // SkillText_Bind(text block, node)
SF3_GUEST(sub_820EEEA0)  // SkillText_Reset(text block)
SF3_GUEST(sub_82148CC0)  // WSForge_LoadCharIcons(forge)
SF3_GUEST(sub_82149C28)  // WSForge_BuildSellList(forge)
SF3_GUEST(sub_8214FBD8)  // WSForge_ResetLists(forge)
SF3_GUEST(sub_82201080)  // (layer data, name): the texture of that name
SF3_GUEST(sub_822020E0)  // (layer, name): its data of that name
SF3_GUEST(sub_8220A620)  // srand
SF3_GUEST(sub_8220A650)  // rand
#undef SF3_GUEST

namespace {

// The globals that hold the screens.
constexpr uint32_t kSeWorldMapStage = 0x825E2128;  // +4 return flag, +8 "the map is on screen"
constexpr uint32_t kSeMissions = 0x825E2120;       // the mission manager
constexpr uint32_t kSeWS2DMap = 0x825E2130;
constexpr uint32_t kSeWSCountryStatus = 0x825E2150;
constexpr uint32_t kSeWSMainMap = 0x825E2164;
constexpr uint32_t kSeWSMenu = 0x825E2168;
constexpr uint32_t kSeWSMission = 0x825E216C;
constexpr uint32_t kSeWSPerformance1 = 0x825E2174;
constexpr uint32_t kSeMissionDetail = 0x825E2204;
constexpr uint32_t kSeWorldScene = 0x825E212C;  // the world scene manager (the 3D map)
constexpr uint32_t kSeTransition = 0x825E1FB8;  // the screen transition (wipe)
constexpr uint32_t kSeHelpBar = 0x825E1FBC;     // the button-help bar
constexpr uint32_t kSeCueOk = 0x820020F4;       // "5020007"
constexpr uint32_t kSeCueBuzzer = 0x82002990;   // "5020004"
constexpr uint32_t kSeFloat0 = 0x82000CDC;      // 0.0f

// A virtual call with the frame time in f1 (Update, slot 0x10, and the like).
void SeVirtualDt(PPCContext& ctx, u8* base, uint32_t object, uint32_t offset, double dt) {
  const uint32_t target = Load32(base, Load32(base, object) + offset);
  ctx.ctr.u64 = target;
  ctx.r3.u64 = object;
  ctx.f1.f64 = dt;
  CallSet(ctx, base, target, rex::ppc::ResolveFunction(target), kR3, kF1);
}
// A call of (r3, f1 dt).
uint64_t SeCallDt(PPCContext& ctx, u8* base, uint32_t address, GuestFn fn, uint32_t r3, double dt) {
  ctx.r3.u64 = r3;
  ctx.f1.f64 = dt;
  return CallSet(ctx, base, address, fn, kR3, kF1);
}

// The nodes with children: the base constructor, the node's own table, then each child made by its
// Create (results kept on the stack from +0x50 as the original does), the child vector reserved for
// all of them, its count cleared and each added in order. Returns the node (r3).
template <size_t N>
void SeConstructWithChildren(PPCContext& ctx, u8* base, uint32_t vtable, const std::array<uint32_t, N>& creates,
                             const std::array<GuestFn, N>& fns) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  G(821753D8, node);
  Store32(base, node, vtable);
  for (size_t i = 0; i < N; ++i)
    Store32(base, frame.At(0x50 + 4 * uint32_t(i)), uint32_t(CallG(ctx, base, creates[i], fns[i])));
  G(820FC558, node + 0x18, uint32_t(N));
  Store32(base, node + 0x24, 0);
  for (size_t i = 0; i < N; ++i) G(821753A0, node, Load32(base, frame.At(0x50 + 4 * uint32_t(i))));
  Ret(ctx, node);
}
// What those constructors write themselves: the table pointer and the child count.
void W_SeChildNode(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32, 4});
  w.push_back({c.r3.u32 + 0x24, 4});
}

// ================================================================================================
// WSWorldMapFlow, the root of the world map ([825E2194], 0x2C bytes)
// ================================================================================================

// WSWorldMapFlow_Constructor(flow): table 82005938 and five children: the three event nodes
// WSPerformance1..3, the round opening (WSRoundOpen) and the HQ menu (WSMenu).
void Native_WSWorldMapFlow_Constructor(PPCContext& ctx, u8* base) {
  SeConstructWithChildren<5>(ctx, base, 0x82005938, {0x82158450, 0x82158528, 0x82158668, 0x82158E28, 0x821571F0},
                             {sub_82158450, sub_82158528, sub_82158668, sub_82158E28, sub_821571F0});
}

// WSWorldMapFlow_Start(flow): when the world map starts. If one of the two resume flags of the
// database object ([GlobalManager+C0] +0x379C, +0x37A0; WSMenu_Enter clears them) is set, the HQ
// menu is opened and made the flow's child at once; otherwise the flow starts with WSPerformance1
// (the round opening, the turn's event, then the menu).
void Native_WSWorldMapFlow_Start(PPCContext& ctx, u8* base) {
  const uint32_t flow = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  bool resume = Load32(base, Load32(base, GM(ctx, base) + 0xC0) + 0x379C) != 0;
  if (!resume) resume = Load32(base, Load32(base, GM(ctx, base) + 0xC0) + 0x37A0) != 0;
  uint32_t child;
  if (resume) {
    G(821553F0, Load32(base, kSeWSMenu));
    child = Load32(base, kSeWSMenu);
  } else {
    child = Load32(base, kSeWSPerformance1);
  }
  G(821752C0, flow, child);
}

// ================================================================================================
// WSMenu, the HQ menu ([825E2168], 0x19C bytes)
// ================================================================================================

// WSMenu_Constructor(menu): table 82005758 and eight children: the mission list, the world map, the
// Smithy, three more screens (82137410, 82168A88, 82163B28), 82140130 and the item list.
void Native_WSMenu_Constructor(PPCContext& ctx, u8* base) {
  SeConstructWithChildren<8>(
      ctx, base, 0x82005758,
      {0x821581D0, 0x82155380, 0x8214FAC8, 0x82137410, 0x82168A88, 0x82163B28, 0x82140130, 0x821464B8},
      {sub_821581D0, sub_82155380, sub_8214FAC8, sub_82137410, sub_82168A88, sub_82163B28, sub_82140130,
       sub_821464B8});
}

// ================================================================================================
// WSMainMap, the world map ([825E2164], 0x2F78 bytes): +0x5C eleven location UI bindings of 0x43C
// bytes; +0x2F34 the location cursor (+0x2F38 the selected one); +0x2F44 phase, +0x2F48 the phase
// asked for; +0x2F4C the number of locations, +0x2F50 their army numbers.
// ================================================================================================

constexpr uint32_t kSeMapSlots = 11, kSeMapSlotSize = 0x43C;

// WSMainMap_DestructorBody(map): its table back to 820056A0, the eleven location bindings
// released from the last to the first, then the child-list base.
void Native_WSMainMap_DestructorBody(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  Store32(base, map, 0x820056A0);
  for (uint32_t i = kSeMapSlots; i-- > 0;) G(821FDB18, map + 0x5C + i * kSeMapSlotSize);
  G(82175328, map);
}

// WSMainMap_Constructor(map): the child-list base, table 820056A0, the eleven location bindings,
// then its two children, the country status (WSCountryStatus) and the 2D map (WS2DMap).
void Native_WSMainMap_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  G(821753D8, map);
  Store32(base, map, 0x820056A0);
  for (uint32_t i = 0; i < kSeMapSlots; ++i) G(821FDF08, map + 0x5C + i * kSeMapSlotSize);
  Store32(base, frame.At(0x50), uint32_t(G(82141BB0)));
  Store32(base, frame.At(0x54), uint32_t(G(82135D10)));
  G(820FC558, map + 0x18, 2);
  Store32(base, map + 0x24, 0);
  for (uint32_t i = 0; i < 2; ++i) G(821753A0, map, Load32(base, frame.At(0x50 + 4 * i)));
  Ret(ctx, map);
}

// ================================================================================================
// WSMission, the mission list of a location ([825E216C], 0x3EC bytes): +0x2C the list cursor (+0x30
// the row), +0x50 the missions shown, +0x370 the Mission layer, +0x3BC phase (1 list, 3 the detail
// child), +0x3C0 the phase asked for, +0x3C4 the location, +0x3C8 the number of missions, +0x3CC
// where it was opened from (0 the HQ menu, 1 the map), +0x3D0/+0x3DC/+0x3E4 the scroll bar's base,
// position and range.
// ================================================================================================

// WSMission_CollectMissions(list): keeps the missions of the mission manager whose location
// ([mission+8]+4) is the list's (+0x3C4), and when there are any sets the cursor up for them,
// nine rows on screen.
void Native_WSMission_CollectMissions(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t manager = Load32(base, kSeMissions);
  Store32(base, list + 0x3C8, 0);
  const int32_t total = Load8(base, Load32(base, manager) + 0x94);
  for (int32_t i = 0; i < total; ++i) {
    const uint32_t mission = uint32_t(G(82131528, manager, i));
    if (Load32(base, list + 0x3C4) == Load32(base, Load32(base, mission + 8) + 4)) {
      const uint32_t n = Load32(base, list + 0x3C8);
      Store32(base, list + 0x50 + 4 * n, mission);
      Store32(base, list + 0x3C8, Load32(base, list + 0x3C8) + 1);
    }
  }
  if (const uint32_t n = Load32(base, list + 0x3C8)) G(8212F4A0, list + 0x2C, n, 0, 9, 0);
}
void W_WSMission_CollectMissions(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t list = c.r3.u32;
  const uint32_t total = Load8(base, Load32(base, Load32(base, kSeMissions)) + 0x94);
  w.push_back({list + 0x3C8, 4});
  if (total) w.push_back({list + 0x50, 4 * total});
}

// WSMission_Update(list, f1 dt). Phase 1, the list: the cursor scrolls (ScrollList_HandleInput), the
// scroll bar ("botton_scroll") is put at base + fraction * range; A opens the selected mission's
// detail (MissionDetail_Init, then the detail becomes the child, phase 3) when there is one; B goes
// back where the list came from: the HQ menu (the map is no longer on screen) or the world map.
// Phase 3 runs the detail.
void Native_WSMission_Update(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  const uint32_t gm = GM(ctx, base);
  const uint32_t selected = Load32(base, list + 0x50 + 4 * Load32(base, list + 0x30));
  const uint32_t input = Load32(base, gm);
  if (Load32(base, list + 0x3BC) != Load32(base, list + 0x3C0)) Store32(base, list + 0x3BC, Load32(base, list + 0x3C0));
  const uint32_t phase = Load32(base, list + 0x3BC);
  if (phase == 3) {
    ctx.r3.u64 = list;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821752D0, sub_821752D0, kR3, kF1);
    return;
  }
  if (phase != 1) return;

  const uint32_t cursor = list + 0x2C;
  ctx.r3.u64 = cursor;
  ctx.f1.f64 = dt;
  CallSet(ctx, base, 0x8212F618, sub_8212F618, kR3, kF1);
  G(8212F5D0, cursor);
  const double fraction = ctx.f1.f64;
  const uint32_t layer = Load32(base, list + 0x370);
  const float y = float(std::fma(fraction, double(LoadF32(base, list + 0x3E4)), double(LoadF32(base, list + 0x3D0))));
  StoreF32(base, list + 0x3DC, y);
  const uint32_t bar = FindChild(ctx, base, layer, 0x82004F9C);  // "botton_scroll"
  StoreF32(base, bar + 0x20, y);

  if (G(820C70E0, input, kButtonA, 0) != 0) {
    if (Load32(base, list + 0x3C8) == 0) return;
    G(82162AC0, Load32(base, kSeMissionDetail), 1, selected);
    G(821752C0, list, Load32(base, kSeMissionDetail));
    Store32(base, list + 0x3C0, 3);
  } else if (G(820C70E0, input, kButtonB, 0) != 0) {
    const uint32_t from = Load32(base, list + 0x3CC);
    if (from == 0) {
      Store32(base, Load32(base, kSeWorldMapStage) + 8, 0);
      G(82155910, Load32(base, kSeWSMenu), 1);
    } else if (from == 1) {
      G(821548E8, Load32(base, kSeWSMainMap));
    }
  }
}
// What WSMission_Update writes: its phase fields, the scroll position, the scroll bar node's y and
// the world map stage's "map on screen" flag.
void W_WSMission_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t list = c.r3.u32;
  w.push_back({list + 0x2C, 0x24});  // the scroll list (moved by ScrollList_HandleInput), read for the selection
  w.push_back({list + 0x3BC, 8});
  w.push_back({list + 0x3DC, 4});
  w.push_back({Load32(base, kSeWorldMapStage) + 8, 4});
  // The scroll bar node is found inside (by name); its y is an idempotent store, not watched.
}

// ================================================================================================
// WSMainMap: updating
// ================================================================================================

// Phases of the world map (+0x2F44, asked for at +0x2F48).
enum : uint32_t {
  kSeMapBrowse = 1,     // moving between the locations
  kSeMap2D = 2,         // the 2D map child
  kSeMapMissions = 5,   // the location's mission list (WSMission)
  kSeMapWait = 6,       // waits for A or B, then back to 1
  kSeMapSlideIn = 7,    // the map's panel slides in, then 1
  kSeMapSlideOut = 8,   // the panel slides out, then 2 (the country status child runs)
};

// WSMainMap_Update(map, f1 dt). First the selected location's picture (the binding of its slot) is
// put on the panel's "0_DUMMY6" node. A change of phase ends the old one (the 3D map's selection
// effects off, the child's Exit, or the mission list's Exit) and turns the effects back on for the
// browse phase. Then by phase: browsing moves the cursor and focuses the 3D map on the selected
// army; Y (button 4) opens its country status and slides the panel out; A opens the location's
// missions when it has any (wipe 4, the mission list from the map, cue "accept"), else buzzes;
// X (button 2) opens the 2D map of the location (wipe 4); B goes back to the HQ menu.
void Native_WSMainMap_Update(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x90);
  const uint32_t gm = GM(ctx, base);
  const uint32_t panel = Load32(base, map + 0x2C);
  const uint32_t army = Load32(base, map + 0x2F50 + 4 * Load32(base, map + 0x2F38));
  const uint32_t input = Load32(base, gm);
  const uint32_t picture = FindChild(ctx, base, panel, 0x8200230C);  // "0_DUMMY6"
  G(821FE270, picture, map + 0x5C + Load32(base, map + 0x2F38) * kSeMapSlotSize);

  auto ask = [&](uint32_t phase) { Store32(base, map + 0x2F48, phase); };
  auto pressed = [&](uint32_t button) { return G(820C70E0, input, button, 0) != 0; };
  auto map_off = [&] { Store32(base, Load32(base, kSeWorldMapStage) + 8, 0); };

  if (Load32(base, map + 0x2F44) != Load32(base, map + 0x2F48)) {
    switch (Load32(base, map + 0x2F44)) {
      case kSeMapBrowse: G(82134E00, Load32(base, kSeWorldScene), 0); break;
      case kSeMap2D: G(821752A0, map); break;
      case kSeMapMissions: CallVirtual(ctx, base, Load32(base, kSeWSMission), 0xC); break;  // Exit
      default: break;
    }
    if (Load32(base, map + 0x2F48) == kSeMapBrowse) G(82134E00, Load32(base, kSeWorldScene), 1);
    Store32(base, map + 0x2F44, Load32(base, map + 0x2F48));
  }

  switch (Load32(base, map + 0x2F44)) {
    case kSeMapBrowse:
      SeCallDt(ctx, base, 0x8212F340, sub_8212F340, map + 0x2F34, dt);
      G(82135468, Load32(base, kSeWorldScene), army, 0);
      if (pressed(4)) {
        G(82140C48, Load32(base, kSeWSCountryStatus), army);
        G(821752C0, map, Load32(base, kSeWSCountryStatus));
        ask(kSeMapSlideOut);
      } else if (pressed(kButtonA)) {
        const uint32_t has_missions = Load32(base, Load32(base, GM(ctx, base) + 0xBC) + (army + 0x1E10) * 4);
        if (has_missions != 0) {
          map_off();
          G(820DD580, Load32(base, kSeTransition), 4);
          G(821575B8, Load32(base, kSeWSMission), army, 1);
          G(821752C0, map, Load32(base, kSeWSMission));
          ask(kSeMapMissions);
          PlayCue(ctx, base, kSeCueOk);
        } else {
          PlayCue(ctx, base, kSeCueBuzzer);
        }
      } else if (pressed(2)) {
        map_off();
        G(820DD580, Load32(base, kSeTransition), 4);
        G(82135E38, Load32(base, kSeWS2DMap), Load32(base, map + 0x2F38));
        G(821752C0, map, Load32(base, kSeWS2DMap));
        ask(kSeMap2D);
      } else if (pressed(kButtonB)) {
        map_off();
        G(82155910, Load32(base, kSeWSMenu), 1);
      }
      break;
    case kSeMap2D: SeCallDt(ctx, base, 0x821752D0, sub_821752D0, map, dt); break;
    case kSeMapMissions: SeVirtualDt(ctx, base, Load32(base, kSeWSMission), 0x10, dt); break;
    case kSeMapWait:
      if (pressed(kButtonA) || pressed(kButtonB)) ask(kSeMapBrowse);
      break;
    case kSeMapSlideIn:
      ctx.f1.f64 = dt;
      ctx.r3.u64 = panel;
      if (CallSet(ctx, base, 0x82201E18, sub_82201E18, kR3, kF1) == 0) ask(kSeMapBrowse);
      break;
    case kSeMapSlideOut:
      ctx.f1.f64 = dt;
      ctx.r3.u64 = Load32(base, map + 0x2C);
      if (CallSet(ctx, base, 0x82201DF8, sub_82201DF8, kR3, kF1) == 0) ask(kSeMap2D);
      break;
    default: break;
  }
}
void W_WSMainMap_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x2F34, 0x18});  // the cursor (moved by its update) and the phases
  w.push_back({Load32(base, kSeWorldMapStage) + 8, 4});
}

// ================================================================================================
// WSMenu: going back to a phase
// ================================================================================================

// WSMenu_ReturnToPhase(menu, phase): every screen opened from the HQ menu comes back through this.
// It asks for the phase (+0x40), puts the cursor arrow (+0x118) on the right row (phases 4 and 7
// are the two submenus: their row +0x140 / +0x18C and the submenu's x and row layout; else the main
// menu's row +0x30), redoes the cursor's icon on "0_DUMMY3" of the menu layer (+0x108; the node
// kept at +0x10C) and starts the wipe that fits the screen it comes back from (+0x44: 0 -> 5, 4 -> 1,
// 3 -> 3, else 8), then forgets that screen.
void Native_WSMenu_ReturnToPhase(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32, phase = ctx.r4.u32;
  Frame frame(ctx, base, 0x4C0);
  const uint32_t binding = frame.At(0x60);
  const uint32_t arrow = Load32(base, menu + 0x118);
  Store32(base, menu + 0x40, phase);
  const bool submenu = phase == 4 || phase == 7;
  Store32(base, menu + 0x11C, submenu ? 1 : 0);
  SeCallDt(ctx, base, 0x821602B8, sub_821602B8, arrow, LoadF32(base, kSeFloat0));
  // (row field, x, row step, row base)
  const uint32_t row_field = phase == 4 ? 0x140 : phase == 7 ? 0x18C : 0x30;
  const uint32_t x_field = submenu ? 0x168 : 0x160, step_field = submenu ? 0x15C : 0x170,
                 top_field = submenu ? 0x16C : 0x164;
  const int32_t row = S32(Load32(base, menu + row_field));
  const double x = LoadF32(base, menu + x_field);
  const double y = float(std::fma(double(float(row)), double(LoadF32(base, menu + step_field)),
                                  double(LoadF32(base, menu + top_field))));
  ctx.r3.u64 = Load32(base, menu + 0x118);
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);

  G(821FDF08, binding);
  G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xB, 0xC, binding, 0);
  const uint32_t node = FindChild(ctx, base, Load32(base, menu + 0x108), 0x82003348);  // "0_DUMMY3"
  Store32(base, menu + 0x10C, node);
  G(821FE270, node, binding);
  const uint32_t from = Load32(base, menu + 0x44);
  const uint32_t wipe = from == 0 ? 5 : from == 4 ? 1 : from == 3 ? 3 : 8;
  G(820DD580, Load32(base, kSeTransition), wipe);
  Store32(base, menu + 0x44, 0);
  G(821FDB18, binding);
}
void W_WSMenu_ReturnToPhase(std::vector<Range>& w, const PPCContext& c, const u8*) {
  const uint32_t menu = c.r3.u32;
  for (uint32_t at : {0x40u, 0x44u, 0x10Cu, 0x11Cu}) w.push_back({menu + at, 4});
}

// ================================================================================================
// WSMission: opening the list
// ================================================================================================

// The layer of a screen: child `child` of layer `name` of the UI scene (GlobalManager+E8).
uint32_t SeLayer(PPCContext& ctx, u8* base, uint32_t name, uint32_t child) {
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), name));
  return uint32_t(G(821F64F0, layer, child));
}
constexpr uint32_t kSeName01 = 0x82005028;  // "01"

// WSMission_Open(list, location, from): the Captain's Room list of a location. The date in the
// header: year 1000 + (months - 1) / 12, month (months - 1) % 12 + 1. The "Mission" layer (+0x370)
// gets the location's background ("BG\%d" with the number from the table at 825C07D8) and, for a
// real location, its emblem (icon kind 0xB on "0_DUMMY11", "Group4" shown) and the client's
// portrait ICON\CNAME\NAMEnn on "0_DUMMY1" (the texture kept at +0x3E8); location 12 has
// neither (background 2504400, both hidden). The "new" mark ("new_01", +0x374) is hidden. Then the
// texts: column titles +0x3A8..+0x3B0, labels +0x378/+0x37C/+0x390/+0x3A4, the year (+0x380) and
// month (+0x394) as numbers, the button help +0x3B4/+0x3B8; phase 0 asking for 1, the location's
// missions, and the scroll bar's geometry: top +0x3D0 (the bar's y + 8), bottom +0x3D4, height
// +0x3D8, the thumb's height +0x3E0 and the range +0x3E4 = bottom - top + height - thumb - 9.
void Native_WSMission_Open(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, location = ctx.r4.u32, from = ctx.r5.u32;
  Frame frame(ctx, base, 0xB20);
  const uint32_t name = frame.At(0x50), path = frame.At(0x150);
  const uint32_t portrait = frame.At(0x250), emblem = frame.At(0x690);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const int32_t months = S32(uint32_t(G(820C8B18, texts))) - 1;
  Store32(base, list + 0x3CC, from);
  Store32(base, list + 0x3C4, location);
  const int32_t year = DivW(months, 12) + 1000, month = months - DivW(months, 12) * 12 + 1;

  const uint32_t layer = SeLayer(ctx, base, 0x82005810, kSeName01);  // "Mission"
  Store32(base, list + 0x370, layer);
  auto find = [&](uint32_t child) { return FindChild(ctx, base, Load32(base, list + 0x370), child); };
  auto show = [&](uint32_t child, uint32_t on) { Store32(base, find(child) + 0x25C, on); };
  const uint32_t mark = FindChild(ctx, base, layer, 0x82005644);  // "new_01"
  Store32(base, list + 0x374, mark);
  Store32(base, mark + 0x25C, 0);
  constexpr uint32_t kBgFormat = 0x82004DF0, kBg = 0x8200196C;  // "%s%d", "BG\"
  if (location == 12) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, name, kBgFormat, kBg, 0x2636D0);
    G(822020F0, Load32(base, list + 0x370), name);
    show(0x82002A50, 0);  // "Group4"
    show(0x8200229C, 0);  // "0_DUMMY1"
  } else {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, name, kBgFormat, kBg, Load32(base, 0x825C07D8 + location * 4));
    G(822020F0, Load32(base, list + 0x370), name);
    G(821FDF08, emblem);
    G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xB, location, emblem, 0);
    G(821FE270, find(0x82002290), emblem);  // "0_DUMMY11"
    show(0x82002A50, 1);                    // "Group4"
    G(821FDF08, portrait);
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82004D74, 0x82005244, location);  // "%s%02d", "ICON\CNAME\NAME"
    const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
    Store32(base, list + 0x3E8, texture);
    G(821FDE20, portrait, texture);
    G(821FE270, find(0x8200229C), portrait);  // "0_DUMMY1"
    show(0x8200229C, 1);
    G(821FDB18, portrait);
    G(821FDB18, emblem);
  }

  for (uint32_t i = 0; i < 3; ++i) Store32(base, list + 0x3A8 + 4 * i, Text(ctx, base, texts, 0x274B + i));
  Store32(base, list + 0x378, Text(ctx, base, texts, 0x274E));
  Store32(base, list + 0x37C, Text(ctx, base, texts, 0x27B8));
  G(820C8758, list + 0x380, 0x82001838, year);  // L"%d"
  Store32(base, list + 0x390, Text(ctx, base, texts, 0x27B9));
  G(820C8758, list + 0x394, 0x82001838, month);
  Store32(base, list + 0x3A4, Text(ctx, base, texts, 0x27BA));
  Store32(base, list + 0x3B4, Text(ctx, base, texts, 0x2719));
  Store32(base, list + 0x3B8, Text(ctx, base, texts, 0x2743));
  Store32(base, list + 0x3BC, 0);
  Store32(base, list + 0x3C0, 1);
  G(82157428, list);

  const uint32_t bar = find(0x82004FF0);  // "botton_scrollbar"
  StoreF32(base, list + 0x3D0, float(Fadds(LoadF32(base, bar + 0x20), LoadF32(base, 0x82004FEC))));  // + 8
  StoreF32(base, list + 0x3D4, LoadF32(base, find(0x82004FD8) + 0x20));  // "botton_scrollbar1"
  StoreF32(base, list + 0x3D8, LoadF32(base, find(0x82004FD8) + 0x48));
  const uint32_t thumb = find(0x82004F9C);  // "botton_scroll"
  const double thumb_height = LoadF32(base, thumb + 0x48);
  StoreF32(base, list + 0x3E0, float(thumb_height));
  double range = Fsubs(LoadF32(base, list + 0x3D4), LoadF32(base, list + 0x3D0));
  range = Fadds(range, LoadF32(base, list + 0x3D8));
  range = Fsubs(range, thumb_height);
  range = Fsubs(range, LoadF32(base, 0x82001BBC));  // 9
  StoreF32(base, list + 0x3E4, float(range));
}
// What WSMission_Open writes itself (the year and month strings are swprintf's, the mission list
// CollectMissions'); the nodes it shows or hides are found inside (idempotent stores).
void W_WSMission_Open(std::vector<Range>& w, const PPCContext& c, const u8*) {
  const uint32_t list = c.r3.u32;
  for (uint32_t at : {0x370u, 0x374u, 0x378u, 0x37Cu, 0x390u, 0x3A4u, 0x3A8u, 0x3ACu, 0x3B0u, 0x3B4u, 0x3B8u,
                      0x3BCu, 0x3C0u, 0x3C4u, 0x3CCu, 0x3D0u, 0x3D4u, 0x3D8u, 0x3E0u, 0x3E4u, 0x3E8u})
    w.push_back({list + at, 4});
}

// ================================================================================================
// WSMainMap: opening the map
// ================================================================================================

// WSMainMap_Open(map): the world map as the HQ menu opens it. The locations are the armies 1..10
// still in the game (Progress_ArmyFlag 0): their numbers from +0x2F50, count +0x2F4C, each slot
// with the army's emblem (icon kind 0xB). The cursor starts on the first, phase 0 asking for 1. The
// "World" layer (+0x2C) gets the texts (+0x2EF0.. labels, the date: year = months / 12 + 1000 at
// +0x2EF8 and month (months - 1) % 12 + 1 at +0x2F0C), and each of its ten "new" marks (nodes
// "new", "new1" ... "new111111111", kept at +0x34..) is shown when the location in that row has a
// new mission (state 2 in the table at [GlobalManager+BC] + (0x1E10 + army) * 4). Then the
// layout file MainMap.uia (slot 0x24 of the layer), its animation at time 0, and the animation
// object (+0x770 of the layer) kept at +0x30.
void Native_WSMainMap_Open(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  Frame frame(ctx, base, 0x130);
  // The ten mark names on the stack: char[10][16], "new" followed by 0..9 '1's, zero-padded,
  // written as the original does (some copies and paddings by memcpy / memset).
  const uint32_t names = frame.At(0x50);
  auto zero = [&](uint32_t from, uint32_t to) {
    for (uint32_t a = from; a < to; ++a) Store8(base, names + a, 0);
  };
  auto copy = [&](uint32_t at, uint32_t source, uint32_t size) {
    CallPure(ctx, base, 0x8220A910, sub_8220A910, names + at, source, size);
  };
  auto clear = [&](uint32_t at, uint32_t size) { CallPure(ctx, base, 0x82209D60, sub_82209D60, names + at, 0, size); };
  Store32(base, names, 0x6E657700);  // "new"
  zero(0x04, 0x10);
  for (uint32_t i = 0; i < 5; ++i) Store8(base, names + 0x10 + i, Load8(base, 0x8200572C + i));  // "new1"
  clear(0x15, 11);
  copy(0x20, 0x82005724, 6);  // "new11"
  zero(0x26, 0x30);
  copy(0x30, 0x8200571C, 7);  // "new111"
  clear(0x37, 9);
  Store64(base, names + 0x40, Load64(base, 0x82005714));  // "new1111"
  zero(0x48, 0x50);
  copy(0x50, 0x82005708, 9);  // "new11111"
  clear(0x59, 7);
  copy(0x60, 0x820056FC, 10);  // "new111111"
  zero(0x6A, 0x70);
  copy(0x70, 0x820056F0, 11);  // "new1111111"
  zero(0x7B, 0x80);
  copy(0x80, 0x820056E4, 12);  // "new11111111"
  zero(0x8C, 0x90);
  copy(0x90, 0x820056D4, 13);  // "new111111111"
  Store32(base, map + 0x2F4C, 0);
  zero(0x9D, 0xA0);

  for (uint32_t army = 1; army <= 10; ++army) {
    if (G(820CAD88, Load32(base, GM(ctx, base) + 0xC4), army - 1) != 0) continue;
    const uint32_t n = Load32(base, map + 0x2F4C);
    Store32(base, map + 0x2F50 + 4 * n, army);
    G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xB, army, map + 0x5C + n * kSeMapSlotSize, 0);
    Store32(base, map + 0x2F4C, Load32(base, map + 0x2F4C) + 1);
  }
  G(8212F320, map + 0x2F34, Load32(base, map + 0x2F4C), 0);
  Store32(base, map + 0x2F44, 0);
  Store32(base, map + 0x2F48, 1);

  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  Store32(base, map + 0x2C, SeLayer(ctx, base, 0x82004E50, kSeName01));  // "World"
  constexpr std::pair<uint32_t, uint32_t> kTexts[] = {{0x2EF0, 0x644}, {0x2EF4, 0x27B8}, {0x2F08, 0x27B9},
                                                      {0x2F1C, 0x27BA}, {0x2F20, 0x274E}, {0x2F24, 0x3F0},
                                                      {0x2F28, 0x3F1}, {0x2F2C, 0x27BD}, {0x2F30, 0x27BE}};
  for (const auto& [at, id] : kTexts) Store32(base, map + at, Text(ctx, base, texts, id));

  for (uint32_t i = 0; i < 10; ++i) {
    const uint32_t mark = FindChild(ctx, base, Load32(base, map + 0x2C), names + 0x10 * i);
    Store32(base, map + 0x34 + 4 * i, mark);
    uint32_t shown = 0;
    if (S32(i) < S32(Load32(base, map + 0x2F4C))) {
      const uint32_t army = Load32(base, map + 0x2F50 + 4 * i);
      shown = Load32(base, Load32(base, GM(ctx, base) + 0xBC) + (army + 0x1E10) * 4) == 2;
    }
    Store32(base, Load32(base, map + 0x34 + 4 * i) + 0x25C, shown);
  }
  constexpr uint32_t kNew10 = 0x820056C4;  // "new1111111111"
  if (FindChild(ctx, base, Load32(base, map + 0x2C), kNew10) != 0)
    Store32(base, FindChild(ctx, base, Load32(base, map + 0x2C), kNew10) + 0x25C, 0);

  const int32_t months = S32(uint32_t(G(820C8B18, texts)));
  G(820C8758, map + 0x2EF8, 0x82001838, DivW(months, 12) + 1000);  // L"%d"
  Store32(base, map + 0x2F08, Text(ctx, base, texts, 0x27B9));
  G(820C8758, map + 0x2F0C, 0x82001838, (months - 1) - DivW(months - 1, 12) * 12 + 1);
  Store32(base, map + 0x2F1C, Text(ctx, base, texts, 0x27BA));
  CallVirtual(ctx, base, Load32(base, map + 0x2C), 0x24, 0x820056B8);  // "MainMap.uia"
  SeCallDt(ctx, base, 0x82201DF8, sub_82201DF8, Load32(base, map + 0x2C), LoadF32(base, kSeFloat0));
  Store32(base, map + 0x30, Load32(base, Load32(base, map + 0x2C) + 0x770));
}
// What WSMainMap_Open writes itself (the date strings are swprintf's; the marks it shows are found
// inside, idempotent stores).
void W_WSMainMap_Open(std::vector<Range>& w, const PPCContext& c, const u8*) {
  const uint32_t map = c.r3.u32;
  w.push_back({map + 0x2C, 0x30});  // the layer, its animation, the ten marks
  w.push_back({map + 0x2EF0, 8});
  w.push_back({map + 0x2F08, 4});
  w.push_back({map + 0x2F1C, 0x18});
  w.push_back({map + 0x2F44, 0x34});  // phases, count, the ten armies
}

// ================================================================================================
// WSMenu: opening the menu
// ================================================================================================

constexpr uint32_t kSeName02 = 0x82001BC4, kSeName03 = 0x8200506C;  // "02", "03"
constexpr uint32_t kSeWorld = 0x82004E50;                            // "World"
constexpr uint32_t kSeNation = 12;                                   // the player's nation

// The number of roster entries of the player's nation (entry +0: the status, its +1 & 0x7F the nation).
int32_t SePlayerCharacters(PPCContext& ctx, u8* base, uint32_t database) {
  int32_t count = 0;
  const int32_t total = S32(uint32_t(G(820C8F70, database)));
  for (int32_t i = 0; i < total; ++i) {
    const uint32_t entry = uint32_t(G(820C8FE0, database, i));
    if ((Load8(base, Load32(base, entry) + 1) & 0x7F) == kSeNation) ++count;
  }
  return count;
}

// WSMenu_Open(menu): sets the HQ menu up. Layer "World"/"02" (+0x108) holds the menu: its "new"
// mark (+0x110, hidden), "0_README1" (its height / 6 is the row step +0x170), "Arrow" (+0x114, its
// position the arrow's base +0x160/+0x164); the cursor arrow is GlobalManager+10C (+0x118), put
// there at frame 0, not in a submenu (+0x11C). Layer "World"/"03" (+0x120) holds the submenus:
// "0_DUMMY2" gives their box (+0x14C..+0x158), "0_DUMMY4" its row step (+0x15C); it loads
// ASList.uia, its animation (+0x124, +0x128 the one with id 1). Texts: the two submenus' rows
// (+0x130.. with a 3-row cursor at +0x13C, +0x178.. with a 4-row cursor at +0x188), the six main
// rows (+0xF0.., ids on the stack as the original), the main cursor +0x2C (6 rows), phase 0 asking
// for 1; the cursor icon on "0_DUMMY3" (+0x10C); the header: the place's name (+0x58), labels,
// the date (+0x60 year = months / 12 + 1000, +0x74 month), the number of the player's characters
// (+0x94), the help texts (+0xE4/+0xE8) and the play time (+0xEC).
void Native_WSMenu_Open(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x4F0);
  const uint32_t ids = frame.At(0x50), binding = frame.At(0x70);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  constexpr uint32_t kRows[6] = {0x2746, 0x647, 0x2745, 0x2744, 0x2777, 0x274A};
  for (uint32_t i = 0; i < 6; ++i) Store32(base, ids + 4 * i, kRows[i]);
  auto field = [&](uint32_t at) { return Load32(base, menu + at); };
  auto set = [&](uint32_t at, uint32_t v) { Store32(base, menu + at, v); };
  auto setf = [&](uint32_t at, double v) { StoreF32(base, menu + at, float(v)); };

  set(0x108, SeLayer(ctx, base, kSeWorld, kSeName02));
  const uint32_t mark = FindChild(ctx, base, field(0x108), 0x8200577C);  // "new"
  set(0x110, mark);
  Store32(base, mark + 0x25C, 0);
  const uint32_t readme = FindChild(ctx, base, field(0x108), 0x820023EC);  // "0_README1"
  setf(0x170, Fmuls(LoadF32(base, readme + 0x48), LoadF32(base, 0x820054B8)));  // 1/6
  const uint32_t arrow_node = FindChild(ctx, base, field(0x108), 0x82004FD0);  // "Arrow"
  set(0x114, arrow_node);
  setf(0x160, LoadF32(base, arrow_node + 0x1C));
  setf(0x164, LoadF32(base, arrow_node + 0x20));
  const uint32_t arrow = Load32(base, GM(ctx, base) + 0x10C);
  set(0x118, arrow);
  ctx.r3.u64 = arrow;
  ctx.f1.f64 = LoadF32(base, menu + 0x160);
  ctx.f2.f64 = LoadF32(base, menu + 0x164);
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  SeCallDt(ctx, base, 0x821602B8, sub_821602B8, field(0x118), LoadF32(base, kSeFloat0));
  set(0x11C, 0);

  set(0x120, SeLayer(ctx, base, kSeWorld, kSeName03));
  const uint32_t box = FindChild(ctx, base, field(0x120), 0x820023F8);  // "0_DUMMY2"
  setf(0x14C, LoadF32(base, box + 0x1C));
  setf(0x150, LoadF32(base, box + 0x20));
  setf(0x154, LoadF32(base, box + 0x44));
  setf(0x158, LoadF32(base, box + 0x48));
  const uint32_t row2 = FindChild(ctx, base, field(0x120), 0x820022DC);  // "0_DUMMY4"
  setf(0x15C, Fsubs(LoadF32(base, row2 + 0x20), LoadF32(base, menu + 0x150)));
  CallVirtual(ctx, base, field(0x120), 0x24, 0x82005770);  // "ASList.uia"
  set(0x124, Load32(base, field(0x120) + 0x770));
  set(0x128, uint32_t(G(821F66C8, field(0x124), 1)));
  set(0x12C, 0);
  set(0x174, 0);

  for (uint32_t i = 0; i < 3; ++i) set(0x130 + 4 * i, Text(ctx, base, texts, 0x2738 + i));
  G(8212F320, menu + 0x13C, 3, 0);
  constexpr uint32_t kSub2[4] = {0x2722, 0x2735, 0x2749, 0x275A};
  for (uint32_t i = 0; i < 4; ++i) set(0x178 + 4 * i, Text(ctx, base, texts, kSub2[i]));
  G(8212F320, menu + 0x188, 4, 0);
  for (uint32_t i = 0; i < 6; ++i) set(0xF0 + 4 * i, Text(ctx, base, texts, Load32(base, ids + 4 * i)));
  G(8212F320, menu + 0x2C, 6, 0);
  set(0x3C, 0);
  set(0x44, 0);
  set(0x40, 1);

  G(821FDF08, binding);
  G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xB, 0xC, binding, 0);
  const uint32_t icon = FindChild(ctx, base, field(0x108), 0x82003348);  // "0_DUMMY3"
  set(0x10C, icon);
  G(821FE270, icon, binding);

  const uint32_t place = uint32_t(G(820C8C90, texts));
  const uint32_t area = uint32_t(G(820C8C28, texts));
  set(0x58, uint32_t(G(820C9848, texts, area, place)));
  constexpr std::pair<uint32_t, uint32_t> kLabels[] = {{0x48, 0x640}, {0x4C, 0x641}, {0x50, 0x642},
                                                       {0x54, 0x644}, {0x5C, 0x27B8}, {0x70, 0x27B9},
                                                       {0x84, 0x27BA}, {0x88, 0x4B1}, {0x8C, 0x4B2},
                                                       {0x90, 0x4B3}};
  for (const auto& [at, id] : kLabels) set(at, Text(ctx, base, texts, id));
  const int32_t months = S32(uint32_t(G(820C8B18, texts)));
  const int32_t characters = SePlayerCharacters(ctx, base, texts);
  G(820C8758, menu + 0x60, 0x82001838, DivW(months, 12) + 1000);  // L"%d"
  set(0x70, Text(ctx, base, texts, 0x27B9));
  G(820C8758, menu + 0x74, 0x82001838, (months - 1) - DivW(months - 1, 12) * 12 + 1);
  set(0x84, Text(ctx, base, texts, 0x27BA));
  G(820C8758, menu + 0x94, 0x82001838, characters);
  set(0xE4, Text(ctx, base, texts, 0x2719));
  set(0xE8, Text(ctx, base, texts, 0x271A));
  set(0xEC, uint32_t(G(820C8C00, texts)));
  G(821FDB18, binding);
}
// What WSMenu_Open writes itself (the cursors are ListCursor_Init's, the number strings
// swprintf's; the "new" mark's +0x25C is found inside, an idempotent store).
// The layer SeLayer gives, for a watch: both calls only search, so they can run on a copy of ctx.
uint32_t SePeekLayer(const PPCContext& c, const u8* base, uint32_t name, uint32_t child) {
  PPCContext look = c;
  look.r3.u64 = Load32(base, 0x825E16E0 + 0xE8);
  look.r4.u64 = name;
  sub_821F5B20(look, const_cast<u8*>(base));
  look.r4.u64 = child;
  sub_821F64F0(look, const_cast<u8*>(base));
  return look.r3.u32;
}
void W_WSMenu_Open(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t menu = c.r3.u32;
  // Where the submenu's box is: loading its animations moves the nodes it was read from.
  const uint32_t layer = SePeekLayer(c, base, kSeWorld, kSeName03);
  SbWatchNode(w, base, layer, 0x820023F8, 0x1C, 0x30);
  SbWatchNode(w, base, layer, 0x820022DC, 0x1C, 0x30);
  w.push_back({menu + 0x3C, 0x24});   // phases, labels, place name, label
  w.push_back({menu + 0x70, 4});
  w.push_back({menu + 0x84, 0x10});
  w.push_back({menu + 0xE4, 0x58});   // help texts, play time, six rows, layers, nodes, arrow, animation
  w.push_back({menu + 0x14C, 0x1C});  // the submenu box, arrow base
  w.push_back({menu + 0x170, 0x18});  // the row step, flag, second submenu's rows
}

// ================================================================================================
// Drawing helpers
// ================================================================================================

// Font_DrawText 821788B8: `text` at (x, y), align 0 left / 2 right, in `colour` (ARGB), with the
// scale pair f3/f4, size pair f5/f6 and f7/f8 as given.
struct SeTextStyle {
  double scale, size, f7, f8;
};
void SeDrawText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t align, uint32_t colour, double x,
                double y, const SeTextStyle& style) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = style.scale;
  ctx.f5.f64 = ctx.f6.f64 = style.size;
  ctx.f7.f64 = style.f7;
  ctx.f8.f64 = style.f8;
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}
// The usual style: scale 1, size 5000, no offset.
SeTextStyle SeTextNormal(u8* base) {
  return {LoadF32(base, 0x82000CEC), LoadF32(base, 0x82001834), LoadF32(base, kSeFloat0), LoadF32(base, kSeFloat0)};
}
double SeIntToSingle(int32_t v) { return double(float(double(v))); }

// The help bar at the bottom: `count` {button, text} pairs written to the stack at `entries`.
void SeHelpBar(PPCContext& ctx, u8* base, uint32_t entries, std::initializer_list<std::pair<uint32_t, uint32_t>> pairs) {
  uint32_t at = entries;
  for (const auto& [button, text] : pairs) {
    Store32(base, at, button);
    Store32(base, at + 4, text);
    at += 8;
  }
  G(820DE2B0, Load32(base, kSeHelpBar), entries, uint32_t(pairs.size()));
}

// ================================================================================================
// WSMainMap: drawing the location list
// ================================================================================================

// WSMainMap_DrawMap(map, focused): the location list of the world map. The rows sit in the
// "0_README" box of the layer (+0x2C), eleven to its height; with the list focused the cursor
// row is a bar (82179048, colours FF643219 / 00643219) at row +0x2F38, 2 above the row, and the
// "Group2" node is shown (slot 0xC; otherwise slot 0x10), then the layer is drawn. Each location
// is its army's name, white when it has a mission state, grey (A0A0A0) when not, with the alpha of
// the layer's animation 1 (its byte +0x30). The header: the date label "0_DUMMY", the year right
// of "0_DUMMY1", "0_DUMMY11", the month right of "0_DUMMY111", "0_DUMMY1111"; the help bar
// A (+0x2F20), B (+0x2F24), button 4 (+0x2F2C), button 2 (+0x2F30).
void Native_WSMainMap_DrawMap(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32, focused = ctx.r4.u32;
  Frame frame(ctx, base, 0x180);
  const uint32_t help = frame.At(0x80), names = frame.At(0xA0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t animation = uint32_t(G(821F66C8, Load32(base, map + 0x30), 1));
  // One FindChild on the layer per field read, as the original.
  auto node = [&](uint32_t name, uint32_t field) {
    return LoadF32(base, FindChild(ctx, base, Load32(base, map + 0x2C), name) + field);
  };
  constexpr uint32_t kX = 0x1C, kY = 0x20, kW = 0x44, kH = 0x48;
  constexpr uint32_t kReadme = 0x82002404;  // "0_README"
  const double list_x = node(kReadme, kX);
  double row_y = node(kReadme, kY);
  const double list_w = node(kReadme, kW);
  const double step = Fmuls(node(kReadme, kH), LoadF32(base, 0x82005734));  // 1/11
  const int32_t cursor = S32(Load32(base, map + 0x2F38));
  const uint32_t group = FindChild(ctx, base, Load32(base, map + 0x2C), 0x8200260C);  // "Group2"
  if (focused != 0) {
    CallVirtual(ctx, base, group, 0xC);
    G(821FE0D8, Load32(base, map + 0x2C));
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFF643219;
    ctx.r9.u64 = 0x00643219;
    ctx.f1.f64 = list_x;
    ctx.f2.f64 = double(float(std::fma(double(SeIntToSingle(cursor)), double(step),
                                       Fsubs(row_y, LoadF32(base, 0x82001664)))));  // 2
    ctx.f3.f64 = list_w;
    ctx.f4.f64 = step;
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, 0xF);
  } else {
    CallVirtual(ctx, base, group, 0x10);
    G(821FE0D8, Load32(base, map + 0x2C));
  }

  const SeTextStyle row_style = {LoadF32(base, 0x82000CEC), LoadF32(base, 0x82002D28), LoadF32(base, 0x82002CE4),
                                 LoadF32(base, kSeFloat0)};  // scale 1, size 1000, -2, 0
  for (int32_t i = 0; i < S32(Load32(base, map + 0x2F4C)); ++i) {
    const uint32_t army = Load32(base, map + 0x2F50 + 4 * i);
    const uint32_t name = uint32_t(G(820C9700, Load32(base, GM(ctx, base) + 0xC0), army));
    Store32(base, names + 4 * i, name);
    const uint32_t state = Load32(base, Load32(base, GM(ctx, base) + 0xBC) + (army + 0x1E10) * 4);
    const uint32_t colour = ((state != 0 ? 0xFFFFFFFFu : 0xFFA0A0A0u) & 0x00FFFFFF) | Load8(base, animation + 0x30) << 24;
    SeDrawText(ctx, base, drawer, name, 0, colour, list_x, row_y, row_style);
    row_y = Fadds(step, row_y);
  }

  constexpr uint32_t kDummy = 0x82002270, kDummy1 = 0x8200229C, kDummy11 = 0x82002290;  // "0_DUMMY", "0_DUMMY1", "0_DUMMY11"
  constexpr uint32_t kDummy111 = 0x82002284, kDummy1111 = 0x82002278;                 // "0_DUMMY111", "0_DUMMY1111"
  const double label_x = node(kDummy, kX), label_y = node(kDummy, kY);
  const double year_x = node(kDummy1, kX), year_y = node(kDummy1, kY), year_w = node(kDummy1, kW);
  const double label2_x = node(kDummy11, kX), label2_y = node(kDummy11, kY);
  const double month_x = node(kDummy111, kX), month_y = node(kDummy111, kY), month_w = node(kDummy111, kW);
  const double label3_x = node(kDummy1111, kX), label3_y = node(kDummy1111, kY);
  const SeTextStyle style = SeTextNormal(base);
  SeDrawText(ctx, base, drawer, Load32(base, map + 0x2EF4), 0, 0xFFFFFFFF, label_x, label_y, style);
  SeDrawText(ctx, base, drawer, map + 0x2EF8, 2, 0xFFFFFFFF, Fadds(year_w, year_x), year_y, style);
  SeDrawText(ctx, base, drawer, Load32(base, map + 0x2F08), 0, 0xFFFFFFFF, label2_x, label2_y, style);
  SeDrawText(ctx, base, drawer, map + 0x2F0C, 2, 0xFFFFFFFF, Fadds(month_w, month_x), month_y, style);
  SeDrawText(ctx, base, drawer, Load32(base, map + 0x2F1C), 0, 0xFFFFFFFF, label3_x, label3_y, style);
  SeHelpBar(ctx, base, help, {{0, Load32(base, map + 0x2F20)}, {1, Load32(base, map + 0x2F24)},
                              {4, Load32(base, map + 0x2F2C)}, {2, Load32(base, map + 0x2F30)}});
}

// ================================================================================================
// WSMission: drawing the list
// ================================================================================================

constexpr uint32_t kSeGlobalManager = 0x825E16E0;

// ceil, rounded to single.
double SeCeil(PPCContext& ctx, u8* base, double v) {
  ctx.f1.f64 = v;
  GuestCall(0x8220B540, sub_8220B540, ctx, base, 0, kF1, true);
  return double(float(ctx.f1.f64));
}

// WSMission_DrawList(list): the Captain's Room mission list. Draws the "Mission" layer (+0x370),
// then the header (font +0x38 of the drawer 2 for the title +0x378 at "0_DUMMY9", then 1): the
// date label at "0_DUMMY8", the year right of "0_DUMMY81", "0_DUMMY811", the month right of
// "0_DUMMY8111", "0_DUMMY81111". With missions (+0x3C8) the cursor bar at row +0x44 of the
// "0_README" box (nine rows, the step rounded up, 1 above), then the visible rows (count +0x3C
// from the first +0x40, entries at +0x50): the "new" mark (+0x374) on the rows of missions not
// seen yet (byte 6 of the mission's +0x30), the mission's title (its +0x34 + 4, '@' shown as '"')
// at "0_DUMMY", the fee (+8) right of "0_DUMMY13", the reward (820D3908 for the client and +0x14)
// right of "0_DUMMY2", 2 below the row. The mark is put back and hidden at the end.
void Native_WSMission_DrawList(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x200);
  const uint32_t fee = frame.At(0x90), reward = frame.At(0xA0), other = frame.At(0xB0), title = frame.At(0xC0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const int32_t first = S32(Load32(base, list + 0x40));
  auto node = [&](uint32_t name, uint32_t field) {
    return LoadF32(base, FindChild(ctx, base, Load32(base, list + 0x370), name) + field);
  };
  constexpr uint32_t kX = 0x1C, kY = 0x20, kW = 0x44, kH = 0x48;
  const double one = LoadF32(base, 0x82000CEC);
  const uint32_t box = FindChild(ctx, base, Load32(base, list + 0x370), 0x82002404);  // "0_README"
  double row_x = LoadF32(base, box + kX);
  double row_y = Fsubs(LoadF32(base, box + kY), one);
  const double box_w = LoadF32(base, box + kW);
  const double step = SeCeil(ctx, base, Fmuls(LoadF32(base, box + kH), LoadF32(base, 0x82004FC0)));  // 1/9
  const int32_t cursor = S32(Load32(base, list + 0x44));
  const double title_x = node(0x820029B0, kX), title_y = node(0x820029B0, kY);  // "0_DUMMY9"
  const double label_x = node(0x820029D4, kX), label_y = node(0x820029D4, kY);  // "0_DUMMY8"
  const double year_x = node(0x820029BC, kX), year_y = node(0x820029BC, kY), year_w = node(0x820029BC, kW);  // "0_DUMMY81"
  const double label2_x = node(0x820029A4, kX), label2_y = node(0x820029A4, kY);  // "0_DUMMY811"
  const double month_x = node(0x820029EC, kX), month_y = node(0x820029EC, kY), month_w = node(0x820029EC, kW);  // "0_DUMMY8111"
  const double label3_x = node(0x82005818, kX), label3_y = node(0x82005818, kY);  // "0_DUMMY81111"
  const double name_x = node(0x82002270, kX);                                           // "0_DUMMY"
  const double fee_x = node(0x82005634, kX), fee_w = node(0x82005634, kW);              // "0_DUMMY13"
  const double reward_x = node(0x820023F8, kX), reward_w = node(0x820023F8, kW);        // "0_DUMMY2"
  G(821FE0D8, Load32(base, list + 0x370));

  const SeTextStyle style = SeTextNormal(base);
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 2);
  SeDrawText(ctx, base, drawer, Load32(base, list + 0x378), 0, 0xFFFFFFFF, title_x, title_y, style);
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
  SeDrawText(ctx, base, drawer, Load32(base, list + 0x37C), 0, 0xFFFFFFFF, label_x, label_y, style);
  SeDrawText(ctx, base, drawer, list + 0x380, 2, 0xFFFFFFFF, Fadds(year_w, year_x), year_y, style);
  SeDrawText(ctx, base, drawer, Load32(base, list + 0x390), 0, 0xFFFFFFFF, label2_x, label2_y, style);
  SeDrawText(ctx, base, drawer, list + 0x394, 2, 0xFFFFFFFF, Fadds(month_w, month_x), month_y, style);
  SeDrawText(ctx, base, drawer, Load32(base, list + 0x3A4), 0, 0xFFFFFFFF, label3_x, label3_y, style);
  if (Load32(base, list + 0x3C8) == 0) return;

  ctx.r3.u64 = drawer;
  ctx.r8.u64 = 0xFF643219;
  ctx.r9.u64 = 0x00643219;
  ctx.f1.f64 = row_x;
  ctx.f2.f64 = Fsubs(double(float(std::fma(double(SeIntToSingle(cursor)), double(step), double(row_y)))), one);
  ctx.f3.f64 = box_w;
  ctx.f4.f64 = step;
  CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, 0xF);

  const uint32_t mark = Load32(base, list + 0x374);
  double mark_y = LoadF32(base, mark + 0x20);
  const double saved_y = mark_y;
  Store32(base, mark + 0x25C, 1);
  const double fee_right = Fadds(fee_w, fee_x), reward_right = Fadds(reward_w, reward_x);
  for (int32_t i = 0; i < S32(Load32(base, list + 0x3C)); ++i) {
    const uint32_t entry = Load32(base, list + 0x50 + 4 * uint32_t(first + i));
    const uint32_t mission = Load32(base, entry + 4);
    if (Load32(base, entry + 8) != 0) G(820C9700, texts, Load32(base, Load32(base, entry + 8) + 4));
    if (Load8(base, Load32(base, mission + 0x30) + 6) == 0) {  // not seen yet
      StoreF32(base, Load32(base, list + 0x374) + 0x20, float(mark_y));
      G(821FE0D8, Load32(base, list + 0x374));
    }
    if (const uint32_t name = Load32(base, mission + 0x34); name != 0) {
      G(820C8758, title, 0x82002350, name + 4);  // L"%s"
      for (uint32_t c = 0; c < 42; ++c)
        if (Load16(base, title + 2 * c) == '@') Store16(base, title + 2 * c, '"');
      G(820C8758, fee, 0x82001838, Load32(base, mission + 8));  // L"%d"
      const uint32_t value = uint32_t(G(820D3908, Load32(base, GM(ctx, base) + 0xE0),
                                        Load32(base, Load32(base, entry + 8) + 4), Load32(base, mission + 0x14)));
      G(820C8758, reward, 0x82001838, value);
      G(820C8758, other, 0x82001838, Load32(base, mission + 0x18));  // written, not drawn
    }
    const double y = Fadds(row_y, LoadF32(base, 0x82001664));  // 2 below
    SeDrawText(ctx, base, drawer, title, 0, 0xFFFFFFFF, name_x, y, style);
    SeDrawText(ctx, base, drawer, fee, 2, 0xFFFFFFFF, fee_right, y, style);
    SeDrawText(ctx, base, drawer, reward, 2, 0xFFFFFFFF, reward_right, y, style);
    row_y = Fadds(step, row_y);
    mark_y = Fadds(mark_y, step);
  }
  StoreF32(base, Load32(base, list + 0x374) + 0x20, float(saved_y));
  Store32(base, Load32(base, list + 0x374) + 0x25C, 0);
}
// The drawer's font (+0x38) and the "new" mark's y and visibility.
void W_WSMission_DrawList(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({Load32(base, kSeGlobalManager + 4) + 0x38, 4});
  const uint32_t mark = Load32(base, c.r3.u32 + 0x374);
  w.push_back({mark + 0x20, 4});
  w.push_back({mark + 0x25C, 4});
}

// ================================================================================================
// WSMenu: the HQ menu
// ================================================================================================

// fmadds a * c + b, all singles.
double SeFmadds(double a, double c, double b) { return double(float(std::fma(a, c, b))); }

// The arrow (ArrowSystem at +0x118).
void SeArrowF(PPCContext& ctx, u8* base, uint32_t address, GuestFn fn, uint32_t arrow, std::initializer_list<double> f,
              uint32_t ints = kR3) {
  ctx.r3.u64 = arrow;
  PPCRegister* regs[] = {&ctx.f1, &ctx.f2, &ctx.f3};
  uint32_t i = 0;
  for (double v : f) regs[i++]->f64 = v;
  CallSet(ctx, base, address, fn, ints, (1u << f.size()) - 1);
}
// UIAnimList_Step(list, "Group", backwards, dt).
uint32_t SeAnimStep(PPCContext& ctx, u8* base, uint32_t anims, uint32_t backwards, double dt) {
  ctx.r3.u64 = anims;
  ctx.r5.u64 = 0x82001F28;  // "Group"
  ctx.r6.u64 = backwards;
  ctx.f1.f64 = dt;
  return uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1));
}

// The phases of the HQ menu (+0x3C, asked for at +0x40).
enum : uint32_t {
  kSeMenuBrowse = 1,      // the six rows
  kSeMenuChild = 2,       // a screen opened from the menu runs
  kSeMenuSub1 = 4,        // the first submenu (+0x130, cursor +0x13C): arrange, assign, equip
  kSeMenuSub1Open = 5,
  kSeMenuSub1Close = 6,
  kSeMenuSub2 = 7,        // the second submenu (+0x178, cursor +0x188): save, load, options, title
  kSeMenuSub2Open = 8,
  kSeMenuSub2Close = 9,
};

// WSMenu_Update(menu, dt). Every frame: the money (+0xA4) and the play time (hours +0xB4, minutes
// +0xC4, seconds +0xD4: the clock [825E7EB8] slot 0x1C less the time saved at database +0x37A8,
// plus the time played before, +0xEC). While a message box is up only the arrow moves (and +0x198
// is set: the frame after it closes is skipped). Entering phase 2 from a row other than 0, 2, 3
// and 5 starts transition 8. The rows of the main list: 0 the world map (transition 4), 1 the
// Captain's Room (only with missions, MissionManager +0x7870; else the buzzer), 2 the first
// submenu, 3 the forge (transition 2), 4 the talk screen, 5 the second submenu; B on the main list
// does nothing. The submenus slide in and out with the "Group" animation of +0x124 (+0x12C while
// it plays) and the arrow's move (+0x174), the arrow following the submenu's cursor (row step
// +0x15C from the "Arrow" node +0x168/+0x16C); B closes them, A opens arrange (0 or 1), equip (2),
// save / load (SLCheckDevice 0 / 1, transition 8), options (transition 8) or the "back to title"
// question (texts 1008 / 1007, question 10127, callback 821566D8).
void Native_WSMenu_Update(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xB0);
  const uint32_t box_texts = frame.At(0x50);
  const uint32_t input = Input(ctx, base);
  auto pressed = [&](uint32_t button) { return G(820C70E0, input, button, 0) != 0; };
  const uint32_t database = Load32(base, GM(ctx, base) + 0xC0);
  constexpr uint32_t kNumber = 0x82001838;  // L"%d"
  G(820C8758, menu + 0xA4, kNumber, uint32_t(G(820C8CF8, database)));
  const int32_t saved = S32(Load32(base, database + 0x37A8));
  CallVirtual(ctx, base, Load32(base, 0x825E7EB8), 0x1C);
  const double clock = ctx.f1.f64;
  const int32_t seconds =
      Fctiwz(Fadds(Fsubs(clock, SeIntToSingle(saved)), SeIntToSingle(S32(Load32(base, menu + 0xEC)))));
  const int32_t within_hour = seconds - DivW(seconds, 3600) * 3600;
  G(820C8758, menu + 0xD4, kNumber, within_hour - DivW(within_hour, 60) * 60);
  G(820C8758, menu + 0xC4, kNumber, DivW(within_hour, 60));
  G(820C8758, menu + 0xB4, kNumber, DivW(seconds, 3600));

  auto field = [&](uint32_t at) { return Load32(base, menu + at); };
  auto set = [&](uint32_t at, uint32_t v) { Store32(base, menu + at, v); };
  auto f32 = [&](uint32_t at) { return double(LoadF32(base, menu + at)); };
  if (Load32(base, Load32(base, GM(ctx, base) + 0xF8) + 0x578) != 0) {  // a message box is up
    if (field(0x118) != 0) SeArrowF(ctx, base, 0x821602C8, sub_821602C8, field(0x118), {dt});
    set(0x198, 1);
    return;
  }
  if (field(0x198) != 0) {
    set(0x198, 0);
    return;
  }
  if (field(0x3C) != field(0x40)) {
    const uint32_t row = field(0x30);
    if (field(0x40) == kSeMenuChild && row != 5 && row != 2 && row != 0 && row != 3)
      G(820DD580, Load32(base, kSeTransition), 8);
    set(0x3C, field(0x40));
  }
  const uint32_t phase = field(0x3C);
  const double zero = LoadF32(base, kSeFloat0), speed = LoadF32(base, 0x82000E88);  // 0.2
  auto arrow = [&] { return field(0x118); };
  // The submenu's box ("0_DUMMY2") and arrow base ("Arrow") as the animation moves them.
  auto read_box = [&] {
    const uint32_t box = FindChild(ctx, base, field(0x120), 0x820023F8);  // "0_DUMMY2"
    StoreF32(base, menu + 0x14C, LoadF32(base, box + 0x1C));
    StoreF32(base, menu + 0x150, LoadF32(base, box + 0x20));
    const uint32_t node = FindChild(ctx, base, field(0x120), 0x82004FD0);  // "Arrow"
    StoreF32(base, menu + 0x168, LoadF32(base, node + 0x1C));
    StoreF32(base, menu + 0x16C, LoadF32(base, node + 0x20));
    return double(LoadF32(base, node + 0x20));
  };
  auto update_move = [&] {
    ctx.r3.u64 = arrow();
    ctx.r5.u64 = 0;
    ctx.f1.f64 = dt;
    set(0x174, uint32_t(CallSet(ctx, base, 0x82160208, sub_82160208, kR3 | kR5, kF1)));
  };
  auto jump = [&](uint32_t screen) {
    G(821752C0, menu, Load32(base, screen));
    set(0x40, kSeMenuChild);
  };
  // Opening a submenu: animation `id` from the start, the arrow kept where it is.
  auto open_submenu = [&](uint32_t next, uint32_t id) {
    set(0x40, next);
    set(0x12C, 1);
    G(821F7720, field(0x124), id, 0x82001F28);  // "Group"
    ctx.r3.u64 = field(0x124);
    ctx.r5.u64 = 0x82001F28;
    ctx.f1.f64 = zero;
    CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
    SeAnimStep(ctx, base, field(0x124), 0, zero);
    set(0x128, uint32_t(G(821F66C8, field(0x124), id)));
    set(0x174, 1);
    G(82160168, arrow());
    SeArrowF(ctx, base, 0x82160180, sub_82160180, arrow(), {zero});
    SeArrowF(ctx, base, 0x821602B8, sub_821602B8, arrow(), {zero});
  };
  switch (phase) {
    case kSeMenuBrowse: {
      if (uint32_t(SeCallDt(ctx, base, 0x8212F340, sub_8212F340, menu + 0x2C, dt)) != 0) {
        SeArrowF(ctx, base, 0x821602B8, sub_821602B8, arrow(), {zero});
        SeArrowF(ctx, base, 0x821600F0, sub_821600F0, arrow(),
                 {f32(0x160), SeFmadds(SeIntToSingle(S32(field(0x30))), f32(0x170), f32(0x164))});
      }
      SeArrowF(ctx, base, 0x821602C8, sub_821602C8, arrow(), {dt});
      if (!pressed(kButtonA)) {
        pressed(kButtonB);  // asked, nothing done
        break;
      }
      uint32_t cue = kCueOk;  // "5020001"
      switch (field(0x30)) {
        case 0:  // the world map
          set(0x44, 0);
          G(82154480, Load32(base, kSeWSMainMap));
          G(821752C0, menu, Load32(base, kSeWSMainMap));
          G(820DD580, Load32(base, kSeTransition), 4);
          set(0x40, kSeMenuChild);
          break;
        case 1:  // the Captain's Room
          if (Load32(base, Load32(base, GM(ctx, base) + 0xBC) + 0x7870) != 0) {
            G(821575B8, Load32(base, kSeWSMission), 0xC, 0);
            G(821752C0, menu, Load32(base, kSeWSMission));
            G(820DD580, Load32(base, kSeTransition), 4);
            set(0x40, kSeMenuChild);
          } else {
            cue = kSeCueBuzzer;
          }
          break;
        case 2: open_submenu(kSeMenuSub1Open, 1); break;
        case 3:  // the forge
          set(0x44, 3);
          G(820DD580, Load32(base, kSeTransition), 2);
          G(82153220, Load32(base, 0x825E2160), -1, -1, -1, -1);
          jump(0x825E2160);
          break;
        case 4:  // talk
          G(82140558, Load32(base, 0x825E214C));
          jump(0x825E214C);
          break;
        case 5: open_submenu(kSeMenuSub2Open, 2); break;
        default: break;
      }
      PlayCue(ctx, base, cue);
      break;
    }
    case kSeMenuChild: SeCallDt(ctx, base, 0x821752D0, sub_821752D0, menu, dt); break;
    case kSeMenuSub1:
    case kSeMenuSub2: {
      const uint32_t cursor = phase == kSeMenuSub1 ? 0x13C : 0x188;
      if (uint32_t(SeCallDt(ctx, base, 0x8212F340, sub_8212F340, menu + cursor, dt)) != 0) {
        SeArrowF(ctx, base, 0x821602B8, sub_821602B8, arrow(), {zero});
        const uint32_t now = field(0x3C);
        if (now == kSeMenuSub1 || now == kSeMenuSub2) {
          const int32_t row = S32(field(now == kSeMenuSub1 ? 0x140 : 0x18C));
          SeArrowF(ctx, base, 0x821600F0, sub_821600F0, arrow(),
                   {f32(0x168), SeFmadds(SeIntToSingle(row), f32(0x15C), f32(0x16C))});
        }
      }
      SeArrowF(ctx, base, 0x821602C8, sub_821602C8, arrow(), {dt});
      if (pressed(kButtonB)) {  // close the submenu, the arrow back to the main row
        if (field(0x3C) == kSeMenuSub1) set(0x40, kSeMenuSub1Close);
        else if (field(0x3C) == kSeMenuSub2) set(0x40, kSeMenuSub2Close);
        set(0x12C, 1);
        set(0x174, 1);
        SeArrowF(ctx, base, 0x821602B8, sub_821602B8, arrow(), {zero});
        G(82160168, arrow());
        SeArrowF(ctx, base, 0x82160190, sub_82160190, arrow(),
                 {f32(0x160), SeFmadds(SeIntToSingle(S32(field(0x30))), f32(0x170), f32(0x164)), speed});
        SeArrowF(ctx, base, 0x82160180, sub_82160180, arrow(), {zero});
        break;
      }
      if (!pressed(kButtonA)) break;
      const uint32_t transition = Load32(base, kSeTransition);
      if (field(0x3C) == kSeMenuSub1) {
        const uint32_t row = field(0x140);
        set(0x44, 4);
        if (row < 2) {  // arrange: 0, 1
          G(820DD580, transition, 0);
          G(82136F48, Load32(base, 0x825E2138), 0, row == 0 ? 0 : 1);
          jump(0x825E2138);
        } else if (row == 2) {  // equip
          G(820DD580, transition, 0);
          G(821465C0, Load32(base, 0x825E215C), 0);
          jump(0x825E215C);
        }
      } else if (field(0x3C) == kSeMenuSub2) {
        const uint32_t row = field(0x18C);
        if (row < 2) {  // save, load
          G(820DD580, transition, 8);
          G(821682B8, Load32(base, 0x825E2210), 0, row == 0 ? 0 : 1);
          jump(0x825E2210);
        } else if (row == 2) {  // options
          G(820DD580, transition, 8);
          G(82163C50, Load32(base, 0x825E2208));
          G(82163BB8, Load32(base, 0x825E2208), 1);
          jump(0x825E2208);
        } else if (row == 3) {  // back to the title: a yes / no question
          Store32(base, box_texts, Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x3F0));
          Store32(base, box_texts + 4, Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x3EF));
          const uint32_t question = Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x278F);
          const uint32_t box =
              uint32_t(G(820D8D38, Load32(base, GM(ctx, base) + 0xF8), 2, box_texts, 0x821566D8, menu, question));
          G(820D76E8, box, 1);
        }
      }
      PlayCue(ctx, base, kCueOk);
      break;
    }
    case kSeMenuSub1Open:
    case kSeMenuSub2Open:
      set(0x11C, 1);
      if (field(0x12C) == 0 && field(0x174) == 0) {
        if (phase == kSeMenuSub1Open) set(0x40, kSeMenuSub1);
        else if (phase == kSeMenuSub2Open) set(0x40, kSeMenuSub2);
        break;
      }
      {
        set(0x12C, SeAnimStep(ctx, base, field(0x124), 0, dt));
        const double arrow_y = read_box();
        const uint32_t now = field(0x3C);
        if (now == kSeMenuSub1Open || now == kSeMenuSub2Open) {
          const int32_t row = S32(field(now == kSeMenuSub1Open ? 0x140 : 0x18C));
          SeArrowF(ctx, base, 0x82160190, sub_82160190, arrow(),
                   {f32(0x168), SeFmadds(SeIntToSingle(row), f32(0x15C), arrow_y), speed});
        }
        update_move();
      }
      break;
    case kSeMenuSub1Close:
    case kSeMenuSub2Close:
      if (field(0x12C) == 0 && field(0x174) == 0) {
        set(0x11C, 0);
        set(0x40, kSeMenuBrowse);
        break;
      }
      set(0x12C, SeAnimStep(ctx, base, field(0x124), 1, dt));
      read_box();
      update_move();
      break;
    default: break;
  }
  set(0x198, 0);
}
// What WSMenu_Update writes itself (the number strings are swprintf's).
void W_WSMenu_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t menu = c.r3.u32;
  w.push_back(MessageBoxFlag(base));
  w.push_back({menu + 0x2C, 0x1C});   // the main cursor (moved by its update), phase, asked phase, the screen opened
  w.push_back({menu + 0x13C, 0x10});  // the submenus' cursors, also moved by their updates
  w.push_back({menu + 0x188, 0x10});
  w.push_back({menu + 0x11C, 4});
  w.push_back({menu + 0x128, 8});     // the animation, playing
  w.push_back({menu + 0x14C, 8});     // the submenu box
  w.push_back({menu + 0x168, 8});     // the arrow base
  w.push_back({menu + 0x174, 4});
  w.push_back({menu + 0x198, 4});
}

// ================================================================================================
// WSMenu: drawing the menu
// ================================================================================================

// WSMenu_DrawMenu(menu, focused): the HQ menu. The layer "World"/"02" (+0x108) with its background;
// with a submenu out (+0x11C) the submenu layer (+0x120), its cursor bar (once the slide is over,
// row +0x140 or +0x18C in the box +0x14C..+0x158, step +0x15C) and its rows centred, in the colour
// of the slide animation (+0x128, its +0x30). "Group" is shown when focused (slot 0xC, else
// 0x10). The cursor bar on the main row (+0x30, rows of the "0_README1" box's height / 6, 3 less
// high), the six rows centred, white (focused) or grey 7F7F7F; the Captain's Room row darker
// (7F7F7F / 3F3F3F) without missions, and with new ones (MissionManager +0x7870 == 2) the "new"
// mark (+0x110) drawn one row down, greyed when not focused. The arrow. The header boxes
// "0_DUMMY4.." (play time: hours +0xB4, minutes +0xC4, seconds +0xD4 with their labels
// +0x88/+0x8C/+0x90), "0_DUMMY42.." (+0x4C, the place +0x58, +0x50, the characters +0x94, the money
// +0xA4) and "0_DUMMY2.." (+0x5C, the year +0x60, +0x70, the month +0x74, +0x84).
void Native_WSMenu_DrawMenu(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32, focused = ctx.r4.u32;
  Frame frame(ctx, base, 0x170);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t white = focused != 0 ? 0xFFFFFFFF : 0xFF7F7F7F;
  auto field = [&](uint32_t at) { return Load32(base, menu + at); };
  auto f32 = [&](uint32_t at) { return double(LoadF32(base, menu + at)); };
  constexpr uint32_t kX = 0x1C, kY = 0x20, kW = 0x44, kH = 0x48;
  const uint32_t readme = FindChild(ctx, base, field(0x108), 0x820023EC);  // "0_README1"
  const double list_x = LoadF32(base, readme + kX);
  double row_y = LoadF32(base, readme + kY);
  const double list_w = LoadF32(base, readme + kW);
  const double step = Fmuls(LoadF32(base, readme + kH), LoadF32(base, 0x820054B8));  // 1/6
  const uint32_t group = FindChild(ctx, base, field(0x108), 0x82001F28);              // "Group"
  const double cursor_y = SeFmadds(SeIntToSingle(S32(field(0x30))), step, row_y);
  G(82202190, field(0x108));
  const double half = LoadF32(base, 0x82000E0C);  // 0.5
  const SeTextStyle style = SeTextNormal(base);
  Store32(base, frame.At(0x70), std::bit_cast<uint32_t>(float(style.f7)));  // a zero the original keeps there
  Store32(base, field(0x108) + 0x510, 0);

  auto bar = [&](double x, double y, double w, double h) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFF643219;
    ctx.r9.u64 = 0x00643219;
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = w;
    ctx.f4.f64 = h;
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, 0xF);
  };
  if (field(0x11C) != 0) {  // a submenu is out
    G(821FE0D8, field(0x120));
    if (field(0x12C) == 0) {
      const uint32_t phase = field(0x3C);
      if (phase == kSeMenuSub1 || phase == kSeMenuSub2) {
        const int32_t row = S32(field(phase == kSeMenuSub1 ? 0x140 : 0x18C));
        bar(f32(0x14C), SeFmadds(SeIntToSingle(row), f32(0x15C), f32(0x150)), f32(0x154), f32(0x158));
      }
    }
    const uint32_t colour = Load32(base, field(0x128) + 0x30);
    const double x = SeFmadds(f32(0x154), half, f32(0x14C));
    double y = f32(0x150);
    const uint32_t phase = field(0x3C);
    uint32_t rows = 0, first = 0;
    if (phase >= kSeMenuSub1 && phase <= kSeMenuSub1Close) rows = 3, first = 0x130;
    else if (phase >= kSeMenuSub2 && phase <= kSeMenuSub2Close) rows = 4, first = 0x178;
    for (uint32_t i = 0; i < rows; ++i) {
      SeDrawText(ctx, base, drawer, field(first + 4 * i), 1, colour, x, y, style);
      y = Fadds(y, f32(0x15C));
    }
  }
  CallVirtual(ctx, base, group, focused != 0 ? 0xC : 0x10);
  G(821FE0D8, field(0x108));
  bar(list_x, cursor_y, list_w, Fsubs(step, LoadF32(base, 0x82001638)));  // 3 less high

  const double row_x = SeFmadds(list_w, half, list_x);
  auto missions = [&] { return Load32(base, Load32(base, GM(ctx, base) + 0xBC) + 0x7870); };
  for (uint32_t i = 0; i < 6; ++i) {
    uint32_t colour = white;
    if (i == 1 && missions() == 0) colour = focused != 0 ? 0xFF7F7F7F : 0xFF3F3F3F;
    SeDrawText(ctx, base, drawer, field(0xF0 + 4 * i), 1, colour, row_x, row_y, style);
    if (i == 1 && missions() == 2) {  // new missions: the mark, a row down, for this draw only
      auto mark = [&] { return field(0x110); };
      const float y = LoadF32(base, mark() + 0x20);
      StoreF32(base, mark() + 0x20, float(Fadds(y, step)));
      Store32(base, mark() + 0x25C, 1);
      if (focused == 0)
        for (uint32_t c = 0x41; c <= 0x43; ++c) Store8(base, mark() + c, 0x7F);
      G(821FE0D8, mark());
      for (uint32_t c = 0x41; c <= 0x43; ++c) Store8(base, mark() + c, 0xFF);
      Store32(base, mark() + 0x25C, 0);
      StoreF32(base, mark() + 0x20, y);
    }
    row_y = Fadds(step, row_y);
  }
  G(820EB138, field(0x118));

  // One FindChild per field read, as the original.
  auto node = [&](uint32_t name, uint32_t at) { return double(LoadF32(base, FindChild(ctx, base, field(0x108), name) + at)); };
  auto draw = [&](uint32_t text, uint32_t align, double x, double y) {
    SeDrawText(ctx, base, drawer, text, align, 0xFFFFFFFF, x, y, style);
  };
  // The play time.
  constexpr uint32_t k4 = 0x820022DC, k411 = 0x820023E0, k41111 = 0x82005400;  // "0_DUMMY4", "0_DUMMY411", "0_DUMMY41111"
  constexpr uint32_t k41 = 0x820022D0, k4111 = 0x8200333C, k411111 = 0x820057B4;  // "0_DUMMY41", "0_DUMMY4111", "0_DUMMY411111"
  const double time_x = node(k4, kX), time_w = node(k4, kW), time_y = node(k4, kY);
  const double minutes_x = node(k411, kX), seconds_x = node(k41111, kX);
  const double minutes_w = node(k411, kW), seconds_w = node(k41111, kW);
  const double hours_label = node(k41, kX), minutes_label = node(k4111, kX), seconds_label = node(k411111, kX);
  // The place, the characters, the money.
  constexpr uint32_t k42 = 0x820057A8, k422 = 0x8200579C, k421 = 0x82005790, k42211 = 0x82005780;  // "0_DUMMY42", "..422", "..421", "..42211"
  const double place_x = node(k42, kX), place_y = node(k42, kY), place_w = node(k42, kW);
  const double right_x = node(k422, kX), count_y = node(k421, kY), money_y = node(k42211, kY);
  draw(field(0x4C), 0, place_x, place_y);
  const double right = Fadds(right_x, place_w);
  draw(field(0x58), 2, right, place_y);
  draw(field(0x50), 0, place_x, count_y);
  draw(menu + 0x94, 2, right, count_y);
  draw(menu + 0xA4, 2, right, money_y);
  draw(menu + 0xB4, 2, Fadds(time_w, time_x), time_y);
  draw(menu + 0xC4, 2, Fadds(minutes_w, minutes_x), time_y);
  draw(menu + 0xD4, 2, Fadds(seconds_w, seconds_x), time_y);
  draw(field(0x88), 0, hours_label, time_y);
  draw(field(0x8C), 0, minutes_label, time_y);
  draw(field(0x90), 0, seconds_label, time_y);
  // The date.
  constexpr uint32_t k2 = 0x820023F8, k21 = 0x8200263C, k211 = 0x82002630;  // "0_DUMMY2", "0_DUMMY21", "0_DUMMY211"
  constexpr uint32_t k2111 = 0x82002624, k21111 = 0x82005254;               // "0_DUMMY2111", "0_DUMMY21111"
  const double date_x = node(k2, kX), date_y = node(k2, kY);
  const double year_x = node(k21, kX), year_y = node(k21, kY), year_w = node(k21, kW);
  const double label_x = node(k211, kX), label_y = node(k211, kY);
  const double month_x = node(k2111, kX), month_y = node(k2111, kY), month_w = node(k2111, kW);
  const double label2_x = node(k21111, kX), label2_y = node(k21111, kY);
  draw(field(0x5C), 0, date_x, date_y);
  draw(menu + 0x60, 2, Fadds(year_w, year_x), year_y);
  draw(field(0x70), 0, label_x, label_y);
  draw(menu + 0x74, 2, Fadds(month_w, month_x), month_y);
  draw(field(0x84), 0, label2_x, label2_y);
}
// The layer's +0x510 (cleared each frame) and the "new" mark's y, visibility and colour (+0x41..43
// left at FF).
void W_WSMenu_DrawMenu(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({Load32(base, c.r3.u32 + 0x108) + 0x510, 4});
  const uint32_t mark = Load32(base, c.r3.u32 + 0x110);
  w.push_back({mark + 0x20, 4});
  w.push_back({mark + 0x41, 3});
  w.push_back({mark + 0x25C, 4});
}

// ================================================================================================
// WSForge: drawing the Smithy
// ================================================================================================

// The forge's fields used here (offsets from the forge; see screens3's ScFg / ScForgeRow).
namespace SeFg {
constexpr uint32_t kPhase = 0x10, kSelling = 0x18;
constexpr uint32_t kRows = 0x70, kRowSize = 0x114;  // a row's fields, from the row (forge + kRowSize * index):
constexpr uint32_t kId = 0x70, kWorn = 0x74, kFree = 0x78, kName = 0x80, kCharName = 0x84, kStat4 = 0xBC;
constexpr uint32_t kPrice = 0xC0, kColour = 0xF4, kElement = 0x110, kKind = 0x11C, kUnknown = 0x124;
constexpr uint32_t kLevel = 0x178, kGlow = 0x17C, kGlowAlpha = 0x180;
constexpr uint32_t kMode = 0x76284, kSelected = 0x76294, kVisibleRows = 0x762A0, kTopRow = 0x762A4;
constexpr uint32_t kCursorRow = 0x762A8;   // the selected row on screen
constexpr uint32_t kMoneyText = 0x7639C, kRowCount = 0x763BC;
constexpr uint32_t kRowsLayer = 0x76464, kColumnsLayer = 0x76468, kHeaderLayer = 0x76470;
constexpr uint32_t kArrow = 0x768AC;
constexpr uint32_t kAnims = 0x768B4, kAnim = 0x768D4;  // two of each: by mode 0 / others
constexpr uint32_t kPortraitBoard = 0x768FC;
constexpr uint32_t kPortraitsIn = 0x76910, kPortraitsShown = 0x7694C;  // the board slides in / is up
constexpr uint32_t kStatsIn = 0x7690C, kStatsShown = 0x76930;
constexpr uint32_t kMaterialsIn = 0x76918, kMaterialsShown = 0x76934;
constexpr uint32_t kCharsIn = 0x7691C, kCharsShown = 0x76938;
constexpr uint32_t kCharTexture = 0x76950, kCharKeys = 0x76954, kCanEquip = 0x769F8, kPortraits = 41;
constexpr uint32_t kPortrait = 0x76AA0;  // the portrait sprite node: +0x1C/+0x20 x, y, +0x49C texture
constexpr uint32_t kPortraitStep = 0x76AE4;  // x, y between portraits (six a row)
constexpr uint32_t kNewMark = 0x76F44;       // the "new" mark node, +0x1C/+0x20 x, y
constexpr uint32_t kPortraitOrigin = 0x773E8, kPortraitAlpha = 0x773F8;
}  // namespace SeFg

// A UI node's colour (slot 0x54: r, g, b, a) and drawing (slot 0x3C), for the forge's own nodes.
void SeNodeColour(PPCContext& ctx, u8* base, uint32_t node, uint32_t r, uint32_t g, uint32_t b, uint32_t a) {
  CallVirtual(ctx, base, node, 0x54, r, g, b, a);
}

// WSForge_Draw(forge): the Smithy, vtable 82005470 [5]. Phase 1 the list alone; phases 2 and 4..7
// the whole screen: the list, the money (+0x7639C) in the colour of the layer's animation 4, the
// cursor bar, the visible rows from the top row +0x762A4 (forging, mode 0: level icon, element
// sprite, name, price or "--" for the last level / an unknown weapon, the character; the other
// modes: kind icon, name, the "new" mark (new in the inventory, or the row's glow), price, stat,
// worn and free counts), the 41 portraits (six a row; grey for those who can't use the item) unless
// the row is of kind 7, the stat, character and material panels as they are open. Every phase:
// the date header of +0x76470, the button help and the arrow.
void Native_WSForge_Draw(PPCContext& ctx, u8* base) {
  namespace F = SeFg;
  const uint32_t forge = ctx.r3.u32;
  Frame frame(ctx, base, 0xED0);
  const uint32_t number = frame.At(0xA0), free = frame.At(0xB0), price = frame.At(0xC0);
  const uint32_t worn = frame.At(0xD0), stat = frame.At(0xE0);
  const uint32_t portrait = frame.At(0xF0), banner = frame.At(0x530), element = frame.At(0x970);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  auto field = [&](uint32_t at) { return Load32(base, forge + at); };
  auto f32 = [&](uint32_t at) { return double(LoadF32(base, forge + at)); };
  const SeTextStyle style = SeTextNormal(base);
  auto text = [&](uint32_t t, uint32_t align, uint32_t colour, double x, double y) {
    SeDrawText(ctx, base, drawer, t, align, colour, x, y, style);
  };
  constexpr uint32_t kX = 0x1C, kY = 0x20, kW = 0x44, kH = 0x48;
  constexpr uint32_t kDummy = 0x82002270, kDummy1 = 0x8200229C, kDummy2 = 0x820023F8, kDummy3 = 0x82003348;
  const uint32_t phase = field(F::kPhase);
  if (phase == 1) {
    G(8214B388, forge);
  } else if (phase == 2 || (S32(phase) > 3 && S32(phase) <= 7)) {
    G(8214B388, forge);
    const uint32_t mode = field(F::kMode);
    constexpr uint32_t kForge = 0x8200551C;  // "Forge"
    const uint32_t sub = mode == 0 ? kSeName02 : 0x82005640;  // "02" / "04"
    double icon_x = 0, icon_w = 0;
    if (mode == 0) {
      auto icon = [&] { return uint32_t(G(821F5A70, Load32(base, GM(ctx, base) + 0xE8), kForge, kSeName02, 0x82002920)); };  // "0_icon_water"
      icon_x = LoadF32(base, icon() + kX);
      icon_w = LoadF32(base, icon() + kW);
    }
    G(821FDF08, banner);
    G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xA, 0x108, banner, 0);
    const uint32_t emblem = uint32_t(G(821F5A70, Load32(base, GM(ctx, base) + 0xE8), kForge, sub, 0x82005634));  // "0_DUMMY13"
    G(821FE270, emblem, banner);
    G(821FE0D8, emblem);
    Store32(base, emblem + 0x25C, 0);
    const uint32_t layer = SeLayer(ctx, base, kForge, sub);
    const uint32_t box = FindChild(ctx, base, layer, 0x82002404);  // "0_README"
    double row_y = Fsubs(LoadF32(base, box + kY), LoadF32(base, 0x82001664));  // 2 above
    const double box_x = LoadF32(base, box + kX), box_w = LoadF32(base, box + kW), box_h = LoadF32(base, box + kH);
    const uint32_t money = FindChild(ctx, base, layer, 0x82002A34);  // "0_DUMMY7"
    const double money_x = LoadF32(base, money + kX), money_y = LoadF32(base, money + kY), money_w = LoadF32(base, money + kW);
    const uint32_t sword = FindChild(ctx, base, layer, 0x82005124);  // "0_icon_sword"
    const double sword_w = LoadF32(base, sword + kW);
    const double bar_x = Fadds(sword_w, box_x), bar_w = Fsubs(box_w, sword_w);
    const double icon_column = LoadF32(base, sword + kX);
    const double step = SeCeil(ctx, base, Fmuls(box_h, LoadF32(base, 0x82004FC0)));  // nine rows
    const double cursor_y = SeFmadds(SeIntToSingle(S32(field(F::kCursorRow))), step, row_y);
    G(821F59E0, Load32(base, GM(ctx, base) + 0xE8), kForge, sub);
    const uint32_t which = mode == 0 ? 0 : 4;
    const uint32_t anim = uint32_t(G(821F66C8, field(F::kAnims + which), 4));
    Store32(base, forge + F::kAnim + which, anim);
    text(forge + F::kMoneyText, 2, Load32(base, anim + 0x30), Fadds(money_w, money_x), money_y);

    auto node = [&](uint32_t layer_at, uint32_t name, uint32_t at) {
      return double(LoadF32(base, FindChild(ctx, base, field(layer_at), name) + at));
    };
    const double upgrade_name_x = node(F::kRowsLayer, kDummy, kX);
    const double upgrade_price_x = node(F::kRowsLayer, kDummy2, kX), upgrade_price_w = node(F::kRowsLayer, kDummy2, kW);
    const double upgrade_char_x = node(F::kRowsLayer, kDummy3, kX);
    const double name_x = node(F::kColumnsLayer, kDummy, kX);
    const double c1_x = node(F::kColumnsLayer, kDummy1, kX), c1_w = node(F::kColumnsLayer, kDummy1, kW);
    const double c2_x = node(F::kColumnsLayer, kDummy2, kX), c2_w = node(F::kColumnsLayer, kDummy2, kW);
    const double c3_x = node(F::kColumnsLayer, kDummy3, kX), c3_w = node(F::kColumnsLayer, kDummy3, kW);
    const double c4_x = node(F::kColumnsLayer, 0x820054A4, kX), c4_w = node(F::kColumnsLayer, 0x820054A4, kW);  // "0_DUMMY32"
    if (field(F::kRowCount) != 0) {
      ctx.r3.u64 = drawer;
      ctx.r8.u64 = 0xFF643219;
      ctx.r9.u64 = 0x00643219;
      ctx.f1.f64 = mode == 0 ? Fadds(icon_w, icon_x) : bar_x;
      ctx.f2.f64 = cursor_y;
      ctx.f3.f64 = mode == 0 ? Fsubs(bar_w, icon_w) : bar_w;
      ctx.f4.f64 = step;
      CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, 0xF);
    }
    const uint32_t top = field(F::kTopRow);
    G(821FDF08, element);
    const double down = LoadF32(base, 0x82001660);  // 4: the text below the row's top
    if (mode == 0) {  // forging: upgrades of the characters' weapons
      const double sprite_size = LoadF32(base, 0x82000CE0);  // -1: the sprite's own size
      uint32_t row = forge + top * F::kRowSize;
      for (int32_t i = 0; i < S32(field(F::kVisibleRows)); ++i, row += F::kRowSize) {
        const double y = Fadds(row_y, down);
        ctx.r5.u64 = 0;
        ctx.r6.u64 = 0;
        ctx.r7.u64 = Load32(base, row + F::kLevel) + 1;
        ctx.r8.u64 = 0xFFFFFFFF;
        ctx.r9.u64 = 0;
        ctx.f1.f64 = icon_column;
        ctx.f2.f64 = y;
        CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
        const uint32_t sprite = uint32_t(G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 1, Load32(base, row + F::kElement), element, 0));
        ctx.r5.u64 = sprite;
        ctx.r6.u64 = 0xFFFFFFFF;
        ctx.r7.u64 = 0;
        ctx.f1.f64 = icon_x;
        ctx.f2.f64 = y;
        ctx.f3.f64 = ctx.f4.f64 = sprite_size;
        CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
        const uint32_t colour = Load32(base, row + F::kColour);
        text(Load32(base, row + F::kName), 0, colour, upgrade_name_x, y);
        if (field(F::kSelling) == 0) {
          if (S32(Load32(base, row + F::kLevel)) < 9 && Load32(base, row + F::kUnknown) != 1)
            G(820C8758, number, 0x82001838, Load32(base, row + F::kPrice));  // L"%d"
          else
            CallPure(ctx, base, 0x8220B288, sub_8220B288, number, 0x820050B0);  // L"--"
          text(number, 2, Load32(base, row + F::kColour), Fadds(upgrade_price_w, upgrade_price_x), y);
          text(Load32(base, row + F::kCharName), 0, Load32(base, row + F::kColour), upgrade_char_x, y);
        }
        row_y = Fadds(step, row_y);
      }
    } else if (mode < 6) {  // buying, selling, ...
      const double c1 = Fadds(c1_w, c1_x), c2 = Fadds(c2_w, c2_x), c3 = Fadds(c3_w, c3_x), c4 = Fadds(c4_w, c4_x);
      const double mark_left = LoadF32(base, 0x8200111C);  // 30
      uint32_t row = forge + top * F::kRowSize;
      for (int32_t i = 0; i < S32(field(F::kVisibleRows)); ++i, row += F::kRowSize) {
        const double y = Fadds(row_y, down);
        const int32_t id = S32(Load32(base, row + F::kId));
        const int32_t kind = DivW(id, 10000) - DivW(DivW(id, 10000), 10) * 10;
        ctx.r5.u64 = uint32_t(kind);
        ctx.r6.u64 = 0;
        ctx.r7.u64 = 0;
        ctx.r8.u64 = 0xFFFFFFFF;
        ctx.r9.u64 = 0;
        ctx.f1.f64 = icon_column;
        ctx.f2.f64 = y;
        CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
        text(Load32(base, row + F::kName), 0, Load32(base, row + F::kColour), name_x, y);
        if (field(F::kMode) != 5) {
          int32_t alpha = -1;
          if (G(820CA5A8, Load32(base, GM(ctx, base) + 0xC0) + 0x3834, Load32(base, row + F::kId)) != 0) {
            StoreF32(base, forge + F::kNewMark + kX, float(Fsubs(icon_column, mark_left)));
            StoreF32(base, forge + F::kNewMark + kY, float(row_y));
            alpha = 0xFF;
          } else if (Load32(base, row + F::kGlow) != 0) {
            StoreF32(base, forge + F::kNewMark + kY, float(row_y));
            StoreF32(base, forge + F::kNewMark + kX, float(Fsubs(icon_column, mark_left)));
            alpha = int32_t(Load32(base, row + F::kGlowAlpha) & 0xFF);
          }
          if (alpha >= 0) {
            SeNodeColour(ctx, base, forge + F::kNewMark, 0xFF, 0xFF, 0xFF, uint32_t(alpha));
            G(821FE0D8, forge + F::kNewMark);
          }
        }
        G(820C8758, price, 0x82001838, Load32(base, row + F::kPrice));
        G(820C8758, stat, 0x82001838, Load32(base, row + F::kStat4));
        G(820C8758, worn, 0x82001838, Load32(base, row + F::kWorn));
        G(820C8758, free, 0x82001838, Load32(base, row + F::kFree));
        for (const auto& [t, x] : {std::pair{price, c1}, {stat, c2}, {worn, c3}, {free, c4}})
          text(t, 2, Load32(base, row + F::kColour), x, y);
        row_y = Fadds(step, row_y);
      }
    }

    const uint32_t selected = forge + field(F::kSelected) * F::kRowSize;
    if (S32(Load32(base, selected + F::kKind)) != 7 && (field(F::kPortraitsShown) != 0 || field(F::kPortraitsIn) != 0)) {
      G(821FE0D8, field(F::kPortraitBoard));
      G(821FDF08, portrait);
      const uint32_t sprite = forge + F::kPortrait;
      for (int32_t i = 0; i < S32(F::kPortraits); ++i) {
        const int32_t column = i - DivW(i, 6) * 6, line = DivW(i, 6);
        const int32_t origin_x = S32(field(F::kPortraitOrigin)), origin_y = S32(field(F::kPortraitOrigin + 4));
        const int32_t x = Fctiwz(SeFmadds(SeIntToSingle(column), f32(F::kPortraitStep), SeIntToSingle(origin_x)));
        const int32_t y = Fctiwz(SeFmadds(SeIntToSingle(line), f32(F::kPortraitStep + 4), SeIntToSingle(origin_y)));
        StoreF32(base, sprite + kY, float(SeIntToSingle(y)));
        StoreF32(base, sprite + kX, float(SeIntToSingle(x)));
        const uint32_t key = field(F::kCharKeys + 4 * i);
        if (key == 0xFFFFFFFF) {  // nobody: the blank picture
          Store32(base, sprite + 0x49C, field(F::kCharTexture));
        } else {
          G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0, key, portrait, 0);
          G(821FE270, sprite, portrait);
        }
        const uint32_t grey = field(F::kCanEquip + 4 * i) != 0 ? 0xFF : 0x50;
        SeNodeColour(ctx, base, sprite, grey, grey, grey, field(F::kPortraitAlpha) & 0xFF);
        CallVirtual(ctx, base, sprite, 0x3C);
      }
      G(821FDB18, portrait);
    }
    if (S32(field(F::kRowCount)) > 0 && (field(F::kStatsShown) != 0 || field(F::kStatsIn) != 0)) G(8214D620, forge);
    const uint32_t now = field(F::kMode);
    if (now == 0 && (field(F::kCharsShown) != 0 || field(F::kCharsIn) != 0)) {
      G(8214ED80, forge);
    } else if (field(F::kMaterialsShown) != 0 || field(F::kMaterialsIn) != 0) {
      const uint32_t row = forge + field(F::kSelected) * F::kRowSize;
      const bool upgradable = now != 0 || (S32(Load32(base, row + F::kLevel)) < 9 && Load32(base, row + F::kUnknown) == 0);
      if (upgradable && now != 5) G(8214E7D0, forge);
    }
    G(821FDB18, element);
    G(821FDB18, banner);
  }

  // The date.
  G(821FE0D8, FindChild(ctx, base, field(F::kHeaderLayer), 0x8200260C));  // "Group2"
  auto node = [&](uint32_t name, uint32_t at) {
    return double(LoadF32(base, FindChild(ctx, base, field(F::kHeaderLayer), name) + at));
  };
  constexpr uint32_t k21 = 0x8200263C, k211 = 0x82002630, k2111 = 0x82002624, k21111 = 0x82005254;  // "0_DUMMY21".. "0_DUMMY21111"
  const double date_x = node(kDummy2, kX), date_y = node(kDummy2, kY);
  const double year_x = node(k21, kX), year_y = node(k21, kY), year_w = node(k21, kW);
  const double label_x = node(k211, kX), label_y = node(k211, kY);
  const double month_x = node(k2111, kX), month_y = node(k2111, kY), month_w = node(k2111, kW);
  const double label2_x = node(k21111, kX), label2_y = node(k21111, kY);
  text(field(0x44), 0, 0xFFFFFFFF, date_x, date_y);
  text(forge + 0x48, 2, 0xFFFFFFFF, Fadds(year_w, year_x), year_y);
  text(field(0x58), 0, 0xFFFFFFFF, label_x, label_y);
  text(forge + 0x5C, 2, 0xFFFFFFFF, Fadds(month_w, month_x), month_y);
  text(field(0x6C), 0, 0xFFFFFFFF, label2_x, label2_y);
  G(8214F828, forge);
  G(820EB138, field(F::kArrow));
}
// What WSForge_Draw writes itself: the animation it looked up, the "new" mark's position, the
// portrait node's position and blank texture (the colours are the nodes' slot 0x54). The
// "0_DUMMY13" node it hides is found inside (an idempotent store).
void W_WSForge_Draw(std::vector<Range>& w, const PPCContext& c, const u8*) {
  const uint32_t forge = c.r3.u32;
  w.push_back({forge + SeFg::kAnim, 8});
  // What it reads after WSForge_DrawList and the panels ran (unchanged by them as far as known;
  // watched so the replay starts from the same values).
  w.push_back({forge + SeFg::kPhase, 0xC});
  w.push_back({forge + SeFg::kMode, 4});
  w.push_back({forge + SeFg::kSelected, 4});
  w.push_back({forge + SeFg::kVisibleRows, 0xC});
  w.push_back({forge + SeFg::kRowCount, 4});
  w.push_back({forge + 0x7690C, 0x44});  // the panels' flags
  w.push_back({forge + SeFg::kPortrait + 0x1C, 8});
  w.push_back({forge + SeFg::kPortrait + 0x49C, 4});
  w.push_back({forge + SeFg::kNewMark + 0x1C, 8});
}

// ================================================================================================
// WSForge: opening the Smithy
// ================================================================================================

// fctidz as the recompiled code does it (saturating; NaN gives INT64_MIN).
int64_t SeFctidz(double v) {
  if (std::isnan(v)) return INT64_MIN;
  if (v >= 9223372036854775808.0) return INT64_MAX;
  if (v < -9223372036854775808.0) return INT64_MIN;
  return int64_t(v);
}

// WSForge_Open(forge, cursor, phase, from, selling): opens the Smithy (cursor -1: from the menu,
// cursor 0 phase 0 from 1, not selling). Seeds rand with the clock, clears the lists, fetches the
// texts (a random greeting, one of 25 from 10192, copied to +0x77424), the layers of "Forge"
// (+0x76458 "01", +0x76464 "02", +0x76468 "04", +0x7645C "08", +0x76460 "09", +0x7646C "10") and
// "World"/"02" (+0x76470), "Status" "14"/"06" (+0x76860/+0x7685C, the skill text bound to
// "Group6"); the two scroll bars' geometry (+0x762C0.. and +0x762D8..: top + 8, bottom, height,
// thumb, range = bottom - top + height - thumb - 9), the arrows' bases, row steps (+0x768A0 a sixth,
// +0x768A4 a ninth rounded up), the layouts ForgeM/Forge (x3)/ForgeD/ForgeS/ForgeI/ForgeE/ForgeC.uia
// with their animations (+0x768B0..), the sell list and its scroll list (+0x76290, nine rows), the
// portraits' board ("Char": origin, size, six by seven steps), the "new" mark sprite, the smith's
// emblem on four "0_DUMMY7"/"0_DUMMY13" nodes, and the date (+0x34 the months, +0x48 the year,
// +0x5C the month).
void Native_WSForge_Open(PPCContext& ctx, u8* base) {
  namespace F = SeFg;
  const uint32_t forge = ctx.r3.u32;
  const uint32_t cursor = ctx.r4.u32, phase = ctx.r5.u32, from = ctx.r6.u32, selling = ctx.r7.u32;
  Frame frame(ctx, base, 0x570);
  const uint32_t banner = frame.At(0x80);
  auto set = [&](uint32_t at, uint32_t v) { Store32(base, forge + at, v); };
  auto setf = [&](uint32_t at, double v) { StoreF32(base, forge + at, float(v)); };
  auto field = [&](uint32_t at) { return Load32(base, forge + at); };
  auto f32 = [&](uint32_t at) { return double(LoadF32(base, forge + at)); };
  constexpr uint32_t kX = 0x1C, kY = 0x20, kW = 0x44, kH = 0x48;

  CallVirtual(ctx, base, Load32(base, 0x825E7EB8), 0x1C);
  const uint32_t clock = uint32_t(uint64_t(SeFctidz(ctx.f1.f64)));
  G(8220A620, clock % 0xFFFF);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  for (uint32_t i = 0; i < 6; ++i) set(0x763DC + 4 * i, 0);
  G(8214FBD8, forge);
  for (uint32_t at : {0x7686Cu, 0x76870u, 0x76864u, 0x76878u, 0x76868u}) set(at, 0);
  for (uint32_t i = 0; i < 6; ++i) {
    set(0x762F4 + 4 * i, Text(ctx, base, texts, 0x273D + i));
    const int32_t r = S32(uint32_t(G(8220A650)));
    const uint32_t greeting = Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), uint32_t(r - DivW(r, 25) * 25 + 0x27D0));
    set(0x762F0, greeting);
    CallPure(ctx, base, 0x8220B288, sub_8220B288, forge + 0x77424, greeting);
  }
  constexpr std::pair<uint32_t, uint32_t> kTexts1[] = {{0x30, 0x2766},   {0x76320, 0x2719}, {0x76324, 0x271A},
                                                       {0x76328, 0x7D1}, {0x7632C, 0x7DE},  {0x7631C, 0x7DF}};
  for (const auto& [at, id] : kTexts1) set(at, Text(ctx, base, texts, id));
  for (uint32_t i = 0; i < 6; ++i) set(0x76428 + 4 * i, Text(ctx, base, texts, 0x272F + i));
  constexpr std::pair<uint32_t, uint32_t> kTexts2[] = {{0x76444, 0x7DC}, {0x76448, 0x7DD}, {0x44, 0x27B8},
                                                       {0x58, 0x27B9},   {0x6C, 0x27BA},    {0x7681C, 0x2727},
                                                       {0x76820, 0x2728}};
  for (const auto& [at, id] : kTexts2) set(at, Text(ctx, base, texts, id));
  for (uint32_t i = 0; i < 14; ++i) set(0x76824 + 4 * i, Text(ctx, base, texts, 0x1F42 + i));

  constexpr uint32_t kStatus = 0x820051E8, kForge = 0x8200551C;  // "Status", "Forge"
  set(0x76860, SeLayer(ctx, base, kStatus, 0x82002410));          // "14"
  const uint32_t group6 = FindChild(ctx, base, field(0x76860), 0x82002A48);  // "Group6"
  set(0x7685C, SeLayer(ctx, base, kStatus, 0x820026FC));          // "06"
  G(820EEEA0, forge + 0x764A0);
  G(820EEBB0, forge + 0x764A0, group6);
  const uint32_t months = uint32_t(G(820C8B18, texts));
  Store32(base, frame.At(0x50), months);
  Store32(base, frame.At(0x58), 0x82001838);
  G(820C8758, forge + 0x34, 0x82001838, months);  // L"%d"

  set(0x76458, SeLayer(ctx, base, kForge, kSeName01));
  Store32(base, FindChild(ctx, base, field(0x76458), 0x82005694) + 0x25C, 0);  // "other_05" hidden
  set(F::kRowsLayer, SeLayer(ctx, base, kForge, kSeName02));
  set(F::kColumnsLayer, SeLayer(ctx, base, kForge, 0x82005640));  // "04"
  set(0x7645C, SeLayer(ctx, base, kForge, 0x820052F0));           // "08"
  Store32(base, frame.At(0x70), forge + 0x76460);
  set(0x76460, SeLayer(ctx, base, kForge, 0x820051E4));  // "09"
  Store32(base, frame.At(0x60), forge + 0x7646C);
  set(0x7646C, SeLayer(ctx, base, kForge, 0x82004E4C));  // "10"
  set(F::kHeaderLayer, SeLayer(ctx, base, kSeWorld, kSeName02));

  // The scroll bars of the two lists.
  const double eight = LoadF32(base, 0x82004FEC), nine = LoadF32(base, 0x82001BBC);
  auto scrollbar = [&](uint32_t layer_at, uint32_t out) {
    auto find = [&](uint32_t name) { return FindChild(ctx, base, field(layer_at), name); };
    setf(out, Fadds(LoadF32(base, find(0x82004FF0) + kY), eight));  // "botton_scrollbar": top
    setf(out + 4, LoadF32(base, find(0x82004FD8) + kY));            // "botton_scrollbar1": bottom
    setf(out + 8, LoadF32(base, find(0x82004FD8) + kH));            //   height
    const double thumb = LoadF32(base, find(0x82004F9C) + kH);      // "botton_scroll"
    setf(out + 0x10, thumb);
    setf(out + 0x14, Fsubs(Fsubs(Fadds(Fsubs(f32(out + 4), f32(out)), f32(out + 8)), thumb), nine));
  };
  scrollbar(F::kRowsLayer, 0x762C0);
  scrollbar(F::kColumnsLayer, 0x762D8);
  Store32(base, FindChild(ctx, base, field(0x7685C), 0x820054BC) + 0x25C, 1);  // "Group41"
  Store32(base, FindChild(ctx, base, field(0x7685C), 0x82004D38) + 0x25C, 1);  // "Group31"
  for (uint32_t at : {0x76874u, 0x76904u, 0x76918u, 0x76920u, 0x76908u, 0x76934u, 0x76938u, 0x7691Cu, 0x76914u, 0x7693Cu})
    set(at, 0);

  constexpr uint32_t kArrowNode = 0x82004FD0, kReadme = 0x82002404;  // "Arrow", "0_README"
  const uint32_t arrow1 = FindChild(ctx, base, field(0x76458), kArrowNode);
  set(0x76884, arrow1);
  setf(0x76888, LoadF32(base, arrow1 + kX));
  setf(0x7688C, LoadF32(base, arrow1 + kY));
  setf(0x768A0, Fmuls(LoadF32(base, FindChild(ctx, base, field(0x76458), kReadme) + kH), LoadF32(base, 0x820054B8)));  // 1/6
  const uint32_t arrow2 = FindChild(ctx, base, field(F::kRowsLayer), kArrowNode);
  setf(0x76890, LoadF32(base, arrow2 + kX));
  setf(0x76894, LoadF32(base, arrow2 + kY));
  const uint32_t rows_box = FindChild(ctx, base, field(F::kRowsLayer), kReadme);
  setf(0x768A4, SeCeil(ctx, base, Fmuls(LoadF32(base, rows_box + kH), LoadF32(base, 0x82004FC0))));  // 1/9
  const double zero = LoadF32(base, kSeFloat0);
  set(F::kArrow, Load32(base, GM(ctx, base) + 0x10C));
  SeArrowF(ctx, base, 0x821602B8, sub_821602B8, field(F::kArrow), {zero});

  // The layouts and their animations.
  constexpr uint32_t kForgeUia = 0x8200567C;  // "Forge.uia"
  CallVirtual(ctx, base, field(0x76458), 0x24, 0x82005688);  // "ForgeM.uia"
  set(0x768B0, Load32(base, field(0x76458) + 0x770));
  set(0x768D0, uint32_t(G(821F66C8, field(0x768B0), 1)));
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t layer_at = i == 0 ? F::kRowsLayer : F::kColumnsLayer;
    Store32(base, field(layer_at) + 0x510, 0);
    CallVirtual(ctx, base, field(layer_at), 0x24, kForgeUia);
    set(0x768E4 + 4 * i, 2);
    set(F::kAnims + 4 * i, Load32(base, field(layer_at) + 0x770));
    set(F::kAnim + 4 * i, uint32_t(G(821F66C8, field(F::kAnims + 4 * i), 2)));
  }
  CallVirtual(ctx, base, SeLayer(ctx, base, kForge, 0x8200347C), 0x24, kForgeUia);  // "12"
  constexpr uint32_t kBoard = 0x8200562C;  // "Board"
  set(0x768F4, FindChild(ctx, base, field(F::kRowsLayer), kBoard));
  set(0x768F8, FindChild(ctx, base, field(F::kColumnsLayer), kBoard));
  set(F::kStatsShown, 0);
  CallVirtual(ctx, base, field(0x7685C), 0x24, 0x82005458);  // "ForgeD.uia"
  set(0x768BC, Load32(base, field(0x7685C) + 0x770));
  CallVirtual(ctx, base, field(0x76860), 0x24, 0x8200544C);  // "ForgeS.uia"
  set(0x768C4, Load32(base, field(0x76860) + 0x770));
  // UIAnimList_SetTime(list, name, 0) and UIAnimList_Step(list, name, forwards, 0): the start.
  auto rewind = [&](uint32_t anims, uint32_t name) {
    ctx.r3.u64 = anims;
    ctx.r5.u64 = name;
    ctx.f1.f64 = zero;
    CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
    ctx.r3.u64 = anims;
    ctx.r5.u64 = name;
    ctx.r6.u64 = 0;
    ctx.f1.f64 = zero;
    CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1);
  };
  constexpr uint32_t kGroup = 0x82001F28;  // "Group"
  const uint32_t items = SeLayer(ctx, base, kForge, 0x820026FC);  // "06"
  CallVirtual(ctx, base, items, 0x24, 0x82005670);                // "ForgeI.uia"
  set(0x768C8, Load32(base, items + 0x770));
  rewind(field(0x768C8), kGroup);
  const uint32_t elements = SeLayer(ctx, base, kForge, 0x82004ECC);  // "11"
  CallVirtual(ctx, base, elements, 0x24, 0x82005664);                // "ForgeE.uia"
  set(0x768CC, Load32(base, elements + 0x770));
  rewind(field(0x768CC), kGroup);
  const uint32_t arrow3 = FindChild(ctx, base, elements, kArrowNode);
  set(0x76948, arrow3);
  setf(0x76898, LoadF32(base, arrow3 + kX));
  setf(0x7689C, LoadF32(base, arrow3 + kY));
  const double water1 = LoadF32(base, FindChild(ctx, base, elements, 0x82005580) + kX);  // "0_icon_water1"
  setf(0x768A8, Fsubs(water1, LoadF32(base, FindChild(ctx, base, elements, 0x82002920) + kX)));  // "0_icon_water"
  set(0x76900, 1);
  G(82149C28, forge);
  if (const uint32_t count = field(F::kRowCount); count != 0) G(8212F4A0, forge + 0x76290, count, 0, 9, 0);
  set(0x76924, 1);
  rewind(field(F::kAnims), kBoard);
  G(82148CC0, forge);

  // The portraits' board.
  const uint32_t chars = SeLayer(ctx, base, kForge, 0x820033CC);  // "13"
  CallVirtual(ctx, base, chars, 0x24, 0x82005658);                // "ForgeC.uia"
  set(0x768C0, Load32(base, chars + 0x770));
  constexpr uint32_t kCharBoard = 0x82005620;  // "CharBoard"
  rewind(field(0x768C0), kCharBoard);
  const uint32_t slide = uint32_t(G(821F66C8, field(0x768C0), 1));
  set(0x768DC, slide);
  set(F::kPortraitsIn, 0);
  set(F::kPortraitAlpha, Load8(base, slide + 0x30));
  set(F::kPortraitsShown, 0);
  set(F::kPortraitBoard, FindChild(ctx, base, chars, kCharBoard));
  set(0x76A9C, FindChild(ctx, base, chars, 0x82005650));  // "Char"
  auto node_int = [&](uint32_t at, uint32_t out) { set(out, uint32_t(Fctiwz(LoadF32(base, field(0x76A9C) + at)))); };
  node_int(kX, F::kPortraitOrigin);
  node_int(kY, F::kPortraitOrigin + 4);
  node_int(kW, F::kPortraitOrigin + 8);
  node_int(kH, F::kPortraitOrigin + 0xC);
  const double one = LoadF32(base, 0x82000CEC);
  // A sprite node's texture rectangle +0x46C..+0x478: u0, v0 0, u1, v1 1.
  auto full_texture = [&](uint32_t node, bool v_first) {
    if (v_first) {
      StoreF32(base, node + 0x474, float(one));
      StoreF32(base, node + 0x470, float(zero));
      StoreF32(base, node + 0x46C, float(zero));
    } else {
      StoreF32(base, node + 0x46C, float(zero));
      StoreF32(base, node + 0x470, float(zero));
      StoreF32(base, node + 0x474, float(one));
    }
    StoreF32(base, node + 0x478, float(one));
  };
  const uint32_t sprite = forge + F::kPortrait;
  full_texture(sprite, true);
  setf(F::kPortraitStep, SeIntToSingle(DivW(S32(field(F::kPortraitOrigin + 8)), 6)));
  setf(F::kPortraitStep + 4, SeIntToSingle(DivW(S32(field(F::kPortraitOrigin + 0xC)), 7)));
  SeNodeColour(ctx, base, sprite, 0xFF, 0xFF, 0xFF, 0xFF);
  setf(F::kPortrait + 0x24, LoadF32(base, 0x82001120));  // 0.1
  set(F::kPortrait + 0x25C, 1);
  // The "new" mark: 39 x 21, 0.2.
  const uint32_t mark = forge + F::kNewMark;
  full_texture(mark, false);
  setf(F::kNewMark + kW, LoadF32(base, 0x8200564C));
  setf(F::kNewMark + kH, LoadF32(base, 0x82002CE0));
  SeNodeColour(ctx, base, mark, 0xFF, 0xFF, 0xFF, 0xFF);
  setf(F::kNewMark + 0x24, LoadF32(base, 0x82000E88));
  set(F::kNewMark + 0x25C, 1);
  const uint32_t data = uint32_t(G(822020E0, field(0x76458), kSeName01));
  G(821FE270, mark, uint32_t(G(82201080, data, 0x82005644)));  // "new_01"

  // The smith's emblem.
  G(821FDF08, banner);
  G(820DCF08, Load32(base, GM(ctx, base) + 0x114), 0xA, 0x108, banner, 0);
  set(0x7648C, FindChild(ctx, base, field(0x76458), 0x82002A34));  // "0_DUMMY7"
  G(821FE270, field(0x7648C), banner);
  constexpr uint32_t kDummy13 = 0x82005634;  // "0_DUMMY13"
  for (uint32_t at : {0x7645Cu, 0x76460u, 0x7646Cu}) G(821FE270, FindChild(ctx, base, field(at), kDummy13), banner);

  if (cursor == 0xFFFFFFFF) {  // from the menu
    set(0x7644C, 6);
    G(8212F320, forge + 0x76280, 6, 0);
    set(F::kPhase, 0);
    set(0x14, 1);
    set(F::kSelling, 0);
  } else {
    G(8212F320, forge + 0x76280, 6, cursor);
    set(F::kPhase, phase);
    set(0x14, from);
    set(F::kSelling, selling);
  }
  const int32_t m = S32(months);
  G(820C8758, forge + 0x48, 0x82001838, DivW(m, 12) + 1000);
  set(0x58, Text(ctx, base, texts, 0x27B9));
  G(820C8758, forge + 0x5C, 0x82001838, (m - 1) - DivW(m - 1, 12) * 12 + 1);
  set(0x6C, Text(ctx, base, texts, 0x27BA));
  set(0x77624, 0);
  setf(0x77628, zero);
  G(821FDB18, banner);
}
// What WSForge_Open writes itself, and what it reads back after writing it or after a callee
// changed it (the row count, the portrait origin). The strings are swprintf's / wcscpy's; the
// nodes it shows or hides are found inside (idempotent stores).
void W_WSForge_Open(std::vector<Range>& w, const PPCContext& c, const u8*) {
  const uint32_t f = c.r3.u32;
  for (const auto& [at, size] : std::initializer_list<std::pair<uint32_t, uint32_t>>{
           {0x10, 0xC},     {0x30, 4},       {0x44, 4},       {0x58, 4},       {0x6C, 4},
           {0x762C0, 0xC},  {0x762D0, 0x10}, {0x762E8, 0x24}, {0x7631C, 0x14}, {0x763BC, 4},
           {0x763DC, 0x18}, {0x76428, 0x18}, {0x76444, 0xC},  {0x76458, 0x1C}, {0x7648C, 4},
           {0x7681C, 0x60}, {0x76884, 0x68}, {0x768F4, 0x18}, {0x76910, 0x18}, {0x76930, 0x10},
           {0x76948, 8},    {0x76A9C, 4},    {0x76AC4, 4},    {0x76AE4, 8},    {0x76CFC, 4},
           {0x76F0C, 0x10}, {0x76F68, 4},    {0x76F88, 8},    {0x771A0, 4},    {0x773B0, 0x10},
           {0x773E8, 0x14}, {0x77624, 8}})
    w.push_back({f + at, size});
}
