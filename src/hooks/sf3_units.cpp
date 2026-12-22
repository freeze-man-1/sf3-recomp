// sf3 - battle characters, native (retail build).
//
// A unit is a character in a battle, 0x310 bytes (the battle allocates them in one array):
//   +0 character id   +4 HP   +30 flags (0 while the unit is on the map and active)   +44 side
//   +4C tile x, y (signed bytes)   +70 its motion player   +74 motion state   +78 action state
//   +190 gauge (0 to 14)   +194 SP   +198 ...   +19E a flag that swaps its attack and hit sounds
//   +19F, +1A4 the last three things that happened to it   +1B0 128 condition bits
//   +1C0 eight timed attribute changes ("buffs") of 16 bytes:
//        +0 age (the newest is the largest)  +4 turn it started  +6 turns it lasts  +8 kind
//        +A the change to each of the six attributes
//   +240 ailment immunity bits   +248 resistances   +260 attributes   +278 max HP   +27C max SP
//   +280 attack   +284 magic attack   +288 the one its normal attack uses   +28C, +290 share of
//   physical and magic damage taken   +294 accuracy   +298 evasion   +29C a flag that keeps it from
//   being targeted   +29D invulnerable (events)   +2A0 status   +2A4 ailment (1 to 5)
//   +2A8 turns of the ailment left   +2B0 hits taken in a row   +2B4 strain
// The status, record and attribute layouts are in sf3_rules.cpp.
//
// The battle's objects (825E1FC4) +C is the battle; its +8E0 holds the turn (+92, signed 16 bits)
// and the morale (+94, 0 to 150 from side 1's view).
//
// SF3_NATIVE_UNITS=off runs the recompiled originals. =check runs the originals, and
//   - in the first battle, once a few units have been seen, runs every function on copies of them
//     with random contents (SF3_UNITS_TEST_SEED),
//   - for every call the game makes, runs the native version too and compares.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <limits>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

#define SF3_UNIT(name, symbol, result, output, args)            \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/units_sites.h"
#undef SF3_UNIT

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_8210B6D8)  // the tables say the boss rule is on
SF3_GUEST(sub_82114DD8)  // a side's morale level: 0, 1 or 2
SF3_GUEST(sub_820D1A40)  // CharStatus_CharId
SF3_GUEST(sub_820D1A50)  // CharStatus_IsLarge
SF3_GUEST(sub_820D1AA0)  // CharStatus_Class
SF3_GUEST(sub_820D1AB0)  // CharStatus_Element
SF3_GUEST(sub_820D1AC0)  // CharStatus_BaseMove
SF3_GUEST(sub_820D1AD0)  // CharStatus_Jump
SF3_GUEST(sub_820D1AE0)  // CharStatus_DropItem1
SF3_GUEST(sub_820D1AF0)  // CharStatus_DropItem2
SF3_GUEST(sub_820D1B00)  // CharStatus_DropChance1
SF3_GUEST(sub_820D1B10)  // CharStatus_DropChance2
SF3_GUEST(sub_820D1B20)  // CharStatus_IsMelee
SF3_GUEST(sub_820D1B30)  // CharStatus_SeesHidden
SF3_GUEST(sub_820D1B40)  // CharStatus_AttackKind
SF3_GUEST(sub_820D1B50)  // CharStatus_AttackRange
SF3_GUEST(sub_820D1B60)  // CharStatus_Ex1Range
SF3_GUEST(sub_820D1B70)  // CharStatus_Ex2Range
SF3_GUEST(sub_820D1B80)  // CharStatus_Lv3Type
SF3_GUEST(sub_820D1B90)  // CharStatus_Ex1Type
SF3_GUEST(sub_820D1BA0)  // CharStatus_Ex2Type
SF3_GUEST(sub_820D1BB0)  // CharStatus_IsEffectTypeP
SF3_GUEST(sub_820D1C00)  // CharStatus_SpecialEffect
SF3_GUEST(sub_820D1C48)  // CharStatus_HitEffect
SF3_GUEST(sub_820D1CD8)  // CharStatus_Bone4
SF3_GUEST(sub_820D1CE8)  // CharStatus_AttackSound
SF3_GUEST(sub_820D1D48)  // CharStatus_HitSound
SF3_GUEST(sub_820D1DC0)  // CharStatus_AttackVoice
SF3_GUEST(sub_820D1E40)  // CharStatus_SpecialVoice
SF3_GUEST(sub_820D1E80)  // CharStatus_StepSound
SF3_GUEST(sub_820D1E90)  // CharStatus_LandingSound
SF3_GUEST(sub_820D1EA0)  // CharStatus_WinVoice
SF3_GUEST(sub_820D1EB0)  // CharStatus_AvoidVoice
SF3_GUEST(sub_820D1EC0)  // CharStatus_MapIcon
SF3_GUEST(sub_820D1ED0)  // CharStatus_WeaponCurve
SF3_GUEST(sub_820D1F00)  // CharStatus_EquipMove
SF3_GUEST(sub_820D1FD8)  // CharStatus_Resistance
SF3_GUEST(sub_820D20B0)  // CharStatus_OwnAttribute
SF3_GUEST(sub_820D20D8)  // CharStatus_Attribute
SF3_GUEST(sub_820D21F8)  // CharStatus_EquipAttack
SF3_GUEST(sub_820D2258)  // CharStatus_EquipMagicAttack
SF3_GUEST(sub_820D22B8)  // CharStatus_EquipDefense
SF3_GUEST(sub_820D2318)  // CharStatus_EquipMagicDefense
SF3_GUEST(sub_820D2AA0)  // CharStatus_MaxHp
SF3_GUEST(sub_820D2B10)  // CharStatus_MaxSp
SF3_GUEST(sub_820D18E0)  // CharStatus_AddExp
SF3_GUEST(sub_820D1410)  // CharStatus_LevelsGained
SF3_GUEST(sub_820D2378)  // CharStatus_TakeLevelUps
SF3_GUEST(sub_820D1490)  // CharStatus_BuildAbilities
SF3_GUEST(sub_820D1668)  // CharStatus_Ability
SF3_GUEST(sub_820D1698)  // CharStatus_ActiveAbility
SF3_GUEST(sub_820D27D0)  // CharStatus_BuildSkills
SF3_GUEST(sub_820D16C8)  // CharStatus_Skill
SF3_GUEST(sub_820D16F8)  // CharStatus_OwnSkill
SF3_GUEST(sub_820D1728)  // CharStatus_EquipSkill
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
int32_t LoadS16(const u8* base, uint32_t a) { return int16_t(Load16(base, a)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
void RetS(PPCContext& ctx, int32_t v) { ctx.r3.s64 = v; }
void RetF(PPCContext& ctx, float v) { ctx.f1.f64 = v; }
float F(int64_t v) { return float(double(v)); }  // fcfid then frsp
float MulAdd(float a, float b, float c) { return float(std::fma(double(a), double(b), double(c))); }
int32_t ToInt(double v) {
  if (std::isnan(v)) return std::numeric_limits<int32_t>::min();
  return int32_t(std::clamp(v, -2147483648.0, 2147483647.0));
}

constexpr uint32_t kBattle = 0x825E1FC4;  // the battle's objects, 0 outside a battle

constexpr uint32_t kId = 0, kHp = 4, kActive = 0x30, kSide = 0x44, kTileX = 0x4C, kTileY = 0x4D,
                   kMotionState = 0x74, kAction = 0x78, kGauge = 0x190, kSp = 0x194, kSoundSwap = 0x19E,
                   kRecentNext = 0x19F, kRecent = 0x1A4, kConditions = 0x1B0, kBuffs = 0x1C0, kImmunity = 0x240,
                   kResistance = 0x248, kAttributes = 0x260, kStamina = 0x264, kWisdom = 0x268, kWill = 0x26C,
                   kSpeed = 0x270, kLuck = 0x274, kMaxHp = 0x278, kMaxSp = 0x27C, kAttack = 0x280,
                   kMagicAttack = 0x284, kMainAttack = 0x288, kDamageTaken = 0x28C, kMagicDamageTaken = 0x290,
                   kAccuracy = 0x294, kEvasion = 0x298, kUntargetable = 0x29C, kInvulnerable = 0x29D,
                   kStatus = 0x2A0, kAilment = 0x2A4, kAilmentTurns = 0x2A8, kStrain = 0x2B4;
constexpr uint32_t kUnitSize = 0x310, kObjectSize = 0x130;
constexpr int32_t kMaxGauge = 14;

uint32_t StatusOf(const u8* base, uint32_t unit) { return Load32(base, unit + kStatus); }
uint32_t RecordOf(const u8* base, uint32_t unit) { return Load32(base, StatusOf(base, unit)); }
uint32_t BattleObject(const u8* base) { return Load32(base, Load32(base, kBattle) + 0xC); }
uint32_t BattleInfo(const u8* base) { return Load32(base, BattleObject(base) + 0x8E0); }
int32_t Turn(const u8* base) { return LoadS16(base, BattleInfo(base) + 0x92); }
int32_t Morale(const u8* base) { return LoadS16(base, BattleInfo(base) + 0x94); }

// Calls a CharStatus function on the unit's status, with the other arguments as they are.
uint64_t OnStatus(GuestFn fn, PPCContext& ctx, u8* base, uint32_t unit) {
  ctx.r3.u64 = StatusOf(base, unit);
  fn(ctx, base);
  return ctx.r3.u64;
}
int32_t StatusInt(GuestFn fn, PPCContext& ctx, u8* base, uint32_t unit, int64_t r4 = 0) {
  ctx.r4.s64 = r4;
  return S32(OnStatus(fn, ctx, base, unit));
}

// ------------------------------------------------------------------------------------------------
// Sides and tiles
// ------------------------------------------------------------------------------------------------

bool OnPlayerSide(int32_t side) { return side == 1 || side == 3; }

void Native_BattleUnit_OnTileList(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, tiles = ctx.r5.u32;
  const int32_t n = ctx.r4.s32;
  for (int32_t i = 0; i < n; ++i) {
    if (LoadS8(base, unit + kTileX) == LoadS8(base, tiles + 2 * i) &&
        Load8(base, unit + kTileY) == Load8(base, tiles + 2 * i + 1))
      return Ret(ctx, 1);
  }
  Ret(ctx, 0);
}
void Native_BattleUnit_IsAlly(PPCContext& ctx, u8* base) {
  const int32_t a = LoadS32(base, ctx.r3.u32 + kSide), b = LoadS32(base, ctx.r4.u32 + kSide);
  Ret(ctx, OnPlayerSide(a) ? OnPlayerSide(b) : a == b);
}
void Native_BattleUnit_IsEnemy(PPCContext& ctx, u8* base) {
  const int32_t a = LoadS32(base, ctx.r3.u32 + kSide), b = LoadS32(base, ctx.r4.u32 + kSide);
  if (OnPlayerSide(a)) return Ret(ctx, b == 2 || b == 4);
  Ret(ctx, b != 0 && a != b);
}

// ------------------------------------------------------------------------------------------------
// Unit lists: +0 type (82003AFC), +4 4, +8 count, +C the first entry, +1C 64 entries
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kListEntries = 0x1C, kListMax = 0x40;

void Native_UnitList_Key(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, Load32(base, ctx.r4.u32))); }
void Native_UnitList_Add(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const int32_t n = LoadS32(base, list + 8);
  if (n >= int32_t(kListMax)) return Ret(ctx, 0);
  Store32(base, list + kListEntries + uint32_t(n) * 4, ctx.r4.u32);
  Store32(base, list + 8, uint32_t(n + 1));
  Ret(ctx, 1);
}
void Native_UnitList_ActiveAt(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const uint32_t end = list + kListEntries + Load32(base, list + 8) * 4;
  for (uint32_t p = list + kListEntries; p != end; p += 4) {
    const uint32_t unit = Load32(base, p);
    if (LoadS8(base, unit + kTileX) == ctx.r4.s32 && LoadS8(base, unit + kTileY) == ctx.r5.s32 &&
        Load32(base, unit + kActive) == 0)
      return Ret(ctx, unit);
  }
  Ret(ctx, 0);
}
void Native_UnitList_Init(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Store32(base, list + 0xC, list + kListEntries);
  Store32(base, list, 0x82003AFC);
  Store32(base, list + 4, 4);
}

// ------------------------------------------------------------------------------------------------
// Buffs
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kBuffSize = 0x10, kBuffCount = 8, kBuffStart = 4, kBuffTurns = 6, kBuffKind = 8, kBuffChange = 0xA;
uint32_t Buff(uint32_t unit, uint32_t i) { return unit + kBuffs + i * kBuffSize; }

// A free slot, or the oldest one; *age gets the age for the new buff.
int32_t BuffSlot(u8* base, uint32_t unit, uint32_t age_out) {
  int32_t free = -1, oldest = -1;
  uint32_t newest_age = 0, oldest_age = 0xFFFFFFFF;
  for (uint32_t i = 0; i < kBuffCount; ++i) {
    const uint32_t age = Load32(base, Buff(unit, i));
    if (age == 0) {
      if (free < 0) free = int32_t(i);
      continue;
    }
    if (newest_age < age) newest_age = age;
    if (oldest_age > age) oldest_age = age, oldest = int32_t(i);
  }
  if (free < 0 && oldest >= 0) free = oldest;
  Store32(base, age_out, newest_age + 1);
  return free;
}
void Native_BattleUnit_BuffSlot(PPCContext& ctx, u8* base) { RetS(ctx, BuffSlot(base, ctx.r3.u32, ctx.r4.u32)); }

void UpdateStats(PPCContext& ctx, u8* base, uint32_t unit);

// Starts a buff in a slot and returns the slot, or -1.
int32_t StartBuff(PPCContext& ctx, u8* base, uint32_t unit, uint32_t kind, uint32_t turns) {
  Frame frame(ctx, base, 0x60);
  const uint32_t age = frame.At(0x50);
  Store32(base, age, 0);
  const int32_t slot = BuffSlot(base, unit, age);
  if (slot < 0) return slot;
  const uint32_t b = Buff(unit, uint32_t(slot));
  Store32(base, b, Load32(base, age));
  Store16(base, b + kBuffKind, uint16_t(kind));
  Store16(base, b + kBuffTurns, uint16_t(turns));
  Store16(base, b + kBuffStart, Load16(base, BattleInfo(base) + 0x92));
  return slot;
}
// (unit, kind, turns, six changes: the sixth one on the stack)
void Native_BattleUnit_AddBuff(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const uint8_t changes[6] = {ctx.r6.u8, ctx.r7.u8, ctx.r8.u8, ctx.r9.u8, ctx.r10.u8, Load8(base, ctx.r1.u32 + 0x57)};
  const int32_t slot = StartBuff(ctx, base, unit, ctx.r4.u32, ctx.r5.u32);
  if (slot < 0) return;
  for (uint32_t i = 0; i < 6; ++i) Store8(base, Buff(unit, uint32_t(slot)) + kBuffChange + i, changes[i]);
  UpdateStats(ctx, base, unit);
}
// (unit, kind, turns, attribute, change): only that attribute's byte is written.
void Native_BattleUnit_AddAttributeBuff(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, attribute = ctx.r6.u32;
  const uint8_t change = ctx.r7.u8;
  if (int8_t(change) == 0 || ctx.r5.s32 <= 0) return;
  const int32_t slot = StartBuff(ctx, base, unit, ctx.r4.u32, ctx.r5.u32);
  if (slot < 0) return;
  Store8(base, Buff(unit, uint32_t(slot)) + kBuffChange + attribute, change);
  UpdateStats(ctx, base, unit);
}
int32_t BuffBonus(const u8* base, uint32_t unit, uint32_t i, bool only_running) {
  const int32_t turn = only_running ? Turn(base) : 0;
  int32_t bonus = 0;
  for (uint32_t k = 0; k < kBuffCount; ++k) {
    const uint32_t b = Buff(unit, k);
    if (only_running && LoadS16(base, b + kBuffStart) + LoadS16(base, b + kBuffTurns) <= turn) continue;
    bonus = std::max(bonus, LoadS8(base, b + kBuffChange + i));
  }
  return bonus;
}
int32_t BuffedAttribute(PPCContext& ctx, u8* base, uint32_t unit, uint32_t i, bool only_running) {
  const int32_t bonus = BuffBonus(base, unit, i, only_running);
  return std::clamp(StatusInt(sub_820D20D8, ctx, base, unit, int32_t(i)) + bonus, 1, 99);
}
void Native_BattleUnit_ActiveAttribute(PPCContext& ctx, u8* base) {
  RetS(ctx, BuffedAttribute(ctx, base, ctx.r3.u32, ctx.r4.u32, true));
}
void Native_BattleUnit_Attribute(PPCContext& ctx, u8* base) {
  RetS(ctx, BuffedAttribute(ctx, base, ctx.r3.u32, ctx.r4.u32, false));
}
void Native_BattleUnit_BuffBonus(PPCContext& ctx, u8* base) {
  RetS(ctx, BuffBonus(base, ctx.r3.u32, ctx.r4.u32, false));
}
// Clears the buffs that have run out: those of kind 0, or with r4 those of the other kinds.
void Native_BattleUnit_ExpireBuffs(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const bool kinds = ctx.r4.s32 != 0;
  const int32_t turn = Turn(base);
  for (uint32_t k = 0; k < kBuffCount; ++k) {
    const uint32_t b = Buff(unit, k);
    if ((Load16(base, b + kBuffKind) != 0) != kinds || Load32(base, b) == 0) continue;
    if (turn < LoadS16(base, b + kBuffStart) + LoadS16(base, b + kBuffTurns)) continue;
    for (uint32_t i = 0; i < kBuffSize; i += 4) Store32(base, b + i, 0);
  }
}

// ------------------------------------------------------------------------------------------------
// HP, SP and the gauge
// ------------------------------------------------------------------------------------------------

void AddClamped(u8* base, uint32_t at, int32_t change, int32_t max) {
  const int32_t v = LoadS32(base, at) + change;
  Store32(base, at, uint32_t(v > max ? max : v < 0 ? 0 : v));
}
void Native_BattleUnit_AddGauge(PPCContext& ctx, u8* base) { AddClamped(base, ctx.r3.u32 + kGauge, ctx.r4.s32, kMaxGauge); }
void Native_BattleUnit_AddSp(PPCContext& ctx, u8* base) {
  AddClamped(base, ctx.r3.u32 + kSp, ctx.r4.s32, LoadS32(base, ctx.r3.u32 + kMaxSp));
}
void Native_BattleUnit_SetGauge(PPCContext& ctx, u8* base) { Store32(base, ctx.r3.u32 + kGauge, ctx.r4.u32); }
void Native_BattleUnit_ChangeGauge(PPCContext& ctx, u8* base) { Native_BattleUnit_AddGauge(ctx, base); }
void Native_BattleUnit_SetSp(PPCContext& ctx, u8* base) { Store32(base, ctx.r3.u32 + kSp, ctx.r4.u32); }
void Native_BattleUnit_ChangeSp(PPCContext& ctx, u8* base) { Native_BattleUnit_AddSp(ctx, base); }
// An invulnerable unit that is down gets no HP back.
void Native_BattleUnit_AddHp(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  if (Load8(base, unit + kInvulnerable) != 0 && LoadS32(base, unit + kHp) <= 0) return;
  AddClamped(base, unit + kHp, ctx.r4.s32, LoadS32(base, unit + kMaxHp));
}

// The largest "strain" limit among the unit's passive abilities of type 6 whose condition is on.
int32_t StrainLimit(const u8* base, uint32_t unit) {
  const uint32_t status = StatusOf(base, unit);
  const uint32_t list = Load32(base, status + 0x34), end = list + Load32(base, status + 0xC) * 4;
  int32_t limit = 0;
  for (uint32_t p = list; p != end; p += 4) {
    const uint32_t ability = Load32(base, p);
    const int32_t bit = LoadS8(base, ability + 1);
    if (!(Load32(base, unit + kConditions + uint32_t(bit >> 5) * 4) >> (bit & 31) & 1)) continue;
    if (Load8(base, ability + 4) != 6) continue;
    limit = std::max(limit, LoadS16(base, ability + 6));
  }
  return limit;
}
void Native_BattleUnit_StrainLimit(PPCContext& ctx, u8* base) { RetS(ctx, StrainLimit(base, ctx.r3.u32)); }
// Adds to the strain; 1 while it is within the limit (or the unit is invulnerable).
void Native_BattleUnit_AddStrain(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t strain = LoadS32(base, unit + kStrain) + ctx.r4.s32;
  Store32(base, unit + kStrain, uint32_t(strain));
  Ret(ctx, strain <= StrainLimit(base, unit) || Load8(base, unit + kInvulnerable) != 0);
}

// ------------------------------------------------------------------------------------------------
// Morale and passive abilities (rows: +0 immunity bits, +1 condition bit, +2 when, +3 when, ...)
// ------------------------------------------------------------------------------------------------

int32_t SideMorale(const u8* base, uint32_t unit) {
  const int32_t m = Morale(base);
  return LoadS32(base, unit + kSide) == 2 ? 150 - m : m;
}
void Native_BattleUnit_SideMorale(PPCContext& ctx, u8* base) { RetS(ctx, SideMorale(base, ctx.r3.u32)); }

void SetCondition(u8* base, uint32_t unit, int32_t bit, bool on) {
  const uint32_t at = unit + kConditions + uint32_t(bit >> 5) * 4, mask = 1u << (bit & 31);
  const uint32_t v = Load32(base, at);
  Store32(base, at, on ? v | mask : v & ~mask);
}
bool HasCondition(const u8* base, uint32_t unit, int32_t bit) {
  return Load32(base, unit + kConditions + uint32_t(bit >> 5) * 4) >> (bit & 31) & 1;
}
void ApplyPassive(u8* base, uint32_t unit, uint32_t ability) {
  SetCondition(base, unit, LoadS8(base, ability + 1), true);
  Store8(base, unit + kImmunity, Load8(base, ability) | Load8(base, unit + kImmunity));
}
void ClearAbilityConditions(u8* base, uint32_t unit) {
  for (int32_t bit = 0x22; bit <= 0x61; ++bit) SetCondition(base, unit, bit, false);
}
bool LowHp(const u8* base, uint32_t unit) { return LoadS32(base, unit + kHp) < (LoadS32(base, unit + kMaxHp) >> 2); }

// Turns on the passive abilities whose time has come: always (1), high morale (2), low morale (3),
// below a quarter of the HP (4).
void ApplyPassives(PPCContext& ctx, u8* base, uint32_t unit) {
  const int32_t level = S32(Call(sub_82114DD8, ctx, base, BattleObject(base), Load32(base, unit + kSide)));
  Store8(base, unit + kImmunity, 0);
  ClearAbilityConditions(base, unit);
  const uint32_t status = StatusOf(base, unit);
  const uint32_t list = Load32(base, status + 0x34), end = list + Load32(base, status + 0xC) * 4;
  for (uint32_t p = list; p != end; p += 4) {
    const uint32_t ability = Load32(base, p);
    const int32_t when = LoadS8(base, ability + 3);
    if (when == 1 || (when == 2 && level == 2) || (when == 3 && level == 0) || (when == 4 && LowHp(base, unit)))
      ApplyPassive(base, unit, ability);
  }
}
void Native_BattleUnit_ApplyPassive(PPCContext& ctx, u8* base) { ApplyPassive(base, ctx.r3.u32, ctx.r4.u32); }
void Native_BattleUnit_ClearAbilityConditions(PPCContext& ctx, u8* base) { ClearAbilityConditions(base, ctx.r3.u32); }
void Native_BattleUnit_ApplyPassives(PPCContext& ctx, u8* base) { ApplyPassives(ctx, base, ctx.r3.u32); }
void Native_BattleUnit_FullHp(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  Store32(base, unit + kHp, Load32(base, unit + kMaxHp));
  ApplyPassives(ctx, base, unit);
}

// Whether an ability's condition (row +2) holds now.
void Native_BattleUnit_AbilityActive(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, ability = ctx.r4.u32;
  const uint32_t battle = BattleObject(base);
  const uint32_t info = Load32(base, battle + 0x8E0);
  const auto event_turn = [&] { return LoadS16(base, info + 0x96) < LoadS32(base, battle + 0xA30); };
  const auto side_morale = [&] {
    const int32_t m = LoadS16(base, info + 0x94);
    return LoadS32(base, unit + kSide) == 2 ? 150 - m : m;
  };
  switch (LoadS8(base, ability + 2)) {
    case 1: return Ret(ctx, Load32(base, unit + kAilment) != 0);
    case 2: {
      const uint32_t flags = Load32(base, battle + 0xA40);
      return Ret(ctx, !(flags & 0x20000000) || (flags & 0x04000000));
    }
    case 3: return Ret(ctx, Load8(base, unit + kSoundSwap) == 0);
    case 4: return Ret(ctx, LoadS32(base, unit + kHp) < LoadS32(base, unit + kMaxHp));
    case 5: return Ret(ctx, LoadS32(base, unit + kSp) < LoadS32(base, unit + kMaxSp));
    case 6: return Ret(ctx, LoadS32(base, unit + kGauge) < kMaxGauge);
    case 7: return Ret(ctx, LoadS32(base, unit + kSp) < LoadS32(base, unit + kMaxSp) || event_turn());
    case 8: return Ret(ctx, side_morale() < 150);
    case 9: return Ret(ctx, side_morale() > 0);
    default: {
      const int32_t bit = LoadS8(base, ability + 1);
      if (bit != 20 && bit != 21 && bit != 22) return Ret(ctx, 1);
      return Ret(ctx, event_turn());
    }
  }
}

// ------------------------------------------------------------------------------------------------
// Stats
// ------------------------------------------------------------------------------------------------

int32_t Level(const u8* base, uint32_t unit) { return LoadS8(base, RecordOf(base, unit)); }

float Accuracy(const u8* base, uint32_t unit) {
  const float speed = F(LoadS32(base, unit + kSpeed));
  return float(std::fma(double(LoadS32(base, unit + kLuck)), 0.5, double(speed * 1.5f)));
}
float Evasion(const u8* base, uint32_t unit) { return F(LoadS32(base, unit + kLuck) + LoadS32(base, unit + kSpeed)); }
// 4 x strength + 2 x level + equipment.
float Attack(PPCContext& ctx, u8* base, uint32_t unit) {
  const int32_t level = Level(base, unit);
  const int32_t equip = StatusInt(sub_820D21F8, ctx, base, unit);
  return F((LoadS32(base, unit + kAttributes) * 2 + level) * 2 + equip);
}
// 2 x (stamina + level) + equipment.
int32_t DefenseInt(PPCContext& ctx, u8* base, uint32_t unit, int32_t equip) {
  return (LoadS32(base, unit + kStamina) + Level(base, unit)) * 2 + equip;
}
// 3 x wisdom (or will) + 1.5 x level + equipment.
float MagicStat(const u8* base, uint32_t unit, uint32_t attribute, int32_t equip) {
  const float level = F(Level(base, unit)), a = F(LoadS32(base, unit + attribute));
  return MulAdd(a, 3.0f, level * 1.5f) + F(equip);
}
// Enemies' equipment counts for at least half way to 1.7 x level + 5.
int32_t EnemyEquip(const u8* base, uint32_t unit, int32_t equip) {
  if (LoadS32(base, unit + kSide) != 2) return equip;
  const int32_t floor = ToInt(std::fma(double(Level(base, unit)), 1.7, 5.0));
  if (floor <= equip) return equip;
  return ToInt(std::fma(double(floor - equip), 0.5, double(equip)));
}
float Share(float defense) { return defense / (defense + 200.0f); }
float DefenseShare(PPCContext& ctx, u8* base, uint32_t unit) {
  const int32_t equip = EnemyEquip(base, unit, StatusInt(sub_820D22B8, ctx, base, unit));
  return Share(F(DefenseInt(ctx, base, unit, equip)));
}
float MagicDefenseShare(PPCContext& ctx, u8* base, uint32_t unit) {
  const int32_t equip = EnemyEquip(base, unit, StatusInt(sub_820D2318, ctx, base, unit));
  return Share(MagicStat(base, unit, kWill, equip));
}

void Native_BattleUnit_Accuracy(PPCContext& ctx, u8* base) { RetF(ctx, Accuracy(base, ctx.r3.u32)); }
void Native_BattleUnit_Evasion(PPCContext& ctx, u8* base) { RetF(ctx, Evasion(base, ctx.r3.u32)); }
void Native_BattleUnit_Attack(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  RetF(ctx, Attack(ctx, base, unit));
}
void Native_BattleUnit_MagicAttack(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t equip = StatusInt(sub_820D2258, ctx, base, unit);
  RetF(ctx, MagicStat(base, unit, kWisdom, equip));
}
void Native_BattleUnit_Defense(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t equip = StatusInt(sub_820D22B8, ctx, base, unit);
  RetF(ctx, F(DefenseInt(ctx, base, unit, equip)));
}
void Native_BattleUnit_MagicDefense(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t equip = StatusInt(sub_820D2318, ctx, base, unit);
  RetF(ctx, MagicStat(base, unit, kWill, equip));
}
void Native_BattleUnit_DefenseShare(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  RetF(ctx, DefenseShare(ctx, base, unit));
}
void Native_BattleUnit_MagicDefenseShare(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  RetF(ctx, MagicDefenseShare(ctx, base, unit));
}

void UpdateStats(PPCContext& ctx, u8* base, uint32_t unit) {
  for (uint32_t i = 0; i < 6; ++i) Store32(base, unit + kResistance + i * 4, uint32_t(StatusInt(sub_820D1FD8, ctx, base, unit, i)));
  for (uint32_t i = 0; i < 6; ++i)
    Store32(base, unit + kAttributes + i * 4, uint32_t(BuffedAttribute(ctx, base, unit, i, false)));
  Store32(base, unit + kMaxHp, uint32_t(StatusInt(sub_820D2AA0, ctx, base, unit)));
  Store32(base, unit + kMaxSp, uint32_t(StatusInt(sub_820D2B10, ctx, base, unit)));
  const float attack = Attack(ctx, base, unit);
  StoreF32(base, unit + kAttack, attack);
  const float magic = MagicStat(base, unit, kWisdom, StatusInt(sub_820D2258, ctx, base, unit));
  StoreF32(base, unit + kMagicAttack, magic);
  const bool physical = StatusInt(sub_820D1B40, ctx, base, unit) == 0;
  StoreF32(base, unit + kMainAttack, physical ? attack : magic);
  StoreF32(base, unit + kDamageTaken, 1.0f - DefenseShare(ctx, base, unit));
  StoreF32(base, unit + kMagicDamageTaken, 1.0f - MagicDefenseShare(ctx, base, unit));
  StoreF32(base, unit + kAccuracy, Accuracy(base, unit));
  StoreF32(base, unit + kEvasion, Evasion(base, unit));
}
void Native_BattleUnit_UpdateStats(PPCContext& ctx, u8* base) { UpdateStats(ctx, base, ctx.r3.u32); }

int32_t BaseMove(PPCContext& ctx, u8* base, uint32_t unit) { return int8_t(StatusInt(sub_820D1AC0, ctx, base, unit)); }
// Base + equipment, one more above 25 speed.
int32_t OwnMove(PPCContext& ctx, u8* base, uint32_t unit) {
  const int32_t move = BaseMove(ctx, base, unit) + StatusInt(sub_820D1F00, ctx, base, unit);
  return move + (LoadS32(base, unit + kSpeed) > 25);
}
// Three more with condition bit 2, two fewer with ailment 4.
int32_t Move(PPCContext& ctx, u8* base, uint32_t unit) {
  int32_t move = OwnMove(ctx, base, unit);
  if (Load32(base, unit + kConditions) & 4) move += 3;
  if (LoadS32(base, unit + kAilment) == 4) move -= 2;
  return move;
}
bool IsBoss(PPCContext& ctx, u8* base, uint32_t unit, bool or_91) {
  if (StatusInt(sub_820D1A50, ctx, base, unit) == 0) return false;
  if (S32(Call(sub_8210B6D8, ctx, base, ctx.r3.u64)) != 0) return true;
  if (Level(base, unit) >= 99) return true;
  const int32_t id = int16_t(StatusInt(sub_820D1A40, ctx, base, unit));
  return (or_91 && id == 0x91) || id == 0x106;
}
void Native_BattleUnit_BaseMove(PPCContext& ctx, u8* base) { RetS(ctx, BaseMove(ctx, base, ctx.r3.u32)); }
void Native_BattleUnit_OwnMove(PPCContext& ctx, u8* base) { RetS(ctx, OwnMove(ctx, base, ctx.r3.u32)); }
void Native_BattleUnit_Move(PPCContext& ctx, u8* base) { RetS(ctx, Move(ctx, base, ctx.r3.u32)); }
void Native_BattleUnit_Jump(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t jump = int8_t(StatusInt(sub_820D1AD0, ctx, base, unit));
  RetS(ctx, jump + ((Load32(base, unit + kConditions) & 8) != 0));
}
void Native_BattleUnit_IsUnmovableBoss(PPCContext& ctx, u8* base) { Ret(ctx, IsBoss(ctx, base, ctx.r3.u32, true)); }
void Native_BattleUnit_IsBoss(PPCContext& ctx, u8* base) { Ret(ctx, IsBoss(ctx, base, ctx.r3.u32, false)); }
void Native_BattleUnit_MoveOr99(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  RetS(ctx, IsBoss(ctx, base, unit, true) ? 99 : Move(ctx, base, unit));
}

// ------------------------------------------------------------------------------------------------
// Ailments and conditions
// ------------------------------------------------------------------------------------------------

void Native_BattleUnit_SetAilment(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t ailment = ctx.r4.s32;
  if (LoadS32(base, unit + kAilment) == ailment) return Ret(ctx, 0);
  if (Load8(base, unit + kInvulnerable) != 0 && ailment != 0) return Ret(ctx, 0);
  Store32(base, unit + kAilment, uint32_t(ailment));
  Store8(base, unit + kAilmentTurns, ailment != 0 ? 3 : 0);
  Ret(ctx, 1);
}
// The immunity bit of each ailment.
void Native_BattleUnit_ResistsAilment(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  if (Load8(base, unit + kInvulnerable) != 0) return Ret(ctx, 1);
  constexpr int kBit[6] = {-1, 6, 5, 7, 3, 4};
  const int32_t ailment = ctx.r4.s32;
  if (ailment < 1 || ailment > 5) return Ret(ctx, 0);
  Ret(ctx, Load8(base, unit + kImmunity) >> kBit[ailment] & 1);
}
void Native_BattleUnit_HasCondition(PPCContext& ctx, u8* base) {
  const int32_t bit = ctx.r4.s32;
  Ret(ctx, Load32(base, ctx.r3.u32 + kConditions + uint32_t(bit >> 5) * 4) & (1u << (bit & 31)));
}
void Native_BattleUnit_SetCondition(PPCContext& ctx, u8* base) {
  SetCondition(base, ctx.r3.u32, ctx.r4.s32, ctx.r5.s32 != 0);
}
void Native_BattleUnit_CannotBeTargeted(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  Ret(ctx, (Load32(base, unit + kConditions) & 0x180) != 0 || Load8(base, unit + kUntargetable) != 0);
}
void ClearBits(u8* base, uint32_t at, uint32_t bits) { Store32(base, at, Load32(base, at) & ~bits); }
void Native_BattleUnit_ClearMoveBoosts(PPCContext& ctx, u8* base) { ClearBits(base, ctx.r3.u32 + kConditions, 0xC); }
void Native_BattleUnit_ClearTurnConditions(PPCContext& ctx, u8* base) {
  ClearBits(base, ctx.r3.u32 + kConditions, 0xE0010002);
  ClearBits(base, ctx.r3.u32 + kConditions + 4, 3);
}
void Native_BattleUnit_SetFlag19E(PPCContext& ctx, u8* base) { Store8(base, ctx.r3.u32 + kSoundSwap, ctx.r4.u32 != 0); }
void Native_BattleUnit_SetInvulnerable(PPCContext& ctx, u8* base) {
  Store8(base, ctx.r3.u32 + kInvulnerable, ctx.r4.u32 != 0);
}

// ------------------------------------------------------------------------------------------------
// Motion and action states
// ------------------------------------------------------------------------------------------------

bool In(int32_t v, std::initializer_list<int32_t> set) { return std::find(set.begin(), set.end(), v) != set.end(); }
bool Within(int32_t v, int32_t a, int32_t b) { return v >= a && v <= b; }
int32_t MotionState(const u8* base, uint32_t unit) { return LoadS32(base, unit + kMotionState); }
int32_t ActionState(const u8* base, uint32_t unit) { return LoadS32(base, unit + kAction); }

void Native_BattleUnit_MotionIs2Or3(PPCContext& ctx, u8* base) { Ret(ctx, Within(MotionState(base, ctx.r3.u32), 2, 3)); }
void Native_BattleUnit_ActionGroupA(PPCContext& ctx, u8* base) {
  Ret(ctx, In(ActionState(base, ctx.r3.u32), {0x2F, 0x32, 0x35, 0x38, 0x3B, 0x3F, 0x43, 0x4F, 0x50, 0x53, 0x54, 0x57, 0x58}));
}
void Native_BattleUnit_ActionGroupB(PPCContext& ctx, u8* base) {
  Ret(ctx, In(ActionState(base, ctx.r3.u32), {2, 3, 0x30, 0x33, 0x36, 0x39, 0x3D, 0x41, 0x45, 0x51, 0x55, 0x59}));
}
void Native_BattleUnit_ActionGroupC(PPCContext& ctx, u8* base) {
  const int32_t v = ActionState(base, ctx.r3.u32);
  Ret(ctx, In(v, {2, 3, 0x15, 0x18, 0x1F, 0x21, 0x24, 0x25}) || Within(v, 0x1A, 0x1D));
}
void Native_BattleUnit_IsReadyToGuard(PPCContext& ctx, u8* base) {
  const int32_t v = ActionState(base, ctx.r3.u32);
  Ret(ctx, In(v, {2, 3, 0x15, 0x18}) || Within(v, 0x1A, 0x1D));
}
void Native_BattleUnit_MotionIs16Or19(PPCContext& ctx, u8* base) { Ret(ctx, In(MotionState(base, ctx.r3.u32), {0x16, 0x19})); }
void Native_BattleUnit_IsInAir(PPCContext& ctx, u8* base) { Ret(ctx, In(MotionState(base, ctx.r3.u32), {0x1E, 0x1F, 0x21})); }
void Native_BattleUnit_IsDown(PPCContext& ctx, u8* base) { Ret(ctx, Within(MotionState(base, ctx.r3.u32), 0x23, 0x25)); }
bool Standing(int32_t v) { return In(v, {2, 3, 0x16}) || Within(v, 0x19, 0x1D); }
void Native_BattleUnit_CanBeLaunchedNow(PPCContext& ctx, u8* base) { Ret(ctx, Standing(MotionState(base, ctx.r3.u32))); }
void Native_BattleUnit_CanBeKnockedDownNow(PPCContext& ctx, u8* base) {
  const int32_t v = MotionState(base, ctx.r3.u32);
  Ret(ctx, Standing(v) || v == 0x1F);
}
void Native_BattleUnit_CanBePushedNow(PPCContext& ctx, u8* base) {
  const int32_t v = MotionState(base, ctx.r3.u32);
  Ret(ctx, Standing(v) || In(v, {0x31, 0x34, 0x37, 0x3A, 0x3E, 0x42, 0x46, 0x52, 0x56, 0x5A}));
}

// ------------------------------------------------------------------------------------------------
// The character behind the unit
// ------------------------------------------------------------------------------------------------

void Native_BattleUnit_SetStatus(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, status = ctx.r4.u32;
  Store32(base, unit + kStatus, status);
  Store32(base, unit + kId, Load32(base, Load32(base, status) + 0x38));
}
void Native_BattleUnit_IsCharacterE9(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r3.u32 + kId) == 0xE9); }
void Native_BattleUnit_RecordCharId(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, RecordOf(base, ctx.r3.u32) + 0x38)); }
void Native_BattleUnit_CharId(PPCContext& ctx, u8* base) {
  RetS(ctx, int16_t(OnStatus(sub_820D1A40, ctx, base, ctx.r3.u32)));
}
void Native_BattleUnit_HasNoSpecialStandby(PPCContext& ctx, u8* base) {
  Ret(ctx, LoadS8(base, StatusOf(base, ctx.r3.u32) + 0xB4) == 0);
}
void Native_BattleUnit_Level(PPCContext& ctx, u8* base) { RetS(ctx, Level(base, ctx.r3.u32)); }
void Native_BattleUnit_Exp(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, RecordOf(base, ctx.r3.u32) + 4)); }
void Native_BattleUnit_AttacksPhysically(PPCContext& ctx, u8* base) {
  Ret(ctx, S32(OnStatus(sub_820D1B40, ctx, base, ctx.r3.u32)) == 0);
}
// The tens digit of the weapon id.
void Native_BattleUnit_WeaponDigit(PPCContext& ctx, u8* base) {
  const int32_t tens = LoadS32(base, RecordOf(base, ctx.r3.u32) + 0x10) / 10;
  RetS(ctx, tens - tens / 10 * 10);
}
void Native_BattleUnit_WeaponElement(PPCContext& ctx, u8* base) { RetS(ctx, LoadS8(base, RecordOf(base, ctx.r3.u32) + 3)); }
void Native_BattleUnit_AttackSound(PPCContext& ctx, u8* base) {
  if (Load8(base, ctx.r3.u32 + kSoundSwap) != 0) return Ret(ctx, 0x4C7259);
  OnStatus(sub_820D1CE8, ctx, base, ctx.r3.u32);
}
void Native_BattleUnit_HitSound(PPCContext& ctx, u8* base) {
  if (Load8(base, ctx.r3.u32 + kSoundSwap) != 0) return Ret(ctx, 0x4C725F);
  OnStatus(sub_820D1D48, ctx, base, ctx.r3.u32);
}
// 3: level-3 attack, 4: EX1, 5: EX2, 0x10 and others: two fixed entries.
void Native_BattleUnit_AttackType(PPCContext& ctx, u8* base) {
  switch (ctx.r4.s32) {
    case 3: OnStatus(sub_820D1B80, ctx, base, ctx.r3.u32); return;
    case 4: OnStatus(sub_820D1B90, ctx, base, ctx.r3.u32); return;
    case 5: OnStatus(sub_820D1BA0, ctx, base, ctx.r3.u32); return;
    case 0x10: return Ret(ctx, 0x825E2108);
    default: return Ret(ctx, 0x825E2104);
  }
}
void Native_BattleUnit_RangeOf(PPCContext& ctx, u8* base) {
  const int32_t attack = ctx.r4.s32;
  OnStatus(attack == 4 ? sub_820D1B60 : attack == 5 ? sub_820D1B70 : sub_820D1B50, ctx, base, ctx.r3.u32);
}

#define SF3_PASS(name, fn) \
  void Native_##name(PPCContext& ctx, u8* base) { OnStatus(fn, ctx, base, ctx.r3.u32); }
SF3_PASS(BattleUnit_IsLarge, sub_820D1A50)
SF3_PASS(BattleUnit_Class, sub_820D1AA0)
SF3_PASS(BattleUnit_Element, sub_820D1AB0)
SF3_PASS(BattleUnit_DropItem1, sub_820D1AE0)
SF3_PASS(BattleUnit_DropItem2, sub_820D1AF0)
SF3_PASS(BattleUnit_DropChance1, sub_820D1B00)
SF3_PASS(BattleUnit_DropChance2, sub_820D1B10)
SF3_PASS(BattleUnit_IsMelee, sub_820D1B20)
SF3_PASS(BattleUnit_SeesHidden, sub_820D1B30)
SF3_PASS(BattleUnit_AttackKind, sub_820D1B40)
SF3_PASS(BattleUnit_OwnAttribute, sub_820D20B0)
SF3_PASS(BattleUnit_AddExp, sub_820D18E0)
SF3_PASS(BattleUnit_LevelsGained, sub_820D1410)
SF3_PASS(BattleUnit_TakeLevelUps, sub_820D2378)
SF3_PASS(BattleUnit_BuildAbilities, sub_820D1490)
SF3_PASS(BattleUnit_Ability, sub_820D1668)
SF3_PASS(BattleUnit_ActiveAbility, sub_820D1698)
SF3_PASS(BattleUnit_BuildSkills, sub_820D27D0)
SF3_PASS(BattleUnit_Skill, sub_820D16C8)
SF3_PASS(BattleUnit_OwnSkill, sub_820D16F8)
SF3_PASS(BattleUnit_EquipSkill, sub_820D1728)
SF3_PASS(BattleUnit_Lv3Type, sub_820D1B80)
SF3_PASS(BattleUnit_Ex1Type, sub_820D1B90)
SF3_PASS(BattleUnit_Ex2Type, sub_820D1BA0)
SF3_PASS(BattleUnit_AttackRange, sub_820D1B50)
SF3_PASS(BattleUnit_Ex1Range, sub_820D1B60)
SF3_PASS(BattleUnit_Ex2Range, sub_820D1B70)
SF3_PASS(BattleUnit_IsEffectTypeP, sub_820D1BB0)
SF3_PASS(BattleUnit_SpecialEffect, sub_820D1C00)
SF3_PASS(BattleUnit_HitEffect, sub_820D1C48)
SF3_PASS(BattleUnit_Bone4, sub_820D1CD8)
SF3_PASS(BattleUnit_AttackVoice, sub_820D1DC0)
SF3_PASS(BattleUnit_SpecialVoice, sub_820D1E40)
SF3_PASS(BattleUnit_StepSound, sub_820D1E80)
SF3_PASS(BattleUnit_LandingSound, sub_820D1E90)
SF3_PASS(BattleUnit_WinVoice, sub_820D1EA0)
SF3_PASS(BattleUnit_AvoidVoice, sub_820D1EB0)
SF3_PASS(BattleUnit_MapIcon, sub_820D1EC0)
SF3_PASS(BattleUnit_WeaponCurve, sub_820D1ED0)
#undef SF3_PASS

#define SF3_STATUS_FIELD(name, value) \
  void Native_##name(PPCContext& ctx, u8* base) { const uint32_t s = StatusOf(base, ctx.r3.u32); Ret(ctx, value); }
SF3_STATUS_FIELD(BattleUnit_Abilities, Load32(base, s + 8))
SF3_STATUS_FIELD(BattleUnit_AbilitySlots, s + 0x14)
SF3_STATUS_FIELD(BattleUnit_PassiveCount, Load32(base, s + 0xC))
SF3_STATUS_FIELD(BattleUnit_Passives, Load32(base, s + 0x34))
SF3_STATUS_FIELD(BattleUnit_ActiveCount, Load32(base, s + 0x10))
SF3_STATUS_FIELD(BattleUnit_Actives, Load32(base, s + 0x38))
SF3_STATUS_FIELD(BattleUnit_SpecialStandby, Load32(base, s + 0x3C))
SF3_STATUS_FIELD(BattleUnit_Skills, Load32(base, s + 0x40))
SF3_STATUS_FIELD(BattleUnit_OwnSkills, Load32(base, s + 0x44))
SF3_STATUS_FIELD(BattleUnit_EquipSkills, Load32(base, s + 0x48))
#undef SF3_STATUS_FIELD

// ------------------------------------------------------------------------------------------------
// Recent events, setting up, sorting, arrays, map objects and motions
// ------------------------------------------------------------------------------------------------

void Native_BattleUnit_Recent(PPCContext& ctx, u8* base) {
  Ret(ctx, Load32(base, ctx.r3.u32 + kRecent + uint32_t(ctx.r4.s32) * 4));
}
void Native_BattleUnit_PushRecent(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  const int32_t i = LoadS8(base, unit + kRecentNext);
  Store32(base, unit + kRecent + uint32_t(i) * 4, ctx.r4.u32);
  const int8_t next = int8_t(i + 1);
  Store8(base, unit + kRecentNext, next >= 3 || next < 0 ? 0 : uint8_t(next));
}

void InitObject(u8* base, uint32_t object) {
  Store32(base, object + 0x40, 0);
  StoreF32(base, object + 0x20, 1.0f);
}
void Native_BattleObject_Init(PPCContext& ctx, u8* base) { InitObject(base, ctx.r3.u32); }
void Native_BattleObject_InitAsUnit(PPCContext& ctx, u8* base) {
  InitObject(base, ctx.r3.u32);
  Store32(base, ctx.r3.u32 + 0x40, 1);
}
void Native_BattleUnit_Init(PPCContext& ctx, u8* base) {
  Native_BattleObject_InitAsUnit(ctx, base);
  for (uint32_t at : {0x2B8u, 0x2BCu, 0x2C0u}) StoreF32(base, ctx.r3.u32 + at, 1.0f);
}
void Native_MapObject_Init(PPCContext& ctx, u8* base) {
  InitObject(base, ctx.r3.u32);
  Store32(base, ctx.r3.u32 + 0x40, 2);
  Store32(base, ctx.r3.u32 + 0x44, 4);
}

int32_t Order(uint32_t a, uint32_t b) { return a < b ? -1 : a != b; }
void Native_Sort_ByLow29Bits(PPCContext& ctx, u8* base) {
  RetS(ctx, Order(Load32(base, ctx.r3.u32) & 0x1FFFFFFF, Load32(base, ctx.r4.u32) & 0x1FFFFFFF));
}
void Native_Sort_ByWord(PPCContext& ctx, u8* base) { RetS(ctx, Order(Load32(base, ctx.r3.u32), Load32(base, ctx.r4.u32))); }

// Arrays: +8 count, +C the first element.
uint32_t ActiveAt(const u8* base, uint32_t array, uint32_t size, int32_t x, int32_t y, bool active_only) {
  uint32_t p = Load32(base, array + 0xC);
  const uint32_t end = p + Load32(base, array + 8) * size;
  for (; p != end; p += size) {
    if (LoadS8(base, p + kTileX) != x || LoadS8(base, p + kTileY) != y) continue;
    if (!active_only || Load32(base, p + kActive) == 0) return p;
  }
  return 0;
}
void Native_UnitArray_ActiveAt(PPCContext& ctx, u8* base) {
  Ret(ctx, ActiveAt(base, ctx.r3.u32, kUnitSize, ctx.r4.s32, ctx.r5.s32, true));
}
void Native_MapObjects_At(PPCContext& ctx, u8* base) {
  Ret(ctx, ActiveAt(base, ctx.r3.u32, kObjectSize, ctx.r4.s32, ctx.r5.s32, false));
}
void Native_MapObjects_ActiveAt(PPCContext& ctx, u8* base) {
  Ret(ctx, ActiveAt(base, ctx.r3.u32, kObjectSize, ctx.r4.s32, ctx.r5.s32, true));
}
// Whether every active unit is in the given action state.
void Native_UnitArray_AllInAction(PPCContext& ctx, u8* base) {
  uint32_t p = Load32(base, ctx.r3.u32 + 0xC);
  const uint32_t end = p + Load32(base, ctx.r3.u32 + 8) * kUnitSize;
  for (; p != end; p += kUnitSize)
    if (Load32(base, p + kActive) == 0 && LoadS32(base, p + kAction) != ctx.r4.s32) return Ret(ctx, 0);
  Ret(ctx, 1);
}
void Native_MapObject_SetPending(PPCContext& ctx, u8* base) {
  if (Load32(base, ctx.r3.u32 + 0x11C) != 0) return Ret(ctx, 0);
  Store32(base, ctx.r3.u32 + 0x11C, ctx.r4.u32);
  Ret(ctx, 1);
}
// Stores a request; an idle object with nothing pending gets 2 for 1.
void Native_MapObject_SetRequest(PPCContext& ctx, u8* base) {
  const uint32_t object = ctx.r3.u32;
  const bool idle = LoadS32(base, object + 0x74) == 0 && Load32(base, object + 0x11C) == 0;
  Store32(base, object + 0x80, idle && ctx.r4.s32 == 1 ? 2 : ctx.r4.u32);
}

// The motion player: +0 kind, +4 motion, +C frame, +24 the motion's entry (+8 default value,
// +14 values per frame), +2F, +30 flags.
int32_t FrameValue(const u8* base, uint32_t motion) {
  const uint32_t entry = Load32(base, motion + 0x24), frames = Load32(base, entry + 0x14);
  if (frames == 0) return LoadS8(base, entry + 8);
  return LoadS8(base, frames + Load32(base, motion + 0xC) * 2 + 1);
}
void Native_Motion_FrameValue(PPCContext& ctx, u8* base) { RetS(ctx, FrameValue(base, ctx.r3.u32)); }
void Native_Motion_Kind(PPCContext& ctx, u8* base) {
  const uint32_t kind = Load32(base, ctx.r3.u32 + 4);
  Ret(ctx, kind == 3 && Load8(base, ctx.r3.u32 + 0x2F) == 0 ? 2 : kind);
}
void Native_Motion_SetKind(PPCContext& ctx, u8* base) { Store32(base, ctx.r3.u32, ctx.r4.u32); }
void Native_Motion_Reset(PPCContext& ctx, u8* base) {
  Store32(base, ctx.r3.u32, ctx.r4.u32);
  Store32(base, ctx.r3.u32 + 0x28, 0);
}
// Sets the top flag when leaving motion 0x4E, clears it when entering one of these.
void Native_Motion_UpdateLoopFlag(PPCContext& ctx, u8* base) {
  const uint32_t flags = ctx.r3.u32 + 0x30;
  if (LoadS32(base, ctx.r4.u32) == 0x4E) Store32(base, flags, Load32(base, flags) | 0x80000000);
  if (In(LoadS32(base, ctx.r5.u32), {0x31, 0x34, 0x37, 0x3A, 0x3E, 0x42, 0x46, 0x47, 0x48, 0x49, 0x4A, 0x4B, 0x52, 0x56, 0x5A}))
    Store32(base, flags, Load32(base, flags) & 0x7FFFFFFF);
}
void Native_Motion_FrameIsSet(PPCContext& ctx, u8* base) {
  const uint32_t motion = ctx.r3.u32;
  Ret(ctx, Load32(base, motion + 0x30) == 0 && FrameValue(base, motion) != 0);
}

// ================================================================================================
// Check (SF3_NATIVE_UNITS=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Result { Int, Float, Void };
// The memory a function writes: the unit at r3, the status and record of the unit at r3, a list,
// the head of an object, a map object, a motion player, or a word at r4.
enum class Output { None, Unit, Status, List, ListHead, Head, Object, Motion, WordR4 };
enum class Args {
  Unit, Pair, Tiles, Key, ListAdd, ListAt, ListInit, Slot, Buff, BuffOne, Attr, Flag, Amount, Ability, Ailment,
  Bit, BitSet, Index, AttackNo, Words, UnitArrayAt, UnitArrayAction, ObjectArrayAt, Object, Motion, MotionStates,
  Skip
};
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
  Args args;
};
#define SF3_UNIT(name, symbol, result, output, args) \
  {#name, __imp__##symbol, Native_##name, Result::result, Output::output, Args::args},
const Function kFunctions[] = {
#include "sites/retail/units_sites.h"
};
#undef SF3_UNIT
#define SF3_UNIT(name, symbol, result, output, args) kUnit_##name,
enum FunctionIndex {
#include "sites/retail/units_sites.h"
};
#undef SF3_UNIT

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_UNITS");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 units] battle characters: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_UNITS=check)"
                                    : "recompiled originals (SF3_NATIVE_UNITS=off)");
    return m;
  }();
  return mode;
}
enum class Side { kNone, kOriginal, kNative };
thread_local Side t_side = Side::kNone;

struct Range {
  uint32_t at, size;
};
std::atomic<uint32_t> g_calls[std::size(kFunctions)];
std::atomic<int> g_cases{0}, g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 units] {} differs: {}", name, what);
}

// Runs the native version, puts the memory back, then runs the original and compares.
constexpr uint32_t kRandomState = 0x825E2360, kRandomStateSize = 0xE4;  // voices are picked at random

void Compare(const Function& f, PPCContext& ctx, u8* base, std::vector<Range> ranges) {
  ranges.push_back({kRandomState, kRandomStateSize});
  // Null pointers are allowed where the function does not use them.
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000; });
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  f.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const uint64_t n1 = ctx.f1.u64;
  const uint32_t sp = ctx.r1.u32;
  // (The ranges may overlap: take every one before putting any back.)
  for (const Range& r : ranges) native.insert(native.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data() + before.size();
  for (auto r = ranges.rbegin(); r != ranges.rend(); ++r) {
    from -= r->size;
    std::memcpy(base + r->at, from, r->size);
  }
  ctx = args;
  t_side = Side::kOriginal;
  f.original(ctx, base);
  t_side = Side::kNone;
  ++g_cases;
  if (f.result == Result::Int && ctx.r3.u32 != n3)
    Fail(f.name, std::format("r3 is {:08X}, native {:08X}", ctx.r3.u32, n3));
  if (f.result == Result::Float && ctx.f1.u64 != n1)
    Fail(f.name, std::format("f1 is {}, native {}", ctx.f1.f64, std::bit_cast<double>(n1)));
  if (sp != args.r1.u32) Fail(f.name, "the stack pointer moved");
  const u8* expected = native.data();
  for (const Range& r : ranges) {
    for (uint32_t i = 0; i < r.size; ++i) {
      if (base[r.at + i] == expected[i]) continue;
      Fail(f.name, std::format("memory at {:08X}+{:X} is {:02X}, native {:02X}", r.at, i, base[r.at + i], expected[i]));
      return;
    }
    expected += r.size;
  }
}

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  const uint32_t r3 = ctx.r3.u32;
  switch (f.output) {
    case Output::None: return {};
    case Output::Unit: return {{r3, kUnitSize}};
    case Output::Status: {
      const uint32_t status = r3 < 0x10000 ? 0 : StatusOf(base, r3);
      return {{status, 0xB8}, {status < 0x10000 ? 0 : Load32(base, status), 0x3C}};
    }
    case Output::List: return {{r3, kListEntries + kListMax * 4}};
    case Output::ListHead: return {{r3, 0x10}};
    case Output::Head: return {{r3, 0x50}};
    case Output::Object: return {{r3, kObjectSize}};
    case Output::Motion: return {{r3, 0x40}};
    case Output::WordR4: return {{ctx.r4.u32, 4}};
  }
  return {};
}

struct Rng {
  uint64_t s;
  uint32_t Next() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return uint32_t(s >> 21);
  }
  int32_t Between(int32_t a, int32_t b) { return a + int32_t(Next() % uint32_t(b - a + 1)); }
  bool Chance(int32_t percent) { return Between(0, 99) < percent; }
};

// Units the game passed in this battle (only the ones with a status).
std::mutex g_seen_mutex;
std::vector<uint32_t> g_seen;
void Remember(const u8* base, uint32_t unit) {
  if (unit < 0x10000 || StatusOf(base, unit) == 0) return;
  std::lock_guard lock(g_seen_mutex);
  if (g_seen.size() < 8 && std::find(g_seen.begin(), g_seen.end(), unit) == g_seen.end()) g_seen.push_back(unit);
}
bool TakesUnit(Args a) {
  return a != Args::Key && a != Args::ListAdd && a != Args::ListAt && a != Args::ListInit && a != Args::Words &&
         a != Args::UnitArrayAt && a != Args::UnitArrayAction && a != Args::ObjectArrayAt && a != Args::Object &&
         a != Args::Motion && a != Args::MotionStates && a != Args::Skip;
}

// Every function on copies of real units, with random contents.
void SelfTest(PPCContext& ctx, u8* base, const std::vector<uint32_t>& real) {
  const PPCContext saved = ctx;
  constexpr uint32_t kCopies = 4, kRegion = 0x5000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const char* seed = std::getenv("SF3_UNITS_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  // Units at R (an array of four), a list, an array header, objects, scratch words and a stack.
  const uint32_t units = R, list = R + 0xC80, array = R + 0xDC0, objects = R + 0xE00, words = R + 0x1300,
                 stack = R + kRegion - 0x100;
  constexpr int kCases = 300;
  auto randomize = [&](uint32_t unit, uint32_t from) {
    std::memcpy(base + unit, base + from, kUnitSize);
    Store32(base, unit + kHp, uint32_t(rng.Between(-50, 999)));
    Store32(base, unit + kActive, rng.Chance(70) ? 0 : rng.Next());
    Store32(base, unit + kSide, uint32_t(rng.Between(0, 4)));
    Store8(base, unit + kTileX, uint8_t(rng.Between(-2, 12)));
    Store8(base, unit + kTileY, uint8_t(rng.Between(-2, 12)));
    Store32(base, unit + kMotionState, uint32_t(rng.Between(-2, 0x60)));
    Store32(base, unit + kAction, uint32_t(rng.Between(-2, 0x60)));
    Store32(base, unit + kGauge, uint32_t(rng.Between(-3, 17)));
    Store32(base, unit + kSp, uint32_t(rng.Between(-10, 300)));
    Store8(base, unit + kSoundSwap, rng.Chance(30));
    Store8(base, unit + kRecentNext, uint8_t(rng.Between(0, 2)));
    for (uint32_t i = 0; i < 3; ++i) Store32(base, unit + kRecent + i * 4, rng.Next());
    for (uint32_t i = 0; i < 4; ++i) Store32(base, unit + kConditions + i * 4, rng.Next() ^ (rng.Next() << 11));
    const int32_t turn = Turn(base);
    for (uint32_t k = 0; k < kBuffCount; ++k) {
      const uint32_t b = Buff(unit, k);
      const bool used = rng.Chance(50);
      Store32(base, b, used ? uint32_t(rng.Between(1, 40)) : 0);
      Store16(base, b + kBuffStart, uint16_t(turn + rng.Between(-8, 2)));
      Store16(base, b + kBuffTurns, uint16_t(rng.Between(0, 6)));
      Store16(base, b + kBuffKind, uint16_t(rng.Chance(50) ? 0 : rng.Between(1, 30)));
      for (uint32_t i = 0; i < 6; ++i) Store8(base, b + kBuffChange + i, uint8_t(rng.Between(-10, 15)));
    }
    Store8(base, unit + kImmunity, uint8_t(rng.Next()));
    for (uint32_t i = 0; i < 6; ++i) Store32(base, unit + kAttributes + i * 4, uint32_t(rng.Between(1, 60)));
    Store32(base, unit + kMaxHp, uint32_t(rng.Between(1, 999)));
    Store32(base, unit + kMaxSp, uint32_t(rng.Between(0, 300)));
    Store8(base, unit + kUntargetable, rng.Chance(20));
    Store8(base, unit + kInvulnerable, rng.Chance(20));
    Store32(base, unit + kAilment, uint32_t(rng.Between(0, 5)));
    Store8(base, unit + kAilmentTurns, uint8_t(rng.Between(0, 3)));
    Store32(base, unit + kStrain, uint32_t(rng.Between(-5, 500)));
    // The edges the rules compare against.
    if (rng.Chance(30)) Store32(base, unit + kGauge, rng.Chance(50) ? 0 : uint32_t(kMaxGauge));
    if (rng.Chance(30)) Store32(base, unit + kSp, Load32(base, unit + kMaxSp) + uint32_t(rng.Between(-1, 0)));
    if (rng.Chance(30)) {
      const int32_t max = LoadS32(base, unit + kMaxHp);
      Store32(base, unit + kHp, uint32_t(rng.Chance(50) ? max + rng.Between(-1, 0) : (max >> 2) + rng.Between(-1, 0)));
    }
    if (rng.Chance(20)) Store32(base, unit + kSpeed, uint32_t(rng.Between(25, 26)));
  };
  auto real_ability = [&](uint32_t unit) -> uint32_t {
    const uint32_t status = StatusOf(base, unit);
    const uint32_t n = Load32(base, status + 0xC), list_at = Load32(base, status + 0x34);
    if (n == 0 || n > 64 || list_at == 0) return 0;
    return Load32(base, list_at + (rng.Next() % n) * 4);
  };
  auto ability_row = [&](uint32_t unit) -> uint32_t {
    const uint32_t row = words + 0x100;
    const uint32_t real_row = real_ability(unit);
    for (uint32_t i = 0; i < 8; ++i) Store8(base, row + i, real_row && rng.Chance(50) ? Load8(base, real_row + i) : uint8_t(rng.Next()));
    Store8(base, row + 1, uint8_t(rng.Between(0, 127)));
    Store8(base, row + 2, uint8_t(rng.Between(-1, 10)));
    return rng.Chance(20) && real_row ? real_row : row;
  };
  for (size_t index = 0; index < std::size(kFunctions); ++index) {
    const Function& f = kFunctions[index];
    if (f.args == Args::Skip) continue;
    for (int n = 0; n < kCases; ++n) {
      for (uint32_t c = 0; c < kCopies; ++c) randomize(units + c * kUnitSize, real[(c + n) % real.size()]);
      const uint32_t unit = units + (rng.Next() % kCopies) * kUnitSize;
      ctx = saved;
      ctx.r1.u64 = stack;
      ctx.r3.u64 = unit;
      ctx.r4.s64 = rng.Between(-20, 200);
      ctx.r5.s64 = rng.Between(-5, 10);
      ctx.r6.s64 = rng.Between(-10, 20);
      ctx.r7.s64 = rng.Between(-10, 20);
      ctx.r8.s64 = rng.Between(-10, 20);
      ctx.r9.s64 = rng.Between(-10, 20);
      ctx.r10.s64 = rng.Between(-10, 20);
      Store8(base, stack + 0x57, uint8_t(rng.Between(-10, 20)));
      for (uint32_t i = 0; i < 0x40; ++i) Store32(base, words + i * 4, rng.Chance(50) ? rng.Next() : uint32_t(rng.Between(0, 0x60)));
      switch (f.args) {
        case Args::Unit: break;
        case Args::Pair: ctx.r4.u64 = units + (rng.Next() % kCopies) * kUnitSize; break;
        case Args::Tiles:
          ctx.r4.s64 = rng.Between(-1, 8);
          ctx.r5.u64 = words;
          for (uint32_t i = 0; i < 16; ++i) Store8(base, words + i, uint8_t(rng.Between(-2, 12)));
          break;
        case Args::Key: Store32(base, words, units); ctx.r4.u64 = words; break;
        case Args::ListAdd:
        case Args::ListAt:
        case Args::ListInit: {
          const uint32_t count = rng.Chance(10) ? kListMax : rng.Between(0, 10);
          Store32(base, list + 8, count);
          for (uint32_t i = 0; i < kListMax; ++i) Store32(base, list + kListEntries + i * 4, units + (rng.Next() % kCopies) * kUnitSize);
          ctx.r3.u64 = list;
          ctx.r4.u64 = f.args == Args::ListAdd ? unit : uint64_t(rng.Between(-2, 12));
          ctx.r5.s64 = rng.Between(-2, 12);
          break;
        }
        case Args::Slot: ctx.r4.u64 = words; break;
        case Args::Buff: ctx.r4.s64 = rng.Between(0, 30); ctx.r5.s64 = rng.Between(-1, 6); break;
        case Args::BuffOne:
          ctx.r4.s64 = rng.Between(0, 30);
          ctx.r5.s64 = rng.Between(-1, 6);
          ctx.r6.s64 = rng.Between(0, 5);
          ctx.r7.s64 = rng.Chance(20) ? 0 : rng.Between(-10, 20);
          break;
        case Args::Attr: ctx.r4.s64 = rng.Between(0, 5); break;
        case Args::Flag: ctx.r4.s64 = rng.Chance(50) ? 0 : rng.Between(-3, 3); break;
        case Args::Amount: ctx.r4.s64 = rng.Between(-400, 400); break;
        case Args::Ability: ctx.r4.u64 = ability_row(unit); break;
        case Args::Ailment: ctx.r4.s64 = rng.Between(-1, 6); break;
        case Args::Bit: ctx.r4.s64 = rng.Between(0, 127); break;
        case Args::BitSet: ctx.r4.s64 = rng.Between(0, 127); ctx.r5.s64 = rng.Between(0, 2); break;
        case Args::Index: ctx.r4.s64 = rng.Between(0, 5); break;
        case Args::AttackNo: ctx.r4.s64 = rng.Chance(20) ? 0x10 : rng.Between(0, 7); break;
        case Args::Words: ctx.r3.u64 = words; ctx.r4.u64 = words + (rng.Chance(20) ? 0 : 4); break;
        case Args::UnitArrayAt:
        case Args::UnitArrayAction:
          Store32(base, array + 8, uint32_t(rng.Between(0, kCopies)));
          Store32(base, array + 0xC, units);
          ctx.r3.u64 = array;
          ctx.r4.s64 = f.args == Args::UnitArrayAt ? rng.Between(-2, 12) : rng.Between(-1, 0x60);
          ctx.r5.s64 = rng.Between(-2, 12);
          break;
        case Args::ObjectArrayAt:
          for (uint32_t i = 0; i < 4 * kObjectSize; i += 4) Store32(base, objects + i, rng.Chance(50) ? 0 : rng.Next());
          for (uint32_t o = 0; o < 4; ++o) {
            Store8(base, objects + o * kObjectSize + kTileX, uint8_t(rng.Between(-2, 12)));
            Store8(base, objects + o * kObjectSize + kTileY, uint8_t(rng.Between(-2, 12)));
          }
          Store32(base, array + 8, uint32_t(rng.Between(0, 4)));
          Store32(base, array + 0xC, objects);
          ctx.r3.u64 = array;
          ctx.r4.s64 = rng.Between(-2, 12);
          ctx.r5.s64 = rng.Between(-2, 12);
          break;
        case Args::Object:
          for (uint32_t i = 0; i < kObjectSize; i += 4) Store32(base, objects + i, rng.Chance(50) ? 0 : rng.Next());
          Store32(base, objects + 0x74, uint32_t(rng.Between(0, 2)));
          ctx.r3.u64 = objects;
          ctx.r4.s64 = rng.Between(0, 2);
          break;
        case Args::Motion:
        case Args::MotionStates: {
          const uint32_t motion = unit + 0x70;
          if (Load32(base, motion + 0x24) == 0) continue;
          Store32(base, motion + 4, uint32_t(rng.Between(0, 4)));
          Store8(base, motion + 0x2F, rng.Chance(50));
          Store32(base, motion + 0x30, rng.Chance(50) ? 0 : rng.Next());
          if (rng.Chance(50)) Store32(base, motion + 0xC, 0);
          ctx.r3.u64 = motion;
          Store32(base, words, uint32_t(rng.Chance(30) ? 0x4E : rng.Between(0x2E, 0x5B)));
          Store32(base, words + 4, uint32_t(rng.Between(0x2E, 0x5B)));
          ctx.r4.u64 = words;
          ctx.r5.u64 = words + 4;
          break;
        }
        case Args::Skip: break;
      }
      std::vector<Range> ranges = OutputsOf(f, ctx, base);
      if (f.output == Output::Unit || f.output == Output::Status || TakesUnit(f.args))
        ranges.push_back({units, kCopies * kUnitSize});
      ranges.push_back({words, 0x200});
      Compare(f, ctx, base, ranges);
    }
  }
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 units] self-test: {} cases, {} differ", g_cases.exchange(0), g_failures.load());
}

// Waits until the game itself has read the battle's turn or morale, so that they exist.
std::atomic<bool> g_battle_ready{false};
bool ReadsBattle(uint32_t index) {
  return index == kUnit_BattleUnit_ApplyPassives || index == kUnit_BattleUnit_AbilityActive ||
         index == kUnit_BattleUnit_SideMorale || index == kUnit_BattleUnit_ExpireBuffs;
}
void MaybeSelfTest(PPCContext& ctx, u8* base) {
  static std::atomic<bool> done{false};
  if (done || !g_battle_ready || t_side != Side::kNone || Load32(base, kBattle) == 0 || BattleObject(base) == 0 ||
      BattleInfo(base) == 0)
    return;
  std::vector<uint32_t> real;
  {
    std::lock_guard lock(g_seen_mutex);
    if (g_seen.size() < 4) return;
    real = g_seen;
  }
  if (done.exchange(true)) return;
  SelfTest(ctx, base, real);
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  if (TakesUnit(f.args) && Load32(base, kBattle) != 0) Remember(base, ctx.r3.u32);
  MaybeSelfTest(ctx, base);
  const bool reads_battle = ReadsBattle(index);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (reads_battle) g_battle_ready = true;
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 units] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 units] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_UNIT(name, symbol, result, output, args)                                \
  REX_HOOK_RAW(symbol) {                                                            \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kUnit_##name, ctx, base);              \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 units] first call: " #name);      \
    Native_##name(ctx, base);                                                       \
  }
#include "sites/retail/units_sites.h"

#endif  // SF3_RETAIL
