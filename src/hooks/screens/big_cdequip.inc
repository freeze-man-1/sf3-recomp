// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The character detail screen's equipment page (WSCharDetail_DrawEquipPage, 8216B638), native.
// Helpers and constants (kCD*, CD_*) come from screens/chardetail.inc.

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_821F66C8)  // (scene, n): the layer's animation state (+30 its alpha byte)
SF3_GUEST(sub_821F6790)  // (scene, name): the named layer's animation state (+30 its alpha byte)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_820DC3D0)  // Icon_DrawType2WithMark(-, -, kind, 0, 0, colour, 0, f1 x, f2 y)
SF3_GUEST(sub_820C8758)  // swprintf
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7 align, r8 colour, f1-f8)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, kind, n, binding, 0): the texture
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(-, -, texture, colour, 0, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_820E4648)  // (-, -, ability row, 0, colour, 1, f1 x, f2 y): draws the ability's line
SF3_GUEST(sub_820EEAF0)  // (skill text list +6C, colour): draws the skill's text
#undef SF3_GUEST

// The text drawer 821788B8 as the equipment page calls it: `text` at (x, y), scale 1 (82000CEC),
// size 5000 (82001834), the two last floats 0 (82000CDC); r4 and r5 are left as they are.
void Equip_DrawText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t align, uint32_t colour,
                    double x, double y) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CEC);
  ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, 0x82000CDC);
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, kF1 | kF2 | kF3 | kF4 | kF5 | kF6 | kF7 | kF8);
}

// A colour: white with the alpha byte (+30) of a layer's animation state.
uint32_t Equip_Fade(u8* base, uint32_t state) { return (uint32_t(Load8(base, state + 0x30)) << 24) | 0x00FFFFFF; }

// The line under the stats when the character has the ability or skill of the equipment: with
// `weight` set, the weight (+18DA8, "%d", formatted into `number`) and its label (+19118) at the
// "0_DUMMY7" and "0_DUMMY71" nodes of the scene +18F10, after drawing its "Group5" layer; the colour
// is the alpha of that layer in the scene +18F1C.
void Equip_DrawWeightLine(PPCContext& ctx, u8* base, uint32_t screen, uint32_t drawer, uint32_t number) {
  G(820C8758, number, kCDNumber, Load32(base, screen + 0x18DA8));
  const uint32_t scene = screen + 0x18F10;
  const double label_x = LoadF32(base, FindChild(ctx, base, Load32(base, scene), 0x82002A34) + 0x1C);  // "0_DUMMY7"
  const double label_y = LoadF32(base, FindChild(ctx, base, Load32(base, scene), 0x82002A34) + 0x20);
  const double value_x = LoadF32(base, FindChild(ctx, base, Load32(base, scene), 0x82002A28) + 0x1C);  // "0_DUMMY71"
  const double value_y = LoadF32(base, FindChild(ctx, base, Load32(base, scene), 0x82002A28) + 0x20);
  G(821FE0D8, FindChild(ctx, base, Load32(base, scene), 0x82002808));  // "Group5"
  const uint32_t colour = Equip_Fade(base, uint32_t(G(821F6790, Load32(base, screen + 0x18F1C), 0x82002808)));
  Equip_DrawText(ctx, base, drawer, Load32(base, screen + 0x19118), 0, colour, label_x, label_y);
  Equip_DrawText(ctx, base, drawer, number, 0, colour, value_x, value_y);
}

// WSCharDetail_DrawEquipPage(screen, part): the equipment page's figures. The scene +18F0C gives the
// layout ("Group3", "Group4", "0_DUMMY6", "0_DUMMY61" and its +44 column gap, "0_DUMMY612",
// "0_icon_sword1", "0_DUMMY8"). The slot being looked at is +14 (0 the weapon, 1-2, 3-5, 6-8 the
// others; with part 0 only 0-2 count). For slots 0-2 (with part 1 only if there is equipment in it:
// +18E58, +18E60, +18E64) it draws "Group3", the slot's icon (kind 1 for the weapon, 2 else) and the
// figures of the preview (see CD_PreviewFigures; each "%d", or the text +193A0 for a 0): the ten
// figures +18DA8..+18DCC in two columns with their names (+19118, +1911C, +190CC, +190D0, +19138..),
// the six attribute bonuses (+18DD0) under the left column with their names (+19120..), and the six
// resistance bonuses (+18DE8) each beside its icon (IconManager kind 1); +190FC is the heading. The
// colour is white with the alpha of the scene +18F18's animation 1.
// Then, if the equipment has an ability (+18F58) and the cursor is on it (part 1: slot 0-2 drawn or
// slot 3-8 filled; part 0: the +3F0 of the list entry +34, 0x78 bytes each) and +18F60, the ability
// line (Group4, the ability +190B4) preceded by the weight line for slots 3-8; else with a skill
// (+18F5C) and +18F64, the skill text (list +6C) preceded by the weight line for slots 3-8.
void Native_WSCharDetail_DrawEquipPage(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, part = ctx.r4.u32;
  Frame frame(ctx, base, 0x710);
  const uint32_t drawer = Load32(base, CD_Manager(ctx, base) + 4);
  const uint32_t layout = screen + 0x18F0C;
  const auto find = [&](uint32_t name) { return FindChild(ctx, base, Load32(base, layout), name); };
  const uint32_t group3 = find(0x82002604);                         // "Group3"
  const uint32_t group4 = find(0x82002A50);                         // "Group4"
  const double name1_x = LoadF32(base, find(0x8200230C) + 0x1C);    // "0_DUMMY6"
  const double name1_y = LoadF32(base, find(0x8200230C) + 0x20);
  const double name_x = LoadF32(base, find(0x82002300) + 0x1C);     // "0_DUMMY61"
  const double top = LoadF32(base, find(0x82002300) + 0x20);
  const double gap = LoadF32(base, find(0x82002300) + 0x44);
  const double value_x = float(gap + name_x);
  const double name2_x = LoadF32(base, find(0x820050F4) + 0x1C);    // "0_DUMMY612"
  const double value2_x = float(name2_x + gap);
  const double icon_x = LoadF32(base, find(0x820050E4) + 0x1C);     // "0_icon_sword1"
  const double icon_y = LoadF32(base, find(0x820050E4) + 0x20);
  const double ability_x = LoadF32(base, find(0x820029D4) + 0x1C);  // "0_DUMMY8"
  const double ability_y = LoadF32(base, find(0x820029D4) + 0x20);
  const uint32_t fade_at = screen + 0x18F18;
  const uint32_t colour = Equip_Fade(base, uint32_t(G(821F66C8, Load32(base, fade_at), 1)));

  // Which slot: `kind` the icon to draw (0 none), `weight` for slots past 2, `shown` once drawn.
  const int32_t slot = S32(Load32(base, screen + 0x14));
  uint32_t kind = 0;
  bool weight = true, shown = false;
  if (part != 0) {
    static constexpr uint32_t kSlots[9] = {0x18E58, 0x18E60, 0x18E64, 0x18E70, 0x18E74,
                                           0x18E78, 0x18E88, 0x18E8C, 0x18E90};
    if (slot >= 0 && slot <= 8) {
      const bool filled = Load32(base, screen + kSlots[slot]) != 0;
      if (slot <= 2) {
        weight = false;
        if (filled) kind = slot == 0 ? 1 : 2;
      } else {
        shown = filled;
      }
    }
  } else if (slot >= 0 && slot <= 2) {
    weight = false;
    kind = slot == 0 ? 1 : 2;
  }

  if (kind != 0) {
    G(821FE0D8, group3);
    ctx.r5.u64 = kind;
    ctx.r6.u64 = 0;
    ctx.r7.u64 = 0;
    ctx.r8.u64 = colour;
    ctx.r9.u64 = 0;
    ctx.f1.f64 = icon_x;
    ctx.f2.f64 = icon_y;
    CallSet(ctx, base, 0x820DC3D0, sub_820DC3D0, kR5 | kR6 | kR7 | kR8 | kR9, kF1 | kF2);
    shown = true;

    // The figures, "%d" or (for 0) the text +193A0 with "%s".
    const auto number = [&](uint32_t buffer, uint32_t at) {
      const uint32_t v = Load32(base, screen + at);
      if (v != 0)
        G(820C8758, buffer, kCDNumber, v);
      else
        G(820C8758, buffer, 0x82002350, Load32(base, screen + 0x193A0));  // L"%s"
    };
    static constexpr uint32_t kStats[10][2] = {{0x70, 0x18DA8}, {0xA0, 0x18DAC}, {0xE0, 0x18DB0}, {0xC0, 0x18DB4},
                                               {0xD0, 0x18DB8}, {0x80, 0x18DBC}, {0xB0, 0x18DC0}, {0x90, 0x18DC4},
                                               {0xF0, 0x18DC8}, {0x100, 0x18DCC}};
    for (const auto& s : kStats) number(frame.At(s[0]), s[1]);
    for (uint32_t i = 0; i < 6; ++i) {
      number(frame.At(0x110 + 0x10 * i), 0x18DD0 + 4 * i);
      number(frame.At(0x170 + 0x10 * i), 0x18DE8 + 4 * i);
    }

    // Two columns of (name, figure); the first row has the weight alone on the left.
    const auto text = [&](uint32_t at, double x, double y) {
      Equip_DrawText(ctx, base, drawer, Load32(base, screen + at), 0, colour, x, y);
    };
    const auto figure = [&](uint32_t buffer, double x, double y) {
      Equip_DrawText(ctx, base, drawer, frame.At(buffer), 2, colour, x, y);
    };
    text(0x190FC, name1_x, name1_y);
    text(0x19118, name_x, top);
    figure(0x70, value_x, top);
    text(0x1911C, name2_x, top);
    figure(0xC0, value2_x, top);
    // rows: (row offset constant, left name, left figure, right name, right figure)
    struct Row {
      uint32_t dy, left, left_figure, right, right_figure;
    };
    static constexpr Row kRows[7] = {
        {0x82002768, 0x190CC, 0xA0, 0x190D0, 0xE0},   // 28
        {0x820050E0, 0x19120, 0x110, 0x19138, 0xD0},  // 56
        {0x820050DC, 0x19124, 0x120, 0x1913C, 0xB0},  // 84
        {0x820050D8, 0x19128, 0x130, 0x19140, 0x80},  // 112
        {0x820050D4, 0x1912C, 0x140, 0x19144, 0x90},  // 140
        {0x820050D0, 0x19130, 0x150, 0, 0},           // 168
        {0x820050CC, 0x19134, 0x160, 0, 0},           // 196
    };
    for (const Row& r : kRows) {
      const double y = float(top + double(LoadF32(base, r.dy)));
      text(r.left, name_x, y);
      figure(r.left_figure, value_x, y);
      if (r.right != 0) {
        text(r.right, name2_x, y);
        figure(r.right_figure, value2_x, y);
      }
    }

    // The resistances with their icons, two a row: (icon n, icon y, text y).
    const uint32_t binding = frame.At(0x1D0);
    G(821FDF08, binding);
    const double size = LoadF32(base, 0x82000CE0);  // -1: the texture's own size
    const auto icon = [&](uint32_t n, double x, double y) {
      const uint32_t texture = uint32_t(G(820DCF08, Load32(base, CD_Manager(ctx, base) + 0x114), 1, n, binding, 0));
      ctx.r5.u64 = texture;
      ctx.r6.u64 = colour;
      ctx.r7.u64 = 0;
      ctx.f1.f64 = x;
      ctx.f2.f64 = y;
      ctx.f3.f64 = size;
      ctx.f4.f64 = size;
      CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
    };
    struct Pair {
      uint32_t icon_dy, text_dy, left_n, left_text, right_n, right_text;
    };
    static constexpr Pair kPairs[3] = {
        {0x820050C8, 0x820050C4, 2, 0x190, 0, 0x170},  // 227, 224
        {0x82001998, 0x820050C0, 1, 0x180, 3, 0x1A0},  // 255, 252
        {0x820050BC, 0x820050B8, 4, 0x1B0, 5, 0x1C0},  // 283, 280
    };
    for (const Pair& p : kPairs) {
      const double icon_row = float(top + double(LoadF32(base, p.icon_dy)));
      icon(p.left_n, name_x, icon_row);
      const double text_row = float(top + double(LoadF32(base, p.text_dy)));
      figure(p.left_text, value_x, text_row);
      icon(p.right_n, name2_x, icon_row);
      figure(p.right_text, value2_x, text_row);
    }
    G(821FDB18, binding);
  }

  // The cursor's entry in the list (part 0): +3F0 of entry +34, 0x78 bytes each.
  const auto entry = [&] {
    return Load32(base, screen + uint32_t(S32(Load32(base, screen + 0x34)) * 0x78) + 0x3F0) != 0;
  };
  bool ability, skill;
  if (part != 0) {
    ability = Load32(base, screen + 0x18F58) != 0 && shown && Load32(base, screen + 0x18F60) != 0;
    skill = !ability && Load32(base, screen + 0x18F5C) != 0 && shown && Load32(base, screen + 0x18F64) != 0;
  } else {
    ability = Load32(base, screen + 0x18F58) != 0 && entry() && Load32(base, screen + 0x18F60) != 0;
    skill = !ability && Load32(base, screen + 0x18F5C) != 0 && entry() && Load32(base, screen + 0x18F64) != 0;
  }
  if (ability) {
    if (weight) Equip_DrawWeightLine(ctx, base, screen, drawer, frame.At(0x70));
    const uint32_t fade = Equip_Fade(base, uint32_t(G(821F66C8, Load32(base, fade_at), 2)));
    G(821FE0D8, group4);
    ctx.r5.u64 = Load32(base, screen + 0x190B4);
    ctx.r6.u64 = 0;
    ctx.r7.u64 = fade;
    ctx.r8.u64 = 1;
    ctx.f1.f64 = ability_x;
    ctx.f2.f64 = ability_y;
    CallSet(ctx, base, 0x820E4648, sub_820E4648, kR5 | kR6 | kR7 | kR8, kF1 | kF2);
  } else if (skill) {
    if (weight) Equip_DrawWeightLine(ctx, base, screen, drawer, frame.At(0x70));
    const uint32_t fade = Equip_Fade(base, uint32_t(G(821F66C8, Load32(base, screen + 0x18F1C), 1)));
    G(820EEAF0, screen + 0x6C, fade);
  }
}
