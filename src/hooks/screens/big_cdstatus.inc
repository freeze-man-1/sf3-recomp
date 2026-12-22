// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The character detail screen's status page (page 1: the stats, attributes and resistances beside
// the turning 3D model) and its weapon panel (page 3, and under the equipment pages), native. The
// screen's other functions and the kCD*/CD_* helpers are in chardetail.inc.
//
// WSCharDetail fields used here: +14 the value of the gradient bar, +18 the number of weapon
// slots, +18E04.. the six stats and +18E1C/+18E34 the six attributes and resistances (from
// CollectStats), +18E58.. nine "slot is filled" flags, +18EEC the source (3 = a battle unit),
// +18EFC/+18F04/+18F0C/+18F30 four UI layers (+18F04 the one with the red bar), +18F50 "show
// the gradient bar", +18F54 the character id for the portrait, +18F68/+18F6C the red bar's
// ratio and width, +18F70 the 3D model, +18F7C/+19044 "skip the model this frame", +19048 "the
// model is shown", +19058.. the colours (from CollectStats/FormatStatusTexts), +190C4.. +19160 the
// texts (FormatStatusTexts), +19234.. the summary's number texts.

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_821788B8)  // (text drawer: r3 drawer, r6 text, r7 align, r8 colour, f1 x, f2 y, f3-f4 scale, f5-f8)
SF3_GUEST(sub_8220B540)  // ceil(f1)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(icons, type, index, binding, sub): the sprite
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(r5 sprite, r6 colour, r7 align, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_82179048)  // (drawer, r8/r9 two colours, f1 x, f2 y, f3 w, f4 h): draws a gradient bar
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(r5 type, r6 marked, r7, r8 colour, r9 align, f1 x, f2 y)
SF3_GUEST(sub_82187588)  // D3DDevice_SetRenderState_ZEnable(device, on)
SF3_GUEST(sub_821875C8)  // D3DDevice_SetRenderState_ZWriteEnable(device, on)
SF3_GUEST(sub_820C8758)  // swprintf
SF3_GUEST(sub_8216D958)  // WSCharDetail_DrawButtonHelp(screen)
SF3_GUEST(sub_820C9770)  // (game texts, id): the text of that id
SF3_GUEST(sub_821E4A70)  // (render target): sets it
SF3_GUEST(sub_821E3600)  // (): the current render target
SF3_GUEST(sub_821E39E8)  // GameRenderTarget_BeginFrame(target)
SF3_GUEST(sub_82186EF8)  // D3DDevice_Set2E4CBit31(device, v)
SF3_GUEST(sub_82188440)  // (device, v): a render-state bit
SF3_GUEST(sub_82188910)  // D3DDevice_SetSamplerFilterB(device, sampler, v)
SF3_GUEST(sub_82188768)  // D3DDevice_SetSamplerFilterA(device, sampler, v)
SF3_GUEST(sub_821DFFE8)  // (texture, 0, 0): binds it
SF3_GUEST(sub_821E0030)  // (6, 2, 825C8EF0, 4): clears the target
SF3_GUEST(sub_820FBBC8)  // (matrix, 825E7F60, r6 1, f1 180): the camera
SF3_GUEST(sub_820DDED8)  // SceneLight_Enter(lights, 0, matrix)
SF3_GUEST(sub_821E4048)  // Model_SetShaderCamera(camera)
SF3_GUEST(sub_82121320)  // (model +50, 0): draws the model
SF3_GUEST(sub_820DDF88)  // SceneLight_Leave(lights)
SF3_GUEST(sub_821E3A60)  // (render target): ends the frame and restores it
#undef SF3_GUEST

// Scene node names.
constexpr uint32_t kStatGroup3 = 0x82002604, kStatGroup4 = 0x82002A50, kStatGroup31 = 0x82004D38,
                   kStatGroup41 = 0x820054BC;
constexpr uint32_t kStatDummy = 0x82002270, kStatDummy1 = 0x8200229C, kStatDummy4 = 0x820022DC;
constexpr uint32_t kStatReadme = 0x82002404, kStatReadme4 = 0x8200513C;
constexpr uint32_t kStatIconWater3 = 0x82005148, kStatIconSword = 0x82005124;
constexpr uint32_t kStatExp = 0x8200516C, kStatNext = 0x82005178, kStatRed = 0x82005180;
constexpr uint32_t kStatSlash = 0x82002794;    // L"/"
constexpr uint32_t kStatDevice = 0x825E86D8;   // the D3D device
constexpr uint32_t kStatRenderer = 0x825E27D4; // +C: the model's render target
constexpr uint32_t kStatCamera = 0x825E2484;   // +134: the camera
constexpr uint64_t kStatWhite = ~0ull;         // li -1

// The original's float arithmetic: each single-precision result rounded to float.
double StatF(double v) { return double(float(v)); }
double StatFma(double a, double b, double c) { return double(float(std::fma(a, b, c))); }
double StatK(const u8* base, uint32_t at) { return LoadF32(base, at); }

// The text drawer 821788B8: `text` at (x, y), scale `scale` both ways, size 5000, the last two 0.
void StatText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t align, uint64_t colour, double x,
              double y, double scale = 1.0) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = scale;
  ctx.f4.f64 = scale;
  ctx.f5.f64 = 5000.0;
  ctx.f6.f64 = 5000.0;
  ctx.f7.f64 = 0.0;
  ctx.f8.f64 = 0.0;
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}

// The icon manager's (GlobalManager+114) icon `type`/`index` put into `binding` and drawn at (x, y)
// at its own size (-1, -1).
void StatIcon(PPCContext& ctx, u8* base, uint32_t binding, uint32_t type, uint32_t index, double x, double y) {
  const uint32_t gm = CD_Manager(ctx, base);
  ctx.r5.u64 = G(820DCF08, Load32(base, gm + 0x114), type, index, binding, 0);
  ctx.r6.u64 = kStatWhite;
  ctx.r7.u64 = 0;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = StatK(base, 0x82000CE0);  // -1
  ctx.f4.f64 = StatK(base, 0x82000CE0);
  CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
}

// The heading text (+19158) at the 0_DUMMY1 node: centred on it (x + w / 2, y), scale 1.3, with
// the drawer's flag (+38) at 2 while it is drawn, 1 after.
void StatTitle(PPCContext& ctx, u8* base, uint32_t screen, uint32_t drawer, double x, double y, double w) {
  Store32(base, Load32(base, CD_Manager(ctx, base) + 4) + 0x38, 2);
  StatText(ctx, base, drawer, Load32(base, screen + 0x19158), 1, kStatWhite, StatFma(w, StatK(base, 0x82000E0C), x), y,
           StatK(base, 0x82004FBC));
  Store32(base, Load32(base, CD_Manager(ctx, base) + 4) + 0x38, 1);
}

// The summary block at the 0_README node of the layer at [root_at], laid out in a 4x4 grid of its
// size (rows rounded up): four labels down the left (+190C4..+190D0), the label +1915C and the
// texts the screen formats (+19234; +19244 / +19364 and +19264 / +19344 as two "a / b" pairs;
// the label +19160 with +19184; the labels +1911C/+19150 with +19164/+19174 in the colours
// +19058/+1905C).
void StatSummary(PPCContext& ctx, u8* base, uint32_t screen, uint32_t drawer, uint32_t root_at) {
  const uint32_t readme = FindChild(ctx, base, Load32(base, root_at), kStatReadme);
  const double h = LoadF32(base, readme + 0x48), w = LoadF32(base, readme + 0x44);
  const double x0 = LoadF32(base, readme + 0x1C), y0 = LoadF32(base, readme + 0x20);
  const double quarter = StatK(base, 0x82001648);
  ctx.f1.f64 = StatF(h * quarter);
  const double col = StatF(w * quarter);
  GuestCall(0x8220B540, sub_8220B540, ctx, base, 0, kF1, true);  // ceil
  const double row = StatF(ctx.f1.f64);
  const double two = StatK(base, 0x82001664), three = StatK(base, 0x82001638), four = StatK(base, 0x82001660);
  const double c24 = StatK(base, 0x820039C0), c8 = StatK(base, 0x82004FEC);
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  const auto text = [&](uint32_t t, uint32_t align, uint64_t colour, double x, double y) {
    StatText(ctx, base, drawer, t, align, colour, x, y);
  };
  text(field(0x190C4), 0, kStatWhite, x0, y0);
  const double y1 = StatF(row + y0);
  text(field(0x190C8), 0, kStatWhite, x0, y1);
  const double y2 = StatFma(row, two, y0);
  text(field(0x190CC), 0, kStatWhite, x0, y2);
  const double y3 = StatFma(row, three, y0);
  text(field(0x190D0), 0, kStatWhite, x0, y3);
  text(field(0x1915C), 0, kStatWhite, StatF(StatFma(col, two, x0) - c24), y0);
  const double xa = StatF(StatF(col + x0) - c24);
  text(screen + 0x19234, 2, kStatWhite, StatF(StatF(xa + StatK(base, 0x82005168)) - four), y1);
  const double xm = StatF(StatF(StatF(xa + StatK(base, 0x82005164)) - four) + StatK(base, 0x82005160));
  text(screen + 0x19244, 2, kStatWhite, xm, y2);
  const double xs = StatF(xa + StatK(base, 0x8200515C));
  text(kStatSlash, 0, kStatWhite, xs, y2);
  const double xr = StatF(xa + StatK(base, 0x82005158));
  text(screen + 0x19364, 2, kStatWhite, xr, y2);
  text(screen + 0x19264, 2, kStatWhite, xm, y3);
  text(kStatSlash, 0, kStatWhite, xs, y3);
  text(screen + 0x19344, 2, kStatWhite, xr, y3);
  const double x3 = StatF(StatFma(col, three, x0) - StatK(base, 0x82001F34));
  text(field(0x1911C), 0, kStatWhite, x3, y2);
  text(field(0x19150), 0, kStatWhite, x3, y3);
  const double x4 = StatF(StatF(StatFma(col, four, x0) - c8) + c8);
  text(screen + 0x19164, 2, field(0x19058), x4, y2);
  text(screen + 0x19174, 2, field(0x1905C), x4, y3);
  text(field(0x19160), 0, kStatWhite, xs, y1);
  text(screen + 0x19184, 2, kStatWhite, x4, y1);
}

// The red bar of the shared layer (+18F04): its "Red" node gets the width +18F6C x the ratio
// +18F68, Group4 is drawn, and the width is put back.
void StatRedBar(PPCContext& ctx, u8* base, uint32_t screen) {
  const uint32_t root_at = screen + 0x18F04;
  const float width = float(double(LoadF32(base, screen + 0x18F68)) * double(LoadF32(base, screen + 0x18F6C)));
  StoreF32(base, FindChild(ctx, base, Load32(base, root_at), kStatRed) + 0x44, width);
  G(821FE0D8, FindChild(ctx, base, Load32(base, root_at), kStatGroup4));
  const float full = LoadF32(base, screen + 0x18F6C);
  StoreF32(base, FindChild(ctx, base, Load32(base, root_at), kStatRed) + 0x44, full);
}

// The drawer's flag (+38). The nodes whose +25C, +44 the functions set are found inside and not
// watched.
void W_StatDrawer(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kCDGlobalManager + 4) + 0x38, 4});
}

// WSCharDetail_DrawWeaponPanel(screen, alone): the weapon panel of the layer at +18EFC.
// `alone` (page 3) draws that layer with its W_EXP_02/W_next nodes hidden, then shows them again;
// else (under the equipment page) the layer at +18F0C is drawn with its Group3/Group4 and
// Group31/Group41 hidden (the last two stay hidden). Then the heading, the summary, the portrait,
// the gradient bar (82179048 at +14 rows down, when +18F50), one row per slot (+18,
// at most nine shown: an icon of the slot's kind, marked when the slot has a weapon (+18E58..),
// and its text +190D4.. (+190DC for the first) when it has one), and the red bar.
void Native_WSCharDetail_DrawWeaponPanel(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, alone = ctx.r4.u32;
  static constexpr uint32_t kSlots[9] = {0x18E58, 0x18E60, 0x18E64, 0x18E70, 0x18E74,
                                         0x18E78, 0x18E88, 0x18E8C, 0x18E90};
  static constexpr uint32_t kNames[9] = {0x190DC, 0x190D4, 0x190D8, 0x190E0, 0x190E4,
                                         0x190E8, 0x190EC, 0x190F0, 0x190F4};
  static constexpr uint32_t kKinds[9] = {1, 2, 2, 3, 3, 3, 4, 4, 4};
  Frame frame(ctx, base, 0x5D0);
  const uint32_t binding = frame.At(0xA0);
  const uint32_t drawer = Load32(base, CD_Manager(ctx, base) + 4);
  CD_Manager(ctx, base);
  const uint32_t sp_at = screen + 0x18F0C, ed_at = screen + 0x18EFC;
  const uint32_t group3 = FindChild(ctx, base, Load32(base, sp_at), kStatGroup3);
  const uint32_t group4 = FindChild(ctx, base, Load32(base, sp_at), kStatGroup4);
  const uint32_t dummy1 = FindChild(ctx, base, Load32(base, ed_at), kStatDummy1);
  const double icon_x = LoadF32(base, FindChild(ctx, base, Load32(base, ed_at), kStatIconWater3) + 0x1C);
  const uint32_t water = FindChild(ctx, base, Load32(base, ed_at), kStatIconWater3);
  const double title_x = LoadF32(base, dummy1 + 0x1C), title_y = LoadF32(base, dummy1 + 0x20);
  const double title_w = LoadF32(base, dummy1 + 0x44), icon_y = LoadF32(base, water + 0x20);
  bool has[9];
  for (uint32_t i = 0; i < 9; ++i) has[i] = Load32(base, screen + kSlots[i]) != 0;

  const auto show = [&](uint32_t root_at, uint32_t name, uint32_t on) {
    Store32(base, FindChild(ctx, base, Load32(base, root_at), name) + 0x25C, on);
  };
  if (alone != 0) {
    show(ed_at, kStatExp, 0);
    show(ed_at, kStatNext, 0);
    G(821FE0D8, Load32(base, ed_at));
    show(ed_at, kStatExp, 1);
    show(ed_at, kStatNext, 1);
  } else {
    Store32(base, group3 + 0x25C, 0);
    Store32(base, group4 + 0x25C, 0);
    show(sp_at, kStatExp, 0);
    show(sp_at, kStatNext, 0);
    show(sp_at, kStatGroup31, 0);
    show(sp_at, kStatGroup41, 0);
    G(821FE0D8, Load32(base, sp_at));
    show(sp_at, kStatExp, 1);
    show(sp_at, kStatNext, 1);
    Store32(base, group3 + 0x25C, 1);
    Store32(base, group4 + 0x25C, 1);
  }
  StatTitle(ctx, base, screen, drawer, title_x, title_y, title_w);
  StatSummary(ctx, base, screen, drawer, ed_at);
  G(821FDF08, binding);
  StatIcon(ctx, base, binding, 1, Load32(base, screen + 0x18F54), icon_x, icon_y);

  // The slot rows from 0_README4: an icon column at 0_icon_sword, names at 0_DUMMY.
  const uint32_t readme4 = FindChild(ctx, base, Load32(base, ed_at), kStatReadme4);
  const uint32_t dummy = FindChild(ctx, base, Load32(base, ed_at), kStatDummy);
  const double mark_x = LoadF32(base, FindChild(ctx, base, Load32(base, ed_at), kStatIconSword) + 0x1C);
  double mark_y = LoadF32(base, FindChild(ctx, base, Load32(base, ed_at), kStatIconSword) + 0x20);
  const uint32_t sword = FindChild(ctx, base, Load32(base, ed_at), kStatIconSword);
  const double name_x = LoadF32(base, dummy + 0x1C);
  double y = LoadF32(base, readme4 + 0x20);
  const double sword_w = LoadF32(base, sword + 0x44);
  const double step = StatF(StatF(double(LoadF32(base, readme4 + 0x48)) + StatK(base, 0x82001EB0)) *
                            StatK(base, 0x82004FC0));  // (h + 5) / 9
  const double one = StatK(base, 0x82000CEC);
  if (Load32(base, screen + 0x18F50) != 0) {
    const double exp = StatF(double(int64_t(S32(Load32(base, screen + 0x14)))));
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFFFFFFFFFF643219ull;
    ctx.r9.u64 = 0x00643219;
    ctx.f1.f64 = StatF(sword_w + mark_x);
    ctx.f2.f64 = StatFma(exp, step, y);
    ctx.f3.f64 = StatF(double(LoadF32(base, readme4 + 0x44)) + sword_w);
    ctx.f4.f64 = StatF(step - StatK(base, 0x82001664));
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  }
  const double gap = StatK(base, 0x82005120);
  for (int32_t i = 0; i < S32(Load32(base, screen + 0x18)); ++i) {
    if (i <= 8) {
      ctx.r5.u64 = kKinds[i];
      ctx.r6.u64 = has[i] ? 1 : 0;
      ctx.r7.u64 = 0;
      ctx.r8.u64 = kStatWhite;
      ctx.r9.u64 = 0;
      ctx.f1.f64 = mark_x;
      ctx.f2.f64 = mark_y;
      CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
      if (Load32(base, screen + kSlots[i]) != 0)
        StatText(ctx, base, drawer, Load32(base, screen + kNames[i]), 0, kStatWhite, name_x,
                 i == 0 ? y : StatF(y - one));
    }
    y = StatF(step + y);
    mark_y = StatF(mark_y + gap);
  }
  StatRedBar(ctx, base, screen);
  G(821FDB18, binding);
}

// WSCharDetail_DrawStatusPage(screen): page 1. With the Z buffer off: the layer at +18F30
// (its +510 cleared for a battle unit (+18EEC = 3), else set) drawn with W_EXP_02/W_next hidden,
// the six stats (+18E04..), attributes (+18E1C) and resistances (+18E34) as "%d" on the stack,
// the summary and portrait, the stats table (labels +19120.., +19138.. and the values in the
// colours +19060.., +19078..), six element icons with the resistances, the red bar, the heading and
// the button help. Five texts by id are fetched and not used. Then, when the model is shown
// (+19048), the model's render target is set up (Z, sampler and render states, cleared), the Z
// buffer goes back on, the camera is built (820FBBC8 from the camera's matrix, slot 8) and, unless
// +18F7C or +19044 says to skip it, the model (+18F70) is drawn in the scene's light; +19044 is
// cleared and the frame ends. Quirk kept: the camera is built and the Z buffer turned back on
// whether the model is shown or not.
void W_WSCharDetail_DrawStatusPage(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  W_StatDrawer(w, c, base);
  w.push_back({c.r3.u32 + 0x19044, 4});
  if (const uint32_t layer = Load32(base, c.r3.u32 + 0x18F30)) w.push_back({layer + 0x510, 4});
}
void Native_WSCharDetail_DrawStatusPage(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x720);
  const uint32_t binding = frame.At(0x1F0), matrix = frame.At(0x1B0);
  const uint32_t sk_at = screen + 0x18F30, shared_at = screen + 0x18F04;
  const uint32_t dummy1 = FindChild(ctx, base, Load32(base, sk_at), kStatDummy1);
  const double title_x = LoadF32(base, dummy1 + 0x1C), title_y = LoadF32(base, dummy1 + 0x20);
  const double title_w = LoadF32(base, dummy1 + 0x44);
  const double label_x = LoadF32(base, FindChild(ctx, base, Load32(base, sk_at), kStatDummy) + 0x1C);
  // (0_DUMMY is looked up three times, once per field read, as in the original)
  double y = LoadF32(base, FindChild(ctx, base, Load32(base, sk_at), kStatDummy) + 0x20);
  const uint32_t dummy = FindChild(ctx, base, Load32(base, sk_at), kStatDummy);
  const double value_x = StatF(double(LoadF32(base, dummy + 0x44)) + label_x);
  const double label2_x = LoadF32(base, FindChild(ctx, base, Load32(base, sk_at), kStatDummy4) + 0x1C);
  const double value2_x =
      StatF(double(LoadF32(base, FindChild(ctx, base, Load32(base, shared_at), kStatDummy4) + 0x44)) + label2_x);
  const uint32_t drawer = Load32(base, CD_Manager(ctx, base) + 4);
  const auto device = [&] { return Load32(base, kStatDevice); };
  G(82187588, device(), 0);
  G(821875C8, device(), 0);
  Store32(base, Load32(base, sk_at) + 0x510, S32(Load32(base, screen + 0x18EEC)) == 3 ? 0 : 1);
  const auto show = [&](uint32_t name, uint32_t on) {
    Store32(base, FindChild(ctx, base, Load32(base, sk_at), name) + 0x25C, on);
  };
  show(kStatExp, 0);
  show(kStatNext, 0);
  G(821FE0D8, Load32(base, sk_at));
  show(kStatExp, 1);
  show(kStatNext, 1);

  // The numbers: stats (in the order of the table's rows), then attributes and resistances.
  static constexpr uint32_t kStatText[6] = {0xC0, 0x90, 0xB0, 0xD0, 0xE0, 0xA0};  // +18E04.. +18E18
  for (uint32_t i = 0; i < 6; ++i) G(820C8758, frame.At(kStatText[i]), kCDNumber, Load32(base, screen + 0x18E04 + 4 * i));
  for (uint32_t k = 0; k < 6; ++k) {
    G(820C8758, frame.At(0x150 + 0x10 * k), kCDNumber, Load32(base, screen + 0x18E1C + 4 * k));
    G(820C8758, frame.At(0xF0 + 0x10 * k), kCDNumber, Load32(base, screen + 0x18E34 + 4 * k));
  }
  const double icon_x = LoadF32(base, FindChild(ctx, base, Load32(base, sk_at), kStatIconWater3) + 0x1C);
  const double icon_y = LoadF32(base, FindChild(ctx, base, Load32(base, sk_at), kStatIconWater3) + 0x20);
  StatSummary(ctx, base, screen, drawer, sk_at);
  G(821FDF08, binding);
  StatIcon(ctx, base, binding, 1, Load32(base, screen + 0x18F54), icon_x, icon_y);

  // The table: per row a label and a value in two columns (stats rows: the table order above;
  // [row] the attribute in the first column, the stat in the second).
  static constexpr uint32_t kRowGap[6] = {0, 0x82005120, 0x820025EC, 0x8200511C, 0x82005118, 0x82002184};
  static constexpr uint32_t kStatRow[6] = {0xC0, 0xB0, 0x90, 0xD0, 0xE0, 0xA0};
  for (uint32_t r = 0; r < 6; ++r) {
    const double ry = r == 0 ? y : StatF(y + StatK(base, kRowGap[r]));
    StatText(ctx, base, drawer, Load32(base, screen + 0x19120 + 4 * r), 0, kStatWhite, label_x, ry);
    StatText(ctx, base, drawer, frame.At(0x150 + 0x10 * r), 2, Load32(base, screen + 0x19078 + 4 * r), value_x, ry);
    StatText(ctx, base, drawer, Load32(base, screen + 0x19138 + 4 * r), 0, kStatWhite, label2_x, ry);
    StatText(ctx, base, drawer, frame.At(kStatRow[r]), 2, Load32(base, screen + 0x19060 + 4 * r), value2_x, ry);
  }
  // The resistances: three rows of two (element icon, value), icons 3 above the texts.
  static constexpr uint32_t kIconGap[3] = {0x82005114, 0x8200510C, 0x82005104};  // 177, 206, 235
  static constexpr uint32_t kTextGap[3] = {0x82005110, 0x82005108, 0x82005100};  // 174, 203, 232
  static constexpr uint32_t kElements[6] = {2, 0, 1, 3, 4, 5};
  for (uint32_t r = 0; r < 3; ++r) {
    const double iy = StatF(y + StatK(base, kIconGap[r]));
    const double ty = StatF(y + StatK(base, kTextGap[r]));
    for (uint32_t c = 0; c < 2; ++c) {
      const uint32_t e = kElements[2 * r + c];
      StatIcon(ctx, base, binding, 1, e, c == 0 ? label_x : label2_x, iy);
      StatText(ctx, base, drawer, frame.At(0xF0 + 0x10 * e), 2, kStatWhite, c == 0 ? value_x : value2_x, ty);
    }
  }
  StatRedBar(ctx, base, screen);
  StatTitle(ctx, base, screen, drawer, title_x, title_y, title_w);
  G(8216D958, screen);
  const auto text_by_id = [&](uint32_t id) { G(820C9770, Load32(base, CD_Manager(ctx, base) + 0xC0), id); };
  text_by_id(0x3F0);
  text_by_id(0x27C2);
  text_by_id(0x27C4);
  text_by_id(0x27C5);
  const uint32_t shown_at = screen + 0x19048;
  if (Load32(base, shown_at) != 0) text_by_id(0x27C3);

  // The 3D model.
  uint32_t target = 0;
  if (Load32(base, shown_at) != 0) {
    G(821E4A70, Load32(base, Load32(base, kStatRenderer) + 0xC));
    target = uint32_t(G(821E3600));
    G(821E39E8, target);
    G(82186EF8, device(), 0);
    G(82188440, device(), 1);
    G(82188910, device(), 0, 0);
    G(82188768, device(), 0, 0);
    G(821DFFE8, Load32(base, Load32(base, kStatRenderer) + 0xC), 0, 0);  // (r5 still 0 from the call before)
    G(821E0030, 6, 2, 0x825C8EF0, 4);
    G(82188440, device(), 0);
    G(82188910, device(), 0, 1);
    G(82188768, device(), 0, 1);
  }
  G(82187588, device(), 1);
  G(821875C8, device(), 1);
  const uint32_t camera = Load32(base, Load32(base, Load32(base, kStatCamera) + 0x134) + 8);
  const uint32_t source = uint32_t(CallVirtual(ctx, base, camera, 8));
  std::memmove(base + matrix, base + source, 0x40);
  ctx.r3.u64 = matrix;
  ctx.r4.u64 = 0x825E7F60;
  ctx.r6.u64 = 1;
  ctx.f1.f64 = StatK(base, 0x82000CF8);  // 180
  CallSet(ctx, base, 0x820FBBC8, sub_820FBBC8, kR3 | kR4 | kR6, kF1);
  if (Load32(base, shown_at) == 0) return void(G(821FDB18, binding));
  const uint32_t skip_at = screen + 0x19044;
  if (Load32(base, screen + 0x18F7C) == 0 && Load32(base, skip_at) == 0) {
    G(820DDED8, Load32(base, CD_Manager(ctx, base) + 0xE4), 0, matrix);
    G(821E4048, Load32(base, Load32(base, kStatCamera) + 0x134));
    if (const uint32_t model = Load32(base, screen + 0x18F70); model != 0) G(82121320, model + 0x50, 0);
    G(820DDF88, Load32(base, CD_Manager(ctx, base) + 0xE4));
  }
  if (Load32(base, skip_at) != 0) Store32(base, skip_at, 0);
  G(821E3A60, target);
  G(821FDB18, binding);
}
