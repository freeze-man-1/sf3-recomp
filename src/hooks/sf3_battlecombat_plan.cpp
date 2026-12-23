// sf3 - the battle AI's decision, native (retail build). The list is
// src/sites/retail/battlecombat_plan_sites.h; hooks and check are in sf3_battlecombat.cpp.
//
// AiPlan_Actions decides what a unit does with its turn: where it goes and what it does there. The
// AI's think state (BSAIThink_Update) calls it once per decision, after the movement grid is set up,
// so a unit that attacks and then moves away is two decisions. In address order it
//   1. collects the unit's allies, the enemies it can see and what it may still do this turn,
//   2. rates every tile it can reach: enemies' reach, neighbours, heights, boost points,
//   3. handles special cases that end the decision early: retreating, the standby ability, healing,
//   4. lists the actions it can take (attack, launch attacks, skills) and rates each target of each,
//   5. for every action tries every tile it can be done from and keeps the best (AiPlan_Offer),
//   6. takes the best action, or a support ability, or walks toward a boost point or an enemy.
//
// The outcome: 0x14 bytes like an action's first ones (+0 kind, +4 an ability to use, +8 a skill,
// +C the target's tile), a step of the grid's path to walk to, and for large bosses a tile instead.
//
// A unit is described in sf3_units.cpp, the grid in sf3_movegrid.cpp. Here a cell's bytes are
//   +0 the AI's distance   +1 how near the reachable tiles are (1: reachable)   +2 the weight of what
//   can be hit from it   +3 flags   +4 its value (upper 7 bits; bit 0: the unit is there)
//   +5 its danger   +6 the enemies' threat (AiGrid_ThreatScores)
// A tile is two signed bytes, row and column; a rectangle four: first column, first row, last column,
// last row. A direction is 0 row - 1, 1 row + 1, 2 column - 1, 3 column + 1.
//
// A range or area shape is 6 bytes: +0 kind (ranges: 1 cross, 2 and 3 a cross of two or one tiles,
// 4 diamond, 5 line), +1 reach, +2 area, +3 height mode, +4 whether it also hits units in the air.
// An attack type is 4 bytes: +0 what it does to the target (1 launches it, 2 knocks it down, 3 pushes
// it away, 4 pulls it), +2 by how many tiles, +3 set if it needs the same height.
// Attack kinds are 1 to 3 (levels, costing as much gauge), 4 and 5 (the launch attack and the attack on a
// launched unit), 8 to 10 (own skills) and 11 to 13 (skills from equipment).
//
// The big tables are in the stack frame where the original has them, since the functions called get
// their addresses. At most 26 enemies, 26 allies (the unit first) and 12 actions are considered.
//
// leafgen: calls only.

#ifdef SF3_RETAIL

#include <cstdint>

#include "sf3_trace.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820CB220)  // TableRecords_At
SF3_GUEST(sub_820CB378)  // IdValueList_Find
SF3_GUEST(sub_820D1218)  // Rules_ActionResult, a forecast here
SF3_GUEST(sub_820D3698)  // CharStatus_IsNation11To14
SF3_GUEST(sub_820F24E8)  // Terrain_TileAt
SF3_GUEST(sub_820F8A10)  // MoveGrid_Cell8
SF3_GUEST(sub_820F8A58)  // MoveGrid_Cell4
SF3_GUEST(sub_820F8AD0)  // MoveGrid_Clear4
SF3_GUEST(sub_8210AFC8)  // BoostPoint_MoveValue
SF3_GUEST(sub_8210B050)  // BoostPoint_CellValue
SF3_GUEST(sub_8210B0E0)  // AiGrid_ThreatScores
SF3_GUEST(sub_8210B5E0)  // AiMove_TryTile
SF3_GUEST(sub_8210B710)  // AiTargets_Init
SF3_GUEST(sub_8210B790)  // AiTargets_AddBuffActives
SF3_GUEST(sub_8210B8D8)  // AiTargets_ScoreActives
SF3_GUEST(sub_8210BB40)  // AiTargets_ScoreSupport
SF3_GUEST(sub_8210BCA0)  // AiTargets_Best
SF3_GUEST(sub_8210BD80)  // AiPath_CheapestStart
SF3_GUEST(sub_8210BE30)  // AiMove_CanReach
SF3_GUEST(sub_8210BEC0)  // AiTarget_CanSee
SF3_GUEST(sub_8210BF48)  // AiTargets_ListVisible
SF3_GUEST(sub_8210C020)  // AiPlan_Init
SF3_GUEST(sub_8210C168)  // AiPlan_Offer
SF3_GUEST(sub_82112620)  // BoostPoint_At
SF3_GUEST(sub_82112A20)  // AttackKind_GaugeCost
SF3_GUEST(sub_82113898)  // AttackRange_LineTiles
SF3_GUEST(sub_82113D10)  // AttackRange_DirectionTiles
SF3_GUEST(sub_82113FD8)  // AttackArea_Tiles
SF3_GUEST(sub_82114188)  // AttackRange_Tiles
SF3_GUEST(sub_821165A8)  // Special_UnusableReasons
SF3_GUEST(sub_8211CC70)  // BattleUnit_OnTileList
SF3_GUEST(sub_8211CCC8)  // BattleUnit_IsAlly
SF3_GUEST(sub_8211D3F0)  // UnitList_ActiveAt
SF3_GUEST(sub_8211DAB0)  // BattleUnit_AbilityActive
SF3_GUEST(sub_820CFD20)  // BattleUnit_CanBeLaunched
SF3_GUEST(sub_820CFD78)  // BattleUnit_CanBeKnockedDown
SF3_GUEST(sub_820CFDD0)  // BattleUnit_CanBePushed
SF3_GUEST(sub_8211ECF0)  // BattleUnit_IsCharacterE9
SF3_GUEST(sub_8211ED88)  // BattleUnit_ResistsAilment
SF3_GUEST(sub_8211EE08)  // BattleUnit_HasCondition
SF3_GUEST(sub_8211F058)  // BattleUnit_IsInAir
SF3_GUEST(sub_8211F200)  // BattleUnit_IsLarge
SF3_GUEST(sub_8211F278)  // BattleUnit_IsMelee
SF3_GUEST(sub_8211F288)  // BattleUnit_AttackKind
SF3_GUEST(sub_8211F398)  // BattleUnit_SpecialStandby
SF3_GUEST(sub_8211F3D8)  // BattleUnit_OwnSkill
SF3_GUEST(sub_8211F3F0)  // BattleUnit_EquipSkill
SF3_GUEST(sub_8211F3F8)  // BattleUnit_Lv3Type
SF3_GUEST(sub_8211F400)  // BattleUnit_Ex1Type
SF3_GUEST(sub_8211F408)  // BattleUnit_Ex2Type
SF3_GUEST(sub_8211F410)  // BattleUnit_AttackType
SF3_GUEST(sub_8211F460)  // BattleUnit_AttackRange
SF3_GUEST(sub_8211F468)  // BattleUnit_Ex1Range
SF3_GUEST(sub_8211F470)  // BattleUnit_Ex2Range
SF3_GUEST(sub_8211F478)  // BattleUnit_RangeOf
SF3_GUEST(sub_8211FA70)  // BattleUnit_CannotBeTargeted
SF3_GUEST(sub_8211FAC0)  // BattleUnit_IsUnmovableBoss
SF3_GUEST(sub_8211FB40)  // BattleUnit_IsBoss
SF3_GUEST(sub_8211FBF8)  // BattleUnit_StrainLimit
SF3_GUEST(sub_8211FF78)  // BattleUnit_MoveOr99
SF3_GUEST(sub_821221D8)  // MapObjects_At
SF3_GUEST(sub_82173F30)  // the opposite of a direction
SF3_GUEST(sub_82174618)  // Tile_Distance
SF3_GUEST(sub_821746A0)  // the direction from a tile to another in line with it (4: none)
SF3_GUEST(sub_82175028)  // whether a tile is in a list (count, tiles, tile)
SF3_GUEST(sub_82175080)  // the common part of two rectangles (out, a, b)
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220A910)  // memcpy
#undef SF3_GUEST

namespace sf3::combat {

using namespace sf3::traced;

namespace {

constexpr uint32_t kBattleObjects = 0x825E1FC4;  // a pointer to them
constexpr uint32_t kStateAct = 0x825E2058;       // BSAIAct, +18 the unit it attacked last

// The battle, and its flags about the unit whose turn it is.
constexpr uint32_t kActor = 0x8E4, kFlags = 0xA40;
constexpr uint32_t kHasMoved = 0x40000000, kHasAttacked = 0x20000000, kMayAttack = 0x10000000, kMovesAgain = 0x04000000,
                   kAttacksAgain = 0x02000000;

// A unit.
constexpr uint32_t kHp = 4, kWasHit = 8, kPosition = 0x10, kOut = 0x30, kObjectType = 0x40, kSide = 0x44, kTile = 0x4C,
                   kColumn = 0x4D, kHeight = 0x4E, kObjectKind = 0x74, kGauge = 0x190, kOrderDelay = 0x198,
                   kLevel3Only = 0x19E, kMaxHp = 0x278, kMagicAttack = 0x284, kAttack = 0x288, kInvulnerable = 0x29D,
                   kAilment = 0x2A4, kAilmentTurns = 0x2A8, kStrain = 0x2B4, kOrder = 0x2E0;
constexpr int32_t kCharacter = 1, kObject = 2;  // kObjectType
constexpr uint32_t kGuards = 6, kHealsEarly = 0x57;  // conditions; the second is only known from its effect here

// An ability, and a skill (its record is at +0).
constexpr uint32_t kAbilityId = 1, kAbilityKind = 4, kAbilityAmount = 6, kAbilityCost = 8;
constexpr uint32_t kStandbyWhenWeak = 0x39, kAbilityMove = 2;
constexpr int32_t kCures = 1, kHeals = 2;                 // kAbilityKind
constexpr uint32_t kSkillShape = 8;                       // of the skill
constexpr uint32_t kRecordElement = 4, kRecordKind = 5, kRecordHits = 8, kRecordPower = 0xC, kRecordCost = 0xE,
                   kRecordType = 0x18;
constexpr uint32_t kSupportSkill = 7;  // kRecordKind: for allies

// A grid cell and a terrain tile.
constexpr uint32_t kCellDistance = 0, kCellNear = 1, kCellWeight = 2, kCellFlags = 3, kCellValue = 4, kCellDanger = 5,
                   kCellThreat = 6;
constexpr uint32_t kReachable = 0x80, kInMoveRange = 0x40, kTaken = 0x20, kOnOrderTile = 0x10;  // kCellFlags
constexpr uint32_t kUnrated = 0xF0;                    // a value from here on: nothing has been rated yet
constexpr uint32_t kWalkable = 0x80;                   // the tile's +0
constexpr uint32_t kListed = 0x40000000, kNearReachable = 0x80000000;  // of a 4 byte cell, in the diamond pass

// An action entry (0x28 bytes) and the plan AiPlan_Offer fills.
constexpr uint32_t kActionKind = 0, kActionAbility = 4, kActionSkill = 8, kActionTile = 0xC, kActionDirection = 0x10,
                   kActionScore = 0x14, kActionCost = 0x18, kActionFollowUp = 0x1C, kActionStep = 0x20, kActionTarget = 0x24,
                   kActionSize = 0x28, kActionWords = 5;
constexpr int32_t kMaxActions = 12, kMaxUnits = 26;
constexpr uint32_t kPlanIsAttack = 0, kPlanBest = 0x1C, kPlanTotal = 0x24, kPlanKind = 0x34, kPlanTarget = 0x38,
                   kPlanFollowUp = 0x3C, kPlanDirection = 0x40, kPlanTile = 0x44, kPlanStep = 0x46, kPlanFound = 0x48;

constexpr int32_t kSkill = 8;  // this bit of an attack kind: a skill, from +8 of its entry
constexpr int32_t kFirstEquipSkill = 11, kLastSkill = 13;
constexpr int32_t kAntiAir = 4, kAirCombo = 5;
constexpr int32_t kNoDirection = 4;
enum AttackType { kLaunches = 1, kKnocksDown = 2, kPushes = 3, kPulls = 4 };
enum RangeKind { kCross = 1, kCrossTwo = 2, kCrossOne = 3, kDiamond = 4, kLine = 5 };

// The frame.
constexpr uint32_t kFrameSize = 0xBC00;
constexpr uint32_t kActOut = 0xBC2C, kStepOut = 0xBC34, kTileOut = 0xBC3C;  // in the caller's frame
constexpr uint32_t kStackArgs = 0x54;
constexpr uint32_t kChosenTile = 0x90, kFromTile = 0x94, kMoveRect = 0x98, kActionCount = 0x9C, kNearRect = 0x9C,
                   kEnemyCount = 0xB4, kRange = 0xB8, kRoom = 0xC0, kSafeTile = 0xCC, kOrderTile = 0xCE, kTilesHere = 0xD0,
                   kShape = 0xE0, kNeighbours = 0xE0, kAreaRect = 0xEC, kFromRect = 0xF0, kTilesThere = 0xF4,
                   kUnitTile = 0x118, kRangeCount = 0x11C, kAreaCount = 0x144, kAimTile = 0x14C, kTargetTile = 0x150,
                   kLineTarget = 0x154, kChosenStep = 0x180, kEnemyShape = 0x1A8, kLaunchShape = 0x224, kForecast = 0x250,
                   kPlan = 0x290;
constexpr uint32_t kForecastDamage = kForecast + 4, kForecastAilment = kForecast + 0x2C, kForecastChance = kForecast + 0x30;
constexpr uint32_t kForecastCures = 0x20000000;  // of the forecast's flags
// Per enemy or target, 4 bytes each.
constexpr uint32_t kHpAfter = 0x290, kEnemies = 0x350, kDamage = 0x3F0, kWeights = 0x460, kAllies = 0x4D0, kHarm = 0x860,
                   kInAirReach = 0x8D0, kPerUnitSize = kMaxUnits * 4;
// Per target and attack kind, 0xC bytes a target.
constexpr uint32_t kScores = 0x540, kRelief = 0xE20, kExtra = 0xF60, kPerPartSize = kMaxUnits * 0xC;
constexpr uint32_t kBestCopy = 0x3C0, kTiles = 0x540, kActions = 0x680, kAreaTiles = 0x940, kRangeTiles = 0xA40;
constexpr uint32_t kTileRoom = 0x80;  // of these three lists
constexpr uint32_t kDiamondTiles = 0x10A0;
constexpr uint32_t kMaxDiamondTiles = 0x200;
// Per enemy: whether it can be launched, cannot be knocked down, a count and up to 8 tiles next to it.
constexpr uint32_t kLaunch = 0xB40, kLaunchSize = 0x1C, kLaunchSteady = 4, kLaunchCount = 8, kLaunchRoom = 8;
// Per enemy: a count and up to 32 tiles the launch attack reaches it from.
constexpr uint32_t kFollow = 0x14A0, kFollowSize = 0x44, kFollowRoom = 0x20;
// What pushing an enemy is worth: per number of tiles the attack reaches past it, enemy, direction
// and tiles pushed (0 to 6) a float factor and how far it really goes.
constexpr uint32_t kPush = 0x1B90, kPushSize = 0x9F40;
constexpr uint32_t kPushLengths = 7;

// The locals whose address goes to a call, for the check: how much of each the callee may read.
constexpr trace::Local kLocals[] = {
    {kChosenTile, 2}, {kFromTile, 2},   {kMoveRect, 4},   {kNearRect, 4},   {kEnemyCount, 4}, {kRange, 6},
    {kRoom, 4},       {kSafeTile, 2},   {kOrderTile, 2},  {kTilesHere, 4},  {kShape, 6},      {kAreaRect, 4},
    {kFromRect, 4},   {kTilesThere, 4}, {kUnitTile, 4},   {kRangeCount, 4}, {kAreaCount, 4},  {kAimTile, 4},
    {kTargetTile, 4}, {kLineTarget, 4}, {kChosenStep, 4}, {kEnemyShape, 6}, {kLaunchShape, 6}};

// Factors and limits; the original loads them from the addresses given.
constexpr float kNothing = 0x1.fffffep+127f;  // 82003954, the largest float: no value yet
constexpr float kHalf = 0.5f;                 // 82000E0C
constexpr float kWastes = 0.2f;               // 82000E88: leaves gauge that fits no further attack
constexpr float kNearlyNothing = 0.01f;       // 82000E80
constexpr float kLittle = 0.1f;               // 82001120
constexpr float kLaunchBonus = 1.05f;         // 82003938
constexpr float kSpread = 0.3f;               // 82000E90: how much the weakest target counts more

int32_t Sub(int32_t a, int32_t b) { return int32_t(uint32_t(a) - uint32_t(b)); }
int32_t Add(int32_t a, int32_t b) { return int32_t(uint32_t(a) + uint32_t(b)); }
int32_t Times(int32_t a, int32_t b) { return int32_t(uint32_t(a) * uint32_t(b)); }
int32_t Clamp(int32_t v, int32_t low, int32_t high) { return v < low ? low : v > high ? high : v; }
int32_t Percent(int32_t part, int32_t whole) {  // the original traps on a unit without HP
  return whole == 0 ? 0 : int32_t(int64_t(Times(part, 100)) / whole);
}
uint32_t Bit(uint32_t n) { return (n & 63) < 32 ? 1u << (n & 31) : 0; }  // slw
// An index into a push table: 0 when it is outside.
uint32_t PushIndex(int32_t v) { return v >= 0 && v < int32_t(kPushLengths) ? uint32_t(v) : 0; }

struct Tile {
  int32_t row, column;
};
Tile Neighbour(Tile t, uint32_t direction) {
  switch (direction) {
    case 0: return {t.row - 1, t.column};
    case 1: return {t.row + 1, t.column};
    case 2: return {t.row, t.column - 1};
    default: return {t.row, t.column + 1};
  }
}

// How much an ailment adds to an attack, by the one the target has already and its turns left: more
// if it has none or a milder one, less if this one only prolongs it, nothing if it lasts long enough.
float AilmentFactor(int32_t ailment, int32_t current, int32_t turns) {
  const auto prolongs = [turns](float last_turn, float two_turns) {
    return turns >= 3 ? 0.0f : turns == 2 ? two_turns : last_turn;
  };
  const bool severe = current == 2 || current == 3;
  switch (ailment) {
    case 1: return current == 1 ? prolongs(2.0f, 1.0f) : severe ? 0.0f : 2.0f;
    case 2: return current == 2 ? prolongs(3.0f, 1.5f) : current == 3 ? 0.0f : 3.0f;
    case 3: return current == 3 ? prolongs(4.0f, 3.1f) : 4.0f;
    case 4: return current == 1 || current == 4 || current == 5 ? prolongs(1.5f, 0.5f) : severe ? 0.0f : 1.5f;
    case 5: return current == 1 || current == 5 ? prolongs(2.0f, 1.0f) : severe ? 0.0f : 2.0f;
    default: return 0.0f;
  }
}

class Planner {
 public:
  Planner(PPCContext& ctx, u8* base, const Frame& frame) : ctx(ctx), base(base), f(frame) {}
  void Run(uint32_t goal, uint32_t act_out, uint32_t step_out, uint32_t tile_out);

 private:
  // An attack kind the current action consists of: a basic attack has up to three (level 3, 2 and 1,
  // any of which may be the first), a skill one.
  struct Part {
    int32_t kind = 0;
    int32_t cost = 0;
    uint32_t type = 0;  // the attack type's four bytes

    bool IsSkill() const { return (kind & kSkill) != 0; }
    int32_t Does() const { return int16_t(type >> 16); }
    uint32_t Tiles() const { return PushIndex(int8_t(type >> 8)); }
    bool NeedsSameHeight() const { return (type & 0xFF) != 0; }
  };
  // What each part would do from one tile, over all targets it hits.
  struct Sums {
    float score[3] = {}, relief[3] = {}, total[3] = {};
  };
  // What should follow the attack: how the gauge is best split.
  struct Chain {
    int32_t cost = 0;     // of the attacks planned so far
    int32_t next = 0;     // the kind that comes next (0: no wish)
    bool single = false;  // only a level 1 attack leads on
  };
  struct Range {
    uint32_t begin, end;
  };

  // ---- memory and calls
  uint32_t At(uint32_t offset) const { return f.At(offset); }
  uint32_t Byte(uint32_t a) const { return Load8(base, a); }
  int32_t SByte(uint32_t a) const { return LoadS8(base, a); }
  int32_t Short(uint32_t a) const { return LoadS16(base, a); }
  uint32_t Word(uint32_t a) const { return Load32(base, a); }
  int32_t Int(uint32_t a) const { return LoadS32(base, a); }
  float Real(uint32_t a) const { return LoadF32(base, a); }
  void PutByte(uint32_t a, uint32_t v) { Store8(base, a, uint8_t(v)); }
  void PutWord(uint32_t a, uint32_t v) { Store32(base, a, v); }
  void PutReal(uint32_t a, float v) { StoreF32(base, a, v); }
  template <typename... A>
  uint32_t Guest(trace::Fn fn, A... args) {
    return Call(fn, ctx, base, args...);
  }
  template <typename... A>
  bool Is(trace::Fn fn, A... args) {
    return Call(fn, ctx, base, args...) != 0;
  }
  void Clear(uint32_t offset, uint32_t size) { Guest(sub_82209D60, At(offset), 0, size); }
  void Copy(uint32_t offset, uint32_t from, uint32_t size) { Guest(sub_8220A910, At(offset), from, size); }
  void CopyWords(uint32_t to, uint32_t from, uint32_t count) {
    for (uint32_t i = 0; i < count; ++i) PutWord(to + i * 4, Word(from + i * 4));
  }

  Tile LoadTile(uint32_t a) const { return {SByte(a), SByte(a + 1)}; }
  void PutTile(uint32_t a, Tile t) {
    PutByte(a, uint32_t(t.row));
    PutByte(a + 1, uint32_t(t.column));
  }
  // A rectangle in the frame: the square of tiles around one, cut at the stage's edges.
  void SquareAround(uint32_t offset, int32_t row, int32_t column, int32_t size) {
    PutByte(At(offset), uint32_t(column) - uint32_t(size));
    PutByte(At(offset) + 1, uint32_t(row) - uint32_t(size));
    PutByte(At(offset) + 2, uint32_t(column) + uint32_t(size));
    PutByte(At(offset) + 3, uint32_t(row) + uint32_t(size));
    Guest(sub_82175080, At(offset), At(offset), terrain + kStageRect);
  }
  int32_t FirstRow(uint32_t rect) const { return SByte(At(rect) + 1); }
  int32_t LastRow(uint32_t rect) const { return SByte(At(rect) + 3); }
  int32_t FirstColumn(uint32_t rect) const { return SByte(At(rect)); }
  int32_t LastColumn(uint32_t rect) const { return SByte(At(rect) + 2); }

  uint32_t TileAt(Tile t) { return Guest(sub_820F24E8, terrain, t.row, t.column); }
  uint32_t CellAt(Tile t) { return Guest(sub_820F8A10, grid, t.row, t.column); }
  uint32_t Cell4At(Tile t) { return Guest(sub_820F8A58, grid, t.row, t.column); }
  // The unit or object on a tile; 0 for the acting unit itself.
  uint32_t OtherAt(Tile t) {
    const uint32_t u = Guest(sub_8211D3F0, units, t.row, t.column);
    return u == unit ? 0 : u;
  }
  int32_t Distance(Tile a, Tile b) { return int32_t(Guest(sub_82174618, a.row, a.column, b.row, b.column)); }
  bool Walkable(uint32_t tile) const { return (Byte(tile) & kWalkable) != 0; }
  int32_t HeightOf(uint32_t tile) const { return SByte(tile + 1); }
  bool Has(uint32_t cell, uint32_t flag) const { return (Byte(cell + kCellFlags) & flag) != 0; }
  uint32_t ReachableCell(Tile t) {  // 0 if the unit cannot go there
    const uint32_t cell = CellAt(t);
    return cell != 0 && Has(cell, kReachable) ? cell : 0;
  }
  // A cell's value is 1 to 127, over the bit that says the unit is there.
  uint32_t ValueOf(uint32_t cell) const { return Byte(cell + kCellValue) & 0xFE; }
  void PutValue(uint32_t cell, uint32_t old, int32_t value) {
    PutByte(cell + kCellValue, uint32_t(Clamp(value, 1, 0x7F)) << 1 | (old & 1));
  }
  void RaiseWeight(uint32_t cell, int32_t weight) {
    if (int32_t(Byte(cell + kCellWeight)) < weight) PutByte(cell + kCellWeight, uint32_t(weight));
  }
  // The gauge the unit has after going to a cell: walking costs one.
  int32_t GaugeAt(uint32_t cell) const { return Byte(cell + kCellValue) & 1 ? gauge : Sub(gauge, 1); }
  // The boost points, 0xC bytes each: +0 row, +1 column, +4 what it gives.
  Range BoostPoints() const {
    const uint32_t table = Word(Word(boost_points) + 4) + boost_points;
    const uint32_t first = Word(table + 0xC);
    return {first, Word(table + 8) * kBoostPointSize + first};
  }
  bool InList(uint32_t count, uint32_t tiles, uint32_t tile) { return Is(sub_82175028, count, tiles, tile); }
  uint32_t EnemyAt(uint32_t i) const { return At(kEnemies) + i * 4; }
  uint32_t Enemy(uint32_t i) const { return Word(EnemyAt(i)); }
  uint32_t Target(uint32_t i) const { return Word(targets + i * 4); }
  // Whether the range reaches a unit where it is: some do not hit units in the air.
  bool HitsInAir(uint32_t target) { return Byte(At(kRange) + 4) != 0 || !Is(sub_8211F058, target); }
  float Forecast(uint32_t attacker, uint32_t target, int32_t kind) {  // the damage; the rest is in kForecast
    for (uint32_t i = 0; i < 8; ++i) Store64(base, At(kForecast) + i * 8, 0);
    Guest(sub_820D1218, rules, attacker, target, kind, 0, 1, At(kForecast));
    return Real(At(kForecastDamage));
  }
  int32_t GaugeCost(uint32_t action) { return int32_t(Guest(sub_82112A20, Word(action + kActionKind))); }

  uint32_t ActOut() const { return Word(At(kActOut)); }
  uint32_t StepOut() const { return Word(At(kStepOut)); }
  uint32_t TileOut() const { return Word(At(kTileOut)); }
  bool GoTo(uint32_t tile, uint32_t through) {
    return Is(sub_8210B5E0, tile, large_boss, Load64(base, unit + kPosition), Load64(base, unit + kPosition + 8), through, 0,
              StepOut(), TileOut());
  }
  bool GoToOrderTile() { return Is(sub_8210BE30, unit, At(kOrderTile), StepOut(), TileOut()); }
  uint32_t BestAction(int32_t count) { return Guest(sub_8210BCA0, count, At(kActions)); }
  bool TakeBestAction(int32_t count) {
    const uint32_t best = BestAction(count);
    if (best == 0) return false;
    CopyWords(ActOut(), best, kActionWords);
    return true;
  }
  void ClearActions() { Guest(sub_8210B710, kMaxActions, At(kActions)); }
  int32_t AddAbilities() {  // the unit's own ones that would help it; returns how many actions there are
    Guest(sub_8210B790, unit, At(kActionCount), At(kActions));
    return Int(At(kActionCount));
  }
  uint32_t Action(uint32_t i) const { return At(kActions) + i * kActionSize; }
  bool IsSupport(uint32_t skill) const { return skill != 0 && Byte(Word(skill) + kRecordKind) == kSupportSkill; }

  // ---- the phases
  void ReadBattle(uint32_t goal);
  void CollectAllies(uint32_t table);
  void ReadTurn();

  void ResetCells();
  void MarkNearTiles(int32_t row, int32_t column);
  void ForecastEnemies();
  void MarkEnemyReach();
  void CountEnemyRanges();
  void RateDanger();
  int32_t DangerAt(Tile at, uint32_t tile);
  void AddBoostPointDanger();
  void AddBoostPointValues();

  void FindOrderTile();
  bool RetreatToSafety();
  void FindSafestTile();
  bool KeepGaugeForStandby();
  bool HealOrFollowOrder();
  void ScoreOwnAbility(uint32_t action, uint32_t ability);

  void ReadLastTarget();
  void ListActions();
  void ReadReaches();
  void ListAirAttacks();
  void ListSkills();
  int32_t SkillReach(uint32_t skill) const;
  void AddAction(int32_t kind);
  void WeighEnemies();
  void FindLaunchTiles();
  void FindFollowTiles();
  void ListTilesAround(uint32_t count, uint32_t tiles, uint32_t room, uint32_t target_tile);
  void BuildPushTables();
  void FillPushRow(uint32_t row, uint32_t direction, int32_t past, Tile from, int32_t height);
  void ReadPushes();

  void RateAirCombo(uint32_t action);
  void RateAntiAir(uint32_t action);
  void SetAirTarget(uint32_t action, float score, uint32_t target);
  void RateAction(uint32_t action);
  void ReadShape(uint32_t action);
  void ListParts(uint32_t action);
  void AddLevel(int32_t level);
  void RateTargets(uint32_t skill, uint32_t part);
  float SupportValue(uint32_t target, float value);
  float AttackValue(uint32_t i, uint32_t part, uint32_t target, float value, float& low, float& high);
  void FavourWeakTargets(uint32_t part, float low, float high);

  void Offer(uint32_t cell, uint32_t tile, const Part& part, bool single, uint32_t aim, uint32_t direction, bool reachable,
             float relief, float best, float push, float total, int32_t gauge_left, uint32_t target, int32_t follow_up);
  void ClearSearch() {
    PutReal(At(kPlan) + kPlanTotal, 0);
    PutWord(At(kPlan) + kPlanFound, 0);
  }
  uint32_t ScoreAt(uint32_t table, uint32_t target, uint32_t part) const { return At(table) + (target * 3 + part) * 4; }
  void AddTarget(Sums& sums, uint32_t i) const;
  bool PrefersLevel3(const Sums& sums) const;
  static bool Fits(int32_t kind, int32_t left, const Chain& chain, bool level3);
  bool WorksAt(int32_t height_here, int32_t height_there) const {
    return height_here == height_there || !parts[0].NeedsSameHeight();
  }

  uint32_t PushRow(uint32_t past, uint32_t target, uint32_t direction) const {
    return At(kPush) + ((past * kMaxUnits + target) * 4 + direction) * kPushLengths * 8;
  }
  uint32_t LaunchOf(uint32_t target) const { return At(kLaunch) + target * kLaunchSize; }
  bool LaunchesFrom(uint32_t target, uint32_t tile) {
    const uint32_t launch = LaunchOf(target);
    return InList(Word(launch + kLaunchCount), launch + kLaunchCount + 4, tile);
  }
  bool CanPushFrom(uint32_t target, int32_t left, bool works, uint32_t tile);
  float PushBonus(uint32_t target, uint32_t direction, int32_t distance, int32_t left) const;
  float MissFactor(const Part& part, Chain& chain) const;
  float LaunchFactor(const Part& part, uint32_t target, uint32_t tile, int32_t left, Chain& chain);
  float PushFactor(const Part& part, uint32_t target_unit, uint32_t row, float push, int32_t distance, int32_t left,
                   Chain& chain, int32_t& follow_up) const;

  void TryCross(bool halves);
  void TryCrossTile(bool halves, uint32_t i, uint32_t target, uint32_t direction, uint32_t opposite, uint32_t tile);
  void TryDiamond();
  void ListTilesNear(uint32_t j, uint32_t target, int32_t near);
  void ListOwnTiles();
  void ListDiamondTile(Tile t, uint32_t cell4, uint32_t marks);
  void TryDiamondAim(Tile aim, uint32_t first_target);
  void TryDiamondFrom(Tile aim, uint32_t aim_tile, uint32_t aim_cell4, int32_t last, Sums& sums, bool level3);
  void TryLine();
  void TryLineTile(uint32_t i, uint32_t target, uint32_t direction, uint32_t opposite, uint32_t tile);
  void KeepBest(uint32_t action);

  bool TakeAction(uint32_t best);
  bool UseAbilityFirst(uint32_t tile);
  bool UseSupport();
  bool Walk();
  bool FindTileNearEnemy();
  void UseStandby();

  // ---- what all phases use
  static constexpr uint32_t kStageRect = 0xCBC;  // of the terrain
  static constexpr uint32_t kBoostPointSize = 0xC, kBoostKind = 4;

  PPCContext& ctx;
  u8* const base;
  const Frame& f;

  // The battle's objects.
  uint32_t battle = 0, terrain = 0, grid = 0, search = 0, units = 0, map_objects = 0, boost_points = 0, order_lists = 0;
  uint32_t rules = 0;

  bool holds_tiles = false, goes_to_order = false;
  uint32_t unit = 0, own_cell = 0;
  int32_t hp = 0, max_hp = 0, gauge = 0;
  bool is_melee = false, large_boss = false;
  bool reaches_far = false;  // its attack range is more than a tile
  int32_t past_reach = 1;    // tiles its attack hits in a row
  uint32_t ally_count = 0, enemy_count = 0;
  uint32_t order_tiles = 0;

  // What it may still do this turn.
  bool may_attack = false, may_move = false, may_do_both = false, attacks_again = false, moves_again = false;

  // Enemies by the heights their attacks reach (counts), for RateDanger.
  int32_t adjacent = 0, reach_same = 0, reach_one = 0, reach_two = 0, reach_one_melee = 0;

  bool retreats = false;
  uint32_t standby = 0;      // its standby ability
  int32_t reserve = 0;       // the gauge to keep
  uint32_t last_target = 0;  // the unit it attacked before, if it still sees it

  // Its attacks.
  uint32_t action_count = 0;
  uint32_t level3_type = 0, launch_type = 0, combo_type = 0;
  int32_t reach = 0, combo_reach = 0;  // of the attack, and of the one on a launched unit
  int32_t longest_reach = 0;
  int32_t skill_reach = 0, skill_cost = 0;            // the farthest skill
  int32_t push_skill_reach = 0, push_skill_cost = 0;  // the farthest one that pushes
  bool skills_usable = false;
  uint32_t level3_push = 0, combo_push = 0;  // tiles a level 3 attack pushes, and with the next attack

  // The action being rated.
  uint32_t targets = 0;
  uint32_t target_count = 0;
  bool for_allies = false, does_damage = false;
  Part parts[3];
  uint32_t part_count = 0;

  uint32_t diamond_count = 0;  // tiles in kDiamondTiles
  bool first_search = true;  // cells get their weights while the first action is tried
  bool found_attack = false;
};

void Planner::Run(uint32_t goal, uint32_t act_out, uint32_t step_out, uint32_t tile_out) {
  PutWord(At(kActOut), act_out);
  PutWord(At(kStepOut), step_out);
  PutWord(At(kTileOut), tile_out);
  PutWord(step_out, 0);
  PutTile(tile_out, {-1, -1});
  ReadBattle(goal);
  ReadTurn();

  ResetCells();
  Clear(kHarm, kPerUnitSize);
  if (int32_t(enemy_count) > 0) {
    ForecastEnemies();
    MarkEnemyReach();
    CountEnemyRanges();
    RateDanger();
    AddBoostPointDanger();
    Guest(sub_8210B0E0, At(kMoveRect), enemy_count, At(kEnemies));
  }
  AddBoostPointValues();

  FindOrderTile();
  if (RetreatToSafety()) return;
  if (KeepGaugeForStandby()) return;
  if (HealOrFollowOrder()) return;

  ReadLastTarget();
  ListActions();
  WeighEnemies();
  FindLaunchTiles();
  FindFollowTiles();
  BuildPushTables();
  ReadPushes();

  for (uint32_t i = 0; int32_t(i) < int32_t(action_count); ++i) {
    const uint32_t action = Action(i);
    switch (Int(action + kActionKind)) {
      case kAirCombo: RateAirCombo(action); break;
      case kAntiAir: RateAntiAir(action); break;
      default: RateAction(action); break;
    }
  }
  if (const uint32_t best = BestAction(Int(At(kActionCount))); best != 0 && TakeAction(best)) return;
  if (UseSupport()) return;
  if (may_move && Walk()) return;
  UseStandby();
}

// ------------------------------------------------------------------------------------------------
// The unit and what it may do
// ------------------------------------------------------------------------------------------------

void Planner::ReadBattle(uint32_t goal) {
  holds_tiles = goal == 1;
  goes_to_order = goal == 2;
  const uint32_t objects = Word(kBattleObjects);
  grid = Word(objects + 0x24);
  terrain = Word(objects + 0x10);
  boost_points = Word(objects + 0x78);
  search = Word(objects + 0x4C);
  battle = Word(objects + 0xC);
  units = Word(objects + 0x3C);
  map_objects = Word(objects + 0x30);
  const uint32_t table = Word(objects + 0x58);
  order_lists = Word(objects + 0x44);
  Guest(sub_820C0038);
  const uint32_t manager = Guest(sub_820C0038);
  unit = Word(battle + kActor);
  rules = Word(manager + 0xB0);
  PutWord(At(kUnitTile), Word(unit + kTile));
  own_cell = CellAt(LoadTile(At(kUnitTile)));
  is_melee = Is(sub_8211F278, unit);
  large_boss = Is(sub_8211F200, unit) && Is(sub_8211FB40, unit);

  hp = Int(unit + kHp);
  max_hp = Int(unit + kMaxHp);
  gauge = Int(unit + kGauge);
  Copy(kShape, Guest(sub_8211F460, unit), 6);
  past_reach = Byte(At(kShape)) == kCrossTwo ? 2 : 1;
  const int32_t range = SByte(Guest(sub_8211F460, unit));
  reaches_far = (range == kCross || range == kDiamond) && SByte(Guest(sub_8211F460, unit) + 1) > 1;

  CollectAllies(table);
  PutWord(At(kEnemyCount), kMaxUnits);
  Clear(kEnemies, kPerUnitSize);
  Guest(sub_8210BF48, unit, At(kEnemyCount), At(kEnemies));
  if (const uint32_t order = Word(unit + kOrder); order != 0)
    if (const int32_t list = Int(order + 4); list > 0)
      order_tiles = Guest(sub_820CB378, order_lists, list, 0, Word(order_lists + 8) - 1);
}

// The unit first, then its allies in the battle.
void Planner::CollectAllies(uint32_t table) {
  Clear(kAllies, kPerUnitSize);
  const int32_t count = Int(table + 8);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t ally = Guest(sub_820CB220, table + 4, i);
    if (ally == 0 || ally == unit || Word(ally + kOut) != 0 || !Is(sub_8211CCC8, ally, unit)) continue;
    if (ally_count >= kMaxUnits - 1) break;
    PutWord(At(kAllies) + ++ally_count * 4, ally);
  }
  PutWord(At(kAllies), unit);
}

void Planner::ReadTurn() {
  enemy_count = Word(At(kEnemyCount));
  const uint32_t flags = Word(battle + kFlags);
  if (gauge < 1) return;
  attacks_again = (flags & kAttacksAgain) != 0;
  may_attack = (flags & kMayAttack) != 0;
  moves_again = (flags & kMovesAgain) != 0 && (flags & kHasAttacked) != 0;
  may_move = moves_again || !(flags & kHasMoved);
  may_do_both = (!(flags & kHasMoved) && may_attack) || (moves_again && attacks_again);
}

// ------------------------------------------------------------------------------------------------
// The tiles it can reach
// ------------------------------------------------------------------------------------------------

void Planner::ResetCells() {
  const int32_t move = int32_t(Guest(sub_8211FF78, unit));
  SquareAround(kMoveRect, SByte(unit + kTile), SByte(unit + kColumn), move);
  if (const uint32_t cell = CellAt(LoadTile(unit + kTile)); cell != 0) {
    PutByte(cell + kCellFlags, Byte(cell + kCellFlags) | kReachable);
    PutByte(cell + kCellValue, Byte(cell + kCellValue) | 1);
  }
  for (int32_t row = FirstRow(kMoveRect); row <= LastRow(kMoveRect); ++row)
    for (int32_t column = FirstColumn(kMoveRect); column <= LastColumn(kMoveRect); ++column) {
      const uint32_t cell = CellAt({row, column});
      if (cell == 0) continue;
      const uint32_t flags = Byte(cell + kCellFlags);
      if (!(flags & kReachable)) continue;
      PutByte(cell + kCellValue, (Byte(cell + kCellValue) & 1) | (flags & kOnOrderTile ? kUnrated + 2 : kUnrated));
      MarkNearTiles(row, column);
    }
}

// How far each tile within 8 of a reachable one is from the nearest of them, plus one.
void Planner::MarkNearTiles(int32_t row, int32_t column) {
  constexpr int32_t kNear = 8;
  SquareAround(kNearRect, row, column, kNear);
  for (int32_t r = FirstRow(kNearRect); r <= LastRow(kNearRect); ++r)
    for (int32_t c = FirstColumn(kNearRect); c <= LastColumn(kNearRect); ++c) {
      const uint32_t tile = TileAt({r, c}), cell = CellAt({r, c});
      if (tile == 0 || cell == 0 || !Walkable(tile)) continue;
      if (Has(cell, kReachable)) {
        PutByte(cell + kCellNear, 1);
        continue;
      }
      const int32_t distance = Distance({row, column}, {r, c});
      if (distance > kNear) continue;
      const int32_t before = int32_t(Byte(cell + kCellNear));
      if (before == 0 || before > distance + 1) PutByte(cell + kCellNear, uint32_t(distance + 1));
    }
}

// What each enemy could do to the unit, and from that a weight of 1 to 10 for the tiles it reaches.
void Planner::ForecastEnemies() {
  float worst = 0;
  Clear(kWeights, kPerUnitSize);
  Clear(kDamage, kPerUnitSize);
  for (uint32_t i = 0; i < enemy_count; ++i) {
    const uint32_t enemy = Enemy(i);
    if (!Is(sub_8211ECF0, enemy)) {
      const float damage = Forecast(enemy, unit, 3);
      PutReal(At(kWeights) + i * 4, damage);
      if (worst < damage) worst = damage;
    }
    PutReal(At(kHarm) + i * 4, Real(At(kWeights) + i * 4));
  }
  const float scratch = float(max_hp) * 0.001f;  // 82003958
  for (uint32_t i = 0; i < enemy_count; ++i) {
    if (Is(sub_8211ECF0, Enemy(i))) {
      PutReal(At(kHarm) + i * 4, worst + 1.0f);
      continue;
    }
    const float damage = Real(At(kWeights) + i * 4);
    if (!(damage > scratch)) continue;
    const int32_t weight = worst > 0 ? Clamp(ToInt(MulAdd(damage / worst, 10.0f, kHalf)), 1, 10) : 1;
    PutWord(At(kDamage) + i * 4, uint32_t(weight));
  }
}

// Lowers the value of the reachable tiles the enemies can attack.
void Planner::MarkEnemyReach() {
  PutWord(At(kTilesThere), 0);
  for (uint32_t i = 0; i < enemy_count; ++i) {
    const int32_t weight = Int(At(kDamage) + i * 4);
    if (weight <= 0) continue;
    PutWord(At(kTilesThere), kTileRoom);
    const uint32_t enemy = Enemy(i);
    Clear(kTiles, kTileRoom * 2);
    Copy(kEnemyShape, Guest(sub_8211F460, enemy), 6);
    if (Byte(At(kEnemyShape)) == kDiamond && Byte(At(kEnemyShape) + 1) == 0) {
      PutByte(At(kEnemyShape) + 1, Byte(At(kEnemyShape) + 2));  // around itself: its area is its reach
      PutByte(At(kEnemyShape) + 2, 0);
    }
    Guest(sub_82114188, search, enemy + kTile, At(kEnemyShape), At(kTilesThere), At(kTiles), 0, 0);
    for (uint32_t k = 0; k != Word(At(kTilesThere)); ++k) {
      const Tile at = LoadTile(At(kTiles) + k * 2);
      const uint32_t tile = TileAt(at), cell = CellAt(at);
      if (tile == 0 || cell == 0 || !Has(cell, kReachable)) continue;
      int32_t less = weight;
      if (Is(sub_8211F278, enemy) && Short(enemy + kHeight) != HeightOf(tile)) less = weight >> 1 < 1 ? 1 : weight >> 1;
      const uint32_t old = Byte(cell + kCellValue);
      PutValue(cell, old, int32_t(old >> 1) - less);
    }
  }
}

void Planner::CountEnemyRanges() {
  for (uint32_t i = 0; i < enemy_count; ++i) {
    const uint32_t enemy = Enemy(i);
    if (Is(sub_8211ECF0, enemy)) continue;
    const int32_t tiles = SByte(Guest(sub_8211F460, enemy) + 1);
    const int32_t kind = SByte(Guest(sub_8211F460, enemy));
    if (kind == kCrossTwo || kind == kCrossOne) {
      ++adjacent;
      ++reach_same;
    }
    if (kind != kCross) continue;
    if (tiles <= 1) ++adjacent;
    switch (SByte(Guest(sub_8211F460, enemy) + 3)) {
      case 0: ++reach_same; break;
      case 1:
        ++reach_one;
        if (Is(sub_8211F278, enemy)) ++reach_one_melee;
        break;
      case 2: ++reach_two; break;
    }
  }
}

// How exposed each reachable tile is.
void Planner::RateDanger() {
  for (int32_t row = FirstRow(kMoveRect); row <= LastRow(kMoveRect); ++row)
    for (int32_t column = FirstColumn(kMoveRect); column <= LastColumn(kMoveRect); ++column) {
      const uint32_t tile = TileAt({row, column}), cell = CellAt({row, column});
      if (tile == 0 || cell == 0 || !Has(cell, kReachable)) continue;
      PutByte(cell + kCellDanger, uint32_t(Clamp(DangerAt({row, column}, tile), 0, 0xFF)));
    }
}

// 40 for an open tile: more for each side that is closed, but only when the enemies outnumber the
// open ones; less for an ally next to it.
int32_t Planner::DangerAt(Tile at, uint32_t tile) {
  const int32_t with_height = reach_two + reach_one + reach_same;
  const int32_t with_step = reach_one_melee + reach_same;
  int32_t danger = 40;
  int32_t closed = 0, closed_danger = 0, steep = 0, steep_danger = 0, step = 0, step_danger = 0;
  const uint32_t neighbours = At(kNeighbours);
  for (uint32_t d = 0; d < 4; ++d) PutTile(neighbours + d * 2, Neighbour(at, d));
  for (uint32_t d = 0; d < 4; ++d) {
    const Tile next = LoadTile(neighbours + d * 2);
    const uint32_t beside = TileAt(next);
    if (beside == 0 || !Walkable(beside)) {
      ++closed;
      closed_danger += adjacent * 4;
      continue;
    }
    const uint32_t other = OtherAt(next);
    const int32_t above = HeightOf(tile) - HeightOf(beside), difference = above < 0 ? -above : above;
    if (above > 0) danger += 2;
    if (difference > 1) {
      ++steep;
      steep_danger += with_height * 2;
    } else if (difference == 1) {
      ++step;
      step_danger += reach_same * 2 + reach_one_melee;
    } else if (other != 0) {
      const int32_t type = Int(other + kObjectType);
      const uint32_t kind = type == kObject ? Word(other + kObjectKind) : 0;
      if ((type == kCharacter && Int(other + kSide) == 0) || (type == kObject && kind == 0)) {
        ++closed;
        closed_danger += adjacent * 4;
      } else if (type == kObject && kind == 1) {
        ++closed;
        closed_danger += adjacent * 2;
      } else if (type == kObject && kind == 2) {
        danger -= 10;
      }
    }
    if (other != 0 && Int(other + kObjectType) == kCharacter && Is(sub_8211CCC8, other, unit)) danger -= 2;
  }
  if (const uint32_t object = Guest(sub_821221D8, map_objects, at.row, at.column);
      object != 0 && (Word(object + 0x78) & 0x80000000))
    ++danger;
  Guest(sub_82112620, boost_points, at.row, at.column);  // the answer is not used
  if (closed > 0 && 4 - closed < adjacent) danger += closed_danger;
  if (steep > 0 && 4 - steep < with_height) danger += steep_danger;
  if (step > 0 && 4 - step < with_step) danger += step_danger;
  return danger;
}

void Planner::AddBoostPointDanger() {
  const Range points = BoostPoints();
  for (uint32_t point = points.begin; point != points.end; point += kBoostPointSize) {
    const uint32_t cell = ReachableCell(LoadTile(point));
    if (cell == 0 || Word(point + kBoostKind) != 5) continue;
    PutByte(cell + kCellDanger, uint32_t(Clamp(int32_t(Byte(cell + kCellDanger)) + 2, 0, 0xFF)));
  }
}

void Planner::AddBoostPointValues() {
  const Range points = BoostPoints();
  for (uint32_t point = points.begin; point != points.end; point += kBoostPointSize) {
    const uint32_t cell = ReachableCell(LoadTile(point));
    if (cell == 0) continue;
    const uint32_t old = Byte(cell + kCellValue);
    PutValue(cell, old, Add(int32_t(Guest(sub_8210B050, point)), int32_t(old >> 1)));
  }
}

// ------------------------------------------------------------------------------------------------
// What ends the decision early
// ------------------------------------------------------------------------------------------------

void Planner::FindOrderTile() {
  PutTile(At(kOrderTile), {-1, -1});
  if (goes_to_order && may_move && order_tiles != 0)
    Store16(base, At(kOrderTile), uint16_t(Guest(sub_8210BD80, order_tiles)));
}

// The reachable tile with the highest value, then the highest threat and danger, then the farthest.
void Planner::FindSafestTile() {
  uint32_t best = 0, best_distance = 0;
  Tile safest{-1, -1};
  for (int32_t row = FirstRow(kMoveRect); row <= LastRow(kMoveRect); ++row)
    for (int32_t column = FirstColumn(kMoveRect); column <= LastColumn(kMoveRect); ++column) {
      const uint32_t cell = ReachableCell({row, column});
      if (cell == 0) continue;
      const int32_t danger = Clamp((int32_t(Byte(cell + kCellDanger)) - 40) >> 2, -2, 2);
      const uint32_t rating = (Byte(cell + kCellValue) >> 1) << 16 | uint16_t(int32_t(Byte(cell + kCellThreat)) + danger);
      const uint32_t distance = Byte(cell + kCellDistance);
      if (best_distance != 0 && (best > rating || (best == rating && best_distance >= distance))) continue;
      best_distance = distance;
      safest = {row, column};
      best = rating;
    }
  PutTile(At(kSafeTile), safest);
}

// After its attack, a unit that may only move goes to a safer tile, unless it fights at close range and
// was hit. With one gauge left that is all.
bool Planner::RetreatToSafety() {
  PutTile(At(kSafeTile), {-1, -1});
  if (!may_move || int32_t(enemy_count) <= 0) return false;
  FindSafestTile();
  if (!moves_again || attacks_again || own_cell == 0 || ValueOf(own_cell) >= kUnrated) return false;
  const Tile safest = LoadTile(At(kSafeTile));
  if (safest.row < 0 || (!reaches_far && Word(unit + kWasHit) != 0)) return false;
  if (ValueOf(CellAt(safest)) <= ValueOf(own_cell)) return false;
  if (gauge == 1 && GoTo(At(kSafeTile), 0)) return true;
  retreats = true;
  return false;
}

// Keeps the gauge a retreat or the standby ability for a weak unit costs, or uses that ability now.
bool Planner::KeepGaugeForStandby() {
  standby = Guest(sub_8211F398, unit);
  if (retreats) {
    if (gauge >= 1) reserve = 1;
    return false;
  }
  if (standby == 0 || Byte(standby + kAbilityId) != kStandbyWhenWeak) return false;
  if (Int(unit + kHp) >= Int(unit + kMaxHp) >> 2 || gauge < Short(standby + kAbilityCost)) return false;
  if (!Is(sub_8211DAB0, unit, standby) || int32_t(enemy_count) <= 0 || ValueOf(own_cell) >= kUnrated) return false;
  const int32_t cost = Short(standby + kAbilityCost);
  if (gauge == cost) {
    PutWord(ActOut() + kActionAbility, standby);
    return true;
  }
  if (gauge > cost) reserve = cost;
  return false;
}

// Heals or cures itself if that is worth it, or goes to the tile it was ordered to.
bool Planner::HealOrFollowOrder() {
  PutWord(At(kActionCount), 0);
  ClearActions();
  const int32_t count = AddAbilities();
  for (int32_t i = 0; i < count; ++i)
    if (const uint32_t ability = Word(Action(uint32_t(i)) + kActionAbility); ability != 0)
      ScoreOwnAbility(Action(uint32_t(i)), ability);
  return TakeBestAction(count) || GoToOrderTile();
}

void Planner::ScoreOwnAbility(uint32_t action, uint32_t ability) {
  const uint32_t score = action + kActionScore;
  const int32_t kind = SByte(ability + kAbilityKind);
  if (kind == kHeals) {
    // The more it heals, the lower the HP must be.
    const int32_t percent = Percent(hp, max_hp), amount = Short(ability + kAbilityAmount);
    const bool early = Is(sub_8211EE08, unit, kHealsEarly);
    const int32_t limit = amount > 60 ? (early ? 80 : 40) : amount > 40 ? (early ? 90 : 60) : (early ? 95 : 80);
    if (percent <= limit) {
      const int32_t healed = Times(Short(ability + kAbilityAmount), max_hp) / 100, missing = Sub(max_hp, hp);
      PutReal(score, float(Times(healed > missing ? missing : healed, 2)));
    }
  } else if (kind == kCures) {
    switch (Int(unit + kAilment)) {
      case 1: PutReal(score, float(hp) * 0.2f); break;       // 82000E88
      case 2: PutReal(score, float(max_hp)); break;
      case 3: PutReal(score, float(max_hp) * 0.4f); break;   // 82001658
      case 4: PutReal(score, float(max_hp) * 0.3f); break;   // 82000E90
      case 5: PutReal(score, float(max_hp) * (goes_to_order ? kHalf : 0.2f)); break;
    }
  }
  // Moving farther, if the tile it was ordered to is out of reach.
  if (Byte(ability + kAbilityId) == kAbilityMove && may_move && SByte(At(kOrderTile) + 1) >= 0 &&
      !Has(CellAt(LoadTile(At(kOrderTile))), kReachable))
    PutReal(score, float(max_hp) * 0.6f);  // 82001840
  if (Real(score) > 0) PutWord(action + kActionCost, uint32_t(Short(ability + kAbilityCost)));
}

// ------------------------------------------------------------------------------------------------
// The actions it can take
// ------------------------------------------------------------------------------------------------

void Planner::ReadLastTarget() {
  last_target = Word(Word(kStateAct) + 0x18);
  if (last_target != 0 && !Is(sub_8210BEC0, unit, last_target)) last_target = 0;
}

void Planner::AddAction(int32_t kind) {
  PutWord(Action(action_count) + kActionKind, uint32_t(kind));
  PutWord(At(kActionCount), ++action_count);
}

void Planner::ListActions() {
  PutWord(At(kActionCount), 0);
  ClearActions();
  if (int32_t(enemy_count) > 0 && (gauge >= 1 || may_move)) AddAction(1);
  ReadReaches();
  Clear(kInAirReach, kPerUnitSize);
  if (!may_attack) return;
  ListAirAttacks();
  if (gauge >= 1 && Int(unit + kAilment) != 2) ListSkills();
}

void Planner::ReadReaches() {
  level3_type = Word(Guest(sub_8211F3F8, unit));
  combo_type = Word(Guest(sub_8211F408, unit));
  switch (SByte(Guest(sub_8211F460, unit))) {
    case kCross: reach = SByte(Guest(sub_8211F460, unit) + 1); break;
    case kCrossTwo: reach = 2; break;
    case kCrossOne: reach = 1; break;
    case kDiamond: {
      const uint32_t range = Guest(sub_8211F460, unit);
      const bool around_itself = Byte(range) == kDiamond && Byte(range + 1) == 0;
      reach = SByte(Guest(sub_8211F460, unit) + (around_itself ? 2 : 1));
      break;
    }
  }
  if (Byte(Guest(sub_8211F470, unit)) == kCross) combo_reach = SByte(Guest(sub_8211F470, unit) + 1);
  longest_reach = reach > combo_reach ? reach : combo_reach;
  Copy(kLaunchShape, Guest(sub_8211F468, unit), 6);
  launch_type = Word(Guest(sub_8211F400, unit));
  Guest(sub_8211F408, unit);  // the answer is not used
}

// The launch attack on units in the air, and the attack on the unit it launched last.
void Planner::ListAirAttacks() {
  if (Is(sub_8211ECF0, unit) || gauge < 2) return;
  PutWord(At(kTilesHere), kTileRoom);
  Clear(kTiles, kTileRoom * 2);
  uint32_t range = Guest(sub_8211F468, unit);
  Guest(sub_82114188, search, At(kUnitTile), range, At(kTilesHere), At(kTiles), 0, 0);
  bool any = false;
  for (uint32_t i = 0; i != enemy_count; ++i) {
    const uint32_t enemy = Enemy(i);
    if (!Is(sub_8211F058, enemy) || !Is(sub_8211CC70, enemy, Word(At(kTilesHere)), At(kTiles))) continue;
    any = true;
    PutWord(At(kInAirReach) + i * 4, 1);
  }
  if (any) AddAction(kAntiAir);

  if (last_target == 0) return;
  if (Byte(Guest(sub_8211F470, unit) + 4) == 0 && Is(sub_8211F058, last_target)) return;
  PutWord(At(kTilesHere), kTileRoom);
  Clear(kTiles, kTileRoom * 2);
  range = Guest(sub_8211F470, unit);
  Guest(sub_82114188, search, At(kUnitTile), range, At(kTilesHere), At(kTiles), 0, 0);
  if (Is(sub_8211CC70, last_target, Word(At(kTilesHere)), At(kTiles))) AddAction(kAirCombo);
}

int32_t Planner::SkillReach(uint32_t skill) const {
  switch (SByte(skill + kSkillShape)) {
    case kCross:
    case kLine: return SByte(skill + kSkillShape + 1);
    case kDiamond: return SByte(skill + kSkillShape + 1) + SByte(skill + kSkillShape + 2);
    default: return 0;
  }
}

void Planner::ListSkills() {
  for (int32_t kind = kSkill; kind <= kLastSkill; ++kind) {
    const uint32_t skill = kind < kFirstEquipSkill ? Guest(sub_8211F3D8, unit, kind - kSkill)
                                                   : Guest(sub_8211F3F0, unit, kind - kFirstEquipSkill);
    if (skill == 0) continue;
    // Too little gauge (4) or SP (2) does not count here: that may still come.
    const uint32_t reasons = Guest(sub_821165A8, battle, skill, unit, 0);
    if ((reasons & ~6u) == 0) {
      const uint32_t record = Word(skill);
      if (Byte(record + kRecordKind) != kSupportSkill || Short(record + kRecordPower) > 0) skills_usable = true;
      Guest(sub_820D3698, skill);  // the answer is not used
    }
    if (reasons != 0) continue;
    const uint32_t record = Word(skill);
    if (Byte(record + kRecordKind) != kSupportSkill) {
      if (int32_t(enemy_count) <= 0) continue;
      const int32_t tiles = SkillReach(skill);
      if (Short(record + kRecordPower) > 0) {
        if (Load16(base, record + kRecordType) == kPushes && push_skill_reach < tiles) {
          push_skill_reach = tiles;
          push_skill_cost = Short(record + kRecordCost);
        }
        if (longest_reach < tiles) {
          longest_reach = skill_reach = tiles;
          skill_cost = Short(record + kRecordCost);
        }
      }
    }
    const uint32_t action = Action(action_count);
    AddAction(kind);
    PutWord(action + kActionSkill, skill);
    PutWord(action + kActionCost, uint32_t(Short(Word(skill) + kRecordCost)));
  }
}

// ------------------------------------------------------------------------------------------------
// The enemies
// ------------------------------------------------------------------------------------------------

// A weight of 1 to 100 per enemy, from the damage it would take; more if it has little HP left then.
void Planner::WeighEnemies() {
  Clear(kWeights, kPerUnitSize);
  if (int32_t(enemy_count) <= 0) return;
  float low = kNothing, high = 0, most = 0;
  Clear(kDamage, kPerUnitSize);
  Clear(kHpAfter, kPerUnitSize);
  const int32_t left = Sub(gauge, reserve), kind = left >= 3 ? 3 : left >= 2 ? 2 : 1;
  for (uint32_t i = 0; i != enemy_count; ++i) {
    const uint32_t enemy = Enemy(i);
    const float damage = Forecast(unit, enemy, kind);
    if (!(damage > 0)) continue;
    PutReal(At(kDamage) + i * 4, damage);
    const float hp_after = float(Int(enemy + kHp)) - damage;
    PutReal(At(kHpAfter) + i * 4, hp_after);
    if (low > hp_after) low = hp_after;
    if (high < hp_after) high = hp_after;
  }
  if (low == kNothing) return;
  const float span = high - low;
  for (uint32_t i = 0; span > 0 && i != enemy_count; ++i) {
    const uint32_t at = At(kDamage) + i * 4;
    float damage = Real(at);
    if (!(damage > 0)) continue;
    damage = MulAdd((high - Real(At(kHpAfter) + i * 4)) / span, kSpread, 1.0f) * damage;
    PutReal(at, damage);
    if (most < damage) most = damage;
  }
  for (uint32_t i = 0; i != enemy_count; ++i) {
    const float damage = Real(At(kDamage) + i * 4);
    if (!(damage > 0)) continue;
    const int32_t weight = most > 0 ? Clamp(ToInt(MulAdd(damage / most, 100.0f, kHalf)), 1, 100) : 1;
    PutWord(At(kWeights) + i * 4, uint32_t(weight));
  }
}

// Fills a list with the tiles the launch attack's range has in all four directions of a tile.
void Planner::ListTilesAround(uint32_t count, uint32_t tiles, uint32_t room, uint32_t target_tile) {
  for (uint32_t d = 0; d < 4; ++d) {
    const uint32_t have = Word(count);
    PutWord(At(kRoom), room - have);
    Guest(sub_82113D10, search, target_tile, At(kLaunchShape), d, At(kRoom), tiles + have * 2);
    PutWord(count, Word(At(kRoom)) + Word(count));
  }
}

void Planner::FindLaunchTiles() {
  Clear(kLaunch, kLaunchSize * kMaxUnits);
  for (uint32_t i = 0; i != enemy_count; ++i) {
    const uint32_t enemy = Enemy(i), launch = LaunchOf(i);
    PutWord(launch, Guest(sub_820CFD20, enemy));
    const bool falls = Is(sub_820CFD78, enemy);
    PutWord(launch + kLaunchCount, 0);
    PutWord(launch + kLaunchSteady, !falls);
    ListTilesAround(launch + kLaunchCount, launch + kLaunchCount + 4, kLaunchRoom, enemy + kTile);
  }
}

void Planner::FindFollowTiles() {
  Clear(kFollow, kFollowSize * kMaxUnits);
  if (reach <= 0) return;
  for (uint32_t i = 0; i != enemy_count; ++i) {
    const uint32_t enemy = Enemy(i), list = At(kFollow) + i * kFollowSize;
    PutWord(list, 0);
    ListTilesAround(list, list + 4, kFollowRoom, enemy + kTile);
  }
}

// What is behind each enemy, in every direction: pushing it off a ledge, into a unit or into an
// object is worth more, into the unit's own ally less.
void Planner::BuildPushTables() {
  Clear(kPush, kPushSize);
  for (uint32_t past = 0; past < kPushLengths; ++past)
    for (int32_t i = 0; i < int32_t(enemy_count); ++i) {
      const uint32_t enemy = Enemy(uint32_t(i));
      const uint32_t at = Word(enemy + kTile);  // row, column and height
      const bool pushed = Is(sub_820CFDD0, enemy);
      for (uint32_t d = 0; d < 4; ++d) {
        const uint32_t row = PushRow(past, uint32_t(i), d);
        if (pushed) {
          FillPushRow(row, d, int32_t(past), {int8_t(at >> 24), int8_t(at >> 16)}, int16_t(at));
        } else {
          for (uint32_t length = 0; length < kPushLengths; ++length) PutReal(row + length * 8, 1.0f);
        }
      }
    }
}

void Planner::FillPushRow(uint32_t row, uint32_t direction, int32_t past, Tile at, int32_t height) {
  // 82001640, 8200394C, 82003948 and 82003950.
  constexpr float kFalls = 1.2f, kHitsObject1 = 1.22f, kHitsObject2 = 1.24f, kHitsUnit = 1.4f;
  PutReal(row, 1.0f);
  float factor = 1.0f;
  uint32_t went = 0;
  bool stopped = false;
  for (int32_t length = 1; length < int32_t(kPushLengths); ++length) {
    if (!stopped) {
      at = Neighbour(at, direction);
      const uint32_t tile = TileAt(at), cell = CellAt(at);
      if (tile == 0 || cell == 0 || HeightOf(tile) < height) {
        stopped = true;
      } else if (HeightOf(tile) > height) {
        factor = kFalls;
        stopped = true;
      } else {
        const uint32_t other = OtherAt(at);
        const int32_t type = other != 0 ? Int(other + kObjectType) : 0;
        if (type == kObject) {
          const uint32_t kind = Word(other + kObjectKind);
          if (kind < 3) factor = kind == 0 ? kFalls : kind == 1 ? kHitsObject1 : kHitsObject2;
          stopped = true;
        } else if (type == kCharacter) {
          if (Is(sub_8211CCC8, unit, other)) {
            factor = kHalf;
            stopped = true;
          } else if (length > past) {
            factor = kHitsUnit;
            stopped = true;
          } else {
            at = Neighbour(at, direction);  // the attack hits that one too
          }
        }
        if (!Walkable(tile)) stopped = true;
      }
      if (!stopped) ++went;
    }
    PutReal(row + uint32_t(length) * 8, factor);
    PutWord(row + uint32_t(length) * 8 + 4, went);
  }
}

void Planner::ReadPushes() {
  if (reach <= 0 || level3_type >> 16 != kPushes) return;
  const int32_t first = SByte(Guest(sub_8211F3F8, unit) + 2);
  const int32_t second = combo_type >> 16 == kPushes ? SByte(Guest(sub_8211F408, unit) + 2) + first : 0;
  level3_push = first < int32_t(kPushLengths) ? uint32_t(first) : 0;
  combo_push = second < int32_t(kPushLengths) ? uint32_t(second) : 0;
}

// ------------------------------------------------------------------------------------------------
// What an action does to its targets
// ------------------------------------------------------------------------------------------------

void Planner::SetAirTarget(uint32_t action, float score, uint32_t target) {
  PutReal(action + kActionScore, score);
  PutByte(action + kActionTile, Byte(target + kTile));
  const uint32_t column = Byte(target + kColumn);
  PutWord(action + kActionTarget, target);
  PutByte(action + kActionTile + 1, column);
}

void Planner::RateAirCombo(uint32_t action) {
  Forecast(unit, last_target, kAirCombo);
  const int32_t cost = GaugeCost(action);
  SetAirTarget(action, Real(At(kForecastDamage)) / float(cost), last_target);
}

void Planner::RateAntiAir(uint32_t action) {
  float most = 0;
  uint32_t best = 0;
  for (uint32_t i = 0; i != enemy_count; ++i) {
    if (Word(At(kInAirReach) + i * 4) == 0) continue;
    const float damage = Forecast(unit, Enemy(i), Int(action + kActionKind));
    if (!(most < damage)) continue;
    most = damage;
    best = i;
  }
  if (!(most > 0)) return;
  const int32_t cost = GaugeCost(action);
  SetAirTarget(action, most / float(cost), Enemy(best));
}

// Rates every target of the action, then every tile it can be done from, and keeps the best.
void Planner::RateAction(uint32_t action) {
  ReadShape(action);
  ListParts(action);
  Clear(kRelief, kPerPartSize);
  Clear(kScores, kPerPartSize);
  Clear(kExtra, kPerPartSize);
  for (uint32_t p = 0; p < part_count; ++p) RateTargets(Word(action + kActionSkill), p);

  const bool keeps_together = !Is(sub_8211FAC0, unit) && int32_t(ally_count) > 0;
  const bool is_skill = (Word(action + kActionKind) & kSkill) != 0;
  const bool uses_weights = !first_search && is_skill && Sub(Sub(gauge, reserve), 1) > 0;
  const int32_t shape = SByte(At(kRange));
  PutWord(At(kStackArgs), At(kAllies) + 4);
  Guest(sub_8210C020, At(kPlan), !may_do_both, reserve, !reaches_far, uses_weights, shape == kDiamond, keeps_together,
        ally_count);
  switch (shape) {
    case kCross: TryCross(is_melee && !is_skill); break;
    case kDiamond: TryDiamond(); break;
    case kLine: TryLine(); break;
  }
  KeepBest(action);
}

// kRange: the action's range, crosses of two and one tiles as a cross; kShape: as it is.
void Planner::ReadShape(uint32_t action) {
  const uint32_t kind = Word(action + kActionKind);
  if (kind & kSkill) {
    Copy(kRange, Word(action + kActionSkill) + kSkillShape, 6);
  } else {
    Copy(kRange, Guest(sub_8211F478, unit, kind), 6);
  }
  Copy(kShape, At(kRange), 6);
  const int32_t range = SByte(At(kRange));
  if (range == kCrossTwo || range == kCrossOne) {
    PutByte(At(kRange), kCross);
    PutByte(At(kRange) + 1, range == kCrossTwo ? 2 : 1);
    PutByte(At(kRange) + 2, 0);
    PutByte(At(kRange) + 3, 0);
  }
  const uint32_t skill = Word(action + kActionSkill);
  for_allies = IsSupport(skill);
  does_damage = !(kind & kSkill) || (skill != 0 && !for_allies && Short(Word(skill) + kRecordPower) > 0);
}

void Planner::AddLevel(int32_t level) {
  parts[part_count++] = {level, level, Word(Guest(sub_8211F410, unit, level))};
}

void Planner::ListParts(uint32_t action) {
  const int32_t kind = Int(action + kActionKind);
  for (Part& part : parts) part = {};
  part_count = 0;
  if (kind == 1) {
    targets = At(kEnemies);
    target_count = enemy_count;
    if (may_attack && Byte(unit + kLevel3Only) != 0) return AddLevel(3);
    if (may_attack) {
      // With a level 3 attack that moves the target, a longer range and gauge left for more, two weaker
      // attacks are better.
      const int32_t type = int16_t(level3_type >> 16);
      const bool moves_target = type == kPushes || type == kPulls;
      if (gauge >= 3 && (!moves_target || gauge == 3 || SByte(At(kRange)) == kCross)) AddLevel(3);
      if (gauge >= 2) AddLevel(2);
      if (gauge >= 1) AddLevel(1);
    }
    if (part_count == 0) AddLevel(1);
  } else if (kind & kSkill) {
    targets = At(for_allies ? kAllies : kEnemies);
    target_count = for_allies ? ally_count + 1 : enemy_count;
    parts[part_count++] = {kind, 1, for_allies ? 0 : Word(Word(Word(action + kActionSkill)) + kRecordType)};
  }
}

void Planner::RateTargets(uint32_t skill, uint32_t p) {
  const Part& part = parts[p];
  float low = kNothing, high = 0;
  Clear(kDamage, kPerUnitSize);
  for (uint32_t i = 0; i != target_count; ++i) {
    const uint32_t target = Target(i);
    if (!HitsInAir(target)) continue;
    bool counts = true;
    if (!for_allies && p != part_count - 1) {
      // Only its last attack counts on a unit that guards, or that has to be strained first.
      if ((Is(sub_8211FA70, target) || Is(sub_8211EE08, target, kGuards)) && !part.IsSkill()) counts = false;
      if (int32_t(Guest(sub_8211FBF8, target)) > 0) {
        const int32_t skill_hits = skill != 0 ? SByte(Word(skill) + kRecordHits) : 1, hits = skill_hits > 1 ? skill_hits : 1;
        const int32_t strain = Int(target + kStrain);
        if (Sub(Sub(int32_t(Guest(sub_8211FBF8, target)), hits), strain) > 0) counts = false;
      }
    }
    const float damage = Forecast(unit, target, part.kind);
    float value = counts ? damage / float(part.cost) : 0;
    value = for_allies ? SupportValue(target, value) : AttackValue(i, p, target, value, low, high);
    PutReal(ScoreAt(kScores, i, p), value);
  }
  if (does_damage && low != kNothing) FavourWeakTargets(p, low, high);
}

// The HP it gives back and the ailment it cures.
float Planner::SupportValue(uint32_t target, float value) {
  const int32_t most = Int(target + kMaxHp), now = Int(target + kHp);
  if (now < most) {
    value = -value;
    const float missing = float(Sub(most, now));
    if (value > missing) value = missing;
  } else {
    value = 0;
  }
  if (Word(At(kForecast)) & kForecastCures) {
    if (const int32_t ailment = Int(target + kAilment); ailment != 0) {
      const float cure = MulAdd(Real(unit + kMagicAttack), 3.0f, 200.0f);  // 82001638, 82001634
      value = ailment == 3 ? cure + value : MulAdd(cure, SByte(target + kAilmentTurns) > 1 ? kHalf : 0.2f, value);
    }
  }
  if (value > 0) {
    if (target == unit) {
      value *= 2.0f;  // 82001664
    } else if (Word(unit + kSide) == Word(target + kSide)) {
      value *= 1.5f;  // 82001650
    }
  }
  return value;
}

// The damage and the ailment. A unit it defeats also counts by the harm that unit could do.
float Planner::AttackValue(uint32_t i, uint32_t p, uint32_t target, float value, float& low, float& high) {
  const uint32_t after = At(kDamage) + i * 4;
  if (const float now = float(Int(target + kHp)); !(now < 0)) PutReal(after, now - value);
  if (!(Real(after) > 0)) {
    PutReal(after, 0);
    PutReal(ScoreAt(kRelief, i, p), Real(At(kHarm) + i * 4));
  }
  const float hp_after = Real(after);
  if (low > hp_after) low = hp_after;
  if (high < hp_after) high = hp_after;
  if (Byte(target + kInvulnerable) != 0) value *= kNearlyNothing;

  const int32_t ailment = Int(At(kForecastAilment));
  if (ailment == Int(target + kAilment) || ailment == 0 || Is(sub_8211ED88, target, ailment)) return value;
  const float chance = Real(unit + kAttack) * float(Int(At(kForecastChance))) * kNearlyNothing;
  return MulAdd(AilmentFactor(ailment, Int(target + kAilment), SByte(target + kAilmentTurns)), chance, value);
}

// Up to 30% more for the target with the least HP left.
void Planner::FavourWeakTargets(uint32_t p, float low, float high) {
  if (Byte(unit + kLevel3Only) != 0 && parts[p].IsSkill() && Sub(gauge, reserve) >= 4)
    for (uint32_t i = 0; i != target_count; ++i) PutReal(ScoreAt(kScores, i, p), Real(ScoreAt(kScores, i, p)) * kLittle);
  const float span = high - low;
  if (!(span > 0)) return;
  const float scale = 1.0f / span;
  for (uint32_t i = 0; i != target_count; ++i) {
    const float bonus = MulAdd((high - Real(At(kDamage) + i * 4)) * scale, kSpread, 1.0f);
    PutReal(ScoreAt(kScores, i, p), MulAdd(bonus, Real(ScoreAt(kScores, i, p)), Real(ScoreAt(kExtra, i, p))));
  }
}

// ------------------------------------------------------------------------------------------------
// The tiles an action can be done from
// ------------------------------------------------------------------------------------------------

// Hands a tile and what the action does from there to AiPlan_Offer. r4 is not an argument of it.
void Planner::Offer(uint32_t cell, uint32_t tile, const Part& part, bool single, uint32_t aim, uint32_t direction,
                    bool reachable, float relief, float best, float push, float total, int32_t gauge_left, uint32_t target,
                    int32_t follow_up) {
  PutWord(At(0x5C), uint32_t(gauge_left));
  PutWord(At(0x7C), target);
  PutWord(At(0x84), uint32_t(follow_up));
  ctx.f1.f64 = relief;
  ctx.f2.f64 = best;
  ctx.f3.f64 = push;
  ctx.f4.f64 = total;
  Guest(sub_8210C168, At(kPlan), trace::Unused{}, cell, tile, single && part.IsSkill() ? 1 : part.kind, aim, direction,
        reachable);
}

void Planner::AddTarget(Sums& sums, uint32_t i) const {
  for (uint32_t p = 0; p < part_count; ++p) {
    sums.relief[p] = Real(ScoreAt(kRelief, i, p)) + sums.relief[p];
    sums.score[p] = Real(ScoreAt(kScores, i, p)) + sums.score[p];
  }
}

bool Planner::PrefersLevel3(const Sums& sums) const {
  return !parts[0].IsSkill() && part_count == 3 && sums.score[0] > sums.score[1] && sums.score[0] > sums.score[2];
}

// Whether the gauge left comes out even with this attack and what is to follow it.
bool Planner::Fits(int32_t kind, int32_t left, const Chain& chain, bool level3) {
  if (kind & kSkill) return true;
  if (chain.single) return kind == 1;
  if (chain.next != 0) {
    const int32_t rest = Sub(left, chain.cost);
    if (rest <= 0) return rest == 0;
    return kind == (rest % 2 != 0 ? 1 : chain.next);
  }
  return !level3 || left <= 3 || left % 3 == 0 || kind == left % 3;
}

bool Planner::CanPushFrom(uint32_t i, int32_t left, bool works, uint32_t tile) {
  if (!works || level3_push == 0 || left < 3 || !Is(sub_820CFDD0, Target(i))) return false;
  const uint32_t list = At(kFollow) + i * kFollowSize;
  return InList(Word(list), list + 4, tile);
}

// What a level 3 attack's push is worth, or it and the next one's.
float Planner::PushBonus(uint32_t i, uint32_t direction, int32_t distance, int32_t left) const {
  const uint32_t row = PushRow(PushIndex(Sub(past_reach, distance)), i, direction);
  const int32_t went = Add(Int(row + level3_push * 8 + 4), distance);
  float bonus = 1.0f;
  if (combo_push != 0 && left >= 5 && went > reach && went <= combo_reach)
    if (const float both = Real(row + combo_push * 8); both > bonus) bonus = both;
  if (const float one = Real(row + level3_push * 8); bonus < one) bonus = one;
  return bonus;
}

// The attack leaves the target where no other can reach it.
float Planner::MissFactor(const Part& part, Chain& chain) const {
  if (part.IsSkill()) return kWastes;
  chain.cost = part.cost;
  chain.next = 2;
  return 1.0f;
}

// Launching a unit is worth it from a tile the launch attack reaches it from, with gauge for that.
float Planner::LaunchFactor(const Part& part, uint32_t i, uint32_t tile, int32_t left, Chain& chain) {
  if (!LaunchesFrom(i, tile)) return MissFactor(part, chain);
  const bool odd = (left & 1) != 0;
  if (left < 2) {
    if (!odd) return 1.0f;
    if (part.IsSkill()) return kLittle;
    chain.single = true;
    return 1.0f;
  }
  if (part.IsSkill()) {
    if (odd) chain.single = true;
  } else if (Word(LaunchOf(i) + kLaunchSteady) == 0 && launch_type >> 16 == kKnocksDown) {
    chain.cost = part.cost + 2;
    chain.next = 2;
  } else {
    chain.cost = part.cost;
    chain.next = 3;
  }
  return kLaunchBonus;
}

// What an attack that pushes the target leaves for the next one: which of its attacks still reaches it.
float Planner::PushFactor(const Part& part, uint32_t target_unit, uint32_t row, float push, int32_t distance, int32_t left,
                          Chain& chain, int32_t& follow_up) const {
  if (left <= 0) return 1.0f;
  const bool is_skill = part.IsSkill(), another = is_skill && last_target != target_unit;
  const auto then = [&](int32_t cost, int32_t next) {
    chain.cost = cost;
    chain.next = next;
  };
  const int32_t went = Add(Int(row + part.Tiles() * 8 + 4), distance);
  if (went > longest_reach) return MissFactor(part, chain);
  if (went > combo_reach && went <= skill_reach) {
    if (is_skill) return MissFactor(part, chain);
    follow_up = skill_cost;
    then(part.cost + 1, 2);
    return 1.0f;
  }
  if (went <= reach) {
    if (push < 1.0f) then(0, 2);
    return 1.0f;
  }
  if (another) return MissFactor(part, chain);
  if (left < 2) {
    if (!(left & 1)) return 1.0f;
    if (is_skill) return kLittle;
    if (went <= push_skill_reach) {
      follow_up = push_skill_cost;
      then(part.cost + 1, 2);
    } else if (!(push < 1.0f)) {
      chain.single = true;
    }
    return 1.0f;
  }
  const int32_t went_twice = Add(Int(row + combo_push * 8 + 4), distance);
  if (left > 2 && went_twice <= push_skill_reach && !is_skill) {
    follow_up = push_skill_cost;
    then(part.cost + 3, 2);
  } else if (push < 1.0f) {
    then(0, 2);
  } else if (went_twice <= combo_reach && left < 6) {
    then(part.cost, 3);
  } else {
    then(part.cost + 2, 2);
  }
  return kLaunchBonus;
}

// An attack in one of the four directions: every tile in line with each target.
void Planner::TryCross(bool halves) {
  PutWord(At(kPlan) + kPlanIsAttack, 1);
  for (uint32_t i = 0; i != target_count; ++i) {
    const uint32_t target = Target(i);
    if (!HitsInAir(target)) continue;
    for (uint32_t d = 0; d < 4; ++d) {
      const uint32_t opposite = Guest(sub_82173F30, d);
      PutWord(At(kRangeCount), kTileRoom);
      PutWord(At(kTargetTile), Word(target + kTile));
      Clear(kRangeTiles, kTileRoom * 2);
      Guest(sub_82113D10, search, At(kTargetTile), At(kRange), d, At(kRangeCount), At(kRangeTiles));
      for (uint32_t k = 0; k != Word(At(kRangeCount)); ++k)
        TryCrossTile(halves, i, target, d, opposite, At(kRangeTiles) + k * 2);
    }
  }
}

void Planner::TryCrossTile(bool halves, uint32_t i, uint32_t target, uint32_t direction, uint32_t opposite, uint32_t at) {
  const uint32_t tile = TileAt(LoadTile(at)), cell = CellAt(LoadTile(at));
  if (tile == 0 || cell == 0 || !Has(cell, kInMoveRange)) return;
  const int32_t target_height = Short(At(kTargetTile) + 2), height = HeightOf(tile);
  const bool halved = halves && height != target_height;
  const int32_t distance = Distance(LoadTile(At(kTargetTile)), LoadTile(at));
  PutWord(At(kAreaCount), kTileRoom);
  Clear(kAreaTiles, kTileRoom * 2);
  Guest(sub_82113FD8, search, at, At(kShape), At(kTargetTile), kNoDirection, At(kAreaCount), At(kAreaTiles));

  Sums sums;
  int32_t weight = 0;
  for (uint32_t j = 0; j != target_count; ++j) {
    const uint32_t other = Target(j);
    if (!Is(sub_8211CC70, other, Word(At(kAreaCount)), At(kAreaTiles)) || !HitsInAir(other)) continue;
    if (first_search) weight = Add(weight, Int(At(kWeights) + j * 4));
    AddTarget(sums, j);
  }
  const bool level3 = PrefersLevel3(sums);
  if (first_search) RaiseWeight(cell, Clamp(halved ? weight >> 1 : weight, 1, 0xFF));

  const int32_t gauge_here = GaugeAt(cell), left = Sub(gauge_here, reserve);
  const bool works = WorksAt(height, target_height);
  const float push = CanPushFrom(i, parts[0].IsSkill() ? Sub(left, 1) : left, works, at)
                         ? PushBonus(i, direction, distance, parts[0].IsSkill() ? Sub(left, 1) : left)
                         : 1.0f;
  Chain chain;
  float best = 0;
  int32_t follow_up = 0;
  for (uint32_t p = 0; p < part_count; ++p) {
    const Part& part = parts[p];
    const int32_t left_after = Sub(Sub(gauge_here, part.cost), reserve);
    float factor = halved && !part.IsSkill() ? kHalf : 1.0f;
    int32_t follows = 0;
    if (works) {
      // A cross of two tiles pushes the nearer target past the farther one.
      const uint32_t past = distance == 1 && Byte(At(kShape)) == kCrossTwo && part.Does() == kPushes ? 1 : 0;
      const uint32_t row = PushRow(past, i, direction), row_back = PushRow(past, i, opposite);
      float pushed = 1.0f;
      if (part.Does() == kPushes || part.Does() == kPulls) {
        pushed = Real((part.Does() == kPulls ? row_back : row) + part.Tiles() * 8);
        factor = pushed * factor;
      } else if (part.Does() == kLaunches && left_after > 0 && Word(LaunchOf(i)) != 0) {
        factor *= LaunchFactor(part, i, at, left_after, chain);
      }
      if (Is(sub_820CFDD0, target)) {
        if (part.Does() == kPushes) {
          factor *= PushFactor(part, target, row, pushed, distance, left_after, chain, follows);
        } else if (part.Does() == kPulls && Int(row_back + part.Tiles() * 8 + 4) >= distance) {
          factor *= kLittle;
        }
      }
    }
    const float score = sums.score[p] * factor;
    sums.total[p] = score * (Fits(part.kind, left, chain, level3) ? 1.0f : kWastes);
    if (best < score) {
      best = score;
      follow_up = follows;
    }
  }
  ClearSearch();
  for (uint32_t p = 0; p < part_count; ++p)
    Offer(cell, at, parts[p], chain.single, At(kTargetTile), kNoDirection, true, sums.relief[p], best, push, sums.total[p],
          Sub(gauge_here, parts[p].cost), i, follow_up);
}

// An attack on a tile within a distance, with an area around it: every tile that hits a target, from
// every tile near enough. The 4 byte cells hold which targets a tile hits.
void Planner::TryDiamond() {
  Guest(sub_820F8AD0, grid);
  diamond_count = 0;
  Clear(kDiamondTiles, kMaxDiamondTiles * 2);
  const uint32_t first_target = for_allies ? 1 : 0;  // the unit itself is seen to in TryDiamondFrom
  const int32_t near = SByte(At(kRange) + 1) + 2;
  for (uint32_t j = first_target; j != target_count; ++j) ListTilesNear(j, Target(j), near);
  if (for_allies) ListOwnTiles();
  for (uint32_t k = 0; k != diamond_count; ++k) TryDiamondAim(LoadTile(At(kDiamondTiles) + k * 2), first_target);
}

void Planner::ListDiamondTile(Tile t, uint32_t cell4, uint32_t marks) {
  PutTile(At(kDiamondTiles) + diamond_count++ * 2, t);
  PutWord(cell4, marks | kListed);
}

// near: from fewer tiles away than that of a reachable one, the unit can do it.
void Planner::ListTilesNear(uint32_t j, uint32_t target, int32_t near) {
  const uint32_t at = Word(target + kTile);  // row, column and height
  const Tile center{int8_t(at >> 24), int8_t(at >> 16)};
  SquareAround(kAreaRect, center.row, center.column, SByte(At(kRange) + 2));
  for (int32_t row = FirstRow(kAreaRect); row <= LastRow(kAreaRect); ++row) {
    for (int32_t column = FirstColumn(kAreaRect); column <= LastColumn(kAreaRect); ++column) {
      if (diamond_count >= kMaxDiamondTiles) return;
      const Tile t{row, column};
      if (Distance(t, center) > SByte(At(kRange) + 2)) continue;
      const uint32_t tile = TileAt(t), cell = CellAt(t), cell4 = Cell4At(t);
      if (cell == 0 || cell4 == 0 || !Walkable(tile)) continue;
      if (Byte(At(kRange) + 3) == 0 && HeightOf(tile) != int16_t(at)) continue;
      if (!HitsInAir(target)) continue;
      const uint32_t marks = Bit(j) | Word(cell4);
      PutWord(cell4, marks);
      if (marks & kListed) continue;
      ListDiamondTile(t, cell4, marks);
      const int32_t from_reachable = int32_t(Byte(cell + kCellNear));
      if (from_reachable != 0 && from_reachable < near) PutWord(cell4, marks | kListed | kNearReachable);
    }
    if (diamond_count >= kMaxDiamondTiles) return;
  }
}

// Something for allies can also be done around the unit itself, wherever it goes.
void Planner::ListOwnTiles() {
  for (int32_t row = FirstRow(kMoveRect); row <= LastRow(kMoveRect); ++row)
    for (int32_t column = FirstColumn(kMoveRect); column <= LastColumn(kMoveRect); ++column) {
      if (diamond_count >= kMaxDiamondTiles) break;
      const Tile t{row, column};
      const uint32_t cell = CellAt(t), cell4 = Cell4At(t);
      if (cell == 0 || !Has(cell, kReachable) || cell4 == 0) continue;
      if (const uint32_t marks = Word(cell4); !(marks & kListed)) ListDiamondTile(t, cell4, marks);
    }
}

void Planner::TryDiamondAim(Tile aim, uint32_t first_target) {
  const uint32_t tile = TileAt(aim), cell = CellAt(aim), cell4 = Cell4At(aim);
  if (tile == 0 || cell == 0 || cell4 == 0) return;
  Sums sums;
  int32_t last = -1;  // the last target it does something to
  if (first_target != target_count) {
    const uint32_t marks = Word(cell4);
    for (uint32_t j = first_target; j != target_count; ++j) {
      if (!(marks & Bit(j))) continue;
      AddTarget(sums, j);
      for (uint32_t p = 0; p < part_count; ++p)
        if (Real(ScoreAt(kScores, j, p)) > 0) last = int32_t(j);
    }
  }
  bool any = false;
  for (uint32_t p = 0; p < part_count; ++p) any = any || sums.score[p] > 0;
  if ((last < 0 || !any) && (!for_allies || !Has(cell, kReachable))) return;

  const bool level3 = PrefersLevel3(sums);
  PutTile(At(kAimTile), aim);
  Store16(base, At(kAimTile) + 2, uint16_t(HeightOf(tile)));
  SquareAround(kFromRect, aim.row, aim.column, SByte(At(kRange) + 1));
  const uint32_t from = At(kFromTile);
  for (PutByte(from, uint32_t(FirstRow(kFromRect))); SByte(from) <= LastRow(kFromRect); PutByte(from, Byte(from) + 1))
    for (PutByte(from + 1, uint32_t(FirstColumn(kFromRect))); SByte(from + 1) <= LastColumn(kFromRect);
         PutByte(from + 1, Byte(from + 1) + 1))
      TryDiamondFrom(aim, tile, cell4, last, sums, level3);
}

void Planner::TryDiamondFrom(Tile aim, uint32_t aim_tile, uint32_t aim_cell4, int32_t last, Sums& sums, bool level3) {
  const uint32_t from = At(kFromTile);
  const int32_t distance = Distance(aim, LoadTile(from));
  if (distance > SByte(At(kRange) + 1)) return;
  const uint32_t tile = TileAt(LoadTile(from)), cell = CellAt(LoadTile(from));
  if (tile == 0 || cell == 0 || !Has(cell, kInMoveRange)) return;
  // Whether it hits the unit itself, who is then on this tile.
  const bool on_itself = for_allies &&
                         (Byte(At(kRange) + 3) != 0 || HeightOf(aim_tile) == Short(At(kUnitTile) + 2)) && HitsInAir(unit) &&
                         distance <= SByte(At(kRange) + 2);
  const int32_t gauge_here = GaugeAt(cell), left = Sub(gauge_here, reserve);
  const int32_t left_for_push = parts[0].IsSkill() ? Sub(left, 1) : left;
  const uint32_t i = uint32_t(last);
  bool works = false;
  float push = 1.0f;
  if (last >= 0) {
    works = !parts[0].NeedsSameHeight();
    if (first_search) RaiseWeight(cell, Int(At(kWeights) + i * 4));
    const uint32_t direction = Guest(sub_821746A0, from, At(kAimTile));
    if (direction < uint32_t(kNoDirection) && CanPushFrom(i, left_for_push, works, from))
      push = PushBonus(i, direction, Distance(LoadTile(At(kAimTile)), LoadTile(from)), left_for_push);
  }
  if (part_count == 0) return;

  Chain chain;
  float best = 0;
  for (uint32_t p = 0; p < part_count; ++p) {
    const Part& part = parts[p];
    const int32_t left_after = Sub(left, part.cost);
    float score = sums.score[p];
    if (on_itself) score = Real(ScoreAt(kScores, 0, p)) + score;
    float factor = 1.0f;
    if (works && left_after > 0 && part.Does() == kLaunches && Word(LaunchOf(i)) != 0)
      factor = LaunchFactor(part, i, from, left_after, chain);
    score *= factor;
    sums.total[p] = score * (Fits(part.kind, left, chain, level3) ? 1.0f : kWastes);
    if (best < score) best = score;
  }
  if (!(best > 0)) return;
  ClearSearch();
  for (uint32_t p = 0; p < part_count; ++p)
    Offer(cell, from, parts[p], chain.single, At(kAimTile), kNoDirection, (Word(aim_cell4) & kNearReachable) != 0 || on_itself,
          sums.relief[p], best, push, sums.total[p], Sub(gauge_here, parts[p].cost), i, 0);
}

// An attack that hits everything in a direction: each tile once per direction, noted in the 4 byte cells.
void Planner::TryLine() {
  Guest(sub_820F8AD0, grid);
  PutWord(At(kPlan) + kPlanIsAttack, 1);
  for (uint32_t i = 0; i != target_count; ++i) {
    const uint32_t target = Target(i);
    PutWord(At(kLineTarget), Word(target + kTile));
    for (uint32_t d = 0; d < 4; ++d) {
      const uint32_t opposite = Guest(sub_82173F30, d);
      PutWord(At(kRangeCount), kTileRoom);
      Clear(kRangeTiles, kTileRoom * 2);
      Guest(sub_82113898, search, At(kLineTarget), At(kRange), d, At(kRangeCount), At(kRangeTiles));
      for (uint32_t k = 0; k != Word(At(kRangeCount)); ++k) TryLineTile(i, target, d, opposite, At(kRangeTiles) + k * 2);
    }
  }
}

void Planner::TryLineTile(uint32_t i, uint32_t target, uint32_t direction, uint32_t opposite, uint32_t at) {
  const uint32_t tile = TileAt(LoadTile(at)), cell = CellAt(LoadTile(at)), cell4 = Cell4At(LoadTile(at));
  if (tile == 0 || cell == 0 || cell4 == 0 || !Has(cell, kInMoveRange) || (Bit(direction) & Word(cell4))) return;
  if (first_search) RaiseWeight(cell, Int(At(kWeights) + i * 4));
  PutWord(cell4, Bit(direction) | Word(cell4));
  const int32_t distance = Distance(LoadTile(At(kLineTarget)), LoadTile(at));
  PutWord(At(kAreaCount), kTileRoom);
  Clear(kAreaTiles, kTileRoom * 2);
  Guest(sub_82113FD8, search, at, At(kRange), At(kLineTarget), direction, At(kAreaCount), At(kAreaTiles));
  Sums sums;
  for (uint32_t j = 0; j != target_count; ++j) {
    const uint32_t other = Target(j);
    if (Is(sub_8211CC70, other, Word(At(kAreaCount)), At(kAreaTiles)) && HitsInAir(other)) AddTarget(sums, j);
  }
  const bool works = WorksAt(HeightOf(tile), Short(At(kLineTarget) + 2));
  const int32_t gauge_here = GaugeAt(cell), left = Sub(gauge_here, reserve);
  const int32_t left_for_push = parts[0].IsSkill() ? Sub(left, 1) : left;
  const float push = CanPushFrom(i, left_for_push, works, at) ? PushBonus(i, direction, distance, left_for_push) : 1.0f;

  const uint32_t past = PushIndex(Sub(SByte(At(kShape) + 1), distance));
  const uint32_t row = PushRow(past, i, direction), row_back = PushRow(past, i, opposite);
  ClearSearch();
  for (uint32_t p = 0; p < part_count; ++p) {
    const Part& part = parts[p];
    const int32_t gauge_left = Sub(gauge_here, part.cost), left_after = Sub(gauge_left, reserve);
    const int32_t does = part.Does();
    float score = sums.score[p];
    bool single = false;
    if (works) {
      if (Word(LaunchOf(i)) != 0 && does == kLaunches) {
        const bool launches = LaunchesFrom(i, at), odd = (left_after & 1) != 0;
        if (launches && odd && left_after >= 2) single = true;
        if (!launches || (odd && left_after < 2)) score *= kNearlyNothing;
      }
      if (Is(sub_820CFDD0, target)) {
        if (does == kPushes) {
          score = Real(row + part.Tiles() * 8) * score;
          const int32_t went = Add(Int(row + part.Tiles() * 8 + 4), distance);
          const bool another = part.IsSkill() && last_target != target;
          // Out of the reach of what it can do next.
          if (left_after > 0 && (went > combo_reach || (went > reach && (another || left_after != 2)))) score *= kNearlyNothing;
        } else if (does == kPulls) {
          score = Real(row_back + part.Tiles() * 8) * score;
          if (Int(row_back + part.Tiles() * 8 + 4) >= distance) score *= kLittle;
        }
      }
    }
    Offer(cell, at, part, single, At(kLineTarget), direction, true, sums.relief[p], score, push, 0, gauge_left, i, 0);
  }
}

// Puts what AiPlan_Offer found best into the action's entry.
void Planner::KeepBest(uint32_t action) {
  const uint32_t plan = At(kPlan);
  const Tile here = LoadTile(At(kUnitTile));
  Tile step = LoadTile(plan + kPlanStep);
  if (step.row == here.row && step.column == here.column) {
    step = {-1, -1};
    PutTile(plan + kPlanStep, step);
  }
  first_search = false;
  const float best = Real(plan + kPlanBest);
  if (!(best > 0)) return;
  found_attack = true;
  int32_t kind = Int(plan + kPlanKind);
  if (kind != 0) {
    if (!may_attack) kind = 0;
    if (Is(sub_8211ECF0, unit) && !(kind & kSkill)) kind = 0;
    if (kind == 0) PutWord(plan + kPlanKind, 0);
  }
  if (!may_do_both && step.row >= 0) return;
  const uint32_t direction = Word(plan + kPlanDirection);
  const Tile aim = LoadTile(plan + kPlanTile);
  if (kind != 0 && (aim.row < 0 || aim.column < 0) && direction == uint32_t(kNoDirection)) return;

  if (!(kind & kSkill) && Word(action + kActionSkill) != 0) PutWord(action + kActionSkill, 0);
  PutReal(action + kActionScore, best);
  const uint32_t follow_up = Word(plan + kPlanFollowUp);
  const uint16_t tile = Load16(base, plan + kPlanTile), step_tile = Load16(base, plan + kPlanStep);
  const int32_t target = Int(plan + kPlanTarget);
  PutWord(action + kActionKind, uint32_t(kind));
  PutWord(action + kActionDirection, direction);
  PutWord(action + kActionFollowUp, follow_up);
  Store16(base, action + kActionTile, tile);
  Store16(base, action + kActionStep, step_tile);
  if (target < 0 || target >= kMaxUnits) return;
  const uint32_t list = IsSupport(Word(action + kActionSkill)) ? kAllies : kEnemies;
  PutWord(action + kActionTarget, Word(At(list) + uint32_t(target) * 4));
}

// ------------------------------------------------------------------------------------------------
// The decision
// ------------------------------------------------------------------------------------------------

// Takes the best action and the way to the tile it is done from. false: it is only a walk that leads nowhere.
bool Planner::TakeAction(uint32_t best) {
  uint32_t step = 0;
  PutWord(At(kChosenStep), 0);
  PutTile(At(kChosenTile), {-1, -1});
  const bool acts =
      Word(best + kActionAbility) != 0 || Word(best + kActionKind) != 0 || Word(best + kActionSkill) != 0;
  if (Byte(best + kActionStep + 1) < 0x80) {
    Guest(sub_8210B5E0, best + kActionStep, large_boss, Load64(base, unit + kPosition), Load64(base, unit + kPosition + 8), 0,
          acts ? 0 : Byte(own_cell + kCellValue) >> 1, At(kChosenStep), At(kChosenTile));
    step = Word(At(kChosenStep));
  }
  const int32_t row = SByte(At(kChosenTile));
  if (!acts) {
    if (step == 0 && row < 0) return false;
    if (Word(unit + kOrderDelay) == 1) return GoToOrderTile();
  }
  Copy(kBestCopy, best, kActionSize);
  const uint16_t tile = Load16(base, At(kChosenTile));
  if (acts && UseAbilityFirst(tile)) return true;
  const uint32_t tile_out = TileOut(), act_out = ActOut();
  PutWord(StepOut(), step);
  Store16(base, tile_out, tile);
  CopyWords(act_out, At(kBestCopy), kActionWords);
  return true;
}

// An ability of its own that makes the attack stronger comes before it. The attack is then decided anew.
bool Planner::UseAbilityFirst(uint32_t tile) {
  const uint32_t chosen = At(kBestCopy), skill = Word(chosen + kActionSkill);
  if (skill != 0) {
    const uint32_t record = Word(skill);
    if (Byte(record + kRecordKind) == kSupportSkill || Short(record + kRecordPower) <= 0) return false;
  }
  const uint32_t target = Word(chosen + kActionTarget);
  if (target == 0) return false;
  ClearActions();
  const int32_t count = AddAbilities();
  if (count <= 0) return false;
  const uint32_t kind = Word(chosen + kActionKind), follow_up = Word(chosen + kActionFollowUp);
  int32_t cost = int32_t(follow_up), element;
  if ((kind & kSkill) && skill != 0) {
    const uint32_t record = Word(skill);
    cost = Add(Short(record + kRecordCost), cost);
    element = SByte(record + kRecordElement);
  } else {
    element = int32_t(Guest(sub_8211F288, unit));
  }
  // The tile it will be on: whether something else can be hit from there.
  const uint32_t at = At(kChosenTile);
  uint32_t there = Load16(base, At(kUnitTile));
  if (int8_t(tile >> 8) >= 0) {
    there = tile;
  } else if (const uint32_t path = Word(grid + 0x1AC); path != 0) {
    there = Load16(base, path);
  }
  Store16(base, at, uint16_t(there));
  const uint32_t cell = CellAt(LoadTile(at));
  PutWord(At(0x54), cell != 0 && Byte(cell + kCellWeight) != 0);
  PutWord(At(0x5C), skills_usable);
  Guest(sub_8210B8D8, unit, count, At(kActions), target, kind, skill, element, cost);
  return TakeBestAction(count);
}

bool Planner::UseSupport() {
  PutWord(At(kActionCount), 0);
  ClearActions();
  const int32_t count = AddAbilities();
  Guest(sub_8210BB40, unit, count, At(kActions), enemy_count);
  return TakeBestAction(count);
}

// Without anything to do: to the best boost point in reach, away from the enemies after an attack it
// cannot make this turn, or toward the nearest enemy.
bool Planner::Walk() {
  uint32_t best = 0;
  float most = 0;
  const Range points = BoostPoints();
  for (uint32_t point = points.begin; point != points.end; point += kBoostPointSize) {
    if (ReachableCell(LoadTile(point)) == 0) continue;
    const float value = float(int32_t(Guest(sub_8210AFC8, point)));
    if (!(value > 0 && best == 0) && !(most < value)) continue;
    best = point;
    most = value;
  }
  if (best != 0) return GoTo(best, 0);
  if (int32_t(enemy_count) <= 0) return false;
  if (!found_attack) return FindTileNearEnemy() && GoTo(At(kChosenTile), 1);
  if (holds_tiles || ValueOf(own_cell) >= kUnrated || SByte(At(kSafeTile) + 1) < 0) return false;
  return GoTo(At(kSafeTile), 0);
}

// The tile around the nearest enemy that is about as far to walk to as the enemy itself.
bool Planner::FindTileNearEnemy() {
  constexpr int32_t kOutOfRange = 20;  // the distances of cells outside the move range start here
  const auto distance_of = [&](uint32_t cell) {
    const int32_t distance = int32_t(Byte(cell + kCellDistance));
    return Has(cell, kInMoveRange) ? distance : distance - kOutOfRange;
  };
  uint32_t enemy = 0;
  int32_t to_enemy = INT32_MAX;
  for (uint32_t i = 0; i != enemy_count; ++i) {
    const uint32_t other = Enemy(i);
    const uint32_t cell = CellAt(LoadTile(other + kTile));
    if (cell == 0) continue;
    const int32_t distance = distance_of(cell);
    if (to_enemy <= distance) continue;
    to_enemy = distance;
    enemy = other;
  }
  if (enemy == 0 || to_enemy <= 0) return false;

  const Tile center = LoadTile(enemy + kTile);
  PutTile(At(kChosenTile), {-1, -1});
  int32_t best_column = -1;
  int32_t best_off = INT32_MAX, best_apart = INT32_MAX, best_value = INT32_MIN, best_distance = INT32_MAX;
  for (int32_t row = center.row - 4; row <= center.row + 4; ++row)
    for (int32_t column = center.column - 4; column <= center.column + 4; ++column) {
      const uint32_t cell = CellAt({row, column});
      if (cell == 0 || Has(cell, kTaken)) continue;
      const int32_t distance = distance_of(cell);
      if (distance <= 0) continue;
      const int32_t apart = Distance(center, {row, column});
      const int32_t off = distance > to_enemy ? distance - to_enemy : to_enemy - distance;
      const int32_t value = int32_t(Byte(cell + kCellValue) >> 1);
      // A tile one step nearer or farther is better than one exactly as far.
      const auto better = [&] {
        if (best_off != off) return best_off > off ? !(best_off == 1 && off == 0) : best_off == 0 && off == 1;
        if (best_apart != apart) return best_apart > apart;
        if (best_value != value) return best_value < value;
        return best_distance > distance;
      };
      if (!better()) continue;
      best_column = int8_t(column);
      best_off = off;
      PutByte(At(kChosenTile), uint32_t(row));
      best_apart = apart;
      best_value = value;
      best_distance = distance;
    }
  PutByte(At(kChosenTile) + 1, uint32_t(best_column));
  return best_column >= 0;
}

void Planner::UseStandby() {
  if (standby == 0 || gauge < Short(standby + kAbilityCost) || !Is(sub_8211DAB0, unit, standby)) return;
  if (Byte(standby + kAbilityId) == kStandbyWhenWeak) return;
  if (Byte(standby + kAbilityKind) == 4 && Int(unit + kSide) != 1) return;
  PutWord(ActOut() + kActionAbility, standby);
}

}  // namespace

// (state, goal, whether it is on a tile of its order (not read), &action, &step, &tile): see the top.
void Native_AiPlan_Actions(PPCContext& ctx, u8* base) {
  const uint32_t goal = ctx.r4.u32, act_out = ctx.r6.u32, step_out = ctx.r7.u32, tile_out = ctx.r8.u32;
  Frame f(ctx, base, kFrameSize);
  const trace::Locals locals(kLocals);
  Planner(ctx, base, f).Run(goal, act_out, step_out, tile_out);
}

}  // namespace sf3::combat

#endif  // SF3_RETAIL
