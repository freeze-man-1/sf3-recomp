// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The character detail screen of the HQ (WSCharDetail, 0x193B0 bytes; the battle's BSCharDetail
// shares it), and the game-clear stage's Init (82172FF8), native.
//
// WSCharDetail fields used here: +58 the page (1..9), +18E50.. the equipment load (+18E50 the
// capacity, +18E54 the load), +18EA4 the character id, +18F50 "texts need a redraw", +18F70 the 3D
// model, +18F74 the battle unit (set when the screen shows a unit in battle), +19008 the model's
// turn angle, +1904C/+1910C the skills' ids and their texts, +19384.. the help bar's texts.

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C9028)  // (game, id): the character's CharStatus
SF3_GUEST(sub_820C9550)  // (game, skill id): the skill's name text
SF3_GUEST(sub_820C9C60)  // Tables_FindEquip(game, id)
SF3_GUEST(sub_820D16F8)  // CharStatus_OwnSkill(status, slot): the skill in that slot, or 0
SF3_GUEST(sub_8212F320)  // (list at +20, count, 0): sets up the skill list
SF3_GUEST(sub_820DE2B0)  // UIHelpBar_Draw(bar, pairs, count)
SF3_GUEST(sub_8216DBC8)  // WSCharDetail_FormatStatusTexts(screen, id)
SF3_GUEST(sub_8216EBA8)  // WSCharDetail_DrawStatusPage(screen)
SF3_GUEST(sub_821698D8)  // WSCharDetail_DrawSpecPage(screen, part)
SF3_GUEST(sub_8216C9E0)  // WSCharDetail_DrawWeaponPanel(screen, part)
SF3_GUEST(sub_8216B638)  // WSCharDetail_DrawEquipPage(screen, part)
SF3_GUEST(sub_8216D958)  // WSCharDetail_DrawButtonHelp(screen)
SF3_GUEST(sub_820EB138)  // (node): draws the screen's scene
SF3_GUEST(sub_82120E50)  // (model +50): stops the model's animation
SF3_GUEST(sub_82120C58)  // (model +50, 0): detaches the first animation
SF3_GUEST(sub_82120C80)  // (model +50, 0): detaches the second animation
SF3_GUEST(sub_821233B0)  // MemsetArg2_28(pool, block): frees a block of the pool
SF3_GUEST(sub_820D7508)  // ActorRef_Set(ref, value)
SF3_GUEST(sub_820DCC40)  // IconManager_SetCharList(icons, ids, count)
SF3_GUEST(sub_820DD098)  // IconManager_LoadAll(icons)
SF3_GUEST(sub_821733B8)  // starts the game-clear flow (r3 the flow [825E221C])
SF3_GUEST(sub_82173D78)  // loads the menu cues 5020000-5020007
SF3_GUEST(sub_8217D098)  // Sf3Audio_LoadSfxWav(manager)
SF3_GUEST(sub_8211F960)  // BattleUnit_Defense(unit): f1
SF3_GUEST(sub_8211F9D0)  // BattleUnit_MagicDefense(unit): f1
SF3_GUEST(sub_8211FD60)  // BattleUnit_Move(unit)
SF3_GUEST(sub_8211FDB0)  // BattleUnit_Jump(unit)
SF3_GUEST(sub_8211F250)  // BattleUnit_Element(unit)
SF3_GUEST(sub_8211F220)  // BattleUnit_Level(unit)
SF3_GUEST(sub_8211F238)  // BattleUnit_Exp(unit)
SF3_GUEST(sub_8211F1D8)  // BattleUnit_CharId(unit)
SF3_GUEST(sub_8211F248)  // BattleUnit_Class(unit)
SF3_GUEST(sub_820D2BD8)  // CharStatus_Attack(status): f1
SF3_GUEST(sub_820D2CC8)  // CharStatus_Defense(status): f1
SF3_GUEST(sub_820D2C38)  // CharStatus_MagicAttack(status): f1
SF3_GUEST(sub_820D2D28)  // CharStatus_MagicDefense(status): f1
SF3_GUEST(sub_820D2DB8)  // CharStatus_Accuracy(status): f1
SF3_GUEST(sub_820D2E58)  // CharStatus_Evasion(status): f1
SF3_GUEST(sub_820D20D8)  // CharStatus_Attribute(status, n)
SF3_GUEST(sub_820D1FD8)  // CharStatus_Resistance(status, n)
SF3_GUEST(sub_820D1920)  // CharStatus_SetEquip(status, slot, id)
SF3_GUEST(sub_820D27D0)  // CharStatus_BuildSkills(status)
SF3_GUEST(sub_820D2A40)  // CharStatus_Move(status)
SF3_GUEST(sub_820D1AD0)  // CharStatus_Jump(status)
SF3_GUEST(sub_820D1AB0)  // CharStatus_Element(status)
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId(status)
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class(status)
SF3_GUEST(sub_820D1EE0)  // CharStatus_Cost(status)
SF3_GUEST(sub_820D2AA0)  // CharStatus_MaxHp(status)
SF3_GUEST(sub_820D2B10)  // CharStatus_MaxSp(status)
SF3_GUEST(sub_820D1948)  // CharStatus_BattleStartSp(status)
SF3_GUEST(sub_820C95E0)  // (game, equipment id): the equipment's name text
SF3_GUEST(sub_820C9AB8)  // Tables_FindAbility(game, id)
SF3_GUEST(sub_820C9B10)  // Tables_FindSkill(game, id)
SF3_GUEST(sub_820C9368)  // (game, character id): the character's name text
SF3_GUEST(sub_820C93F8)  // (game, class): the class's name text
SF3_GUEST(sub_820C9A28)  // (game, character id): the character's actor row (model and anim ids)
SF3_GUEST(sub_820EF030)  // (skill text list +6C, skill row): shows the skill's text
SF3_GUEST(sub_820C8758)  // swprintf
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_82169740)  // WSCharDetail_ComputeEquipLoad(screen)
SF3_GUEST(sub_8217A7B8)  // ([825E17F8], 2)
SF3_GUEST(sub_820C6300)  // (resource manager, that)
SF3_GUEST(sub_820D7560)  // ActorResource_SetFromId(model, character id)
SF3_GUEST(sub_82123350)  // SkillSlots_Add(pool, anim, mesh): a new block, or 0
SF3_GUEST(sub_82122FD8)  // (block): sets it up
SF3_GUEST(sub_821218A8)  // (model +50, 1, f1 0): starts the model's animation
SF3_GUEST(sub_821212D8)  // (battle unit +70): restarts the unit's animation
#undef SF3_GUEST

constexpr uint32_t kCDGlobalManager = 0x825E16E0;  // what GlobalManager_Get returns
constexpr uint32_t kCDHelpBar = 0x825E1FBC;        // the help bar at the bottom of the screen
constexpr uint32_t kCDGameClearFlow = 0x825E221C;  // the game-clear flow

// GlobalManager_Get() and its game data (+C0).
uint32_t CD_Manager(PPCContext& ctx, u8* base) { return uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)); }
uint32_t CD_Game(PPCContext& ctx, u8* base) { return Load32(base, CD_Manager(ctx, base) + 0xC0); }

void W_CD_None(std::vector<Range>&, const PPCContext&, const u8*) {}

// fctiwz as the recompiled code does it: toward zero; NaN and too small give INT_MIN, too large
// INT_MAX.
int32_t CD_Fctiwz(double v) {
  if (std::isnan(v) || !(v > -2147483649.0)) return INT32_MIN;
  if (v >= 2147483647.0) return INT32_MAX;
  return int32_t(v);
}

// Stat colours: better than the reference (green), worse (red), the same (white).
constexpr uint32_t kCDBetter = 0xFF00DE3C, kCDWorse = 0xC8E6000A, kCDSame = 0xFFFFFFFF;
constexpr uint32_t kCDNumber = 0x82001838;  // L"%d"
constexpr uint32_t kCDDashes = 0x820050B0;  // L"--"

// ================================================================================================
// Character detail
// ================================================================================================

// WSCharDetail_CollectStats(screen): the six battle stats (+18E04 attack, +18E0C defense, +18E08
// magic attack, +18E10 magic defense, +18E14 accuracy, +18E18 evasion) and the six attributes
// (+18E1C) and resistances (+18E34) to show. For a battle unit (source +18EEC = 3) they come from
// the unit (+18F74: +280/+284/+294/+298 and its two defense getters, +260 and +248) and each is
// coloured (+19060.., +19078.. for the attributes) green when it beats the character's own
// CharStatus value, white otherwise. Else they come from the CharStatus and all colours are white.
// Without a CharStatus the comparisons use stack words the original never set.
void W_WSCharDetail_CollectStats(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18E04, 0x48});
  w.push_back({c.r3.u32 + 0x19060, 0x30});
}
void Native_WSCharDetail_CollectStats(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  static constexpr uint32_t kStats[6] = {0x18E04, 0x18E0C, 0x18E08, 0x18E10, 0x18E14, 0x18E18};
  Frame frame(ctx, base, 0x120);
  const uint32_t scratch = frame.At(0x50), attributes = frame.At(0x60), resistances = frame.At(0x80);
  const uint32_t game = CD_Game(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x18EA4)));
  const auto stat = [&](uint32_t i, int32_t v) { Store32(base, screen + kStats[i], uint32_t(v)); };
  if (S32(Load32(base, screen + 0x18EEC)) != 3) {
    if (status != 0) {
      G(820D2BD8, status);
      stat(0, CD_Fctiwz(ctx.f1.f64));
      G(820D2CC8, status);
      stat(1, CD_Fctiwz(ctx.f1.f64));
      G(820D2C38, status);
      stat(2, CD_Fctiwz(ctx.f1.f64));
      G(820D2D28, status);
      stat(3, CD_Fctiwz(ctx.f1.f64));
      G(820D2DB8, status);
      stat(4, CD_Fctiwz(ctx.f1.f64));
      G(820D2E58, status);
      stat(5, CD_Fctiwz(ctx.f1.f64));
      for (uint32_t k = 0; k < 6; ++k) {
        Store32(base, screen + 0x18E1C + 4 * k, uint32_t(G(820D20D8, status, k)));
        Store32(base, screen + 0x18E34 + 4 * k, uint32_t(G(820D1FD8, status, k)));
      }
    }
    for (uint32_t i = 0; i < 6; ++i) Store32(base, screen + 0x19060 + 4 * i, kCDSame);
    for (uint32_t k = 0; k < 6; ++k) Store32(base, screen + 0x19078 + 4 * k, kCDSame);
    return;
  }
  const uint32_t unit_at = screen + 0x18F74;
  if (const uint32_t unit = Load32(base, unit_at); unit != 0) {
    stat(0, CD_Fctiwz(LoadF32(base, unit + 0x280)));
    G(8211F960, unit);
    stat(1, CD_Fctiwz(ctx.f1.f64));
    const uint32_t u = Load32(base, unit_at);
    stat(2, CD_Fctiwz(LoadF32(base, u + 0x284)));
    G(8211F9D0, u);
    stat(3, CD_Fctiwz(ctx.f1.f64));
    const uint32_t v = Load32(base, unit_at);
    stat(4, CD_Fctiwz(LoadF32(base, v + 0x294)));
    stat(5, CD_Fctiwz(LoadF32(base, v + 0x298)));
    for (uint32_t k = 0; k < 6; ++k) {
      Store32(base, screen + 0x18E1C + 4 * k, Load32(base, Load32(base, unit_at) + 0x260 + 4 * k));
      Store32(base, screen + 0x18E34 + 4 * k, Load32(base, Load32(base, unit_at) + 0x248 + 4 * k));
    }
  }
  int32_t own[6];
  if (status != 0) {
    static constexpr uint32_t kGetters[6] = {0x820D2BD8, 0x820D2CC8, 0x820D2C38, 0x820D2D28, 0x820D2DB8, 0x820D2E58};
    static constexpr GuestFn kFns[6] = {sub_820D2BD8, sub_820D2CC8, sub_820D2C38, sub_820D2D28, sub_820D2DB8, sub_820D2E58};
    for (uint32_t i = 0; i < 6; ++i) {
      CallG(ctx, base, kGetters[i], kFns[i], status);
      // (stfd of the fctiwz result to the stack, then its low word)
      Store64(base, scratch, uint64_t(int64_t(CD_Fctiwz(ctx.f1.f64))));
      own[i] = S32(Load32(base, scratch + 4));
    }
    for (uint32_t k = 0; k < 6; ++k) {
      Store32(base, attributes + 4 * k, uint32_t(G(820D20D8, status, k)));
      Store32(base, resistances + 4 * k, uint32_t(G(820D1FD8, status, k)));
    }
  } else {
    for (int32_t& v : own) v = S32(Load32(base, scratch));
  }
  for (uint32_t i = 0; i < 6; ++i)
    Store32(base, screen + 0x19060 + 4 * i, S32(Load32(base, screen + kStats[i])) > own[i] ? kCDBetter : kCDSame);
  for (uint32_t k = 0; k < 6; ++k)
    Store32(base, screen + 0x19078 + 4 * k,
            S32(Load32(base, screen + 0x18E1C + 4 * k)) > S32(Load32(base, attributes + 4 * k)) ? kCDBetter : kCDSame);
}

// The equipment preview's figures from the equipment row `equip` (+4 weight, +5, +6/+8/+A/+C/+E/+10
// the stat bonuses, +1C and +22 six attribute and six resistance bonuses) into +18DA8.., and the
// accuracy (+18DC8) and evasion (+18DCC) it makes: the CharStatus's with `slot` emptied, then
// with `id` put back (CharStatus_SetEquip), the difference.
void CD_PreviewFigures(PPCContext& ctx, u8* base, uint32_t screen, uint32_t equip, uint32_t status,
                       uint32_t slot_at, uint32_t id_at) {
  Store32(base, screen + 0x18DA8, uint32_t(int32_t(int8_t(Load8(base, equip + 4)))));
  Store32(base, screen + 0x18DAC, uint32_t(int32_t(int16_t(Load16(base, equip + 6)))));
  Store32(base, screen + 0x18DB0, uint32_t(int32_t(int16_t(Load16(base, equip + 8)))));
  Store32(base, screen + 0x18DB4, uint32_t(int32_t(int8_t(Load8(base, equip + 5)))));
  Store32(base, screen + 0x18DB8, uint32_t(int32_t(int16_t(Load16(base, equip + 0xA)))));
  Store32(base, screen + 0x18DBC, uint32_t(int32_t(int16_t(Load16(base, equip + 0xC)))));
  Store32(base, screen + 0x18DC0, uint32_t(int32_t(int16_t(Load16(base, equip + 0xE)))));
  Store32(base, screen + 0x18DC4, uint32_t(int32_t(int16_t(Load16(base, equip + 0x10)))));
  const uint32_t slot = slot_at ? Load32(base, slot_at) : 0;
  G(820D1920, status, slot, 0);
  G(820D2DB8, status);
  const double accuracy = ctx.f1.f64;
  G(820D2E58, status);
  const double evasion = ctx.f1.f64;
  G(820D1920, status, slot_at ? Load32(base, slot_at) : 0, Load32(base, id_at));
  G(820D2DB8, status);
  Store32(base, screen + 0x18DC8, uint32_t(CD_Fctiwz(double(float(ctx.f1.f64 - accuracy)))));
  G(820D2E58, status);
  Store32(base, screen + 0x18DCC, uint32_t(CD_Fctiwz(double(float(ctx.f1.f64 - evasion)))));
  for (uint32_t k = 0; k < 6; ++k) {
    Store32(base, screen + 0x18DD0 + 4 * k, uint32_t(int32_t(int8_t(Load8(base, equip + 0x1C + k)))));
    Store32(base, screen + 0x18DE8 + 4 * k, uint32_t(int32_t(int8_t(Load8(base, equip + 0x22 + k)))));
  }
}

// The equipment's ability (+18 of the row, 1..1000): its row (+190B4) and whether there is one
// (+18F58).
void CD_PreviewAbility(PPCContext& ctx, u8* base, uint32_t screen, uint32_t game, uint32_t equip) {
  const int32_t ability = S32(Load32(base, equip + 0x18));
  if (ability <= 1000 && ability > 0) {
    Store32(base, screen + 0x190B4, uint32_t(G(820C9AB8, game, uint32_t(ability))));
    Store32(base, screen + 0x18F58, 1);
  } else {
    Store32(base, screen + 0x18F58, 0);
  }
}

// WSCharDetail_PreviewEquipStats(screen): the figures for the weapon the character holds (slot 0,
// the CharStatus's +10, kept in +18EA0): its name text (+190F8), the tens digit of its id
// (+18EF4), the character's +3 byte (+18EF8), its ability and its stat bonuses (see
// CD_PreviewFigures). Without a weapon the original goes on with a stack word it never set as the
// equipment row (and stops if that is 0).
void W_WSCharDetail_PreviewEquipStats(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18DA8, 0x58});
  w.push_back({c.r3.u32 + 0x18EA0, 4});
  w.push_back({c.r3.u32 + 0x18EF4, 8});
  w.push_back({c.r3.u32 + 0x18F58, 4});
  w.push_back({c.r3.u32 + 0x190B4, 4});
  w.push_back({c.r3.u32 + 0x190F8, 4});
}
void Native_WSCharDetail_PreviewEquipStats(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t weapon = screen + 0x18EA0;
  Frame frame(ctx, base, 0xA0);
  const uint32_t game = CD_Game(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x18EA4)));
  Store32(base, weapon, Load32(base, Load32(base, status) + 0x10));
  Store32(base, screen + 0x18EF8, uint32_t(int32_t(int8_t(Load8(base, Load32(base, status) + 3)))));
  uint32_t equip;
  if (Load32(base, weapon) != 0) {
    equip = uint32_t(G(820C9C60, game, Load32(base, weapon)));
    const uint32_t name = uint32_t(G(820C95E0, game, Load32(base, weapon)));
    const int32_t tens = DivW(S32(Load32(base, weapon)), 10);
    Store32(base, screen + 0x190F8, name);
    Store32(base, screen + 0x18EF4, uint32_t(tens - DivW(tens, 10) * 10));
  } else {
    equip = Load32(base, frame.At(0x50));
  }
  if (equip == 0) return;
  CD_PreviewAbility(ctx, base, screen, game, equip);
  CD_PreviewFigures(ctx, base, screen, equip, status, 0, weapon);
}

// WSCharDetail_PreviewSkillStats(screen): rebuilds the character's skills, then for the
// equipment being chosen (+18EAC) for the slot +18E4C: its ability (as above), its skill (+18 of
// the row past 1000: the skill's text goes to the list at +6C, +18F5C says there is one) and its
// stat bonuses (see CD_PreviewFigures).
void W_WSCharDetail_PreviewSkillStats(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18DA8, 0x58});
  w.push_back({c.r3.u32 + 0x18F58, 8});
  w.push_back({c.r3.u32 + 0x190B4, 4});
}
void Native_WSCharDetail_PreviewSkillStats(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t chosen = screen + 0x18EAC;
  Frame frame(ctx, base, 0xA0);
  const uint32_t game = CD_Game(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x18EA4)));
  G(820D27D0, status);
  const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, chosen)));
  if (equip == 0) return;
  CD_PreviewAbility(ctx, base, screen, game, equip);
  const int32_t skill = S32(Load32(base, equip + 0x18));
  if (skill > 1000) {
    G(820EF030, screen + 0x6C, uint32_t(G(820C9B10, game, uint32_t(skill))));
    Store32(base, screen + 0x18F5C, 1);
  } else {
    Store32(base, screen + 0x18F5C, 0);
  }
  CD_PreviewFigures(ctx, base, screen, equip, status, screen + 0x18E4C, chosen);
}

// WSCharDetail_FormatStatusTexts(screen, id): the status page's figures and texts for character
// `id`. For a battle unit (+18EEC = 3, the unit at +18F74) the move and jump come from the unit,
// coloured against the CharStatus's (+19058: green more, white the same, red less; +1905C: green
// more, else white), and so do the level, HP and SP; otherwise from the CharStatus (both white).
// Then: the element (+18F54), the experience to the next level (+18EF0: 500 less the experience,
// 500 if that is negative, 0 from level 99; shown as "--" past level 98), the name (+19158) and
// class (+1915C) texts, the cost (+18E50), and for each of the ten equipment slots (the
// CharStatus's +10..+34) its id (+18EA0, +18E58, +18E60.., +18E70.., +18E88..), name text and
// weight (+18E5C, +18E68.., +18E7C.., +18E94..; texts from +19194). Last the equipment load.
// The numbers are written with swprintf "%d" to the texts at +19164 (move), +19174 (jump),
// +19184 (to next level), +19234 (level), +19244 (max HP), +19364 (HP), +19264 (max SP) and
// +19344 (SP). HP and SP are capped at 9999; out of battle the SP shown is the battle-start SP
// (no more than the max SP) and the HP the max HP.
void W_WSCharDetail_FormatStatusTexts(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18E50, 0xB0});
  w.push_back({c.r3.u32 + 0x18F54, 4});
  w.push_back({c.r3.u32 + 0x18F68, 4});
  w.push_back({c.r3.u32 + 0x19058, 8});
  w.push_back({c.r3.u32 + 0x190D4, 0x28});
  w.push_back({c.r3.u32 + 0x19158, 8});
  w.push_back({c.r3.u32 + 0x19164, 0x210});
}
void Native_WSCharDetail_FormatStatusTexts(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, id = ctx.r4.u32;
  const auto text = [&](uint32_t at, uint32_t value) { G(820C8758, screen + at, kCDNumber, value); };
  Frame frame(ctx, base, 0xB0);
  const uint32_t game = CD_Game(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, id));
  const uint32_t next = screen + 0x18EF0;
  // to the next level: 500 less the experience, 500 if that is negative, 0 from level 99
  const auto to_next = [&](uint32_t exp) {
    const int32_t left = 500 - S32(exp);
    Store32(base, next, uint32_t(left));
    if (left < 0) Store32(base, next, 500);
    if (int8_t(Load8(base, Load32(base, status))) >= 99) Store32(base, next, 0);
  };
  int32_t level, hp_max, hp, sp_max, sp;
  if (S32(Load32(base, screen + 0x18EEC)) == 3) {
    const uint32_t unit_at = screen + 0x18F74;
    const int32_t move = S32(uint32_t(G(8211FD60, Load32(base, unit_at))));
    const int32_t jump = S32(uint32_t(G(8211FDB0, Load32(base, unit_at))));
    const int32_t own_move = S32(uint32_t(G(820D2A40, status)));
    const int32_t own_jump = int8_t(G(820D1AD0, status));
    Store32(base, screen + 0x19058, move > own_move ? kCDBetter : move == own_move ? kCDSame : kCDWorse);
    Store32(base, screen + 0x1905C, jump > own_jump ? kCDBetter : kCDSame);
    Store32(base, screen + 0x18F54, uint32_t(G(8211F250, Load32(base, unit_at))));
    text(0x19164, uint32_t(move));
    text(0x19174, uint32_t(jump));
    CD_Manager(ctx, base);
    G(8211F220, Load32(base, unit_at));
    to_next(uint32_t(G(8211F238, Load32(base, unit_at))));
    Store32(base, screen + 0x19158, uint32_t(G(820C9368, game, uint32_t(G(8211F1D8, Load32(base, unit_at))))));
    Store32(base, screen + 0x1915C, uint32_t(G(820C93F8, game, int8_t(G(8211F248, Load32(base, unit_at))))));
    Store32(base, screen + 0x18E50, uint32_t(G(820D1EE0, status)));
    level = int8_t(G(8211F220, Load32(base, unit_at)));
    const uint32_t unit = Load32(base, unit_at);
    hp_max = std::min(S32(Load32(base, unit + 0x278)), 9999);
    sp_max = std::min(S32(Load32(base, unit + 0x27C)), 9999);
    hp = std::min(S32(Load32(base, unit + 4)), 9999);
    sp = std::min(S32(Load32(base, unit + 0x194)), 9999);
  } else {
    const int32_t move = S32(uint32_t(G(820D2A40, status)));
    const int32_t jump = int8_t(G(820D1AD0, status));
    Store32(base, screen + 0x18F54, uint32_t(G(820D1AB0, status)));
    text(0x19164, uint32_t(move));
    text(0x19174, uint32_t(jump));
    CD_Manager(ctx, base);
    const uint32_t exp = Load32(base, Load32(base, status) + 4);
    Store32(base, screen + 0x19058, kCDSame);
    Store32(base, screen + 0x1905C, kCDSame);
    to_next(exp);
    Store32(base, screen + 0x19158, uint32_t(G(820C9368, game, int16_t(G(820D1A40, status)))));
    Store32(base, screen + 0x1915C, uint32_t(G(820C93F8, game, int8_t(G(820D1AA0, status)))));
    Store32(base, screen + 0x18E50, uint32_t(G(820D1EE0, status)));
    level = int8_t(Load8(base, Load32(base, status)));  // (read before the getters, as the original)
    hp_max = std::min(S32(uint32_t(G(820D2AA0, status))), 9999);
    sp_max = std::min(S32(uint32_t(G(820D2B10, status))), 9999);
    sp = std::min(S32(uint32_t(G(820D1948, status))), sp_max);
    hp = std::min(S32(uint32_t(G(820D2AA0, status))), 9999);
  }
  if (level > 98)
    CallPure(ctx, base, 0x8220B288, sub_8220B288, screen + 0x19184, kCDDashes);
  else
    text(0x19184, Load32(base, next));
  text(0x19234, uint32_t(level));
  text(0x19244, uint32_t(hp_max));
  text(0x19364, uint32_t(hp));
  text(0x19264, uint32_t(sp_max));
  text(0x19344, uint32_t(sp));

  // The equipment: slot n is the CharStatus's +10 + 4n.
  const auto slot = [&](uint32_t n) { return Load32(base, Load32(base, status) + 0x10 + 4 * n); };
  const auto equipment = [&](uint32_t n, uint32_t id_at, uint32_t name_at, uint32_t weight_at, uint32_t text_at) {
    Store32(base, screen + id_at, slot(n));
    if (Load32(base, screen + id_at) == 0) return;
    Store32(base, screen + name_at, uint32_t(G(820C95E0, game, Load32(base, screen + id_at))));
    const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, screen + id_at)));
    const uint32_t weight = uint32_t(int32_t(int8_t(Load8(base, equip + 4))));
    if (weight_at) Store32(base, screen + weight_at, weight);
    text(text_at, weight);
  };
  equipment(1, 0x18E58, 0x190DC, 0x18E5C, 0x191B4);
  for (uint32_t k = 0; k < 2; ++k) equipment(2 + k, 0x18E60 + 4 * k, 0x190D4 + 4 * k, 0x18E68 + 4 * k, 0x19194 + 0x10 * k);
  for (uint32_t k = 0; k < 3; ++k) {
    equipment(4 + k, 0x18E70 + 4 * k, 0x190E0 + 4 * k, 0x18E7C + 4 * k, 0x191C4 + 0x10 * k);
    equipment(7 + k, 0x18E88 + 4 * k, 0x190EC + 4 * k, 0x18E94 + 4 * k, 0x191F4 + 0x10 * k);
  }
  equipment(0, 0x18EA0, 0x190F8, 0, 0x19224);
  G(82169740, screen);
}

// WSCharDetail_LoadModel(screen, id): loads the 3D model of character `id` for the status page
// into the screen's model (+18F70). Out of battle the mesh, animation and two attachment meshes
// and animations are loaded by name (ACTOR\MODEL\%07d.XXM and ACTOR\ANIM\%07d.XXA with the ids at
// +3C/+40, +4C/+50 and +44/+48 of the character's actor row) through the resource manager (slot
// 30 a mesh, slot 38 an animation); in battle they are taken from the unit (+18F74: +48, +B0,
// +B8, +B4), whose own animation (+70, and its +2F8) is paused meanwhile. A missing mesh or
// animation sets +18F7C (no model). The resource manager is marked busy for this screen (+228,
// +224) while it loads, if nobody else has it.
void W_WSCharDetail_LoadModel(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x18F7C, 4});
  w.push_back({Load32(base, kResources) + 0x224, 8});
}
void Native_WSCharDetail_LoadModel(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32, id = ctx.r4.u32;
  Frame frame(ctx, base, 0xF0);
  const uint32_t path = frame.At(0x50);
  constexpr uint32_t kModelPath = 0x82005C98, kAnimPath = 0x82005C84;
  const uint32_t game = CD_Game(ctx, base);
  {
    const uint32_t res = Load32(base, kResources);
    const uint32_t owner = Load32(base, res + 0x228);
    if (owner != 0 && owner != screen) {
      Store32(base, res + 0x224, 0);
    } else {
      Store32(base, res + 0x228, screen);
      Store32(base, res + 0x224, 1);
    }
  }
  const uint32_t res = Load32(base, kResources);
  G(820C6300, res, uint32_t(G(8217A7B8, Load32(base, 0x825E17F8), 2)));
  const uint32_t status = uint32_t(G(820C9028, game, id));
  G(820D27D0, status);
  const uint32_t actor = uint32_t(G(820C9A28, game, int16_t(G(820D1A40, status))));
  const uint32_t unit_at = screen + 0x18F74, failed = screen + 0x18F7C, model_at = screen + 0x18F70;
  const auto load = [&](uint32_t format, uint32_t file, uint32_t slot) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, format, Load32(base, actor + file));
    const uint32_t r = Load32(base, kResources);
    return uint32_t(slot == 0x30 ? CallVirtual(ctx, base, r, 0x30, path, 0) : CallVirtual(ctx, base, r, 0x38, path));
  };
  uint32_t paused = 0, paused_state = 0, mesh, anim;
  if (Load32(base, unit_at) == 0) {
    mesh = load(kModelPath, 0x3C, 0x30);
  } else {
    G(82120E50, Load32(base, unit_at) + 0x70);
    paused = Load32(base, Load32(base, unit_at) + 0x2F8);
    if (paused != 0) {
      paused_state = uint32_t(CallVirtual(ctx, base, Load32(base, paused + 8), 0xC));
      CallVirtual(ctx, base, Load32(base, paused + 8), 0x10, 0);
    }
    mesh = uint32_t(CallVirtual(ctx, base, Load32(base, Load32(base, unit_at) + 0x48), 0x48));
  }
  if (mesh == 0) Store32(base, failed, 1);
  if (Load32(base, unit_at) == 0)
    anim = load(kAnimPath, 0x40, 0x38);
  else
    anim = Load32(base, Load32(base, Load32(base, unit_at) + 0xB0) + 0x18);
  if (anim == 0) Store32(base, failed, 1);
  if (S32(Load32(base, failed)) == 0) {
    const int16_t char_id = int16_t(G(820D1A40, status));
    G(820D7560, Load32(base, model_at), char_id);
    if (const uint32_t block = uint32_t(G(82123350, Load32(base, CD_Manager(ctx, base) + 8), anim, mesh))) {
      G(82122FD8, block);
      G(820D7508, Load32(base, model_at), block);
    }
    // The two attachments: (mesh, anim) by name, or the unit's +B8 / +B4 (a resource holder: +1C
    // the mesh's owner, slot 48, and +18 the animation).
    const auto attachment = [&](uint32_t mesh_file, uint32_t anim_file, uint32_t unit_field, uint32_t attach,
                                GuestFn attach_fn) {
      uint32_t m = 0, a = 0;
      if (Load32(base, unit_at) == 0) {
        m = load(kModelPath, mesh_file, 0x30);
        a = load(kAnimPath, anim_file, 0x38);
      } else if (const uint32_t holder = Load32(base, Load32(base, unit_at) + unit_field); S32(holder) != 0) {
        m = uint32_t(CallVirtual(ctx, base, Load32(base, holder + 0x1C), 0x48));
        a = Load32(base, Load32(base, Load32(base, unit_at) + unit_field) + 0x18);
      }
      if (const uint32_t block = uint32_t(G(82123350, Load32(base, CD_Manager(ctx, base) + 8), a, m))) {
        G(82122FD8, block);
        CallG(ctx, base, attach, attach_fn, Load32(base, model_at) + 0x50, block);
      }
    };
    attachment(0x4C, 0x50, 0xB8, 0x82120C80, sub_82120C80);
    attachment(0x44, 0x48, 0xB4, 0x82120C58, sub_82120C58);
    ctx.r3.u64 = Load32(base, model_at) + 0x50;
    ctx.r4.u64 = 1;
    ctx.f1.f64 = LoadF32(base, 0x82000CDC);  // 0.0
    CallSet(ctx, base, 0x821218A8, sub_821218A8, kR3 | kR4, kF1);
  }
  if (Load32(base, unit_at) != 0) {
    G(821212D8, Load32(base, unit_at) + 0x70);
    if (paused != 0) CallVirtual(ctx, base, Load32(base, paused + 8), 0x10, paused_state);
  }
  const uint32_t r = Load32(base, kResources);
  if (Load32(base, r + 0x228) == screen) {
    Store32(base, r + 0x228, 0);
    Store32(base, r + 0x224, 0);
  }
}

// WSCharDetail_StepModelSpin(screen, f1 dt): turns the model (+19008, degrees) back to face the
// front at 500 degrees a second: from (0, 180] it turns down, from (180, 360) up, from [-180, 0)
// up, from (-360, -180) down; it snaps to 0 once past the end (past 360 or -360 for the long
// ways, as the original does), and anything else (0, out of range, NaN) becomes 0.
void W_WSCharDetail_StepModelSpin(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x19008, 4});
}
void Native_WSCharDetail_StepModelSpin(PPCContext& ctx, u8* base) {
  const uint32_t at = ctx.r3.u32 + 0x19008;
  const double a = LoadF32(base, at), dt = ctx.f1.f64;
  // fmadds / fnmsubs, rounded to float
  const auto up = [&] { return double(float(std::fma(dt, 500.0, a))); };
  const auto down = [&] { return double(float(-std::fma(dt, 500.0, -a))); };
  double v;
  bool snap;
  if ((a > 0.0 && a < 180.0) || a == 180.0) {
    v = down();
    snap = v < 0.0;
  } else if (a > 180.0 && a < 360.0) {
    v = up();
    snap = v > 360.0;
  } else if ((a < 0.0 && a > -180.0) || a == -180.0) {
    v = up();
    snap = v > 0.0;
  } else if (a < -180.0 && a > -360.0) {
    v = down();
    snap = v < -360.0;
  } else {
    return StoreF32(base, at, 0.0f);
  }
  StoreF32(base, at, float(v));
  if (snap) StoreF32(base, at, 0.0f);
}

// WSCharDetail_CountSkills(screen): for the character's three skill slots, keeps each owned
// skill's id (+1904C) and name text (+1910C), sets up the skill list (+20) with one row more than
// the skills, and asks for a redraw (+18F50).
void W_WSCharDetail_CountSkills(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18F50, 4});
  w.push_back({c.r3.u32 + 0x1904C, 0xC});
  w.push_back({c.r3.u32 + 0x1910C, 0xC});
}
void Native_WSCharDetail_CountSkills(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t game = CD_Game(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x18EA4)));
  uint32_t count = 0;
  for (uint32_t i = 0; i < 3; ++i) {
    const uint32_t skill = uint32_t(G(820D16F8, status, i));
    if (skill == 0) continue;
    const uint32_t id = Load32(base, Load32(base, skill));
    Store32(base, screen + 0x1904C + 4 * i, id);
    Store32(base, screen + 0x1910C + 4 * i, uint32_t(G(820C9550, game, id)));
    ++count;
  }
  G(8212F320, screen + 0x20, count + 1, 0);
  Store32(base, screen + 0x18F50, 1);
}

// WSCharDetail_ComputeEquipLoad(screen): adds up the weight (+4, signed byte) of the ten pieces of
// equipment (the CharStatus's +10..+34) into the load (+18E54); the capacity (+18E50) grows to it
// unless the character's class (+1 of the CharStatus, low 7 bits) is 12. Keeps both (+18EC0 the
// load, +18EDC the capacity) and their ratio as a float (+18F68).
void W_WSCharDetail_ComputeEquipLoad(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18E50, 8});
  w.push_back({c.r3.u32 + 0x18EC0, 4});
  w.push_back({c.r3.u32 + 0x18EDC, 4});
  w.push_back({c.r3.u32 + 0x18F68, 4});
}
void Native_WSCharDetail_ComputeEquipLoad(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t load = screen + 0x18E54, capacity = screen + 0x18E50;
  Frame frame(ctx, base, 0x90);
  Store32(base, load, 0);
  const uint32_t game = CD_Game(ctx, base);
  const uint32_t status = uint32_t(G(820C9028, game, Load32(base, screen + 0x18EA4)));
  for (uint32_t i = 0; i < 10; ++i) {
    if (Load32(base, Load32(base, status) + 0x10 + 4 * i) == 0) continue;
    const uint32_t equip = uint32_t(G(820C9C60, game, Load32(base, Load32(base, status) + 0x10 + 4 * i)));
    Store32(base, load, uint32_t(int32_t(int8_t(Load8(base, equip + 4))) + S32(Load32(base, load))));
  }
  if ((Load8(base, Load32(base, status) + 1) & 0x7F) != 12) {
    if (S32(Load32(base, load)) > S32(Load32(base, capacity))) Store32(base, capacity, Load32(base, load));
  }
  const uint32_t cap = Load32(base, capacity), sum = Load32(base, load);
  Store32(base, screen + 0x18EC0, sum);
  Store32(base, screen + 0x18EDC, cap);
  StoreF32(base, screen + 0x18F68, float(double(float(S32(sum))) / double(float(S32(cap)))));
}

// WSCharDetail_DrawButtonHelp(screen): the help bar for the page (+58): four (button, text) pairs,
// buttons 1, 4, 6 and 7. The status page (1) shows +19384, then +1938C or +19388 (whether +19048
// is set), +19398, +1939C; pages 2, 3, 6 and 8 show +19384, +19390, +19398, +1939C; pages 4, 5, 7
// and 9 an empty text (82001F30), +19394, +19398, +1939C. Other pages draw nothing.
void Native_WSCharDetail_DrawButtonHelp(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t page = Load32(base, screen + 0x58) - 1;
  if (page > 8) return;
  const uint32_t pairs = frame.At(0x50);
  uint32_t first, second;
  switch (page) {
    case 0:
      first = Load32(base, screen + 0x19384);
      second = Load32(base, screen + (Load32(base, screen + 0x19048) != 0 ? 0x1938C : 0x19388));
      break;
    case 1:
    case 2:
    case 5:
    case 7:
      first = Load32(base, screen + 0x19384);
      second = Load32(base, screen + 0x19390);
      break;
    default:
      first = 0x82001F30;
      second = Load32(base, screen + 0x19394);
      break;
  }
  const uint32_t words[8] = {1, first, 4, second, 6, Load32(base, screen + 0x19398), 7, Load32(base, screen + 0x1939C)};
  for (uint32_t i = 0; i < 8; ++i) Store32(base, pairs + 4 * i, words[i]);
  G(820DE2B0, Load32(base, kCDHelpBar), pairs, 4);
}

// WSCharDetail_Refresh(screen): clears the computed stats (+18E50.., the equipment load, the
// per-attribute values; the skill ids at +1904C too, except on page 3), formats the status texts
// again for the character (+18EA4), asks for a redraw (+18F50) and clears +19048.
void W_WSCharDetail_Refresh(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + 0x18E50, 0x60});
  w.push_back({c.r3.u32 + 0x18F50, 4});
  w.push_back({c.r3.u32 + 0x19048, 0x10});
}
void Native_WSCharDetail_Refresh(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t at : {0x18EACu, 0x18EA8u, 0x18E50u, 0x18EA0u, 0x18E58u, 0x18E5Cu}) Store32(base, screen + at, 0);
  for (uint32_t i = 0; i < 2; ++i) {
    Store32(base, screen + 0x18E68 + 4 * i, 0);
    Store32(base, screen + 0x18E60 + 4 * i, 0);
  }
  for (uint32_t i = 0; i < 3; ++i) {
    const uint32_t at = screen + 0x18E70 + 4 * i;
    Store32(base, at + 0xC, 0);
    Store32(base, at, 0);
    Store32(base, at + 0x24, 0);
    Store32(base, at + 0x18, 0);
    if (Load32(base, screen + 0x58) != 3) Store32(base, at + 0x1DC, 0);
  }
  G(8216DBC8, screen, Load32(base, screen + 0x18EA4));
  Store32(base, screen + 0x18F50, 1);
  Store32(base, screen + 0x19048, 0);
}

// WSCharDetail_Draw(screen): draws the page (+58): 1 the status page (no help bar), 2 the spec
// page (part 1), 3 the weapon panel (part 1), 5-7 the spec page (part 0), 4, 8, 9 the weapon panel
// (part 0) and the equipment page (part 1); then the help bar. Every page but 1 also draws the
// scene at +19090 (the page read again after drawing).
void Native_WSCharDetail_Draw(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t page = Load32(base, screen + 0x58) - 1;
  if (page <= 8) {
    switch (page) {
      case 0:
        G(8216EBA8, screen);
        break;
      case 1:
        G(821698D8, screen, 1);
        break;
      case 2:
        G(8216C9E0, screen, 1);
        break;
      case 4:
      case 5:
      case 6:
        G(821698D8, screen, 0);
        break;
      default:
        G(8216C9E0, screen, 0);
        G(8216B638, screen, 1);
        break;
    }
    if (page != 0) G(8216D958, screen);
  }
  if (Load32(base, screen + 0x58) != 1) G(820EB138, Load32(base, screen + 0x19090));
}

// WSCharDetail_FreeModelResources(screen): if the model (+18F70) has its mesh (+90), gives back the
// two animations (+94, +98) and then the mesh: each detached from the model (+50), its two
// resources (+18 with the resource manager's slot 3C, skipped when the screen shows a battle unit
// (+18F74); +1C with slot 34) released and its block freed in the game's pool (GlobalManager +8).
// The mesh is unset from the model with ActorRef_Set.
void W_WSCharDetail_FreeModelResources(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32 + 0x18F70, 8});
  // The calls clear the model's mesh and animations and the freed blocks' resources.
  if (const uint32_t model = Load32(base, c.r3.u32 + 0x18F70); model != 0) {
    w.push_back({model + 0x90, 0xC});
    for (uint32_t field : {0x90u, 0x94u, 0x98u})
      if (const uint32_t block = Load32(base, model + field); block != 0) w.push_back({block + 0x18, 8});
  }
}
void Native_WSCharDetail_FreeModelResources(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const uint32_t model_at = screen + 0x18F70;
  Frame frame(ctx, base, 0xD0);
  const uint32_t model = Load32(base, model_at);
  const uint32_t mesh = Load32(base, model + 0x90);
  if (mesh == 0) return;
  // (without an animation the original reads its two resources from an unset stack word; they
  // are only used when it is there)
  const uint32_t anim1 = Load32(base, model + 0x94), anim2 = Load32(base, model + 0x98);
  const uint32_t anim1_a = anim1 ? Load32(base, anim1 + 0x1C) : 0, anim1_b = anim1 ? Load32(base, anim1 + 0x18) : 0;
  const uint32_t anim2_a = anim2 ? Load32(base, anim2 + 0x1C) : 0, anim2_b = anim2 ? Load32(base, anim2 + 0x18) : 0;
  const uint32_t mesh_a = Load32(base, mesh + 0x1C), mesh_b = Load32(base, mesh + 0x18);
  G(82120E50, model + 0x50);
  const auto release = [&](uint32_t block, uint32_t b, uint32_t a) {
    if (Load32(base, screen + 0x18F74) == 0) CallVirtual(ctx, base, Load32(base, kResources), 0x3C, b);
    CallVirtual(ctx, base, Load32(base, kResources), 0x34, a);
    G(821233B0, Load32(base, CD_Manager(ctx, base) + 8), block);
  };
  if (anim1 != 0) {
    G(82120C58, Load32(base, model_at) + 0x50, 0);
    release(anim1, anim1_b, anim1_a);
  }
  if (anim2 != 0) {
    G(82120C80, Load32(base, model_at) + 0x50, 0);
    release(anim2, anim2_b, anim2_a);
  }
  G(820D7508, Load32(base, model_at), 0);
  release(mesh, mesh_b, mesh_a);
}

// ================================================================================================
// The game-clear stage
// ================================================================================================

// GameClearStage_Init(stage): gives the icon manager (GlobalManager +114) the 41 characters whose
// icons the ending needs and loads them, clears the game's progress word (+37A4), starts the
// game-clear flow, loads the menu cues and the sound effects.
void W_GameClearStage_Init(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kCDGlobalManager + 0xC0) + 0x37A4, 4});
}
void Native_GameClearStage_Init(PPCContext& ctx, u8* base) {
  static constexpr uint32_t kIds[41] = {
      0x01, 0x05, 0x06, 0x0F, 0x10, 0x29, 0x2A, 0x2B, 0x3C, 0x3D, 0x3F, 0x4A, 0x4B, 0x71,
      0x98, 0xE7, 0xE8, 0xE9, 0xEA, 0xEB, 0xEC, 0xED, 0xEF, 0xF0, 0xF1, 0xF2, 0xF3, 0xF4,
      0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA, 0xFB, 0xFD, 0xFE, 0xFF, 0x100, 0x101, 0x102};
  Frame frame(ctx, base, 0x100);
  const uint32_t ids = frame.At(0x50);
  for (uint32_t i = 0; i < 41; ++i) Store32(base, ids + 4 * i, kIds[i]);
  G(820DCC40, Load32(base, CD_Manager(ctx, base) + 0x114), ids, 41);
  G(820DD098, Load32(base, CD_Manager(ctx, base) + 0x114));
  Store32(base, CD_Game(ctx, base) + 0x37A4, 0);
  G(821733B8, Load32(base, kCDGameClearFlow));
  CallSet(ctx, base, 0x82173D78, sub_82173D78, 0, 0);  // (r3 left as the flow's result: unused)
  G(8217D098, Load32(base, kAudio));
}
