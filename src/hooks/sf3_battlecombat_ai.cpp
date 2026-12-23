// sf3 - the battle AI's states and targets, boost points and the tiles an attack covers, native (retail build).
// The list is src/sites/retail/battlecombat_ai_sites.h; hooks and check are in sf3_battlecombat.cpp.
//
// The battle's objects hang off 825E1FC4: +C the battle, +10 the terrain, +24 the movement grid, +28 the HUD's
// chances, +3C the map's objects, +44 the tile lists of the map, +50 the map's events, +58 the unit array,
// +60 the range shown on the map, +6C the target panel, +78 the boost points, +84 the battle's panels.
// Units are described in sf3_units.cpp. The states are nodes of a state machine: +4 the parent, +10 (or +14)
// the phase they are in, their Enter, Update (with the time step) and Draw in the vtable.
//
// A turn of the AI: BSAIThink plans it and hands it to BSAIAct, which goes through its phases, each in a
// state of its own that returns to it:
//   2 use an ability (+20), 3 move (+30 the path's first step; large units have a position at +40 instead,
//   -999 for none), 4 attack (+1C the kind of attack), 5 use an action (+24), 1 done.
//   +14 the unit, +18 the target the camera and the HUD follow, +28 the target tile, +2C its direction.
// BSAITarget and BSAIWait have +14 the state to return to, +18 a timer, +24 the target tile, +28 its direction;
// BSAITarget +1C the unit and +20 the kind of attack, BSAIWait +1C the action and +20 the unit.
//
// Terrain tile (2 bytes): +0 bit 0x80: a unit can stand there, +1 the height. Grid cell (8 bytes): +0 and +2
// tie-breaks, +3 flags (0x80 in reach, 0x20 no attack from here), +4 the cost with bit 0 as a flag,
// +6 how far from the enemies (small is dangerous), +7 the distance to all units (0: not known yet).
//
// The AI's plan (0x70 bytes, set up by AiPlan_Init): the best offer so far, in the order it is compared:
//   +0 it attacks   +4 its cell is in reach   +8 it is allowed   +C the cell's flag   +10 a score   +14 enough of
//   something (+54 the threshold)   +18 the cell's +2   +1C, +20, +24 more scores   +28 cost   +2C the cell's +0
//   +30 distance to the target   +34..+45 the attack and its target tile   +46 the tile to stand on
//   +48..+60 which of them count   +64 the cell
//
// A target entry (0x28 bytes): +4 the ability or action to use (+1 its id, +4 its kind, +8 its SP cost),
//   +14 the score, +18 a tie-break.
//
// Boost points are tiles that help who stands on them at the start of a round. The table has a virtual base:
// at its [+0]+4 is the offset of the records (+8 their number, +C the array). A record (12 bytes): +0 the tile,
// +2 its id (FF: none), +3 in use, +4 the type (0 HP, 1 the side's HP, 2 SP, 3 the side's SP, 4 gauge,
// 5 leader points), +8 its effect. The table's +4 turns them all on, +8 hides them.
//
// The search for an attack's tiles (0x4C bytes): +0 the terrain, +4 the grid, +8 the attacker's tile, +A its height,
//   +C the shape (6 bytes: +C kind, +D reach, +E for the range: the part too near, for a line: its width,
//   +F heights: 0 the same, 1 one up or down, 2 what is in sight (lines: any), 3 any), +12 the target tile,
//   +14 the direction, +18 tiles found, +1C room for them, +20 the tiles, +2C the height so far,
//   +30 the first tile's height, +34 the highest so far.
// Directions: 0 row down, 1 row up, 2 column down, 3 column up (down: towards 0).
//
// leafgen: calls only.

#ifdef SF3_RETAIL

#include <cstdint>

#include "sf3_trace.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820C5D70)  // moves the camera to a position (camera, position)
SF3_GUEST(sub_820CB220)  // TableRecords_At
SF3_GUEST(sub_820CB378)  // IdValueList_Find
SF3_GUEST(sub_820CCFA8)  // finds a loaded effect (loader, id)
SF3_GUEST(sub_820CD160)  // asks the loader for an effect (loader, id, 0)
SF3_GUEST(sub_820CFE28)  // Tile_DirectionTo
SF3_GUEST(sub_820D0070)  // Rules_AttackHitChance
SF3_GUEST(sub_820D3698)  // CharStatus_IsNation11To14
SF3_GUEST(sub_820E8790)  // the HUD's gauge number (unit, amount)
SF3_GUEST(sub_820E87C8)  // the HUD's SP number (unit, amount)
SF3_GUEST(sub_820E8800)  // the HUD's leader points number (unit, amount)
SF3_GUEST(sub_820EA088)  // opens the panel of the victory conditions (panel, text, value, value)
SF3_GUEST(sub_820EA108)  // runs it; nonzero when it is closed
SF3_GUEST(sub_820EA738)  // runs the "battle start" banner; nonzero when it is through
SF3_GUEST(sub_820EF030)  // shows an action's name (panel, action data)
SF3_GUEST(sub_820F2530)  // Terrain_TileToWorld
SF3_GUEST(sub_820F24E8)  // Terrain_TileAt
SF3_GUEST(sub_820F3390)  // applies an ability at the start of the battle (unit, ability, unit is active)
SF3_GUEST(sub_820F3B70)  // runs the attack of the target panel (panel, time step)
SF3_GUEST(sub_820F3DD8)  // starts it
SF3_GUEST(sub_820F3F98)  // shows a unit in the target panel
SF3_GUEST(sub_820F5D58)  // AgentMove_Update
SF3_GUEST(sub_820F6538)  // hides the map's cursor and the range
SF3_GUEST(sub_820F6688)  // turns units to a position (count, units, position)
SF3_GUEST(sub_820F66F0)  // turns a unit to the first of some units (unit, count, units)
SF3_GUEST(sub_820F6850)  // hides the range (range)
SF3_GUEST(sub_820F8500)  // shows a range and lists the units in it
SF3_GUEST(sub_820F8968)  // whether height does not matter to a unit (large, or condition 54)
SF3_GUEST(sub_820F8A10)  // MoveGrid_Cell8
SF3_GUEST(sub_820F8A58)  // MoveGrid_Cell4
SF3_GUEST(sub_820F8B20)  // MoveGrid_PathPrev
SF3_GUEST(sub_820F9BE0)  // MoveGrid_MarkEnemies
SF3_GUEST(sub_820F9F28)  // MoveGrid_SetupRange
SF3_GUEST(sub_820FA400)  // MoveGrid_SetupDistance
SF3_GUEST(sub_82101B30)  // BSCursor_Setup
SF3_GUEST(sub_82104D88)  // moves the camera to a moving state's unit
SF3_GUEST(sub_82105200)  // BSMove_Start
SF3_GUEST(sub_82109D70)  // sets up the state that uses an ability (state, parent, unit, ability)
SF3_GUEST(sub_82109E80)  // hands a plan to BSAIAct (state, unit, plan, first step, position)
SF3_GUEST(sub_82109FB8)  // the unit is idle or down: ends its turn
SF3_GUEST(sub_8210A320)  // AiMove_Set
SF3_GUEST(sub_8210A750)  // Vec_SameXZ
SF3_GUEST(sub_8210A7A8)  // BSAIMove_Setup
SF3_GUEST(sub_8210AA28)  // AiMove_SetActive
SF3_GUEST(sub_8210AF00)  // AiStep_Set
SF3_GUEST(sub_8210BEC0)  // AiTarget_CanSee
SF3_GUEST(sub_8210BF48)  // AiTargets_ListVisible
SF3_GUEST(sub_8210C0C0)  // AiPlan_DistanceSum
SF3_GUEST(sub_8210C5D0)  // AiPlan_Actions
SF3_GUEST(sub_821119E0)  // BSAIWarp_Setup
SF3_GUEST(sub_82111BD8)  // BSBoostPoints_Next
SF3_GUEST(sub_82112440)  // BoostPoint_IsActive
SF3_GUEST(sub_82112A20)  // AttackKind_GaugeCost
SF3_GUEST(sub_82112A70)  // AttackLine_FirstUnit
SF3_GUEST(sub_82112CA0)  // AttackRange_AddTile
SF3_GUEST(sub_82112D60)  // AttackArea_LineTile
SF3_GUEST(sub_82112E60)  // AttackRange_LineTile
SF3_GUEST(sub_82112F60)  // AttackArea_SameHeightTile
SF3_GUEST(sub_82113078)  // AttackRange_RangedTiles
SF3_GUEST(sub_821132F8)  // AttackRange_GridCrossStep
SF3_GUEST(sub_82113488)  // AttackArea_Pierce2
SF3_GUEST(sub_821135E0)  // AttackArea_Sweep3
SF3_GUEST(sub_821136C0)  // AttackArea_Line
SF3_GUEST(sub_821143D8)  // Battle_AddLeaderPoints
SF3_GUEST(sub_82114430)  // Battle_SetA40Bit29
SF3_GUEST(sub_82114450)  // Battle_SetA40Bit28
SF3_GUEST(sub_82114750)  // TurnOrder_Refresh
SF3_GUEST(sub_82114860)  // TurnOrder_NextRoundAt
SF3_GUEST(sub_82114B90)  // Skill_UnusableReasons
SF3_GUEST(sub_82115150)  // BattleAttack_BeginSkill
SF3_GUEST(sub_821156A8)  // BattleAttack_HealPercent
SF3_GUEST(sub_82115D10)  // BattleAttack_IsActorMode1
SF3_GUEST(sub_821161C8)  // Battle_TargetCandidates
SF3_GUEST(sub_82116838)  // TurnOrder_Init
SF3_GUEST(sub_8211CCC8)  // BattleUnit_IsAlly
SF3_GUEST(sub_8211CD68)  // puts a unit at a position (unit, position)
SF3_GUEST(sub_8211D340)  // ends the effects on the map's objects
SF3_GUEST(sub_8211D7E0)  // BattleUnit_ChangeGauge
SF3_GUEST(sub_8211D7F0)  // BattleUnit_ChangeSp
SF3_GUEST(sub_8211DAB0)  // BattleUnit_AbilityActive
SF3_GUEST(sub_8211E5D0)  // drops a unit's order
SF3_GUEST(sub_8211ECA0)  // BattleUnit_BuffBonus
SF3_GUEST(sub_8211EE08)  // BattleUnit_HasCondition
SF3_GUEST(sub_8211EE70)  // BattleUnit_MotionIs2Or3 (idle)
SF3_GUEST(sub_8211EF10)  // BattleUnit_ActionGroupB
SF3_GUEST(sub_8211F200)  // BattleUnit_IsLarge
SF3_GUEST(sub_8211F290)  // BattleUnit_AttacksPhysically
SF3_GUEST(sub_8211F328)  // BattleUnit_Abilities (their number)
SF3_GUEST(sub_8211F338)  // BattleUnit_AbilitySlots
SF3_GUEST(sub_8211F370)  // BattleUnit_ActiveCount
SF3_GUEST(sub_8211F380)  // BattleUnit_Actives
SF3_GUEST(sub_8211F460)  // BattleUnit_AttackRange
SF3_GUEST(sub_8211F470)  // BattleUnit_Ex2Range
SF3_GUEST(sub_8211F478)  // BattleUnit_RangeOf
SF3_GUEST(sub_8211FAC0)  // BattleUnit_IsUnmovableBoss
SF3_GUEST(sub_8211FC78)  // BattleUnit_ClearMoveBoosts
SF3_GUEST(sub_8211FD60)  // BattleUnit_Move
SF3_GUEST(sub_82120890)  // UnitArray_UpdateTiles
SF3_GUEST(sub_821208E8)  // UnitArray_ActiveAt
SF3_GUEST(sub_82120940)  // UnitArray_AllInAction
SF3_GUEST(sub_82120EE8)  // Motion_SetKind
SF3_GUEST(sub_82123970)  // SkillXml_Name
SF3_GUEST(sub_82123978)  // SkillXml_FirstChild
SF3_GUEST(sub_82123980)  // SkillXml_NextChild
SF3_GUEST(sub_821239A0)  // SkillXml_Children
SF3_GUEST(sub_82123A88)  // SkillXml_ReadInt
SF3_GUEST(sub_82123BA8)  // SkillXml_CountChildren
SF3_GUEST(sub_82123C90)  // SkillXml_ReadByte
SF3_GUEST(sub_82127BF8)  // starts showing a skill or item (player, action, unit, count, targets, range, ...)
SF3_GUEST(sub_82127E98)  // runs it (player, time step)
SF3_GUEST(sub_821286F0)  // the direction of a tile list's entry as a vector (out, entry)
SF3_GUEST(sub_82128B98)  // Unit_OnListedTile
SF3_GUEST(sub_821297F8)  // MapEvents_FindValue
SF3_GUEST(sub_8212B208)  // MapEvents_Run
SF3_GUEST(sub_8212F1C0)  // marks the tiles of the victory conditions on the map
SF3_GUEST(sub_8212FA50)  // turns the cursor to a direction (cursor, x, z, 1)
SF3_GUEST(sub_8212FFA8)  // tells the cursor it was moved
SF3_GUEST(sub_82174618)  // Tile_Distance
SF3_GUEST(sub_82175198)  // State_SetNext
SF3_GUEST(sub_82175450)  // the engine's malloc
SF3_GUEST(sub_821762E8)  // finds a loaded effect (id)
SF3_GUEST(sub_82176368)  // an effect object's position (out, object)
SF3_GUEST(sub_82176720)  // plays an effect at a position (effect, position, 0)
SF3_GUEST(sub_8217D238)  // Sf3Audio_PlayCue
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220A690)  // wcscmp
SF3_GUEST(sub_8220A910)  // memcpy
#undef SF3_GUEST

namespace sf3::combat {

using namespace sf3::traced;

namespace {

constexpr uint32_t kZeroF = 0x82000CDC;
constexpr uint32_t kOneF = 0x82000CEC;
constexpr uint32_t kHalfF = 0x82000E0C;
constexpr uint32_t kNoPosition = 0x820038FC;  // -999.0f in x, y and z

// The battle's objects.
constexpr uint32_t kBattleObjects = 0x825E1FC4;
constexpr uint32_t kTheBattle = 0xC, kTerrain = 0x10, kGrid = 0x24, kHudChances = 0x28, kMapObjects = 0x3C,
                   kTileLists = 0x44, kConditionTiles = 0x48, kMapEvents = 0x50, kUnits = 0x58, kRangeView = 0x60,
                   kTargetPanel = 0x6C, kBoostPoints = 0x78, kPanels = 0x84;
uint32_t Object(const u8* base, uint32_t which) { return Load32(base, Load32(base, kBattleObjects) + which); }

// The states, each a global pointer.
constexpr uint32_t kStateThink = 0x825E1FCC, kStateAct = 0x825E2058, kStateAbility = 0x825E205C, kStateMove = 0x825E2060,
                   kStateWarp = 0x825E2064, kStateStep = 0x825E2068, kStateTarget = 0x825E206C, kStateWait = 0x825E2070,
                   kStateConditions = 0x825E2078, kStateNextUnit = 0x825E2094, kStateTurnDone = 0x825E209C,
                   kStateSelect = 0x825E20C0, kStateCursor = 0x825E20C4;
constexpr uint32_t kMoveAgent = 0x825E2028, kActionPlayer = 0x825E2110, kMapCursor = 0x825E2118, kLoader = 0x825E1804,
                   kAudio = 0x825E2834;
constexpr uint32_t kParent = 4, kPhase = 0x10, kTimer = 0x18;
constexpr uint32_t kCamera = 0x14;  // of the global manager

// The battle.
constexpr uint32_t kActor = 0x8E4, kFlags = 0xA40;
constexpr uint32_t kFlagActed = 0x40000000;
constexpr uint32_t kFlagWaitAtEnd = 0x04000000;  // of the battle's first word: hold a moment after an attack

// A unit.
constexpr uint32_t kUnitPosition = 0x10, kUnitOut = 0x30, kUnitOnMap = 0x40, kUnitSide = 0x44, kUnitRow = 0x4C,
                   kUnitColumn = 0x4D, kUnitMotion = 0x70, kUnitAction = 0x78, kUnitGauge = 0x190, kUnitSp = 0x194,
                   kUnitOrderDelay = 0x198, kUnitAilment = 0x2A4, kUnitOrder = 0x2E0, kUnitSize = 0x310;
constexpr uint32_t kOutOrDown = 0x90000000;  // of kUnitOut

int32_t Sub(int32_t a, int32_t b) { return int32_t(uint32_t(a) - uint32_t(b)); }
int32_t Add(int32_t a, int32_t b) { return int32_t(uint32_t(a) + uint32_t(b)); }

void SetNext(PPCContext& ctx, u8* base, uint32_t from, uint32_t state) { Call(sub_82175198, ctx, base, from, state); }

void AddTime(u8* base, uint32_t timer, float dt) { StoreF32(base, timer, LoadF32(base, timer) + dt); }
void ClearTimer(u8* base, uint32_t timer) { StoreF32(base, timer, LoadF32(base, kZeroF)); }

struct Tile {
  int32_t row, column;
};
Tile LoadTile(const u8* base, uint32_t a) { return {LoadS8(base, a), LoadS8(base, a + 1)}; }
uint32_t UnitAt(PPCContext& ctx, u8* base, uint32_t units, Tile t) {
  return Call(sub_821208E8, ctx, base, units, t.row, t.column);
}
uint32_t TileAt(PPCContext& ctx, u8* base, uint32_t terrain, Tile t) {
  return Call(sub_820F24E8, ctx, base, terrain, t.row, t.column);
}
void TileToWorld(PPCContext& ctx, u8* base, uint32_t terrain, Tile t, uint32_t out) {
  Call(sub_820F2530, ctx, base, terrain, t.row, t.column, out);
}

// A terrain tile.
bool CanStand(const u8* base, uint32_t tile) { return (Load8(base, tile) & 0x80) != 0; }
int32_t Height(const u8* base, uint32_t tile) { return LoadS8(base, tile + 1); }

}  // namespace

// ------------------------------------------------------------------------------------------------
// The tiles an attack reaches, and those it hits
// ------------------------------------------------------------------------------------------------

namespace {

// The search.
constexpr uint32_t kSearchFrom = 8, kSearchHeight = 0xA, kSearchShape = 0xC, kSearchReach = 0xD, kSearchNear = 0xE,
                   kSearchWidth = 0xE, kSearchHeights = 0xF, kSearchTarget = 0x12, kSearchDirection = 0x14,
                   kSearchCount = 0x18, kSearchRoom = 0x1C, kSearchTiles = 0x20, kSearchLastHeight = 0x2C,
                   kSearchFirstHeight = 0x30, kSearchHighest = 0x34;
enum Heights { kSameHeight = 0, kOneApart = 1, kInSight = 2, kAnyHeight = 3 };

Tile Direction(uint32_t direction) {
  switch (direction) {
    case 0: return {-1, 0};
    case 1: return {1, 0};
    case 2: return {0, -1};
    default: return {0, 1};
  }
}
Tile Opposite(Tile step) { return {-step.row, -step.column}; }

int32_t FromHeight(const u8* base, uint32_t search) { return LoadS16(base, search + kSearchHeight); }
bool WithinOne(int32_t height, int32_t from) { return height < from + 2 && height > from - 2; }

// Adds a tile to the ones found (the caller has seen that there is room).
void Append(u8* base, uint32_t search, Tile t) {
  const auto slot = [&] { return Load32(base, search + kSearchTiles) + Load32(base, search + kSearchCount) * 2; };
  Store8(base, slot(), uint8_t(t.row));
  Store8(base, slot() + 1, uint8_t(t.column));
  Store32(base, search + kSearchCount, Load32(base, search + kSearchCount) + 1);
}

// Adds a line's tile if a unit can stand there and its height is right. Returns the terrain tile, 0 when the line
// ends: off the map, or no more room.
uint32_t AddLineTile(PPCContext& ctx, u8* base, uint32_t search, Tile t) {
  const uint32_t tile = TileAt(ctx, base, Load32(base, search), t);
  if (tile == 0 || !CanStand(base, tile)) return tile;
  if (LoadS32(base, search + kSearchCount) >= LoadS32(base, search + kSearchRoom)) return 0;
  const uint32_t heights = Load8(base, search + kSearchHeights);
  const int32_t height = Height(base, tile), from = FromHeight(base, search);
  if (heights == kSameHeight ? height == from : heights != kOneApart || WithinOne(height, from)) Append(base, search, t);
  return tile;
}

// Goes along a line (reach tiles, not the one it starts from) and the lines beside it, each until add returns 0.
void WalkLines(PPCContext& ctx, u8* base, trace::Fn add, uint32_t search, Tile from, Tile step, int32_t reach, int32_t beside) {
  const Tile side{step.column != 0, step.row != 0};
  for (int32_t line = -beside; line <= beside; ++line) {
    for (int32_t n = 1; n != reach + 1; ++n) {
      const int32_t row = from.row + side.row * line + step.row * n;
      const int32_t column = from.column + side.column * line + step.column * n;
      if (Call(add, ctx, base, search, row, column) == 0) break;
    }
  }
}

// Sets up a search from a tile and its height (4 bytes): terrain and grid, shape, room for the tiles.
void StartRange(PPCContext& ctx, u8* base, uint32_t search, uint32_t from, uint32_t shape, uint32_t count, uint32_t tiles) {
  Store32(base, search + 4, Object(base, kGrid));
  Store32(base, search, Object(base, kTerrain));
  Store16(base, search + kSearchFrom, Load16(base, from));
  Store16(base, search + kSearchHeight, Load16(base, from + 2));
  Call(sub_8220A910, ctx, base, search + kSearchShape, shape, 6);
  Store32(base, search + kSearchCount, 0);
  Store32(base, search + kSearchRoom, Load32(base, count));
  Store32(base, search + kSearchTiles, tiles);
}

bool IsWanted(PPCContext& ctx, u8* base, uint32_t unit, uint32_t other, bool allies) {
  return (Call(sub_8211CCC8, ctx, base, unit, other) != 0) == allies;
}

}  // namespace

// (unit, allies, tile, shape, direction): the first ally or enemy of the unit on the lines from the tile: the middle
// one first, then those beside it.
void Native_AttackLine_FirstUnit(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, tile = ctx.r5.u32, shape = ctx.r6.u32, direction = ctx.r7.u32;
  const bool allies = ctx.r4.u32 != 0;
  Frame f(ctx, base, 0xE0);
  const uint32_t units = Object(base, kUnits);
  if (direction > 3) return Ret(ctx, 0);
  const Tile step = Direction(direction), side{step.column, -step.row};
  const int32_t lines = LoadS8(base, shape + 2) / 2 + 1;
  for (int32_t line = 0; line < lines; ++line) {
    for (int32_t sign = 1; sign >= -1; sign -= 2) {
      if (line == 0 && sign < 0) continue;
      Tile at = LoadTile(base, tile);
      at.row += side.row * line * sign;
      at.column += side.column * line * sign;
      for (int32_t n = 0; n < LoadS8(base, shape + 1); ++n) {
        at.row += step.row;
        at.column += step.column;
        const uint32_t found = UnitAt(ctx, base, units, at);
        if (found != 0 && IsWanted(ctx, base, unit, found, allies)) return Ret(ctx, found);
      }
    }
  }
  Ret(ctx, 0);
}

// (unit, allies, tile, shape, target tile, direction): the ally or enemy an attack of this shape is aimed at, or 0.
void Native_AttackShape_UnitAt(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, allies = ctx.r4.u32, tile = ctx.r5.u32, shape = ctx.r6.u32, target = ctx.r7.u32,
                 direction = ctx.r8.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t units = Object(base, kUnits);
  const int32_t kind = LoadS8(base, shape);
  uint32_t found = 0;
  if (kind >= 1 && kind <= 4) found = UnitAt(ctx, base, units, LoadTile(base, target));
  if (kind == 5) found = Call(sub_82112A70, ctx, base, unit, allies, tile, shape, direction);
  if (found != 0 && !IsWanted(ctx, base, unit, found, allies != 0)) found = 0;
  Ret(ctx, found);
}

// (search, row, column): a tile hit by a line; 0 when it ends there: the attack at one height stops at a higher tile.
void Native_AttackArea_LineTile(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32;
  const Tile t{ctx.r4.s32, ctx.r5.s32};
  Frame f(ctx, base, 0x70);
  const uint32_t tile = AddLineTile(ctx, base, search, t);
  if (tile == 0) return Ret(ctx, 0);
  Ret(ctx, Height(base, tile) <= FromHeight(base, search) || Load8(base, search + kSearchHeights) != kSameHeight);
}

// (search, row, column): the same from the target's side: a tile to attack from; it stops at a lower tile.
void Native_AttackRange_LineTile(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32;
  const Tile t{ctx.r4.s32, ctx.r5.s32};
  Frame f(ctx, base, 0x70);
  const uint32_t tile = AddLineTile(ctx, base, search, t);
  if (tile == 0) return Ret(ctx, 0);
  Ret(ctx, Height(base, tile) >= FromHeight(base, search) || Load8(base, search + kSearchHeights) != kSameHeight);
}

// (search, row, column): adds the tile if it is at the attacker's height; 0 when the attack stops there (higher, off
// the map, or no more room).
void Native_AttackArea_SameHeightTile(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32;
  const Tile t{ctx.r4.s32, ctx.r5.s32};
  Frame f(ctx, base, 0x70);
  const uint32_t tile = TileAt(ctx, base, Load32(base, search), t);
  if (tile == 0) return Ret(ctx, 0);
  if (CanStand(base, tile) && Height(base, tile) == FromHeight(base, search)) {
    Append(base, search, t);
    if (LoadS32(base, search + kSearchCount) >= LoadS32(base, search + kSearchRoom)) return Ret(ctx, 0);
  }
  Ret(ctx, Height(base, tile) <= FromHeight(base, search));
}

// (search, count, tiles, stop): adds these tiles, with stop only up to the first the attack does not get past.
void Native_AttackArea_AddTiles(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32, tiles = ctx.r5.u32;
  const int32_t count = ctx.r4.s32;
  const bool stop = ctx.r6.u32 != 0;
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i != count; ++i) {
    const Tile t = LoadTile(base, tiles + uint32_t(i) * 2);
    if (Call(sub_82112F60, ctx, base, search, t.row, t.column) == 0 && stop) return;
  }
}

namespace {

// Notes a tile's height for the ones behind it. Whether the tile itself is in sight is known before.
void PassHeight(u8* base, uint32_t search, uint32_t tile) {
  const int32_t highest = LoadS32(base, search + kSearchHighest);
  Store32(base, search + kSearchLastHeight, uint32_t(Height(base, tile)));
  if (highest < Height(base, tile)) Store32(base, search + kSearchHighest, uint32_t(Height(base, tile)));
}

}  // namespace

// (search, row, column, far enough, first): one tile of a cross arm from the attacker; nonzero when the arm stops.
void Native_AttackRange_CrossStep(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32;
  const Tile t{ctx.r4.s32, ctx.r5.s32};
  const bool far_enough = ctx.r6.u32 != 0, first = ctx.r7.u32 != 0;
  Frame f(ctx, base, 0x80);
  const uint32_t tile = TileAt(ctx, base, Load32(base, search), t);
  if (tile == 0) return Ret(ctx, 0);
  const int32_t height = Height(base, tile), from = FromHeight(base, search);
  bool reached = false;
  switch (Load8(base, search + kSearchHeights)) {
    case kSameHeight:
      if (height > from) return Ret(ctx, 1);
      reached = height == from;
      break;
    case kOneApart: reached = WithinOne(height, from); break;
    case kInSight: {
      if (first && height > from + 1) return Ret(ctx, 1);
      const int32_t highest = LoadS32(base, search + kSearchHighest);
      // Up: nothing higher on the way. Down: not right below an edge, and nothing above the attacker on the way.
      reached = height > from ? height >= highest
                              : LoadS32(base, search + kSearchLastHeight) < height + 2 && highest <= from;
      PassHeight(base, search, tile);
      break;
    }
    case kAnyHeight: reached = true; break;
    default: break;
  }
  if (reached && far_enough && CanStand(base, tile)) Call(sub_82112CA0, ctx, base, search, t.row, t.column);
  Ret(ctx, 0);
}

// (search, row, column, far enough): the same from the target's side, for tiles the attacker can move to: heights
// are seen from the tile to the target, and cells marked as no place to attack from are left out.
void Native_AttackRange_GridCrossStep(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32;
  const Tile t{ctx.r4.s32, ctx.r5.s32};
  const bool far_enough = ctx.r6.u32 != 0;
  Frame f(ctx, base, 0x80);
  const uint32_t tile = TileAt(ctx, base, Load32(base, search), t);
  const uint32_t cell = Call(sub_820F8A10, ctx, base, Load32(base, search + 4), t.row, t.column);
  if (tile == 0 || cell == 0) return Ret(ctx, 0);
  const int32_t height = Height(base, tile), from = FromHeight(base, search);
  bool reached = false;
  switch (Load8(base, search + kSearchHeights)) {
    case kSameHeight:
      if (height < LoadS32(base, search + kSearchLastHeight)) return Ret(ctx, 1);
      Store32(base, search + kSearchLastHeight, uint32_t(height));
      reached = height == from;
      break;
    case kOneApart: reached = WithinOne(height, from); break;
    case kInSight: {
      if (LoadS32(base, search + kSearchLastHeight) > height + 1) return Ret(ctx, 1);
      const int32_t highest = LoadS32(base, search + kSearchHighest);
      reached = from > height ? from >= highest
                              : LoadS32(base, search + kSearchFirstHeight) < height + 2 && highest <= from;
      PassHeight(base, search, tile);
      break;
    }
    case kAnyHeight: reached = true; break;
    default: break;
  }
  if (reached && (Load8(base, cell + 3) & 0x20) == 0 && far_enough && CanStand(base, tile))
    Call(sub_82112CA0, ctx, base, search, t.row, t.column);
  Ret(ctx, 0);
}

// (search): the target, one or two tiles away in a straight line, and the tile before or behind it.
void Native_AttackArea_Pierce2(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32;
  const Tile from = LoadTile(base, search + kSearchFrom), target = LoadTile(base, search + kSearchTarget);
  Frame f(ctx, base, 0x80);
  const int32_t rows = target.row - from.row, columns = target.column - from.column;
  if (rows != 0 && columns != 0) return;
  const int32_t away = rows + columns;
  if (away == 0 || away < -2 || away > 2) return;
  const int32_t sign = away < 0 ? -1 : 1;
  for (int32_t n = 1; n <= 2; ++n) {
    const int32_t row = int8_t(from.row + (rows != 0 ? sign * n : 0));
    const int32_t column = int8_t(from.column + (columns != 0 ? sign * n : 0));
    if (Call(sub_82112F60, ctx, base, search, row, column) == 0) return;
  }
}

// (search): the lines ahead of the attacker in the search's direction; direction 4 is its own tile.
void Native_AttackArea_Line(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32, direction = Load32(base, search + kSearchDirection);
  Frame f(ctx, base, 0x90);
  if (direction < 4) {
    WalkLines(ctx, base, sub_82112D60, search, LoadTile(base, search + kSearchFrom), Direction(direction),
              LoadS8(base, search + kSearchReach), LoadS8(base, search + kSearchWidth) / 2);
  } else if (direction == 4) {
    const uint32_t tiles = Load32(base, search + kSearchTiles);
    Store8(base, tiles, Load8(base, search + kSearchFrom));
    Store8(base, tiles + 1, Load8(base, search + kSearchFrom + 1));
    Store32(base, search + kSearchCount, 1);
  }
}

// (search, target's tile and height, shape, direction, in/out count, tiles): the tiles from which an attack in that
// direction, a line, hits the target.
void Native_AttackRange_LineTiles(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32, from = ctx.r4.u32, shape = ctx.r5.u32, direction = ctx.r6.u32, count = ctx.r7.u32,
                 tiles = ctx.r8.u32;
  Frame f(ctx, base, 0x90);
  StartRange(ctx, base, search, from, shape, count, tiles);
  const int32_t reach = LoadS8(base, search + kSearchReach);
  if (reach > 0 && direction < 4) {
    WalkLines(ctx, base, sub_82112E60, search, LoadTile(base, search + kSearchFrom), Opposite(Direction(direction)), reach,
              LoadS8(base, search + kSearchWidth) / 2);
  }
  Store32(base, count, Load32(base, search + kSearchCount));
}

// (search, target's tile and height, shape, direction, in/out count, tiles): the tiles of the movement grid from
// which an attack in that direction reaches the target.
void Native_AttackRange_DirectionTiles(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32, from = ctx.r4.u32, shape = ctx.r5.u32, direction = ctx.r6.u32, count = ctx.r7.u32,
                 tiles = ctx.r8.u32;
  Frame f(ctx, base, 0x90);
  StartRange(ctx, base, search, from, shape, count, tiles);
  const int32_t reach = LoadS8(base, search + kSearchReach);
  if (reach > 0) {
    Store32(base, search + kSearchHighest, uint32_t(-100));
    Store32(base, search + kSearchLastHeight, uint32_t(FromHeight(base, search)));
  }
  if (reach > 0 && direction < 4) {
    const Tile target = LoadTile(base, search + kSearchFrom), step = Opposite(Direction(direction));
    const int32_t near = LoadS8(base, search + kSearchNear);
    const auto at = [&](int32_t n) { return Tile{target.row + step.row * n, target.column + step.column * n}; };
    const uint32_t first = TileAt(ctx, base, Load32(base, search), at(1));
    if (first != 0) {
      Store32(base, search + kSearchFirstHeight, uint32_t(Height(base, first)));
      for (int32_t n = 1; n <= reach; ++n) {
        if (Call(sub_821132F8, ctx, base, search, at(n).row, at(n).column, n > near) != 0) break;
      }
    }
  }
  Store32(base, count, Load32(base, search + kSearchCount));
}

// (search, attacker's tile, shape, target tile, direction, in/out count, tiles): the tiles an attack hits. Shapes:
// 1 the target's, 2 two in a row, 3 the target's and those beside it, 4 all around the target, 5 a line.
void Native_AttackArea_Tiles(PPCContext& ctx, u8* base) {
  const uint32_t search = ctx.r3.u32, from = ctx.r4.u32, shape = ctx.r5.u32, target = ctx.r6.u32, direction = ctx.r7.u32,
                 count = ctx.r8.u32, tiles = ctx.r9.u32;
  Frame f(ctx, base, 0x90);
  Store32(base, search, Object(base, kTerrain));
  const uint32_t terrain = Load32(base, search);
  Store8(base, search + kSearchFrom, Load8(base, from));
  Store8(base, search + kSearchFrom + 1, Load8(base, from + 1));
  const Tile t = LoadTile(base, from);
  Store16(base, search + kSearchHeight, uint16_t(LoadS8(base, terrain + uint32_t(t.row * 40 + t.column) * 2 + 0x25)));
  Call(sub_8220A910, ctx, base, search + kSearchShape, shape, 6);
  Store8(base, search + kSearchTarget, Load8(base, target));
  const uint8_t target_column = Load8(base, target + 1);
  Store32(base, search + kSearchCount, 0);
  Store8(base, search + kSearchTarget + 1, target_column);
  Store32(base, search + kSearchDirection, direction);
  Store32(base, search + kSearchRoom, Load32(base, count));
  Store32(base, search + kSearchTiles, tiles);

  const auto one_tile = [&](uint32_t tile) {
    Store32(base, search + kSearchCount, 1);
    Store8(base, tiles, Load8(base, tile));
    Store8(base, tiles + 1, Load8(base, tile + 1));
  };
  // Aimed at the attacker itself these hit only its tile.
  const auto unless_own_tile = [&](trace::Fn area) {
    if (Load16(base, search + kSearchTarget) != Load16(base, search + kSearchFrom))
      Call(area, ctx, base, search);
    else if (LoadS32(base, search + kSearchRoom) > 0)
      one_tile(search + kSearchFrom);
  };
  switch (LoadS8(base, shape)) {
    case 1: one_tile(search + kSearchTarget); break;
    case 2: unless_own_tile(sub_82113488); break;
    case 3: unless_own_tile(sub_821135E0); break;
    case 4:
      Call(sub_82113078, ctx, base, search, Load16(base, search + kSearchTarget), LoadS8(base, search + kSearchNear));
      break;
    case 5: Call(sub_821136C0, ctx, base, search); break;
    default: break;
  }
  Store32(base, count, Load32(base, search + kSearchCount));
}

// ------------------------------------------------------------------------------------------------
// Boost points
// ------------------------------------------------------------------------------------------------

namespace {

constexpr uint32_t kPointsOn = 4, kPointsHidden = 8;
constexpr uint32_t kRecordCount = 8, kRecords = 0xC, kPointSize = 0xC;
constexpr uint32_t kPointId = 2, kPointInUse = 3, kPointType = 4, kPointEffect = 8;
enum PointType { kPointHp, kPointSideHp, kPointSp, kPointSideSp, kPointGauge, kPointLeader };
constexpr int32_t kMostPoints = 16;
constexpr uint32_t kPointEffects = 0x8200395C;  // the effect's id for each type
constexpr uint32_t kEffectVisible = 0x164;      // of an effect object; +148 it repeats, +168 its state (1: running)

// The base with the records, at the offset the table's first word points to.
uint32_t PointBase(const u8* base, uint32_t table) { return table + Load32(base, Load32(base, table) + 4); }
int32_t PointCount(const u8* base, uint32_t table) { return LoadS32(base, PointBase(base, table) + kRecordCount); }
uint32_t PointAt(PPCContext& ctx, u8* base, uint32_t table, int32_t index) {
  return Call(sub_820CB220, ctx, base, PointBase(base, table) + 4, index);
}
struct Range {
  uint32_t begin, end;
};
Range Points(const u8* base, uint32_t table) {
  const uint32_t records = PointBase(base, table), begin = Load32(base, records + kRecords);
  return {begin, begin + Load32(base, records + kRecordCount) * kPointSize};
}
int32_t PointEffectId(const u8* base, uint32_t point) {
  return LoadS32(base, kPointEffects + Load32(base, point + kPointType) * 4);
}

}  // namespace

// (point): it is in use, and boost points are on.
void Native_BoostPoint_IsActive(PPCContext& ctx, u8* base) {
  Ret(ctx, Load8(base, ctx.r3.u32 + kPointInUse) != 0 && Load32(base, Object(base, kBoostPoints) + kPointsOn) != 0);
}

// (table, row, column): the point on this tile, or 0.
void Native_BoostPoint_At(PPCContext& ctx, u8* base) {
  const int32_t row = ctx.r4.s32, column = ctx.r5.s32;
  const Range points = Points(base, ctx.r3.u32);
  for (uint32_t point = points.begin; point != points.end; point += kPointSize) {
    if (LoadS8(base, point) == row && LoadS8(base, point + 1) == column) return Ret(ctx, point);
  }
  Ret(ctx, 0);
}

// (table, xml): reads the <BoostPoint> elements (some maps spell it <BoosPoint>); 0 without a document or memory
// to ask for. The first record stays empty, with no id.
void Native_BoostPoints_Load(PPCContext& ctx, u8* base) {
  constexpr uint32_t kElement = 0x820039A0, kMisspelt = 0x8200398C;  // L"BoostPoint", L"BoosPoint"
  constexpr uint32_t kId = 0x82000F18, kType = 0x82000F98, kColumn = 0x82003974, kRow = 0x82003984;
  const uint32_t table = ctx.r3.u32, xml = ctx.r4.u32;
  Frame f(ctx, base, 0xC0);
  const uint32_t root = Call(sub_82123970, ctx, base, xml);
  if (root == 0) return Ret(ctx, 0);
  uint32_t count = Call(sub_82123BA8, ctx, base, root, kElement);
  count += Call(sub_82123BA8, ctx, base, root, kMisspelt) + 1;
  const int32_t size = int32_t(count * kPointSize);
  if (size <= 0) return Ret(ctx, 0);
  const uint32_t records = Call(sub_82175450, ctx, base, size);
  Store32(base, PointBase(base, table) + kRecords, records);
  Store32(base, PointBase(base, table) + kRecordCount, count);
  Store8(base, records + kPointId, 0xFF);

  uint32_t point = records + kPointSize;
  const uint32_t children = Call(sub_821239A0, ctx, base, root);
  for (uint32_t node = Call(sub_82123978, ctx, base, children); node != 0; node = Call(sub_82123980, ctx, base, children)) {
    const uint32_t name = Call(sub_82123970, ctx, base, node);
    if (Call(sub_8220A690, ctx, base, name, kElement) != 0 && Call(sub_8220A690, ctx, base, name, kMisspelt) != 0) continue;
    Call(sub_82123C90, ctx, base, node, kId, point + kPointId);
    Store32(base, f.At(0x50), 0);
    Call(sub_82123A88, ctx, base, node, kType, f.At(0x50));
    const uint32_t type = Load32(base, f.At(0x50)) - 1;  // 1 to 6 in the file
    Store32(base, point + kPointType, type < 6 ? type : 0);
    Call(sub_82123C90, ctx, base, node, kColumn, point);  // the file's columns are the game's rows
    Call(sub_82123C90, ctx, base, node, kRow, point + 1);
    point += kPointSize;
  }
  if (PointCount(base, table) > kMostPoints) Store32(base, PointBase(base, table) + kRecordCount, kMostPoints);
  Ret(ctx, 1);
}

// (table): asks for the effects of the points' types and for three more they use.
void Native_BoostPoints_Preload(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t loader = Load32(base, kLoader);
  const Range points = Points(base, table);
  for (uint32_t point = points.begin; point != points.end; point += kPointSize) {
    if (Load8(base, point + kPointId) == 0xFF) continue;
    const int32_t effect = PointEffectId(base, point);
    if (effect > 0) Call(sub_820CD160, ctx, base, loader, effect, 0);
  }
  for (const uint32_t effect : {0x58480u, 0x58548u, 0x584E4u}) Call(sub_820CD160, ctx, base, loader, effect, 0);
}

// (table): gives each point its effect, still hidden, at its tile.
void Native_BoostPoints_CreateEffects(PPCContext& ctx, u8* base) {
  constexpr uint32_t kSetPosition = 8;  // the virtual function of the effect's scene object (+8)
  const uint32_t table = ctx.r3.u32;
  Frame f(ctx, base, 0xA0);
  const uint32_t terrain = Object(base, kTerrain);
  const Range points = Points(base, table);
  for (uint32_t point = points.begin; point != points.end; point += kPointSize) {
    if (Load8(base, point + kPointId) == 0xFF) continue;
    const int32_t id = PointEffectId(base, point);
    if (id <= 0) continue;
    const uint32_t effect = Call(sub_821762E8, ctx, base, id);
    Store32(base, point + kPointEffect, effect);
    if (effect == 0) continue;
    Store8(base, point + kPointInUse, point != points.begin);
    Store32(base, effect + kEffectVisible, 0);
    const uint32_t object = Load32(base, Load32(base, point + kPointEffect) + 8);
    TileToWorld(ctx, base, terrain, LoadTile(base, point), f.At(0x50));
    CallVirtual(object, kSetPosition, ctx, base, f.At(0x50), 0);
  }
}

// (table, visible): shows or hides the points' effects.
void Native_BoostPoints_SetEffectsFlag(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, visible = ctx.r4.u32;
  Frame f(ctx, base, 0x70);
  const bool on = Load32(base, table + kPointsOn) != 0;
  Store32(base, table + kPointsHidden, visible == 0);
  if (!on) return;
  for (int32_t i = 0; i < PointCount(base, table); ++i) {
    const uint32_t point = PointAt(ctx, base, table, i);
    if (point == 0) continue;
    const uint32_t effect = Load32(base, point + kPointEffect);
    if (effect != 0) Store32(base, effect + kEffectVisible, visible);
  }
}

// (table): starts the effect of a point that came into use and stops that of one that went out of it, each with a
// flash at its place.
void Native_BoostPoints_UpdateEffects(PPCContext& ctx, u8* base) {
  constexpr uint32_t kPlay = 0xA, kStop = 0xC;  // virtual functions of an effect
  constexpr uint32_t kAppears = 0x94188, kVanishes = 0x941EC;
  const uint32_t table = ctx.r3.u32;
  Frame f(ctx, base, 0xC0);
  Call(sub_820C0038, ctx, base);
  const auto flash = [&](uint32_t effect, uint32_t id, uint32_t local, uint32_t position) {
    Copy16(base, position, Call(sub_82176368, ctx, base, local, Load32(base, effect + 8)));
    Call(sub_82176720, ctx, base, Call(sub_821762E8, ctx, base, id), position, 0);
  };
  for (int32_t i = 0; i < PointCount(base, table); ++i) {
    const uint32_t point = PointAt(ctx, base, table, i);
    if (point == 0) continue;
    const uint32_t effect = Load32(base, point + kPointEffect);
    if (effect == 0) continue;
    const bool active = Load32(base, table + kPointsOn) != 0 && Load8(base, point + kPointInUse) != 0;
    const bool running = Load32(base, effect + 0x168) == 1;
    if (active && !running) {
      Store32(base, effect + 0x148, 1);
      Store32(base, effect + kEffectVisible, 1);
      CallVirtual(effect, kPlay, ctx, base, 1, 0);
      flash(effect, kAppears, f.At(0x70), f.At(0x50));
    } else if (!active && running) {
      Store32(base, effect + kEffectVisible, 0);
      CallVirtual(effect, kStop, ctx, base);
      flash(effect, kVanishes, f.At(0x80), f.At(0x60));
    }
  }
}

// ------------------------------------------------------------------------------------------------
// What the AI weighs up
// ------------------------------------------------------------------------------------------------

namespace {

// Arguments past the eighth word are above the caller's frame.
uint32_t StackArg(const u8* base, uint32_t caller_sp, uint32_t n) { return Load32(base, caller_sp + 0x54 + (n - 9) * 8); }

// The entries of a target list.
constexpr uint32_t kEntrySize = 0x28, kEntryAbility = 4, kEntryScore = 0x14, kEntryTieBreak = 0x18;
constexpr uint32_t kAbilityId = 1, kAbilityKind = 4, kAbilityCost = 8, kAbilityFlags = 0x14;

// What an ability costs is what it is worth.
void ScoreByCost(u8* base, uint32_t entry, uint32_t ability, bool wanted) {
  if (wanted) StoreF32(base, entry + kEntryScore, float(LoadS16(base, ability + kAbilityCost)));
  if (LoadF32(base, entry + kEntryScore) > LoadF32(base, kZeroF))
    Store32(base, entry + kEntryTieBreak, uint32_t(LoadS16(base, ability + kAbilityCost)));
}

}  // namespace

// (area (column, row, column, row), count, units): writes into each cell in reach how far it is from these units
// (+6, 0 to 255): the distance to each, less and less for what is past its reach and past twice its move, and the
// difference in height.
void Native_AiGrid_ThreatScores(PPCContext& ctx, u8* base) {
  const uint32_t area = ctx.r3.u32, units = ctx.r5.u32;
  const int32_t count = ctx.r4.s32;
  Frame f(ctx, base, 0x1B0);
  const uint32_t near = f.At(0xC0), far = f.At(0x50);  // by unit: what it reaches this turn, and next turn
  const uint32_t terrain = Object(base, kTerrain), grid = Object(base, kGrid);
  Call(sub_82209D60, ctx, base, near, 0, 0x68);
  Call(sub_82209D60, ctx, base, far, 0, 0x68);
  for (uint32_t i = 0; int32_t(i) < count; ++i) {
    const uint32_t unit = Load32(base, units + i * 4);
    const int32_t range = LoadS8(base, Call(sub_8211F460, ctx, base, unit) + 1);
    const int32_t reach = Add(int32_t(Call(sub_8211FD60, ctx, base, unit)), range);
    Store32(base, near + i * 4, uint32_t(reach));
    Store32(base, far + i * 4, Call(sub_8211FD60, ctx, base, unit) + uint32_t(reach));
  }

  const auto score = [&](Tile at, uint32_t tile) {
    int32_t total = 0;
    for (uint32_t i = 0; int32_t(i) < count; ++i) {
      const uint32_t unit = Load32(base, units + i * 4);
      if (Call(sub_8211FAC0, ctx, base, unit) == 0) {
        const Tile its = LoadTile(base, unit + kUnitRow);
        int32_t distance = int32_t(Call(sub_82174618, ctx, base, its.row, its.column, at.row, at.column));
        const int32_t far_i = LoadS32(base, far + i * 4), near_i = LoadS32(base, near + i * 4);
        if (distance > far_i)
          distance = Add(Sub(distance, far_i) / 3, far_i);
        else if (distance > near_i)
          distance = Add(Sub(distance, near_i) / 2, near_i);
        total = Add(total, distance);
      }
      if (Call(sub_820F8968, ctx, base, unit) != 0) continue;
      const uint32_t its_tile = TileAt(ctx, base, terrain, LoadTile(base, unit + kUnitRow));
      if (its_tile == 0) continue;
      const int32_t up = Height(base, its_tile) - Height(base, tile);
      total = Add(total, up < 0 ? -up : up);
    }
    return total < 0 ? 0 : total > 0xFF ? 0xFF : total;
  };
  for (int32_t row = LoadS8(base, area + 1); row <= LoadS8(base, area + 3); ++row) {
    for (int32_t column = LoadS8(base, area); column <= LoadS8(base, area + 2); ++column) {
      const uint32_t tile = TileAt(ctx, base, terrain, {row, column});
      const uint32_t cell = Call(sub_820F8A10, ctx, base, grid, row, column);
      if (tile == 0 || cell == 0 || (Load8(base, cell + 3) & 0x80) == 0) continue;
      Store8(base, cell + 6, uint8_t(score({row, column}, tile)));
    }
  }
}

// (unit, in/out count, entries): adds the abilities the unit could switch on for itself: not on yet, and for those
// that raise an attribute only while it is not raised.
void Native_AiTargets_AddBuffActives(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, count = ctx.r4.u32, entries = ctx.r5.u32;
  Frame f(ctx, base, 0xA0);
  if (Load32(base, unit + kUnitAilment) == 2) return;
  const uint32_t battle = Object(base, kTheBattle);
  uint32_t slot = Call(sub_8211F380, ctx, base, unit);
  const uint32_t end = slot + Call(sub_8211F370, ctx, base, unit) * 4;
  // Which attribute (BattleUnit_BuffBonus) an ability raises, or -1.
  const auto raises = [](int32_t id) {
    switch (id) {
      case 0x1D: return 0;
      case 0x1E: return 1;
      case 0x1F: return 4;
      case 0x20: return 2;
      case 0x21: return 3;
      default: return -1;
    }
  };
  for (; slot != end; slot += 4) {
    const uint32_t ability = Load32(base, slot);
    if (ability == 0 || (Load32(base, ability + kAbilityFlags) & 0x80000000) == 0) continue;
    const bool usable = Call(sub_82114B90, ctx, base, battle, unit, ability) == 0;
    if (Call(sub_8211EE08, ctx, base, unit, LoadS8(base, ability + kAbilityId)) != 0) continue;
    if (Call(sub_8211DAB0, ctx, base, unit, ability) == 0 || !usable) continue;
    const int32_t attribute = raises(LoadS8(base, ability + kAbilityId));
    if (attribute >= 0 && int32_t(Call(sub_8211ECA0, ctx, base, unit, attribute)) > 0) continue;
    Store32(base, entries + Load32(base, count) * kEntrySize + kEntryAbility, Load32(base, slot));
    Store32(base, count, Load32(base, count) + 1);
  }
}

// (unit, count, entries, target, kind of attack, -, 1 for a magic attack, SP to keep, may use gauge, 10: already
// boosted): scores the abilities that help an attack on this target.
void Native_AiTargets_ScoreActives(PPCContext& ctx, u8* base) {
  constexpr uint32_t kResisted = 0x82003900;  // 0.33f: a share of the damage hardly worth attacking for
  constexpr uint32_t kPhysicalShare = 0x28C, kMagicShare = 0x290;
  const uint32_t unit = ctx.r3.u32, entries = ctx.r5.u32, target = ctx.r6.u32, magic = ctx.r9.u32, sp = ctx.r1.u32;
  const int32_t count = ctx.r4.s32, keep = ctx.r10.s32;
  int32_t attack = ctx.r7.s32;
  Frame f(ctx, base, 0xD0);
  const uint32_t rules = Load32(base, Call(sub_820C0038, ctx, base) + 0xB0);
  const bool gauge = LoadS32(base, unit + kUnitGauge) >= 7;
  const auto hit_chance = [&] { return int32_t(Call(sub_820D0070, ctx, base, rules, unit, target, attack)); };

  const auto helps = [&](int32_t id) {
    switch (id) {
      case 4:
        if (Load32(base, unit + kUnitOrder) != 0) return false;
        [[fallthrough]];
      case 0x1A:
      case 0x1B:
      case 0x1C: return StackArg(base, sp, 10) == 0 && attack >= 1 && attack <= 4;
      case 0xD: return attack >= 1 && attack <= 3 && hit_chance() <= 0x5C;
      case 0x10: return true;
      case 0x1D: return Call(sub_8211F290, ctx, base, unit) != 0 && magic != 1;
      case 0x1F:
        if (attack & 8) attack = 3;  // from here on, for the entries that follow too
        return hit_chance() <= 0x5F;
      case 0x20: return Call(sub_8211F290, ctx, base, unit) == 0 && magic != 0;
      default: return false;
    }
  };
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t entry = entries + uint32_t(i) * kEntrySize, ability = Load32(base, entry + kEntryAbility);
    if (ability == 0) continue;
    if (LoadS32(base, unit + kUnitSp) < Add(LoadS16(base, ability + kAbilityCost), keep)) continue;
    bool wanted = gauge && StackArg(base, sp, 9) != 0 && helps(LoadS8(base, ability + kAbilityId));
    const int32_t id = LoadS8(base, ability + kAbilityId);
    if (id == 0xE && magic != 1) wanted = true;
    if (id == 0xF && magic <= 2) {  // for a target that resists the attack (2: it is both physical and magic)
      const auto resists = [&](uint32_t share) { return !(LoadF32(base, target + share) > LoadF32(base, kResisted)); };
      wanted = (magic != 1 && resists(kPhysicalShare)) || (magic != 0 && resists(kMagicShare));
    }
    ScoreByCost(base, entry, ability, wanted);
  }
}

// (unit, count, entries, enemies in sight): scores the abilities that are of use without an attack.
void Native_AiTargets_ScoreSupport(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, entries = ctx.r5.u32;
  const int32_t count = ctx.r4.s32, enemies = ctx.r6.s32;
  Frame f(ctx, base, 0xB0);
  const uint32_t battle = Object(base, kTheBattle);
  // Whether an enemy has its turn before the unit's next one.
  const auto enemy_is_first = [&] {
    const int32_t turns = LoadS32(base, battle + 0x8F0);
    for (int32_t i = 0; i < turns; ++i) {
      const uint32_t next = Call(sub_82114860, ctx, base, battle, i);
      if (next == 0) continue;
      if (next == unit) return false;
      if (Call(sub_8211CCC8, ctx, base, unit, next) == 0) return true;
    }
    return false;
  };
  const auto helps = [&](uint32_t ability) {
    const int32_t id = LoadS8(base, ability + kAbilityId);
    switch (id) {
      case 1: return Load32(base, unit + 8) != 0 && enemy_is_first();
      case 4:
        return enemies > 0 && Load32(base, unit + kUnitOrder) == 0 && (Load32(base, battle + kFlags) & 0x20000000) != 0;
      case 9:
      case 0x1E:
      case 0x21: return Load32(base, unit + 8) != 0;
      case 2:
      case 3:
      case 5:
      case 0x1F:
      case 0x20: return false;
      default:
        if ((id >= 0xD && id <= 0x10) || (id >= 0x1A && id <= 0x1D)) return false;
        return Load8(base, ability + kAbilityKind) != 4;
    }
  };
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t entry = entries + uint32_t(i) * kEntrySize, ability = Load32(base, entry + kEntryAbility);
    if (ability != 0) ScoreByCost(base, entry, ability, helps(ability));
  }
}

// (unit, in/out count, units): the targets on the map that the unit can see, as many as there is room for.
void Native_AiTargets_ListVisible(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, count = ctx.r4.u32, out = ctx.r5.u32;
  Frame f(ctx, base, 0x1A0);
  const uint32_t listed = f.At(0x50), list = f.At(0x60);
  Store32(base, listed, 0x40);
  Call(sub_82209D60, ctx, base, list, 0, 0x100);
  const int32_t room = LoadS32(base, count);
  Store32(base, count, 0);
  Call(sub_821161C8, ctx, base, Object(base, kTheBattle), listed, list, unit, 0);
  for (int32_t i = 0; i < LoadS32(base, listed) && LoadS32(base, count) < room; ++i) {
    const uint32_t target = Load32(base, list + uint32_t(i) * 4);
    if (target == 0 || Load32(base, target + kUnitOnMap) != 1) continue;
    if (Call(sub_8210BEC0, ctx, base, unit, target) == 0) continue;
    Store32(base, out + Load32(base, count) * 4, target);
    Store32(base, count, Load32(base, count) + 1);
  }
}

namespace {

// The plan.
constexpr uint32_t kPlanAttacks = 0, kPlanInReach = 4, kPlanAllowed = 8, kPlanCellFlag = 0xC, kPlanScore1 = 0x10,
                   kPlanEnough = 0x14, kPlanCell2 = 0x18, kPlanScore2 = 0x1C, kPlanScore3 = 0x20, kPlanScore4 = 0x24,
                   kPlanCost = 0x28, kPlanCell0 = 0x2C, kPlanDistance = 0x30, kPlanAttack = 0x34, kPlanAttack2 = 0x38,
                   kPlanAttack3 = 0x3C, kPlanAttack4 = 0x40, kPlanTarget = 0x44, kPlanStep = 0x46, kPlanFilled = 0x48,
                   kPlanUseCellFlag = 0x4C, kPlanIgnoreThreat = 0x50, kPlanThreshold = 0x54, kPlanUseCell2 = 0x58,
                   kPlanUseDistance = 0x5C, kPlanUseDistanceSum = 0x60, kPlanCell = 0x64;

struct PlanOffer {
  uint32_t cell, step;
  bool attacks, allowed, enough;
  float scores[4];
  uint32_t cost;
  int32_t distance;
};

// How an offer compares with the best so far, by one criterion.
enum class Verdict { Better, Worse, Same };
Verdict CompareFlag(bool best, bool offered) {
  return best == offered ? Verdict::Same : offered ? Verdict::Better : Verdict::Worse;
}
template <typename T>
Verdict CompareMore(T best, T offered) {  // a NaN is worse
  return best < offered ? Verdict::Better : best == offered ? Verdict::Same : Verdict::Worse;
}

bool CellInReach(const u8* base, uint32_t cell) { return (Load8(base, cell + 3) & 0x80) != 0; }
bool CellFlag(const u8* base, uint32_t cell) { return (Load8(base, cell + 4) & 1) != 0; }

// Two cells out of reach: the nearer to all the units is better.
bool IsBetterOutOfReach(PPCContext& ctx, u8* base, uint32_t plan, const PlanOffer& o) {
  if (Load32(base, plan + kPlanUseCell2) != 0) {
    const Verdict v = CompareFlag(Load32(base, plan + kPlanCell2) != 0, Load8(base, o.cell + 2) != 0);
    if (v != Verdict::Same) return v == Verdict::Better;
  }
  const int32_t best0 = LoadS32(base, plan + kPlanCell0), offered0 = Load8(base, o.cell);
  if (offered0 != best0) return offered0 < best0;
  const uint32_t best_cell = Load32(base, plan + kPlanCell);
  if (Load32(base, plan + kPlanUseDistanceSum) == 0 || best_cell == 0) return false;
  if (Load8(base, best_cell + 7) == 0) Call(sub_8210C0C0, ctx, base, plan, best_cell, plan + kPlanStep);
  if (Load8(base, o.cell + 7) == 0) Call(sub_8210C0C0, ctx, base, plan, o.cell, o.step);
  return Load8(base, Load32(base, plan + kPlanCell) + 7) > Load8(base, o.cell + 7);
}

// Two cells in reach: one criterion after the other, those the plan leaves out skipped.
bool IsBetterInReach(const u8* base, uint32_t plan, const PlanOffer& o) {
  const auto uses = [&](uint32_t toggle) { return Load32(base, plan + toggle) != 0; };
  Verdict v = CompareFlag(uses(kPlanAllowed), o.allowed);
  if (v == Verdict::Same && uses(kPlanUseCellFlag)) v = CompareFlag(uses(kPlanCellFlag), CellFlag(base, o.cell));
  if (v == Verdict::Same) v = CompareMore(LoadF32(base, plan + kPlanScore1), o.scores[0]);
  if (v == Verdict::Same && uses(kPlanThreshold)) v = CompareFlag(uses(kPlanEnough), o.enough);
  if (v == Verdict::Same && uses(kPlanUseCell2))
    v = CompareMore(Load32(base, plan + kPlanCell2), uint32_t(Load8(base, o.cell + 2)));
  if (v == Verdict::Same) v = CompareMore(LoadF32(base, plan + kPlanScore2), o.scores[1]);
  if (v == Verdict::Same) v = CompareMore(LoadF32(base, plan + kPlanScore3), o.scores[2]);
  if (v == Verdict::Same && uses(kPlanFilled)) v = CompareMore(LoadF32(base, plan + kPlanScore4), o.scores[3]);
  if (v == Verdict::Same) v = CompareMore(Load32(base, plan + kPlanCost), o.cost);
  if (v != Verdict::Same) return v == Verdict::Better;
  // The cell's first byte: the larger is better for a cell without the flag, if threat is ignored.
  const int32_t best0 = LoadS32(base, plan + kPlanCell0), offered0 = Load8(base, o.cell);
  if (offered0 != best0) return uses(kPlanIgnoreThreat) && !CellFlag(base, o.cell) ? offered0 > best0 : offered0 < best0;
  return uses(kPlanUseDistance) && LoadS32(base, plan + kPlanDistance) > o.distance;
}

bool IsBetter(PPCContext& ctx, u8* base, uint32_t plan, const PlanOffer& o) {
  if (Load32(base, plan + kPlanCell0) == 0) return true;  // no offer yet
  Verdict v = CompareFlag(Load32(base, plan + kPlanAttacks) != 0, o.attacks);
  if (v == Verdict::Same) v = CompareFlag(Load32(base, plan + kPlanInReach) != 0, CellInReach(base, o.cell));
  if (v != Verdict::Same) return v == Verdict::Better;
  return CellInReach(base, o.cell) ? IsBetterInReach(base, plan, o) : IsBetterOutOfReach(ctx, base, plan, o);
}

}  // namespace

// (plan, -, cell, its tile, attack, target tile, attack 4, attacks, four scores, 10: value for the threshold (negative:
// not allowed), 14 and 15: attack 2 and 3): takes the offer into the plan if it is better than the best so far.
void Native_AiPlan_Offer(PPCContext& ctx, u8* base) {
  const uint32_t plan = ctx.r3.u32, cell = ctx.r5.u32, step = ctx.r6.u32, attack = ctx.r7.u32, target = ctx.r8.u32,
                 attack4 = ctx.r9.u32, attacks = ctx.r10.u32, sp = ctx.r1.u32;
  PlanOffer o{cell, step, attacks != 0, false, false,
              {float(ctx.f1.f64), float(ctx.f2.f64), float(ctx.f3.f64), float(ctx.f4.f64)}, 0, 0};
  Frame f(ctx, base, 0xE0);
  const int32_t value = int32_t(StackArg(base, sp, 10));
  o.allowed = value >= 0;
  o.enough = value >= LoadS32(base, plan + kPlanThreshold);
  const Tile from = LoadTile(base, step), to = LoadTile(base, target);
  o.distance = int32_t(Call(sub_82174618, ctx, base, from.row, from.column, to.row, to.column));
  // The cost is the cell's +4 and +5; the threat and distance bytes behind them decide between equal ones.
  o.cost = Load32(base, plan + kPlanIgnoreThreat) != 0 ? Load16(base, cell + 4) : Load32(base, cell + 4);
  if (!IsBetter(ctx, base, plan, o)) return;

  Store32(base, plan + kPlanAttacks, attacks);
  Store32(base, plan + kPlanInReach, CellInReach(base, cell));
  Store32(base, plan + kPlanAllowed, o.allowed);
  const bool flag = CellFlag(base, cell);
  StoreF32(base, plan + kPlanScore1, o.scores[0]);
  Store32(base, plan + kPlanCellFlag, flag);
  Store32(base, plan + kPlanEnough, o.enough);
  const uint32_t cell2 = Load8(base, cell + 2);
  StoreF32(base, plan + kPlanScore3, o.scores[2]);
  Store32(base, plan + kPlanFilled, 1);
  StoreF32(base, plan + kPlanScore4, o.scores[3]);
  Store32(base, plan + kPlanCell2, cell2);
  StoreF32(base, plan + kPlanScore2, o.scores[1]);
  Store32(base, plan + kPlanCost, o.cost);
  Store32(base, plan + kPlanCell0, Load8(base, cell));
  Store32(base, plan + kPlanDistance, uint32_t(o.distance));
  Store32(base, plan + kPlanCell, cell);
  if (CellInReach(base, cell) && o.attacks && o.allowed &&
      (Load32(base, plan + kPlanUseCellFlag) == 0 || CellFlag(base, cell))) {
    const uint32_t attack2 = StackArg(base, sp, 14), attack3 = StackArg(base, sp, 15);
    Store32(base, plan + kPlanAttack, attack);
    Store32(base, plan + kPlanAttack2, attack2);
    Store32(base, plan + kPlanAttack3, attack3);
    Store8(base, plan + kPlanTarget, Load8(base, target));
    Store8(base, plan + kPlanTarget + 1, Load8(base, target + 1));
    Store32(base, plan + kPlanAttack4, attack4);
  } else {
    Store32(base, plan + kPlanAttack, 0);
    Store32(base, plan + kPlanAttack3, 0);
    Store32(base, plan + kPlanAttack2, uint32_t(-1));
  }
  Store8(base, plan + kPlanStep, Load8(base, step));
  Store8(base, plan + kPlanStep + 1, Load8(base, step + 1));
}

// ------------------------------------------------------------------------------------------------
// The states of a unit the AI moves
// ------------------------------------------------------------------------------------------------

namespace {

// BSAIAct (+14 the unit, see the top) and what BSAITarget and BSAIWait have in common.
constexpr uint32_t kActUnit = 0x14, kActFollowed = 0x18, kActAttack = 0x1C, kActAbility = 0x20, kActAction = 0x24,
                   kActTile = 0x28, kActDirection = 0x2C, kActStep = 0x30, kActPosition = 0x40;
constexpr uint32_t kReturnTo = 0x14, kAimTile = 0x24, kAimDirection = 0x28;
constexpr uint32_t kTargetUnit = 0x1C, kTargetAttack = 0x20;  // BSAITarget
constexpr uint32_t kWaitAction = 0x1C, kWaitUnit = 0x20;      // BSAIWait
enum ActPhase { kActDone = 1, kActUseAbility = 2, kActMove = 3, kActAttackTarget = 4, kActUseAction = 5 };

// The range shown on the map: the units it covers.
constexpr uint32_t kRangeCount = 0x10C, kRangeUnits = 0x110;

uint32_t Phase(const u8* base, uint32_t state) { return Load32(base, state + kPhase); }
void SetPhase(u8* base, uint32_t state, uint32_t phase) { Store32(base, state + kPhase, phase); }
void Leave(PPCContext& ctx, u8* base, uint32_t state) {
  SetPhase(base, state, 0);
  SetNext(ctx, base, state, Load32(base, state + kReturnTo));
}
bool IsOutOrDown(const u8* base, uint32_t unit) { return (Load32(base, unit + kUnitOut) & kOutOrDown) != 0; }
bool IsIdle(PPCContext& ctx, u8* base, uint32_t unit) { return Call(sub_8211EE70, ctx, base, unit) != 0; }
void MarkActed(PPCContext& ctx, u8* base, uint32_t battle) {
  Store32(base, battle + kFlags, Load32(base, battle + kFlags) | kFlagActed);
  Call(sub_82114430, ctx, base, battle, 1);
}

// The camera follows the target; one that is not the unit on the target tile is let go.
void LetGoOfOther(u8* base, uint32_t target) {
  const uint32_t act = Load32(base, kStateAct), followed = Load32(base, act + kActFollowed);
  if (target != 0 && followed != 0 && followed != target) Store32(base, act + kActFollowed, 0);
}
// How the range is shown: with the followed unit marked or without.
uint32_t RangeMode(const u8* base) { return Load32(base, Load32(base, kStateAct) + kActFollowed) != 0 ? 9 : 8; }

// The range on the map: whom it may cover (bits), the shapes and the colours (ARGB) of its layers.
constexpr uint32_t kYellow = 0x80FFFF00, kRed = 0x80FF0000, kOrange = 0x80FFA000, kGreen = 0x8000FF00;
struct Layers {
  uint32_t shape, tile, direction, area_colour, colour, inner, inner_colour, outer, outer_colour;
};
constexpr uint32_t kCandidateCount = 0xA0, kCandidates = 0xB0, kMostCandidates = 0x40;  // locals of both callers
void ListCandidates(PPCContext& ctx, u8* base, const Frame& f, uint32_t battle, bool map_objects) {
  Store32(base, f.At(kCandidateCount), kMostCandidates);
  Call(sub_82209D60, ctx, base, f.At(kCandidates), 0, kMostCandidates * 4);
  Call(sub_821161C8, ctx, base, battle, f.At(kCandidateCount), f.At(kCandidates), 0, map_objects ? 1 : 0);
}
void ShowRange(PPCContext& ctx, u8* base, const Frame& f, uint32_t range, uint32_t unit, uint32_t whom, uint32_t mode,
               const Layers& l) {
  Store32(base, f.At(0x54), l.shape);
  Store16(base, f.At(0x5E), uint16_t(l.tile));
  Store32(base, f.At(0x64), l.direction);
  Store32(base, f.At(0x6C), l.area_colour);
  Store32(base, f.At(0x74), l.colour);
  Store32(base, f.At(0x7C), l.inner);
  Store32(base, f.At(0x84), l.inner_colour);
  Store32(base, f.At(0x8C), l.outer);
  Store32(base, f.At(0x94), l.outer_colour);
  Call(sub_820F8500, ctx, base, range, unit, Load32(base, f.At(kCandidateCount)), f.At(kCandidates), whom, mode, 0,
       unit + kUnitRow);
}
// An attack around a unit (shape 4 with no reach) turns it to its first target; the targets turn to the unit.
void FaceEachOther(PPCContext& ctx, u8* base, uint32_t range, uint32_t unit, uint32_t shape) {
  if (Load8(base, shape) == 4 && Load8(base, shape + 1) == 0)
    Call(sub_820F66F0, ctx, base, unit, Load32(base, range + kRangeCount), range + kRangeUnits);
  Call(sub_820F6688, ctx, base, Load32(base, range + kRangeCount), range + kRangeUnits, unit + kUnitPosition);
}

// Moves the state's unit a step on: to = where the way goes, from = where the unit is (positions).
void MoveToward(PPCContext& ctx, u8* base, uint32_t agent, float dt, uint32_t to, uint32_t from, uint32_t way) {
  const float x = LoadF32(base, to) - LoadF32(base, from), z = LoadF32(base, to + 8) - LoadF32(base, from + 8);
  StoreF32(base, way, x);
  StoreF32(base, way + 4, LoadF32(base, kZeroF));
  StoreF32(base, way + 8, z);
  StoreF32(base, way + 12, LoadF32(base, kZeroF));
  Call(sub_820F5D58, ctx, base, agent, dt, way);
}

bool HasPosition(const u8* base, uint32_t position) {
  const float none = LoadF32(base, kNoPosition);
  return LoadF32(base, position) != none || LoadF32(base, position + 4) != none || LoadF32(base, position + 8) != none;
}

// BSAIAct's phase 3: walking, or for large units going straight to a position.
void ActMove(PPCContext& ctx, u8* base, uint32_t state, uint32_t battle, uint32_t range) {
  const auto unit = [&] { return Load32(base, state + kActUnit); };
  const bool large = Call(sub_8211F200, ctx, base, unit()) != 0;
  const bool walks = !large && Load32(base, state + kActStep) != 0;
  if (!walks && !(large && HasPosition(base, state + kActPosition))) {
    SetPhase(base, state, Load32(base, state + kActAction) != 0 ? kActUseAction : kActAttackTarget);
    return;
  }
  if (!IsIdle(ctx, base, unit())) return;
  if (range != 0) Call(sub_820F6850, ctx, base, range);
  Call(sub_8211D7E0, ctx, base, unit(), -1);
  const uint32_t flags = battle + kFlags;
  if (Load32(base, flags) & kFlagActed) {
    Store32(base, state + kActFollowed, 0);
    Store32(base, flags, Load32(base, flags) | 0x08000000);
    Call(sub_82114450, ctx, base, battle, Load32(base, flags) >> 25 & 1);
    Store32(base, flags, Load32(base, flags) & ~0x04000000u);
  } else {
    Store32(base, flags, Load32(base, flags) | kFlagActed);
  }
  uint32_t next;
  if (walks) {
    next = kStateMove;
    Call(sub_8210A7A8, ctx, base, Load32(base, next), state, unit(), Load32(base, state + kActStep));
  } else if (Load32(base, state + kActAction) != 0) {
    next = kStateStep;
    Call(sub_8210AF00, ctx, base, Load32(base, next), state, unit(), state + kActPosition);
  } else {
    next = kStateWarp;
    Call(sub_821119E0, ctx, base, Load32(base, next), state, unit(), state + kActPosition);
  }
  SetNext(ctx, base, state, Load32(base, next));
}
// Phase 2.
void ActUseAbility(PPCContext& ctx, u8* base, uint32_t state, uint32_t battle, uint32_t range) {
  if (Load32(base, state + kActAbility) == 0) return SetPhase(base, state, kActMove);
  if (Call(sub_82115D10, ctx, base, battle) != 0) return SetPhase(base, state, kActDone);
  if (!IsIdle(ctx, base, Load32(base, state + kActUnit))) return;
  constexpr uint32_t kAbilityFlags = 0x14, kEndsTurn = 0x10000000;
  if (Load32(base, Load32(base, state + kActAbility) + kAbilityFlags) & kEndsTurn) SetPhase(base, state, kActDone);
  if (range != 0) Call(sub_820F6850, ctx, base, range);
  Call(sub_82109D70, ctx, base, Load32(base, kStateAbility), state, Load32(base, state + kActUnit),
       Load32(base, state + kActAbility));
  SetNext(ctx, base, state, Load32(base, kStateAbility));
}
}  // namespace

// (state): carries the AI's plan out, a phase at a time.
void Native_BSAIAct_Update(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t battle = Object(base, kTheBattle), range = Object(base, kRangeView), phase = Phase(base, state);
  switch (phase) {
    case kActDone:
      if (Call(sub_82109FB8, ctx, base, Load32(base, state + kActUnit)) == 0) return;
      SetNext(ctx, base, Load32(base, state + kParent), Load32(base, kStateTurnDone));
      SetPhase(base, state, 0);
      return;
    case kActUseAbility: return ActUseAbility(ctx, base, state, battle, range);
    case kActMove: return ActMove(ctx, base, state, battle, range);
    case kActAttackTarget:
    case kActUseAction: {
      const bool attacks = phase == kActAttackTarget;
      const uint32_t what = Load32(base, state + (attacks ? kActAttack : kActAction));
      if (what == 0) {
        SetPhase(base, state, 0);
        SetNext(ctx, base, state, Load32(base, kStateThink));
        return;
      }
      const uint32_t next = attacks ? kStateTarget : kStateWait;
      Call(attacks ? sub_8210A320 : sub_8210AA28, ctx, base, Load32(base, next), Load32(base, kStateThink),
           Load32(base, state + kActUnit), what, state + kActTile, Load32(base, state + kActDirection));
      SetNext(ctx, base, state, Load32(base, next));
      return;
    }
  }
}

// (state): shows the attack's range and the target's forecast.
void Native_BSAITarget_Enter(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x230);
  const uint32_t hud = Object(base, kHudChances), battle = Object(base, kTheBattle), range = Object(base, kRangeView),
                 units = Object(base, kUnits);
  const uint32_t camera = Load32(base, Call(sub_820C0038, ctx, base) + kCamera), unit = Load32(base, battle + kActor);
  Call(sub_82120890, ctx, base, units);
  if (camera != 0) Call(sub_820C5D70, ctx, base, camera, unit + kUnitPosition);
  SetPhase(base, state, 1);
  ClearTimer(base, state + kTimer);
  ListCandidates(ctx, base, f, battle, true);
  const uint32_t target = UnitAt(ctx, base, units, LoadTile(base, state + kAimTile));
  LetGoOfOther(base, target);

  const uint32_t mode = RangeMode(base);
  const uint32_t outer = Call(sub_8211F460, ctx, base, unit), inner = Call(sub_8211F470, ctx, base, unit);
  const auto shape = [&] { return Call(sub_8211F478, ctx, base, unit, Load32(base, state + kTargetAttack)); };
  const uint32_t whom = 2, direction = Load32(base, state + kAimDirection), tile = Load16(base, state + kAimTile);
  ShowRange(ctx, base, f, range, unit, whom, mode,
            {shape(), tile, direction, kYellow, kRed, inner, kOrange, outer, kYellow});
  FaceEachOther(ctx, base, range, unit, shape());
  Call(sub_820F3F98, ctx, base, target);
  Store32(base, Load32(base, kStateAct) + kActFollowed, target);
  Store32(base, hud + 4, 0);
  Store32(base, hud + 0x174, 0);
}

// (state, dt): waits half a second (phase 1), attacks and waits for the end of it (2), after some attacks waits half
// a second more (3), then lets the map's events run (4).
void Native_BSAITarget_Update(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32, timer = state + kTimer;
  const float dt = float(ctx.f1.f64);
  Frame f(ctx, base, 0xC0);
  const uint32_t range = Object(base, kRangeView), events = Object(base, kMapEvents), panel = Object(base, kTargetPanel),
                 battle = Object(base, kTheBattle), units = Object(base, kUnits);
  const auto unit = [&] { return Load32(base, state + kTargetUnit); };
  if (LoadS32(base, range + kRangeCount) <= 0 && Call(sub_82109FB8, ctx, base, unit()) != 0) {
    SetNext(ctx, base, Load32(base, state + kParent), Load32(base, kStateTurnDone));
    SetPhase(base, state, 0);
  }
  const float time = LoadF32(base, timer), wait = LoadF32(base, kHalfF);
  switch (Phase(base, state)) {
    case 1: {
      if (time < wait) return AddTime(base, timer, dt);
      const uint32_t target = UnitAt(ctx, base, units, LoadTile(base, state + kAimTile));
      MarkActed(ctx, base, battle);
      Call(sub_8211FC78, ctx, base, unit());
      Copy16(base, f.At(0x50), Call(sub_820CFE28, ctx, base, f.At(0x60), unit() + kUnitRow, range));
      Call(sub_820F3DD8, ctx, base, panel, unit(), Load32(base, range + kRangeCount), range + kRangeUnits, target,
           Load32(base, state + kTargetAttack), 0, f.At(0x50));
      const uint32_t cost = Call(sub_82112A20, ctx, base, Load32(base, state + kTargetAttack));
      Call(sub_8211D7E0, ctx, base, unit(), 0 - cost);
      if (const uint32_t objects = Object(base, kMapObjects)) Call(sub_8211D340, ctx, base, objects);
      return SetPhase(base, state, 2);
    }
    case 2: {
      if (Load32(base, panel) != 0) {
        Call(sub_820F3B70, ctx, base, panel, dt);
        return;
      }
      const uint32_t followed = Load32(base, kStateAct) + kActFollowed;
      if (const uint32_t target = Load32(base, followed); target != 0 && IsOutOrDown(base, target)) Store32(base, followed, 0);
      if (!(Load32(base, battle) & kFlagWaitAtEnd)) return SetPhase(base, state, 4);
      SetPhase(base, state, 3);
      return ClearTimer(base, timer);
    }
    case 3: return time > wait ? SetPhase(base, state, 4) : AddTime(base, timer, dt);
    case 4:
      if (Call(sub_8212B208, ctx, base, events, dt) == 0) Leave(ctx, base, state);
      return;
  }
}

void Native_BSAIMove_Enter(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  Call(sub_82105200, ctx, base, state);
  if (const uint32_t agent = Load32(base, kMoveAgent)) Store32(base, agent + 0x134, 1);
}

// (state, dt): walks along the grid's path (+58 the step it is on), then goes back to the state at +54.
void Native_BSAIMove_Update(PPCContext& ctx, u8* base) {
  constexpr uint32_t kMoveUnit = 0x10, kMoveReturnTo = 0x54, kMoveStep = 0x58;
  const uint32_t state = ctx.r3.u32;
  const float dt = float(ctx.f1.f64);
  Frame f(ctx, base, 0xD0);
  const uint32_t terrain = Object(base, kTerrain), grid = Object(base, kGrid), goal = f.At(0x60), position = f.At(0x70),
                 agent = Load32(base, kMoveAgent);
  Call(sub_820C0038, ctx, base);
  uint32_t step = Load32(base, state + kMoveStep);
  if (step == 0) return SetNext(ctx, base, state, Load32(base, state + kMoveReturnTo));
  Copy16(base, position, Load32(base, state + kMoveUnit) + kUnitPosition);
  TileToWorld(ctx, base, terrain, LoadTile(base, step), goal);
  if (Call(sub_8210A750, ctx, base, goal, position) == 0) {
    MoveToward(ctx, base, agent, dt, goal, position, f.At(0x90));
    Call(sub_82104D88, ctx, base, state);
    return;
  }
  step = Call(sub_820F8B20, ctx, base, grid, Load32(base, state + kMoveStep));
  Store32(base, state + kMoveStep, step);
  if (step == 0) {
    Call(sub_8211CD68, ctx, base, Load32(base, state + kMoveUnit), goal);
    return;
  }
  TileToWorld(ctx, base, terrain, LoadTile(base, step), goal);
  MoveToward(ctx, base, agent, dt, goal, position, f.At(0x80));
}

// (state): shows the range of the action the AI uses.
void Native_BSAIWait_ShowRange(PPCContext& ctx, u8* base) {
  constexpr uint32_t kDataKind = 5, kDataEffect = 9, kDataValue = 0xC, kShape = 8;
  constexpr uint32_t kKindSupport = 7, kEffectRevive = 0xF;
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x200);
  const uint32_t units = Object(base, kUnits), battle = Object(base, kTheBattle), range = Object(base, kRangeView);
  Call(sub_82120890, ctx, base, units);
  const auto action = [&] { return Load32(base, state + kWaitAction); };
  const uint32_t unit = Load32(base, battle + kActor);
  uint32_t data = Load32(base, action()), whom = 2;
  if (Load8(base, data + kDataKind) == kKindSupport) {
    whom = Call(sub_820D3698, ctx, base, action()) != 0 ? 5 : 1;
    data = Load32(base, action());
    if (Load8(base, data + kDataKind) == kKindSupport && LoadS16(base, data + kDataValue) > 0) whom |= 8;
    if (Load8(base, data + kDataEffect) == kEffectRevive) whom |= 0x10;
  }
  const bool helps = Load8(base, data + kDataKind) == kKindSupport || Load8(base, data + kDataEffect) == kEffectRevive;
  ListCandidates(ctx, base, f, battle, false);
  LetGoOfOther(base, UnitAt(ctx, base, units, LoadTile(base, range)));
  ShowRange(ctx, base, f, range, unit, whom, RangeMode(base),
            {action() + kShape, Load16(base, state + kAimTile), Load32(base, state + kAimDirection), kYellow,
             helps ? kGreen : kRed, 0, 0, 0, 0});
  FaceEachOther(ctx, base, range, unit, action() + kShape);
}

// (state, dt): once the unit is ready shows the action's name (phase 1), after half a second uses it on the units in
// range (2), waits for its end (3), at times half a second more (4), and lets the map's events run (5).
void Native_BSAIWait_Update(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32, timer = state + kTimer;
  const float dt = float(ctx.f1.f64);
  Frame f(ctx, base, 0x120);
  const uint32_t panels = Object(base, kPanels), battle = Object(base, kTheBattle), range = Object(base, kRangeView),
                 events = Object(base, kMapEvents);
  const auto action = [&] { return Load32(base, state + kWaitAction); };
  const auto unit = [&] { return Load32(base, state + kWaitUnit); };
  const float time = LoadF32(base, timer), wait = LoadF32(base, kHalfF);
  switch (Phase(base, state)) {
    case 1: {
      constexpr uint32_t kNamePanel = 0x1BC8;
      if (Call(sub_8211EF10, ctx, base, unit()) == 0) return;
      const uint32_t used = action();
      SetPhase(base, state, 2);
      ClearTimer(base, timer);
      if (used != 0) Call(sub_820EF030, ctx, base, panels + kNamePanel, Load32(base, used));
      return;
    }
    case 2: {
      if (time < wait) return AddTime(base, timer, dt);
      const uint32_t used = action(), targets = f.At(0x60);
      const int32_t count = LoadS32(base, range + kRangeCount);
      if (used == 0 || count <= 0) return Leave(ctx, base, state);
      Call(sub_82209D60, ctx, base, targets, 0, 0x80);
      uint32_t n = 0;
      for (int32_t i = 0; i < count; ++i) {
        const uint32_t object = Load32(base, range + kRangeUnits + uint32_t(i) * 4);
        if (Load32(base, object + kUnitOnMap) == 1) Store32(base, targets + n++ * 4, object);
      }
      if (n == 0) return Leave(ctx, base, state);
      Call(sub_82115150, ctx, base, battle, unit(), used);
      MarkActed(ctx, base, battle);
      Call(sub_8211FC78, ctx, base, unit());
      if (Load8(base, Load32(base, action()) + 6) != 0) Call(sub_820F6538, ctx, base);
      Store32(base, f.At(0x54), 0);
      Call(sub_82127BF8, ctx, base, Load32(base, kActionPlayer), action(), unit(), n, targets, range,
           Load32(base, range + 4), 0);
      return SetPhase(base, state, 3);
    }
    case 3:
      Call(sub_82127E98, ctx, base, Load32(base, kActionPlayer), dt);
      if (Load32(base, Load32(base, kActionPlayer) + 0xC) != 0) return;
      if (!(Load32(base, battle) & kFlagWaitAtEnd)) return SetPhase(base, state, 5);
      SetPhase(base, state, 4);
      return ClearTimer(base, timer);
    case 4: return time > wait ? SetPhase(base, state, 5) : AddTime(base, timer, dt);
    case 5:
      if (Call(sub_8212B208, ctx, base, events, dt) == 0) Leave(ctx, base, state);
      return;
  }
}

// (state): the unit vanishes (phases 1 and 2), appears at its new place (3) and is idle again (4).
void Native_BSAIWarp_Update(PPCContext& ctx, u8* base) {
  constexpr uint32_t kWarpReturnTo = 0x10, kWarpPhase = 0x14, kWarpUnit = 0x18, kWarpPosition = 0x20;
  constexpr uint32_t kVanish = 8, kVanished = 9, kAppear = 0xA;
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t camera = Load32(base, Call(sub_820C0038, ctx, base) + kCamera);
  const auto unit = [&] { return Load32(base, state + kWarpUnit); };
  switch (Load32(base, state + kWarpPhase)) {
    case 1:
      if (!IsIdle(ctx, base, unit())) return;
      Call(sub_82120EE8, ctx, base, unit() + kUnitMotion, kVanish);
      Store32(base, state + kWarpPhase, 2);
      return;
    case 2:
      if (Load32(base, unit() + kUnitAction) != kVanished) return;
      Call(sub_8211CD68, ctx, base, unit(), state + kWarpPosition);
      if (camera != 0) Call(sub_820C5D70, ctx, base, camera, state + kWarpPosition);
      Store32(base, state + kWarpPhase, 3);
      return;
    case 3:
      if (Load32(base, unit() + kUnitAction) == kAppear) Store32(base, state + kWarpPhase, 4);
      return;
    case 4:
      if (!IsIdle(ctx, base, unit())) return;
      Store32(base, state + kWarpPhase, 0);
      SetNext(ctx, base, state, Load32(base, state + kWarpReturnTo));
      return;
  }
}

namespace {

// A unit's order from the map's events: +4 a list of tiles it goes to and holds, +8 it gives them up for an enemy.
enum Goal { kNoGoal = 0, kHoldTiles = 1, kGoToTiles = 2, kEnemyInReach = 3 };

// Whether the unit can reach the tile of an enemy it sees. Uses the caller's frame.
bool EnemyInReach(PPCContext& ctx, u8* base, const Frame& f, uint32_t grid, uint32_t unit) {
  constexpr uint32_t kMost = 0x1A;
  const uint32_t count_at = f.At(0x58), list = f.At(0x90);
  Call(sub_820F9BE0, ctx, base, grid, unit, unit + kUnitPosition);
  Call(sub_820F9F28, ctx, base, grid, unit, unit + kUnitPosition, 1, 1);
  Store32(base, count_at, kMost);
  Call(sub_82209D60, ctx, base, list, 0, kMost * 4);
  Call(sub_8210BF48, ctx, base, unit, count_at, list);
  const int32_t count = LoadS32(base, count_at);
  for (int32_t i = 0; i < count; ++i) {
    const Tile t = LoadTile(base, Load32(base, list + uint32_t(i) * 4) + kUnitRow);
    const uint32_t cell = Call(sub_820F8A10, ctx, base, grid, t.row, t.column);
    if (cell != 0 && (Load8(base, cell + 3) & 0x80)) return true;
  }
  return false;
}
uint32_t FindTileList(PPCContext& ctx, u8* base, uint32_t lists, uint32_t id) {
  return Call(sub_820CB378, ctx, base, lists, id, 0, Load32(base, lists + 8) - 1);
}
}  // namespace

// (state): sets the movement grid up for the unit whose turn it is, plans, and hands the plan to BSAIAct.
void Native_BSAIThink_Update(PPCContext& ctx, u8* base) {
  constexpr uint32_t kPlanning = 0x30, kPathStart = 0x1AC;
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x160);
  const uint32_t tile = f.At(0x50), step_at = f.At(0x54), position = f.At(0x60), plan = f.At(0x70);
  Store8(base, tile, 0xFF);
  Store8(base, tile + 1, 0xFF);
  Store32(base, step_at, 0);
  for (uint32_t i = 0; i < 12; i += 4) StoreF32(base, position + i, LoadF32(base, kNoPosition));
  for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, plan + i, 0);
  const uint32_t grid = Object(base, kGrid), terrain = Object(base, kTerrain), lists = Object(base, kTileLists),
                 act = Load32(base, kStateAct), unit = Load32(base, Object(base, kTheBattle) + kActor);

  uint32_t step = 0;
  if (!IsOutOrDown(base, unit) && Load32(base, unit + kUnitSide) != 0) {
    uint32_t goal = kNoGoal, on_tile = 0, tiles = 0;
    const uint32_t order = Load32(base, unit + kUnitOrder);
    if (order != 0 && LoadS32(base, order + 4) > 0 && LoadS32(base, unit + kUnitOrderDelay) <= 0)
      tiles = FindTileList(ctx, base, lists, Load32(base, order + 4));
    if (tiles != 0) {
      on_tile = Call(sub_82128B98, ctx, base, unit, Load32(base, order + 4));
      if (Load32(base, order + 8) != 0 && EnemyInReach(ctx, base, f, grid, unit)) {
        Call(sub_8211E5D0, ctx, base, unit);
        goal = kEnemyInReach;
      } else {
        goal = on_tile != 0 ? kHoldTiles : kGoToTiles;
      }
    }

    Call(sub_820F9BE0, ctx, base, grid, unit, unit + kUnitPosition);
    if (goal == kHoldTiles) {
      // No attack from the tiles it holds.
      const uint32_t first = Load32(base, tiles + 4), end = first + uint32_t(LoadS16(base, tiles + 2)) * 4;
      for (uint32_t entry = first; entry != end; entry += 4) {
        const Tile t = LoadTile(base, entry);
        const uint32_t cell = Call(sub_820F8A58, ctx, base, grid, t.row, t.column);
        if (cell != 0) Store8(base, cell + 2, Load8(base, cell + 2) | 0x20);
      }
    }
    Call(sub_820F9F28, ctx, base, grid, unit, unit + kUnitPosition, 1, goal != kHoldTiles ? 1 : 0);
    Call(sub_820FA400, ctx, base, grid, unit);

    Store32(base, state + kPlanning, 0);
    Call(sub_8210C5D0, ctx, base, state, goal, on_tile, plan, step_at, tile);
    Store32(base, state + kPlanning, 1);
    if (const int32_t delay = LoadS32(base, unit + kUnitOrderDelay); delay > 0)
      Store32(base, unit + kUnitOrderDelay, uint32_t(delay - 1));

    if (const Tile t = LoadTile(base, tile); t.row >= 0 && t.column >= 0) {
      TileToWorld(ctx, base, terrain, t, position);
    } else {
      step = Load32(base, step_at);
      if (step != 0 && Call(sub_8211F200, ctx, base, unit) != 0) {
        // A large unit does not walk: it goes straight to the path's end.
        if (const uint32_t goal_step = Load32(base, grid + kPathStart))
          TileToWorld(ctx, base, terrain, LoadTile(base, goal_step), position);
        step = 0;
      }
    }
  }
  Call(sub_82109E80, ctx, base, act, unit, plan, step, position);
  SetNext(ctx, base, state, act);
}

// ------------------------------------------------------------------------------------------------
// The battle's start
// ------------------------------------------------------------------------------------------------

namespace {
constexpr uint32_t kShownEffect = 0x975E0;
constexpr uint32_t kStartWaitF = 0x82001B28;

uint32_t BoostRecords(const u8* base, uint32_t table) { return table + Load32(base, Load32(base, table) + 4); }
int32_t BoostCount(const u8* base, uint32_t table) { return LoadS32(base, BoostRecords(base, table) + 8); }

struct UnitRange {
  uint32_t begin, end;
};
UnitRange AllUnits(const u8* base, uint32_t units) {
  const uint32_t first = Load32(base, units + 0xC);
  return {first, first + Load32(base, units + 8) * kUnitSize};
}

void PlayAt(PPCContext& ctx, u8* base, uint32_t effect, uint32_t unit) {
  Call(sub_82176720, ctx, base, effect, unit + kUnitPosition, 0);
}

// Gives the unit on a boost point, or its whole side, what the point gives. False if there is nothing to give.
bool GiveBoost(PPCContext& ctx, u8* base, uint32_t point, uint32_t unit, uint32_t units, uint32_t battle, uint32_t loader) {
  enum { kHp, kSideHp, kSp, kSideSp, kGauge, kLeaderPoints };
  const auto type = [&] { return Load32(base, point + 4); };
  switch (type()) {
    case kHp: Call(sub_821156A8, ctx, base, battle, 0, unit, 50, 1); break;
    case kSp:
      Call(sub_8211D7F0, ctx, base, unit, 100);
      Call(sub_820E87C8, ctx, base, unit, 100);
      break;
    case kGauge:
      Call(sub_8211D7E0, ctx, base, unit, 3);
      Call(sub_820E8790, ctx, base, unit, 3);
      break;
    case kLeaderPoints:
      if (Load32(base, unit + kUnitSide) != 1) return false;
      Call(sub_821143D8, ctx, base, battle, 100);
      Call(sub_820E8800, ctx, base, unit, 100);
      break;
    case kSideHp:
    case kSideSp: {
      const UnitRange all = AllUnits(base, units);
      for (uint32_t ally = all.begin; ally != all.end; ally += kUnitSize) {
        if (Load32(base, ally + kUnitOut) != 0 || Call(sub_8211CCC8, ctx, base, ally, unit) == 0) continue;
        if (type() == kSideHp) {
          Call(sub_821156A8, ctx, base, battle, 0, ally, 20, 1);
        } else if (type() == kSideSp) {
          Call(sub_8211D7F0, ctx, base, ally, 50);
          Call(sub_820E87C8, ctx, base, ally, 50);
        }
        PlayAt(ctx, base, Call(sub_821762E8, ctx, base, kShownEffect), ally);
      }
      return true;
    }
    default: return false;
  }
  PlayAt(ctx, base, Call(sub_820CCFA8, ctx, base, loader, kShownEffect), unit);
  return true;
}
}  // namespace

// (state, dt): at the start of a round, one boost point (+14) after the other: gives its boost and shows it a second.
void Native_BSBoostPoints_Update(PPCContext& ctx, u8* base) {
  constexpr uint32_t kIndex = 0x14, kOrderIndex = 0x8EC;
  const uint32_t state = ctx.r3.u32, timer = state + kTimer;
  const float dt = float(ctx.f1.f64);
  Frame f(ctx, base, 0xA0);
  const uint32_t table = Object(base, kBoostPoints), units = Object(base, kUnits), battle = Object(base, kTheBattle);
  const uint32_t camera = Load32(base, Call(sub_820C0038, ctx, base) + kCamera), loader = Load32(base, kLoader);
  Call(sub_820C0038, ctx, base);
  const uint32_t point = Call(sub_820CB220, ctx, base, BoostRecords(base, table) + 4, Load32(base, state + kIndex));
  if (Load32(base, battle + kOrderIndex) != 0) return SetNext(ctx, base, state, Load32(base, kStateNextUnit));

  const uint32_t phase = Phase(base, state);
  if (phase == 2) {
    if (LoadF32(base, timer) < LoadF32(base, kOneF)) return AddTime(base, timer, dt);
    Call(sub_82111BD8, ctx, base, state);
    return;
  }
  if (phase != 1) return;
  uint32_t unit = 0;
  if (LoadS32(base, state + kIndex) < BoostCount(base, table) && point != 0 && Call(sub_82112440, ctx, base, point) != 0)
    unit = UnitAt(ctx, base, units, LoadTile(base, point));
  if (unit != 0 && GiveBoost(ctx, base, point, unit, units, battle, loader)) {
    Call(sub_820C5D70, ctx, base, camera, unit + kUnitPosition);
    SetPhase(base, state, 2);
    ClearTimer(base, timer);
  } else if (Phase(base, state) == 1) {
    ClearTimer(base, timer);
    Call(sub_82111BD8, ctx, base, state);
  }
}

// (state, dt): the banner (phase 1), the units appear (2), abilities that work from the start and the boost points
// are turned on, and after a moment (3) the victory conditions are shown.
void Native_BSBattleStart_Update(PPCContext& ctx, u8* base) {
  constexpr uint32_t kBanner = 0x48, kStartTimer = 0x14, kLeader = 0xA2C, kFromTheStart = 5, kAppear = 9;
  const uint32_t state = ctx.r3.u32, timer = state + kStartTimer;
  const float dt = float(ctx.f1.f64);
  Frame f(ctx, base, 0xA0);
  const uint32_t battle = Object(base, kTheBattle), units = Object(base, kUnits), events = Object(base, kMapEvents);
  const bool banner_over = Call(sub_820EA738, ctx, base, Object(base, kPanels) + kBanner, dt) != 0;
  switch (Phase(base, state)) {
    case 1: {
      if (!banner_over) return;
      if (events != 0) Store32(base, events + 0x40, 1);
      const UnitRange all = AllUnits(base, units);
      for (uint32_t unit = all.begin; unit != all.end; unit += kUnitSize)
        Call(sub_82120EE8, ctx, base, unit + kUnitMotion, kAppear);
      SetPhase(base, state, 2);
      constexpr uint32_t kCue = 0x820020EC;  // "5010083"
      Call(sub_8217D238, ctx, base, Load32(base, kAudio), kCue, 0, 0);
      return;
    }
    case 2: {
      if (Call(sub_82120940, ctx, base, units, 2) == 0) return;
      const uint32_t panels = Object(base, kPanels);
      Store32(base, panels + 8, 1);
      Store32(base, panels + 0x14, 0);
      bool any = false;
      const UnitRange all = AllUnits(base, units);
      for (uint32_t unit = all.begin; unit != all.end; unit += kUnitSize) {
        const uint32_t slots = Call(sub_8211F338, ctx, base, unit), end = slots + Call(sub_8211F328, ctx, base, unit) * 4;
        for (uint32_t slot = slots; slot < end; slot += 4) {
          const uint32_t ability = Load32(base, slot);
          if (Load8(base, ability + 3) != kFromTheStart) continue;
          Call(sub_820F3390, ctx, base, unit, ability, Load32(base, unit + kUnitOut) == 0 ? 1 : 0);
          any = true;
        }
      }
      const uint32_t table = Object(base, kBoostPoints), leader = Load32(base, battle + kLeader);
      const bool boosts = leader != 0 && !IsOutOrDown(base, leader);
      Store32(base, table + 4, boosts ? 1 : 0);
      const bool waits = any && boosts && BoostCount(base, table) > 1;
      StoreF32(base, timer, LoadF32(base, waits ? kZeroF : kStartWaitF));
      return SetPhase(base, state, 3);
    }
    case 3:
      if (LoadF32(base, timer) < LoadF32(base, kStartWaitF)) return AddTime(base, timer, dt);
      SetPhase(base, state, 0);
      return SetNext(ctx, base, Load32(base, state + kParent), Load32(base, kStateConditions));
  }
}

// (state): makes the turn order, puts the cursor on the map's first tile of interest (or on the leader) and opens the
// panel with the victory conditions.
void Native_BSConditions_Enter(PPCContext& ctx, u8* base) {
  constexpr uint32_t kStage = 0xB4, kStageTiles = 0x78, kScript = 0xBC, kLeaderId = 0xE7, kConditions = 0x6C;
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0xC0);
  const uint32_t position = f.At(0x60), facing = f.At(0x70);
  const uint32_t battle = Object(base, kTheBattle), units = Object(base, kUnits);
  Call(sub_82116838, ctx, base, battle);
  Call(sub_82114750, ctx, base, battle);

  uint32_t tile = 0;
  if (const uint32_t id = Load32(base, Load32(base, Call(sub_820C0038, ctx, base) + kStage) + kStageTiles)) {
    const uint32_t list = FindTileList(ctx, base, Object(base, kTileLists), id);
    if (list != 0 && Load16(base, list + 2) != 0) tile = Load32(base, list + 4);
  }
  if (tile != 0) {
    TileToWorld(ctx, base, Object(base, kTerrain), LoadTile(base, tile), position);
    Copy16(base, facing, Call(sub_821286F0, ctx, base, f.At(0x80), tile));
  } else {
    uint32_t unit = FindTileList(ctx, base, units, kLeaderId);
    if (unit == 0) unit = Load32(base, battle + kActor);
    if (unit != 0) {
      Copy16(base, position, unit + kUnitPosition);
      Copy16(base, facing, unit + 0x20);
    }
  }
  const uint32_t at = Aligned(Load32(base, kMapCursor) + 0x20);
  const float x = LoadF32(base, position), y = LoadF32(base, position + 4), z = LoadF32(base, position + 8);
  StoreF32(base, at, x);
  StoreF32(base, at + 4, y);
  StoreF32(base, at + 8, z);
  StoreF32(base, at + 12, LoadF32(base, kZeroF));
  Call(sub_8212FFA8, ctx, base, Load32(base, kMapCursor));
  Call(sub_8212FA50, ctx, base, Load32(base, kMapCursor), LoadF32(base, facing), LoadF32(base, facing + 8), 1);

  const uint32_t events = Object(base, kMapEvents);
  const uint32_t script = Load32(base, Load32(base, Call(sub_820C0038, ctx, base) + kScript) + 0x7738);
  Store32(base, state + 0x10, Load32(base, Object(base, kPanels) + 4));
  Store32(base, Object(base, kPanels) + 8, 3);
  Store32(base, Object(base, kPanels) + 0x14, 0);
  Call(sub_8212F1C0, ctx, base, Object(base, kConditionTiles));
  const auto value = [&](uint32_t which) {
    return Call(sub_821297F8, ctx, base, events, Load32(base, Load32(base, events + kConditions) + which));
  };
  const uint32_t defeat = value(4), victory = value(0);
  Call(sub_820EA088, ctx, base, Object(base, kPanels) + 0x18, Load32(base, Load32(base, script + 4) + 0x34) + 4, victory,
       defeat);
}

// (state): when the panel is closed, on to the cursor.
void Native_BSConditions_Update(PPCContext& ctx, u8* base) {
  const uint32_t state = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  if (Call(sub_820EA108, ctx, base, Object(base, kPanels) + 0x18) == 0) return;
  CopyVector(base, f.At(0x50), Load32(base, kMapCursor) + 0x20);
  Call(sub_82101B30, ctx, base, Load32(base, kStateCursor), f.At(0x50), Load32(base, kStateSelect));
  SetNext(ctx, base, state, Load32(base, kStateCursor));
}

}  // namespace sf3::combat

#endif  // SF3_RETAIL
