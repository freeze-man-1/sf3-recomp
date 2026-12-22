// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The character detail screen's spec page (WSCharDetail_DrawSpecPage, 821698D8), native.
// Helpers and constants (kCD*, CD_*) come from screens/chardetail.inc; DrawText and Single from
// screens/dialogue.inc.

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_8220B540)  // ceil(f1)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_82179048)  // (drawer, r8 colour, r9 colour, f1 x, f2 y, f3 w, f4 h): draws a highlight bar
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7 align, r8 colour, f1-f8)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, kind, n, binding, 0): the texture
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(-, -, texture, colour, align, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(-, -, 0, 1, kind, -1, 0, f1 x, f2 y)
SF3_GUEST(sub_820DC280)  // Icon_DrawType5WithOverlay(-, -, icon, overlay, -1, 0, f1 x, f2 y, f3 scale)
SF3_GUEST(sub_820C8758)  // swprintf
SF3_GUEST(sub_821F66C8)  // (scene, n): the layer's animation state (+30 its alpha byte)
SF3_GUEST(sub_820EEAF0)  // (skill text list +6C, colour): draws the skill's text
SF3_GUEST(sub_820E4648)  // (-, -, ability row, 0, colour, 1, f1 x, f2 y): draws the ability's line
#undef SF3_GUEST

// fadds / fsubs / fmuls / fmadds as the recompiled code does them: in double, rounded to float.
double Spec_Add(double a, double b) { return Single(a + b); }
double Spec_Sub(double a, double b) { return Single(a - b); }
double Spec_Mul(double a, double b) { return Single(a * b); }
double Spec_Madd(double a, double b, double c) { return Single(std::fma(a, b, c)); }

// A colour: white with the alpha byte (+30) of a layer's animation state.
uint32_t Spec_Fade(u8* base, uint32_t state) { return (uint32_t(Load8(base, state + 0x30)) << 24) | 0x00FFFFFF; }

// IconManager_ApplyIcon(GlobalManager +114, kind, n, binding, 0), then Sprite_Draw of the texture it
// gives at (x, y) in its own size (-1, -1; 82000CE0), with `colour` and align 0.
void Spec_DrawIcon(PPCContext& ctx, u8* base, uint32_t kind, uint32_t n, uint32_t binding, uint32_t colour, double x,
                   double y) {
  const uint32_t texture =
      uint32_t(G(820DCF08, Load32(base, CD_Manager(ctx, base) + 0x114), kind, n, binding, 0));
  ctx.r5.u64 = texture;
  ctx.r6.u64 = colour;
  ctx.r7.u64 = 0;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CE0);  // -1.0
  CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
}

// The node `name` of `scene` (looked up again each time, as the original does).
uint32_t Spec_Node(PPCContext& ctx, u8* base, uint32_t scene_at, uint32_t name) {
  return FindChild(ctx, base, Load32(base, scene_at), name);
}

// WSCharDetail_DrawSpecPage(screen, part): the spec page of the character detail screen. The layout
// comes from the nodes of the scene +18F34 (positions +1C/+20, sizes +44/+48). Its "Group4" layer is
// hidden while the page sets up and shown after; "Group3" shows only for part 0 with no skill row
// selected (+24 = 0), and so do the bar under "0_DUMMY42" (+24 = 0) or under the selected row of
// "0_README1" (row height (h + 2) / 3), when +18F50 asks for it; W_EXP_02 and W_next are hidden while
// the scene is drawn, then shown. Then the status texts (+190C4.., +1915C, +19234/+19244 level and
// max HP, "/", +19364 HP, +19264/+19344 max SP and SP, +1911C/+19150, move/jump +19164/+19174 in
// their colours +19058/+1905C, +19160, to next level +19184) laid out on "0_README", the element
// icon (+18F54) at "0_icon_water3", the name (+19158, scale 1.3, drawer flag +38 = 2 meanwhile)
// centred on "0_DUMMY1", and one line per skill (+28 of them): the weapon's skill icon, kind
// (+18EF4) and element (+18EF8) and name (+190F8) on the first row when there is a weapon
// (+18EA0), else the skill texts +19108.. down "0_README1". With part 0 and +24 = 0 also the
// equipment preview's figures (+18DA8..+18DCC, and the six attribute +18DD0 and resistance +18DE8
// bonuses with their element icons), each "%d" or, when 0, the text +193A0, in the alpha of the
// layer +18F14; the skill line (+18F5C, +18F64) and the ability line (+18F58, +18F60, row +190B4).
// Last the three equipment icons (+190B8.., +0 icon / +2 overlay, or the text +193A0 without one) at
// "0_icon_00", "0_icon_001", "0_icon_0011", the texts +19100/+19104/+19108 at "0_DUMMY",
// "0_DUMMY3", "0_DUMMY31", and the load bar "Red" of the scene +18F04 drawn with width
// ratio +18F68 x +18F6C, then set back to +18F6C.
// The UI nodes it changes (+25C, +44) are found inside and not watched; the watch is the text
// drawer's flag.
void W_WSCharDetail_DrawSpecPage(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kCDGlobalManager + 4) + 0x38, 4});
}
void Native_WSCharDetail_DrawSpecPage(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, part = ctx.r4.u32;
  const uint32_t scene = screen + 0x18F34;
  Frame frame(ctx, base, 0xBC0);
  const uint32_t icon_binding = frame.At(0x660);
  const auto x_of = [&](uint32_t name) { return double(LoadF32(base, Spec_Node(ctx, base, scene, name) + 0x1C)); };
  const auto y_of = [&](uint32_t name) { return double(LoadF32(base, Spec_Node(ctx, base, scene, name) + 0x20)); };
  const auto w_of = [&](uint32_t name) { return double(LoadF32(base, Spec_Node(ctx, base, scene, name) + 0x44)); };
  const auto h_of = [&](uint32_t name) { return double(LoadF32(base, Spec_Node(ctx, base, scene, name) + 0x48)); };

  constexpr uint32_t kDummy42 = 0x820057A8;  // "0_DUMMY42"
  const double bar_x = x_of(kDummy42), bar_y = y_of(kDummy42), bar_w = w_of(kDummy42), bar_h = h_of(kDummy42);
  const uint32_t group3 = Spec_Node(ctx, base, scene, 0x82002604);  // "Group3"
  const uint32_t group4 = Spec_Node(ctx, base, scene, 0x82002A50);  // "Group4"
  Store32(base, group4 + 0x25C, 0);
  Store32(base, group3 + 0x25C, part == 0 && Load32(base, screen + 0x24) == 0 ? 1 : 0);
  constexpr uint32_t kSword = 0x82005124, kWater = 0x82002920;  // "0_icon_sword", "0_icon_water"
  const double sword_x = x_of(kSword), sword_y = y_of(kSword);
  const double water_x = x_of(kWater), water_y = y_of(kWater);
  double name_x, name_y, name_w;
  {
    const uint32_t n = Spec_Node(ctx, base, scene, 0x8200229C);  // "0_DUMMY1"
    name_x = LoadF32(base, n + 0x1C);
    name_y = LoadF32(base, n + 0x20);
    name_w = LoadF32(base, n + 0x44);
  }
  const uint32_t drawer = Load32(base, CD_Manager(ctx, base) + 4);
  double list_x, list_y, list_w, row_h;
  const double two = LoadF32(base, 0x82001664);  // 2.0
  {
    const uint32_t n = Spec_Node(ctx, base, scene, 0x820023EC);  // "0_README1"
    const double h = LoadF32(base, n + 0x48);
    list_x = LoadF32(base, n + 0x1C);
    list_y = LoadF32(base, n + 0x20);
    list_w = LoadF32(base, n + 0x44);
    row_h = Spec_Mul(Spec_Add(h, two), LoadF32(base, 0x8200534C));  // (h + 2) / 3
  }
  constexpr uint32_t kDummy8 = 0x820029D4;  // "0_DUMMY8"
  const double ability_x = x_of(kDummy8), ability_y = y_of(kDummy8);
  double st_x, st_y, quarter_w, line_h;
  {
    const uint32_t n = Spec_Node(ctx, base, scene, 0x82002404);  // "0_README"
    const double h = LoadF32(base, n + 0x48), w = LoadF32(base, n + 0x44);
    st_x = LoadF32(base, n + 0x1C);
    st_y = LoadF32(base, n + 0x20);
    const double quarter = LoadF32(base, 0x82001648);  // 0.25
    ctx.f1.f64 = Spec_Mul(h, quarter);
    quarter_w = Spec_Mul(w, quarter);
    GuestCall(0x8220B540, sub_8220B540, ctx, base, 0, kF1, true);  // ceil
    line_h = Single(ctx.f1.f64);
  }
  constexpr uint32_t kDummy6 = 0x8200230C, kDummy61 = 0x82002300;  // "0_DUMMY6", "0_DUMMY61"
  const double weapon_x = x_of(kDummy6), weapon_y = y_of(kDummy6);
  // The preview's four columns: "0_DUMMY61" and "0_DUMMY612", each with a number one gap (+44 of
  // "0_DUMMY61") to its right.
  const double col0_x = x_of(kDummy61), top_y = y_of(kDummy61), gap = w_of(kDummy61);
  const double col1_x = Spec_Add(gap, col0_x);
  const double col2_x = LoadF32(base, Spec_Node(ctx, base, scene, 0x820050F4) + 0x1C);  // "0_DUMMY612"
  const double col3_x = Spec_Add(col2_x, gap);
  constexpr uint32_t kWater3 = 0x82005148;  // "0_icon_water3"
  const double element_x = x_of(kWater3), element_y = y_of(kWater3);
  constexpr uint32_t kExp = 0x8200516C, kNext = 0x82005178;  // "W_EXP_02", "W_next"
  Store32(base, Spec_Node(ctx, base, scene, kExp) + 0x25C, 0);
  Store32(base, Spec_Node(ctx, base, scene, kNext) + 0x25C, 0);
  G(821FE0D8, Load32(base, scene));
  Store32(base, Spec_Node(ctx, base, scene, kExp) + 0x25C, 1);
  Store32(base, Spec_Node(ctx, base, scene, kNext) + 0x25C, 1);
  Store32(base, group4 + 0x25C, 1);

  // The bar under the selected row.
  const uint32_t row = Load32(base, screen + 0x24);
  if (Load32(base, screen + 0x18F50) != 0) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = 0xFF643219;
    ctx.r9.u64 = 0x00643219;
    ctx.f4.f64 = bar_h;
    if (row == 0) {
      ctx.f1.f64 = bar_x;
      ctx.f2.f64 = bar_y;
      ctx.f3.f64 = bar_w;
    } else {
      ctx.f1.f64 = list_x;
      ctx.f2.f64 = Spec_Madd(Single(double(int32_t(row - 1))), row_h, list_y);
      ctx.f3.f64 = list_w;
    }
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  }

  // The status texts.
  const auto text = [&](uint32_t t, uint32_t align, uint32_t colour, double x, double y) {
    DrawText(ctx, base, drawer, t, align, colour, x, y);
  };
  const auto field = [&](uint32_t at) { return Load32(base, screen + at); };
  constexpr uint32_t kSlash = 0x82002794;  // L"/"
  const double y1 = Spec_Add(line_h, st_y);
  const double y2 = Spec_Madd(line_h, two, st_y);
  const double three = LoadF32(base, 0x82001638);  // 3.0
  const double y3 = Spec_Madd(line_h, three, st_y);
  text(field(0x190C4), 0, 0xFFFFFFFF, st_x, st_y);
  text(field(0x190C8), 0, 0xFFFFFFFF, st_x, y1);
  text(field(0x190CC), 0, 0xFFFFFFFF, st_x, y2);
  text(field(0x190D0), 0, 0xFFFFFFFF, st_x, y3);
  const double c24 = LoadF32(base, 0x820039C0);  // 24.0
  text(field(0x1915C), 0, 0xFFFFFFFF, Spec_Sub(Spec_Madd(quarter_w, two, st_x), c24), st_y);
  const double four = LoadF32(base, 0x82001660);  // 4.0
  const double col = Spec_Sub(Spec_Add(quarter_w, st_x), c24);
  text(screen + 0x19234, 2, 0xFFFFFFFF, Spec_Sub(Spec_Add(col, LoadF32(base, 0x82005168)), four), y1);  // 52
  const double max_x =
      Spec_Add(Spec_Sub(Spec_Add(col, LoadF32(base, 0x82005164)), four), LoadF32(base, 0x82005160));  // 132, 11
  text(screen + 0x19244, 2, 0xFFFFFFFF, max_x, y2);
  const double slash_x = Spec_Add(col, LoadF32(base, 0x8200515C));  // 64
  text(kSlash, 0, 0xFFFFFFFF, slash_x, y2);
  const double now_x = Spec_Add(col, LoadF32(base, 0x82005158));  // 62
  text(screen + 0x19364, 2, 0xFFFFFFFF, now_x, y2);
  text(screen + 0x19264, 2, 0xFFFFFFFF, max_x, y3);
  text(kSlash, 0, 0xFFFFFFFF, slash_x, y3);
  text(screen + 0x19344, 2, 0xFFFFFFFF, now_x, y3);
  const double label_x = Spec_Sub(Spec_Madd(quarter_w, three, st_x), LoadF32(base, 0x82001F34));  // 16
  text(field(0x1911C), 0, 0xFFFFFFFF, label_x, y2);
  text(field(0x19150), 0, 0xFFFFFFFF, label_x, y3);
  const double eight = LoadF32(base, 0x82004FEC);  // 8.0
  const double move_x = Spec_Add(Spec_Sub(Spec_Madd(quarter_w, four, st_x), eight), eight);
  text(screen + 0x19164, 2, field(0x19058), move_x, y2);
  text(screen + 0x19174, 2, field(0x1905C), move_x, y3);
  text(field(0x19160), 0, 0xFFFFFFFF, slash_x, y1);
  text(screen + 0x19184, 2, 0xFFFFFFFF, move_x, y1);

  // The element icon and the name.
  G(821FDF08, icon_binding);
  Spec_DrawIcon(ctx, base, 1, field(0x18F54), icon_binding, 0xFFFFFFFF, element_x, element_y);
  Store32(base, Load32(base, CD_Manager(ctx, base) + 4) + 0x38, 2);
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = field(0x19158);
  ctx.r7.u64 = 1;
  ctx.r8.u64 = 0xFFFFFFFF;
  ctx.f1.f64 = Spec_Madd(name_w, LoadF32(base, 0x82000E0C), name_x);  // 0.5
  ctx.f2.f64 = name_y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82004FBC);  // 1.3
  ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, 0x82000CDC);
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, kF1 | kF2 | kF3 | kF4 | kF5 | kF6 | kF7 | kF8);
  Store32(base, Load32(base, CD_Manager(ctx, base) + 4) + 0x38, 1);

  // The skills.
  const double one = LoadF32(base, 0x82000CEC);  // 1.0
  if (S32(field(0x28)) > 0) {
    double y = list_y;
    for (int32_t i = 0; i < S32(field(0x28)); ++i) {
      if (field(0x18EA0) != 0 && i == 0) {
        ctx.r5.u64 = 0;
        ctx.r6.u64 = 1;
        ctx.r7.u64 = field(0x18EF4) + 1;
        ctx.r8.u64 = 0xFFFFFFFF;
        ctx.r9.u64 = 0;
        ctx.f1.f64 = sword_x;
        ctx.f2.f64 = sword_y;
        CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
        Spec_DrawIcon(ctx, base, 1, field(0x18EF8), icon_binding, 0xFFFFFFFF, water_x, water_y);
        text(field(0x190F8), 0, 0xFFFFFFFF, bar_x, bar_y);
      } else {
        text(field(0x19108 + 4 * uint32_t(i)), 0, 0xFFFFFFFF, list_x, Spec_Sub(y, one));
        y = Spec_Add(row_h, y);
      }
    }
  }

  // The equipment preview's figures.
  constexpr uint32_t kNone = 0x193A0;  // the text shown for 0
  if (part == 0 && field(0x24) == 0) {
    const auto number = [&](uint32_t buffer, uint32_t at) {
      const uint32_t v = field(at);
      if (v != 0)
        G(820C8758, buffer, kCDNumber, v);
      else
        G(820C8758, buffer, 0x82002350, field(kNone));  // L"%s"
    };
    static constexpr uint32_t kBuffers[10] = {0x110, 0x130, 0x100, 0xE0, 0x120, 0xC0, 0xF0, 0xD0, 0x140, 0x150};
    for (uint32_t k = 0; k < 10; ++k) number(frame.At(kBuffers[k]), 0x18DA8 + 4 * k);
    for (uint32_t k = 0; k < 6; ++k) {
      number(frame.At(0x1C0 + 0x10 * k), 0x18DD0 + 4 * k);  // attributes
      number(frame.At(0x160 + 0x10 * k), 0x18DE8 + 4 * k);  // resistances
    }
    const uint32_t c = Spec_Fade(base, uint32_t(G(821F66C8, field(0x18F14), 1)));
    text(field(0x190F8), 0, c, weapon_x, weapon_y);
    // A row: a label (a text field) and its number (a stack buffer) in columns 0-1, and with
    // `second` another pair in columns 2-3.
    const auto line = [&](double y, uint32_t a, uint32_t a_buf, bool second, uint32_t b, uint32_t b_buf) {
      text(field(a), 0, c, col0_x, y);
      text(frame.At(a_buf), 2, c, col1_x, y);
      if (!second) return;
      text(field(b), 0, c, col2_x, y);
      text(frame.At(b_buf), 2, c, col3_x, y);
    };
    line(top_y, 0x19118, 0x110, true, 0x1911C, 0xE0);
    line(Spec_Add(top_y, LoadF32(base, 0x82002768)), 0x190CC, 0x130, true, 0x190D0, 0x100);  // 28
    line(Spec_Add(top_y, LoadF32(base, 0x820050E0)), 0x19120, 0x1C0, true, 0x19138, 0x120);  // 56
    line(Spec_Add(top_y, LoadF32(base, 0x820050DC)), 0x19124, 0x1D0, true, 0x1913C, 0xF0);   // 84
    line(Spec_Add(top_y, LoadF32(base, 0x820050D8)), 0x19128, 0x1E0, true, 0x19140, 0xC0);   // 112
    line(Spec_Add(top_y, LoadF32(base, 0x820050D4)), 0x1912C, 0x1F0, true, 0x19144, 0xD0);   // 140
    line(Spec_Add(top_y, LoadF32(base, 0x820050D0)), 0x19130, 0x200, false, 0, 0);           // 168
    line(Spec_Add(top_y, LoadF32(base, 0x820050CC)), 0x19134, 0x210, false, 0, 0);           // 196
    // The resistances, by element icon: three rows of two (elements 2 and 0, 1 and 3, 4 and 5).
    const uint32_t binding = frame.At(0x220);
    G(821FDF08, binding);
    static constexpr struct {
      uint32_t icon_dy, text_dy, left, right;
    } kRows[3] = {{0x820050C8, 0x820050C4, 2, 0}, {0x82001998, 0x820050C0, 1, 3}, {0x820050BC, 0x820050B8, 4, 5}};
    for (const auto& r : kRows) {
      const double icon_y = Spec_Add(top_y, LoadF32(base, r.icon_dy));  // 227, 255, 283
      Spec_DrawIcon(ctx, base, 1, r.left, binding, c, col0_x, icon_y);
      const double text_y = Spec_Add(top_y, LoadF32(base, r.text_dy));  // 224, 252, 280
      text(frame.At(0x160 + 0x10 * r.left), 2, c, col1_x, text_y);
      Spec_DrawIcon(ctx, base, 1, r.right, binding, c, col2_x, icon_y);
      text(frame.At(0x160 + 0x10 * r.right), 2, c, col3_x, text_y);
    }
    G(821FDB18, binding);
  }

  // The skill and ability lines.
  if (field(0x18F5C) != 0 && field(0x18F64) != 0) {
    const uint32_t c = Spec_Fade(base, uint32_t(G(821F66C8, field(0x18F1C), 1)));
    G(820EEAF0, screen + 0x6C, c);
  }
  if (field(0x18F58) != 0 && field(0x18F60) != 0) {
    const uint32_t c = Spec_Fade(base, uint32_t(G(821F66C8, field(0x18F14), 1)));
    G(821FE0D8, group4);  // (its result stays in r3 for the next call)
    ctx.r5.u64 = field(0x190B4);
    ctx.r6.u64 = 0;
    ctx.r7.u64 = c;
    ctx.r8.u64 = 1;
    ctx.f1.f64 = ability_x;
    ctx.f2.f64 = ability_y;
    CallSet(ctx, base, 0x820E4648, sub_820E4648, kR3 | kR5 | kR6 | kR7 | kR8, kF1 | kF2);
  }

  // The equipment icons and texts.
  constexpr uint32_t kIcon0 = 0x820064A8, kIcon1 = 0x8200649C, kIcon2 = 0x82006490;  // "0_icon_00", "_001", "_0011"
  constexpr uint32_t kText0 = 0x82002270, kText1 = 0x82003348, kText2 = 0x820052B4;  // "0_DUMMY", "3", "31"
  const double icon0_x = x_of(kIcon0), icon0_y = y_of(kIcon0);
  const double icon1_x = x_of(kIcon1), icon1_y = y_of(kIcon1);
  const double icon2_x = x_of(kIcon2), icon2_y = y_of(kIcon2);
  const double text0_x = x_of(kText0), text0_y = y_of(kText0);
  const double text1_x = x_of(kText1), text1_y = y_of(kText1);
  const double text2_x = x_of(kText2), text2_y = y_of(kText2);
  const double scale = LoadF32(base, 0x820028E8);  // 0.625
  const double icon_x[3] = {icon0_x, icon1_x, icon2_x}, icon_y[3] = {icon0_y, icon1_y, icon2_y};
  for (uint32_t k = 0; k < 3; ++k) {
    const uint32_t icon = field(0x190B8 + 4 * k);
    if (Load16(base, icon) != 0) {
      ctx.r5.u64 = uint64_t(int64_t(int16_t(Load16(base, icon))));
      ctx.r6.u64 = uint64_t(int64_t(int8_t(Load8(base, icon + 2))));
      ctx.r7.u64 = 0xFFFFFFFF;
      ctx.r8.u64 = 0;
      ctx.f1.f64 = icon_x[k];
      ctx.f2.f64 = icon_y[k];
      ctx.f3.f64 = scale;
      CallSet(ctx, base, 0x820DC280, sub_820DC280, kR5 | kR6 | kR7 | kR8, kF1 | kF2 | kF3);
    } else {
      text(field(kNone), 0, 0xFFFFFFFF, icon_x[k], icon_y[k]);
    }
  }
  text(field(0x19100), 0, 0xFFFFFFFF, text0_x, text0_y);
  text(field(0x19104), 0, 0xFFFFFFFF, text1_x, text1_y);
  text(field(0x19108), 0, 0xFFFFFFFF, text2_x, text2_y);

  // The load bar.
  const uint32_t load_scene = screen + 0x18F04;
  constexpr uint32_t kRed = 0x82005180;  // "Red"
  const float load = float(double(LoadF32(base, screen + 0x18F68)) * double(LoadF32(base, screen + 0x18F6C)));
  StoreF32(base, Spec_Node(ctx, base, load_scene, kRed) + 0x44, load);
  G(821FE0D8, Spec_Node(ctx, base, load_scene, 0x82002A50));  // "Group4"
  const float full = LoadF32(base, screen + 0x18F6C);
  StoreF32(base, Spec_Node(ctx, base, load_scene, kRed) + 0x44, full);
  G(821FDB18, icon_binding);
}
