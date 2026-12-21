// sf3 - character stats and combat rules, native (retail build).
//
// Who is who:
//   rules    the object at GlobalManager +B0; passed as the first argument but never read.
//   status   one per character, B8 bytes:
//              +0 record   +4 CHAR record   +8 abilities, +C passive, +10 active, +14 eight slots
//              (active ones first), +34 first passive, +38 first active, +3C the special standby one
//              +40 skills, +44 own, +48 from equipment, +4C six slots {skill, text, range},
//              +AC first own, +B0 first from equipment, +B4 attached with an explicit id
//   record   the part that is saved, 3C bytes:
//              +0 level  +1 nation (bit 7: left the player's army before)  +2 points to spend
//              +3 weapon element  +4 exp  +8 points spent on each attribute
//              +10 equipment: weapon, armor, two accessories, seals ...  +38 character id
//   unit     a character in a battle:
//              +44 side  +4C tile x, y  +4E tile height  +74, +78 states  +1B0 condition bits
//              +248 resistances  +260 attributes  +278 max HP  +27C max SP  +280 attack
//              +284 magic attack  +288 the one its normal attack uses  +28C, +290 share of physical
//              and magic damage taken  +294 accuracy  +298 evasion  +2A0 status  +2B0 hits taken in
//              a row  +2A4 ailment (3 halves the hit chance; see sf3_units.cpp)
// Attributes: 0 strength, 1 stamina, 2 wisdom, 3 will, 4 speed, 5 luck.
// Resistances and elements: 0 wind, 1 water, 2 fire, 3 earth, 4 holy, 5 dark, 6 none, 7 healing.
// The columns these come from are in sf3_tables.cpp.
//
// The unit and status names are from how the functions use them; condition bits whose meaning is
// not known yet are left as numbers.
//
// SF3_NATIVE_RULES=off runs the recompiled originals. =check runs the originals, and
//   - once the tables are loaded, runs every function on random characters (SF3_RULES_TEST_SEED),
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
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_rules.h"

#define SF3_RULE(name, symbol, result, output)                  \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/rules_sites.h"
#undef SF3_RULE

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C8EC8)  // has the hero learnt special skill n (story flag)
SF3_GUEST(sub_820C94F8)  // skill text by id
SF3_GUEST(sub_820C9AB8)  // ability by id
SF3_GUEST(sub_820C9B10)  // skill by id
SF3_GUEST(sub_820C9C60)  // equipment by id
SF3_GUEST(sub_820CA4F0)  // adds to the number of an item in use
SF3_GUEST(sub_8211D8B0)  // a side's morale: 0, 1 or 2
SF3_GUEST(sub_8211EFF0)  // unit is ready to guard
SF3_GUEST(sub_8211F058)  // unit is in the air
SF3_GUEST(sub_8211F088)  // unit is down
SF3_GUEST(sub_8211F0A8)  // unit's state lets it be launched,
SF3_GUEST(sub_8211F0E8)  //   knocked down,
SF3_GUEST(sub_8211F130)  //   pushed
SF3_GUEST(sub_82176170)  // random number below n
SF3_GUEST(sub_8220AE40)  // qsort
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

// The original's float steps, each rounded on its own.
float Mul(float a, float b) { return a * b; }
float MulAdd(float a, float b, float c) { return float(std::fma(double(a), double(b), double(c))); }  // a*b + c
float NegMulSub(float a, float b, float c) { return float(-std::fma(double(a), double(b), -double(c))); }  // c - a*b
int32_t ToInt(double v) {
  if (std::isnan(v)) return std::numeric_limits<int32_t>::min();
  return int32_t(std::clamp(v, -2147483648.0, 2147483647.0));
}

// GlobalManager fields.
constexpr uint32_t kGlobalManager = 0x825E16E0;
constexpr uint32_t kSkillTextTable = 0x30, kAbilityTable = 0x78, kSkillTable = 0x7C, kItemTable = 0x84,
                   kEquipTable = 0x88, kTables = 0xC0, kGameState = 0xC4;
constexpr uint32_t kBattle = 0x825E1FC4;  // the battle's objects, 0 outside a battle
constexpr uint32_t kRandomState = 0x825E2360, kRandomStateSize = 0xE4;

constexpr int32_t kMaxLevel = 99, kExpPerLevel = 500, kMaxExp = 99999, kMaxAttribute = 50;
constexpr uint32_t kPlayerArmy = 12;
constexpr uint32_t kEquipSlots = 0x10, kEquipSlotsEnd = 0x38;

uint32_t GlobalField(const u8* base, uint32_t field) { return Load32(base, kGlobalManager + field); }
uint32_t Find(GuestFn find, PPCContext& ctx, u8* base, int32_t id) {
  return uint32_t(Call(find, ctx, base, GlobalField(base, kTables), uint64_t(int64_t(id))));
}
int32_t Random(PPCContext& ctx, u8* base, int32_t below) {
  return S32(Call(sub_82176170, ctx, base, uint64_t(int64_t(below))));
}
bool Roll(PPCContext& ctx, u8* base, int32_t percent) { return Random(ctx, base, 100) < percent; }
bool Is(GuestFn test, PPCContext& ctx, u8* base, uint32_t unit) { return S32(Call(test, ctx, base, unit)) != 0; }

// ------------------------------------------------------------------------------------------------
// Units in a battle
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kSide = 0x44, kTileHeight = 0x4E, kImmunity = 0x240, kResistance = 0x248, kWill = 0x26C,
                   kLuck = 0x274, kMaxHp = 0x278, kAttack = 0x280, kMagicAttack = 0x284, kMainAttack = 0x288,
                   kDamageTaken = 0x28C, kMagicDamageTaken = 0x290, kAccuracy = 0x294, kEvasion = 0x298,
                   kStatus = 0x2A0, kAilment = 0x2A4, kCombo = 0x2B0;

// Result of an attack or a skill, 40 bytes.
constexpr uint32_t kDamage = 4, kAttackType = 0x20, kStatChange = 0x24, kStatChangeValue = 0x28, kCondition = 0x2C,
                   kConditionChance = 0x30;
constexpr uint32_t kHit = 0x80000000, kCritical = 0x40000000, kEffect15 = 0x20000000, kEffectLv2 = 0x10000000,
                   kDodged = 0x08000000, kStealFails = 0x04000000, kStealsRare = 0x02000000, kGuarded = 0x01000000;

bool Condition(const u8* base, uint32_t unit, uint32_t bit) {
  return Load32(base, unit + 0x1B0 + (bit >> 5) * 4) >> (bit & 31) & 1;
}
uint32_t StatusOf(const u8* base, uint32_t unit) { return Load32(base, unit + kStatus); }
uint32_t RecordOf(const u8* base, uint32_t status) { return Load32(base, status); }
uint32_t CharOf(const u8* base, uint32_t status) { return Load32(base, status + 4); }
bool IsPhysical(const u8* base, uint32_t unit) { return Load8(base, CharOf(base, StatusOf(base, unit)) + 0xC) == 0; }
void AddFlags(u8* base, uint32_t result, uint32_t flags) { Store32(base, result, Load32(base, result) | flags); }

// Damage grows by 1% for every hit in a row, up to 25%.
float ComboFactor(const u8* base, uint32_t target) {
  return std::min(MulAdd(float(LoadS32(base, target + kCombo)), 0.01f, 1.0f), 1.25f);
}
float ResistanceFactor(const u8* base, uint32_t target, int32_t element) {
  return Mul(float(100 - LoadS32(base, target + kResistance + uint32_t(element) * 4)), 0.01f);
}
// With condition 2E, half the luck is a chance to dodge what would have hit.
int32_t DodgeChance(const u8* base, uint32_t target) {
  return Condition(base, target, 0x2E) ? std::min(LoadS32(base, target + kLuck) / 2, 100) : 0;
}

// Two lists of 0 to 7 that undo each other; the one caller (821066D8) is a battle screen.
void Native_Grid8_ToOrder(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, 0x825C0134 + ctx.r3.u32 * 4)); }
void Native_Grid8_FromOrder(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, 0x825C0154 + ctx.r3.u32 * 4)); }

// Attack types move the target, unless its state, an immunity or its size prevent it.
bool CanBeMoved(PPCContext& ctx, u8* base, uint32_t unit, GuestFn state_allows, uint32_t immunity) {
  if (!Is(state_allows, ctx, base, unit) || (Load8(base, unit + kImmunity) & immunity)) return false;
  return !(Load8(base, CharOf(base, StatusOf(base, unit)) + 0x84) & 0x80);  // large characters stay
}
void Native_BattleUnit_CanBeLaunched(PPCContext& ctx, u8* base) {
  Ret(ctx, CanBeMoved(ctx, base, ctx.r3.u32, sub_8211F0A8, 4));
}
void Native_BattleUnit_CanBeKnockedDown(PPCContext& ctx, u8* base) {
  Ret(ctx, CanBeMoved(ctx, base, ctx.r3.u32, sub_8211F0E8, 1));
}
void Native_BattleUnit_CanBePushed(PPCContext& ctx, u8* base) {
  Ret(ctx, CanBeMoved(ctx, base, ctx.r3.u32, sub_8211F130, 2));
}

// The direction from one tile (x, y bytes) to another as a vector; zero if it is not straight.
void Native_Tile_DirectionTo(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, from = ctx.r4.u32, to = ctx.r5.u32;
  auto sign = [&](uint32_t i) {
    const int32_t d = LoadS8(base, to + i) - LoadS8(base, from + i);
    return float((d > 0) - (d < 0));
  };
  float x = sign(0), z = sign(1);
  if (x != 0 && z != 0) x = z = 0;
  StoreF32(base, out, x);
  StoreF32(base, out + 4, 0);
  StoreF32(base, out + 8, z);
}

// ------------------------------------------------------------------------------------------------
// Experience
// ------------------------------------------------------------------------------------------------

int32_t ExpForLevel(int32_t level) { return std::max(level, 1) * kExpPerLevel - kExpPerLevel; }
int32_t LevelsForExp(u8* base, int32_t level, int32_t exp, uint32_t used) {
  if (level >= kMaxLevel) return 0;
  const int32_t levels = exp / kExpPerLevel;
  if (levels > 0 && used != 0) Store32(base, used, uint32_t(levels * kExpPerLevel));
  return levels;
}
void Native_Rules_ExpForLevel(PPCContext& ctx, u8*) { RetS(ctx, ExpForLevel(ctx.r4.s32)); }
void Native_Rules_LevelsForExp(PPCContext& ctx, u8* base) {
  RetS(ctx, LevelsForExp(base, ctx.r4.s32, ctx.r5.s32, ctx.r6.u32));
}
// What a battle's rank (0 to 4) adds to the reward.
void Native_Rules_RankBonus(PPCContext& ctx, u8*) { RetS(ctx, ctx.r4.s32 == 0 ? 5 : ctx.r4.s32 * 10); }

// ------------------------------------------------------------------------------------------------
// Hit chances
// ------------------------------------------------------------------------------------------------

// 90 * (1 - d / (d + 150)) percent, where d is evasion minus accuracy, at most 150; times a factor
// for the kind of attack. +2 for each hit in a row, +10 and -10 for conditions, halved on difficulty 3.
int32_t HitChance(const u8* base, uint32_t attacker, uint32_t target, float factor, int32_t least) {
  const float d = LoadF32(base, target + kEvasion) - LoadF32(base, attacker + kAccuracy);
  const float chance = std::min(Mul(1.0f - d / (d + 150.0f), 90.0f), 150.0f);
  int32_t percent = ToInt(Mul(chance, factor)) + LoadS32(base, target + kCombo) * 2;
  if (Condition(base, attacker, 0x24)) percent += 10;
  if (Condition(base, attacker, 0x0D)) percent += 10;
  if (Condition(base, target, 0x0D)) percent -= 10;
  if (Condition(base, target, 0x2D)) percent -= 10;
  percent = LoadS32(base, attacker + kAilment) == 3 ? percent >> 1 : std::min(percent, 100);
  return std::max(percent, least);
}
void Native_Rules_HitChance(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  RetS(ctx, HitChance(base, ctx.r4.u32, ctx.r5.u32, float(ctx.f1.f64), ctx.r7.s32));
}

// Attacks: 1 light, 2 middle, 3 heavy (LV1 to LV3 in the tables; the target panel shows these three
// chances as L, M and H), 4 and 5 the specials EX1 and EX2, 6 the weapon's element.
int32_t AttackHitChance(PPCContext& ctx, u8* base, uint32_t attacker, uint32_t target, int32_t attack) {
  if (Is(sub_8211F088, ctx, base, target)) return 100;  // down
  switch (attack) {
    case 1: return HitChance(base, attacker, target, 1.0f, 11);
    case 2: return HitChance(base, attacker, target, 0.95f, 10);
    case 3: return HitChance(base, attacker, target, 0.9f, 9);
    case 4: case 5: case 6: return 100;
    default: return 0;
  }
}
void Native_Rules_AttackHitChance(PPCContext& ctx, u8* base) {
  RetS(ctx, AttackHitChance(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.s32));
}

// Luck against luck, +10 for each step of morale, +25 with condition 25; always with condition 0B.
int32_t CriticalChance(PPCContext& ctx, u8* base, uint32_t attacker, uint32_t target) {
  if (Condition(base, attacker, 0x0B)) return 100;
  const int32_t morale = S32(Call(sub_8211D8B0, ctx, base, attacker)) * 10;
  const int32_t bonus = Condition(base, attacker, 0x25) ? 25 : 0;
  // +10 while the list at battle +98, if in state 2, adds up to less than 0.4. Not identified.
  int32_t list_bonus = 0;
  const uint32_t battle = Load32(base, kBattle);
  const uint32_t list = battle ? Load32(base, battle + 0x98) : 0;
  if (list != 0 && Load32(base, list + 0x14) == 2) {
    float sum = 0;
    for (int32_t i = 0; i < LoadS32(base, list + 0xC); ++i)
      sum = LoadF32(base, Load32(base, Load32(base, list) + uint32_t(i) * 4) + 4) + sum;
    if (sum < 0.4f) list_bonus = 10;
  }
  const int32_t luck = LoadS32(base, attacker + kLuck) - LoadS32(base, target + kLuck);
  return std::clamp(luck + list_bonus + bonus + morale, 1, 100);
}
void Native_Rules_CriticalChance(PPCContext& ctx, u8* base) {
  RetS(ctx, CriticalChance(ctx, base, ctx.r4.u32, ctx.r5.u32));
}

// ------------------------------------------------------------------------------------------------
// Attack types: {type (half), range (byte), only at the same height (byte)}
// ------------------------------------------------------------------------------------------------

void ApplyAttackType(PPCContext& ctx, u8* base, uint32_t attacker, uint32_t target, uint32_t type, uint32_t result) {
  const uint16_t kind = Load16(base, type), range = Load16(base, type + 2);
  if (Load16(base, attacker + kTileHeight) != Load16(base, target + kTileHeight) && (range & 0xFF)) return;
  bool works = false;
  switch (kind) {
    case 1: works = CanBeMoved(ctx, base, target, sub_8211F0A8, 4); break;
    case 2: works = CanBeMoved(ctx, base, target, sub_8211F0E8, 1); break;
    case 3: case 4: works = CanBeMoved(ctx, base, target, sub_8211F130, 2); break;
  }
  if (!works) return;
  Store16(base, result + kAttackType, kind);
  Store16(base, result + kAttackType + 2, range);
}
void Native_Rules_ApplyAttackType(PPCContext& ctx, u8* base) {
  ApplyAttackType(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32);
}

uint32_t SkillSlot(const u8* base, uint32_t status, uint32_t count_at, uint32_t first_at, int32_t i) {
  return i >= 0 && i < LoadS32(base, status + count_at) ? Load32(base, status + first_at) + uint32_t(i) * 16 : 0;
}
// Actions: 1 to 6 are attacks, 8 to 10 the own skills, 11 to 13 the skills from equipment.
uint32_t ActionSkillSlot(const u8* base, uint32_t unit, int32_t action) {
  if (action >= 8 && action <= 10) return SkillSlot(base, StatusOf(base, unit), 0x44, 0xAC, action - 8);
  if (action >= 11 && action <= 13) return SkillSlot(base, StatusOf(base, unit), 0x48, 0xB0, action - 11);
  return 0;
}
// The attack type of what a unit does: the special attack's own, or the skill's.
void Native_Rules_ApplyActionType(PPCContext& ctx, u8* base) {
  const uint32_t attacker = ctx.r4.u32, target = ctx.r5.u32, result = ctx.r7.u32;
  const int32_t action = ctx.r6.s32;
  Frame frame(ctx, base, 0x90);
  const uint32_t type = frame.At(0x50);
  uint32_t value = 0;
  if (action >= 3 && action <= 5) {
    value = Load32(base, CharOf(base, StatusOf(base, attacker)) + 0x10A + uint32_t(action - 3) * 4);
  } else if (action >= 8 && action <= 13) {
    const uint32_t slot = ActionSkillSlot(base, attacker, action);
    if (slot != 0) value = Load32(base, Load32(base, slot) + 0x18);
  }
  Store32(base, type, value);
  ApplyAttackType(ctx, base, attacker, target, type, result);
}

// ------------------------------------------------------------------------------------------------
// Damage
// ------------------------------------------------------------------------------------------------

void Native_Rules_PercentOf(PPCContext& ctx, u8*) {
  const int32_t product = S32(int64_t(ctx.r4.s32) * ctx.r5.s32);
  RetS(ctx, std::max(product / 100, 1));
}

// A thousandth of max HP for each point of the target's will, plus power% of 3 * magic attack + 200.
int32_t HealAmount(const u8* base, uint32_t healer, uint32_t target, int32_t power) {
  const int32_t own = S32(int64_t(LoadS32(base, target + kMaxHp)) * LoadS32(base, target + kWill)) / 1000;
  const float magic = MulAdd(LoadF32(base, healer + kMagicAttack), 3.0f, 200.0f);
  return ToInt(MulAdd(Mul(magic, float(power)), 0.01f, float(own)));
}
void Native_Rules_HealAmount(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  RetS(ctx, HealAmount(base, ctx.r4.u32, ctx.r5.u32, ctx.r6.s32));
}

// The share of the damage a target takes; condition 0F of the attacker halves what it holds off.
float DamageTaken(const u8* base, uint32_t attacker, uint32_t taken) {
  const float share = LoadF32(base, taken);
  return Condition(base, attacker, 0x0F) ? NegMulSub(1.0f - share, 0.5f, 1.0f) : share;
}
// Conditions 2F and 29 of the target against physical damage.
float PhysicalGuard(const u8* base, uint32_t target) {
  return Condition(base, target, 0x2F) ? 0.5f : Condition(base, target, 0x29) ? 0.75f : 1.0f;
}

// What a skill does to one target. A preview rolls nothing.
void SkillResult(PPCContext& ctx, u8* base, uint32_t attacker, uint32_t target, uint32_t skill, bool preview,
                 uint32_t result) {
  AddFlags(base, result, kHit);
  // The special effect, part 1: stealing and changes of stats.
  const int32_t effect = LoadS8(base, skill + 9), effect_value = LoadS8(base, skill + 0xA);
  auto change = [&](uint32_t stat, int32_t value) {
    Store32(base, result + kStatChange, stat);
    Store32(base, result + kStatChangeValue, uint32_t(value));
  };
  switch (effect) {
    case 10:  // STEAL
      if (Load32(base, attacker + kSide) == 1 && !preview) {
        const int32_t luck = LoadS32(base, attacker + kLuck), other = LoadS32(base, target + kLuck);
        if (Roll(ctx, base, luck - other + 50)) {
          int32_t rare = 0;
          if (LoadS32(base, CharOf(base, StatusOf(base, target)) + 0x30) > 0 && Load8(base, target + 0x1A1) == 0)
            rare = ToInt(Mul(float(luck), 0.1f));
          if (Roll(ctx, base, rare)) AddFlags(base, result, kStealsRare);
          else if (Load8(base, target + 0x1A0) == 0) AddFlags(base, result, kStealFails);
        }
      }
      break;
    case 11: {  // STR: percent of the target's own strength
      const uint32_t status = StatusOf(base, target);
      const int32_t strength = LoadS8(base, CharOf(base, status) + 0xF) + LoadS8(base, RecordOf(base, status) + 8);
      change(0, std::max(effect_value * strength / 100, 1));
      break;
    }
    case 12: change(1, effect_value); break;  // VIT
    case 13: change(4, effect_value); break;  // DEX
    case 14: change(3, effect_value); break;  // MGR
    case 15: AddFlags(base, result, kEffect15); break;  // GREEN
  }

  const int32_t element = LoadS8(base, skill + 5), power = LoadS16(base, skill + 0xC);
  if (element == 7) {  // healing: negative damage
    if (power > 0) StoreF32(base, result + kDamage, float(-HealAmount(base, attacker, target, power)));
    return;
  }

  // Damage from physical attack, magic attack or the average of both. Magic depends on the
  // attacker's element against the skill's.
  const int32_t kind = LoadS8(base, skill + 4);  // 0 physical, 1 magic, 2 both
  const int32_t own_element = LoadS8(base, CharOf(base, StatusOf(base, attacker)) + 0xE);
  const float element_factor = LoadF32(base, 0x82001550 + uint32_t(own_element * 7 + element) * 4);
  float attack = 0, damage = 0, guard = 1;
  if (kind == 0) attack = LoadF32(base, attacker + kAttack);
  if (kind == 1) attack = LoadF32(base, attacker + kMagicAttack);
  if (kind == 2) attack = LoadF32(base, attacker + kMainAttack);
  if (kind == 0 || kind == 2) {
    float boost = 1;
    for (uint32_t condition : {0x26u, 0x23u, 0x2Cu, 0x37u})
      if (Condition(base, attacker, condition)) boost = 1.25f;
    if (Condition(base, attacker, 0x0E)) boost += 0.25f;
    guard = PhysicalGuard(base, target);
    damage = Mul(Mul(Mul(guard, boost), DamageTaken(base, attacker, target + kDamageTaken)), attack);
  }
  if (kind == 1 || kind == 2)
    damage = MulAdd(Mul(element_factor, DamageTaken(base, attacker, target + kMagicDamageTaken)), attack, damage);
  if (kind == 2) damage = Mul(damage, 0.5f);
  const float combo = ComboFactor(base, target);
  const float base_damage = Mul(Mul(float(power), damage), 0.01f);

  // A skill always hits, but its damage is scaled by the chance to hit.
  const bool down = Is(sub_8211F088, ctx, base, target);
  const int32_t chance = down ? 100 : HitChance(base, attacker, target, 0.9f, 9);
  const float resistance = element >= 0 && element < 6 ? ResistanceFactor(base, target, element) : 1.0f;
  // 1.2 times in the air or with a skill that reaches the ground; half on others who are down.
  float position = 1;
  if (Is(sub_8211F058, ctx, base, target)) {
    if (!Condition(base, target, 0x31)) position = 1.2f;
  } else if (down) {
    position = Load8(base, skill + 7) != 0 && !Condition(base, target, 0x32) ? 1.2f : 0.5f;
  }
  const int32_t dodge = DodgeChance(base, target);
  if (!preview && Roll(ctx, base, dodge)) AddFlags(base, result, kDodged);
  if (!(Load32(base, result) & kDodged)) {
    float total = Mul(float(chance), position);
    total = Mul(Mul(Mul(total, resistance), combo), base_damage);
    total = Mul(Mul(total, guard), 0.01f);  // (the physical guard counts twice)
    StoreF32(base, result + kDamage, float(ToInt(total)));
  }

  // The special effect, part 2: POISON, SILENT, BLIND, HEAVY, SLOW. With a value they always
  // work, without one it is luck against luck.
  if (effect < 5 || effect > 9) return;
  int32_t percent = 100;
  if (effect_value == 0) {
    const int32_t level = LoadS8(base, RecordOf(base, StatusOf(base, attacker)));
    percent = LoadS32(base, attacker + kLuck) - ToInt(Mul(float(level), -0.2f)) - LoadS32(base, target + kLuck) + 20;
    percent = std::clamp(percent, 1, 100);
  }
  Store32(base, result + kConditionChance, uint32_t(percent));
  if (preview || Roll(ctx, base, percent)) Store32(base, result + kCondition, uint32_t(effect - 4));
}
void Native_Rules_SkillResult(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  SkillResult(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32 != 0, ctx.r8.u32);
}

// An attack without chances, conditions or elements: 1.5 times the damage, always hits.
void Native_Rules_PlainAttackResult(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const uint32_t attacker = ctx.r4.u32, target = ctx.r5.u32, result = ctx.r6.u32;
  std::memset(base + result, 0, 0x40);
  const bool physical = IsPhysical(base, attacker);
  const float attack = LoadF32(base, attacker + (physical ? kAttack : kMagicAttack));
  const float taken = LoadF32(base, target + (physical ? kDamageTaken : kMagicDamageTaken));
  const float down = Is(sub_8211F088, ctx, base, target) ? 0.5f : 1.0f;
  AddFlags(base, result, kHit);
  StoreF32(base, result + kDamage, Mul(Mul(Mul(Mul(down, ComboFactor(base, target)), taken), attack), 1.5f));
}

// The parts of an attack (see AttackHitChance) that roll nothing: its damage on a hit before a
// critical, the critical chance (heavy and special attacks) and the chance of the weapon's element
// striking too (middle attacks with an element). A preview leaves out the height rule.
struct AttackParts {
  float damage = 0;
  int32_t critical = 0, element_chance = 0;
};
AttackParts AttackDamage(PPCContext& ctx, u8* base, uint32_t attacker, uint32_t target, int32_t attack, bool preview) {
  AttackParts parts;
  const int32_t element = LoadS8(base, RecordOf(base, StatusOf(base, attacker)) + 3);  // the weapon's
  if (attack >= 3 && attack <= 5) parts.critical = CriticalChance(ctx, base, attacker, target);
  const bool physical = IsPhysical(base, attacker) && attack != 6;
  const float power = LoadF32(base, attacker + (physical ? kAttack : kMagicAttack));
  const float taken = LoadF32(base, target + (physical ? kDamageTaken : kMagicDamageTaken));
  float factor = 1, resistance = 1;
  switch (attack) {
    case 2:
      factor = 2.2f;
      if (element != 6) {  // a chance for the weapon's element to strike as well
        const int32_t luck = LoadS32(base, attacker + kLuck), other = LoadS32(base, target + kLuck);
        const int32_t morale = S32(Call(sub_8211D8B0, ctx, base, attacker));
        parts.element_chance = std::clamp((morale + 2) * 5 - other + luck, 1, 100);
      }
      break;
    case 3: factor = 4; break;
    case 4: case 5: factor = 3; break;
    case 6:
      factor = 2;
      resistance = ResistanceFactor(base, target, element);
      break;
  }
  float boost = 1;
  for (uint32_t condition : {0x22u, 0x23u, 0x2Bu, 0x2Cu, 0x37u})
    if (Condition(base, attacker, condition)) boost = 1.25f;
  if (Load8(base, attacker + 0x19E) != 0) boost = 1.25f;
  if (Condition(base, attacker, 0x0C) && attack != 6) boost += 0.25f;
  const float guard = attack == 4 && Condition(base, target, 0x31) ? 0.5f : PhysicalGuard(base, target);
  const float combo = ComboFactor(base, target);
  // Melee attacks between different heights do half; so do attacks on someone who is down.
  const bool melee = LoadS8(base, CharOf(base, StatusOf(base, attacker))) != 0;
  const bool level = Load16(base, attacker + kTileHeight) == Load16(base, target + kTileHeight);
  const float height = melee && physical && !preview && !level ? 0.5f : 1.0f;
  const float down = Is(sub_8211F088, ctx, base, target) && !Condition(base, attacker, 0x33) ? 0.5f : 1.0f;
  float damage = Mul(Mul(Mul(Mul(resistance, down), height), combo), guard);
  parts.damage = Mul(Mul(Mul(Mul(damage, boost), factor), taken), power);
  return parts;
}

// What an attack (see AttackHitChance) does to one target. A preview gives
// the expected damage: hit chance, criticals, the level 2 element hit and dodging all weighed in. Mode 2 always hits.
void AttackResult(PPCContext& ctx, u8* base, uint32_t attacker, uint32_t target, int32_t attack, int32_t mode,
                  bool preview, uint32_t result) {
  int32_t chance = 0;
  if (attack == 6) {
    AddFlags(base, result, kHit);
  } else if (mode == 2) {
    chance = 100;
    AddFlags(base, result, kHit);
  } else {
    // Condition 6 guards against everything but condition 0A.
    const bool guards = Condition(base, target, 6) && Is(sub_8211EFF0, ctx, base, target);
    const bool never_misses = Condition(base, attacker, 0x0A);
    if (never_misses && !guards) {
      chance = 100;
      AddFlags(base, result, kHit);
    } else if (never_misses || !guards || preview) {
      chance = AttackHitChance(ctx, base, attacker, target, attack);
      if (!preview && Roll(ctx, base, chance)) AddFlags(base, result, kHit);
    }
    if (!preview && guards) AddFlags(base, result, kGuarded);
  }

  int32_t critical = 0, element_chance = 0;
  float damage = 0;
  if ((Load32(base, result) & kHit) || preview) {
    const AttackParts parts = AttackDamage(ctx, base, attacker, target, attack, preview);
    critical = parts.critical;
    if ((Load32(base, result) & kHit) && critical != 0 && Roll(ctx, base, critical)) AddFlags(base, result, kCritical);
    element_chance = parts.element_chance;  // the game rolls it even for a preview
    if (element_chance != 0 && Roll(ctx, base, element_chance)) AddFlags(base, result, kEffectLv2);
    damage = parts.damage;
  }

  const int32_t dodge = DodgeChance(base, target);
  if (!preview) {
    if (Roll(ctx, base, dodge)) AddFlags(base, result, kDodged);
    const uint32_t flags = Load32(base, result);
    if (!(flags & kHit) || (flags & kDodged)) return;
    if (flags & kCritical) damage = Mul(damage, 1.5f);
    StoreF32(base, result + kDamage, float(std::max(ToInt(damage), 0)));
    return;
  }
  const float hit = Mul(float(chance), 0.01f);
  float expected = 0;
  if (element_chance > 0) {
    Frame frame(ctx, base, 0xC0);
    const uint32_t extra = frame.At(0x60);
    std::memset(base + extra, 0, 0x40);
    AttackResult(ctx, base, attacker, target, 6, mode, false, extra);
    expected = Mul(Mul(Mul(float(element_chance), LoadF32(base, extra + kDamage)), hit), 0.01f);
  }
  const float critical_factor = Mul(MulAdd(float(critical), 1.5f, float(100 - critical)), 0.01f);
  expected = MulAdd(Mul(critical_factor, hit), damage, expected);
  StoreF32(base, result + kDamage, Mul(expected, Mul(float(100 - dodge), 0.01f)));
}
void Native_Rules_AttackResult(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  AttackResult(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.s32, ctx.r8.u32 != 0, ctx.r9.u32);
}
// An attack or a skill, by the number of the action.
void Native_Rules_ActionResult(PPCContext& ctx, u8* base) {
  const uint32_t attacker = ctx.r4.u32, target = ctx.r5.u32, result = ctx.r9.u32;
  const int32_t action = ctx.r6.s32;
  const bool preview = ctx.r8.u32 != 0;
  ctx.fpscr.DisableFlushMode();
  if (action >= 1 && action <= 6) return AttackResult(ctx, base, attacker, target, action, ctx.r7.s32, preview, result);
  const uint32_t slot = ActionSkillSlot(base, attacker, action);
  if (slot != 0) SkillResult(ctx, base, attacker, target, Load32(base, slot), preview, result);
}

// ------------------------------------------------------------------------------------------------
// A character's status
// ------------------------------------------------------------------------------------------------

void Attach(u8* base, uint32_t status, uint32_t character, uint32_t record, bool explicit_id, uint32_t id) {
  Store32(base, status + 4, character);
  Store32(base, status, record);
  Store8(base, status + 0xB4, explicit_id);
  Store32(base, record + 0x38, id);
}
void Native_CharStatus_Attach(PPCContext& ctx, u8* base) {
  const uint32_t character = ctx.r4.u32;
  Attach(base, ctx.r3.u32, character, ctx.r5.u32, false, uint32_t(LoadS16(base, character + 2)));
}
void Native_CharStatus_AttachWithId(PPCContext& ctx, u8* base) {
  Attach(base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, true, ctx.r6.u32);
}
// Level 1 in the home nation with the first weapon and nothing else.
void Native_CharStatus_Reset(PPCContext& ctx, u8* base) {
  const uint32_t record = RecordOf(base, ctx.r3.u32), character = CharOf(base, ctx.r3.u32);
  std::memset(base + record, 0, 0x38);
  Store8(base, record, 1);
  Store8(base, record + 1, Load8(base, character + 6) & 0x7F);
  Store32(base, record + kEquipSlots, Load32(base, character + 0x60));
  Store8(base, record + 3, 6);
}

// Up to level 99, with a point to spend for each level (99 at most).
void AddLevels(u8* base, uint32_t status, int32_t levels) {
  const uint32_t record = RecordOf(base, status);
  const int32_t level = LoadS8(base, record);
  if (levels <= 0) return;
  if (level + levels > kMaxLevel) levels = kMaxLevel - level;
  if (levels <= 0) return;
  Store8(base, record, uint8_t(level + levels));
  Store8(base, record + 2, std::min<uint8_t>(uint8_t(Load8(base, record + 2) + levels), 99));
}
void Native_CharStatus_AddLevels(PPCContext& ctx, u8* base) { AddLevels(base, ctx.r3.u32, ctx.r4.s32); }
void Native_CharStatus_LevelsGained(PPCContext& ctx, u8* base) {
  const uint32_t record = RecordOf(base, ctx.r3.u32);
  RetS(ctx, LevelsForExp(base, LoadS8(base, record), LoadS32(base, record + 4), ctx.r4.u32));
}
// Turns exp into levels. Returns how many.
void Native_CharStatus_TakeLevelUps(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32, record = RecordOf(base, status);
  const int32_t exp = LoadS32(base, record + 4);
  const int32_t levels = LevelsForExp(base, LoadS8(base, record), exp, 0);
  if (levels > 0) {
    AddLevels(base, status, levels);
    Store32(base, record + 4, uint32_t(std::clamp(exp - levels * kExpPerLevel, 0, kMaxExp)));
  }
  RetS(ctx, levels);
}
void Native_CharStatus_TotalExp(PPCContext& ctx, u8* base) {
  const uint32_t record = RecordOf(base, ctx.r3.u32);
  RetS(ctx, ExpForLevel(LoadS8(base, record)) + LoadS32(base, record + 4));
}
void Native_CharStatus_AddExp(PPCContext& ctx, u8* base) {
  const uint32_t at = RecordOf(base, ctx.r3.u32) + 4;
  Store32(base, at, uint32_t(std::clamp(int32_t(Load32(base, at) + ctx.r4.u32), 0, kMaxExp)));
}

// For qsort: active abilities before passive ones.
void Native_Ability_CompareActive(PPCContext& ctx, u8* base) {
  const uint32_t a = Load32(base, Load32(base, ctx.r3.u32) + 0x14) >> 31;
  const uint32_t b = Load32(base, Load32(base, ctx.r4.u32) + 0x14) >> 31;
  RetS(ctx, a == b ? 0 : a != 0 ? -1 : 1);
}

uint32_t EquipIn(PPCContext& ctx, u8* base, uint32_t status, uint32_t slot) {
  const int32_t id = LoadS32(base, RecordOf(base, status) + slot);
  return id == 0 ? 0 : Find(sub_820C9C60, ctx, base, id);
}
// The "skill" of a piece of equipment is an ability up to 1000 and a skill above.
int32_t EquipAbility(const u8* base, uint32_t equip) {
  const int32_t id = LoadS32(base, equip + 0x18);
  return id > 0 && id <= 1000 ? id : 0;
}

// The abilities the equipment gives, at most 8; the same one only once unless it is repeatable.
void Native_CharStatus_BuildAbilities(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32, slots = status + 0x14;
  Frame frame(ctx, base, 0xB0);
  Store32(base, status + 8, 0);
  Store32(base, status + 0xC, 0);
  Store32(base, status + 0x10, 0);
  std::memset(base + slots, 0, 0x20);
  Store32(base, status + 0x34, 0);
  Store32(base, status + 0x38, 0);
  uint32_t count = 0, passive = 0, active = 0;
  for (uint32_t i = kEquipSlots; i < kEquipSlotsEnd && count < 8; i += 4) {
    const uint32_t equip = EquipIn(ctx, base, status, i);
    const int32_t id = equip ? EquipAbility(base, equip) : 0;
    const uint32_t ability = id ? Find(sub_820C9AB8, ctx, base, id) : 0;
    if (ability == 0) continue;
    const uint32_t flags = Load32(base, ability + 0x14);
    bool known = false;
    if (!(flags & 0x40000000))
      for (uint32_t k = 0; k < count; ++k) known |= LoadS8(base, Load32(base, slots + k * 4) + 1) == id;
    if (known) continue;
    Store32(base, slots + count++ * 4, ability);
    ++(flags & 0x80000000 ? active : passive);
  }
  Store32(base, status + 8, count);
  Store32(base, status + 0xC, passive);
  Store32(base, status + 0x10, active);
  Call(sub_8220AE40, ctx, base, slots, count, 4, 0x820D1450);
  if (active > 0) Store32(base, status + 0x38, slots);
  if (passive > 0) Store32(base, status + 0x34, slots + active * 4);
  Store32(base, status + 0x3C, 0);
  for (uint32_t k = 0; k < count; ++k) {
    const uint32_t ability = Load32(base, slots + k * 4);
    if (!(Load32(base, ability + 0x14) & 0x10000000)) continue;
    Store32(base, status + 0x3C, ability);
    break;
  }
}
void Native_CharStatus_Ability(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  const int32_t i = ctx.r4.s32;
  Ret(ctx, i >= 0 && i < LoadS32(base, s + 8) ? Load32(base, s + 0x14 + uint32_t(i) * 4) : 0);
}
void Native_CharStatus_ActiveAbility(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  const int32_t i = ctx.r4.s32;
  Ret(ctx, i >= 0 && i < LoadS32(base, s + 0x10) ? Load32(base, Load32(base, s + 0x38) + uint32_t(i) * 4) : 0);
}
void Native_CharStatus_Skill(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  const int32_t i = ctx.r4.s32;
  Ret(ctx, i >= 0 && i < LoadS32(base, s + 0x40) ? s + 0x4C + uint32_t(i) * 16 : 0);
}
void Native_CharStatus_OwnSkill(PPCContext& ctx, u8* base) {
  Ret(ctx, SkillSlot(base, ctx.r3.u32, 0x44, 0xAC, ctx.r4.s32));
}
void Native_CharStatus_EquipSkill(PPCContext& ctx, u8* base) {
  Ret(ctx, SkillSlot(base, ctx.r3.u32, 0x48, 0xB0, ctx.r4.s32));
}

// The skills: the character's own three, each from a certain level (the hero, 233, learns them in
// the story instead), then those of the equipment. At most 6.
void BuildSkills(PPCContext& ctx, u8* base, uint32_t status) {
  const uint32_t record = RecordOf(base, status), character = CharOf(base, status);
  for (uint32_t at : {0x40u, 0x44u, 0xACu, 0x48u, 0xB0u}) Store32(base, status + at, 0);
  std::memset(base + status + 0x4C, 0, 0x60);
  int32_t ids[6];
  uint32_t own = 0, count = 0;
  auto add = [&](uint32_t first, int32_t id) {  // once in its group
    if (count < 6 && std::find(ids + first, ids + count, id) == ids + count) ids[count++] = id;
  };
  for (uint32_t i = 0; i < 3; ++i) {
    const int32_t id = LoadS32(base, character + 0x20 + i * 4);
    if (LoadS8(base, record) < LoadS8(base, character + 0x1B + i) || id <= 0) continue;
    if (Load32(base, record + 0x38) == 233 &&
        S32(Call(sub_820C8EC8, ctx, base, GlobalField(base, kTables), i + 1)) == 0)
      continue;
    add(0, id);
  }
  own = count;
  for (uint32_t i = kEquipSlots; i < kEquipSlotsEnd; i += 4) {
    const uint32_t equip = EquipIn(ctx, base, status, i);
    const int32_t id = equip ? LoadS32(base, equip + 0x18) : 0;
    if (id > 1000) add(own, id);
  }
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t skill = Find(sub_820C9B10, ctx, base, ids[i]);
    if (skill == 0) continue;
    const uint32_t n = Load32(base, status + 0x40), slot = status + 0x4C + n * 16;
    Store32(base, slot, skill);
    Store32(base, slot + 4, Find(sub_820C94F8, ctx, base, ids[i]));
    // A skill of range LV3 has the range of the character's normal attack.
    const bool as_attack = Load8(base, skill + 0x1C) == 0xFF;
    std::memcpy(base + slot + 8, base + (as_attack ? character + 0xF8 : skill + 0x1C), 6);
    const uint32_t first = status + (i < own ? 0xAC : 0xB0), total = status + (i < own ? 0x44 : 0x48);
    if (Load32(base, first) == 0) Store32(base, first, slot);
    Store32(base, total, Load32(base, total) + 1);
    Store32(base, status + 0x40, n + 1);
  }
}
void Native_CharStatus_BuildSkills(PPCContext& ctx, u8* base) { BuildSkills(ctx, base, ctx.r3.u32); }

// Counts an item as used by the player's army, or no longer.
void CountItem(PPCContext& ctx, u8* base, int32_t id, int32_t change) {
  Call(sub_820CA4F0, ctx, base, GlobalField(base, kTables) + 0x3834, uint64_t(int64_t(id)), uint64_t(int64_t(change)));
}
// Moves the character to another nation. Joining the player's army takes the equipment away, all
// but the weapon, and (the first time) gives the points back; leaving it returns the items.
void Native_CharStatus_SetNation(PPCContext& ctx, u8* base) {
  const uint32_t record = RecordOf(base, ctx.r3.u32), nation = ctx.r4.u8;
  const uint8_t old = Load8(base, record + 1);
  if ((old & 0x7Fu) == nation) return Ret(ctx, 0);
  if (nation == kPlayerArmy) {
    for (uint32_t i = kEquipSlots + 4; i < kEquipSlotsEnd; i += 4) Store32(base, record + i, 0);
    if (!(old & 0x80)) {
      for (uint32_t i = 0; i < 6; ++i) {
        Store8(base, record + 2, uint8_t(Load8(base, record + 2) + Load8(base, record + 8 + i)));
        Store8(base, record + 8 + i, 0);
      }
    }
  } else if ((old & 0x7Fu) == kPlayerArmy) {
    for (uint32_t i = kEquipSlots; i < kEquipSlotsEnd; i += 4) {
      const int32_t id = LoadS32(base, record + i);
      if (id != 0) CountItem(ctx, base, id, -1);
    }
  }
  const bool left_player = (old & 0x7Fu) == kPlayerArmy;
  Store8(base, record + 1, uint8_t((left_player ? 0x80 : 0) | (nation & 0x7F)));
  Ret(ctx, 1);
}
void Native_CharStatus_SetEquip(PPCContext& ctx, u8* base) {
  if (ctx.r4.u32 < 10) Store32(base, RecordOf(base, ctx.r3.u32) + kEquipSlots + ctx.r4.u32 * 4, ctx.r5.u32);
}
// SP given at the start of a battle by the equipment's abilities.
void Native_CharStatus_BattleStartSp(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  int32_t sp = 0;
  for (uint32_t i = kEquipSlots; i < kEquipSlotsEnd; i += 4) {
    // (Unlike the others this one also looks up slot contents of 0, which finds nothing.)
    const uint32_t equip = Find(sub_820C9C60, ctx, base, LoadS32(base, RecordOf(base, status) + i));
    const int32_t id = equip ? EquipAbility(base, equip) : 0;
    const uint32_t ability = id ? Find(sub_820C9AB8, ctx, base, id) : 0;
    if (ability != 0 && Load8(base, ability + 3) == 5) sp += LoadS16(base, ability + 0xA);
  }
  RetS(ctx, sp);
}
// In the army of a nation (1 to 11) other than the one of the CHAR table.
void Native_CharStatus_ServesOtherNation(PPCContext& ctx, u8* base) {
  const int32_t nation = Load8(base, RecordOf(base, ctx.r3.u32) + 1) & 0x7F;
  const int32_t home = LoadS8(base, CharOf(base, ctx.r3.u32) + 6);
  Ret(ctx, nation >= 1 && nation <= 11 && nation != home);
}
void Native_CharStatus_GetId(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, Load32(base, ctx.r4.u32) + 0x38)); }

// ------------------------------------------------------------------------------------------------
// Fields of the CHAR record
// ------------------------------------------------------------------------------------------------

#define SF3_FIELD(name, expression)                       \
  void Native_CharStatus_##name(PPCContext& ctx, u8* base) { \
    const uint32_t c = CharOf(base, ctx.r3.u32);          \
    ctx.r3.s64 = expression;                              \
  }
SF3_FIELD(CharId, Load16(base, c + 2))
SF3_FIELD(IsLarge, Load8(base, c + 0x84) >> 7)  // has a radius
SF3_FIELD(Order, Load16(base, c + 4))
SF3_FIELD(IsInAnyArmy, Load16(base, c + 0x36) != 0)
SF3_FIELD(Class, Load8(base, c + 8))
SF3_FIELD(Element, LoadS8(base, c + 0xE))
SF3_FIELD(BaseMove, Load8(base, c + 0xA))
SF3_FIELD(Jump, Load8(base, c + 0xB))
SF3_FIELD(DropItem1, int64_t(Load32(base, c + 0x2C)))
SF3_FIELD(DropItem2, int64_t(Load32(base, c + 0x30)))
SF3_FIELD(DropChance1, LoadS8(base, c + 0x34))
SF3_FIELD(DropChance2, LoadS8(base, c + 0x35))
SF3_FIELD(IsMelee, LoadS8(base, c))
SF3_FIELD(SeesHidden, Load8(base, c + 0x84) >> 6 & 1)
SF3_FIELD(AttackKind, LoadS8(base, c + 0xC))  // 0 physical, 1 magic
SF3_FIELD(AttackRange, int64_t(c + 0xF8))
SF3_FIELD(Ex1Range, int64_t(c + 0xFE))
SF3_FIELD(Ex2Range, int64_t(c + 0x104))
SF3_FIELD(Lv3Type, int64_t(c + 0x10A))
SF3_FIELD(Ex1Type, int64_t(c + 0x10E))
SF3_FIELD(Ex2Type, int64_t(c + 0x112))
SF3_FIELD(Bone4, int64_t(Load32(base, c + 0x78)))
SF3_FIELD(StepSound, int64_t(Load32(base, c + 0x88)))
SF3_FIELD(LandingSound, int64_t(Load32(base, c + 0x8C)))
SF3_FIELD(WinVoice, int64_t(Load32(base, c + 0xD4)))
SF3_FIELD(AvoidVoice, int64_t(Load32(base, c + 0xD8)))
SF3_FIELD(MapIcon, int64_t(Load32(base, c + 0x7C)))
SF3_FIELD(WeaponCurve, int64_t(Load32(base, c + 0x80)))
#undef SF3_FIELD

void Native_CharStatus_IsInArmyOf(PPCContext& ctx, u8* base) {
  const uint32_t nation = ctx.r4.u32 & 0x3F;
  Ret(ctx, nation < 32 ? Load16(base, CharOf(base, ctx.r3.u32) + 0x36) & (1u << nation) : 0);
}
// By attack: 3 LV3, 4 EX1, 5 EX2 (the effects' type is P or T).
void Native_CharStatus_IsEffectTypeP(PPCContext& ctx, u8* base) {
  const int32_t attack = ctx.r4.s32;
  Ret(ctx, attack >= 3 && attack <= 5 ? Load8(base, CharOf(base, ctx.r3.u32) + 0x84) >> (8 - attack) & 1 : 0);
}
void Native_CharStatus_SpecialEffect(PPCContext& ctx, u8* base) {
  const int32_t attack = ctx.r4.s32;
  Ret(ctx, attack >= 3 && attack <= 5 ? Load32(base, CharOf(base, ctx.r3.u32) + 0x6C + uint32_t(attack - 3) * 4) : 0);
}
// The effect where an attack hits: the character's own, fixed ones for specials, one per element.
void Native_CharStatus_HitEffect(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  switch (ctx.r4.s32) {
    case 1: return Ret(ctx, Load32(base, CharOf(base, status) + 0x64));
    case 2: return Ret(ctx, Load32(base, CharOf(base, status) + 0x68));
    case 3: return Ret(ctx, 600700);
    case 4: case 5: return Ret(ctx, 601500);
    case 6: {
      const int32_t element = LoadS8(base, RecordOf(base, status) + 3);
      return Ret(ctx, element < 6 ? Load32(base, 0x82001668 + uint32_t(element) * 4) : 0);
    }
    default: return Ret(ctx, 0);
  }
}
// The CHAR.CP5 sounds of an attack: attack, hit, and three voices for each special attack.
void Native_CharStatus_AttackSound(PPCContext& ctx, u8* base) {
  const uint32_t c = CharOf(base, ctx.r3.u32);
  switch (ctx.r4.s32) {
    case 1: case 2: return Ret(ctx, Load32(base, c + 0x90));
    case 3: return Ret(ctx, Load32(base, c + 0xA4));
    case 4: return Ret(ctx, Load32(base, c + 0xB8));
    case 5: return Ret(ctx, Load32(base, c + 0xCC));
    default: return Ret(ctx, 0);
  }
}
void Native_CharStatus_HitSound(PPCContext& ctx, u8* base) {
  const uint32_t c = CharOf(base, ctx.r3.u32);
  switch (ctx.r4.s32) {
    case 1: case 2: return Ret(ctx, Load32(base, c + 0x94));
    case 3: return Ret(ctx, Load32(base, c + 0xA8));
    case 4: return Ret(ctx, Load32(base, c + 0xBC));
    case 5: return Ret(ctx, Load32(base, c + 0xD0));
    case 6: return Ret(ctx, 5010047);
    default: return Ret(ctx, 0);
  }
}
void Native_CharStatus_AttackVoice(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const int32_t attack = ctx.r4.s32;
  const uint32_t which = uint32_t(Random(ctx, base, 3)) * 4;
  const uint32_t first = attack == 3 ? 0x98 : attack == 4 ? 0xAC : attack == 5 ? 0xC0 : 0;
  Ret(ctx, first ? Load32(base, CharOf(base, status) + first + which) : 0);
}
void Native_CharStatus_SpecialVoice(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const uint32_t which = uint32_t(Random(ctx, base, 3)) * 4;
  Ret(ctx, Load32(base, CharOf(base, status) + 0xDC + which));
}

// ------------------------------------------------------------------------------------------------
// Stats
// ------------------------------------------------------------------------------------------------

// Adds a field over all equipment.
template <typename Load>
int32_t EquipSum(PPCContext& ctx, u8* base, uint32_t status, Load load, uint32_t field) {
  int32_t sum = 0;
  for (uint32_t i = kEquipSlots; i < kEquipSlotsEnd; i += 4)
    if (const uint32_t equip = EquipIn(ctx, base, status, i)) sum += load(base, equip + field);
  return sum;
}
int32_t OwnAttribute(const u8* base, uint32_t status, uint32_t i) {
  return LoadS8(base, CharOf(base, status) + 0xF + i) + LoadS8(base, RecordOf(base, status) + 8 + i);
}
int32_t Attribute(PPCContext& ctx, u8* base, uint32_t status, uint32_t i) {
  return EquipSum(ctx, base, status, LoadS8, 0x1C + i) + OwnAttribute(base, status, i);
}
int32_t Level(const u8* base, uint32_t status) { return LoadS8(base, RecordOf(base, status)); }
enum : uint32_t { kStrength, kStamina, kWisdom, kWillPower, kSpeed, kFortune };

// CP, the cost of taking the character along: the CHAR table's plus the level.
void Native_CharStatus_Cost(PPCContext& ctx, u8* base) {
  RetS(ctx, LoadS8(base, CharOf(base, ctx.r3.u32) + 0xD) + Level(base, ctx.r3.u32));
}
void Native_CharStatus_EquipMove(PPCContext& ctx, u8* base) { RetS(ctx, EquipSum(ctx, base, ctx.r3.u32, LoadS8, 5)); }
void Native_CharStatus_EquipResistance(PPCContext& ctx, u8* base) {
  RetS(ctx, EquipSum(ctx, base, ctx.r3.u32, LoadS8, 0x22 + ctx.r4.u32));
}
void Native_CharStatus_Resistance(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32, i = ctx.r4.u32;
  const int32_t sum = EquipSum(ctx, base, status, LoadS8, 0x22 + i) + LoadS8(base, CharOf(base, status) + 0x15 + i);
  RetS(ctx, std::clamp(sum, -100, 100));
}
void Native_CharStatus_EquipAttribute(PPCContext& ctx, u8* base) {
  RetS(ctx, EquipSum(ctx, base, ctx.r3.u32, LoadS8, 0x1C + ctx.r4.u32));
}
void Native_CharStatus_OwnAttribute(PPCContext& ctx, u8* base) {
  RetS(ctx, OwnAttribute(base, ctx.r3.u32, ctx.r4.u32));
}
void Native_CharStatus_Attribute(PPCContext& ctx, u8* base) {
  RetS(ctx, Attribute(ctx, base, ctx.r3.u32, ctx.r4.u32));
}
#define SF3_EQUIP_SUM(name, field) \
  void Native_CharStatus_##name(PPCContext& ctx, u8* base) { RetS(ctx, EquipSum(ctx, base, ctx.r3.u32, LoadS16, field)); }
SF3_EQUIP_SUM(EquipHp, 6)
SF3_EQUIP_SUM(EquipSp, 8)
SF3_EQUIP_SUM(EquipAttack, 0xA)
SF3_EQUIP_SUM(EquipMagicAttack, 0xC)
SF3_EQUIP_SUM(EquipDefense, 0xE)
SF3_EQUIP_SUM(EquipMagicDefense, 0x10)
#undef SF3_EQUIP_SUM

// One more tile with a speed above 25.
void Native_CharStatus_Move(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const int32_t move = EquipSum(ctx, base, status, LoadS8, 5) + LoadS8(base, CharOf(base, status) + 0xA);
  RetS(ctx, move + (Attribute(ctx, base, status, kSpeed) > 25));
}
// CHAR.CP3's HP + 60 for each stamina + 40 to 55 for each level, depending on the job + equipment.
void Native_CharStatus_MaxHp(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32, character = CharOf(base, status);
  const int32_t stamina = Attribute(ctx, base, status, kStamina), equip = EquipSum(ctx, base, status, LoadS16, 6);
  const int32_t per_level = LoadS8(base, 0x825C0178 + uint32_t(LoadS8(base, character + 7)));
  RetS(ctx, equip + per_level * Level(base, status) + LoadS16(base, character + 0x38) + stamina * 60);
}
// CHAR.CP3's SP + 400 * (1 - (1 - level%)^2) + 8 for each will + equipment; 900 at most.
void Native_CharStatus_MaxSp(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const uint32_t status = ctx.r3.u32;
  const float rest = NegMulSub(float(Level(base, status)), 0.01f, 1.0f);
  const int32_t will = Attribute(ctx, base, status, kWillPower), equip = EquipSum(ctx, base, status, LoadS16, 8);
  const int32_t growth = ToInt(Mul(NegMulSub(rest, rest, 1.0f), -400.1f));
  RetS(ctx, std::min(equip + LoadS16(base, CharOf(base, status) + 0x3A) - growth + will * 8, 900));
}
// 4 * strength + 2 * level + equipment
void Native_CharStatus_Attack(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const int32_t strength = Attribute(ctx, base, status, kStrength);
  RetF(ctx, float(EquipSum(ctx, base, status, LoadS16, 0xA) + (strength * 2 + Level(base, status)) * 2));
}
// 2 * (stamina + level) + equipment
void Native_CharStatus_Defense(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const int32_t stamina = Attribute(ctx, base, status, kStamina);
  RetF(ctx, float(EquipSum(ctx, base, status, LoadS16, 0xE) + (stamina + Level(base, status)) * 2));
}
// 3 * attribute + 1.5 * level + equipment
float MagicStat(PPCContext& ctx, u8* base, uint32_t status, uint32_t attribute, uint32_t field) {
  const float value = float(Attribute(ctx, base, status, attribute));
  const float equip = float(EquipSum(ctx, base, status, LoadS16, field));
  return MulAdd(value, 3.0f, MulAdd(float(Level(base, status)), 1.5f, equip));
}
void Native_CharStatus_MagicAttack(PPCContext& ctx, u8* base) {
  RetF(ctx, MagicStat(ctx, base, ctx.r3.u32, kWisdom, 0xC));
}
void Native_CharStatus_MagicDefense(PPCContext& ctx, u8* base) {
  RetF(ctx, MagicStat(ctx, base, ctx.r3.u32, kWillPower, 0x10));
}
// 1.5 * speed + 0.5 * luck
void Native_CharStatus_Accuracy(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const int32_t luck = Attribute(ctx, base, status, kFortune), speed = Attribute(ctx, base, status, kSpeed);
  RetF(ctx, float(std::fma(double(luck), 0.5, double(Mul(float(speed), 1.5f)))));
}
// speed + luck
void Native_CharStatus_Evasion(PPCContext& ctx, u8* base) {
  const uint32_t status = ctx.r3.u32;
  const int32_t luck = Attribute(ctx, base, status, kFortune);
  RetF(ctx, float(Attribute(ctx, base, status, kSpeed) + luck));
}

// ------------------------------------------------------------------------------------------------
// Spending points
// ------------------------------------------------------------------------------------------------

bool SpendPoint(u8* base, uint32_t status, uint32_t i) {
  const uint32_t record = RecordOf(base, status);
  if (Load8(base, record + 2) == 0 || OwnAttribute(base, status, i) >= kMaxAttribute) return false;
  Store8(base, record + 8 + i, uint8_t(Load8(base, record + 8 + i) + 1));
  Store8(base, record + 2, uint8_t(Load8(base, record + 2) - 1));
  return true;
}
void Native_CharStatus_SpendPoint(PPCContext& ctx, u8* base) { Ret(ctx, SpendPoint(base, ctx.r3.u32, ctx.r4.u32)); }

// Divides by the sum, leaving out what is not positive.
void Normalize(float (&values)[6]) {
  float sum = 0;
  for (float v : values)
    if (v > 0) sum = v + sum;
  if (!(sum > 0)) return;
  for (float& v : values)
    if (v > 0) v /= sum;
}
// An index with a chance in proportion to its weight, or -1.
int32_t PickWeighted(PPCContext& ctx, u8* base, const int32_t (&weights)[6]) {
  int32_t sum = 0;
  for (int32_t w : weights) sum += w;
  if (sum <= 0) return -1;
  int32_t roll = Random(ctx, base, sum);
  for (int32_t i = 0; i < 6; ++i)
    if (weights[i] > 0 && (roll -= weights[i]) < 0) return i;
  return -1;
}
// Computer characters spend their points at random, drawn towards the shares of the attributes their
// job should have (825C01A0). The secondary attack attribute is limited by the skills that use it.
void SpendPointsByClass(PPCContext& ctx, u8* base, uint32_t status) {
  const uint32_t record = RecordOf(base, status), character = CharOf(base, status);
  float physical = 0, magic = 0;
  for (int32_t i = 0; i < LoadS32(base, status + 0x40); ++i) {
    const uint32_t skill = Load32(base, status + 0x4C + uint32_t(i) * 16);
    if (Load8(base, skill + 5) == 7 && LoadS16(base, skill + 0xC) <= 0) continue;
    switch (Load8(base, skill + 4)) {
      case 0: physical += 0.04f; break;
      case 1: magic += 0.04f; break;
      case 2: physical += 0.02f; magic += 0.02f; break;
    }
  }
  physical = std::min(physical, 0.1f);
  magic = std::min(magic, 0.1f);
  while (Load8(base, record + 2) != 0) {
    float shares[6], goals[6];
    const uint32_t job = 0x825C01A0 + uint32_t(LoadS8(base, character + 7) * 0x18);
    for (uint32_t i = 0; i < 6; ++i) {
      shares[i] = float(OwnAttribute(base, status, i));
      goals[i] = LoadF32(base, job + i * 4);
    }
    Normalize(shares);
    if (Load8(base, character + 0xC) == 0) goals[kWisdom] = std::min(goals[kWisdom], magic);
    else goals[kStrength] = std::min(goals[kStrength], physical);
    Normalize(goals);
    int32_t weights[6] = {};
    bool room = false, weighted = false;
    for (uint32_t i = 0; i < 6; ++i) {
      if (OwnAttribute(base, status, i) >= kMaxAttribute) continue;
      room = true;
      const float weight = MulAdd(goals[i] - shares[i], 3.0f, goals[i]);
      if (!(weight > 0)) continue;
      weights[i] = std::max(ToInt(Mul(weight, 100.0f)), 1);
      weighted = true;
    }
    if (!room) return;
    if (!weighted)
      for (uint32_t i = 0; i < 6; ++i)
        if (OwnAttribute(base, status, i) < kMaxAttribute) weights[i] = 1;
    const int32_t pick = PickWeighted(ctx, base, weights);
    if (pick >= 0) SpendPoint(base, status, uint32_t(pick));
  }
}
void Native_CharStatus_SpendPointsByClass(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  SpendPointsByClass(ctx, base, ctx.r3.u32);
}

// Applies a row of the level-up tables (MISC\210000x.UTF): a random number of levels, the weapon's
// element and level, and up to nine other pieces of equipment.
void Native_CharStatus_ApplyLevelUp(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const uint32_t status = ctx.r3.u32, row = ctx.r4.u32;
  const uint32_t record = RecordOf(base, status), character = CharOf(base, status);
  const int32_t least = LoadS8(base, row + 4), most = LoadS8(base, row + 5);
  const int32_t levels = Random(ctx, base, most - least + 1) + least;
  if (levels > 0) AddLevels(base, status, levels);
  const int32_t element = LoadS8(base, row + 7);
  if (element >= 0 && element <= 6) Store8(base, record + 3, uint8_t(element));
  // A weapon's id ends in its level and a 0.
  const int32_t weapon_level = LoadS8(base, row + 6);
  if (weapon_level > LoadS32(base, record + kEquipSlots) / 10 % 10) {
    const int32_t weapon = (LoadS32(base, character + 0x60) / 100 * 10 + std::clamp(weapon_level, 0, 9)) * 10;
    Store32(base, record + kEquipSlots, uint32_t(weapon));
  }
  for (uint32_t i = kEquipSlots + 4; i < kEquipSlotsEnd; i += 4) {
    const int32_t id = LoadS32(base, row + i - 0xC);
    if (id <= 0) continue;
    if ((Load8(base, record + 1) & 0x7F) == kPlayerArmy) {
      const int32_t old = LoadS32(base, record + i);
      if (old > 0) CountItem(ctx, base, old, -1);
      CountItem(ctx, base, id, 1);
    }
    Store32(base, record + i, uint32_t(id));
  }
  if (levels > 0) {
    BuildSkills(ctx, base, status);
    SpendPointsByClass(ctx, base, status);
  }
}

// ================================================================================================
// Check (SF3_NATIVE_RULES=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Result { Int, Float, Void };
// The memory a function writes: the status object at r3 and its record, a status being attached to
// the record at r5, a vector at r3, a word, or the 40-byte result of an attack.
enum class Output { None, Status, Attach, Vector, WordR4, WordR6, ResultR6, ResultR7, ResultR8, ResultR9 };
struct Rule {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_RULE(name, symbol, result, output) \
  {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Rule kRules[] = {
#include "sites/retail/rules_sites.h"
};
#undef SF3_RULE
#define SF3_RULE(name, symbol, result, output) kRule_##name,
enum RuleIndex {
#include "sites/retail/rules_sites.h"
};
#undef SF3_RULE

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_RULES");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 rules] stats and combat rules: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_RULES=check)"
                                    : "recompiled originals (SF3_NATIVE_RULES=off)");
    return m;
  }();
  return mode;
}
// While a check runs one version, the functions it calls are of that version too.
enum class Side { kNone, kOriginal, kNative };
thread_local Side t_side = Side::kNone;

struct Range {
  uint32_t at, size;
};
std::atomic<uint32_t> g_calls[std::size(kRules)];
std::atomic<int> g_cases{0}, g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 rules] {} differs: {}", name, what);
}

// Runs the native version, puts the memory back, then runs the original and compares.
void Compare(const Rule& rule, PPCContext& ctx, u8* base, std::vector<Range> ranges) {
  ranges.push_back({kRandomState, kRandomStateSize});
  // The numbers of items in use (820CAA18 changes them).
  if (const uint32_t state = GlobalField(base, kGameState)) ranges.push_back({state + 0x14A8, 0x690});
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  rule.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const uint64_t n1 = ctx.f1.u64;
  const uint32_t sp = ctx.r1.u32;
  const u8* from = before.data();
  for (const Range& r : ranges) {
    native.insert(native.end(), base + r.at, base + r.at + r.size);
    std::memcpy(base + r.at, from, r.size);
    from += r.size;
  }
  ctx = args;
  t_side = Side::kOriginal;
  rule.original(ctx, base);
  t_side = Side::kNone;
  if (rule.result == Result::Int && ctx.r3.u32 != n3)
    Fail(rule.name, std::format("r3 is {:08X}, native {:08X}", ctx.r3.u32, n3));
  if (rule.result == Result::Float && ctx.f1.u64 != n1)
    Fail(rule.name, std::format("f1 is {}, native {}", ctx.f1.f64, std::bit_cast<double>(n1)));
  if (sp != args.r1.u32) Fail(rule.name, "the stack pointer moved");
  const u8* expected = native.data();
  for (const Range& r : ranges) {
    for (uint32_t i = 0; i < r.size; ++i) {
      if (base[r.at + i] == expected[i]) continue;
      Fail(rule.name, std::format("memory at {:08X}+{:X} is {:02X}, native {:02X}", r.at, i, base[r.at + i], expected[i]));
      return;
    }
    expected += r.size;
  }
}

std::vector<Range> OutputsOf(const Rule& rule, const PPCContext& ctx, const u8* base) {
  const auto word = [](uint32_t at) { return at ? std::vector<Range>{{at, 4}} : std::vector<Range>{}; };
  switch (rule.output) {
    case Output::None: return {};
    case Output::Status: return {{ctx.r3.u32, 0xB8}, {Load32(base, ctx.r3.u32), 0x3C}};
    case Output::Attach: return {{ctx.r3.u32, 0xB8}, {ctx.r5.u32, 0x3C}};
    case Output::Vector: return {{ctx.r3.u32, 12}};
    case Output::WordR4: return word(ctx.r4.u32);
    case Output::WordR6: return word(ctx.r6.u32);
    case Output::ResultR6: return {{ctx.r6.u32, 0x40}};
    case Output::ResultR7: return {{ctx.r7.u32, 0x40}};
    case Output::ResultR8: return {{ctx.r8.u32, 0x40}};
    case Output::ResultR9: return {{ctx.r9.u32, 0x40}};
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
  float Real(float a, float b) { return a + (b - a) * float(Next() % 100000) / 100000.0f; }
};

// The ids of a loaded table whose records start with a 32-bit id.
std::vector<int32_t> IdsOf(const u8* base, uint32_t field) {
  std::vector<int32_t> ids;
  const uint32_t table = GlobalField(base, field);
  if (table == 0) return ids;
  const uint32_t v = table + Load32(base, Load32(base, table + 4) + 4);
  const uint32_t size = Load32(base, v + 8), count = Load32(base, v + 0xC), data = Load32(base, v + 0x10);
  for (uint32_t i = 0; data != 0 && i < count; ++i) ids.push_back(LoadS32(base, data + i * size));
  return ids;
}

// These read the morale of the running battle.
bool NeedsBattle(size_t rule) {
  return rule == kRule_Rules_CriticalChance || rule == kRule_Rules_AttackResult || rule == kRule_Rules_ActionResult;
}

// Every function on random characters, with real skills and equipment. Runs twice: when the tables
// are loaded, and in the first battle for the functions that need one. (The battle's objects must
// not be replaced by test ones: the main thread uses them while another one loads.)
void SelfTest(PPCContext& ctx, u8* base, bool in_battle, const std::vector<int32_t>& equips, const std::vector<int32_t>& skills) {
  const PPCContext saved = ctx;
  constexpr uint32_t kRegion = 0x2000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const char* seed = std::getenv("SF3_RULES_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  const uint32_t units[2] = {R, R + 0x400}, status[2] = {R + 0x800, R + 0x900}, records[2] = {R + 0xA00, R + 0xA40},
                 chars[2] = {R + 0xB00, R + 0xC40}, own_skills = R + 0xD80, out = R + 0xE40, type = R + 0xE90,
                 row = R + 0xEC0;
  const uint32_t morale = in_battle ? Load32(base, Load32(base, Load32(base, kBattle) + 0xC) + 0x8E0) + 0x94 : 0;
  const uint16_t morale_before = in_battle ? Load16(base, morale) : 0;
  auto equip_id = [&]() -> uint32_t {
    if (rng.Chance(40)) return 0;
    if (rng.Chance(5)) return rng.Next() % 200000;
    return uint32_t(equips[rng.Next() % equips.size()]);
  };
  auto bytes = [&](uint32_t at, uint32_t n, int32_t a, int32_t b) {
    for (uint32_t i = 0; i < n; ++i) Store8(base, at + i, uint8_t(rng.Between(a, b)));
  };
  auto words = [&](uint32_t at, uint32_t n, int32_t a, int32_t b) {
    for (uint32_t i = 0; i < n; ++i) Store32(base, at + i * 4, uint32_t(rng.Between(a, b)));
  };
  auto fill = [&] {
    for (uint32_t i = 0; i < kRegion; i += 4) Store32(base, R + i, rng.Next());
    for (uint32_t k = 0; k < 4; ++k) {  // skills
      const uint32_t s = own_skills + k * 0x24;
      bytes(s + 4, 1, 0, rng.Chance(95) ? 2 : 4);
      bytes(s + 5, 1, 0, 7);
      bytes(s + 7, 1, 0, 1);
      bytes(s + 9, 1, 0, 16);
      bytes(s + 0xA, 1, 0, rng.Chance(50) ? 0 : 60);
      Store16(base, s + 0xC, uint16_t(rng.Between(-5, 400)));
      Store16(base, s + 0x18, uint16_t(rng.Between(0, 5)));
      bytes(s + 0x1B, 1, 0, 1);
    }
    for (int k = 0; k < 2; ++k) {
      const uint32_t u = units[k], s = status[k], r = records[k], c = chars[k];
      Store32(base, u + kStatus, s);
      words(u + kSide, 1, 1, 2);
      bytes(u + 0x4C, 2, 0, 3);
      Store16(base, u + kTileHeight, uint16_t(rng.Between(0, 1)));
      words(u + 0x74, 1, 0, rng.Chance(50) ? 0x25 : 0x5C);
      words(u + 0x78, 1, 0, 0x1F);
      for (uint32_t at : {0x19Eu, 0x1A0u, 0x1A1u}) bytes(u + at, 1, 0, rng.Chance(30));
      for (uint32_t i = 0; i < 3; ++i) Store32(base, u + 0x1B0 + i * 4, rng.Next() & rng.Next() & rng.Next());
      if (rng.Chance(30)) std::memset(base + u + 0x1B0, 0, 12);
      if (rng.Chance(50)) Store8(base, u + kImmunity, 0);
      words(u + kResistance, 6, -100, 100);
      words(u + 0x260, 6, 1, 99);
      words(u + kMaxHp, 1, 1, rng.Chance(90) ? 20000 : 90000000);
      for (uint32_t at : {kAttack, kMagicAttack, kMainAttack}) StoreF32(base, u + at, rng.Real(0, 2000));
      for (uint32_t at : {kDamageTaken, kMagicDamageTaken}) StoreF32(base, u + at, rng.Real(0, 1));
      for (uint32_t at : {kAccuracy, kEvasion}) StoreF32(base, u + at, rng.Real(0, rng.Chance(90) ? 120 : 400));
      words(u + kAilment, 1, 0, 4);
      words(u + kCombo, 1, 0, rng.Chance(50) ? 0 : 40);

      Store32(base, s, r);
      Store32(base, s + 4, c);
      words(s + 8, 3, 0, 8);
      Store32(base, s + 0x34, s + 0x14);
      Store32(base, s + 0x38, s + 0x14);
      words(s + 0x40, 1, 0, 6);
      words(s + 0x44, 2, 0, 3);
      for (uint32_t i = 0; i < 6; ++i) Store32(base, s + 0x4C + i * 16, own_skills + uint32_t(rng.Between(0, 3)) * 0x24);
      Store32(base, s + 0xAC, s + 0x4C);
      Store32(base, s + 0xB0, s + 0x7C);

      bytes(r, 1, rng.Chance(90) ? 1 : -2, 99);
      bytes(r + 1, 1, 0, 13);
      if (rng.Chance(30)) Store8(base, r + 1, uint8_t(rng.Chance(50) ? 0x8C : 0x0C));
      bytes(r + 2, 1, 0, rng.Chance(80) ? 30 : 99);
      bytes(r + 3, 1, 0, 6);
      words(r + 4, 1, 0, rng.Chance(80) ? 3000 : 120000);
      bytes(r + 8, 6, 0, rng.Chance(80) ? 12 : 45);
      for (uint32_t i = kEquipSlots; i < kEquipSlotsEnd; i += 4) Store32(base, r + i, equip_id());
      Store32(base, r + 0x38, rng.Chance(20) ? 233 : uint32_t(rng.Between(1, 400)));

      bytes(c, 2, 0, 1);
      bytes(c + 6, 1, 0, 13);
      bytes(c + 7, 1, 0, 5);
      bytes(c + 0xC, 1, 0, 1);
      bytes(c + 0xE, 1, 0, 6);
      bytes(c + 0xF, 6, 1, rng.Chance(80) ? 20 : 55);
      bytes(c + 0x1B, 3, 0, 60);
      for (uint32_t i = 0; i < 3; ++i)
        Store32(base, c + 0x20 + i * 4, rng.Chance(30) ? 0 : uint32_t(skills[rng.Next() % skills.size()]));
      words(c + 0x30, 1, 0, 1);
      if (rng.Chance(20)) Store16(base, c + 0x36, 0);
      words(c + 0x60, 1, 100000, 130000);
      for (uint32_t i = 0; i < 3; ++i) {
        Store16(base, c + 0x10A + i * 4, uint16_t(rng.Between(0, 5)));
        bytes(c + 0x10D + i * 4, 1, 0, 1);
      }
    }
    Store16(base, type, uint16_t(rng.Between(0, 5)));
    bytes(type + 3, 1, 0, 1);
    Store32(base, out, rng.Chance(70) ? 0 : rng.Next() & 0x7F000000);
    bytes(row + 4, 1, 0, 8);
    Store8(base, row + 5, uint8_t(Load8(base, row + 4) + rng.Between(0, 5)));
    bytes(row + 6, 1, -1, 11);
    bytes(row + 7, 1, -2, 8);
    for (uint32_t i = 8; i < 0x2C; i += 4) Store32(base, row + i, equip_id());
  };

  for (int round = 0; round < (in_battle ? 10000 : 1500); ++round) {
    for (size_t i = 0; i < std::size(kRules); ++i) {
      if (NeedsBattle(i) != in_battle) continue;
      if (i % 16 == 0 || in_battle) fill();
      const Rule& rule = kRules[i];
      const bool swap = rng.Chance(50);
      ctx.r3.u64 = status[0];
      ctx.r4.s64 = rng.Between(0, 5);
      switch (i) {
        case kRule_Grid8_ToOrder: case kRule_Grid8_FromOrder: ctx.r3.s64 = rng.Between(0, 7); break;
        case kRule_BattleUnit_CanBeLaunched: case kRule_BattleUnit_CanBeKnockedDown: case kRule_BattleUnit_CanBePushed:
          ctx.r3.u64 = units[swap];
          break;
        case kRule_Tile_DirectionTo:
          ctx.r3.u64 = out;
          ctx.r4.u64 = units[0] + 0x4C;
          ctx.r5.u64 = units[1] + 0x4C;
          break;
        case kRule_Rules_ExpForLevel: case kRule_Rules_LevelsForExp: case kRule_Rules_RankBonus:
        case kRule_Rules_PercentOf:
          ctx.r4.s64 = rng.Between(-2, 105);
          ctx.r5.s64 = rng.Between(-2000, 99999);
          ctx.r6.u64 = swap ? out : 0;
          break;
        case kRule_CharStatus_Attach: case kRule_CharStatus_AttachWithId:
          ctx.r4.u64 = chars[1];
          ctx.r5.u64 = records[1];
          ctx.r6.u64 = rng.Next();
          break;
        case kRule_CharStatus_AddLevels: ctx.r4.s64 = rng.Between(-2, 120); break;
        case kRule_CharStatus_AddExp: ctx.r4.s64 = rng.Between(-100000, 100000); break;
        case kRule_CharStatus_LevelsGained: ctx.r4.u64 = out; break;
        case kRule_Ability_CompareActive:
          Store32(base, out, units[0]);
          Store32(base, out + 4, units[1]);
          ctx.r3.u64 = out;
          ctx.r4.u64 = out + 4;
          break;
        case kRule_CharStatus_SetNation: ctx.r4.s64 = rng.Chance(40) ? 12 : rng.Between(0, 13); break;
        case kRule_CharStatus_SetEquip:
          ctx.r4.s64 = rng.Between(-2, 12);
          ctx.r5.u64 = rng.Next();
          break;
        case kRule_CharStatus_IsInArmyOf: ctx.r4.s64 = rng.Between(0, 66); break;
        case kRule_CharStatus_ApplyLevelUp: ctx.r4.u64 = row; break;
        case kRule_CharStatus_GetId: ctx.r4.u64 = status[1]; break;
        default:
          if (i < kRule_CharStatus_Attach) {  // attacker, target
            ctx.r3.u64 = 0;
            ctx.r4.u64 = units[swap];
            ctx.r5.u64 = units[!swap];
            ctx.r6.s64 = rng.Between(0, 14);
            ctx.r7.s64 = rng.Between(0, 2);
            ctx.r8.s64 = rng.Between(0, 1);
            ctx.r9.u64 = out;
            if (i == kRule_Rules_HitChance) {
              ctx.f1.f64 = rng.Real(0.8f, 1.0f);
              ctx.r7.s64 = 9;
            }
            if (i == kRule_Rules_AttackHitChance || i == kRule_Rules_AttackResult) ctx.r6.s64 = rng.Between(0, 7);
            if (i == kRule_Rules_HealAmount) ctx.r6.s64 = rng.Between(0, 300);
            if (i == kRule_Rules_ApplyAttackType) ctx.r6.u64 = type;
            if (i == kRule_Rules_SkillResult) ctx.r6.u64 = own_skills;
            if (i == kRule_Rules_PlainAttackResult) ctx.r6.u64 = out;
            if (rule.output == Output::ResultR7) ctx.r7.u64 = out;
            if (rule.output == Output::ResultR8) {
              ctx.r7.s64 = rng.Between(0, 1);
              ctx.r8.u64 = out;
            }
          } else {
            ctx.r4.s64 = rng.Chance(80) ? rng.Between(0, 5) : rng.Between(-1, 9);
            if (i >= kRule_CharStatus_Cost) ctx.r4.s64 = rng.Between(0, 5);
          }
      }
      if (in_battle) Store16(base, morale, uint16_t(rng.Between(0, 110)));
      Compare(rule, ctx, base, {{R, kRegion}});
      ++g_cases;
    }
  }
  if (in_battle) Store16(base, morale, morale_before);
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 rules] self-test{}: {} cases, {} differ", in_battle ? " in battle" : "", g_cases.exchange(0), g_failures.load());
}

void MaybeSelfTest(PPCContext& ctx, u8* base, size_t rule) {
  static std::atomic<bool> done[2] = {false, false};
  const bool in_battle = NeedsBattle(rule);
  if (done[in_battle] || t_side != Side::kNone || GlobalField(base, kGameState) == 0 || GlobalField(base, kTables) == 0 ||
      GlobalField(base, kSkillTextTable) == 0 || GlobalField(base, kAbilityTable) == 0 ||
      GlobalField(base, kItemTable) == 0)
    return;
  const std::vector<int32_t> equips = IdsOf(base, kEquipTable), skills = IdsOf(base, kSkillTable);
  if (equips.empty() || skills.empty() || done[in_battle].exchange(true)) return;
  SelfTest(ctx, base, in_battle, equips, skills);
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Rule& rule = kRules[index];
  if (t_side == Side::kNative) return rule.native(ctx, base);
  if (t_side == Side::kOriginal) return rule.original(ctx, base);
  MaybeSelfTest(ctx, base, index);
  Compare(rule, ctx, base, OutputsOf(rule, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 rules] first checked call: {}", rule.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 rules] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

namespace sf3::rules {
AttackForecast ForecastAttack(PPCContext& ctx, uint8_t* base, uint32_t attacker, uint32_t target, int32_t attack) {
  AttackForecast f;
  if (attack < 1 || attack > 3) return f;
  const bool guards = Condition(base, target, 6) && Is(sub_8211EFF0, ctx, base, target);
  const bool never_misses = Condition(base, attacker, 0x0A);
  f.guarded = guards && !never_misses;
  f.chance = f.guarded ? 0 : never_misses ? 100 : AttackHitChance(ctx, base, attacker, target, attack);
  const AttackParts parts = AttackDamage(ctx, base, attacker, target, attack, false);
  f.damage = std::max(ToInt(parts.damage), 0);
  f.critical = parts.critical;
  f.critical_damage = std::max(ToInt(Mul(parts.damage, 1.5f)), 0);
  f.element_chance = parts.element_chance;
  if (f.element_chance != 0)
    f.element_damage = std::max(ToInt(AttackDamage(ctx, base, attacker, target, 6, false).damage), 0);
  f.dodge = DodgeChance(base, target);
  return f;
}
}  // namespace sf3::rules

// Each hook logs the first native call, to show which ones a session reached.
#define SF3_RULE(name, symbol, result, output)                                      \
  REX_HOOK_RAW(symbol) {                                                            \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kRule_##name, ctx, base);              \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 rules] first call: " #name);      \
    Native_##name(ctx, base);                                                       \
  }
#include "sites/retail/rules_sites.h"

#endif  // SF3_RETAIL
