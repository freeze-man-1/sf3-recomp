// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The option screen (OptionMenu, 0x168 bytes): building its node layout and drawing its rows.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C9770)  // Text_Get(text table, id): a wide string
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw(bar, entries, count)
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7, r8 colour, f1 x, f2 y, f3-f8)
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scene, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_821FE328)  // (node: bind image (r4, r5) of its atlas +4A0 as its texture)
SF3_GUEST(sub_82201080)  // (node clone: second step (clone, name): the atlas)
SF3_GUEST(sub_822020E0)  // (node clone: first step (layer, name))
SF3_GUEST(sub_8220B288)  // wcscpy
#undef SF3_GUEST

namespace {

constexpr uint32_t kOptGlobalManager = 0x825E16E0;  // what GlobalManager_Get returns

uint32_t OptGM(PPCContext& ctx, u8* base) { return uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)); }

// The watch of OptionMenu_BuildLayout: the menu's fields up to +154, and the atlas pointer (+4A0)
// of the seven nodes it gives an atlas to. Those nodes are found by the function itself, so the
// watch can only take the ones the fields already point at on entry (the same nodes when the
// layout is built again; none the first time).
void W_OptBuildLayout(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t menu = c.r3.u32;
  w.push_back({menu, 0x154});
  for (uint32_t at : {0x34u, 0x40u, 0x60u, 0x80u, 0xA0u, 0xC0u, 0xE0u})
    if (const uint32_t node = Load32(base, menu + at)) w.push_back({node + 0x4A0, 4});
}

// OptionMenu_BuildLayout(menu): finds the screen's nodes. The "Option" layer of the UI scene
// (GlobalManager+E8) gives two roots: the panel (+2C, child "01") and the cursor layer (+30, child
// "02"). Each of the four rows (row i: label, "Off" text and the values 1..5) is found twice, in
// the panel (white rows) and in the cursor layer (the highlighted copy), from +34 to +110 (the
// order below is the original's: the list of names is in the game's data). Seven nodes get an atlas
// cloned from the panel or cursor layer ("bigphoto" for the picture, "option" for the row frames)
// and an image of it. Last, the texts: the title +130, the row labels +134..+140, "Off" +144, and
// the button help +148/+14C/+150.
void Native_OptionMenu_BuildLayout(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  constexpr uint32_t kName01 = 0x82005028;  // "01"
  constexpr uint32_t kOption = 0x820062D0;   // "option"
  auto root = [&](uint32_t child) {
    const uint32_t layer = uint32_t(G(821F5B20, Load32(base, OptGM(ctx, base) + 0xE8), 0x820062E4));  // "Option"
    return uint32_t(G(821F64F0, layer, child));
  };
  auto find = [&](uint32_t at, uint32_t parent, uint32_t name) {
    Store32(base, menu + at, FindChild(ctx, base, Load32(base, menu + parent), name));
  };
  auto atlas = [&](uint32_t at, uint32_t parent, uint32_t name, uint32_t image, uint32_t flag) {
    const uint32_t clone = uint32_t(G(822020E0, Load32(base, menu + parent), kName01));
    Store32(base, Load32(base, menu + at) + 0x4A0, uint32_t(G(82201080, clone, name)));
    G(821FE328, Load32(base, menu + at), image, flag);
  };
  Store32(base, menu + 0x2C, root(kName01));
  Store32(base, menu + 0x30, root(0x82001BC4));  // "02"

  // (field, parent field, name)
  struct Find {
    uint32_t at, parent, name;
  };
  constexpr uint32_t P = 0x2C, C = 0x30;
  auto finds = [&](std::initializer_list<Find> list) {
    for (const Find& f : list) find(f.at, f.parent, f.name);
  };
  finds({{0x34, P, 0x8200229C}});  // "0_DUMMY1"
  atlas(0x34, P, 0x820062D8, 2, 1);  // "bigphoto"
  finds({{0x38, P, 0x82002270}, {0x3C, P, 0x820023F8}, {0x40, P, 0x820054A4}});
  atlas(0x40, P, kOption, 0, 0);
  finds({{0x44, P, 0x820062BC}, {0x48, P, 0x820062A8}, {0x4C, P, 0x82006294}, {0x50, P, 0x8200627C},
         {0x54, P, 0x82006264}, {0x58, P, 0x8200624C}, {0x5C, C, 0x820023F8}, {0x60, C, 0x8200623C}});
  atlas(0x60, C, kOption, 0, 0);
  finds({{0x64, C, 0x82006230}, {0x68, C, 0x82006220}, {0x6C, C, 0x82006210}, {0x70, C, 0x82006200},
         {0x74, C, 0x820061F0}, {0x78, C, 0x820061DC}, {0x7C, P, 0x8200263C}, {0x80, P, 0x82003348}});
  atlas(0x80, P, kOption, 1, 0);
  finds({{0x84, P, 0x820061C8}, {0x88, P, 0x820061B4}, {0x8C, P, 0x820061A0}, {0x90, P, 0x82006188},
         {0x94, P, 0x82006170}, {0x98, P, 0x82006158}, {0x9C, C, 0x8200263C}, {0xA0, C, 0x8200614C}});
  atlas(0xA0, C, kOption, 1, 0);
  finds({{0xA4, C, 0x82006140}, {0xA8, C, 0x82006134}, {0xAC, C, 0x82006124}, {0xB0, C, 0x82006114},
         {0xB4, C, 0x82006104}, {0xB8, C, 0x820060F4}, {0xBC, P, 0x82002630}, {0xC0, P, 0x820052B4}});
  atlas(0xC0, P, kOption, 2, 0);
  finds({{0xC4, P, 0x820060E0}, {0xC8, P, 0x820060CC}, {0xCC, P, 0x820060B8}, {0xD0, P, 0x820060A4},
         {0xD4, P, 0x8200608C}, {0xD8, P, 0x82006074}, {0xDC, C, 0x820022F4}, {0xE0, C, 0x82006068}});
  atlas(0xE0, C, kOption, 2, 0);
  finds({{0xE4, C, 0x820022E8}, {0xE8, C, 0x820052F4}, {0xEC, C, 0x8200605C}, {0xF0, C, 0x8200604C},
         {0xF4, C, 0x8200603C}, {0xF8, C, 0x8200602C}, {0xFC, P, 0x8200601C}, {0x100, C, 0x8200601C},
         {0x104, C, 0x82001F28}, {0x108, C, 0x8200274C}, {0x10C, C, 0x8200260C}, {0x110, C, 0x82002604}});
  // "Group", "Group1".."Group3": the highlight of each row

  const uint32_t texts = Load32(base, OptGM(ctx, base) + 0xC0);
  constexpr std::pair<uint32_t, uint32_t> kTexts[] = {{0x130, 0x2749}, {0x134, 0x275D}, {0x138, 0x275E},
                                                      {0x13C, 0x275F}, {0x140, 0x2719}, {0x148, 0x2719},
                                                      {0x14C, 0x271A}, {0x150, 0x2760}, {0x144, 0x2761}};
  for (const auto& [at, id] : kTexts) Store32(base, menu + at, uint32_t(G(820C9770, texts, id)));
}

// The watch of OptionMenu_DrawItems: the text drawer's mode (GlobalManager+4, +38).
void W_OptDrawItems(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kOptGlobalManager + 4) + 0x38, 4});
}

// OptionMenu_DrawItems(menu): draws the panel (+2C), then each of the four rows: rows 0..2 have
// a label, "Off" and the values 1..5 in grey, and the current value (+124/+128/+12C; 0 = "Off",
// else "%d") in white over the node of that value; row 3 is a label only. The row under the
// cursor (+118) is skipped in that pass. Then the button help (texts +148/+14C/+150 with buttons
// 1, 0 and 4) on [825E1FBC], the title (+38) in the drawer's mode 2, the cursor row's highlight
// (Group +104 + 4 * row) and the cursor row again in the cursor layer, its label in yellow.
// Quirk kept: the "back" row (3) highlighted takes its x from +100 and its y from +FC.
void Native_OptionMenu_DrawItems(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x300);
  const uint32_t text_buffer = frame.At(0x90);
  const uint32_t drawer = Load32(base, OptGM(ctx, base) + 4);
  G(821FE0D8, Load32(base, menu + 0x2C));
  Store32(base, Load32(base, OptGM(ctx, base) + 4) + 0x38, 1);

  constexpr uint32_t kWhite = 0xFFFFFFFF, kGrey = 0xFF878787, kYellow = 0xFFFFFF22;
  auto draw = [&](uint32_t text, uint32_t colour, double x, double y) {
    ctx.r3.u64 = drawer;
    ctx.r6.u64 = text;
    ctx.r7.u64 = 0;
    ctx.r8.u64 = uint64_t(int64_t(int32_t(colour)));
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CEC);  // 1
    ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);  // 5000
    ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, 0x82000CDC);  // 0
    CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
  };
  auto at_node = [&](uint32_t field, uint32_t text, uint32_t colour) {
    const uint32_t node = Load32(base, menu + field);
    draw(text, colour, LoadF32(base, node + 0x1C), LoadF32(base, node + 0x20));
  };
  // One row: its label at `nodes`, "Off" and 1..5 from nodes + 8, then its value.
  auto row = [&](uint32_t nodes, uint32_t label, uint32_t label_colour, uint32_t value_field) {
    at_node(nodes, Load32(base, menu + label), label_colour);
    at_node(nodes + 8, Load32(base, menu + 0x144), kGrey);  // "Off"
    for (uint32_t i = 0; i < 5; ++i) at_node(nodes + 0xC + 4 * i, 0x820062EC + 4 * i, kGrey);  // L"1".."5"
    const uint32_t value = Load32(base, menu + value_field);
    if (value == 0)
      CallPure(ctx, base, 0x8220B288, sub_8220B288, text_buffer, Load32(base, menu + 0x144));
    else
      G(820C8758, text_buffer, 0x82001838, value);  // L"%d"
    at_node(nodes + 8 + 4 * Load32(base, menu + value_field), text_buffer, kWhite);
  };
  auto cursor = [&] { return Load32(base, menu + 0x118); };

  if (cursor() != 0) row(0x3C, 0x134, kWhite, 0x124);
  if (cursor() != 1) row(0x7C, 0x138, kWhite, 0x128);
  if (cursor() != 2) row(0xBC, 0x13C, kWhite, 0x12C);
  if (cursor() != 3) at_node(0xFC, Load32(base, menu + 0x140), kWhite);

  const uint32_t help = frame.At(0x70);  // {button, text} x 3
  Store32(base, help + 0x0, 0);
  Store32(base, help + 0x4, Load32(base, menu + 0x148));
  Store32(base, help + 0x8, 1);
  Store32(base, help + 0xC, Load32(base, menu + 0x14C));
  Store32(base, help + 0x10, 4);
  Store32(base, help + 0x14, Load32(base, menu + 0x150));
  G(820DE2B0, Load32(base, 0x825E1FBC), help, 3);

  Store32(base, Load32(base, OptGM(ctx, base) + 4) + 0x38, 2);
  at_node(0x38, Load32(base, menu + 0x130), kWhite);
  G(821FE0D8, Load32(base, menu + 0x104 + 4 * cursor()));
  switch (cursor()) {
    case 0: row(0x5C, 0x134, kYellow, 0x124); break;
    case 1: row(0x9C, 0x138, kYellow, 0x128); break;
    case 2: row(0xDC, 0x13C, kYellow, 0x12C); break;
    case 3:
      draw(Load32(base, menu + 0x140), kYellow, LoadF32(base, Load32(base, menu + 0x100) + 0x1C),
           LoadF32(base, Load32(base, menu + 0xFC) + 0x20));
      break;
    default: break;
  }
}
