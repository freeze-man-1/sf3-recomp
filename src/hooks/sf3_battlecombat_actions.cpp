// sf3 - carrying out attacks, skills and abilities in battle, native (retail build). The list is
// src/sites/retail/battlecombat_actions_sites.h; hooks and check are in sf3_battlecombat.cpp.
//
// The battle object ([825E1FC4] +C) starts with the attack being carried out, which is why the
// functions here take "attack" or "battle" for the same address:
//   +0 flags (AttackFlag)   +4 experience earned by side 1   +8 number of items won, +C up to 32 item ids
//   +8C attacker   +90 action (6: a delayed hit)   +94 mode (0: the acting unit's normal action, 1: it
//   keeps its turn, 2: no waiting condition afterwards)   +A0 the attack's direction, a vector
//   +B0 number of entries, +C0 the entries, one per target, 0x50 bytes: what Rules_ActionResult rolled
//        +0 flags (EntryFlag)   +4 damage (float)   +10 push vector   +20 reaction (Reaction)
//        +40 the target, a unit or a map object
// and goes on with the turns and the score:
//   +8E0 the battle's record in the save:
//        +92 turn   +94 morale (0 to 150, side 1's view)   +96 leader points   +98 hero gauge
//        +9A, +9C kills of the two kinds of enemy   +9E allies lost   +A2 bonus score
//        +A8 longest streak of hits on one unit   +AC longest combo   +B0 most damage in a combo
//   +8E4 the acting unit   +8EC its index in the order   +8F0 number of units in the order
//   +8F4 the order: this round's units, then as many of the next round
//   +9F4 party units, listed at +9FC   +9F8 the same without the hero, at +A14   +A2C the hero (0xE9)
//   +A38 hits and +A3C damage of the running combo   +A40 flags (TurnFlag)
//
// Units (0x310 bytes, sf3_units.cpp) and map objects (0x130 bytes) start alike:
//   +4 HP   +8 it was hit   +10 position   +20 direction   +30 state (0 on the map and active,
//   StateFlag)   +40 kind (1 unit, 2 map object)   +44 side   +4C tile x, y (bytes)   +4E height
// A map object has its type at +74 (0 a chest) and three items at +110.
//
// How an attack runs: BattleAttack_Start rolls the result for each target (BattleAttack_AddTarget).
// When the blow lands, BattleAttack_Finish applies every entry (BattleAttack_ApplyHit): damage
// (BattleAttack_DealDamage), what the action does besides, and the defeat (BattleAttack_CheckDefeat), which
// a unit that is pushed away gets only after its flight. Skills apply theirs with BattleSkill_ApplyHit
// from their script. A unit that flies into something hurts both (BattleAttack_CollisionDamage), an
// exploding object its four neighbours (BattleAttack_ObjectBlast).
//
// Turns: TurnOrder_Collect lists and sorts the units, Battle_NextActor goes through the list and starts
// the rounds. A bonus turn, paid with leader points, puts another unit in between.
//
// leafgen: calls only.

#ifdef SF3_RETAIL

#include <cmath>
#include <cstdint>

#include "sf3_trace.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820C76A8)  // shakes the camera (camera, strength, seconds, rate)
SF3_GUEST(sub_820C8A00)  // the party's size (party)
SF3_GUEST(sub_820C8A28)  // a party member's character id (party, index)
SF3_GUEST(sub_820C9A28)  // a character's record in the party (party, character id)
SF3_GUEST(sub_820CB220)  // TableRecords_At
SF3_GUEST(sub_820CB378)  // IdValueList_Find
SF3_GUEST(sub_820CCA80)  // ends an effect (effect, 0)
SF3_GUEST(sub_820CFDD0)  // BattleUnit_CanBePushed
SF3_GUEST(sub_820CFE28)  // Tile_DirectionTo
SF3_GUEST(sub_820D0118)  // Rules_ApplyAttackType
SF3_GUEST(sub_820D0A08)  // Rules_ApplyActionType
SF3_GUEST(sub_820D1218)  // Rules_ActionResult
SF3_GUEST(sub_820E08D0)  // the markers over the units (battle's objects)
SF3_GUEST(sub_820E8200)  // the HUD's morale
SF3_GUEST(sub_820E8338)  // the HUD's turn number
SF3_GUEST(sub_820E8350)  // the HUD's order bar: units from the acting one on (units, count, index)
SF3_GUEST(sub_820E83B0)  // the HUD's order bar: both rounds (this one, count, the next one, count)
SF3_GUEST(sub_820E85B0)  // the HUD's combo hits
SF3_GUEST(sub_820E85C8)  // the HUD's combo damage
SF3_GUEST(sub_820E8708)  // the HUD's damage number (target, damage, critical, it hit)
SF3_GUEST(sub_820E8758)  // the HUD's healing number (target, amount)
SF3_GUEST(sub_820E87C8)  // the HUD's SP number (target, amount)
SF3_GUEST(sub_820E8870)  // the HUD's change of attribute 1 (target, change)
SF3_GUEST(sub_820E88A8)  // the HUD's change of attribute 0
SF3_GUEST(sub_820E88E0)  // the HUD's change of attribute 4, speed
SF3_GUEST(sub_820E8918)  // the HUD's change of attribute 2
SF3_GUEST(sub_820E8950)  // the HUD's change of attribute 3
SF3_GUEST(sub_820E8988)  // the HUD's change of attribute 5
SF3_GUEST(sub_820E89C0)  // the HUD's "no effect" number (target, 0)
SF3_GUEST(sub_820F2530)  // Terrain_TileToWorld
SF3_GUEST(sub_820F3E40)  // TargetPanel_Refresh
SF3_GUEST(sub_820FA630)  // hides or shows the battle's pickups for a bonus turn (table, bonus turn)
SF3_GUEST(sub_82112440)  // BoostPoint_IsActive
SF3_GUEST(sub_82112A20)  // AttackKind_GaugeCost
SF3_GUEST(sub_821142F0)  // BattleUnit_EnvDamageScale
SF3_GUEST(sub_821143D8)  // Battle_AddLeaderPoints
SF3_GUEST(sub_82114648)  // TurnOrder_Remove
SF3_GUEST(sub_82114750)  // TurnOrder_Refresh
SF3_GUEST(sub_82114A40)  // Battle_SetLeaderPointsCap
SF3_GUEST(sub_82114C90)  // Battle_RecordHitStreak
SF3_GUEST(sub_82114D10)  // Battle_AddComboHits
SF3_GUEST(sub_82114D80)  // Battle_AddComboDamage
SF3_GUEST(sub_82114E28)  // Battle_EndActorTurn
SF3_GUEST(sub_82114F40)  // BattleAttack_AddTarget
SF3_GUEST(sub_821151C0)  // Rules_LevelDiffScale
SF3_GUEST(sub_82115238)  // BattleAttack_DealDamage
SF3_GUEST(sub_82115590)  // BattleAttack_Heal
SF3_GUEST(sub_821156C8)  // BattleAttack_CheckDefeat
SF3_GUEST(sub_82115A28)  // BattleAttack_CheckObjectBroken
SF3_GUEST(sub_82115B10)  // Battle_RankTurnScore
SF3_GUEST(sub_82115BD0)  // Battle_Rank
SF3_GUEST(sub_82115D38)  // Battle_AddHeroGauge
SF3_GUEST(sub_82115EA8)  // TurnOrder_Collect
SF3_GUEST(sub_82116130)  // TurnOrder_BuildNext
SF3_GUEST(sub_82116B80)  // Battle_ResetCombo
SF3_GUEST(sub_82116C00)  // Battle_ReapplyPassives
SF3_GUEST(sub_82116DB8)  // BattleAttack_ApplyHit
SF3_GUEST(sub_82117F98)  // EffectPattern_Restart
SF3_GUEST(sub_8211A728)  // BattleFx_ExplosionHit
SF3_GUEST(sub_8211A7C0)  // BattleFx_ApplyHit
SF3_GUEST(sub_8211A8F0)  // BattleFx_ApplyHits
SF3_GUEST(sub_8211A990)  // BattleFx_CollisionHit
SF3_GUEST(sub_8211AA48)  // BattleFx_DelayedHitReaction
SF3_GUEST(sub_8211C740)  // BattleUnit_UpdateTile
SF3_GUEST(sub_8211C758)  // BattleObject_AttachEffectToBone
SF3_GUEST(sub_8211C7B8)  // BattleObject_HasColorFx
SF3_GUEST(sub_8211C7D0)  // BattleObject_StartColorFx
SF3_GUEST(sub_8211CBE8)  // BattleObject_PlaceEffectAtBone
SF3_GUEST(sub_8211CCC8)  // BattleUnit_IsAlly
SF3_GUEST(sub_8211CD10)  // BattleUnit_IsEnemy
SF3_GUEST(sub_8211CFA8)  // turns an object to a direction (object, vector)
SF3_GUEST(sub_8211D3F0)  // UnitList_ActiveAt
SF3_GUEST(sub_8211D550)  // BattleUnit_AddBuff
SF3_GUEST(sub_8211D5F8)  // BattleUnit_AddAttributeBuff
SF3_GUEST(sub_8211D7D8)  // BattleUnit_SetGauge
SF3_GUEST(sub_8211D7E0)  // BattleUnit_ChangeGauge
SF3_GUEST(sub_8211D7E8)  // BattleUnit_SetSp
SF3_GUEST(sub_8211D7F0)  // BattleUnit_ChangeSp
SF3_GUEST(sub_8211D7F8)  // BattleUnit_AddStrain
SF3_GUEST(sub_8211D880)  // BattleUnit_SideMorale
SF3_GUEST(sub_8211D8B0)  // BattleUnit_MoraleStep
SF3_GUEST(sub_8211D8C8)  // changes the morale of a unit's side (unit, change, by its own action)
SF3_GUEST(sub_8211D9E8)  // BattleUnit_ApplyPassives
SF3_GUEST(sub_8211DAB0)  // BattleUnit_AbilityActive
SF3_GUEST(sub_8211DC88)  // keeps an effect in one of the unit's slots at +2F0 (unit, slot, effect)
SF3_GUEST(sub_8211E180)  // sets a unit's HP
SF3_GUEST(sub_8211E1E0)  // changes a unit's HP
SF3_GUEST(sub_8211E290)  // BattleUnit_FullHp
SF3_GUEST(sub_8211E330)  // sets a unit's ailment (unit, 0 for none)
SF3_GUEST(sub_8211E4B0)  // counts down ailments 2 to 4 at the start of the unit's turn
SF3_GUEST(sub_8211E4E8)  // counts down ailment 5 at the start of a round
SF3_GUEST(sub_8211E5D0)  // a hit on a unit that is preparing an action (+2E0)
SF3_GUEST(sub_8211E950)  // marks a unit as defeated (unit, defeated)
SF3_GUEST(sub_8211EC88)  // BattleUnit_SetInvulnerable
SF3_GUEST(sub_8211ECF0)  // BattleUnit_IsCharacterE9
SF3_GUEST(sub_8211EE08)  // BattleUnit_HasCondition
SF3_GUEST(sub_8211EE30)  // BattleUnit_SetCondition
SF3_GUEST(sub_8211F088)  // BattleUnit_IsDown
SF3_GUEST(sub_8211F1D8)  // BattleUnit_CharId
SF3_GUEST(sub_8211F208)  // BattleUnit_HasNoSpecialStandby
SF3_GUEST(sub_8211F220)  // BattleUnit_Level
SF3_GUEST(sub_8211F258)  // BattleUnit_DropItem1
SF3_GUEST(sub_8211F260)  // BattleUnit_DropItem2
SF3_GUEST(sub_8211F268)  // BattleUnit_DropChance1
SF3_GUEST(sub_8211F270)  // BattleUnit_DropChance2
SF3_GUEST(sub_8211F320)  // BattleUnit_BuildAbilities
SF3_GUEST(sub_8211F3A8)  // BattleUnit_BuildSkills
SF3_GUEST(sub_8211F498)  // BattleUnit_IsEffectTypeP
SF3_GUEST(sub_8211F4A0)  // BattleUnit_SpecialEffect
SF3_GUEST(sub_8211F4A8)  // BattleUnit_HitEffect
SF3_GUEST(sub_8211F4B0)  // BattleUnit_Bone4 (returns an effect's id)
SF3_GUEST(sub_8211F4B8)  // BattleUnit_AttackSound
SF3_GUEST(sub_8211F4D8)  // BattleUnit_HitSound
SF3_GUEST(sub_8211F4F8)  // BattleUnit_AttackVoice
SF3_GUEST(sub_8211F520)  // BattleUnit_AvoidVoice
SF3_GUEST(sub_8211FBB8)  // sets or clears the unit's condition 5 and its colour (unit, on)
SF3_GUEST(sub_8211FCB0)  // clears the conditions that last until the unit's turn
SF3_GUEST(sub_8211FDF8)  // BattleUnit_UpdateStats
SF3_GUEST(sub_82120040)  // BattleUnit_Recent
SF3_GUEST(sub_821200B0)  // the speed of a unit's motions (unit, speed)
SF3_GUEST(sub_821200F8)  // the speed of a unit's standing motions (unit, speed)
SF3_GUEST(sub_82120EE8)  // Motion_SetKind
SF3_GUEST(sub_82120EF0)  // Motion_Reset
SF3_GUEST(sub_82121A58)  // MapObject_RollItems
SF3_GUEST(sub_82121B10)  // plays an object's effect (object, 0 or 1)
SF3_GUEST(sub_82121B90)  // MapObject_SetPending
SF3_GUEST(sub_82121C18)  // plays what a type 2 object does when hit
SF3_GUEST(sub_82121D80)  // MapObject_SetBroken
SF3_GUEST(sub_82128F28)  // Actors_CollectShown
SF3_GUEST(sub_82173EB8)  // sets the vibration (-1, 0: off)
SF3_GUEST(sub_82174638)  // the unit vector of a direction 0 to 3 (result, direction)
SF3_GUEST(sub_82176170)  // Random_Below
SF3_GUEST(sub_821761F8)  // plays a sound
SF3_GUEST(sub_821762E8)  // makes an effect by its id
SF3_GUEST(sub_82176720)  // places an effect (effect, position, 0)
SF3_GUEST(sub_82176A40)  // places an effect (effect, position, direction, 0)
SF3_GUEST(sub_8217ADF0)  // the music player
SF3_GUEST(sub_8217BA58)  // plays music (player, on, id, 1)
SF3_GUEST(sub_8217BB80)  // the music that plays (player)
SF3_GUEST(sub_8217D238)  // Sf3Audio_PlayCue
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220AE40)  // qsort
#undef SF3_GUEST

namespace sf3::combat {

using namespace sf3::traced;

namespace {

// The attack and the battle (one object).
constexpr uint32_t kFlags = 0, kExp = 4, kItemCount = 8, kItems = 0xC, kAttacker = 0x8C, kAction = 0x90, kMode = 0x94;
constexpr uint32_t kDirection = 0xA0, kEntryCount = 0xB0, kEntries = 0xC0, kEntrySize = 0x50, kAttackSize = 0x8E0;
constexpr uint32_t kRecord = 0x8E0, kActor = 0x8E4, kOrderIndex = 0x8EC, kOrderCount = 0x8F0, kOrder = 0x8F4;
constexpr uint32_t kPartyCount = 0x9F4, kFollowerCount = 0x9F8, kParty = 0x9FC, kFollowers = 0xA14, kHero = 0xA2C;
constexpr uint32_t kComboHits = 0xA38, kComboDamage = 0xA3C, kTurnFlags = 0xA40;
constexpr int32_t kMaxItems = 32, kMaxParty = 6;

enum AttackFlag : uint32_t {
  kApplied = 0x80000000,     // its hits were applied
  kSomeHit = 0x40000000,     // it hits at least one target
  kSomeCritical = 0x20000000,
  kSomeBit28 = 0x10000000,   // an entry has bit 28
  kSwapped = 0x08000000,     // the attacker's +19E: other sounds and an extra effect
  kSomeDefeat = 0x04000000,
};
enum EntryFlag : uint32_t { kHit = 0x80000000, kCritical = 0x40000000, kEntryBit28 = 0x10000000, kCondition6 = 0x01000000 };
enum TurnFlag : uint32_t {
  kBonusTurn = 0x80000000,
  kPhaseMask = 0x78000000,
  kPhaseStart = 0x10000000,
  kActorCondition4F = 0x04000000,
  kTurnBit25 = 0x02000000,
};
constexpr int32_t kActionDelayed = 6;
constexpr int32_t kModeNormal = 0, kModeKeepsTurn = 1, kModeNoWait = 2;

// An entry of an attack.
constexpr uint32_t kDamage = 4, kPush = 0x10, kReaction = 0x20, kTarget = 0x40;
enum Reaction : int32_t { kReactLaunch = 1, kReactPush = 3, kReactPull = 4 };

// The battle's record in the save.
constexpr uint32_t kTurn = 0x92, kMorale = 0x94, kKillsStandby = 0x9A, kKills = 0x9C, kLosses = 0x9E, kBonusScore = 0xA2;
constexpr uint32_t kStreak = 0xA8, kCombo = 0xAC, kBestDamage = 0xB0;
constexpr int32_t kMaxMorale = 150;

// Units and map objects.
constexpr uint32_t kHp = 4, kWasHit = 8, kPosition = 0x10, kFacing = 0x20, kState = 0x30, kKind = 0x40, kSide = 0x44;
constexpr uint32_t kTile = 0x4C, kHeight = 0x4E;
constexpr uint32_t kKindUnit = 1, kKindObject = 2;
enum StateFlag : uint32_t { kAbsent = 0x80000000, kDefeated = 0x10000000, kFlying = 0x08000000 };
constexpr uint32_t kUnitSize = 0x310, kObjectSize = 0x130;

// Units only.
constexpr uint32_t kMotion = 0x70, kGauge = 0x190, kSp = 0x194, kLuck = 0x274, kMaxHp = 0x278, kMaxSp = 0x27C;
constexpr uint32_t kAilment = 0x2A4, kAilmentTurns = 0x2A8, kHitsTaken = 0x2B0;
constexpr uint32_t kHeroId = 0xE9;

// Map objects only.
constexpr uint32_t kObjectType = 0x74, kObjectItems = 0x110, kObjectBusy = 0x11C;

// The battle's objects.
constexpr uint32_t kBattleObjects = 0x825E1FC4;
constexpr uint32_t kBattle = 0xC, kTerrain = 0x10, kMapObjects = 0x30, kFx = 0x34, kOccupants = 0x3C, kPickups = 0x40;
constexpr uint32_t kDeployment = 0x54, kUnits = 0x58, kBoostTable = 0x78, kPattern = 0x98;
// GlobalManager's.
constexpr uint32_t kPatterns = 0x10, kCamera = 0x28, kRules = 0xB0, kActors = 0xB4, kPartyData = 0xC0, kSave = 0xC4;

constexpr uint32_t kBattleMusic = 0x825E20F8;  // the music from before a bonus turn

// StartColorFx's kinds and the duration that leaves the effect its own.
constexpr int32_t kColorHit = 3;
constexpr float kOwnDuration = -1.0f;  // 82000CE0

uint32_t Object(const u8* base, uint32_t which) { return Load32(base, Load32(base, kBattleObjects) + which); }

int32_t Clamp(int32_t v, int32_t most) { return v > most ? most : v < 0 ? 0 : v; }
int32_t Percent(int32_t of, int32_t percent) { return int32_t(uint32_t(of) * uint32_t(percent)) / 100; }

// The elements of an array of units or map objects.
struct Range {
  uint32_t begin, end;
};
Range Elements(const u8* base, uint32_t list, uint32_t size) {
  const uint32_t begin = Load32(base, list + 0xC);
  return {begin, begin + Load32(base, list + 8) * size};
}
Range Units(const u8* base) { return Elements(base, Object(base, kUnits), kUnitSize); }

// A list with its number of 8-byte entries {id, record} first and their address after it.
Range DeployedUnits(const u8* base, uint32_t list) {
  const uint32_t begin = Load32(base, list + 4);
  return {begin, begin + Load32(base, list) * 8};
}
uint32_t FindUnit(PPCContext& ctx, u8* base, uint32_t units, uint32_t id) {
  return Call(sub_820CB378, ctx, base, units, id, 0, Load32(base, units + 8) - 1);
}

uint32_t Global(PPCContext& ctx, u8* base, uint32_t which) {
  return Load32(base, Call(sub_820C0038, ctx, base) + which);
}

void ClearLocal(u8* base, uint32_t at, uint32_t bytes) {
  for (uint32_t i = 0; i < bytes; i += 8) Store64(base, at + i, 0);
}
void Increment16(u8* base, uint32_t at) { Store16(base, at, uint16_t(Load16(base, at) + 1)); }

// Vectors of three floats.
void StoreNegated(u8* base, uint32_t to, uint32_t from) {
  for (uint32_t i = 0; i < 12; i += 4) StoreF32(base, to + i, -LoadF32(base, from + i));
}

void SetComboHits(PPCContext& ctx, u8* base, uint32_t battle, uint32_t n) {
  Store32(base, battle + kComboHits, n);
  Call(sub_820E85B0, ctx, base, n);
}
void SetComboDamage(PPCContext& ctx, u8* base, uint32_t battle, uint32_t n) {
  Store32(base, battle + kComboDamage, n);
  Call(sub_820E85C8, ctx, base, n);
}

void AddCombo(PPCContext& ctx, u8* base, uint32_t battle, int32_t damage) {
  Call(sub_82114D10, ctx, base, battle, 1);
  Call(sub_82114D80, ctx, base, battle, damage);
}
// One more hit in a row on the unit, and in the combo.
void CountHit(PPCContext& ctx, u8* base, uint32_t battle, uint32_t unit, int32_t damage) {
  const uint32_t hits = Load32(base, unit + kHitsTaken) + 1;
  Store32(base, unit + kHitsTaken, hits);
  Call(sub_82114C90, ctx, base, battle, hits);
  Call(sub_820F3E40, ctx, base);
  AddCombo(ctx, base, battle, damage);
}
// Hits count for a unit that is an enemy of both the acting unit and the attacker.
bool HitCounts(PPCContext& ctx, u8* base, uint32_t battle, uint32_t unit) {
  return Call(sub_8211CD10, ctx, base, Load32(base, battle + kActor), unit) != 0 &&
         Call(sub_8211CD10, ctx, base, Load32(base, battle + kAttacker), unit) != 0;
}

// Damage to a unit without an attacker, from a collision or an explosion.
void EnvironmentHit(PPCContext& ctx, u8* base, uint32_t battle, uint32_t unit, uint32_t entry, bool interrupts) {
  if (Call(sub_8211D7F8, ctx, base, unit, 1) != 0) StoreF32(base, entry + kDamage, 0.0f);
  if (HitCounts(ctx, base, battle, unit)) CountHit(ctx, base, battle, unit, ToInt(LoadF32(base, entry + kDamage)));
  if (interrupts) Call(sub_8211E5D0, ctx, base, unit);
  Call(sub_8211FBB8, ctx, base, unit, 0);
  Call(sub_82115238, ctx, base, battle, 0, unit, ToInt(LoadF32(base, entry + kDamage)), 0, 1, 1);
}

void AddItem(u8* base, uint32_t attack, uint32_t item) {
  const uint32_t count = Load32(base, attack + kItemCount);
  Store32(base, attack + kItems + count * 4, item);
  Store32(base, attack + kItemCount, count + 1);
}
bool HasItemRoom(const u8* base, uint32_t attack) { return LoadS32(base, attack + kItemCount) < kMaxItems; }

// How much more the actor earns from a target above its level.
float LevelScale(PPCContext& ctx, u8* base, uint32_t actor, uint32_t target, float rate) {
  const uint32_t target_level = Call(sub_8211F220, ctx, base, target);
  const uint32_t actor_level = Call(sub_8211F220, ctx, base, actor);
  return CallF(sub_821151C0, ctx, base, actor_level, target_level, rate);
}
bool Earns(const u8* base, uint32_t actor) { return actor != 0 && Load32(base, actor + kSide) == 1; }
float LuckFactor(const u8* base, uint32_t actor) { return float(int32_t(Load32(base, actor + kLuck) + 100)); }

// What a side-1 unit earns for a cure or a buff.
void EarnForSupport(PPCContext& ctx, u8* base, uint32_t attack, uint32_t actor, uint32_t target) {
  if (!Earns(base, actor)) return;
  const float scale = LevelScale(ctx, base, actor, target, 0.1f);
  const float earned = LuckFactor(base, actor) * scale;
  Store32(base, attack + kExp, uint32_t(ToInt(MulAdd(earned, 0.25f, float(LoadS32(base, attack + kExp))))));
}

// The effect of a unit's special weapon on its attack.
void PlaceSpecialEffect(PPCContext& ctx, u8* base, uint32_t unit, int32_t action, uint32_t at, uint32_t direction) {
  const int32_t id = int32_t(Call(sub_8211F4A0, ctx, base, unit, action));
  if (id <= 0) return;
  Copy16(base, direction, at + kFacing);
  const uint32_t effect = Call(sub_821762E8, ctx, base, id);
  Call(sub_82176A40, ctx, base, effect, at + kPosition, direction, 0);
}

void StartHitColor(PPCContext& ctx, u8* base, uint32_t object) {
  Call(sub_8211C7D0, ctx, base, object, kColorHit, kOwnDuration, 1);
}
void StartHitColorOnce(PPCContext& ctx, u8* base, uint32_t object) {
  if (Call(sub_8211C7B8, ctx, base, object, kColorHit) == 0) StartHitColor(ctx, base, object);
}

// The trail of a unit that an entry launches.
void AddLaunchEffect(PPCContext& ctx, u8* base, uint32_t unit, uint32_t entry) {
  if (Load32(base, unit + kState) != 0 || Load16(base, entry + kReaction) != kReactLaunch) return;
  const uint32_t effect = Call(sub_821762E8, ctx, base, 0x92A18);
  Call(sub_8211C758, ctx, base, unit, effect, 4, 1);
  Call(sub_8211DC88, ctx, base, unit, 0, effect);
}

// 0, 1 or 2: how high a side's morale is.
int32_t MoraleLevel(int32_t morale) { return morale >= 100 ? 2 : morale > 50 ? 1 : 0; }

void RebuildNextRound(PPCContext& ctx, u8* base, uint32_t battle) {
  Call(sub_82116130, ctx, base, battle);
  Call(sub_82114750, ctx, base, battle);
}

int32_t IndexOf(const u8* base, uint32_t list, int32_t count, uint32_t unit) {
  for (int32_t i = 0; i < count; ++i)
    if (Load32(base, list + uint32_t(i) * 4) == unit) return i;
  return -1;
}

}  // namespace

// ---- The turn order

// (battle, unit): takes every entry of the unit out of this round's order and keeps the index on
// the unit whose turn it is.
void Native_TurnOrder_Remove(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32, unit = ctx.r4.u32;
  int32_t count = LoadS32(base, battle + kOrderCount);
  // The round's last unit is taken out after an action that keeps its turn: the round starts over.
  const bool last = Load32(base, battle + kOrder - 4 + uint32_t(count) * 4) == unit && Load32(base, battle + 0x94) == 1;
  if (count <= 0) return;
  int32_t removed = 0;
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t slot = battle + kOrder + uint32_t(i) * 4;
    if (Load32(base, slot) == unit) {
      ++removed;
      --count;
      const int32_t index = LoadS32(base, battle + kOrderIndex);
      if (index > i) Store32(base, battle + kOrderIndex, uint32_t(index - 1));
    }
    if (removed > 0) Store32(base, slot, Load32(base, slot + uint32_t(removed) * 4));
  }
  if (removed == 0) return;
  const int32_t left = LoadS32(base, battle + kOrderCount) - removed;
  Store32(base, battle + kOrderCount, uint32_t(left));
  if (LoadS32(base, battle + kOrderIndex) >= left) Store32(base, battle + kOrderIndex, last ? 0 : uint32_t(left - 1));
  if (LoadS32(base, battle + kOrderIndex) < 0) Store32(base, battle + kOrderIndex, 0);
  if (Load32(base, battle + kActor) == unit)
    Store32(base, battle + kActor, Load32(base, battle + kOrder + Load32(base, battle + kOrderIndex) * 4));
}

// (battle): shows the order in the HUD: this round's units from the acting one on, then the next
// round's, as many as a round has.
void Native_TurnOrder_Refresh(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x100);
  const uint32_t order = battle + kOrder, shown = f.At(0x50);
  const int32_t count = LoadS32(base, battle + kOrderCount), index = LoadS32(base, battle + kOrderIndex);
  const uint32_t next = order + uint32_t(count) * 4;
  Call(sub_820E83B0, ctx, base, order, count, next, count);
  int32_t n = 0;
  for (int32_t i = index; i < count && n != count; ++i, ++n)
    Store32(base, shown + uint32_t(n) * 4, Load32(base, order + uint32_t(i) * 4));
  for (int32_t i = 0; i < count && n != count; ++i, ++n)
    Store32(base, shown + uint32_t(n) * 4, Load32(base, next + uint32_t(i) * 4));
  Call(sub_820E8350, ctx, base, shown, count, index);
  Call(sub_820E08D0, ctx, base, Load32(base, kBattleObjects));
}

// (battle, unit): the unit's place in this round, or -1.
void Native_TurnOrder_IndexOf(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  RetS(ctx, IndexOf(base, battle + kOrder, LoadS32(base, battle + kOrderCount), ctx.r4.u32));
}

// (battle, unit): the unit's place in the next round, or -1.
void Native_TurnOrder_NextRoundIndexOf(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  const int32_t count = LoadS32(base, battle + kOrderCount);
  RetS(ctx, IndexOf(base, battle + kOrder + uint32_t(count) * 4, count, ctx.r4.u32));
}

// (most, count out, units out, ailment 5 may end, comparator): the active units in three groups, each
// sorted by the comparator: those with condition 1, the others, and last those with ailment 5. With the
// flag, a unit whose ailment ends this round counts as one of the others.
void Native_TurnOrder_Collect(PPCContext& ctx, u8* base) {
  const int32_t most = ctx.r3.s32;
  const uint32_t total = ctx.r4.u32, comparator = ctx.r7.u32;
  const bool may_end = ctx.r6.u32 != 0;
  uint32_t out = ctx.r5.u32;
  Frame f(ctx, base, 0xB0);
  const uint32_t list = Object(base, kUnits);
  Call(sub_82209D60, ctx, base, out, 0, uint32_t(most) * 4);
  Store32(base, total, 0);
  enum Group { kFirst, kNormal, kLast };
  for (const Group group : {kFirst, kNormal, kLast}) {
    uint32_t n = 0;
    const Range units = Elements(base, list, kUnitSize);
    for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) {
      if (LoadS32(base, total) >= most) break;
      if (Load32(base, unit + kState) & (kDefeated | kAbsent)) continue;
      if (Load32(base, unit + kSide) == 0) continue;
      const bool first = Call(sub_8211EE08, ctx, base, unit, 1) != 0;
      if (first != (group == kFirst)) continue;
      if (!first) {
        const bool last = Load32(base, unit + kAilment) == 5 && !(may_end && LoadS8(base, unit + kAilmentTurns) <= 1);
        if (last != (group == kLast)) continue;
      }
      Store32(base, out + n * 4, unit);
      ++n;
      Store32(base, total, Load32(base, total) + 1);
    }
    Call(sub_8220AE40, ctx, base, out, n, 4, comparator);
    out += n * 4;
  }
}

// (battle): the next unit's turn. After the last one, and at the battle's start, a new round: the
// order is made anew, the turn counted and every unit of side 1 may get a bonus turn again (+19D).
void Native_Battle_NextActor(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t list = Object(base, kUnits);
  if (Load32(base, battle + kMode) == kModeKeepsTurn) {
    Store32(base, battle + kMode, 0);
  } else {
    Store32(base, battle + kOrderIndex, Load32(base, battle + kOrderIndex) + 1);
  }
  if (LoadS32(base, battle + kOrderIndex) >= LoadS32(base, battle + kOrderCount) ||
      Load16(base, Load32(base, battle + kRecord) + kTurn) == 0) {
    Store32(base, battle + kOrderIndex, 0);
    constexpr uint32_t kCompareSpeed = 0x821144C0;  // TurnOrder_CompareSpeed
    Call(sub_82115EA8, ctx, base, 32, battle + kOrderCount, battle + kOrder, 0, kCompareSpeed);
    RebuildNextRound(ctx, base, battle);
    const Range units = Elements(base, list, kUnitSize);
    for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) {
      Call(sub_8211E4E8, ctx, base, unit);
      if (Load32(base, unit + kSide) == 1) Store8(base, unit + 0x19D, 1);
    }
    Increment16(base, Load32(base, battle + kRecord) + kTurn);
    Call(sub_820E8338, ctx, base, LoadS16(base, Load32(base, battle + kRecord) + kTurn));
    Store16(base, Load32(base, battle + kRecord) + 0xA6, 0);
  }
  Store32(base, battle + kActor, Load32(base, battle + kOrder + Load32(base, battle + kOrderIndex) * 4));
  Call(sub_82116B80, ctx, base, battle);
}

// (battle): the acting unit's turn starts: its gauge fills by 7 and what lasts until its turn ends.
void Native_Battle_BeginActorTurn(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t actor = Load32(base, battle + kActor);
  Store32(base, battle + kTurnFlags, (Load32(base, battle + kTurnFlags) & ~kPhaseMask) | kPhaseStart);
  const bool condition = actor != 0 && Call(sub_8211EE08, ctx, base, actor, 0x4F) != 0;
  const uint32_t flags = Load32(base, battle + kTurnFlags) & ~(kActorCondition4F | kTurnBit25);
  Store32(base, battle + kTurnFlags, flags | (condition ? kActorCondition4F : 0));
  Store8(base, Load32(base, battle + kRecord) + 0xB9, 0);
  const Range units = Units(base);
  for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize)
    if (Load32(base, unit + kSide) == 1) Store8(base, unit + 0x19C, 0);
  if (Load32(base, battle + kActor) == 0) return;
  Call(sub_8211D7E0, ctx, base, Load32(base, battle + kActor), 7);
  Call(sub_8211E4B0, ctx, base, Load32(base, battle + kActor));
  Call(sub_8211FCB0, ctx, base, Load32(base, battle + kActor));
}

// (battle, unit): the unit takes a turn in between for 200 leader points. The others stand in slow
// motion meanwhile, and other music plays.
void Native_Battle_StartBonusTurn(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32, bonus = ctx.r4.u32;
  Frame f(ctx, base, 0x90);
  Call(sub_82114E28, ctx, base, battle);
  Store32(base, battle + kTurnFlags, Load32(base, battle + kTurnFlags) | kBonusTurn);
  Call(sub_821143D8, ctx, base, battle, -200);
  Call(sub_82115D38, ctx, base, battle, 10);
  Call(sub_8211D8C8, ctx, base, Load32(base, battle + kActor), 2, 1);
  Store32(base, battle + kActor, bonus);
  const Range units = Units(base);
  for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) {
    if (Load32(base, unit + kState) != 0 || unit == bonus) continue;
    Call(sub_821200B0, ctx, base, unit, 1.0f);
    Call(sub_821200F8, ctx, base, unit, 0.5f);
  }
  Store8(base, bonus + 0x19D, 0);
  Call(sub_821200F8, ctx, base, bonus, 1.5f);
  Store32(base, Load32(base, 0x825E201C) + 0x4C, 1);
  Call(sub_820FA630, ctx, base, Object(base, kPickups), 1);
  constexpr uint32_t kBonusMusic = 0x1FFFFFF, kBonusCue = 0x820020EC;  // "5010083"
  Call(sub_8217BA58, ctx, base, Call(sub_8217ADF0, ctx, base), 1, kBonusMusic, 1);
  Call(sub_8217D238, ctx, base, Load32(base, 0x825E2834), kBonusCue, 0, 0);
}

// (battle): undoes Battle_StartBonusTurn's slow motion and music.
void Native_Battle_EndBonusTurn(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t flags = Load32(base, battle + kTurnFlags);
  if (!(flags & kBonusTurn)) return;
  Store32(base, battle + kTurnFlags, flags & ~kBonusTurn);
  const Range units = Units(base);
  for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) {
    if (Load32(base, unit + kState) != 0) continue;
    Call(sub_821200B0, ctx, base, unit, 1.0f);
    Call(sub_821200F8, ctx, base, unit, 1.0f);
  }
  Call(sub_820FA630, ctx, base, Object(base, kPickups), 0);
  const uint32_t music = Load32(base, kBattleMusic);
  Call(sub_8217BA58, ctx, base, Call(sub_8217ADF0, ctx, base), 0, music, 1);
}

// (battle): no combo and no hits in a row any more.
void Native_Battle_ResetCombo(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  SetComboHits(ctx, base, battle, 0);
  SetComboDamage(ctx, base, battle, 0);
  const Range units = Units(base);
  for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) {
    Store32(base, unit + kHitsTaken, 0);
    Store32(base, unit + kHitsTaken + 4, 0);  // the strain
  }
}

// ---- Morale, party and score

// (battle, side): 0, 1 or 2; what is high for side 1 is low for side 2.
void Native_Battle_MoraleLevel(PPCContext& ctx, u8* base) {
  const int32_t level = MoraleLevel(LoadS16(base, Load32(base, ctx.r3.u32 + kRecord) + kMorale));
  RetS(ctx, ctx.r4.u32 == 2 ? 2 - level : level);
}

// (battle, change): the passive abilities depend on the morale's level and are applied anew with it.
void Native_Battle_AddMorale(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32, change = ctx.r4.u32;
  Frame f(ctx, base, 0x60);
  const uint32_t at = Load32(base, battle + kRecord) + kMorale;
  const int32_t before = MoraleLevel(LoadS16(base, at));
  Store16(base, at, uint16_t(Load16(base, at) + change));
  const int32_t morale = LoadS16(base, at);
  if (morale < 0) {
    Store16(base, at, 0);
  } else if (morale > kMaxMorale) {
    Store16(base, at, kMaxMorale);
  }
  if (MoraleLevel(LoadS16(base, at)) != before) Call(sub_82116C00, ctx, base, battle);
  Call(sub_820E8200, ctx, base, LoadS16(base, Load32(base, battle + kRecord) + kMorale));
}

// Applies every unit's passive abilities again.
void Native_Battle_ReapplyPassives(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x70);
  const Range units = Units(base);
  for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) Call(sub_8211D9E8, ctx, base, unit);
}

// (battle): how many of the party are on the map and standing.
void Native_Battle_CountActiveParty(PPCContext& ctx, u8* base) {
  const uint32_t first = ctx.r3.u32 + kParty, end = first + Load32(base, ctx.r3.u32 + kPartyCount) * 4;
  uint32_t active = 0;
  for (uint32_t at = first; at != end; at += 4) {
    const uint32_t unit = Load32(base, at);
    if (unit != 0 && !(Load32(base, unit + kState) & (kDefeated | kAbsent))) ++active;
  }
  Ret(ctx, active);
}

// (battle): up to 500 points for defeating enough enemies per turn; a small party needs fewer.
void Native_Battle_RankTurnScore(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32, record = Load32(base, battle + kRecord);
  const int32_t weight = ToInt(6.0f / float(LoadS32(base, battle + kPartyCount)));
  const int32_t kills = LoadS16(base, record + kKills) + LoadS16(base, record + kKillsStandby);
  const float weighted = float(kills) * float(weight);
  const float ahead = MulAdd(weighted, 0.5f, -float(LoadS16(base, record + kTurn)));
  RetS(ctx, Clamp(ToInt(ahead * 100.0f), 500));
}

// (battle): the rank, 0 to 4, from kills, combos, streaks, speed, losses and the bonus score.
void Native_Battle_Rank(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t record = Load32(base, battle + kRecord);
  const int32_t kills = LoadS16(base, record + kKillsStandby) * 60 + LoadS16(base, record + kKills) * 35;
  const int32_t kill_score = Clamp(kills, 1000);
  const int32_t combo_score = Clamp(int32_t(Load32(base, record + kCombo) * 5), 500);
  const int32_t streak_score = Clamp(int32_t(Load32(base, record + kStreak) * 10), 500);
  uint32_t score = Call(sub_82115B10, ctx, base, battle);
  score += uint32_t((5 - LoadS16(base, record + kLosses)) * 500 + LoadS16(base, record + kBonusScore));
  score += uint32_t(streak_score + combo_score + kill_score);
  const int32_t total = int32_t(score);
  RetS(ctx, total > 5000 ? 4 : total > 3500 ? 3 : total > 2000 ? 2 : total > 1000 ? 1 : 0);
}

// (battle): adds the battle to the save's totals (+14) and counts its rank (+28).
void Native_Battle_RecordStats(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t totals = Global(ctx, base, kSave) + 0x14;
  const uint32_t record = Load32(base, battle + kRecord);
  const auto add = [&](uint32_t at, uint32_t n) { Store16(base, totals + at, uint16_t(Load16(base, totals + at) + n)); };
  add(0, Load16(base, record + 0xA0));
  add(2, uint32_t(Load16(base, record + kKillsStandby)) + Load16(base, record + kKills));
  add(4, Load16(base, record + kLosses));
  const auto raise = [&](uint32_t at, uint32_t from) {
    const int32_t value = LoadS32(base, record + from);
    if (LoadS32(base, totals + at) < value) Store32(base, totals + at, uint32_t(value));
  };
  raise(8, kStreak);
  raise(0xC, kCombo);
  raise(0x10, kBestDamage);
  const int32_t rank = int32_t(Call(sub_82115BD0, ctx, base, battle));
  if (rank >= 0 && rank < 5) Increment16(base, totals + 0x14 + uint32_t(rank) * 2);
}

// ---- Before the battle

namespace {

// Adds the unit to a list of at most six if it is not in it.
void AddToParty(u8* base, uint32_t battle, uint32_t counter, uint32_t list, uint32_t unit) {
  const int32_t count = LoadS32(base, battle + counter);
  if (count >= kMaxParty || IndexOf(base, battle + list, count, unit) >= 0) return;
  Store32(base, battle + list + uint32_t(count) * 4, unit);
  Store32(base, battle + counter, uint32_t(count + 1));
}

void AddPartyUnit(PPCContext& ctx, u8* base, uint32_t battle, uint32_t units, uint32_t id) {
  const uint32_t unit = FindUnit(ctx, base, units, id);
  if (unit == 0 || Load32(base, unit + kSide) != 1) return;
  AddToParty(base, battle, kPartyCount, kParty, unit);
  if (Call(sub_8211F1D8, ctx, base, unit) == kHeroId && Load32(base, battle + kHero) == 0) {
    Store32(base, battle + kHero, unit);
  } else {
    AddToParty(base, battle, kFollowerCount, kFollowers, unit);
  }
}

void SetUpUnit(PPCContext& ctx, u8* base, uint32_t unit) {
  Call(sub_8211F3A8, ctx, base, unit);
  Call(sub_8211F320, ctx, base, unit);
  Call(sub_8211FDF8, ctx, base, unit);
  Store32(base, unit + 0x188, 0x82120B80);  // called by its motions
  if (Call(sub_8211F1D8, ctx, base, unit) == 0x28) {
    Call(sub_8211C7D0, ctx, base, unit, 6, kOwnDuration, 0);
    Store32(base, unit + 0x60, Load32(base, unit + 0x60) | 0x40000000);
  }
  const int32_t id = int32_t(Call(sub_8211F4B0, ctx, base, unit));
  if (id <= 0) return;
  const uint32_t effect = Call(sub_821762E8, ctx, base, id);
  Call(sub_8211C758, ctx, base, unit, effect, 4, 1);
  Call(sub_8211DC88, ctx, base, unit, 2, effect);
}

}  // namespace

// (battle): the record, the morale, the party's lists, and every unit and map object ready to start.
void Native_Battle_Setup(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0xD0);
  Call(sub_82173EB8, ctx, base, -1, 0);
  Store32(base, kBattleMusic, Call(sub_8217BB80, ctx, base, Call(sub_8217ADF0, ctx, base)));
  const uint32_t save = Global(ctx, base, kSave);
  Store32(base, battle + kRecord, save != 0 ? save + 0x37A0 : 0);
  const uint32_t party = Global(ctx, base, kPartyData), actors = Global(ctx, base, kActors);
  const uint32_t deployment = Object(base, kDeployment), units = Object(base, kUnits);
  const uint32_t objects = Object(base, kMapObjects);
  Store16(base, Load32(base, battle + kRecord) + kMorale, uint16_t(Load32(base, actors + 0x68)));
  Call(sub_82116C00, ctx, base, battle);
  Call(sub_820E8200, ctx, base, LoadS16(base, Load32(base, battle + kRecord) + kMorale));

  // The party: the characters shown on the map, then the rest of it.
  Store32(base, battle + kPartyCount, 0);
  Store32(base, battle + kFollowerCount, 0);
  const uint32_t shown = f.At(0x50), ids = f.At(0x60);
  Store32(base, shown, kMaxParty);
  ClearLocal(base, ids, kMaxParty * 4);
  Call(sub_82128F28, ctx, base, actors, shown, ids);
  for (int32_t i = 0; i < LoadS32(base, shown); ++i)
    AddPartyUnit(ctx, base, battle, units, Load32(base, ids + uint32_t(i) * 4));
  const uint32_t members = Call(sub_820C8A00, ctx, base, party);
  for (uint32_t i = 0; i != members; ++i)
    AddPartyUnit(ctx, base, battle, units, Call(sub_820C8A28, ctx, base, party, i));

  const Range breakable = Elements(base, objects, kObjectSize);
  for (uint32_t object = breakable.begin; object != breakable.end; object += kObjectSize) Store32(base, object + kHp, 1);
  const Range all = Elements(base, units, kUnitSize);
  for (uint32_t unit = all.begin; unit != all.end; unit += kUnitSize) SetUpUnit(ctx, base, unit);

  const Range deployed = DeployedUnits(base, deployment);
  for (uint32_t entry = deployed.begin; entry != deployed.end; entry += 8) {
    const uint32_t unit = FindUnit(ctx, base, units, Load32(base, entry) & 0xFFFFF);
    if (unit == 0) continue;
    Call(sub_8211E290, ctx, base, unit);
    Call(sub_8211D7D8, ctx, base, unit, 0);
    Call(sub_8211D7E8, ctx, base, unit, 0);
    const uint32_t record = Load32(base, entry + 4);
    const uint32_t absent = Load8(base, record + 0x2E) & 1 ? kAbsent : 0;
    Store32(base, unit + kState, (Load32(base, unit + kState) & ~kAbsent) | absent);
    Call(sub_8211EC88, ctx, base, unit, LoadS8(base, record + 0x2F));
  }
  Call(sub_82114A40, ctx, base, battle);
}

// Units deployed with a part of their HP (+31, percent) or with SP (+32) get it.
void Native_Battle_ApplyDeployHpSp(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x80);
  const uint32_t units = Object(base, kUnits);
  const Range deployed = DeployedUnits(base, Object(base, kDeployment));
  for (uint32_t entry = deployed.begin; entry != deployed.end; entry += 8) {
    const uint32_t unit = FindUnit(ctx, base, units, Load32(base, entry) & 0xFFFFF);
    if (unit == 0) continue;
    const int32_t hp = LoadS8(base, Load32(base, entry + 4) + 0x31);
    if (hp > 0 && hp < 100) {
      const int32_t value = Percent(LoadS32(base, unit + kMaxHp), hp);
      Call(sub_8211E180, ctx, base, unit, value < 0 ? 1 : value);
    }
    const int32_t sp = LoadS16(base, Load32(base, entry + 4) + 0x32);
    const int32_t value = sp <= 0 ? 0 : sp >= 100 ? LoadS32(base, unit + kMaxSp) : Percent(LoadS32(base, unit + kMaxSp), sp);
    Call(sub_8211D7E8, ctx, base, unit, value);
  }
}

// ---- What can be used, and on whom

// (_, unit, skill): why the unit cannot use the skill, 0 if it can: 1 ailment 2, 2 too little SP,
// 4 too little gauge (skills paid with it), 8 the skill's condition is on it already, 16 not active.
void Native_Skill_UnusableReasons(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r4.u32, skill = ctx.r5.u32;
  Frame f(ctx, base, 0x80);
  uint32_t reasons = Load32(base, unit + kAilment) == 2 ? 1 : 0;
  const int32_t cost = LoadS16(base, skill + 8);
  if (Load32(base, skill + 0x14) & 0x10000000) {
    if (LoadS32(base, unit + kGauge) < cost) reasons |= 4;
  } else if (LoadS32(base, unit + kSp) < cost) {
    reasons |= 2;
  }
  if (Call(sub_8211EE08, ctx, base, unit, LoadS8(base, skill + 1)) != 0) reasons |= 8;
  if (Call(sub_8211DAB0, ctx, base, unit, skill) == 0) reasons |= 16;
  Ret(ctx, reasons);
}

namespace {

// Some of the hero's specials (three ids in its party record, +20) work only on a boost point.
bool NeedsBoostPoint(PPCContext& ctx, u8* base, uint32_t special) {
  const uint32_t hero = Call(sub_820C9A28, ctx, base, Global(ctx, base, kPartyData), kHeroId);
  if (hero == 0) return false;
  const uint32_t id = Load32(base, Load32(base, special));
  for (uint32_t i = 0; i < 3; ++i)
    if (Load32(base, hero + 0x20 + i * 4) == id) return true;
  return false;
}

bool OnActiveBoostPoint(PPCContext& ctx, u8* base, uint32_t unit) {
  constexpr uint32_t kPointSize = 0xC;
  const uint32_t table = Object(base, kBoostTable);
  const uint32_t points = table + Load32(base, Load32(base, table) + 4);
  const uint32_t begin = Load32(base, points + 0xC), end = begin + Load32(base, points + 8) * kPointSize;
  for (uint32_t point = begin; point < end; point += kPointSize) {
    if (Call(sub_82112440, ctx, base, point) == 0) continue;
    if (Load8(base, unit + kTile) == Load8(base, point) && Load8(base, unit + kTile + 1) == Load8(base, point + 1))
      return true;
  }
  return false;
}

}  // namespace

// (_, reference to the special, unit, no healing): why the unit cannot use the special attack, 0 if it
// can: 1 ailment 2, 2 too little SP, 4 no gauge, 8 too little morale, 16 not on a boost point,
// 32 healing where none is wanted.
void Native_Special_UnusableReasons(PPCContext& ctx, u8* base) {
  const uint32_t reference = ctx.r4.u32, unit = ctx.r5.u32;
  const bool no_healing = ctx.r6.u32 != 0;
  Frame f(ctx, base, 0x90);
  uint32_t reasons = 0;
  if (Call(sub_8211ECF0, ctx, base, unit) != 0 && NeedsBoostPoint(ctx, base, reference)) {
    Call(sub_8211C740, ctx, base, unit);
    if (!OnActiveBoostPoint(ctx, base, unit)) reasons |= 16;
  }
  const uint32_t special = Load32(base, reference);
  if (Load32(base, unit + kAilment) == 2) reasons |= 1;
  if (LoadS32(base, unit + kSp) < LoadS16(base, special + 0xE)) reasons |= 2;
  if (LoadS32(base, unit + kGauge) < 1) reasons |= 4;
  const int32_t morale = LoadS16(base, special + 0x10);
  if (int32_t(Call(sub_8211D880, ctx, base, unit)) < morale) reasons |= 8;
  if (no_healing && Load8(base, Load32(base, reference) + 5) == 7) reasons |= 32;
  Ret(ctx, reasons);
}

namespace {
// What Battle_TargetCandidates sorts.
constexpr uint32_t kCandidateSize = 0xC, kCandidateUnit = 8, kCandidateKey = 4;
}  // namespace

// qsort's comparator for them: the larger key first, then the earlier turn.
void Native_TargetCandidate_Compare(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  const uint32_t key_a = Load32(base, a + kCandidateKey), key_b = Load32(base, b + kCandidateKey);
  if (key_a != key_b) return RetS(ctx, key_a > key_b ? -1 : 1);
  const uint32_t turn_a = Load32(base, a), turn_b = Load32(base, b);
  RetS(ctx, turn_a < turn_b ? -1 : turn_a == turn_b ? 0 : 1);
}

// (battle, count in and out, out, for whom, map objects too): the active units in the order in which
// the AI looks at them: first the reference unit's allies by HP lost, ailment and SP lost, then the
// others by their turn.
void Native_Battle_TargetCandidates(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32, count_at = ctx.r4.u32, out = ctx.r5.u32, reference = ctx.r6.u32;
  const bool map_objects = ctx.r7.u32 != 0;
  Frame f(ctx, base, 0x240);
  const uint32_t candidates = f.At(0x50);
  const int32_t most = LoadS32(base, count_at);
  Store32(base, count_at, 0);
  Call(sub_82209D60, ctx, base, candidates, 0, 32 * kCandidateSize);
  const auto listed = [&](uint32_t unit, int32_t n) {
    for (int32_t i = 0; i < n; ++i)
      if (Load32(base, candidates + uint32_t(i) * kCandidateSize + kCandidateUnit) == unit) return true;
    return false;
  };

  const uint32_t units = Object(base, kUnits);
  const int32_t unit_count = LoadS32(base, units + 8);
  int32_t n = 0;
  for (int32_t i = 0; i < unit_count; ++i) {
    if (n >= most) return;  // no room: the caller gets none at all
    const uint32_t unit = Call(sub_820CB220, ctx, base, units + 4, i);
    if (unit == 0 || Load32(base, unit + kState) != 0 || Load32(base, unit + kSide) == 0) continue;
    if (listed(unit, n)) continue;
    const uint32_t entry = candidates + uint32_t(n) * kCandidateSize;
    Store32(base, entry + kCandidateUnit, unit);
    Store16(base, entry + 2, uint16_t(i));
    if (reference != 0 && Call(sub_8211CCC8, ctx, base, reference, unit) != 0) {
      const uint32_t hp_lost = Load32(base, unit + kMaxHp) - Load32(base, unit + kHp);
      const uint32_t sp_lost = Load32(base, unit + kMaxSp) - Load32(base, unit + kSp);
      const uint32_t ailment = Load32(base, unit + kAilment) != 0 ? 0x1000 : 0;
      Store32(base, entry + kCandidateKey, 0x80000000 | (hp_lost << 13 & 0x7FFFE000) | ailment | (sp_lost & 0xFFF));
    }
    // Its next turn, looked up in both rounds.
    const int32_t last = int32_t(Load32(base, battle + kOrderCount) * 2 - 1);
    int32_t turn = LoadS32(base, battle + kOrderIndex);
    while (turn <= last && Load32(base, battle + kOrder + uint32_t(turn) * 4) != unit) ++turn;
    Store16(base, entry, uint16_t(turn <= last ? turn : 100));
    ++n;
  }
  constexpr uint32_t kCompare = 0x82114910;  // TargetCandidate_Compare
  Call(sub_8220AE40, ctx, base, candidates, n, kCandidateSize, kCompare);

  const auto add = [&](uint32_t object) {
    Store32(base, out + Load32(base, count_at) * 4, object);
    Store32(base, count_at, Load32(base, count_at) + 1);
  };
  for (int32_t i = 0; i < n; ++i) {
    if (LoadS32(base, count_at) >= most) return;
    const uint32_t unit = Load32(base, candidates + uint32_t(i) * kCandidateSize + kCandidateUnit);
    if (unit != 0) add(unit);
  }
  if (!map_objects) return;
  const Range objects = Elements(base, Object(base, kMapObjects), kObjectSize);
  for (uint32_t object = objects.begin; object < objects.end; object += kObjectSize) {
    if (LoadS32(base, count_at) >= most) return;
    if (object != 0 && Load32(base, object + kState) == 0) add(object);
  }
}

// (_, kind 0, 2 or 4, tile): puts the battle's one marker on a tile; the old one ends with an effect.
void Native_Battle_PlaceMarker(PPCContext& ctx, u8* base) {
  const uint32_t kind = ctx.r4.u32, tile = ctx.r5.u32;
  Frame f(ctx, base, 0xA0);
  const uint32_t position = f.At(0x50);
  const uint32_t table = Object(base, kBoostTable), terrain = Object(base, kTerrain);
  const uint32_t marker = Call(sub_820CB220, ctx, base, table + Load32(base, Load32(base, table) + 4) + 4, 0);
  if (marker == 0) return Ret(ctx, 0);
  constexpr uint32_t kPlaced = 3, kMarkerKind = 4, kEffect = 8;
  if (const uint32_t old = Load32(base, marker + kEffect); old != 0) {
    Call(sub_820CCA80, ctx, base, old, 0);
    Store32(base, marker + kEffect, 0);
  }
  if (Load8(base, marker + kPlaced) != 0) {
    Call(sub_820F2530, ctx, base, terrain, LoadS8(base, marker), LoadS8(base, marker + 1), position);
    Call(sub_82176720, ctx, base, Call(sub_821762E8, ctx, base, 0x941EC), position, 0);
  } else {
    Store8(base, marker + kPlaced, 1);
  }
  Store32(base, marker + kMarkerKind, kind);
  Store8(base, marker, Load8(base, tile));
  Store8(base, marker + 1, Load8(base, tile + 1));
  const uint32_t id = kind == 0 ? 0x58480 : kind == 2 ? 0x58548 : kind == 4 ? 0x584E4 : 0;
  const uint32_t effect = Call(sub_821762E8, ctx, base, id);
  Store32(base, marker + kEffect, effect);
  if (effect != 0) {
    Store32(base, effect + 0x164, 0);
    const uint32_t shown = Load32(base, effect + 8);
    Call(sub_820F2530, ctx, base, terrain, LoadS8(base, tile), LoadS8(base, tile + 1), position);
    CallVirtual(shown, 8, ctx, base, position, 0);
  }
  Call(sub_821761F8, ctx, base, 0x4C728E);
}

// ---- Carrying out an attack

// (attack, attacker, target count, targets, action, mode, direction or 0): starts an attack and rolls
// what it does to each target. A combo goes on only among allies of the acting unit.
void Native_BattleAttack_Start(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, attacker = ctx.r4.u32, targets = ctx.r6.u32, direction = ctx.r9.u32;
  const int32_t count = ctx.r5.s32, action = ctx.r7.s32, mode = ctx.r8.s32;
  Frame f(ctx, base, 0xB0);
  Call(sub_82209D60, ctx, base, attack, 0, kAttackSize);
  const uint32_t swapped = Load8(base, attacker + 0x19E) & 1 ? kSwapped : 0;
  Store32(base, attack + kFlags, (Load32(base, attack + kFlags) & ~kSwapped) | swapped);
  Store32(base, attack + kAttacker, attacker);
  Store32(base, attack + kAction, uint32_t(action));
  Store32(base, attack + kMode, uint32_t(mode));
  if (direction != 0) Copy16(base, attack + kDirection, direction);
  if (Call(sub_8211CCC8, ctx, base, Load32(base, attack + kActor), attacker) == 0) {
    Store32(base, attacker + kHitsTaken, 0);
    SetComboHits(ctx, base, attack, 0);
    SetComboDamage(ctx, base, attack, 0);
  }
  for (int32_t i = 0; i < count; ++i)
    Call(sub_82114F40, ctx, base, attack, attacker, Load32(base, targets + uint32_t(i) * 4), action, mode, direction);
  if (Call(sub_8211F498, ctx, base, attacker, action) != 0)
    PlaceSpecialEffect(ctx, base, attacker, action, attacker, f.At(0x50));
  Call(sub_821761F8, ctx, base, Call(sub_8211F4B8, ctx, base, attacker, action));
  Call(sub_821761F8, ctx, base, Call(sub_8211F4F8, ctx, base, attacker, action));
}

// (attack, attacker, target, action, mode): one more entry, with the result rolled for a unit; a map
// object is always hit.
void Native_BattleAttack_AddTarget(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, attacker = ctx.r4.u32, target = ctx.r5.u32;
  const int32_t action = ctx.r6.s32, mode = ctx.r7.s32;
  Frame f(ctx, base, 0xA0);
  const auto entry_at = [&] { return attack + kEntries + Load32(base, attack + kEntryCount) * kEntrySize; };
  const uint32_t kind = Load32(base, target + kKind);
  if (kind == kKindUnit && target != 0) {
    const uint32_t rules = Global(ctx, base, kRules);
    Call(sub_820D1218, ctx, base, rules, attacker, target, action, mode, 0, entry_at());
  } else if (kind == kKindObject && target != 0) {
    Store32(base, entry_at(), Load32(base, entry_at()) | kHit);
  }
  const uint32_t entry = entry_at(), result = Load32(base, entry);
  const uint32_t flags = (result & kHit ? kSomeHit : 0) | (result & kCritical ? kSomeCritical : 0) |
                         (result & kEntryBit28 ? kSomeBit28 : 0);
  if (flags != 0) Store32(base, attack + kFlags, Load32(base, attack + kFlags) | flags);
  Store32(base, entry + kTarget, target);
  Store32(base, attack + kEntryCount, Load32(base, attack + kEntryCount) + 1);
  if (Call(sub_8211F498, ctx, base, attacker, action) == 0)
    PlaceSpecialEffect(ctx, base, attacker, action, target, f.At(0x50));
}

// (attack): the motions, voices and numbers of the targets it misses.
void Native_BattleAttack_PlayDodges(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i < LoadS32(base, attack + kEntryCount); ++i) {
    const uint32_t entry = attack + kEntries + uint32_t(i) * kEntrySize;
    if (Load32(base, entry) & kHit) continue;
    const uint32_t target = Load32(base, entry + kTarget);
    if (target == 0 || Load32(base, target + kKind) != kKindUnit) continue;
    Call(sub_82120EF0, ctx, base, target + kMotion, 0xB);
    Call(sub_821761F8, ctx, base, Call(sub_8211F520, ctx, base, target));
    if (Call(sub_8211EE08, ctx, base, target, 6) != 0) Call(sub_820E89C0, ctx, base, target, 0);
  }
}

namespace {

// An attack's entry on a unit.
void ApplyToUnit(PPCContext& ctx, u8* base, uint32_t attack, uint32_t entry, uint32_t unit) {
  if (Load32(base, attack + kAction) != kActionDelayed) {
    const uint32_t result = Load32(base, entry);
    const int32_t morale = (result & kHit ? 0 : -2) + (result & kCritical ? 2 : 0);
    if (morale != 0) Call(sub_8211D8C8, ctx, base, Load32(base, attack + kAttacker), morale, 1);
  }
  if (Load32(base, entry) & kHit) {
    if (Call(sub_8211D7F8, ctx, base, unit, 1) != 0) StoreF32(base, entry + kDamage, 0.0f);
    if (HitCounts(ctx, base, attack, unit)) CountHit(ctx, base, attack, unit, ToInt(LoadF32(base, entry + kDamage)));
    Call(sub_8211E5D0, ctx, base, unit);
    Call(sub_8211FBB8, ctx, base, unit, 0);
    const uint32_t critical = Load32(base, entry) & kCritical ? 1 : 0;
    Call(sub_82115238, ctx, base, attack, Load32(base, attack + kAttacker), unit, ToInt(LoadF32(base, entry + kDamage)),
         critical, 1, 1);
    if (!(Load32(base, attack + kFlags) & kSwapped) && Load32(base, attack + kMode) != kModeKeepsTurn) {
      const uint32_t rules = Global(ctx, base, kRules);
      Call(sub_820D0A08, ctx, base, rules, Load32(base, attack + kAttacker), unit, Load32(base, attack + kAction), entry);
    }
    // A unit that is pushed away falls, if it does, where it lands.
    const int32_t reaction = LoadS16(base, entry + kReaction);
    const bool pushed = (reaction == kReactPush || reaction == kReactPull) &&
                        (LoadF32(base, attack + kDirection) != 0.0f || LoadF32(base, attack + kDirection + 8) != 0.0f);
    if (!pushed) {
      Call(sub_821156C8, ctx, base, attack, unit);
    } else if (reaction == kReactPull) {
      StoreNegated(base, entry + kPush, attack + kDirection);
    } else {
      Copy16(base, entry + kPush, attack + kDirection);
    }
    AddLaunchEffect(ctx, base, unit, entry);
  } else {
    Store32(base, unit + kHitsTaken, 0);
    Call(sub_820E8708, ctx, base, unit, 0, 0, 0);
  }
  Store32(base, attack + kFlags, Load32(base, attack + kFlags) | kApplied);
  if (Load32(base, entry) & kCondition6) Call(sub_8211EE30, ctx, base, unit, 6, 0);
}

// An attack's entry on a map object: it breaks, or plays what it does, and gives its items.
void ApplyToObject(PPCContext& ctx, u8* base, uint32_t attack, uint32_t entry, uint32_t object) {
  Store32(base, entry, Load32(base, entry) | kHit);
  if (Load32(base, object + kObjectType) == 1) {
    Store32(base, object + kHp, 0);
    Call(sub_82121D80, ctx, base, object, 1);
  }
  if (Load32(base, object + kWasHit) == 0) AddCombo(ctx, base, attack, 1);
  if (Load32(base, object + kObjectBusy) != 0) return;
  Call(sub_82121C18, ctx, base, object);
  Call(sub_82121B90, ctx, base, object, Load32(base, attack + kAttacker));
  Call(sub_82121A58, ctx, base, object);
  if (Load32(base, object + kObjectType) != 0 || Load32(base, Load32(base, attack + kAttacker) + kSide) != 1) return;
  bool any = false;
  for (uint32_t i = 0; i < 3; ++i) {
    const int32_t item = LoadS32(base, object + kObjectItems + i * 4);
    if (item <= 0) continue;
    any = true;
    if (HasItemRoom(base, attack)) AddItem(base, attack, uint32_t(item));
  }
  if (any) Call(sub_82121B10, ctx, base, object, 0);
}

}  // namespace

// (attack, entry): what one entry does to its target, and the effects and sound of the hit.
void Native_BattleAttack_ApplyHit(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, entry = ctx.r4.u32;
  Frame f(ctx, base, 0xB0);
  const uint32_t target = Load32(base, entry + kTarget), kind = Load32(base, target + kKind);
  if (kind == kKindUnit && target != 0) {
    ApplyToUnit(ctx, base, attack, entry, target);
  } else {
    ApplyToObject(ctx, base, attack, entry, kind == kKindObject ? target : 0);
  }
  Store32(base, target + kWasHit, 1);
  if (!(Load32(base, entry) & kHit)) return;

  const uint32_t attacker = Load32(base, attack + kAttacker), toward = f.At(0x60);
  const auto from_target = [&](uint32_t axis) {
    return LoadF32(base, attacker + kPosition + axis) - LoadF32(base, target + kPosition + axis);
  };
  StoreF32(base, toward, from_target(0));
  StoreF32(base, toward + 4, 0.0f);
  StoreF32(base, toward + 8, from_target(8));
  const auto play = [&](uint32_t id) {
    const uint32_t effect = Call(sub_821762E8, ctx, base, id);
    Call(sub_8211CBE8, ctx, base, target, effect, 4, toward, 0);
  };
  const uint32_t effect = Call(sub_8211F4A8, ctx, base, attacker, Load32(base, attack + kAction));
  if (int32_t(effect) > 0) play(effect);
  if (Load32(base, attack + kFlags) & kSwapped) play(0x583B8);
  StartHitColor(ctx, base, target);
  Call(sub_821761F8, ctx, base,
       Call(sub_8211F4D8, ctx, base, Load32(base, attack + kAttacker), Load32(base, attack + kAction)));
}

// (attack, attacker, target): rolls and applies a hit that comes after the attack.
void Native_BattleAttack_DelayedHit(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, attacker = ctx.r4.u32, target = ctx.r5.u32;
  Frame f(ctx, base, 0xC0);
  if (Load32(base, target + kState) != 0 || Load32(base, target + kKind) != kKindUnit) return;
  const uint32_t entry = f.At(0x50);
  ClearLocal(base, entry, kEntrySize);
  Call(sub_820D1218, ctx, base, Global(ctx, base, kRules), attacker, target, kActionDelayed, 0, 0, entry);
  Store32(base, entry + kTarget, target);
  Store32(base, attack + kAction, kActionDelayed);
  Call(sub_82116DB8, ctx, base, attack, entry);
  Call(sub_8211AA48, ctx, base, Object(base, kFx), attacker, target, entry);
}

// (attack): applies all its entries, pays the attacker's side, sets the conditions that its action
// leaves on the attacker, shakes the screen on a hit, and empties the list.
void Native_BattleAttack_Finish(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const auto attacker = [&] { return Load32(base, attack + kAttacker); };
  for (int32_t i = 0; i < LoadS32(base, attack + kEntryCount); ++i)
    Call(sub_82116DB8, ctx, base, attack, attack + kEntries + uint32_t(i) * kEntrySize);
  if (Load32(base, attack + kMode) == kModeNormal && attacker() == Load32(base, attack + kActor)) {
    const uint32_t gain = Call(sub_82112A20, ctx, base, Load32(base, attack + kAction)) * 3;
    Call(sub_8211D7F0, ctx, base, attacker(), gain);
    if (Load32(base, attacker() + kSide) == 1) Call(sub_821143D8, ctx, base, attack, gain);
  }
  if (const int32_t count = LoadS32(base, attack + kEntryCount); count > 0)
    Call(sub_8211A8F0, ctx, base, Object(base, kFx), attacker(), attack + kEntries, count);
  RebuildNextRound(ctx, base, attack);
  if (Load32(base, attacker() + kSide) == 1 && !(Load32(base, attack + kFlags) & kSomeHit)) {
    SetComboHits(ctx, base, attack, 0);
    SetComboDamage(ctx, base, attack, 0);
  }
  if (Load32(base, attack + kFlags) & kApplied) {
    const int32_t action = LoadS32(base, attack + kAction);
    const auto set = [&](int32_t condition) { Call(sub_8211EE30, ctx, base, attacker(), condition, 0); };
    if (action >= 1 && action <= 5) {
      if (action <= 3 && Load32(base, attack + kMode) != kModeNoWait) set(0xA);
      if (action >= 3) set(0xB);
      set(0xC);
    }
  }
  const uint32_t patterns = Global(ctx, base, kPatterns), flags = Load32(base, attack + kFlags);
  if ((flags & kSomeHit) && (flags & kApplied)) {
    uint32_t strength = 0;
    if (flags & kSwapped) {
      strength = 2;
    } else if (flags & kSomeCritical) {
      strength = 1;
      const uint32_t camera = Global(ctx, base, kCamera);
      if (camera != 0) Call(sub_820C76A8, ctx, base, camera, 1.0f, 1.5f, 24.0f);
    }
    const uint32_t pattern = patterns + 0x70 + strength * 0x18;
    if (pattern != 0) {
      Call(sub_82117F98, ctx, base, pattern);
      Store32(base, Load32(base, kBattleObjects) + kPattern, pattern);
    }
  }
  Store32(base, attack + kEntryCount, 0);
  Call(sub_82209D60, ctx, base, attack + kEntries, 0, kAttackSize - kEntries);
}

// (pattern): from the start again.
void Native_EffectPattern_Restart(PPCContext& ctx, u8* base) {
  const uint32_t pattern = ctx.r3.u32;
  const int32_t count = LoadS32(base, pattern + 0xC);
  Store32(base, pattern + 0x10, 0);
  Store32(base, pattern + 4, 1);
  if (count <= 0) return;
  int32_t i = 0;
  do {
    const uint32_t element = Load32(base, Load32(base, pattern) + uint32_t(i) * 4);
    StoreF32(base, element + 4, 0.0f);
  } while (++i < LoadS32(base, pattern + 0xC));
}

// ---- Damage, healing and defeat

// (rate in f1, level a, level b): how much b's level over a's is worth: 1 + rate per level above,
// less and less below.
void Native_Rules_LevelDiffScale(PPCContext& ctx, u8* base) {
  const int32_t above = int32_t(ctx.r4.u32 - ctx.r3.u32);
  const float one = LoadF32(base, 0x82000CEC);
  if (above == 0) return RetF(ctx, one);
  if (above < 0) {
    const float below = float(int32_t(0u - uint32_t(above)));
    return RetF(ctx, one - below / (below + LoadF32(base, 0x820039B8)));
  }
  RetF(ctx, MulAdd(float(above), float(ctx.f1.f64), one));
}

// (unit): how much a collision or an explosion hurts it. With condition 0x2E its luck may save it;
// 0x2F and 0x29 soften the blow, and so does lying down.
void Native_BattleUnit_EnvDamageScale(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  if (Call(sub_8211EE08, ctx, base, unit, 0x2E) != 0) {
    const int32_t luck = LoadS32(base, unit + kLuck);
    if (int32_t(Call(sub_82176170, ctx, base, 100)) < luck) return RetF(ctx, 0.0f);
  }
  float scale = 1.0f;
  if (Call(sub_8211EE08, ctx, base, unit, 0x2F) != 0) {
    scale = 0.5f;
  } else if (Call(sub_8211EE08, ctx, base, unit, 0x29) != 0) {
    scale = 0.75f;
  }
  RetF(ctx, (Call(sub_8211F088, ctx, base, unit) != 0 ? 0.5f : 1.0f) * scale);
}

// (attack, attacker or 0, target, damage, critical, the attacker gets SP, show the number): the share
// of its HP that the target loses gives SP to both and leader points to side 1, more with high morale
// and for hits in a row.
void Native_BattleAttack_DealDamage(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, attacker = ctx.r4.u32, target = ctx.r5.u32, critical = ctx.r7.u32;
  const int32_t damage = ctx.r6.s32;
  const bool gives_sp = ctx.r8.u32 != 0, show = ctx.r9.u32 != 0;
  Frame f(ctx, base, 0xC0);
  const int32_t hp = LoadS32(base, target + kHp), lost = damage > hp ? hp : damage;
  Call(sub_8211E1E0, ctx, base, target, int32_t(0u - uint32_t(damage)));
  if (lost > 0) {
    const float share = float(lost) * 100.0f / float(LoadS32(base, target + kMaxHp));
    const auto at_least = [](int32_t least, float v) { return ToInt(v) < least ? least : ToInt(v); };
    if (attacker != 0) {
      if (gives_sp) Call(sub_8211D7F0, ctx, base, attacker, at_least(1, share * 0.5f));
      if (Load32(base, attacker + kSide) == 1) {
        constexpr float kMoraleBonus[3] = {0.5f, 1.0f, 1.5f};
        const uint32_t step = Call(sub_8211D8B0, ctx, base, attacker);
        const float morale = step < 3 ? kMoraleBonus[step] : 0.0f;
        const float row = float(int32_t(Load32(base, target + kHitsTaken) - 1)) * 0.25f;
        const float streak = row > 1.0f ? 1.0f : row < 0.0f ? 0.0f : row;
        Call(sub_821143D8, ctx, base, attack, at_least(1, (streak + morale) * share * 0.5f));
      }
    }
    Call(sub_8211D7F0, ctx, base, target, at_least(2, share * 2.0f));
  }
  if (show) Call(sub_820E8708, ctx, base, target, damage, critical, 1);
}

// (attack, healer or 0, target, amount, show the number): a side-1 healer earns experience for the
// share of the HP it gives back.
void Native_BattleAttack_Heal(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, healer = ctx.r4.u32, target = ctx.r5.u32;
  const int32_t amount = ctx.r6.s32;
  const bool show = ctx.r7.u32 != 0;
  Frame f(ctx, base, 0xA0);
  if (Earns(base, healer)) {
    const int32_t max_hp = LoadS32(base, target + kMaxHp);
    if (max_hp > 0) {
      const int32_t missing = int32_t(uint32_t(max_hp) - Load32(base, target + kHp));
      const int32_t healed = amount > missing ? missing : amount;
      const float scale = LevelScale(ctx, base, healer, target, 0.1f);
      const float earned = float(healed) / float(max_hp) * LuckFactor(base, healer) * scale;
      Store32(base, attack + kExp, Load32(base, attack + kExp) - uint32_t(ToInt(earned * -1.2f)));
    }
  }
  Call(sub_8211E1E0, ctx, base, target, amount);
  if (show) Call(sub_820E8758, ctx, base, target, amount);
}

// (attack, actor or 0, target): ends the target's ailment, if it has one.
void Native_BattleAttack_CureAilment(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, actor = ctx.r4.u32, target = ctx.r5.u32;
  Frame f(ctx, base, 0x80);
  if (Load32(base, target + kAilment) == 0) return;
  Call(sub_8211E330, ctx, base, target, 0);
  EarnForSupport(ctx, base, attack, actor, target);
}

// (attack, actor, target, amount, show the number): a side-1 actor earns 5 points and a random part
// of its luck.
void Native_BattleAttack_RestoreSp(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, actor = ctx.r4.u32, target = ctx.r5.u32;
  const int32_t amount = ctx.r6.s32;
  const bool show = ctx.r7.u32 != 0;
  Frame f(ctx, base, 0x80);
  if (Earns(base, actor)) {
    const uint32_t luck = Load32(base, actor + kLuck);
    const uint32_t roll = Call(sub_82176170, ctx, base, -1);
    Store32(base, attack + kExp, Load32(base, attack + kExp) + (luck ? roll % luck : roll) + 5);
  }
  Call(sub_8211D7F0, ctx, base, target, amount);
  if (show) Call(sub_820E87C8, ctx, base, target, amount);
}

namespace {

// Experience for a defeated enemy: by its level, the actor's luck with a random part, and up to a
// fifth more for the hits the actor has taken in a row.
void EarnForDefeat(PPCContext& ctx, u8* base, uint32_t attack, uint32_t unit) {
  const uint32_t unit_level = Call(sub_8211F220, ctx, base, unit);
  const uint32_t actor_level = Call(sub_8211F220, ctx, base, Load32(base, attack + kActor));
  const float level = CallF(sub_821151C0, ctx, base, actor_level, unit_level, 0.25f);
  const uint32_t actor = Load32(base, attack + kActor);
  const int32_t fives = int32_t(Load32(base, actor + kHitsTaken) - 1) / 5;
  const float row = float(((fives > 4 ? 4 : fives) + 20) * 5) * 0.01f;
  const uint32_t roll = Call(sub_82176170, ctx, base, Load32(base, actor + kLuck));
  const float luck = float(roll + 100) * 0.01f;
  const float bonus = Call(sub_8211EE08, ctx, base, Load32(base, attack + kActor), 0x34) != 0 ? 1.2f : 1.0f;
  const float earned = bonus * luck * row * level;
  Store32(base, attack + kExp, uint32_t(ToInt(MulAdd(earned, 200.0f, float(LoadS32(base, attack + kExp))))));
}

// The defeated unit's items: one by chance, one for enough hits in a row (each once, +1A0 and +1A1),
// and what happened to it last.
void CollectDrops(PPCContext& ctx, u8* base, uint32_t attack, uint32_t unit) {
  constexpr uint32_t kDropped1 = 0x1A0, kDropped2 = 0x1A1;
  const auto drop = [&](uint32_t item, uint32_t taken) {
    if (!HasItemRoom(base, attack)) return;
    AddItem(base, attack, item);
    Store8(base, unit + taken, 1);
  };
  if (Load8(base, unit + kDropped1) == 0) {
    const uint32_t item = Call(sub_8211F258, ctx, base, unit);
    if (int32_t(item) > 0) {
      const uint32_t luck = Load32(base, Load32(base, attack + kActor) + kLuck);
      const int32_t chance = int32_t(Call(sub_8211F268, ctx, base, unit) + luck);
      if (int32_t(Call(sub_82176170, ctx, base, 100)) < chance) drop(item, kDropped1);
    }
  }
  if (Load8(base, unit + kDropped2) == 0) {
    const uint32_t item = Call(sub_8211F260, ctx, base, unit);
    if (int32_t(item) > 0) {
      const int32_t hits = LoadS32(base, unit + kHitsTaken);
      if (hits >= int32_t(Call(sub_8211F270, ctx, base, unit))) drop(item, kDropped2);
    }
  }
  for (int32_t i = 0; i < 3; ++i) {
    const uint32_t item = Call(sub_82120040, ctx, base, unit, i);
    if (int32_t(item) > 0 && HasItemRoom(base, attack)) AddItem(base, attack, item);
  }
}

}  // namespace

// (attack, unit): if the unit has no HP left, takes it out of the battle: turn order, morale, score,
// and experience and items when side 1 did it. Returns whether it was defeated now.
void Native_BattleAttack_CheckDefeat(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, unit = ctx.r4.u32;
  Frame f(ctx, base, 0xA0);
  if ((Load32(base, unit + kState) & kDefeated) || LoadS32(base, unit + kHp) > 0) return Ret(ctx, 0);
  Call(sub_821761F8, ctx, base, Load32(base, unit + kSide) == 1 ? 0x4C7267 : 0x4C7268);
  Store32(base, attack + kFlags, Load32(base, attack + kFlags) | kSomeDefeat);
  Call(sub_8211E950, ctx, base, unit, 1);
  Call(sub_82114648, ctx, base, attack, unit);
  if (Load32(base, unit + kSide) == 1) Increment16(base, Load32(base, attack + kRecord) + kLosses);

  const auto actor = [&] { return Load32(base, attack + kActor); };
  const auto attacker = [&] { return Load32(base, attack + kAttacker); };
  if (actor() != 0 && attacker() != 0 && Call(sub_8211CCC8, ctx, base, actor(), attacker()) != 0) {
    Call(sub_8211D8C8, ctx, base, actor(), 3, 1);
  } else {
    Call(sub_8211D8C8, ctx, base, unit, -3, 0);
  }
  if (Earns(base, actor()) && Earns(base, attacker())) {
    const bool standby = Call(sub_8211F208, ctx, base, unit) != 0;
    Increment16(base, Load32(base, attack + kRecord) + (standby ? kKillsStandby : kKills));
    EarnForDefeat(ctx, base, attack, unit);
    CollectDrops(ctx, base, attack, unit);
  }
  Ret(ctx, 1);
}

// (battle): the same for every unit and map object, then the order without them.
void Native_Battle_CheckAllDefeated(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const Range units = Units(base);
  for (uint32_t unit = units.begin; unit != units.end; unit += kUnitSize) Call(sub_821156C8, ctx, base, battle, unit);
  const Range objects = Elements(base, Object(base, kMapObjects), kObjectSize);
  for (uint32_t object = objects.begin; object != objects.end; object += kObjectSize)
    Call(sub_82115A28, ctx, base, battle, object);
  RebuildNextRound(ctx, base, battle);
}

// (attack, unit, what it hit or 0, force): a unit in flight ran into something. It takes a quarter of
// the force as damage, and so does a unit it hits.
void Native_BattleAttack_CollisionDamage(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, unit = ctx.r4.u32, other = ctx.r5.u32;
  const int32_t quarter = ctx.r6.s32 >> 2;
  Frame f(ctx, base, 0x130);
  const uint32_t entry = f.At(0xA0), other_entry = f.At(0x60);
  ClearLocal(base, entry, 0x40);
  ClearLocal(base, other_entry, 0x40);
  const float damage = float(quarter < 0 ? 1 : quarter);
  Store32(base, entry, kHit);
  StoreF32(base, entry + kDamage, CallF(sub_821142F0, ctx, base, unit) * damage);
  EnvironmentHit(ctx, base, attack, unit, entry, false);
  StartHitColor(ctx, base, unit);
  if (other != 0) {
    Store32(base, other_entry, kHit);
    const uint32_t kind = Load32(base, other + kKind);
    if (kind == kKindUnit) {
      StoreF32(base, other_entry + kDamage, CallF(sub_821142F0, ctx, base, other) * damage);
      EnvironmentHit(ctx, base, attack, other, other_entry, true);
    } else if (kind == kKindObject) {
      if (Load32(base, other + kObjectType) != 0) Store32(base, other + kHp, 0);
      if (Load32(base, other + kWasHit) == 0) AddCombo(ctx, base, attack, 1);
      Call(sub_82121C18, ctx, base, other);
    }
    StartHitColor(ctx, base, other);
    Store32(base, other + kWasHit, 1);
  }
  Call(sub_8211A990, ctx, base, Object(base, kFx), unit, other, entry, other != 0 ? other_entry : 0);
}

namespace {

// An explosion on a unit next to it: a tenth of its HP, and it is pushed away.
void BlastUnit(PPCContext& ctx, u8* base, uint32_t attack, uint32_t source, uint32_t unit, uint32_t entry, uint32_t local) {
  const int32_t hp = LoadS32(base, unit + kHp);
  StoreF32(base, entry + kDamage, CallF(sub_821142F0, ctx, base, unit) * float(hp / 10));
  EnvironmentHit(ctx, base, attack, unit, entry, true);
  if (Call(sub_820CFDD0, ctx, base, unit) == 0) return;
  Store16(base, entry + kReaction, kReactPush);
  Store8(base, entry + kReaction + 2, 1);
  Copy16(base, entry + kPush, Call(sub_820CFE28, ctx, base, local, source + kTile, unit + kTile));
}

void BlastObject(PPCContext& ctx, u8* base, uint32_t attack, uint32_t object) {
  if (Load32(base, object + kObjectType) != 0) {
    Store32(base, object + kHp, 0);
    Call(sub_82121D80, ctx, base, object, 1);
  }
  if (Load32(base, object + kWasHit) == 0) AddCombo(ctx, base, attack, 1);
}

}  // namespace

// (attack, map object): the object explodes and hits what stands on the four tiles next to it at the
// same height.
void Native_BattleAttack_ObjectBlast(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, source = ctx.r4.u32;
  Frame f(ctx, base, 0x140);
  const uint32_t occupants = Object(base, kOccupants);
  Store32(base, source + kHp, 0);
  Call(sub_82121D80, ctx, base, source, 1);
  if (Load32(base, source + kWasHit) == 0) AddCombo(ctx, base, attack, 1);
  Store32(base, source + kWasHit, 1);
  StartHitColorOnce(ctx, base, source);
  Call(sub_821761F8, ctx, base, 0x4C72A5);
  const int32_t x = Load8(base, source + kTile), y = Load8(base, source + kTile + 1);
  constexpr int32_t kNeighbours[4][2] = {{-1, 0}, {0, -1}, {1, 0}, {0, 1}};
  for (const auto& [dx, dy] : kNeighbours) {
    const uint32_t target = Call(sub_8211D3F0, ctx, base, occupants, int8_t(x + dx), int8_t(y + dy));
    if (target == 0) continue;
    if (Load16(base, target + kHeight) != Load16(base, source + kHeight)) {
      Store32(base, target + kWasHit, 1);  // out of the blast's height, but marked all the same
      continue;
    }
    const uint32_t entry = f.At(0x80);
    ClearLocal(base, entry, 0x40);
    Store32(base, entry, kHit);
    const uint32_t kind = Load32(base, target + kKind);
    if (kind == kKindUnit) {
      BlastUnit(ctx, base, attack, source, target, entry, f.At(0x70));
    } else if (kind == kKindObject) {
      BlastObject(ctx, base, attack, target);
    }
    StartHitColorOnce(ctx, base, target);
    Call(sub_8211A728, ctx, base, Object(base, kFx), source, target, entry);
    Store32(base, target + kWasHit, 1);
  }
}

// ---- Skills

// (attack, caster, target, damage or minus the HP given back, last hit, direction 0 to 3 or 4 for none,
// skill, entry): one hit of a skill. Only the last one has the skill's other effects.
void Native_BattleSkill_ApplyHit(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, caster = ctx.r4.u32, target = ctx.r5.u32, direction = ctx.r8.u32;
  const uint32_t skill = ctx.r9.u32, entry = ctx.r10.u32;
  const bool last = ctx.r7.u32 != 0;
  int32_t damage = ctx.r6.s32;
  Frame f(ctx, base, 0xC0);
  constexpr uint32_t kSkillType = 5, kSkillPower = 0xC, kTypeHealing = 7;
  if (Load8(base, skill + kSkillType) == kTypeHealing) {
    if (damage < 0) Call(sub_82115590, ctx, base, attack, caster, target, int32_t(0u - uint32_t(damage)), 1);
    return;
  }
  if (Call(sub_8211D7F8, ctx, base, target, 1) != 0) damage = 0;
  if (Call(sub_8211CD10, ctx, base, caster, target) != 0) CountHit(ctx, base, attack, target, damage);
  Call(sub_8211FBB8, ctx, base, target, 0);
  const bool show = Load8(base, skill + kSkillType) != kTypeHealing && LoadS16(base, skill + kSkillPower) > 0;
  Call(sub_82115238, ctx, base, attack, caster, target, damage, 0, 0, show ? 1 : 0);
  StartHitColor(ctx, base, target);
  if (!last) return;
  Store32(base, target + kWasHit, 1);
  Call(sub_8211E5D0, ctx, base, target);
  Call(sub_820D0118, ctx, base, Global(ctx, base, kRules), caster, target, skill + 0x18, entry);
  const int32_t reaction = direction == 4 ? 0 : LoadS16(base, entry + kReaction);
  if (reaction == kReactPush || reaction == kReactPull) {
    Copy16(base, entry + kPush, Call(sub_82174638, ctx, base, f.At(0x60), direction));
    if (Load16(base, entry + kReaction) == kReactPull) StoreNegated(base, entry + kPush, entry + kPush);
  } else {
    Call(sub_821156C8, ctx, base, attack, target);
  }
  AddLaunchEffect(ctx, base, target, entry);
  Call(sub_8211A7C0, ctx, base, Object(base, kFx), caster, target, 0, entry);
}

namespace {
constexpr uint32_t kSpeed = 4;  // the attribute that decides the turn order
// The HUD's number for a change of each attribute.
constexpr trace::Fn kAttributeNumber[6] = {sub_820E88A8, sub_820E8870, sub_820E8918,
                                           sub_820E8950, sub_820E88E0, sub_820E8988};
}  // namespace

// (attack, caster, target, kind, turns, attribute 0 to 5, change, show the number): a buff of one
// attribute.
void Native_BattleSkill_AttributeBuff(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, caster = ctx.r4.u32, target = ctx.r5.u32, attribute = ctx.r8.u32;
  const uint32_t change = ctx.r9.u32;
  const bool show = ctx.r10.u32 != 0;
  Frame f(ctx, base, 0xA0);
  Call(sub_8211D5F8, ctx, base, target, ctx.r6.u32, ctx.r7.u32, attribute, int8_t(change));
  EarnForSupport(ctx, base, attack, caster, target);
  if (show && attribute < 6) Call(kAttributeNumber[attribute], ctx, base, target, change);
  if (attribute == kSpeed) RebuildNextRound(ctx, base, Object(base, kBattle));
}

// (attack, caster, target, kind, turns, the changes of the six attributes, show the numbers): a buff of
// several attributes. The last four arguments are on the stack.
void Native_BattleSkill_Buff(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, caster = ctx.r4.u32, target = ctx.r5.u32, kind = ctx.r6.u32, turns = ctx.r7.u32;
  const uint32_t stack = ctx.r1.u32;
  const uint32_t change[6] = {ctx.r8.u32,
                              ctx.r9.u32,
                              ctx.r10.u32,
                              Load8(base, stack + 0x57),
                              Load8(base, stack + 0x5F),
                              Load8(base, stack + 0x67)};
  Frame f(ctx, base, 0xC0);
  Store8(base, f.At(0x57), uint8_t(change[5]));  // the ninth argument
  Call(sub_8211D550, ctx, base, target, kind, turns, change[0], change[1], change[2], change[3], change[4]);
  EarnForSupport(ctx, base, attack, caster, target);
  if (Load32(base, stack + 0x6C) != 0) {
    for (uint32_t i = 0; i < 6; ++i)
      if (int8_t(change[i]) != 0) Call(kAttributeNumber[i], ctx, base, target, int8_t(change[i]));
  }
  if (int8_t(change[kSpeed]) != 0) RebuildNextRound(ctx, base, Object(base, kBattle));
}

// ---- A unit pushed away (a task: +10 the unit, +20 its direction, +80 its speed, +94 the next phase)

// (task, unit, speed, height, direction): the task's virtual function 6.
void Native_Knockback_Start(PPCContext& ctx, u8* base) {
  const uint32_t task = ctx.r3.u32, unit = ctx.r4.u32, height = ctx.r5.u32, direction = ctx.r6.u32;
  const float speed = float(ctx.f1.f64);
  Frame f(ctx, base, 0x60);
  const uint32_t vtable = Load32(base, task);
  Store32(base, task + 0x10, unit);
  StoreF32(base, task + 0x80, speed);
  Store32(base, task + 0x30, height);
  CopyVector(base, task + 0x20, direction);
  Store32(base, task + 0x94, 1);
  StoreF32(base, task + 0x84, 0.0f);
  CallPtr(Load32(base, vtable + 0x10), ctx, base, task, 0);
  Ret(ctx, 1);
}

// (task): the flight begins at the unit's place (+40), and the unit faces where it came from (+70).
void Native_Knockback_Launch(PPCContext& ctx, u8* base) {
  const uint32_t task = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  const auto unit = [&] { return Load32(base, task + 0x10); };
  constexpr uint64_t kSigns = 0x8000000080000000;
  const uint32_t from = (task + 0x20) & ~15u, back = (task + 0x70) & ~15u;
  const uint64_t xy = Load64(base, from), zw = Load64(base, from + 8);
  CopyVector(base, task + 0x40, unit() + kPosition);
  Store64(base, back, xy ^ kSigns);
  Store64(base, back + 8, zw ^ kSigns);
  Call(sub_8211CFA8, ctx, base, unit(), task + 0x70);
  Call(sub_82120EE8, ctx, base, unit() + kMotion, 0xE);
  const uint32_t state = unit() + kState;
  Store32(base, state, Load32(base, state) | kFlying);
}

}  // namespace sf3::combat

#endif  // SF3_RETAIL
