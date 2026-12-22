// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The Init of the load list (LoadFileList, [825E2200]) and of the save list (SaveFileList,
// [825E220C]): the same code with the fields moved (and the save list taking two more texts), one
// body for both through FileListInitLayout, next to shared.inc's FileListLayout.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id): a wide string
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scene, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821FE2C8)  // UINode_SetFrame(node, frame)
SF3_GUEST(sub_82201080)  // (node clone: second step (clone, name))
SF3_GUEST(sub_822020E0)  // (node clone: first step (layer, name))
SF3_GUEST(sub_8220B288)  // wcscpy
#undef SF3_GUEST

namespace {

// What X_Init sets up, per list. The texts are {text id, field}; `zero`, `one`, `minus_one` are
// fields set to 0, 1, -1 and `float_zero` fields set to 0.0f before the icons load.
struct FileListInitLayout {
  const FileListLayout& l;
  uint32_t text_ids[18][2];
  uint32_t texts;            // how many of text_ids
  uint32_t zero[10], zeros;  // (and their count)
  uint32_t one[4], ones;
  uint32_t minus_one;        // 0 = none
  uint32_t float_zero[2];
  uint32_t slots;        // the first slot's record (0x27C bytes per slot): +0 used, +8 file name, ...
  uint32_t slot_label;   // the text put (L"%s") into each slot's +0xC8 (text 0x279E)
  uint32_t panel, node;  // where it keeps the panel and the node it is working on
  uint32_t ints;         // the layout ints read from the SL14 nodes (DrawSlots' `ints`)
  uint32_t sprite;       // the portrait sprite (DrawSlots' `sprite`)
  uint32_t char_ids;     // 41 character ids per slot
  uint32_t dummy3_frame; // the frame of the SL14 0_DUMMY3 clone
};
const FileListInitLayout kLoadInit = {
    kLoadList,
    {{0x2735, 0x12B24}, {0x2719, 0x12B28}, {0x271A, 0x12B2C}, {0x27BC, 0x12B30}, {0x279E, 0x12B38},
     {0x279F, 0x12B3C}, {0x27AA, 0x12B40}, {0x0641, 0x12B44}, {0x27A7, 0x12B48}, {0x27A9, 0x12B4C},
     {0x27A8, 0x12B50}, {0x27AC, 0x12B54}, {0x27B8, 0x12B58}, {0x27B9, 0x12B5C}, {0x27BA, 0x12B60},
     {0x2753, 0x12B64}},
    16,
    {0x1510, 0x1514, 0x874, 0x1520, 0x888, 0x88C, 0x87C},
    7,
    {0x878, 0x880, 0x884},
    3,
    0,
    {0x151C, 0x1518},
    0x8A8, 0x12B38, 0x34, 0x3C, 0x44, 0x3D0, 0x8C, 4};
const FileListInitLayout kSaveInit = {
    kSaveList,
    {{0x2722, 0x30}, {0x2719, 0x34}, {0x271A, 0x38}, {0x27BC, 0x3C}, {0x279E, 0x4CDC}, {0x279F, 0x4CE0},
     {0x27AA, 0x4CE4}, {0x0641, 0x4CE8}, {0x27A7, 0x4CF0}, {0x27A6, 0x4CF4}, {0x27A3, 0x4CF8},
     {0x27A4, 0x4CFC}, {0x27A5, 0x4D00}, {0x27AB, 0x4D04}, {0x27B8, 0x4D08}, {0x27B9, 0x4D0C},
     {0x27BA, 0x4D10}, {0x2753, 0x4D14}},
    18,
    {0x4CCC, 0x4CD0, 0x884, 0x1528, 0x898, 0x89C, 0x88C},
    7,
    {0x888, 0x890, 0x894},
    3,
    0x4CD4,
    {0x1524, 0x1520},
    0x8B8, 0x4CDC, 0x44, 0x4C, 0x54, 0x3E0, 0x9C, 3};

// X_Init(list, caller): takes the list's texts, keeps the caller (+0x2C), resets the state, loads
// the panel texture (%sICON\CHAR\SMALL\UH000 with the data root [825E2840]+0x40, resource manager
// slot 0x40) and clears the five slots (no icon, the 41 character ids -1, not used, file name
// SAVE01..SAVE05 from 825C08FC, an empty text and the label at +0xC8). Then on the Global scene
// (+scene): the SL15 highlight groups (Group2 off, 3-6 on) and SL16 (Group5 on, 1-4 off); on SL14
// a clone of 0_DUMMY3, the HighestLV icon node (hidden), the positions of RoleLV, RoleName,
// 0_README1, 0_DUMMY2 and 0_DUMMY51 as ints (the last one places the portrait sprite, coloured
// 255,255,255,255 by its slot 0x54), the GameClear mark off; then on SL15 and SL16 the rows
// 0_DUMMY*/0_README*: each group of five shares one clone, the rows of a group at frames 0..5
// (SL15) or 0 / 1..5 (SL16). Quirk kept: the SL16 0_README clone is named from the stack copy
// of SL15's 0_DUMMY name, made earlier, not from its own node.
void FileList_Init(PPCContext& ctx, u8* base, const FileListInitLayout& n) {
  const FileListLayout& l = n.l;
  const uint32_t list = ctx.r3.u32, caller = ctx.r4.u32;
  Frame frame(ctx, base, 0x230);
  const uint32_t path = frame.At(0xA0);
  const uint32_t name_copy = frame.At(0x60);
  const uint32_t texts = Load32(base, GM(ctx, base) + 0xC0);
  for (uint32_t i = 0; i < n.texts; ++i) Store32(base, list + n.text_ids[i][1], Text(ctx, base, texts, n.text_ids[i][0]));

  const uint32_t zero_f = Load32(base, 0x82000CDC);  // 0.0f
  Store32(base, list + 0x2C, caller);
  for (uint32_t i = 0; i < n.zeros; ++i) Store32(base, list + n.zero[i], 0);
  for (uint32_t i = 0; i < n.ones; ++i) Store32(base, list + n.one[i], 1);
  if (n.minus_one) Store32(base, list + n.minus_one, uint32_t(-1));
  for (uint32_t at : n.float_zero) Store32(base, list + at, zero_f);

  CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82005488, Load32(base, Load32(base, 0x825E2840) + 0x40));
  Store32(base, list + l.panel_texture, uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0)));

  for (uint32_t i = 0; i < 5; ++i) {
    const uint32_t slot = list + n.slots + i * 0x27C;
    Store32(base, list + l.icons + 4 * i, 0);
    for (uint32_t k = 0; k < 41; ++k) Store32(base, list + n.char_ids + i * 0xA4 + 4 * k, uint32_t(-1));
    Store32(base, slot - 4, 0);
    Store32(base, slot, 0);
    Store32(base, slot + 4, 0);
    uint32_t from = Load32(base, 0x825C08FC + 4 * i), to = slot + 8;  // strcpy, inline
    for (uint8_t c;; ++from, ++to) {
      c = Load8(base, from);
      Store8(base, to, c);
      if (c == 0) break;
    }
    CallPure(ctx, base, 0x8220B288, sub_8220B288, slot + 0x48, 0x82001F30);  // L""
    G(820C8758, slot + 0xC8, 0x82002350, Load32(base, list + n.slot_label));  // L"%s"
  }

  constexpr uint32_t kGlobal = 0x82000B38, kSL14 = 0x82005EE4, kSL15 = 0x82005EF4, kSL16 = 0x82005EEC;
  constexpr uint32_t kGroup1 = 0x8200274C, kGroup2 = 0x8200260C, kGroup3 = 0x82002604, kGroup4 = 0x82002A50,
                     kGroup5 = 0x82002808, kGroup6 = 0x82002A48;
  constexpr uint32_t kCloneName = 0x82005028;
  const uint32_t scene = Load32(base, GM(ctx, base) + 0xEC);
  Store32(base, list + l.scene, scene);
  const uint32_t global = uint32_t(G(821F5B20, scene, kGlobal));
  const uint32_t sl15 = uint32_t(G(821F64F0, global, kSL15));
  Store32(base, FindChild(ctx, base, sl15, kGroup2) + 0x25C, 0);
  for (uint32_t g : {kGroup3, kGroup4, kGroup5, kGroup6}) Store32(base, FindChild(ctx, base, sl15, g) + 0x25C, 1);
  const uint32_t sl16 = uint32_t(G(821F64F0, global, kSL16));
  Store32(base, FindChild(ctx, base, sl16, kGroup5) + 0x25C, 1);
  for (uint32_t g : {kGroup1, kGroup2, kGroup3, kGroup4}) Store32(base, FindChild(ctx, base, sl16, g) + 0x25C, 0);

  auto open_panel = [&](uint32_t name) {
    const uint32_t layer = uint32_t(G(821F5B20, Load32(base, list + l.scene), kGlobal));
    Store32(base, list + n.panel, uint32_t(G(821F64F0, layer, name)));
  };
  auto panel = [&] { return Load32(base, list + n.panel); };
  auto find = [&](uint32_t name) { return FindChild(ctx, base, panel(), name); };
  auto node = [&] { return Load32(base, list + n.node); };
  // A new clone named `clone_name` on the current node, at `frame_no`.
  auto clone_on_node = [&](uint32_t clone_name, uint32_t frame_no) {
    const uint32_t first = uint32_t(G(822020E0, panel(), kCloneName));
    const uint32_t clone = uint32_t(G(82201080, first, clone_name));
    Store32(base, node() + 0x4A0, clone);
    G(821FE2C8, node(), frame_no);
    return clone;
  };
  // The node `name` takes `clone` at `frame_no`.
  auto share = [&](uint32_t name, uint32_t clone, uint32_t frame_no) {
    const uint32_t found = find(name);
    Store32(base, list + n.node, found);
    Store32(base, found + 0x4A0, clone);
    G(821FE2C8, node(), frame_no);
  };
  auto ints = [&](uint32_t at, uint32_t from, uint32_t field) {
    Store32(base, list + n.ints + at, uint32_t(Fctiwz(LoadF32(base, from + field))));
  };

  // SL14
  open_panel(kSL14);
  Store32(base, list + n.node, find(0x82003348));  // "0_DUMMY3"
  clone_on_node(node() + 0x15C, n.dummy3_frame);
  const uint32_t highest = find(0x82005ED8);  // "HighestLV"
  Store32(base, list + l.icon_node, highest);
  Store32(base, highest + 0x49C, 0);
  const uint32_t role_lv = find(0x82005ED0);  // "RoleLV"
  ints(0x24, role_lv, 0x1C);
  ints(0x28, role_lv, 0x20);
  const uint32_t role_name = find(0x82005EC4);  // "RoleName"
  ints(0x2C, role_name, 0x1C);
  ints(0x30, role_name, 0x20);
  const uint32_t readme1 = find(0x820023EC);  // "0_README1"
  ints(0x0, readme1, 0x1C);
  ints(0x4, readme1, 0x20);
  ints(0x8, readme1, 0x44);
  ints(0xC, readme1, 0x48);
  const uint32_t dummy2 = find(0x820023F8);  // "0_DUMMY2"
  ints(0x14, dummy2, 0x1C);
  ints(0x18, dummy2, 0x20);
  ints(0x1C, dummy2, 0x44);
  {  // the height goes through the stack (stfd, lwz) into two fields
    const int32_t h = Fctiwz(LoadF32(base, dummy2 + 0x48));
    Store64(base, frame.At(0x50), uint64_t(int64_t(h)));
    Store32(base, list + n.ints + 0x10, uint32_t(h));
    Store32(base, list + n.ints + 0x20, uint32_t(h));
  }
  const uint32_t dummy51 = find(0x820022E8);  // "0_DUMMY51"
  const uint32_t sprite = list + n.sprite;
  Store32(base, sprite - 0xC, uint32_t(Fctiwz(LoadF32(base, dummy51 + 0x1C))));
  Store32(base, sprite - 0x8, uint32_t(Fctiwz(LoadF32(base, dummy51 + 0x20))));
  Store32(base, sprite - 0x4, uint32_t(Fctiwz(LoadF32(base, dummy51 + 0x44))));
  const uint32_t one_f = Load32(base, 0x82000CEC);  // 1.0f
  Store32(base, sprite + 0x470, zero_f);
  Store32(base, sprite + 0x478, one_f);
  Store32(base, sprite + 0x474, one_f);
  Store32(base, sprite + 0x46C, zero_f);
  {  // the sprite's size, both ways, from the width (lwa, std, lfd, fcfid, frsp)
    const int64_t w = int64_t(int32_t(Load32(base, sprite - 4)));
    Store64(base, frame.At(0x50), uint64_t(w));
    const float size = float(double(w));
    StoreF32(base, sprite + 0x44, size);
    StoreF32(base, sprite + 0x48, size);
  }
  CallVirtual(ctx, base, sprite, 0x54, 0xFF, 0xFF, 0xFF, 0xFF);
  Store32(base, sprite + 0x25C, 1);
  Store32(base, sprite + 0x24, Load32(base, 0x82001120));  // 0.1f
  Store32(base, find(0x82005EB8) + 0x25C, 0);              // "GameClear"

  constexpr uint32_t kDummy = 0x82002270, kDummy1 = 0x8200229C, kDummy11 = 0x82002290, kDummy111 = 0x82002284,
                     kDummy1111 = 0x82002278;
  constexpr uint32_t kReadme = 0x82002404, kReadme1 = 0x820023EC, kReadme11 = 0x82005EAC,
                     kReadme111 = 0x82005EA0, kReadme1111 = 0x82005E90;

  // SL15: the 0_DUMMY row (named from a stack copy of the node's name) and 0_README rows.
  open_panel(kSL15);
  Store32(base, list + n.node, find(kDummy));
  {
    uint32_t from = node() + 0x15C, to = name_copy;
    for (uint8_t c;; ++from, ++to) {
      c = Load8(base, from);
      Store8(base, to, c);
      if (c == 0) break;
    }
  }
  uint32_t clone = clone_on_node(name_copy, 0);
  for (uint32_t name : {kDummy1, kDummy11, kDummy111, kDummy1111}) share(name, clone, 0);
  Store32(base, list + n.node, find(kReadme));
  clone = clone_on_node(node() + 0x15C, 1);
  share(kReadme1, clone, 2);
  share(kReadme11, clone, 3);
  share(kReadme111, clone, 4);
  share(kReadme1111, clone, 5);

  // SL16: the 0_README rows (named from the SL15 copy) at frame 0, then the 0_DUMMY rows.
  open_panel(kSL16);
  Store32(base, list + n.node, find(kReadme));
  clone = clone_on_node(name_copy, 0);
  for (uint32_t name : {kReadme1, kReadme11, kReadme111, kReadme1111}) share(name, clone, 0);
  Store32(base, list + n.node, find(kDummy));
  clone = clone_on_node(node() + 0x15C, 1);
  share(kDummy1, clone, 2);
  share(kDummy11, clone, 3);
  share(kDummy111, clone, 4);
  share(kDummy1111, clone, 5);
}
void Native_LoadFileList_Init(PPCContext& ctx, u8* base) { FileList_Init(ctx, base, kLoadInit); }
void Native_SaveFileList_Init(PPCContext& ctx, u8* base) { FileList_Init(ctx, base, kSaveInit); }
// The list itself (it writes up to its last text), and the nodes the last Init left in +icon_node
// (HighestLV, +0x49C) and +node (SL16's 0_DUMMY1111, +0x4A0), which a new Init finds again. (The
// other nodes it marks are found inside and not watched.)
template <const FileListInitLayout& N, uint32_t Size>
void W_FileList_Init(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t list = c.r3.u32;
  w.push_back({list, Size});
  if (const uint32_t node = Load32(base, list + N.l.icon_node)) w.push_back({node + 0x49C, 4});
  if (const uint32_t node = Load32(base, list + N.node)) w.push_back({node + 0x4A0, 4});
}
