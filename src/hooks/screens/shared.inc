// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The shared screens (8215FA28..82168B08): the debug dialogue viewer (DialogRenditionStage), the
// load and save file lists, the mission detail, the option menu and the storage-device check
// (SLCheckDevice) with its character table. The load list and the save list are the same code
// with their fields moved; one body serves both through a table of offsets (FileListLayout).

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C70E0)  // Input_IsPressed(input, button, 0)
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id): a wide string
SF3_GUEST(sub_820C9848)  // PlaceName(text table, area, place): a wide string
SF3_GUEST(sub_820D1A60)  // CharStatus_Order(status): the character's place in the roster
SF3_GUEST(sub_820D53F8)  // DialogScenarioManager_IsFinished(manager)
SF3_GUEST(sub_820D55E8)  // DialogScenarioManager_Draw(manager)
SF3_GUEST(sub_820D76E8)  // MsgBox_SetSelected(box, index)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, 0, character id, binding, 0)
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw(bar, entries, count)
SF3_GUEST(sub_820D8A90)  // MsgBoxManager_Draw(manager)
SF3_GUEST(sub_820D8D38)  // MsgBoxManager_OpenV(manager, choices, texts, callback, owner, title): the box
SF3_GUEST(sub_820FC558)  // (vector, capacity): reserves a pointer vector
SF3_GUEST(sub_82123970)  // SkillXml_Name(xml): its root node
SF3_GUEST(sub_82123988)  // SkillXml_FindChild(children, name)
SF3_GUEST(sub_821239A0)  // SkillXml_Children(node)
SF3_GUEST(sub_821235C8)  // TypedValue_Int(value)
SF3_GUEST(sub_82144310)  // Sf3_ReleaseAndFree(object)
SF3_GUEST(sub_82159520)  // (singleton init, Singleton.h)
SF3_GUEST(sub_8215FB68)  // DialogRenditionStage_LoadScenarioList(stage)
SF3_GUEST(sub_821617D0)  // LoadFileList_GetProgressText(list, chapter)
SF3_GUEST(sub_821628B0)  // LoadFileList_GetInstance()
SF3_GUEST(sub_82166708)  // SaveFileList_GetProgressText(list, chapter)
SF3_GUEST(sub_821670F8)  // SaveFileList_GetInstance()
SF3_GUEST(sub_821684F8)  // SLCheckDevice_ReturnToCaller(node)
SF3_GUEST(sub_82168478)  // SLCheckDevice_OpenFileList(node)
SF3_GUEST(sub_821752D0)  // StateMachine_Update(node, f1 dt)
SF3_GUEST(sub_821753A0)  // StateNode_AddChild(node, child)
SF3_GUEST(sub_821753D8)  // StateNode_Constructor(node)
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7, r8, f1-f8 position, size, colour)
SF3_GUEST(sub_8217E160)  // Sf3Audio_GetManager(): really the storage manager [825E2838]
SF3_GUEST(sub_8217E320)  // (storage: XShowDeviceSelectorUI(manager, user, content type, flags))
SF3_GUEST(sub_8217E3A0)  // (storage: XContentGetDeviceState(manager): nonzero once a device is ready)
SF3_GUEST(sub_8217E3E0)  // (storage: whether the user has a device (manager, user))
SF3_GUEST(sub_8217A780)  // (wait on a handle: nonzero once signalled)
SF3_GUEST(sub_821F59E0)  // UILayer_Show(scene, layer, sub-layer)
SF3_GUEST(sub_821F5A70)  // UILayer_FindNode(scene, layer, sub-layer, node name): the node
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scene, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821FE2C8)  // UINode_SetFrame(node, frame)
SF3_GUEST(sub_82201080)  // (node clone: second step (clone, parent's +0x15C))
SF3_GUEST(sub_82201DF8)  // UINode_SetTime(node, f1 time)
SF3_GUEST(sub_822020E0)  // (node clone: first step (layer, name))
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDE20)  // UITexture_Set(binding, texture)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE270)  // UINode_SetTexture(node, binding)
SF3_GUEST(sub_821FEF70)  // (XML child iterator: init)
SF3_GUEST(sub_821FEF90)  // (XML child iterator: start on a node; its count at +0x10)
SF3_GUEST(sub_821FF078)  // (XML child iterator: the next value)
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_823A73A8)  // EmptyFunction (the iterator's destructor)
SF3_GUEST(sub_820C9368)  // CharName(text table, character id): a wide string
SF3_GUEST(sub_820C9700)  // (text table, id): a wide string (the mission's client name)
SF3_GUEST(sub_820D3908)  // (mission table, id, value): a wide string for the mission detail
SF3_GUEST(sub_8212F340)  // (option menu's layout +0x114, f1 dt): steps its animation
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_82161148)  // LoadFileList_MoveCursor(list)
SF3_GUEST(sub_82161788)  // LoadFileList_ReturnToCaller(list)
SF3_GUEST(sub_821618A0)  // LoadFileList_FormatSlotText(list, slot, save)
SF3_GUEST(sub_82163430)  // OptionMenu_ReturnToCaller(menu)
SF3_GUEST(sub_82168458)  // SLCheckDevice_SetState(node, state, 1)
SF3_GUEST(sub_821681C8)  // SLCharTable_IndexOf(id)
SF3_GUEST(sub_82174418)  // (the game state [825E2340], chapter): starts the loaded game
SF3_GUEST(sub_82178838)  // (text measure: r3 drawer, r4 text, f1/f2 scale): the width in f1
SF3_GUEST(sub_821789F8)  // (wrapped text draw: r3 drawer, r6 text, r7 colour, f1-f8, two stack words)
SF3_GUEST(sub_8217D828)  // Sf3Audio_SetBgmVolume(manager, volume)
SF3_GUEST(sub_8217E4F0)  // (storage: start enumerating (manager, user, 0))
SF3_GUEST(sub_8217E6D0)  // (storage: enumerated content's display name (manager, index))
SF3_GUEST(sub_8217E6F8)  // (storage: enumerated content's file name (manager, index))
SF3_GUEST(sub_8217E720)  // Storage_ReadFile(manager, user, content, out, size in/out, 0)
SF3_GUEST(sub_82180468)  // XUserWriteProfileSettings wrapper (manager, user, setting, 1, data, size, 0)
SF3_GUEST(sub_821F66C8)  // (scene, 2): plays the layer's animation
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node)
SF3_GUEST(sub_821FF158)  // UIAnimObject_Step(anim): nonzero while still moving
SF3_GUEST(sub_8220A910)  // memcpy
#undef SF3_GUEST

namespace {

constexpr uint32_t kGlobalManager = 0x825E16E0;  // what GlobalManager_Get returns
constexpr uint32_t kShF1toF8 = 0xFF;             // f1-f8 for CallSet
constexpr uint32_t kCharTable = 0x825C0910;      // the 41 character ids of the file screens

uint32_t GM(PPCContext& ctx, u8* base) { return uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)); }

uint32_t Text(PPCContext& ctx, u8* base, uint32_t table, uint32_t id) { return uint32_t(G(820C9770, table, id)); }
// The text drawer 821788B8: `text` at (x, y), scale 1, size 5000, the two last floats 0.
void DrawText5000(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, double x, double y) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = 0;
  ctx.r8.u64 = uint64_t(int64_t(-1));
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CEC);  // 1
  ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);  // 5000
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, 0x82000CDC);  // 0
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, kShF1toF8);
}

// fctiwz as the recompiled code does it (saturating; NaN gives INT_MIN).
int32_t ShFctiwz(double v) {
  if (std::isnan(v)) return INT32_MIN;
  if (v >= 2147483648.0) return INT32_MAX;
  if (v < -2147483648.0) return INT32_MIN;
  return int32_t(v);
}
// fadds / fsubs / fmuls: the double result rounded to single.
double Fadds(double a, double b) { return double(float(a + b)); }
double Fsubs(double a, double b) { return double(float(a - b)); }
double Fmuls(double a, double b) { return double(float(a * b)); }

void W_SharedNothing(std::vector<Range>&, const PPCContext&, const u8*) {}

// ================================================================================================
// DialogRenditionStage (debug dialogue viewer, 0x24 bytes): +0x10 the ids, +0x14 their count,
// +0x18 the capacity, +0x1C the current index, +0x20 the message box.
// ================================================================================================

// DialogRenditionStage_LoadScenarioList(stage): loads DIALOG\ScenarioList.txt through the
// resource manager (slot 0x50), walks <List><Table> and appends each value to the id vector while
// it has room, then gives the file back (slot 0x54).
void Native_DialogRenditionStage_LoadScenarioList(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0xA0);
  const uint32_t it = frame.At(0x50);
  const uint32_t file = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x50, 0x82005DBC));
  uint32_t node = uint32_t(CallPure(ctx, base, 0x82123970, sub_82123970, file));
  node = uint32_t(CallPure(ctx, base, 0x821239A0, sub_821239A0, node));
  node = uint32_t(CallPure(ctx, base, 0x82123988, sub_82123988, node, 0x82001AE0));  // L"List"
  node = uint32_t(CallPure(ctx, base, 0x821239A0, sub_821239A0, node));
  const uint32_t table = uint32_t(CallPure(ctx, base, 0x82123988, sub_82123988, node, 0x820018E4));  // L"Table"
  G(821FEF70, it);
  G(821FEF90, it, table);
  for (int32_t i = 0; i < S32(Load32(base, it + 0x10)); ++i) {
    const uint32_t value = uint32_t(G(821FF078, it));
    const uint32_t id = uint32_t(CallPure(ctx, base, 0x821235C8, sub_821235C8, value));
    const int32_t count = S32(Load32(base, stage + 0x14));
    if (count < S32(Load32(base, stage + 0x18))) {
      Store32(base, Load32(base, stage + 0x10) + uint32_t(count) * 4, id);
      Store32(base, stage + 0x14, Load32(base, stage + 0x14) + 1);
    }
  }
  CallVirtual(ctx, base, Load32(base, kResources), 0x54, file);
  G(823A73A8, it);
}
void W_DialogRenditionStage(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t stage = c.r3.u32;
  w.push_back({stage, 0x24});
  w.push_back({Load32(base, stage + 0x10), Load32(base, stage + 0x18) * 4});
}

// DialogRenditionStage_Init(stage): the singleton setup, then waits for the handle at [825E17F8]
// (busy, as the original), loads the id list and sets the dialogue manager's +0x10F0 to 3.
void Native_DialogRenditionStage_Init(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  G(82159520, stage);
  while (uint32_t(G(8217A780, Load32(base, 0x825E17F8))) == 0) {
  }
  G(8215FB68, stage);
  Store32(base, Load32(base, GM(ctx, base) + 0xF0) + 0x10F0, 3);
}
void W_DialogRenditionStage_Init(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  W_DialogRenditionStage(w, c, base);
  w.push_back({Load32(base, kGlobalManager + 0xF0) + 0x10F0, 4});
}

// DialogRenditionStage_Draw(stage): draws the dialogue, then the debug line "Current: %d, Next: %d"
// (the id at +0x1C, or 0 before the first; the next one, wrapping round) and, while the dialogue
// runs, "%s, Ratio: %d/%d, Dialog ID: %d" (line +0xD54 + 1 of the scenario's +0x1C lines and the
// line's id), at (30, 30), size 5000, then the message boxes.
void Native_DialogRenditionStage_Draw(PPCContext& ctx, u8* base) {
  const uint32_t stage = ctx.r3.u32;
  Frame frame(ctx, base, 0x290);
  const uint32_t text = frame.At(0x70);
  const uint32_t manager = Load32(base, GM(ctx, base) + 0xF0);
  const uint32_t scenario = Load32(base, Load32(base, GM(ctx, base) + 0xF0) + 0xD50);
  G(820D55E8, Load32(base, GM(ctx, base) + 0xF0));
  const int32_t index = S32(Load32(base, stage + 0x1C));
  const uint32_t current = index >= 0 ? Load32(base, Load32(base, stage + 0x10) + uint32_t(index) * 4) : 0;
  int32_t next = index + 1;
  if (next >= S32(Load32(base, stage + 0x14))) next = 0;
  G(820C8758, text, 0x82005D90, current, Load32(base, Load32(base, stage + 0x10) + uint32_t(next) * 4));
  if (uint32_t(G(820D53F8, manager)) == 0) {
    const uint32_t line = Load32(base, manager + 0xD54);
    const uint32_t id = scenario ? Load32(base, Load32(base, scenario + 0x18) + line * 0x28) : 0;
    const uint32_t lines = scenario ? Load32(base, scenario + 0x1C) : 0;
    G(820C8758, text, 0x82005D50, text, line + 1, lines, id);
  }
  const double at = LoadF32(base, 0x8200111C);  // 30
  DrawText5000(ctx, base, Load32(base, GM(ctx, base) + 4), text, at, at);
  G(820D8A90, Load32(base, GM(ctx, base) + 0xF8));
}

// ================================================================================================
// The load list (LoadFileList, [825E2200]) and the save list (SaveFileList, [825E220C]): the same
// code, the save list's fields mostly 0x10 further on.
// ================================================================================================

struct FileListLayout {
  uint32_t global;          // the singleton's pointer
  uint32_t icons;           // the five slot icons (textures)
  uint32_t panel_texture;   // one more texture
  uint32_t nodes;           // three nodes whose +0x49C is cleared on release
  uint32_t slot_texts;      // the first slot's texts (0x27C bytes per slot)
  uint32_t year_label, month_label, time_label;  // wide strings
  uint32_t get_progress_text;                     // the list's GetProgressText
  GuestFn get_progress_text_fn;
  uint32_t cursor;      // the selected slot, 0..4
  uint32_t scene;       // the Global UI scene
  uint32_t icon_node;   // the node that shows the selected slot's icon
};
const FileListLayout kLoadList = {0x825E2200, 0x78, 0x3C0, 0x38, 0x9F0, 0x12B58, 0x12B60, 0x12B40,
                                  0x821617D0, sub_821617D0, 0x88C, 0x30, 0x40};
const FileListLayout kSaveList = {0x825E220C, 0x88, 0x3D0, 0x48, 0xA00, 0x4D08, 0x4D10, 0x4CE4,
                                  0x82166708, sub_82166708, 0x89C, 0x40, 0x50};

// X_FormatSlotText(list, slot, save): the slot's texts from a save block: the year (1000 + month
// count / 12, from +4, counted from 1) and the month, the place name (bytes 0 and 1), the
// progress text (chapter +0x1478) and the play time (+0xC seconds) as hours:minutes, the hours
// three wide once past 99.
void FileList_FormatSlotText(PPCContext& ctx, u8* base, const FileListLayout& l) {
  const uint32_t list = ctx.r3.u32, slot = ctx.r4.u32, save = ctx.r5.u32;
  Frame frame(ctx, base, 0x90);
  int32_t months = int32_t(int16_t(Load16(base, save + 4))) - 1;
  if (months < 0) months = 0;
  const uint32_t text = list + l.slot_texts + slot * 0x27C;
  G(820C8758, text, 0x82005F30, Load32(base, list + l.year_label), DivW(months, 12) + 1000);  // L"%s%d"
  G(820C8758, text + 0x28, 0x82005F30, Load32(base, list + l.month_label), months - DivW(months, 12) * 12 + 1);
  const uint32_t place = uint32_t(G(820C9848, Load32(base, GM(ctx, base) + 0xC0), int32_t(int8_t(base[save])),
                                    int32_t(int8_t(base[save + 1]))));
  G(820C8758, text + 0x3C, 0x82002350, place);
  const uint32_t progress = uint32_t(CallG(ctx, base, l.get_progress_text, l.get_progress_text_fn, list,
                                           int32_t(int16_t(Load16(base, save + 0x1478)))));
  G(820C8758, text + 0xB0, 0x82002350, progress);
  const int32_t seconds = S32(Load32(base, save + 0xC));
  const int32_t hours = DivW(seconds, 3600);
  const uint32_t format = hours > 99 ? 0x82005F18 : 0x82005EFC;  // L"%s %3d:%02d" : L"%s %02d:%02d"
  G(820C8758, text + 0xF0, format, Load32(base, list + l.time_label), hours, DivW(seconds - hours * 3600, 60));
}
void Native_LoadFileList_FormatSlotText(PPCContext& ctx, u8* base) { FileList_FormatSlotText(ctx, base, kLoadList); }
void Native_SaveFileList_FormatSlotText(PPCContext& ctx, u8* base) { FileList_FormatSlotText(ctx, base, kSaveList); }
template <uint32_t Texts>
void W_FileList_SlotText(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + Texts + c.r4.u32 * 0x27C, 0x27C});
}

// X_MoveCursor(list): up or down (Input_IsPressed 0xC / 0xD, mode 3) moves the cursor over the five
// slots, wrapping round, with the cursor sound; for a cursor 0..4 it first switches the highlight
// groups of the SL15 and SL16 panels (+0x25C of each: the two "on" groups get 1, the two "off"
// ones 0, in the order of the tables below). Then the icon node shows the new slot's icon (a
// texture binding on the stack) or, without one, its +0x49C is cleared.
void FileList_MoveCursor(PPCContext& ctx, u8* base, const FileListLayout& l) {
  constexpr uint32_t kGroup[7] = {0, 0x8200274C, 0x8200260C, 0x82002604, 0x82002A50, 0x82002808, 0x82002A48};
  // Per old cursor: SL15 on, SL15 off, SL16 off, SL16 on (group numbers).
  constexpr uint8_t kUp[5][4] = {{2, 6, 5, 4}, {3, 2, 1, 5}, {4, 3, 2, 1}, {5, 4, 3, 2}, {6, 5, 4, 3}};
  constexpr uint8_t kDown[5][4] = {{2, 3, 5, 1}, {3, 4, 1, 2}, {4, 5, 2, 3}, {5, 6, 3, 4}, {6, 2, 4, 5}};
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x4C0);
  const uint32_t binding = frame.At(0x50);
  const uint32_t input = Load32(base, GM(ctx, base));
  auto set = [&](uint32_t panel, uint32_t group, uint32_t on) {
    const uint32_t node = uint32_t(G(821F5A70, Load32(base, list + l.scene), 0x82000B38, panel, kGroup[group]));
    Store32(base, node + 0x25C, on);
  };
  auto highlight = [&](const uint8_t (&table)[5][4]) {
    const uint32_t cursor = Load32(base, list + l.cursor);
    if (cursor >= 5) return;
    set(0x82005EF4, table[cursor][0], 1);  // "SL15"
    set(0x82005EF4, table[cursor][1], 0);
    set(0x82005EEC, table[cursor][2], 0);  // "SL16"
    set(0x82005EEC, table[cursor][3], 1);
  };
  if (uint32_t(G(820C70E0, input, 0xC, 3)) != 0) {
    PlayCue(ctx, base, kCueCursor);
    highlight(kUp);
    const int32_t cursor = S32(Load32(base, list + l.cursor)) - 1;
    Store32(base, list + l.cursor, uint32_t(cursor < 0 ? 4 : cursor));
  } else if (uint32_t(G(820C70E0, input, 0xD, 3)) != 0) {
    PlayCue(ctx, base, kCueCursor);
    highlight(kDown);
    const int32_t cursor = S32(Load32(base, list + l.cursor)) + 1;
    Store32(base, list + l.cursor, uint32_t(cursor > 4 ? 0 : cursor));
  } else {
    return;
  }
  const uint32_t icons = list + l.icons;
  if (Load32(base, icons + Load32(base, list + l.cursor) * 4) != 0) {
    G(821FDF08, binding);
    G(821FDE20, binding, Load32(base, icons + Load32(base, list + l.cursor) * 4));
    G(821FE270, Load32(base, list + l.icon_node), binding);
    G(821FDB18, binding);
  } else {
    Store32(base, Load32(base, list + l.icon_node) + 0x49C, 0);
  }
}
void Native_LoadFileList_MoveCursor(PPCContext& ctx, u8* base) { FileList_MoveCursor(ctx, base, kLoadList); }
void Native_SaveFileList_MoveCursor(PPCContext& ctx, u8* base) { FileList_MoveCursor(ctx, base, kSaveList); }
// (the SL15/SL16 group nodes are found inside and not watched)
template <const FileListLayout& L>
void W_FileList_MoveCursor(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, L.cursor + 4});
  if (const uint32_t node = Load32(base, c.r3.u32 + L.icon_node)) w.push_back({node + 0x49C, 4});
}

// X_DrawSlots(list): the list screen. The GameClear mark of the SL14 panel shows when the selected
// save has cleared the game (load list: the save block's +0x1352 > 0; save list: the slot's
// +0xBC), the SL14/15/16 panels are shown and the title is drawn at 0_DUMMY1 (drawer flag +0x38
// = 2). Unless the state (+0x874/+0x884) is 1: a used slot (its +0xB4) gets its seven texts
// drawn at positions from the layout block (+0x44/+0x54: x, y, w, h, ... as ints), the last two in
// grey 0x99999999 with the drawer flag 0, and the icon node is shown; an empty one gets one
// centred text and the icon node is hidden. Then the 41 character portraits of the slot (ids from
// +0x8C/+0x9C, 41 per slot; -1 = none: the sprite keeps the blank texture) are drawn in a 6-wide
// grid of 32 pixels with the sprite at +0x3D0/+0x3E0 (slot 0x3C draws it), then the help bar
// (A/B/Y texts). Last, in some states, a note at the SL13 panel's 0_README.
struct DrawSlotsLayout {
  uint32_t state, slot_flag, ints, sprite, char_ids, frame_size, binding, title;
  uint32_t help[3];
};
const DrawSlotsLayout kLoadDraw = {0x874, 0x8A4, 0x44, 0x3D0, 0x8C, 0x540, 0xA0, 0x12B24, {0x12B28, 0x12B2C, 0x12B30}};
const DrawSlotsLayout kSaveDraw = {0x884, 0x8B4, 0x54, 0x3E0, 0x9C, 0x750, 0x2A0, 0x30, {0x34, 0x38, 0x3C}};

double IntToSingle(uint32_t v) { return double(float(double(int32_t(v)))); }  // extsw, fcfid, frsp

void FileList_DrawSlots(PPCContext& ctx, u8* base, const FileListLayout& l, const DrawSlotsLayout& d, bool save) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, d.frame_size);
  const uint32_t binding = frame.At(d.binding);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  constexpr uint32_t kGlobal = 0x82000B38, kSL13 = 0x82005F68, kSL14 = 0x82005EE4, kReadme = 0x82002404,
                     kDummy1 = 0x8200229C;
  auto find = [&](uint32_t panel, uint32_t name) {
    return uint32_t(G(821F5A70, Load32(base, list + l.scene), kGlobal, panel, name));
  };
  auto show = [&](uint32_t panel) {
    ctx.r3.u64 = Load32(base, list + l.scene);
    ctx.r4.u64 = kGlobal;
    ctx.r5.u64 = panel;
    CallSet(ctx, base, 0x821F59E0, sub_821F59E0, kR3 | kR4 | kR5, 0);
  };
  auto draw = [&](uint32_t text, uint32_t r7, uint32_t r8, double x, double y) {
    ctx.r3.u64 = drawer;
    ctx.r6.u64 = text;
    ctx.r7.u64 = r7;
    ctx.r8.u64 = uint64_t(int64_t(int32_t(r8)));
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CEC);  // 1
    ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);  // 5000
    ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, 0x82000CDC);  // 0
    CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, kShF1toF8);
  };
  auto drawer_flag = [&](uint32_t v) { Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, v); };
  auto cursor = [&] { return Load32(base, list + l.cursor); };
  auto in = [&](uint32_t at) { return Load32(base, list + d.ints + at); };

  const uint32_t clear = find(kSL14, 0x82005EB8);  // "GameClear"
  bool cleared = false;
  if (Load32(base, list + d.state) != 1)
    cleared = save ? Load32(base, list + cursor() * 0x27C + 0x8BC) != 0
                   : int16_t(Load16(base, list + cursor() * 0x3798 + 0x29A2)) > 0;
  Store32(base, clear + 0x25C, cleared ? 1 : 0);
  show(kSL14);
  show(0x82005EF4);  // "SL15"
  show(0x82005EEC);  // "SL16"
  drawer_flag(2);
  if (save) {
    const double x = LoadF32(base, find(kSL14, kDummy1) + 0x1C);
    const uint32_t at = find(kSL14, kDummy1);
    draw(Load32(base, list + d.title), 0, 0xFFFFFFFF, x, LoadF32(base, at + 0x20));
  } else {
    const uint32_t at = find(kSL14, kDummy1);
    draw(Load32(base, list + d.title), 0, 0xFFFFFFFF, LoadF32(base, at + 0x1C), LoadF32(base, at + 0x20));
  }
  drawer_flag(1);

  if (Load32(base, list + d.state) != 1) {
    const uint32_t c = cursor();
    if (Load32(base, list + c * 0x27C + d.slot_flag) != 0) {
      auto text = [&](uint32_t at) { return list + l.slot_texts + cursor() * 0x27C + at; };
      draw(list + l.slot_texts + c * 0x27C, 0, 0xFFFFFFFF, IntToSingle(in(0)), IntToSingle(in(4)));
      draw(text(0x28), 2, 0xFFFFFFFF, IntToSingle(in(8) + in(0)), IntToSingle(in(4)));
      draw(text(0x3C), 0, 0xFFFFFFFF, IntToSingle(in(0)), IntToSingle(in(4) + in(0x10)));
      draw(text(0xB0), 2, 0xFFFFFFFF, IntToSingle(in(0x14) + in(0x1C)), IntToSingle(in(0x18) - in(0x10)));
      draw(text(0xF0), 2, 0xFFFFFFFF, IntToSingle(in(0x14) + in(0x1C)), IntToSingle(in(0x18)));
      drawer_flag(0);
      draw(text(0x7C), 0, 0x99999999, IntToSingle(in(0x24)), IntToSingle(in(0x28)));
      draw(text(0x90), 0, 0x99999999, IntToSingle(in(0x2C)), IntToSingle(in(0x30)));
      drawer_flag(1);
      Store32(base, Load32(base, list + l.icon_node) + 0x25C, 1);
    } else {
      const uint32_t x = uint32_t(DivW(S32(in(8)), 2)) + in(0);
      const uint32_t y = uint32_t(DivW(S32(in(0xC)), 2)) - in(0x10) + in(4);
      draw(list + l.slot_texts + c * 0x27C - 0x80, 1, 0xFFFFFFFF, IntToSingle(x), IntToSingle(y));
      Store32(base, Load32(base, list + l.icon_node) + 0x25C, 0);
    }
    G(821FDF08, binding);
    const uint32_t sprite = list + d.sprite;
    for (int32_t i = 0; i < 41; ++i) {
      const int32_t row = int32_t(uint32_t(DivW(i, 6)) * 32 + Load32(base, sprite - 8));
      const int32_t col = int32_t(uint32_t(i - DivW(i, 6) * 6) * 32 + Load32(base, sprite - 0xC));
      // The original converts both through its frame (std at 0x70 and 0x98, swapped in the save
      // list); 0x98 lies in the help-bar entries' 0x40 bytes that the help-bar call hashes.
      Store64(base, frame.At(save ? 0x98 : 0x70), uint64_t(int64_t(row)));
      Store64(base, frame.At(save ? 0x70 : 0x98), uint64_t(int64_t(col)));
      StoreF32(base, sprite + 0x20, float(double(row)));
      StoreF32(base, sprite + 0x1C, float(double(col)));
      const uint32_t id_at = list + d.char_ids + (cursor() * 41 + uint32_t(i)) * 4;
      if (S32(Load32(base, id_at)) == -1) {
        Store32(base, sprite + 0x49C, Load32(base, list + l.panel_texture));
      } else {
        const uint32_t icons = Load32(base, GM(ctx, base) + 0x114);
        G(820DCF08, icons, 0, Load32(base, list + d.char_ids + (cursor() * 41 + uint32_t(i)) * 4), binding, 0);
        G(821FE270, sprite, binding);
      }
      CallVirtual(ctx, base, sprite, 0x3C);
    }
    const uint32_t bar = frame.At(0x80);  // {button, text} x 3: A, B, Y
    Store32(base, bar + 0x0, 0);
    Store32(base, bar + 0x8, 1);
    Store32(base, bar + 0x4, Load32(base, list + d.help[0]));
    Store32(base, bar + 0xC, Load32(base, list + d.help[1]));
    Store32(base, bar + 0x14, Load32(base, list + d.help[2]));
    Store32(base, bar + 0x10, 4);
    G(820DE2B0, Load32(base, 0x825E1FBC), bar, 3);
    G(821FDB18, binding);
  }

  const int32_t state = S32(Load32(base, list + d.state));
  if (!save) {
    if (state != 1 && state != 5) return;
    show(kSL13);
    const uint32_t at = find(kSL13, kReadme);
    draw(Load32(base, list + (state == 1 ? 0x12B48 : 0x12B50)), 0, 0xFFFFFFFF, LoadF32(base, at + 0x1C),
         LoadF32(base, at + 0x20));
    return;
  }
  // The save list: 1 "saved", 4 the overwrite question, 5 by the save's outcome (+0x1528: 2, 3 =
  // a text with 0x48 put in, else).
  if (state != 1 && state != 4 && state != 5) return;
  show(kSL13);
  const double x = LoadF32(base, find(kSL13, kReadme) + 0x1C);
  const uint32_t at = find(kSL13, kReadme);
  uint32_t text;
  if (state == 1) {
    text = Load32(base, list + 0x4CF0);
  } else if (state == 4) {
    text = Load32(base, list + 0x4CF4);
  } else {
    const int32_t outcome = S32(Load32(base, list + 0x1528));
    if (outcome == 2) {
      text = Load32(base, list + 0x4D00);
    } else if (outcome == 3) {
      text = frame.At(0xA0);
      G(820C8758, text, Load32(base, list + 0x4CFC), 0x48);
    } else {
      text = Load32(base, list + 0x4CF8);
    }
  }
  draw(text, 0, 0xFFFFFFFF, x, LoadF32(base, at + 0x20));
}
void Native_LoadFileList_DrawSlots(PPCContext& ctx, u8* base) { FileList_DrawSlots(ctx, base, kLoadList, kLoadDraw, false); }
void Native_SaveFileList_DrawSlots(PPCContext& ctx, u8* base) { FileList_DrawSlots(ctx, base, kSaveList, kSaveDraw, true); }
// The sprite's position and texture and the icon node's +0x25C, the drawer's flag. (The GameClear
// node is found inside and not watched.)
template <const FileListLayout& L, const DrawSlotsLayout& D>
void W_FileList_DrawSlots(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + D.sprite + 0x1C, 8});
  w.push_back({c.r3.u32 + D.sprite + 0x49C, 4});
  if (const uint32_t node = Load32(base, c.r3.u32 + L.icon_node)) w.push_back({node + 0x25C, 4});
  w.push_back({Load32(base, kGlobalManager + 4) + 0x38, 4});
}

// X_Release(list): gives back the five slot icons and the panel texture, clears +0x49C of the
// three nodes, and frees the singleton.
void FileList_Release(PPCContext& ctx, u8* base, const FileListLayout& l) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  for (uint32_t i = 0; i < 5; ++i) {
    const uint32_t at = list + l.icons + 4 * i;
    if (const uint32_t t = Load32(base, at); t != 0) {
      CallVirtual(ctx, base, Load32(base, kResources), 0x44, t);
      Store32(base, at, 0);
    }
  }
  if (const uint32_t t = Load32(base, list + l.panel_texture); t != 0) {
    CallVirtual(ctx, base, Load32(base, kResources), 0x44, t);
    Store32(base, list + l.panel_texture, 0);
  }
  for (uint32_t i = 0; i < 3; ++i)
    if (const uint32_t node = Load32(base, list + l.nodes + 4 * i); node != 0) Store32(base, node + 0x49C, 0);
  if (const uint32_t self = Load32(base, l.global); self != 0) {
    G(82144310, self);
    Store32(base, l.global, 0);
  }
}
void Native_LoadFileList_Release(PPCContext& ctx, u8* base) { FileList_Release(ctx, base, kLoadList); }
void Native_SaveFileList_Release(PPCContext& ctx, u8* base) { FileList_Release(ctx, base, kSaveList); }
template <const FileListLayout& L>
void W_FileList_Release(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t list = c.r3.u32;
  w.push_back({list, L.panel_texture + 4});
  for (uint32_t i = 0; i < 3; ++i)
    if (const uint32_t node = Load32(base, list + L.nodes + 4 * i)) w.push_back({node + 0x49C, 4});
  w.push_back({L.global, 4});
}

// ================================================================================================
// SLCheckDevice ([825E2210]) and the character table of the file screens
// ================================================================================================

// SLCharTable_SortByOrder(): sorts the 41 character ids at 825C0910 by the roster order of their
// status (the status table at [GlobalManager+AC], slot 4 of its virtual base), highest first
// (a selection sort that swaps as soon as it finds a higher one).
void Native_SLCharTable_SortByOrder(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x90);
  const uint32_t statuses = Load32(base, GM(ctx, base) + 0xAC);
  auto order = [&](uint32_t id) {
    const uint32_t object = statuses + Load32(base, Load32(base, statuses + 4) + 4) + 4;
    const uint32_t status = uint32_t(CallVirtual(ctx, base, object, 4, id));
    return int32_t(int16_t(CallPure(ctx, base, 0x820D1A60, sub_820D1A60, status)));
  };
  for (uint32_t i = 0; i < 41; ++i) {
    const uint32_t a = kCharTable + 4 * i;
    int32_t best = order(Load32(base, a));
    for (uint32_t j = i + 1; j < 41; ++j) {
      const uint32_t b = kCharTable + 4 * j;
      const int32_t o = order(Load32(base, b));
      if (o > best) {
        best = o;
        const uint32_t t = Load32(base, a);
        Store32(base, a, Load32(base, b));
        Store32(base, b, t);
      }
    }
  }
}
void W_SLCharTable(std::vector<Range>& w, const PPCContext&, const u8*) { w.push_back({kCharTable, 41 * 4}); }

// SLCharTable_IndexOf(id): where the id is in the table, -1 if it is not there.
void Native_SLCharTable_IndexOf(PPCContext& ctx, u8* base) {
  const uint32_t id = ctx.r3.u32;
  for (uint32_t i = 0; i < 41; ++i)
    if (Load32(base, kCharTable + 4 * i) == id) return void(Ret(ctx, i));
  Ret(ctx, uint32_t(-1));
}

// SLCheckDevice_Constructor(node): a state node (vtable 82006438) with the save list and the load
// list as its two children (their pointers kept on the stack, the child vector at +0x18 sized for
// 2, +0x24 cleared).
void Native_SLCheckDevice_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  G(821753D8, node);
  Store32(base, node, 0x82006438);
  Store32(base, frame.At(0x50), uint32_t(CallSet(ctx, base, 0x821670F8, sub_821670F8, 0, 0)));
  Store32(base, frame.At(0x54), uint32_t(CallSet(ctx, base, 0x821628B0, sub_821628B0, 0, 0)));
  G(820FC558, node + 0x18, 2);
  Store32(base, node + 0x24, 0);
  for (uint32_t i = 0; i < 2; ++i) G(821753A0, node, Load32(base, frame.At(0x50 + 4 * i)));
  Ret(ctx, node);
}

// ================================================================================================
// MissionDetail ([825E2204], 0x58 bytes)
// ================================================================================================

// MissionDetail_Init(detail, mission, owner): keeps the mission (+0x50) and the owner (+0x18), finds
// the Mission layer (+0x1C), takes the texts 0x2719/0x271A (+0x30/+0x34) and 0x2751.. (six from
// +0x38), clears +0x10/+0x2C, sets +0x14 to 5, loads MDetail.uia into the layer (slot 0x24), sets
// its time to 0, keeps its animation set (+0x770 -> +0x20) and clears its +0x510.
void Native_MissionDetail_Init(PPCContext& ctx, u8* base) {
  const uint32_t detail = ctx.r3.u32;
  Store32(base, detail + 0x50, ctx.r4.u32);
  Store32(base, detail + 0x18, ctx.r5.u32);
  Frame frame(ctx, base, 0x80);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t layer = uint32_t(G(821F5B20, Load32(base, GM(ctx, base) + 0xE8), 0x82005810));  // "Mission"
  Store32(base, detail + 0x1C, uint32_t(G(821F64F0, layer, 0x8200506C)));
  Store32(base, detail + 0x30, Text(ctx, base, texts, 0x2719));
  Store32(base, detail + 0x34, Text(ctx, base, texts, 0x271A));
  for (uint32_t i = 0; i < 6; ++i) Store32(base, detail + 0x38 + 4 * i, Text(ctx, base, texts, 0x2751 + i));
  Store32(base, detail + 0x10, 0);
  Store32(base, detail + 0x14, 5);
  Store32(base, detail + 0x2C, 0);
  CallVirtual(ctx, base, Load32(base, detail + 0x1C), 0x24, 0x82005FA8);  // "MDetail.uia"
  ctx.r3.u64 = Load32(base, detail + 0x1C);
  ctx.f1.f64 = LoadF32(base, 0x82000CDC);  // 0
  CallSet(ctx, base, 0x82201DF8, sub_82201DF8, kR3, kF1);
  const uint32_t node = Load32(base, detail + 0x1C);
  Store32(base, detail + 0x20, Load32(base, node + 0x770));
  Store32(base, node + 0x510, 0);
}
// (the node is the one +0x1C names on entry: a first Init finds it only inside, as with BindUI)
void W_MissionDetail_Init(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x58});
  if (const uint32_t node = Load32(base, c.r3.u32 + 0x1C)) w.push_back({node + 0x510, 4});
}

// ================================================================================================
// SLCheckDevice (0x26C bytes): +0x2C the UI scene, +0x38 the caller, +0x3C the mode (0 save,
// 1 load), +0x30 the message box and +0x34 its answer, +0x44.. texts, +0x54 the title text,
// +0x25C the state, +0x260 the next state, +0x264 "show the device selector", +0x268.
// ================================================================================================

// SLCheckDevice_Start(node, caller, mode): resets the state (2 = check the device, or 5 when the
// storage manager's +0x2C is set), takes the Global scene (+0x2C), clones the SL01 panel's 0_DUMMY
// node (into its +0x4A0) at frame 3 (save) or 4 (load), and takes the texts: 0x2722 and
// L"..%s" of 0x27A0 with 0x48 (save) or 0x2735 and 0x27B5 (load), then 0x2719, 0x271A, 0x27A1,
// 0x27A2.
void Native_SLCheckDevice_Start(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Store32(base, node + 0x38, ctx.r4.u32);
  Store32(base, node + 0x3C, ctx.r5.u32);
  Store32(base, node + 0x25C, 0);
  Frame frame(ctx, base, 0x80);
  const uint32_t storage = uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160));
  Store32(base, node + 0x260, Load32(base, storage + 0x2C) != 0 ? 5 : 2);
  Store32(base, node + 0x268, 0);
  Store32(base, node + 0x30, 0);
  Store32(base, node + 0x34, 0);
  Store32(base, node + 0x264, 1);
  Store32(base, node + 0x40, Load32(base, 0x82000CDC));  // 0.0f
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  const uint32_t scene = Load32(base, GM(ctx, base) + 0xEC);
  Store32(base, node + 0x2C, scene);
  const uint32_t layer = uint32_t(G(821F5B20, scene, 0x82000B38));                       // "Global"
  const uint32_t panel = uint32_t(G(821F64F0, layer, 0x82006450));                       // "SL01"
  const uint32_t dummy = FindChild(ctx, base, panel, 0x82002270);                        // "0_DUMMY"
  const uint32_t clone = uint32_t(G(822020E0, panel, 0x82005028));
  Store32(base, dummy + 0x4A0, uint32_t(G(82201080, clone, dummy + 0x15C)));
  const uint32_t mode = Load32(base, node + 0x3C);
  if (mode == 0) {
    G(821FE2C8, dummy, 3);
    Store32(base, node + 0x44, Text(ctx, base, texts, 0x2722));
    const uint32_t title = Text(ctx, base, texts, 0x27A0);
    Store32(base, node + 0x50, title);
    G(820C8758, node + 0x54, title, 0x48);
  } else if (mode == 1) {
    G(821FE2C8, dummy, 4);
    Store32(base, node + 0x44, Text(ctx, base, texts, 0x2735));
    CallPure(ctx, base, 0x8220B288, sub_8220B288, node + 0x54, Text(ctx, base, texts, 0x27B5));
  }
  Store32(base, node + 0x48, Text(ctx, base, texts, 0x2719));
  Store32(base, node + 0x4C, Text(ctx, base, texts, 0x271A));
  Store32(base, node + 0x254, Text(ctx, base, texts, 0x27A1));
  Store32(base, node + 0x258, Text(ctx, base, texts, 0x27A2));
}

// SLCheckDevice_Update(node, f1 dt): takes the next state, then
//   2: unless +0x268, a ready device (8217E3A0) opens the file list (state 4); else, the first
//      time (+0x264) while the system UI is not up (storage +0xF48), shows the device selector
//      (content type 0 when the user has a device, else 0x48); later, once the UI is closed, a
//      chosen device (+0xF44) opens the file list and none goes to 3;
//   3: opens the "no device" Yes/No box (texts 0x27B7, 0x27B6, No selected); Yes (1) checks again,
//      No (2) goes back to the caller;
//   4: runs the file list (the state machine);
//   5: A or B goes back to the caller.
void Native_SLCheckDevice_Update(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, node + 0x25C) != Load32(base, node + 0x260)) Store32(base, node + 0x25C, Load32(base, node + 0x260));
  auto open_list = [&] {
    G(82168478, node);
    Store32(base, node + 0x260, 4);
  };
  switch (S32(Load32(base, node + 0x25C))) {
    case 2: {
      const uint32_t user = Load32(base, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)) + 4);
      if (Load32(base, node + 0x268) == 0 &&
          uint32_t(G(8217E3A0, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)))) != 0)
        return open_list();
      const uint32_t storage = Load32(base, 0x825E2838);
      if (Load32(base, node + 0x264) != 0 && Load32(base, storage + 0xF48) == 0) {
        const bool has = uint32_t(G(8217E3E0, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)), user)) != 0;
        G(8217E320, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)), user, has ? 0 : 0x48, 0x200);
        Store32(base, node + 0x264, 0);
        return;
      }
      if (Load32(base, storage + 0xF48) != 0) return;
      if (Load32(base, storage + 0xF44) != 0) return open_list();
      Store32(base, node + 0x260, 3);
      return;
    }
    case 3: {
      const uint32_t answer = Load32(base, node + 0x34);
      if (answer == 0 && Load32(base, node + 0x30) == 0) {
        Store32(base, frame.At(0x50), Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27B7));
        Store32(base, frame.At(0x54), Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27B6));
        const uint32_t box = uint32_t(
            G(820D8D38, Load32(base, GM(ctx, base) + 0xF8), 2, frame.At(0x50), 0x82168240, node, node + 0x54));
        Store32(base, node + 0x30, box);
        G(820D76E8, box, 1);
      } else if (answer == 1) {
        Store32(base, node + 0x34, 0);
        Store32(base, node + 0x264, 1);
        Store32(base, node + 0x260, 2);
      } else if (answer == 2) {
        Store32(base, node + 0x34, 0);
        G(821684F8, node);
      }
      return;
    }
    case 4:
      ctx.r3.u64 = node;
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821752D0, sub_821752D0, kR3, kF1);
      return;
    case 5:
      if (uint32_t(G(820C70E0, input, kButtonA, 0)) != 0 || uint32_t(G(820C70E0, input, kButtonB, 0)) != 0)
        G(821684F8, node);
      return;
    default:
      return;
  }
}

// The storage manager's state that these screens read after calls that change it
// (XShowDeviceSelectorUI and the enumeration set +0xF44.., Storage_ReadFile sets +0x1140): watched,
// so it is put back before the native run and the recorded changes are replayed into it.
void W_Storage(std::vector<Range>& w, const u8* base) {
  const uint32_t storage = Load32(base, 0x825E2838);
  w.push_back({storage + 0xF44, 0x3C});  // +0xF44 .. +0xF7F
  w.push_back({storage + 0x113C, 8});    // +0x113C content index, +0x1140 busy
}
void W_SLCheckDevice_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x26C});
  W_Storage(w, base);
}

// SLCheckDevice_DrawPanel(node): shows the SL01 panel's Group (and Group1 except in state 3) and,
// in state 2 or 5, draws the device text (0x258 or 0x254) at the 0_README node; then the title
// (+0x44) at 0_DUMMY1. The drawer's +0x38 is 2 while drawing the title, else 1.
void Native_SLCheckDevice_DrawPanel(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0xD0);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  auto find = [&](uint32_t name) {
    return uint32_t(G(821F5A70, Load32(base, node + 0x2C), 0x82000B38, 0x82006450, name));  // "Global", "SL01"
  };
  auto show = [&] {
    ctx.r3.u64 = Load32(base, node + 0x2C);
    ctx.r4.u64 = 0x82000B38;
    ctx.r5.u64 = 0x82006450;
    CallSet(ctx, base, 0x821F59E0, sub_821F59E0, kR3 | kR4 | kR5, 0);
  };
  const uint32_t group = find(0x82001F28);   // "Group"
  const uint32_t group1 = find(0x8200274C);  // "Group1"
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
  Store32(base, group + 0x25C, 1);
  const int32_t state = S32(Load32(base, node + 0x25C));
  if (state == 3) {
    Store32(base, group1 + 0x25C, 0);
    show();
  } else if (state == 2 || state == 5) {
    Store32(base, group1 + 0x25C, 1);
    show();
    const uint32_t readme = find(0x82002404);  // "0_README"
    const uint32_t text = Load32(base, node + (state == 2 ? 0x258 : 0x254));
    DrawText5000(ctx, base, drawer, text, LoadF32(base, readme + 0x1C), LoadF32(base, readme + 0x20));
  }
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 2);
  const uint32_t dummy = find(0x8200229C);  // "0_DUMMY1"
  DrawText5000(ctx, base, drawer, Load32(base, node + 0x44), LoadF32(base, dummy + 0x1C), LoadF32(base, dummy + 0x20));
  Store32(base, Load32(base, GM(ctx, base) + 4) + 0x38, 1);
}
// (the Group nodes it marks are found inside, so only the drawer's flag is watched)
void W_SLCheckDevice_DrawPanel(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kGlobalManager + 4) + 0x38, 4});
}

// ================================================================================================
// ArrowSystem ([825E21FC], 0x2C bytes)
// ================================================================================================

// ArrowSystem_UpdateMove(arrow): while moving (+0x10), steps the move animation (+8; the step
// says whether it still moves) and puts the arrow at the origin (+0x24, +0x28) plus the
// animation's offset (+0x20, +0x24 of the animation, truncated to whole pixels). Returns the
// moving flag (0 when it was not moving).
void Native_ArrowSystem_UpdateMove(PPCContext& ctx, u8* base) {
  const uint32_t arrow = ctx.r3.u32;
  if (Load32(base, arrow + 0x10) == 0) return void(Ret(ctx, 0));
  Frame frame(ctx, base, 0x70);
  const uint32_t moving = uint32_t(G(821FF158, Load32(base, arrow + 8)));
  const uint32_t anim = Load32(base, arrow + 8);
  Store32(base, arrow + 0x10, moving);
  const int32_t dx = ShFctiwz(LoadF32(base, anim + 0x20));
  const int32_t dy = ShFctiwz(LoadF32(base, anim + 0x24));
  ctx.r3.u64 = arrow;
  ctx.f1.f64 = Fadds(LoadF32(base, arrow + 0x24), double(float(double(dx))));
  ctx.f2.f64 = Fadds(double(float(double(dy))), LoadF32(base, arrow + 0x28));
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  Ret(ctx, Load32(base, arrow + 0x10));
}

// ================================================================================================
// MissionDetail_DrawInfo
// ================================================================================================

// Replaces each '@' of a wide string with '"' (the mission texts keep quotes as '@').
void AtToQuote(u8* base, uint32_t text) {
  for (uint32_t at = text; Load16(base, at) != 0; at += 2)
    if (Load16(base, at) == 0x40) Store16(base, at, 0x22);
}

// MissionDetail_DrawInfo(detail): plays the mission layer (+0x20, 2) and dispatches the MDetail
// root, then lays the mission out from the 0_README node (x +0x1C, y +0x20, width +0x44,
// line +0x48) in colour 0xFF202020: the title (mission +4 -> +0x34, +4; '@' -> '"'), "%s%d" of
// +0x40 and the mission's +8 right-aligned, the label +0x44 at y + 24 and next to it (+20) the
// mission text 820D3908 gives, then the description (+0x34 -> +0x54, wrapped by 821789F8 to the
// width) at y + 24 + 24 + 10, and for a mission with a client (+8) "%s  %s" of +0x3C and the
// client's name (its own +0x38, else the text 820C9700 gives) at y + the line height.
void Native_MissionDetail_DrawInfo(PPCContext& ctx, u8* base) {
  const uint32_t detail = ctx.r3.u32;
  Frame frame(ctx, base, 0x170);
  const uint32_t drawer = Load32(base, GM(ctx, base) + 4);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  constexpr uint32_t kColour = 0xFF202020;
  G(821F66C8, Load32(base, detail + 0x20), 2);
  G(821FE0D8, Load32(base, detail + 0x1C));
  auto readme = [&] { return FindChild(ctx, base, Load32(base, detail + 0x1C), 0x82002404); };  // "0_README"
  const double x = LoadF32(base, readme() + 0x1C);
  const double y = LoadF32(base, readme() + 0x20);
  const double width = LoadF32(base, readme() + 0x44);
  const double line = LoadF32(base, readme() + 0x48);
  const double one = LoadF32(base, 0x82000CEC), size = LoadF32(base, 0x82001834), zero = LoadF32(base, 0x82000CDC);
  auto draw = [&](uint32_t text, double fx, double fy) {
    ctx.r3.u64 = drawer;
    ctx.r6.u64 = text;
    ctx.r7.u64 = 0;
    ctx.r8.u64 = kColour;
    ctx.f1.f64 = fx;
    ctx.f2.f64 = fy;
    ctx.f3.f64 = ctx.f4.f64 = one;
    ctx.f5.f64 = ctx.f6.f64 = size;
    ctx.f7.f64 = ctx.f8.f64 = zero;
    CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, kShF1toF8);
  };
  auto measure = [&](uint32_t text) {
    ctx.r3.u64 = drawer;
    ctx.r4.u64 = text;
    ctx.f1.f64 = ctx.f2.f64 = one;
    CallSet(ctx, base, 0x82178838, sub_82178838, kR3 | kR4, kF1 | kF2);
    return ctx.f1.f64;
  };
  auto info = [&] { return Load32(base, Load32(base, detail + 0x18) + 4); };  // the mission's data

  const uint32_t title = Load32(base, info() + 0x34) + 4;
  if (title != 0 && Load16(base, title) != 0) AtToQuote(base, title);
  draw(title, x, y);
  measure(Load32(base, info() + 0x34) + 4);  // (the width is not used)
  const uint32_t number = frame.At(0x80);
  G(820C8758, number, 0x82005F30, Load32(base, detail + 0x40), Load32(base, info() + 8));  // L"%s%d"
  const double right = Fadds(width, x);
  draw(number, Fsubs(right, measure(number)), y);
  const double step = LoadF32(base, 0x820039C0);  // 24
  const double y2 = Fadds(y, step);
  draw(Load32(base, detail + 0x44), x, y2);
  const double x2 = Fadds(Fadds(measure(Load32(base, detail + 0x44)), x), LoadF32(base, 0x82001AC4));  // + 20
  const uint32_t mission = Load32(base, detail + 0x18);
  const uint32_t value = uint32_t(G(820D3908, Load32(base, GM(ctx, base) + 0xE0), Load32(base, Load32(base, mission + 8) + 4),
                                    Load32(base, Load32(base, mission + 4) + 0x14)));
  const uint32_t label = frame.At(0x90);
  G(820C8758, label, 0x82001838, value);
  draw(label, x2, y2);
  const double y3 = Fadds(Fadds(y2, step), LoadF32(base, 0x820017B8));  // + 10
  const uint32_t description = Load32(base, Load32(base, info() + 0x34) + 0x54);
  if (description != 0 && Load16(base, description) != 0) AtToQuote(base, description);
  Store32(base, frame.At(0x74), 0);
  Store32(base, frame.At(0x6C), 0);
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = description;
  ctx.r7.u64 = kColour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y3;
  ctx.f3.f64 = ctx.f4.f64 = one;
  ctx.f5.f64 = width;
  ctx.f6.f64 = size;
  ctx.f7.f64 = ctx.f8.f64 = zero;
  CallSet(ctx, base, 0x821789F8, sub_821789F8, kR3 | kR6 | kR7, kShF1toF8);
  const uint32_t client = Load32(base, Load32(base, detail + 0x18) + 8);
  if (client == 0) return;
  uint32_t name = Load32(base, Load32(base, detail + 0x18) + 4) + 0x38;
  if (Load16(base, name) == 0) name = uint32_t(G(820C9700, texts, Load32(base, client + 4)));
  const uint32_t line_text = frame.At(0xA0);
  G(820C8758, line_text, 0x82005FB4, Load32(base, detail + 0x3C), name);  // L"%s  %s"
  draw(line_text, x, Fadds(line, y));
}
// The two mission strings it rewrites in place.
void W_MissionDetail_DrawInfo(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t mission = Load32(base, c.r3.u32 + 0x18);
  if (mission < 0x10000) return;
  const uint32_t info = Load32(base, mission + 4);
  if (info < 0x10000) return;
  const uint32_t data = Load32(base, info + 0x34);
  auto text = [&](uint32_t at) {
    if (at < 0x10000) return;
    uint32_t n = 0;
    while (n < 0x8000 && Load16(base, at + 2 * n) != 0) ++n;
    w.push_back({at, 2 * n + 2});
  };
  if (data + 4 >= 0x10000) text(data + 4);
  if (data >= 0x10000) text(Load32(base, data + 0x54));
}

// ================================================================================================
// OptionMenu ([825E2208], 0x168 bytes): +0x114 its layout, +0x118 the selected row (0 music,
// 1 sound effects, 2 voices, 3 OK), +0x124/+0x128/+0x12C the three levels (0..5), +0x154 the
// packed profile value, +0x158 the state, +0x15C the next state, +0x164 the auto-repeat timer.
// ================================================================================================

// OptionMenu_Update(menu, f1 dt): in state 1 steps the layout; left/right (pad 0xE/0xF or the
// stick past 500) change the selected level (at once, then every half second while held; the
// timer resets when the pad is released and the stick is back within 150) and apply it: the music
// volume (8217D828 with the text table's volume entry 0xE02 + level, 0 for level 0) or the sound
// manager's +0x1F4 / +0x1F8 volume (entry 0xDF8 / 0xDFD + level, times 0.001). A on OK writes the
// levels to the progress block ([GlobalManager+C4] bytes 0-2) and, signed in (storage +0x2C
// clear), to the profile (setting 0x17, 4 bytes); a pending write sends it to state 2, else back
// to the caller; OK sound. B restores the volumes from the progress block and goes back (cancel
// sound). Y resets the three levels to 3. State 2 waits for the profile write (storage +0x728)
// and goes back.
void Native_OptionMenu_Update(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xB0);
  const uint32_t input = Load32(base, GM(ctx, base));
  if (Load32(base, menu + 0x158) != Load32(base, menu + 0x15C)) Store32(base, menu + 0x158, Load32(base, menu + 0x15C));
  const uint32_t stick = frame.At(0x60);
  const uint32_t v = uint32_t(CallPure(ctx, base, 0x820C71C8, sub_820C71C8, stick, input, frame.At(0x50)));
  std::memmove(base + (stick & ~0xFu), base + (v & ~0xFu), 16);
  const int32_t state = S32(Load32(base, menu + 0x158));
  if (state == 2) {
    if (Load32(base, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)) + 0x728) == 0) G(82163430, menu);
    return;
  }
  if (state != 1) return;
  ctx.r3.u64 = menu + 0x114;
  ctx.f1.f64 = dt;
  CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1);
  auto pressed = [&](uint32_t button) { return uint32_t(G(820C70E0, input, button, 0)) != 0; };
  const uint32_t zero_bits = Load32(base, 0x82000CDC);
  const double zero = LoadF32(base, 0x82000CDC);
  if (pressed(0xE) || pressed(0xF)) Store32(base, menu + 0x164, zero_bits);
  const double x = LoadF32(base, stick);
  if (!(x < LoadF32(base, 0x82001AA4)) && !(x > LoadF32(base, 0x82001628))) Store32(base, menu + 0x164, zero_bits);  // -150, 150
  const double k = LoadF32(base, 0x82003958);  // 0.001
  const uint32_t audio = kAudio;
  // The text table's entry for a level (0 for level 0, as the original reads no entry then).
  auto entry = [&](uint32_t level, uint32_t first) -> uint32_t {
    if (level == 0) return 0;
    return Load32(base, Load32(base, GM(ctx, base) + 0xC0) + (level + first) * 4);
  };
  auto music = [&](uint32_t level) { G(8217D828, Load32(base, audio), entry(level, 0xE02)); };
  auto volume = [&](uint32_t at, uint32_t level, uint32_t first) {
    const uint32_t e = entry(level, first);
    StoreF32(base, Load32(base, audio) + at, float(Fmuls(double(float(double(S32(e)))), k)));
  };
  auto apply = [&](uint32_t row) {
    if (row == 0) music(Load32(base, menu + 0x124));
    else if (row == 1) volume(0x1F4, Load32(base, menu + 0x128), 0xDF8);
    else if (row == 2) volume(0x1F8, Load32(base, menu + 0x12C), 0xDFD);
  };
  auto timer = [&](double t) {  // held: repeat every half second
    const double next = Fadds(t, dt);
    StoreF32(base, menu + 0x164, float(next));
    if (next > LoadF32(base, 0x82000E0C)) Store32(base, menu + 0x164, zero_bits);
  };
  auto step = [&](double t, int32_t by) {
    const uint32_t row = Load32(base, menu + 0x118);
    StoreF32(base, menu + 0x164, float(Fadds(t, dt)));
    if (S32(row) == 3) return;
    const uint32_t at = menu + (row + 0x49) * 4;
    Store32(base, at, Load32(base, at) + uint32_t(by));
    const uint32_t at2 = menu + (Load32(base, menu + 0x118) + 0x49) * 4;
    if (by > 0 && S32(Load32(base, at2)) > 5) Store32(base, at2, 5);
    if (by < 0 && S32(Load32(base, at2)) < 0) Store32(base, at2, 0);
    apply(Load32(base, menu + 0x118));
  };
  const bool left = pressed(0xE) || !(x > LoadF32(base, 0x82001AA8));  // -500
  if (left) {
    const double t = LoadF32(base, menu + 0x164);
    if (t == zero) step(t, -1);
    else timer(t);
    return;
  }
  const bool right = pressed(0xF) || !(x < LoadF32(base, 0x82001118));  // 500
  if (right) {
    const double t = LoadF32(base, menu + 0x164);
    if (t != zero) timer(t);
    else step(t, 1);
    return;
  }
  if (pressed(kButtonA)) {
    if (S32(Load32(base, menu + 0x118)) != 3) return;
    Store8(base, Load32(base, GM(ctx, base) + 0xC4) + 0, uint8_t(Load32(base, menu + 0x124)));
    Store8(base, Load32(base, GM(ctx, base) + 0xC4) + 1, uint8_t(Load32(base, menu + 0x128)));
    Store8(base, Load32(base, GM(ctx, base) + 0xC4) + 2, uint8_t(Load32(base, menu + 0x12C)));
    bool back = true;
    if (Load32(base, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)) + 0x2C) == 0) {
      const uint32_t user = Load32(base, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)) + 4);
      Store32(base, menu + 0x154,
              (Load32(base, menu + 0x124) * 10 + Load32(base, menu + 0x128)) * 10 + Load32(base, menu + 0x12C));
      const uint32_t storage = uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160));
      if (uint32_t(G(82180468, storage, user, 0x17, 1, menu + 0x154, 4, 0)) != 0) {
        Store32(base, menu + 0x15C, 2);
        back = false;
      }
    }
    if (back) G(82163430, menu);
    PlayCue(ctx, base, kCueOk);
    return;
  }
  if (pressed(kButtonB)) {
    auto saved = [&](uint32_t i) { return uint32_t(int32_t(int8_t(base[Load32(base, GM(ctx, base) + 0xC4) + i]))); };
    music(saved(0));
    volume(0x1F4, saved(1), 0xDF8);
    volume(0x1F8, saved(2), 0xDFD);
    G(82163430, menu);
    PlayCue(ctx, base, kCueCancel);
    return;
  }
  if (pressed(4)) {
    Store32(base, menu + 0x124, 3);
    Store32(base, menu + 0x128, 3);
    Store32(base, menu + 0x12C, 3);
    G(8217D828, Load32(base, audio), Load32(base, Load32(base, GM(ctx, base) + 0xC0) + (Load32(base, menu + 0x124) + 0xE02) * 4));
    volume(0x1F4, Load32(base, menu + 0x128), 0xDF8);
    volume(0x1F8, Load32(base, menu + 0x12C), 0xDFD);
  }
}
// The menu, the progress block's three option bytes and the sound manager's two volumes.
void W_OptionMenu_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x168});
  w.push_back({Load32(base, kGlobalManager + 0xC4), 3});
  w.push_back({Load32(base, kAudio) + 0x1F4, 8});
}

// ================================================================================================
// LoadFileList_Update
// ================================================================================================

// LoadFileList_Update(list, f1 dt): the load screen's states (+0x874, next +0x878):
//   1: enumerating the saves: starts the enumeration while the timer +0x151C is not past 0, counts
//      it up; once listed (+0x1520 > 0) and 3 s past, goes to 2 and shows the slot's icon.
//      Before that, once the storage manager has a device (+0xF44) and is idle (+0xF48, +0xF6C,
//      +0xF7C clear), takes the count (+0xF74 -> +0x87C; none: listed). The first time (+0x880)
//      it resets the five slots (content index -1 at +0x890, unused +0x8A4, the "no data" texts)
//      and matches each enumerated file name with the slots' names (+0x8B0) to fill the
//      index and the display name. Then while reading (+0x884) and the storage is idle
//      (+0x1140), per call: checks the slot read last time (size 0x3798 read: used, its
//      GameClear (+0x29A2 of the block) and texts, and the portrait of its highest-level unit of
//      class 12 (US%03d, the level drawn as "%s %d" with the name); else broken (+0x8A8) with
//      its text; no file: unused), and starts reading the next slot (Storage_ReadFile into its
//      save block at +0x1528). After the fifth, listed.
//   2: the list: A on a used slot loads it (state 3 if the device is ready, else back to the
//      device check), B goes back, Y (button 4) to the device choice; then the cursor.
//   3: "Load this game?" (texts 0x27B7/0x27B6, No selected): Yes -> 4, No -> 2.
//   4: loads: the content index to the storage manager (+0x113C), the save block into the
//      progress block ([GlobalManager+C0]+4), the game state flags and 82174418 with the chapter,
//      and the play time from the timer object [825E7EB8] (slot 0x1C) into +0x37A8.
//   5: A or B (OK sound) back to the list.
void Native_LoadFileList_Update(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x600);
  const uint32_t input = Load32(base, GM(ctx, base));
  constexpr uint32_t kStorage = 0x825E2838;
  if (Load32(base, list + 0x874) != Load32(base, list + 0x878)) Store32(base, list + 0x874, Load32(base, list + 0x878));
  auto pressed = [&](uint32_t button) { return uint32_t(G(820C70E0, input, button, 0)) != 0; };
  auto cursor = [&] { return Load32(base, list + 0x88C); };
  switch (S32(Load32(base, list + 0x874))) {
    case 5:
      if (pressed(kButtonA) || pressed(kButtonB)) {
        PlayCue(ctx, base, kCueOk);
        Store32(base, list + 0x878, 2);
      }
      return;
    case 4: {
      Store32(base, Load32(base, kStorage) + 0x113C, Load32(base, list + (cursor() + 0x224) * 4));
      CallPure(ctx, base, 0x8220A910, sub_8220A910, Load32(base, GM(ctx, base) + 0xC0) + 4,
               list + cursor() * 0x3798 + 0x1528, 0x3798);
      Store32(base, Load32(base, GM(ctx, base) + 0xC0), 1);
      Store32(base, Load32(base, Load32(base, 0x825E2340) + 4) + 4, 1);
      G(82174418, Load32(base, 0x825E2340), int32_t(int16_t(Load16(base, list + cursor() * 0x3798 + 0x29A0))));
      const uint32_t timer = Load32(base, 0x825E7EB8);
      const uint32_t progress = Load32(base, GM(ctx, base) + 0xC0);
      CallVirtual(ctx, base, timer, 0x1C);
      Store32(base, progress + 0x37A8, uint32_t(ShFctiwz(ctx.f1.f64)));
      return;
    }
    case 3: {
      const uint32_t answer = Load32(base, list + 0x1514);
      if (answer == 0 && Load32(base, list + 0x1510) == 0) {
        Store32(base, frame.At(0x50), Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27B7));
        Store32(base, frame.At(0x54), Text(ctx, base, Load32(base, GM(ctx, base) + 0xC0), 0x27B6));
        const uint32_t box = uint32_t(G(820D8D38, Load32(base, GM(ctx, base) + 0xF8), 2, frame.At(0x50), 0x82160498, list,
                                        Load32(base, list + 0x12B54)));
        Store32(base, list + 0x1510, box);
        G(820D76E8, box, 1);
      } else if (S32(answer) == 1 || S32(answer) == 2) {
        Store32(base, list + 0x878, S32(answer) == 1 ? 4 : 2);
        Store32(base, list + 0x1514, 0);
      }
      return;
    }
    case 2:
      if (pressed(kButtonA)) {
        PlayCue(ctx, base, kCueOk);
        if (Load32(base, list + cursor() * 0x27C + 0x8A4) != 0) {
          if (uint32_t(G(8217E3A0, Load32(base, kStorage))) != 0) Store32(base, list + 0x878, 3);
          else G(82168458, Load32(base, 0x825E2210), 3, 1);
        }
      } else if (pressed(kButtonB)) {
        PlayCue(ctx, base, kCueCancel);
        G(82161788, list);
      } else if (pressed(4)) {
        G(82168458, Load32(base, 0x825E2210), 2, 1);
      }
      G(82161148, list);
      return;
    case 1:
      break;
    default:
      return;
  }

  // State 1.
  if (!(LoadF32(base, list + 0x151C) > LoadF32(base, 0x82000CDC))) {
    const uint32_t user = Load32(base, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)) + 4);
    G(8217E4F0, uint32_t(CallPure(ctx, base, 0x8217E160, sub_8217E160)), user, 0);
  }
  const double t = Fadds(LoadF32(base, list + 0x151C), dt);
  StoreF32(base, list + 0x151C, float(t));
  if (S32(Load32(base, list + 0x1520)) > 0) {
    if (t < LoadF32(base, 0x82001638)) return;
    Store32(base, list + 0x878, 2);
    if (Load32(base, list + (cursor() + 0x1E) * 4) == 0) return;
    const uint32_t binding = frame.At(0x160);
    G(821FDF08, binding);
    G(821FDE20, binding, Load32(base, list + (cursor() + 0x1E) * 4));
    G(821FE270, Load32(base, list + 0x40), binding);
    G(821FDB18, binding);
    return;
  }
  uint32_t storage = Load32(base, kStorage);
  if (Load32(base, storage + 0xF44) == 0 || Load32(base, storage + 0xF48) != 0 || Load32(base, storage + 0xF6C) != 0 ||
      Load32(base, storage + 0xF7C) != 0)
    return;
  const uint32_t count = Load32(base, storage + 0xF74);
  Store32(base, list + 0x87C, count);
  if (S32(count) <= 0) return Store32(base, list + 0x1520, 1);

  if (Load32(base, list + 0x880) != 0) {
    Store32(base, list + 0x888, 0);
    for (uint32_t k = 0; k < 5; ++k) {
      const uint32_t name = list + 0x8F0 + k * 0x27C;
      Store32(base, list + 0x890 + 4 * k, 0xFFFFFFFF);
      Store32(base, name - 0x4C, 0);
      CallPure(ctx, base, 0x8220B288, sub_8220B288, name, 0x82001F30);
      G(820C8758, name + 0x80, 0x82002350, Load32(base, list + 0x12B38));
    }
    const uint32_t file = frame.At(0x60);
    for (uint32_t j = 0; j < Load32(base, list + 0x87C); ++j) {
      uint32_t from = uint32_t(G(8217E6F8, Load32(base, kStorage), j));
      for (uint32_t to = file;; ++from, ++to) {  // strcpy into the frame
        base[to] = base[from];
        if (base[to] == 0) break;
      }
      for (uint32_t i = 0; i < 5; ++i) {
        const uint32_t slot_name = list + 0x8B0 + i * 0x27C;
        int32_t d = 0;
        for (uint32_t n = 0;; ++n) {  // strcmp
          const uint8_t a = base[file + n];
          d = int32_t(a) - int32_t(base[slot_name + n]);
          if (a == 0 || d != 0) break;
        }
        if (d != 0) continue;
        Store32(base, list + (i + 0x224) * 4, j);
        const uint32_t display = uint32_t(G(8217E6D0, Load32(base, kStorage), j));
        CallPure(ctx, base, 0x8220B288, sub_8220B288, list + i * 0x27C + 0x8F0, display);
        break;
      }
    }
    Store32(base, list + 0x880, 0);
  }

  if (Load32(base, list + 0x884) == 0) return;
  if (Load32(base, Load32(base, kStorage) + 0x1140) != 0) return;
  const int32_t next = S32(Load32(base, list + 0x888));
  if (next > 5) return;
  constexpr uint32_t kReadSize = 0x12B20;
  if (next > 0) {
    // The slot read last time (next - 1).
    const uint32_t record = list + uint32_t(next) * 0x27C;  // +0x628 = the previous slot's +0x8A4
    if (S32(Load32(base, list + (uint32_t(next) + 0x223) * 4)) == -1) {
      Store32(base, record + 0x628, 0);
    } else if (Load32(base, list + kReadSize) == 0x3798) {
      Store32(base, record + 0x628, 1);
      uint32_t n = Load32(base, list + 0x888);
      Store32(base, list + n * 0x27C + 0x630, uint32_t(int32_t(int16_t(Load16(base, list + n * 0x3798 - 0xDF6)))));
      n = Load32(base, list + 0x888);
      G(821618A0, list, n - 1, list + n * 0x3798 - 0x2270);
      int32_t best_level = 0;
      uint32_t best = 0;
      for (uint32_t off = 0; off < 0x1C20; off += 0x3C) {
        const uint32_t unit = list + Load32(base, list + 0x888) * 0x3798 + off;
        const uint32_t id = Load32(base, unit - 0x6C0);
        if (S32(id) <= 0 || (base[unit - 0x6F7] & 0x7F) != 0xC) continue;
        const int32_t index = S32(uint32_t(G(821681C8, id)));
        if (index != -1 && index < 41)
          Store32(base, list + (Load32(base, list + 0x888) * 41 + uint32_t(index) - 6) * 4, id);
        const int32_t level = int8_t(base[list + Load32(base, list + 0x888) * 0x3798 + off - 0x6F8]);
        if (level > best_level) {
          best_level = level;
          best = id;
        }
      }
      if (S32(best) > 0) {
        const uint32_t path = frame.At(0x60);
        CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82005F48, best);  // UI360\ICON\CHAR\MEDIUM\US%03d
        const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
        Store32(base, list + (Load32(base, list + 0x888) + 0x1D) * 4, texture);
        G(820C8758, list + Load32(base, list + 0x888) * 0x27C + 0x7F0, 0x82005F3C, Load32(base, list + 0x12B64),
          best_level);  // L"%s %d"
        const uint32_t name = uint32_t(G(820C9368, Load32(base, GM(ctx, base) + 0xC0), best));
        CallPure(ctx, base, 0x8220B288, sub_8220B288, list + Load32(base, list + 0x888) * 0x27C + 0x804, name);
      }
    } else {
      Store32(base, record + 0x628, 0);
      Store32(base, list + Load32(base, list + 0x888) * 0x27C + 0x62C, 1);
      G(820C8758, list + Load32(base, list + 0x888) * 0x27C + 0x6F4, 0x82002350, Load32(base, list + 0x12B3C));
    }
    if (S32(Load32(base, list + 0x888)) == 5) {
      Store32(base, list + 0x884, 0);
      Store32(base, list + 0x1520, 1);
    }
  }
  const uint32_t slot = Load32(base, list + 0x888);
  if (S32(slot) >= 5) return;
  if (S32(Load32(base, list + (slot + 0x224) * 4)) != -1) {
    Store32(base, list + kReadSize, 0x3798);
    storage = Load32(base, kStorage);
    G(8217E720, storage, Load32(base, storage + 4), Load32(base, list + (slot + 0x224) * 4),
      list + slot * 0x3798 + 0x1528, list + kReadSize, 0);
  }
  Store32(base, list + 0x888, Load32(base, list + 0x888) + 1);
}
// The list, and for the loading state what it writes outside: the storage manager's content
// index, the progress block (flag, save block, play time) and the game state's flag.
void W_LoadFileList_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x12B68});
  W_Storage(w, base);
  if (S32(Load32(base, c.r3.u32 + 0x878)) != 4 && S32(Load32(base, c.r3.u32 + 0x874)) != 4) return;
  w.push_back({Load32(base, kGlobalManager + 0xC0), 0x37AC});
  if (const uint32_t state = Load32(base, 0x825E2340); state >= 0x10000) w.push_back({Load32(base, state + 4) + 4, 4});
}
