// leafgen: calls only.
// sf3 - part of src/hooks/sf3_worldmap.cpp (included inside its namespace): see there.
// The world map screens, part 2: 82141188..82145940.
//
// WSCountryStatus ([825E2150], 0x78 bytes), a nation's status page opened from the map: here its panel.
//
// WSEquipCustomize ([825E2158], 0xC0C bytes), where the player spends a character's attribute points
// and the army's shared EXP; the battle's level-up screen (BSLevelUp) runs the same code. Fields:
//   +10 / +14   phase now / phase asked for: 1 choose a row, 2 edit that row, 3 "keep the changes?"
//   +18         the 'Arrange' scene; +1C the portrait node; +20 / +24 the two level-up icon nodes
//   +28 / +2C   the icons' textures
//   +30 .. +3C  the icons' colours (+30 and +38 now, +34 and +3C before); the first byte is the alpha
//   +40         how many half blinks of the first icon are done
//   +44 / +90   the A button was let go since the last level-up / since the row was chosen
//   +48 / +31C  length and text of the level-up message; +70 the level-up icons are being shown
//   +4C         A must be pressed anew after the message; +50 stats must be taken again before a change
//   +54         the character's key; +58 the EXP pool; +60 EXP to the next level; +6C EXP put in so far
//   +64 / +68   equipment cost and EXP as parts of 1 (the bars); +74 / +10C the bars' full widths
//   +78         the character's EXP; +7C .. +8C level, max HP, max SP, HP, SP
//   +94         1 in battle, with the battle unit at +BF8
//   +98 / +B4   attribute points left / spent since the last confirmation; +9C the 6 attributes before
//   +B8 / +BC   cost of the equipped items / the most the character can carry
//   +C0 .. +104 the numbers shown: 6 stats, 6 attributes (+D8), 6 resistances (+F0); +108 the element
//   +110..+16C  the same numbers before the changes (6 stats, attributes +128, resistances +140,
//               max HP +158, HP +15C, max SP +160, SP +164, move +168, jump +16C)
//   +170..+1CC  the texts' colours: gold where the number is above the one before
//   +1D0..+1EC  arrow positions: row list, attribute list, EXP row (x, y each), then the two row heights
//   +1F0        the arrow is gliding to its new place; +1F4 / +1F8 the yes/no box and its answer (1 yes)
//   +304        the chosen attribute; +308 something was changed
//   +B88..      four node links; +BFC the row cursor (+C00: 0 the attributes, 1 the EXP pool)
// The character's record (first word of its CharStatus): +0 level, +2 points left, +4 EXP, +8 the 6
// attributes.

}  // namespace

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C7170)  // Input_IsHeld(input, button, 0)
SF3_GUEST(sub_820C8758)  // swprintf(out, format, ...)
SF3_GUEST(sub_820C87A0)  // (game, character, old level, new level, size, out): the level-up message; its length
SF3_GUEST(sub_820C8D58)  // (game): the army's EXP pool
SF3_GUEST(sub_820C8D80)  // (game, value): sets the army's EXP pool
SF3_GUEST(sub_820C8E60)  // (game, nation): one of the nation's numbers
SF3_GUEST(sub_820C9028)  // Roster_GetStatus(game, key): the character's CharStatus
SF3_GUEST(sub_820C9368)  // CharName(game, character id): a wide string
SF3_GUEST(sub_820C93F8)  // ClassName(game, class): a wide string
SF3_GUEST(sub_820C9C60)  // Tables_FindEquip(game, item id)
SF3_GUEST(sub_820CAE58)  // Progress_ArmyValueB(progress, nation - 1)
SF3_GUEST(sub_820D1888)  // CharStatus_TotalExp(status)
SF3_GUEST(sub_820D1948)  // CharStatus_BattleStartSp(status)
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId(status)
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class(status)
SF3_GUEST(sub_820D1AB0)  // CharStatus_Element(status)
SF3_GUEST(sub_820D1AD0)  // CharStatus_Jump(status)
SF3_GUEST(sub_820D1EE0)  // CharStatus_Cost(status): the cost the character can carry
SF3_GUEST(sub_820D1FD8)  // CharStatus_Resistance(status, n)
SF3_GUEST(sub_820D20B0)  // CharStatus_OwnAttribute(status, n)
SF3_GUEST(sub_820D2378)  // CharStatus_TakeLevelUps(status): how many levels were gained
SF3_GUEST(sub_820D27D0)  // CharStatus_BuildSkills(status)
SF3_GUEST(sub_820D2A40)  // CharStatus_Move(status)
SF3_GUEST(sub_820D2AA0)  // CharStatus_MaxHp(status)
SF3_GUEST(sub_820D2B10)  // CharStatus_MaxSp(status)
SF3_GUEST(sub_820D2BD8)  // CharStatus_Attack(status): f1
SF3_GUEST(sub_820D2C38)  // CharStatus_MagicAttack(status): f1
SF3_GUEST(sub_820D2CC8)  // CharStatus_Defense(status): f1
SF3_GUEST(sub_820D2D28)  // CharStatus_MagicDefense(status): f1
SF3_GUEST(sub_820D2DB8)  // CharStatus_Accuracy(status): f1
SF3_GUEST(sub_820D2E58)  // CharStatus_Evasion(status): f1
SF3_GUEST(sub_820D76E8)  // MsgBox_SetSelected(box, index)
SF3_GUEST(sub_820D8D38)  // MsgBoxManager_OpenV(manager, choices, texts, callback, owner, title): the box
SF3_GUEST(sub_820D8EB0)  // MsgBoxManager_OpenMessage(manager, callback, owner, type, text)
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(r5 sprite, r6 colour, r7 align, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, type, index, binding, 0): the sprite
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw(bar, entries, count)
SF3_GUEST(sub_820E0158)  // (link, node, 2, -1): ties a node to one of the screen's four links
SF3_GUEST(sub_820EB138)  // (arrow): draws the arrow
SF3_GUEST(sub_820FD658)  // (BSLevelUp's owner [825E2074]): leaves the battle's level-up screen
SF3_GUEST(sub_82114A40)  // (battle): refreshes after a unit's level-up
SF3_GUEST(sub_8211D850)  // (unit): refreshes the battle unit
SF3_GUEST(sub_8211D9E8)  // BattleUnit_ApplyPassives(unit)
SF3_GUEST(sub_8211E1E0)  // (unit, HP): adds HP to a battle unit
SF3_GUEST(sub_8211F1D8)  // BattleUnit_CharId(unit)
SF3_GUEST(sub_8211F220)  // BattleUnit_Level(unit)
SF3_GUEST(sub_8211F318)  // BattleUnit_TakeLevelUps(unit): how many levels were gained
SF3_GUEST(sub_8211F3A8)  // BattleUnit_BuildSkills(unit)
SF3_GUEST(sub_8211FDF8)  // BattleUnit_UpdateStats(unit)
SF3_GUEST(sub_8212F320)  // ListCursor_Init(cursor, count, index)
SF3_GUEST(sub_8212F340)  // ListCursor_UpdateVertical(cursor, f1 dt): nonzero when it moved
SF3_GUEST(sub_82136528)  // WSArrange_ReturnFromChild(list, child)
SF3_GUEST(sub_82137270)  // WSArrange_SelectNext(list): the key of the next member
SF3_GUEST(sub_821372F0)  // WSArrange_SelectPrev(list): the key of the member before
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_82160168)  // (arrow): takes its present place as the start of a glide
SF3_GUEST(sub_82160180)  // ArrowSystem_SetMoveSpeed(arrow, f1)
SF3_GUEST(sub_82160190)  // ArrowSystem_MoveTo(arrow, f1 x, f2 y, f3 time)
SF3_GUEST(sub_82160208)  // ArrowSystem_UpdateMove(arrow, f1 dt): nonzero while gliding
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetAnimFrame(arrow, f1 time)
SF3_GUEST(sub_821602C8)  // ArrowSystem_AnimateIdle(arrow, f1 dt)
SF3_GUEST(sub_821788B8)  // (text draw: r3 drawer, r6 text, r7 align, r8 colour, f1-f8 position, scale, clip)
SF3_GUEST(sub_821789F8)  // (wrapped text draw: r3 drawer, r6 text, r7 colour, f1-f8, two stack words)
SF3_GUEST(sub_82179048)  // (rectangle draw: r3 drawer, r8 and r9 its two colours, f1 x, f2 y, f3 w, f4 h)
SF3_GUEST(sub_821F59E0)  // UILayer_Show(scenes, layer, sub-layer)
SF3_GUEST(sub_821F5B20)  // UIScene_FindLayer(scenes, name)
SF3_GUEST(sub_821F64F0)  // UILayer_FindChild(layer, name)
SF3_GUEST(sub_821F66C8)  // (scene, 1): plays the scene's animation; its state (alpha at +30)
SF3_GUEST(sub_821FDB18)  // UITexture_Release(binding)
SF3_GUEST(sub_821FDE20)  // UITexture_Set(binding, texture)
SF3_GUEST(sub_821FDF08)  // UITexture_Init(binding)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_821FE270)  // UINode_SetTexture(node, binding)
#undef SF3_GUEST

namespace {

// ================================================================================================
// Helpers
// ================================================================================================

constexpr uint32_t kSbGlobalManager = 0x825E16E0;  // what GlobalManager_Get returns
constexpr uint32_t kSbHelpBar = 0x825E1FBC;        // the button guide at the bottom
constexpr uint32_t kSbArrange = 0x825E2138;        // WSArrange, the member list behind this screen
constexpr uint32_t kSbCustomize = 0x825E2158;      // WSEquipCustomize itself
constexpr uint32_t kSbDecimal = 0x82001838;        // L"%d"
constexpr uint32_t kSbWhite = 0xFFFFFFFF, kSbGold = 0xFF00DE3C, kSbGrey = 0xFFA0A0A0;
constexpr uint32_t kSbLeft = 0, kSbCentre = 1, kSbRight = 2;  // text alignment

constexpr uint32_t kSbCueSwitch = 0x82001A9C;   // "5020002"
constexpr uint32_t kSbCueRefused = 0x82002990;  // "5020004"
constexpr uint32_t kSbCueLevelUp = 0x820020E4;  // "5020010"

// Scene node names.
constexpr uint32_t kSbDummy = 0x82002270;       // "0_DUMMY"
constexpr uint32_t kSbDummy1 = 0x8200229C;      // "0_DUMMY1"
constexpr uint32_t kSbDummy2 = 0x820023F8;      // "0_DUMMY2"
constexpr uint32_t kSbDummy3 = 0x82003348;      // "0_DUMMY3"
constexpr uint32_t kSbDummy31 = 0x820052B4;     // "0_DUMMY31"
constexpr uint32_t kSbDummy311 = 0x820052A8;    // "0_DUMMY311"
constexpr uint32_t kSbDummy4 = 0x820022DC;      // "0_DUMMY4"
constexpr uint32_t kSbDummy5 = 0x820022F4;      // "0_DUMMY5"
constexpr uint32_t kSbDummy51 = 0x820022E8;     // "0_DUMMY51"
constexpr uint32_t kSbDummy511 = 0x820052F4;    // "0_DUMMY511"
constexpr uint32_t kSbDummy6 = 0x8200230C;      // "0_DUMMY6"
constexpr uint32_t kSbDummy61 = 0x82002300;     // "0_DUMMY61"
constexpr uint32_t kSbDummy611 = 0x820027DC;    // "0_DUMMY611"
constexpr uint32_t kSbDummy6111 = 0x820027D0;   // "0_DUMMY6111"
constexpr uint32_t kSbDummy61111 = 0x820027E8;  // "0_DUMMY61111"
constexpr uint32_t kSbDummy7 = 0x82002A34;      // "0_DUMMY7"
constexpr uint32_t kSbDummy71 = 0x82002A28;     // "0_DUMMY71"
constexpr uint32_t kSbDummy15 = 0x82005360;     // "0_DUMMY15"
constexpr uint32_t kSbDummy151 = 0x8200536C;    // "0_DUMMY151"
constexpr uint32_t kSbRed = 0x82005180;         // "Red", the EXP bar
constexpr uint32_t kSbRed1 = 0x82005344;        // "Red1", the equipment cost bar
constexpr uint32_t kSbExpLabel = 0x8200516C;    // "W_EXP_02"
constexpr uint32_t kSbNextLabel = 0x82005178;   // "W_next"
constexpr uint32_t kSbArrow = 0x82004FD0;       // "Arrow"

// Scene node fields.
constexpr uint32_t kSbX = 0x1C, kSbY = 0x20, kSbW = 0x44, kSbH = 0x48;
constexpr uint32_t kSbNodeColour = 0x40, kSbVisible = 0x25C;

double SbF(const u8* base, uint32_t at) { return LoadF32(base, at); }
void SbSetF(u8* base, uint32_t at, double v) { StoreF32(base, at, float(v)); }
int32_t SbS8(uint32_t v) { return int8_t(uint8_t(v)); }
int32_t SbS16(uint32_t v) { return int16_t(uint16_t(v)); }
// fmadds: a * b + c, rounded once to single.
double SbFmadds(double a, double b, double c) { return double(float(std::fma(a, b, c))); }
// The low byte of fctidz: how the game turns a computed alpha back into a byte.
uint8_t SbAlphaByte(double v) {
  if (std::isnan(v) || v < -9223372036854775808.0) return 0;
  if (v >= 9223372036854775808.0) return 0xFF;
  return uint8_t(int64_t(v));
}

// A pointer field of the global manager, read after a call to GlobalManager_Get.
uint32_t SbGM(PPCContext& ctx, u8* base, uint32_t offset) { return Load32(base, GM(ctx, base) + offset); }
uint32_t SbGame(PPCContext& ctx, u8* base) { return SbGM(ctx, base, 0xC0); }
uint32_t SbArrowSystem(PPCContext& ctx, u8* base) { return SbGM(ctx, base, 0x10C); }
uint32_t SbStatus(PPCContext& ctx, u8* base, uint32_t game, uint32_t key) {
  return uint32_t(G(820C9028, game, key));
}
bool SbHeld(PPCContext& ctx, u8* base, uint32_t input, uint32_t button) {
  return uint32_t(G(820C7170, input, button, 0)) != 0;
}
bool SbPressed(PPCContext& ctx, u8* base, uint32_t input, uint32_t button, uint32_t mode = 0) {
  return uint32_t(G(820C70E0, input, button, mode)) != 0;
}
// A field of a scene node found by name; every read finds the node again, as the original does.
double SbNode(PPCContext& ctx, u8* base, uint32_t scene, uint32_t name, uint32_t field) {
  return SbF(base, FindChild(ctx, base, scene, name) + field);
}

// One line of text at (x, y), scale 1, not clipped (5000).
void SbDrawText(PPCContext& ctx, u8* base, uint32_t drawer, double x, double y, uint32_t text, uint32_t align,
                uint32_t colour) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = uint64_t(int64_t(int32_t(colour)));
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = 1.0;
  ctx.f5.f64 = ctx.f6.f64 = 5000.0;
  ctx.f7.f64 = ctx.f8.f64 = 0.0;
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
}

// Watch helpers, which look things up in guest memory at the function's entry.
//
// The node of that name below `node`, as UINode_FindChild (82203A70) finds it: children at +C, their
// count at +18, names at +5C. A leaf's own FindChild finds nothing.
uint32_t SbFindNode(const u8* base, uint32_t node, uint32_t name) {
  if (!node || Load32(base, Load32(base, node) + 0x14) != 0x82203A70) return 0;
  const char* wanted = reinterpret_cast<const char*>(base + name);
  const int32_t count = S32(Load32(base, node + 0x18));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t child = Load32(base, Load32(base, node + 0xC) + uint32_t(i) * 4);
    if (std::strcmp(reinterpret_cast<const char*>(base + child + 0x5C), wanted) == 0) return child;
    if (const uint32_t found = SbFindNode(base, child, name)) return found;
  }
  return 0;
}
void SbWatchNode(std::vector<Range>& w, const u8* base, uint32_t scene, uint32_t name, uint32_t field, uint32_t size) {
  if (const uint32_t node = SbFindNode(base, scene, name)) w.push_back({node + field, size});
}
// The character's record. Roster_GetStatus only searches, so it can run on a copy of the context.
void SbWatchRecord(std::vector<Range>& w, const PPCContext& c, const u8* base, uint32_t key) {
  PPCContext look = c;
  look.r3.u64 = Load32(base, kSbGlobalManager + 0xC0);
  look.r4.u64 = key;
  sub_820C9028(look, const_cast<u8*>(base));
  if (look.r3.u32) w.push_back({Load32(base, look.r3.u32), 0x40});
}
constexpr uint32_t kSbCustomizeSize = 0xC0C;

// ================================================================================================
// WSCountryStatus
// ================================================================================================

// WSCountryStatus_DrawPanel(screen): the nation's page: the date and the page's labels, the nation's
// description (wrapped), its leader, how many characters it has and two of its army numbers, each
// text placed by a dummy node of the 'World' scene (+10). The texts below the header fade with the
// scene's animation. Fields: +18 the nation, +1C..+60 the texts, +64 the number of characters.
void Native_WSCountryStatus_DrawPanel(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x180);
  const uint32_t number = frame.At(0x80), number2 = frame.At(0xC0), help = frame.At(0xA0);

  const uint32_t drawer = SbGM(ctx, base, 4);
  GM(ctx, base);
  const uint32_t animation = uint32_t(G(821F66C8, Load32(base, screen + 0x14), 1));
  G(821F59E0, SbGM(ctx, base, 0xE8), 0x82004E50, 0x820052F0);  // "World", "08"

  auto node = [&](uint32_t name, uint32_t field) {
    return SbNode(ctx, base, Load32(base, screen + 0x10), name, field);
  };
  auto left = [&](uint32_t name, uint32_t text_field, uint32_t colour) {
    const double x = node(name, kSbX);
    const double y = node(name, kSbY);
    SbDrawText(ctx, base, drawer, x, y, Load32(base, screen + text_field), kSbLeft, colour);
  };
  auto right = [&](uint32_t name, uint32_t text, uint32_t colour) {  // ends at the node's right edge
    const double x = node(name, kSbX);
    const double y = node(name, kSbY);
    const double w = node(name, kSbW);
    SbDrawText(ctx, base, drawer, Fadds(w, x), y, text, kSbRight, colour);
  };

  left(kSbDummy6, 0x1C, kSbWhite);
  right(kSbDummy61, screen + 0x20, kSbWhite);
  left(kSbDummy611, 0x30, kSbWhite);
  right(kSbDummy6111, screen + 0x34, kSbWhite);
  left(kSbDummy61111, 0x44, kSbWhite);

  // The description, wrapped at the node's width.
  const uint32_t colour = uint32_t(Load8(base, animation + 0x30)) << 24 | 0xFFFFFF;
  {
    const double x = node(kSbDummy7, kSbX);
    const double y = node(kSbDummy7, kSbY);
    const double w = node(kSbDummy7, kSbW);
    Store32(base, frame.At(0x74), 0);
    Store32(base, frame.At(0x6C), 0);
    ctx.r3.u64 = drawer;
    ctx.r6.u64 = Load32(base, screen + 0x48);
    ctx.r7.u64 = colour;
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = ctx.f4.f64 = 1.0;
    ctx.f5.f64 = w;
    ctx.f6.f64 = 5000.0;
    ctx.f7.f64 = ctx.f8.f64 = 0.0;
    CallSet(ctx, base, 0x821789F8, sub_821789F8, kR3 | kR6 | kR7, 0xFF);
  }

  left(kSbDummy3, 0x4C, colour);
  const uint32_t game = SbGame(ctx, base);
  const int32_t value = SbS16(uint32_t(G(820C8E60, game, Load32(base, screen + 0x18))));
  G(820C8758, number, kSbDecimal, value);
  right(kSbDummy5, number, colour);

  left(kSbDummy31, 0x50, colour);
  G(820C8758, number, kSbDecimal, Load32(base, screen + 0x64));
  right(kSbDummy51, number, colour);

  {
    const double x = node(kSbDummy311, kSbX);
    const double y = node(kSbDummy311, kSbY);
    node(kSbDummy311, kSbW);  // looked up, not used
    SbDrawText(ctx, base, drawer, x, y, Load32(base, screen + 0x54), kSbLeft, colour);
  }
  {
    const double x = node(kSbDummy511, kSbX);
    const double y = node(kSbDummy511, kSbY);
    const double w = node(kSbDummy511, kSbW);
    SbDrawText(ctx, base, drawer, Fadds(w, x), y, Load32(base, screen + 0x58), kSbRight, colour);
  }

  // One more line, without nodes of its own: as far below 0_DUMMY311 as that is below 0_DUMMY31.
  const double label_x = node(kSbDummy311, kSbX);
  const double value_x = node(kSbDummy511, kSbX);
  const double value_w = node(kSbDummy511, kSbW);
  const double y311 = node(kSbDummy311, kSbY);
  const double y31 = node(kSbDummy31, kSbY);
  const double y = Fadds(Fsubs(y311, y31), y311);
  const uint32_t progress = SbGM(ctx, base, 0xC4);
  const int32_t army = SbS16(uint32_t(G(820CAE58, progress, Load32(base, screen + 0x18) - 1)));
  G(820C8758, number2, kSbDecimal, army);
  const uint32_t label = Text(ctx, base, SbGame(ctx, base), 0x27BF);
  SbDrawText(ctx, base, drawer, label_x, y, label, kSbLeft, colour);
  SbDrawText(ctx, base, drawer, Fadds(value_w, value_x), y, number2, kSbRight, colour);

  // The button guide: {button, text} pairs, the first with the empty text.
  const uint32_t entries[] = {0, 0x82001F30, 4, Load32(base, screen + 0x5C), 1, Load32(base, screen + 0x60)};
  for (uint32_t i = 0; i < std::size(entries); ++i) Store32(base, help + i * 4, entries[i]);
  G(820DE2B0, Load32(base, kSbHelpBar), help, 3);
}

// ================================================================================================
// WSEquipCustomize: the character's numbers
// ================================================================================================

// WSEquipCustomize_CalcEquipCost(screen): the cost of the character's ten equipped items (+B8, also
// +B94) against what the character can carry (+BC, also +BB0) and their ratio (+64, the bar). For
// characters outside the player's army (nation 0xC) the limit is raised to the cost.
void Native_WSEquipCustomize_CalcEquipCost(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  Store32(base, screen + 0xB8, 0);
  const uint32_t game = SbGame(ctx, base);
  const uint32_t status = SbStatus(ctx, base, game, Load32(base, screen + 0x54));
  Store32(base, screen + 0xBC, uint32_t(G(820D1EE0, status)));
  for (uint32_t slot = 0; slot < 10; ++slot) {
    const uint32_t item = Load32(base, Load32(base, status) + 0x10 + slot * 4);
    if (item == 0) continue;
    const uint32_t equip = uint32_t(G(820C9C60, game, item));
    const int32_t cost = SbS8(Load8(base, equip + 4));
    Store32(base, screen + 0xB8, Load32(base, screen + 0xB8) + uint32_t(cost));
  }
  const uint32_t nation = Load8(base, Load32(base, status) + 1) & 0x7F;
  if (nation != 0xC && S32(Load32(base, screen + 0xB8)) > S32(Load32(base, screen + 0xBC)))
    Store32(base, screen + 0xBC, Load32(base, screen + 0xB8));
  const uint32_t capacity = Load32(base, screen + 0xBC), cost = Load32(base, screen + 0xB8);
  Store32(base, screen + 0xB94, cost);
  Store32(base, screen + 0xBB0, capacity);
  SbSetF(base, screen + 0x64, Fdivs(float(S32(cost)), float(S32(capacity))));
}

// WSEquipCustomize_SaveAttributes(screen): keeps the character's six attributes (+9C), to put them
// back if the player drops the changes.
void Native_WSEquipCustomize_SaveAttributes(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t game = SbGame(ctx, base);
  const uint32_t status = SbStatus(ctx, base, game, Load32(base, screen + 0x54));
  for (uint32_t i = 0; i < 6; ++i)
    Store32(base, screen + 0x9C + i * 4, uint32_t(SbS8(Load8(base, Load32(base, status) + 8 + i))));
}

// The six stats, six attributes and six resistances of a character, as whole numbers at `out`
// (attack, magic attack, defense, magic defense, accuracy, evasion), out + 18 and out + 30.
void SbStoreStats(PPCContext& ctx, u8* base, uint32_t status, uint32_t out) {
  auto store = [&](uint32_t offset) { Store32(base, out + offset, uint32_t(Fctiwz(ctx.f1.f64))); };
  G(820D2BD8, status);  // attack
  store(0x00);
  G(820D2CC8, status);  // defense
  store(0x08);
  G(820D2C38, status);  // magic attack
  store(0x04);
  G(820D2D28, status);  // magic defense
  store(0x0C);
  G(820D2DB8, status);  // accuracy
  store(0x10);
  G(820D2E58, status);  // evasion
  store(0x14);
  for (uint32_t i = 0; i < 6; ++i) Store32(base, out + 0x30 + i * 4, uint32_t(G(820D1FD8, status, i)));
  for (uint32_t i = 0; i < 6; ++i) Store32(base, out + 0x18 + i * 4, uint32_t(G(820D20B0, status, i)));
}

// WSEquipCustomize_CalcStats(screen): takes the character's present numbers as the ones "before the
// changes" (+110..+16C), which the screen compares with. In battle HP and SP are the unit's (+4 and
// +194), else full HP and the SP a battle starts with; SP never above the maximum.
void Native_WSEquipCustomize_CalcStats(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, screen + 0x50, 0);
  const uint32_t game = SbGame(ctx, base);
  const uint32_t status = SbStatus(ctx, base, game, Load32(base, screen + 0x54));
  Store32(base, screen + 0x158, uint32_t(G(820D2AA0, status)));
  Store32(base, screen + 0x160, uint32_t(G(820D2B10, status)));
  const bool in_battle = Load32(base, screen + 0x94) == 1;
  Store32(base, screen + 0x168, uint32_t(G(820D2A40, status)));
  Store32(base, screen + 0x16C, uint32_t(SbS8(uint32_t(G(820D1AD0, status)))));
  int32_t sp;
  if (in_battle) {
    const uint32_t unit = Load32(base, screen + 0xBF8);
    Store32(base, screen + 0x15C, Load32(base, unit + 4));
    sp = S32(Load32(base, unit + 0x194));
  } else {
    Store32(base, screen + 0x15C, uint32_t(G(820D2AA0, status)));
    sp = S32(uint32_t(G(820D1948, status)));
  }
  Store32(base, screen + 0x164, uint32_t(std::min(sp, S32(Load32(base, screen + 0x160)))));
  SbStoreStats(ctx, base, status, screen + 0x110);
}

// WSEquipCustomize_BuildTexts(screen, key): the numbers the screen shows and their texts, gold where
// a number is above the one before the changes. It also takes level-ups the character's EXP allows,
// rebuilds the skills, reads the EXP pool, and sets the EXP bar: EXP / 500, empty at level 99.
void Native_WSEquipCustomize_BuildTexts(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, key = ctx.r4.u32;
  Frame frame(ctx, base, 0xB0);
  auto field = [&](uint32_t offset) { return Load32(base, screen + offset); };
  auto set = [&](uint32_t offset, uint32_t v) { Store32(base, screen + offset, v); };
  auto format = [&](uint32_t text, uint32_t v) { G(820C8758, screen + text, kSbDecimal, v); };
  auto mark = [&](uint32_t colour, int32_t now, uint32_t before) {
    set(colour, now > S32(field(before)) ? kSbGold : kSbWhite);
  };

  const uint32_t game = SbGame(ctx, base);
  const uint32_t status = SbStatus(ctx, base, game, key);
  const int32_t character_class = SbS8(uint32_t(G(820D1AA0, status)));
  set(0xB7C, uint32_t(G(820C93F8, game, character_class)));
  set(0x7C, uint32_t(SbS8(Load8(base, Load32(base, status)))));
  set(0x80, uint32_t(G(820D2AA0, status)));
  set(0x84, uint32_t(G(820D2B10, status)));
  mark(0x170, S32(field(0x80)), 0x158);
  mark(0x178, S32(field(0x84)), 0x160);

  const bool in_battle = field(0x94) == 1;
  const int32_t move = S32(uint32_t(G(820D2A40, status)));
  const int32_t jump = SbS8(uint32_t(G(820D1AD0, status)));
  mark(0x184, move, 0x168);
  mark(0x180, jump, 0x16C);
  format(0x218, uint32_t(move));
  format(0x228, uint32_t(jump));
  int32_t sp;
  if (in_battle) {
    const uint32_t unit = field(0xBF8);
    set(0x88, Load32(base, unit + 4));
    sp = S32(Load32(base, unit + 0x194));
  } else {
    set(0x88, uint32_t(G(820D2AA0, status)));
    sp = S32(uint32_t(G(820D1948, status)));
  }
  sp = std::min(sp, S32(field(0x84)));
  set(0x8C, uint32_t(sp));
  mark(0x17C, sp, 0x164);
  mark(0x174, S32(field(0x88)), 0x15C);
  format(0x25C, field(0x80));
  format(0x2C4, field(0x88));
  format(0x27C, field(0x84));
  format(0x2A4, field(0x8C));

  const int32_t character = SbS16(uint32_t(G(820D1A40, status)));
  set(0x300, uint32_t(G(820C9368, game, character)));
  format(0x24C, field(0x7C));

  G(820D2378, status);
  G(820D27D0, status);
  set(0x58, uint32_t(G(820C8D58, game)));
  set(0x5C, uint32_t(G(820D1888, status)));
  set(0x78, Load32(base, Load32(base, status) + 4));
  GM(ctx, base);
  int32_t to_next = S32(500u - Load32(base, Load32(base, status) + 4));
  if (to_next < 0) to_next = 500;
  set(0x60, uint32_t(to_next));
  format(0x238, field(0x60));
  set(0xBE8, field(0x58));
  set(0xBCC, field(0x60));
  const int32_t exp = S32(Load32(base, Load32(base, status) + 4));
  GM(ctx, base);
  SbSetF(base, screen + 0x68, Fmuls(float(exp), 0.002f));
  if (SbS8(Load8(base, Load32(base, status))) >= 99) {
    set(0x60, 0);
    const double width = Fmuls(SbF(base, screen + 0x74), 0.0);
    SbSetF(base, screen + 0x68, 0.0);
    SbSetF(base, FindChild(ctx, base, field(0x18), kSbRed) + kSbW, width);
  }

  set(0x108, uint32_t(G(820D1AB0, status)));
  SbStoreStats(ctx, base, status, screen + 0xC0);
  for (uint32_t i = 0; i < 6; ++i) mark(0x188 + i * 4, S32(field(0xC0 + i * 4)), 0x110 + i * 4);
  for (uint32_t i = 0; i < 6; ++i) {
    mark(0x1B8 + i * 4, S32(field(0xF0 + i * 4)), 0x140 + i * 4);
    mark(0x1A0 + i * 4, S32(field(0xD8 + i * 4)), 0x128 + i * 4);
  }
  const uint32_t points = Load8(base, Load32(base, status) + 2);
  set(0x98, points);
  format(0x30C, points);
  G(82141E20, screen);
}
void W_SbBuildTexts(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t screen = c.r3.u32;
  w.push_back({screen, kSbCustomizeSize});
  SbWatchRecord(w, c, base, c.r4.u32);  // CharStatus_TakeLevelUps changes it on the way
  SbWatchNode(w, base, Load32(base, screen + 0x18), kSbRed, kSbW, 4);
}

// ================================================================================================
// WSEquipCustomize: drawing
// ================================================================================================

// WSEquipCustomize_Draw(screen): the whole page. On the left class, level, HP, SP, move, jump, EXP
// to the next level and the element's icon; below them the EXP row (0_DUMMY61, the pool) and the
// attribute row (0_DUMMY6); then the six attributes beside the six stats they feed, and the six
// resistances with their icons. The part being edited is bright, the other grey, and numbers above
// their value before the changes are gold while editing. Then the level-up icons (when +70 is set),
// the name, the arrow and the button guide.
void Native_WSEquipCustomize_Draw(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x730);
  auto field = [&](uint32_t offset) { return Load32(base, screen + offset); };
  auto find = [&](uint32_t name) { return FindChild(ctx, base, field(0x18), name); };
  auto node = [&](uint32_t name, uint32_t what) { return SbF(base, find(name) + what); };
  // Floats the original keeps on its stack beside the button guide's entries.
  auto keep = [&](uint32_t offset, double v) {
    SbSetF(base, frame.At(offset), v);
    return v;
  };

  // Where things go: from the scene's dummy nodes.
  const uint32_t drawer = SbGM(ctx, base, 4);
  const double attribute_x = keep(0xAC, node(kSbDummy, kSbX));
  const double top = node(kSbDummy, kSbY);
  const double attribute_w = node(kSbDummy, kSbW);
  const double attribute_right = Fadds(attribute_w, attribute_x);
  const double row_h = node(kSbDummy, kSbH);
  const double stat_x = keep(0xBC, node(kSbDummy4, kSbX));
  const double stat_right = Fadds(node(kSbDummy4, kSbW), stat_x);
  const uint32_t name_node = find(kSbDummy1);
  const double name_x = keep(0xB4, SbF(base, name_node + kSbX));
  const double name_y = keep(0x70, SbF(base, name_node + kSbY));
  const double name_w = keep(0xB8, SbF(base, name_node + kSbW));

  // The numbers' texts: six stats, then attributes and resistances (0x10 bytes each).
  const uint32_t stat_text[6] = {frame.At(0xF0), frame.At(0x110), frame.At(0xD0),
                                 frame.At(0x100), frame.At(0x120), frame.At(0xE0)};
  auto attribute_text = [&](uint32_t i) { return frame.At(0x130 + i * 0x10); };
  auto resistance_text = [&](uint32_t i) { return frame.At(0x190 + i * 0x10); };
  for (uint32_t i = 0; i < 6; ++i) G(820C8758, stat_text[i], kSbDecimal, field(0xC0 + i * 4));
  for (uint32_t i = 0; i < 6; ++i) {
    G(820C8758, attribute_text(i), kSbDecimal, field(0xD8 + i * 4));
    G(820C8758, resistance_text(i), kSbDecimal, field(0xF0 + i * 4));
  }

  const double element_x = node(0x82005148, kSbX);  // "0_icon_water3"
  const double element_y = node(0x82005148, kSbY);
  const uint32_t status_node = find(0x82002404);  // "0_README": the block of the character's numbers
  const double column = Fmuls(SbF(base, status_node + kSbW), 0.25);
  const double status_x = SbF(base, status_node + kSbX);
  const double line = Fmuls(SbF(base, status_node + kSbH), 0.25);
  const double status_y = SbF(base, status_node + kSbY);
  const double row_x = node(kSbDummy6, kSbX);
  const double attribute_row_y = node(kSbDummy6, kSbY);
  const double row_w = node(kSbDummy6, kSbW);
  const double row_rect_h = node(kSbDummy6, kSbH);
  const double exp_row_y = node(kSbDummy61, kSbY);
  const double points_label_x = node(kSbDummy7, kSbX);
  const double points_label_y = node(kSbDummy7, kSbY);
  for (int i = 0; i < 3; ++i) find(kSbDummy1);  // looked up, not used
  const double cursor_w = Fmuls(attribute_w, 1.0f / 3.0f);
  const double points_x = keep(0xC4, node(kSbDummy71, kSbX));
  const double points_y = keep(0xC0, node(kSbDummy71, kSbY));
  const double points_w = keep(0xB0, node(kSbDummy71, kSbW));

  // The bars, and which half of the page is bright. Slot C of a group brightens it, slot 10 dims it.
  constexpr uint32_t kGroup = 0x82001F28, kGroup1 = 0x8200274C, kGroup3 = 0x82002604;
  constexpr uint32_t kBright = 0xC, kDim = 0x10;
  auto light = [&](uint32_t group, uint32_t slot) { CallVirtual(ctx, base, find(group), slot); };
  auto bar = [&](uint32_t name, double width) { SbSetF(base, find(name) + kSbW, width); };

  bar(kSbRed, Fmuls(SbF(base, screen + 0x68), SbF(base, screen + 0x74)));
  const int32_t phase = S32(field(0x10));
  const uint32_t edited_row = field(0xC00);
  uint32_t attribute_colour, row_colour, link_colour;
  if (phase == 1) {  // choosing a row
    light(kGroup3, kBright);
    light(kGroup1, kDim);
    attribute_colour = kSbGrey;
    row_colour = link_colour = kSbWhite;
  } else if ((phase == 2 || phase == 3) && edited_row == 1) {  // the EXP pool
    light(kGroup3, kBright);
    light(kGroup1, kDim);
    link_colour = kSbWhite;
    attribute_colour = row_colour = kSbGrey;
  } else if ((phase == 2 || phase == 3) && edited_row == 0) {  // the attributes
    light(kGroup1, kBright);
    light(kGroup3, kDim);
    attribute_colour = kSbWhite;
    row_colour = link_colour = kSbGrey;
  } else {
    // The original leaves the colours unset here: it uses what its stack holds, the name's y.
    attribute_colour = row_colour = link_colour = Load32(base, frame.At(0x70));
  }
  Store32(base, screen + 0xBF0, link_colour);
  Store32(base, screen + 0xBD4, link_colour);
  bar(kSbRed1, Fmuls(SbF(base, screen + 0x64), SbF(base, screen + 0x10C)));

  // The scene, without the labels and icons that are drawn on top later.
  auto show = [&](uint32_t at_node, uint32_t visible) { Store32(base, at_node + kSbVisible, visible); };
  show(find(kSbExpLabel), 0);
  show(find(kSbNextLabel), 0);
  show(field(0x20), 0);
  show(field(0x24), 0);
  G(821FE0D8, field(0x18));
  show(field(0x20), 1);
  show(field(0x24), 1);
  show(find(kSbExpLabel), 1);
  show(find(kSbNextLabel), 1);

  auto rectangle = [&](uint32_t colour, uint32_t colour2, double x, double y, double w, double h) {
    ctx.r3.u64 = drawer;
    ctx.r8.u64 = colour;
    ctx.r9.u64 = colour2;
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = w;
    ctx.f4.f64 = h;
    CallSet(ctx, base, 0x82179048, sub_82179048, kR3 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  };
  // The bar behind the chosen attribute; the six lines are 29 apart.
  constexpr double kLine = 29.0;
  if (const uint32_t chosen = field(0x304); chosen < 6) {
    const double y = chosen == 0 ? top : Fadds(top, chosen * kLine);
    rectangle(0xFF643219, 0xFF643219, Fsubs(attribute_right, 30.0), y, cursor_w, row_h);
  }

  light(kGroup, kBright);
  light(kGroup3, kBright);
  light(kGroup1, kBright);
  const double exp_bar_w = SbF(base, screen + 0x74);
  bar(kSbRed, exp_bar_w);
  const double cost_bar_w = SbF(base, screen + 0x10C);
  bar(kSbRed1, cost_bar_w);

  // The bar behind the chosen row, fading out to the right.
  rectangle(0xFF643219, 0x00643219, row_x, field(0xC00) == 0 ? attribute_row_y : exp_row_y, row_w, row_rect_h);

  auto text = [&](double x, double y, uint32_t string, uint32_t align, uint32_t colour) {
    SbDrawText(ctx, base, drawer, x, y, string, align, colour);
  };
  // The colour of a number that may have changed: its own (gold or white) while editing the
  // attributes and at the question, else `plain`.
  auto number_colour = [&](uint32_t offset, uint32_t plain) {
    const bool editing = field(0xC00) == 0 && field(0x10) == 2;
    return editing || field(0x10) == 3 ? field(offset) : plain;
  };

  // The two rows' titles and the "points left" label.
  const double row_centre = SbFmadds(row_w, keep(0xA8, 0.5), row_x);
  text(row_centre, exp_row_y, field(0xB80), kSbCentre, row_colour);
  text(row_centre, attribute_row_y, field(0xB84), kSbCentre, row_colour);
  text(points_label_x, points_label_y, field(0x2E4), kSbLeft, row_colour);

  // The character's numbers: four lines (class, level, HP, SP) and a second column.
  const double level_y = Fadds(line, status_y);
  const double hp_y = SbFmadds(line, 2.0, status_y);
  const double sp_y = SbFmadds(line, 3.0, status_y);
  text(status_x, status_y, field(0xB28), kSbLeft, kSbWhite);
  text(status_x, level_y, field(0xB1C), kSbLeft, kSbWhite);
  text(status_x, hp_y, field(0xB20), kSbLeft, kSbWhite);
  text(status_x, sp_y, field(0xB24), kSbLeft, kSbWhite);
  text(Fsubs(SbFmadds(column, 2.0, status_x), 24.0), status_y, field(0xB7C), kSbLeft, kSbWhite);  // class name
  const double value_x = Fsubs(Fadds(column, status_x), 24.0);
  text(Fsubs(Fadds(value_x, 52.0), 4.0), level_y, screen + 0x24C, kSbRight, kSbWhite);

  constexpr uint32_t kSlash = 0x82002794;  // L"/"
  const double max_x = Fadds(Fsubs(Fadds(value_x, 132.0), 4.0), 11.0);
  const double slash_x = Fadds(value_x, 64.0);
  const double now_x = Fadds(value_x, 62.0);
  text(max_x, hp_y, screen + 0x25C, kSbRight, number_colour(0x170, kSbWhite));
  text(slash_x, hp_y, kSlash, kSbLeft, kSbWhite);
  text(now_x, hp_y, screen + 0x2C4, kSbRight, number_colour(0x174, kSbWhite));
  text(max_x, sp_y, screen + 0x27C, kSbRight, number_colour(0x178, kSbWhite));
  text(slash_x, sp_y, kSlash, kSbLeft, kSbWhite);
  text(now_x, sp_y, screen + 0x2A4, kSbRight, number_colour(0x17C, kSbWhite));

  const double label2_x = Fsubs(SbFmadds(column, 3.0, status_x), 16.0);
  text(label2_x, hp_y, field(0x29C), kSbLeft, kSbWhite);  // move
  text(label2_x, sp_y, field(0x248), kSbLeft, kSbWhite);  // jump
  const double value2_x = Fadds(Fsubs(SbFmadds(column, 4.0, status_x), 8.0), 8.0);
  text(value2_x, hp_y, screen + 0x218, kSbRight, number_colour(0x184, kSbWhite));
  text(value2_x, sp_y, screen + 0x228, kSbRight, number_colour(0x180, kSbWhite));
  text(slash_x, level_y, field(0x2A0), kSbLeft, kSbWhite);  // EXP to the next level
  text(value2_x, level_y, screen + 0x238, kSbRight, kSbWhite);

  // An element's icon, frame `index` of the element icons.
  const uint32_t binding = frame.At(0x1F0);
  G(821FDF08, binding);
  auto element_icon = [&](uint32_t index_field, uint32_t index, double x, double y, uint32_t colour) {
    const uint32_t icons = SbGM(ctx, base, 0x114);
    if (index_field) index = field(index_field);
    const uint32_t sprite = uint32_t(G(820DCF08, icons, 1, index, binding, 0));
    ctx.r3.u64 = ctx.r5.u64 = sprite;
    ctx.r6.u64 = colour;
    ctx.r7.u64 = 0;
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = ctx.f4.f64 = -1.0;  // the icon's own size
    CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
  };
  element_icon(0x108, 0, element_x, element_y, kSbWhite);

  // The attributes, each beside the stat it feeds.
  struct StatLine {
    uint32_t stat, text;  // the stat's index in +188.. (colours) and in stat_text
  };
  constexpr StatLine kStats[6] = {{0, 0}, {2, 2}, {1, 1}, {3, 3}, {4, 4}, {5, 5}};
  for (uint32_t i = 0; i < 6; ++i) {
    const double y = i == 0 ? top : Fadds(top, i * kLine);
    text(attribute_x, y, field(0x2E8 + i * 4), kSbLeft, attribute_colour);
    text(attribute_right, y, attribute_text(i), kSbRight, number_colour(0x1A0 + i * 4, attribute_colour));
    text(stat_x, y, field(0x200 + i * 4), kSbLeft, attribute_colour);
    text(stat_right, y, stat_text[kStats[i].text], kSbRight,
         number_colour(0x188 + kStats[i].stat * 4, attribute_colour));
  }

  // The resistances: three lines of two, icon and number.
  constexpr uint32_t kResistances[3][2] = {{2, 0}, {1, 3}, {4, 5}};
  for (uint32_t row = 0; row < 3; ++row) {
    const double icon_y = Fadds(top, 177.0 + row * kLine);
    const double text_y = Fadds(top, 174.0 + row * kLine);
    for (uint32_t side = 0; side < 2; ++side) {
      const uint32_t n = kResistances[row][side];
      element_icon(0, n, side == 0 ? attribute_x : stat_x, icon_y, attribute_colour);
      text(side == 0 ? attribute_right : stat_right, text_y, resistance_text(n), kSbRight,
           number_colour(0x1B8 + n * 4, attribute_colour));
    }
  }

  text(Fadds(points_w, points_x), points_y, screen + 0x30C, kSbRight, row_colour);

  if (field(0x70) != 0) {
    if (field(0x48) != 0) GM(ctx, base);
    G(821FE0D8, field(0x20));
    G(821FE0D8, field(0x24));
  }

  // The name in the drawer's font 2, then back to font 1.
  Store32(base, SbGM(ctx, base, 4) + 0x38, 2);
  text(SbFmadds(name_w, 0.5, name_x), name_y, field(0x300), kSbCentre, kSbWhite);
  Store32(base, SbGM(ctx, base, 4) + 0x38, 1);
  G(820EB138, SbArrowSystem(ctx, base));

  // The button guide: {button, text} pairs.
  const uint32_t entries = frame.At(0x90);
  auto guide = [&](std::initializer_list<uint32_t> texts) {
    uint32_t n = 0;
    for (const uint32_t id : texts) {
      Store32(base, entries + n * 8, n);
      Store32(base, entries + n * 8 + 4, Text(ctx, base, SbGame(ctx, base), id));
      ++n;
    }
    G(820DE2B0, Load32(base, kSbHelpBar), entries, n);
  };
  const int32_t phase_now = S32(field(0x10));
  if (phase_now < 2 || phase_now > 3) {
    guide({0x2719, 0x2743});
  } else if (const uint32_t row = field(0xC00); row == 0) {
    guide({0x27C6, 0x271A, 0x2719});
  } else if (row == 1) {
    guide({0x27C7, 0x271A});
  }
  G(821FDB18, binding);
}
void W_SbDraw(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t screen = c.r3.u32, scene = Load32(base, screen + 0x18);
  w.push_back({screen, kSbCustomizeSize});
  w.push_back({Load32(base, kSbGlobalManager + 4) + 0x38, 4});
  w.push_back({Load32(base, screen + 0x20) + kSbVisible, 4});
  w.push_back({Load32(base, screen + 0x24) + kSbVisible, 4});
  SbWatchNode(w, base, scene, kSbExpLabel, kSbVisible, 4);
  SbWatchNode(w, base, scene, kSbNextLabel, kSbVisible, 4);
  SbWatchNode(w, base, scene, kSbRed, kSbW, 4);
  SbWatchNode(w, base, scene, kSbRed1, kSbW, 4);
}

// ================================================================================================
// WSEquipCustomize: opening and running
// ================================================================================================

// Places the arrow at once, or lets it glide there in 0.1 (the arrow then stands still: speed 0).
void SbSetArrow(PPCContext& ctx, u8* base, uint32_t arrow, double x, double y) {
  ctx.r3.u64 = arrow;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
}
void SbArrowFrame(PPCContext& ctx, u8* base, double time) {
  ctx.r3.u64 = SbArrowSystem(ctx, base);
  ctx.f1.f64 = time;
  CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
}
// The arrow's place in a list whose first line is at field `origin` (x, y) and whose lines are the
// float at `height` apart; `index` is the line.
struct SbPlace {
  double x, y;
};
SbPlace SbLinePlace(const u8* base, uint32_t screen, uint32_t origin, uint32_t height, int32_t index) {
  return {SbF(base, screen + origin),
          SbFmadds(SbF(base, screen + height), float(index), SbF(base, screen + origin + 4))};
}

// WSEquipCustomize_Open(screen, key, in battle, battle unit): opens the page for one character. In
// battle it first gives the unit the levels its EXP is worth (the HP limit's rise is added to its
// HP), writes the level-up message and plays its cue. Then it reads the arrow positions and bar
// widths from the 'Arrange' scene, takes the numbers and texts, loads the level-up icons and the
// character's portrait, links four nodes, and starts at the row list (or, in battle, at the attributes).
void Native_WSEquipCustomize_Open(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, key = ctx.r4.u32, battle_flag = ctx.r5.u32, battle_unit = ctx.r6.u32;
  Frame frame(ctx, base, 0xD80);
  auto field = [&](uint32_t offset) { return Load32(base, screen + offset); };
  auto set = [&](uint32_t offset, uint32_t v) { Store32(base, screen + offset, v); };
  auto find = [&](uint32_t name) { return FindChild(ctx, base, field(0x18), name); };

  SbSetF(base, screen + 0x64, 0.0);
  set(0x54, key);
  set(0x94, battle_flag);
  set(0xBF8, battle_unit);
  set(0x90, 1);
  for (const uint32_t offset : {0x58, 0x5C, 0x60, 0x6C, 0x308, 0x1FC, 0x304, 0xB4, 0xBC, 0xB8, 0x4C, 0x50, 0x70, 0x48})
    set(offset, 0);
  G(82141F48, screen);
  const uint32_t game = SbGame(ctx, base);

  if (field(0x94) == 1 && field(0xBF8) != 0) {
    const uint32_t old_level = uint32_t(G(8211F220, field(0xBF8)));
    const uint32_t old_max_hp = Load32(base, field(0xBF8) + 0x278);
    if (S32(uint32_t(G(8211F318, field(0xBF8)))) > 0) {
      const uint32_t battle = Load32(base, Load32(base, 0x825E1FC4) + 0xC);
      G(8211FDF8, field(0xBF8));
      G(8211F3A8, field(0xBF8));
      const uint32_t unit = field(0xBF8);
      const int32_t gained_hp = S32(Load32(base, unit + 0x278) - old_max_hp);
      if (gained_hp > 0) G(8211E1E0, unit, gained_hp);
      G(8211D9E8, field(0xBF8));
      G(82114A40, battle);
      G(8211D850, field(0xBF8));
    }
    const uint32_t new_level = uint32_t(G(8211F220, field(0xBF8)));
    const uint32_t character = uint32_t(G(8211F1D8, field(0xBF8)));
    set(0x48, uint32_t(G(820C87A0, game, character, old_level, new_level, 0x400, screen + 0x31C)));
    set(0x70, 1);
    PlayCue(ctx, base, kSbCueLevelUp);
  }

  const uint32_t layer = uint32_t(G(821F5B20, SbGM(ctx, base, 0xE8), 0x8200502C));  // "Arrange"
  set(0x18, uint32_t(G(821F64F0, layer, 0x820053B0)));                              // "05"

  // Where the arrow goes: the rows, the attributes, the EXP row; and how far apart the lines are.
  constexpr struct {
    uint32_t name, to;
  } kArrows[] = {{kSbArrow, 0x1D0}, {0x820053A8, 0x1D8}, {0x820053A0, 0x1E0}};  // "Arrow", "Arrow2", "Arrow3"
  for (const auto& arrow : kArrows) {
    const uint32_t node = find(arrow.name);
    SbSetF(base, screen + arrow.to, SbF(base, node + kSbX));
    SbSetF(base, screen + arrow.to + 4, SbF(base, node + kSbY));
  }
  auto distance = [&](uint32_t lower, uint32_t upper) {
    const double y = SbF(base, find(lower) + kSbY);
    return Fsubs(y, SbF(base, find(upper) + kSbY));
  };
  SbSetF(base, screen + 0x1E8, distance(kSbDummy61, kSbDummy6));
  SbSetF(base, screen + 0x1EC, distance(kSbDummy3, kSbDummy));
  set(0x1F0, 0);
  SbArrowFrame(ctx, base, 0.0);
  SbSetF(base, screen + 0x74, SbF(base, find(kSbRed) + kSbW));
  SbSetF(base, screen + 0x10C, SbF(base, find(kSbRed1) + kSbW));

  G(82141FB0, screen);
  G(82142188, screen, key);

  // The labels.
  constexpr struct {
    uint32_t text, to;
  } kTexts[] = {
      {0x2712, 0xB80}, {0x2713, 0xB84},                                      // the two rows
      {0x2726, 0xB1C}, {0x2727, 0xB20}, {0x2728, 0xB24}, {0x2725, 0xB28},    // level, HP, SP, class
      {0x1F44, 0x2E8}, {0x1F45, 0x2EC}, {0x1F46, 0x2F0}, {0x1F47, 0x2F4}, {0x1F48, 0x2F8}, {0x1F49, 0x2FC},  // attributes
      {0x1F4A, 0x200}, {0x1F4B, 0x204}, {0x1F4C, 0x208}, {0x1F4D, 0x20C}, {0x1F4E, 0x210}, {0x1F4F, 0x214},  // stats
      {0x1F43, 0x29C}, {0x515, 0x248}, {0xFA4, 0x2A0}, {0x4B4, 0x2E4},       // move, jump, EXP to next, points left
  };
  for (const auto& t : kTexts) set(t.to, Text(ctx, base, game, t.text));

  // The level-up icons.
  const uint32_t icon1 = frame.At(0x8E0), icon2 = frame.At(0x4A0), portrait = frame.At(0x60);
  G(821FDF08, icon1);
  G(821FDF08, icon2);
  set(0x28, uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, 0x8200538C, 0)));  // "ICON\ETC\levelupl"
  set(0x2C, uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, 0x82005378, 0)));  // "ICON\ETC\levelup"
  G(821FDE20, icon1, field(0x28));
  G(821FDE20, icon2, field(0x2C));
  set(0x20, find(kSbDummy151));
  set(0x24, find(kSbDummy15));
  G(821FE270, field(0x20), icon1);
  G(821FE270, field(0x24), icon2);

  // The portrait (image type 0xA).
  const uint32_t status = SbStatus(ctx, base, game, key);
  G(821FDF08, portrait);
  const uint32_t icons = SbGM(ctx, base, 0x114);
  const int32_t character = SbS16(uint32_t(G(820D1A40, status)));
  G(820DCF08, icons, 0xA, character, portrait, 0);
  set(0x1C, find(kSbDummy2));
  G(821FE270, field(0x1C), portrait);

  constexpr struct {
    uint32_t name, link;
  } kLinks[] = {{0x820051DC, 0xB88}, {0x820051D4, 0xBA4}, {0x82005358, 0xBDC}, {0x82005350, 0xBC0}};
  // "0_9_02", "0_9_021", "0_9_01", "0_9_011"
  for (const auto& l : kLinks) {
    const uint32_t node = find(l.name);
    G(820E0158, screen + l.link, node, 2, int64_t(-1));
  }

  const uint32_t mode = field(0x94);
  if (mode == 0) {
    set(0x10, 0);
    set(0x14, 1);
    G(8212F320, screen + 0xBFC, 2, 0);
    const int32_t row = S32(field(0xC00));
    const uint32_t arrow = SbArrowSystem(ctx, base);
    const SbPlace at = SbLinePlace(base, screen, 0x1D0, 0x1E8, row);
    SbSetArrow(ctx, base, arrow, at.x, at.y);
  } else if (mode == 1) {
    set(0x10, 0);
    set(0x14, 2);
    G(8212F320, screen + 0xBFC, 2, 0);
    const uint32_t arrow = SbArrowSystem(ctx, base);
    SbSetArrow(ctx, base, arrow, SbF(base, screen + 0x1D8), SbF(base, screen + 0x1DC));
  }
  const uint32_t icon_node = field(0x20);
  for (uint32_t offset = 0x30; offset <= 0x3C; offset += 4) set(offset, Load32(base, icon_node + kSbNodeColour));
  set(0x40, 0);
  set(0x44, 1);
  G(821FDB18, portrait);
  G(821FDB18, icon2);
  G(821FDB18, icon1);
}
void W_SbOpen(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, kSbCustomizeSize});
  // Memory it only reads, but which the functions it calls change on the way: the unit (max HP),
  // the arrow's node and the EXP bar's node.
  if (c.r5.u32 == 1 && c.r6.u32) w.push_back({c.r6.u32, 0x2A8});
  // The scene: layer "Arrange" of the UI ([GM+E8]: count, list, names at +4), its child "05" (count
  // +0, list +104, names at +5C).
  auto lookup = [&](uint32_t owner, uint32_t list, uint32_t name_at, const char* name) -> uint32_t {
    const int32_t count = owner ? S32(Load32(base, owner)) : 0;
    for (int32_t i = 0; i < count; ++i) {
      const uint32_t entry = Load32(base, Load32(base, owner + list) + uint32_t(i) * 4);
      if (std::strcmp(reinterpret_cast<const char*>(base + entry + name_at), name) == 0) return entry;
    }
    return 0;
  };
  const uint32_t layer = lookup(Load32(base, kSbGlobalManager + 0xE8), 4, 4, "Arrange");
  const uint32_t scene = lookup(layer, 0x104, 0x5C, "05");
  SbWatchNode(w, base, scene, kSbArrow, kSbX, 8);
  SbWatchNode(w, base, scene, kSbRed, kSbW, 4);
}

// The level-up icons while a level-up is being shown (+70). First the first icon blinks: its alpha
// runs down and up at 510 a second, each run ending when the byte wraps round (4 runs in battle, 2 in
// the HQ). Then the second icon fades out at 500 a second; after it the level-up message opens.
void SbStepLevelUpIcons(PPCContext& ctx, u8* base, uint32_t screen, double dt) {
  const int32_t runs = Load32(base, screen + 0x94) == 1 ? 4 : 2;
  const int32_t done = S32(Load32(base, screen + 0x40));
  if (done < runs) {
    const uint8_t alpha = Load8(base, screen + 0x30);
    Store8(base, screen + 0x34, alpha);
    const bool down = done % 2 == 1;
    const uint8_t next = SbAlphaByte(down ? double(float(-std::fma(dt, 510.0, -double(alpha))))
                                          : SbFmadds(dt, 510.0, alpha));
    Store8(base, screen + 0x30, next);
    if (down ? next > alpha : next < alpha) {
      Store8(base, screen + 0x30, down ? 0 : 0xFF);
      Store32(base, screen + 0x40, uint32_t(done) + 1);
    }
    return;
  }
  const uint8_t alpha = Load8(base, screen + 0x38);
  const uint8_t next = SbAlphaByte(double(float(-std::fma(dt, 500.0, -double(alpha)))));
  Store8(base, screen + 0x3C, alpha);
  Store8(base, screen + 0x38, next);
  Store8(base, screen + 0x34, Load8(base, screen + 0x30));
  if (next <= alpha) return;
  const uint32_t message_length = Load32(base, screen + 0x48);
  Store32(base, screen + 0x70, 0);
  Store8(base, screen + 0x38, 0);
  Store32(base, screen + 0x40, 0);
  if (message_length == 0) return;
  Store32(base, screen + 0x4C, 1);
  // Closed through WSEquipCustomize_OnMessageClosed.
  G(820D8EB0, SbGM(ctx, base, 0xF8), 0x82141D50, screen, 0xB, screen + 0x31C);
}

// WSEquipCustomize_Update(screen, f1 dt): one frame.
//   Phase 1, the row list: up/down choose the attributes or the EXP pool, A edits that row, B goes
//     back to the member list, L/R (buttons 8 and 9) switch to the member before or after.
//   Phase 2, the attributes: up/down choose one, A puts a point in it (at most 50), B drops the
//     changes (or leaves, if there are none), X (button 2) asks whether to keep them.
//   Phase 2, the EXP pool: holding A pours EXP into the character, 600 a second, up to the next level.
//   Phase 3: the yes/no box: yes keeps the changes (and ends the battle's level-up screen), no puts
//     the attributes back.
void Native_WSEquipCustomize_Update(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0xB0);
  auto field = [&](uint32_t offset) { return Load32(base, screen + offset); };
  auto set = [&](uint32_t offset, uint32_t v) { Store32(base, screen + offset, v); };

  const uint32_t input = Input(ctx, base);
  if (field(0x10) != field(0x14)) set(0x10, field(0x14));
  if (field(0x70) != 0) {
    SbStepLevelUpIcons(ctx, base, screen, dt);
  } else {
    Store8(base, screen + 0x38, 0xFF);
    Store8(base, screen + 0x30, 0xFF);
  }
  Store32(base, field(0x24) + kSbNodeColour, field(0x38));
  Store32(base, field(0x20) + kSbNodeColour, field(0x30));
  const uint32_t game = SbGame(ctx, base);
  const uint32_t status = SbStatus(ctx, base, game, field(0x54));
  auto record = [&] { return Load32(base, status); };

  auto pressed = [&](uint32_t button, uint32_t mode = 0) { return SbPressed(ctx, base, input, button, mode); };
  auto retake_numbers = [&] {
    G(82141FB0, screen);
    G(82142188, screen, field(0x54));
  };
  auto drop_changes = [&] {
    for (uint32_t i = 0; i < 6; ++i) Store8(base, record() + 8 + i, uint8_t(field(0x9C + i * 4)));
    Store8(base, record() + 2, uint8_t(field(0xB4) + Load8(base, record() + 2)));
    set(0xB4, 0);
    retake_numbers();
  };
  // The arrow. A glide starts where the arrow is now.
  auto idle_arrow = [&] {
    ctx.r3.u64 = SbArrowSystem(ctx, base);
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
  };
  auto start_glide = [&] {
    set(0x1F0, 1);
    G(82160168, SbArrowSystem(ctx, base));
  };
  auto glide_to = [&](uint32_t arrow, SbPlace to) {
    ctx.r3.u64 = arrow;
    ctx.f1.f64 = to.x;
    ctx.f2.f64 = to.y;
    ctx.f3.f64 = 0.1f;
    CallSet(ctx, base, 0x82160190, sub_82160190, kR3, kF1 | kF2 | kF3);
    ctx.r3.u64 = SbArrowSystem(ctx, base);
    ctx.f1.f64 = 0.0;
    CallSet(ctx, base, 0x82160180, sub_82160180, kR3, kF1);
  };
  auto row_place = [&](int32_t row) { return SbLinePlace(base, screen, 0x1D0, 0x1E8, row); };
  auto attribute_place = [&] { return SbLinePlace(base, screen, 0x1D8, 0x1EC, S32(field(0x304))); };
  auto back_to_rows = [&] {
    set(0x14, 1);
    start_glide();
    const int32_t row = S32(field(0xC00));
    const uint32_t arrow = SbArrowSystem(ctx, base);
    glide_to(arrow, row_place(row));
  };
  auto arrow_to_row = [&] {
    const int32_t row = S32(field(0xC00));
    const uint32_t arrow = SbArrowSystem(ctx, base);
    const SbPlace at = row_place(row);
    SbSetArrow(ctx, base, arrow, at.x, at.y);
  };
  auto still_gliding = [&] {
    if (field(0x1F0) == 0) return false;
    ctx.r3.u64 = SbArrowSystem(ctx, base);
    ctx.f1.f64 = dt;
    set(0x1F0, uint32_t(CallSet(ctx, base, 0x82160208, sub_82160208, kR3, kF1)));
    return field(0x1F0) != 0;
  };

  const uint32_t phase = field(0x10);
  if (phase == 3) {
    const uint32_t answer = field(0x1F8);
    if (answer == 0) {
      if (field(0x1F4) != 0) return;  // still open
      const uint32_t choices = frame.At(0x50);
      Store32(base, choices, Text(ctx, base, SbGame(ctx, base), 0x27B7));
      Store32(base, choices + 4, Text(ctx, base, SbGame(ctx, base), 0x27B6));
      set(0x1FC, 1);
      const uint32_t texts = SbGame(ctx, base);
      const uint32_t boxes = SbGM(ctx, base, 0xF8);
      const uint32_t title = Text(ctx, base, texts, 0x27CB);
      // Answered through WSEquipCustomize_OnConfirm.
      const uint32_t box = uint32_t(G(820D8D38, boxes, 2, choices, 0x82141D80, screen, title));
      set(0x1F4, box);
      G(820D76E8, box, 1);
    } else if (answer == 1) {
      set(0xB4, 0);
      set(0x1F8, 0);
      G(82141F48, screen);
      retake_numbers();
      if (field(0x94) == 0) {
        back_to_rows();
      } else if (field(0x94) == 1) {
        G(8211FDF8, field(0xBF8));
        G(8211D9E8, field(0xBF8));
        G(820FD658, Load32(base, 0x825E2074));
      }
    } else if (answer == 2) {
      set(0x1FC, 0);
      drop_changes();
      set(0x308, 0);
      set(0x1F8, 0);
      set(0x14, 2);
    }
    return;
  }

  if (phase == 2) {
    if (still_gliding()) return;
    const uint32_t row = field(0xC00);
    if (row == 1) {  // the EXP pool
      if (pressed(kButtonB)) {
        PlayCue(ctx, base, kCueCancel);
        back_to_rows();
      } else if (pressed(kButtonA)) {
        set(0x4C, 0);
      } else if (SbHeld(ctx, base, input, kButtonA)) {
        const int32_t pool = S32(field(0x58));
        if (pool > 0 && field(0x70) == 0 && field(0x90) == 1 && field(0x44) != 0 && field(0x4C) == 0 &&
            SbS8(Load8(base, record())) < 99) {
          uint32_t amount = uint32_t(std::min(Fctiwz(Fmuls(dt, 600.0)), pool));
          set(0x6C, amount + field(0x6C));
          GM(ctx, base);
          if (S32(field(0x6C)) > 500) {  // no more than one level's worth in one go
            GM(ctx, base);
            amount = amount - field(0x6C) + 500;
          }
          set(0x58, field(0x58) - amount);
          set(0x78, amount + field(0x78));
          GM(ctx, base);
          if (S32(field(0x78)) > 500) {  // what is above the next level goes back to the pool
            GM(ctx, base);
            G(820C8D80, game, field(0x58) + field(0x78) - 500);
            GM(ctx, base);
            Store32(base, record() + 4, 500);
          } else {
            G(820C8D80, game, field(0x58));
            Store32(base, record() + 4, field(0x78));
          }
          const int32_t old_level = SbS8(Load8(base, record()));
          if (S32(uint32_t(G(820D2378, status))) > 0) {
            G(820D27D0, status);
            const int32_t new_level = SbS8(Load8(base, record()));
            const int32_t character = SbS16(uint32_t(G(820D1A40, status)));
            set(0x48, uint32_t(G(820C87A0, game, character, old_level, new_level, 0x400, screen + 0x31C)));
            set(0x70, 1);
            set(0x44, 0);
            set(0x6C, 0);
            PlayCue(ctx, base, kSbCueLevelUp);
          } else {
            set(0x70, 0);
          }
          retake_numbers();
        }
      } else if (!SbHeld(ctx, base, input, kButtonA)) {
        set(0x44, 1);
        set(0x90, 1);
      }
      idle_arrow();
      return;
    }
    if (row != 0) return;

    // The attributes.
    if (pressed(kButtonB)) {
      PlayCue(ctx, base, kCueCancel);
      if (field(0x308) != 0) {
        drop_changes();
        set(0x308, 0);
      } else if (field(0x94) == 0) {
        back_to_rows();
      }
      return;
    }
    if (pressed(kButtonA)) {
      if (field(0x70) != 0) return;
      if (S32(field(0x98)) <= 0 || S32(uint32_t(G(820D20B0, status, field(0x304)))) >= 50) {
        PlayCue(ctx, base, kSbCueRefused);
        return;
      }
      if (field(0x50) != 0) G(82141FB0, screen);
      PlayCue(ctx, base, kCueOk);
      set(0x308, 1);
      set(0xB4, field(0xB4) + 1);
      Store8(base, record() + 2, uint8_t(Load8(base, record() + 2) - 1));
      const uint32_t attribute = record() + field(0x304) + 8;
      Store8(base, attribute, uint8_t(Load8(base, attribute) + 1));
      G(82142188, screen, field(0x54));
      return;
    }
    // Down and up go round the six attributes (mode 3: with the stick and key repeat).
    constexpr uint32_t kDown = 0xD, kUp = 0xC, kButtonX = 2;
    int32_t step = 0;
    if (pressed(kDown, 3)) {
      step = 1;
    } else if (pressed(kUp, 3)) {
      step = -1;
    }
    if (step != 0) {
      set(0x304, field(0x304) + uint32_t(step));
      if (step > 0 && S32(field(0x304)) > 5) set(0x304, 0);
      if (step < 0 && S32(field(0x304)) < 0) set(0x304, 5);
      const uint32_t arrow = SbArrowSystem(ctx, base);
      const SbPlace at = attribute_place();
      SbSetArrow(ctx, base, arrow, at.x, at.y);
      PlayCue(ctx, base, kCueCursor);
      return;
    }
    if (pressed(kButtonX)) {
      const uint32_t mode = field(0x94);
      if (mode == 1 || (mode == 0 && field(0x308) != 0)) set(0x14, 3);
      return;
    }
    idle_arrow();
    return;
  }

  if (phase != 1) return;
  if (still_gliding()) return;
  ctx.r3.u64 = screen + 0xBFC;
  ctx.f1.f64 = dt;
  if (uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1)) != 0) {
    SbArrowFrame(ctx, base, 0.0);
    arrow_to_row();
  }
  idle_arrow();
  if (pressed(kButtonB)) {
    G(82136528, Load32(base, kSbArrange), 3);
    return;
  }
  if (pressed(kButtonA)) {
    set(0x90, 0);
    set(0x14, 2);
    PlayCue(ctx, base, kCueOk);
    const uint32_t row = field(0xC00);
    if (row == 0) {
      set(0x50, 1);
      start_glide();
      const uint32_t arrow = SbArrowSystem(ctx, base);
      glide_to(arrow, attribute_place());
    } else if (row == 1) {
      start_glide();
      const uint32_t arrow = SbArrowSystem(ctx, base);
      glide_to(arrow, {SbF(base, screen + 0x1E0), SbF(base, screen + 0x1E4)});
    }
    return;
  }

  constexpr uint32_t kShoulderL = 8, kShoulderR = 9;
  uint32_t key;
  if (pressed(kShoulderL)) {
    key = uint32_t(G(821372F0, Load32(base, kSbArrange)));
  } else if (pressed(kShoulderR)) {
    key = uint32_t(G(82137270, Load32(base, kSbArrange)));
  } else {
    return;
  }
  if (key != field(0x54)) {
    G(82144528, Load32(base, kSbCustomize), key, field(0x94), 0);
    set(0x10, 1);
    PlayCue(ctx, base, kSbCueSwitch);
  } else {  // the only member
    arrow_to_row();
    SbArrowFrame(ctx, base, 0.0);
    PlayCue(ctx, base, kSbCueRefused);
  }
}
void W_SbUpdate(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t screen = c.r3.u32;
  w.push_back({screen, kSbCustomizeSize});
  w.push_back({Load32(base, screen + 0x20) + kSbNodeColour, 4});
  w.push_back({Load32(base, screen + 0x24) + kSbNodeColour, 4});
  SbWatchRecord(w, c, base, Load32(base, screen + 0x54));
}
