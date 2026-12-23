// tracecheck: a made-up battle for the AI's decision (AiPlan_Actions, src/hooks/sf3_battlecombat_plan.cpp).
//
// The function reads the unit whose turn it is, the units around it, the grid's cells and tiles, and
// asks some seventy functions about them. This puts plausible values where it looks and lets those
// functions answer within their limits, everything drawn at random per case. What it does not set
// stays as random as in the other checks.

#include <algorithm>
#include <bit>
#include <cstdint>
#include <initializer_list>

#include "tracecheck.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext&, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820CB220)  // TableRecords_At
SF3_GUEST(sub_820CFD20)  // BattleUnit_CanBeLaunched
SF3_GUEST(sub_820CFDD0)  // BattleUnit_CanBePushed
SF3_GUEST(sub_820D1218)  // Rules_ActionResult
SF3_GUEST(sub_820F24E8)  // Terrain_TileAt
SF3_GUEST(sub_820F8A10)  // MoveGrid_Cell8
SF3_GUEST(sub_820F8A58)  // MoveGrid_Cell4
SF3_GUEST(sub_8210AFC8)  // BoostPoint_MoveValue
SF3_GUEST(sub_8210B050)  // BoostPoint_CellValue
SF3_GUEST(sub_8210B5E0)  // AiMove_TryTile
SF3_GUEST(sub_8210B790)  // AiTargets_AddBuffActives
SF3_GUEST(sub_8210BCA0)  // AiTargets_Best
SF3_GUEST(sub_8210BD80)  // AiPath_CheapestStart
SF3_GUEST(sub_8210BE30)  // AiMove_CanReach
SF3_GUEST(sub_8210BF48)  // AiTargets_ListVisible
SF3_GUEST(sub_8210C168)  // AiPlan_Offer
SF3_GUEST(sub_82112A20)  // AttackKind_GaugeCost
SF3_GUEST(sub_82113898)  // AttackRange_LineTiles
SF3_GUEST(sub_82113D10)  // AttackRange_DirectionTiles
SF3_GUEST(sub_82113FD8)  // AttackArea_Tiles
SF3_GUEST(sub_82114188)  // AttackRange_Tiles
SF3_GUEST(sub_821165A8)  // Special_UnusableReasons
SF3_GUEST(sub_8211D3F0)  // UnitList_ActiveAt
SF3_GUEST(sub_8211ECF0)  // BattleUnit_IsCharacterE9
SF3_GUEST(sub_8211F058)  // BattleUnit_IsInAir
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
SF3_GUEST(sub_8211FBF8)  // BattleUnit_StrainLimit
SF3_GUEST(sub_8211FF78)  // BattleUnit_MoveOr99
SF3_GUEST(sub_82173F30)  // the opposite of a direction
SF3_GUEST(sub_82174618)  // Tile_Distance
SF3_GUEST(sub_821746A0)  // the direction from a tile to another
SF3_GUEST(sub_82175028)  // whether a tile is in a list
SF3_GUEST(sub_82175080)  // the common part of two rectangles
#undef SF3_GUEST

namespace sf3::trace::offline {
namespace {

// Where things are. Each pool holds kPool of its kind.
constexpr uint32_t kPool = 16;
constexpr uint32_t kObjects = 0x41000000, kUnits = 0x41100000, kUnitSize = 0x1000, kCells = 0x41200000, kCells4 = 0x41210000,
                   kTiles = 0x41220000, kShapes = 0x41230000, kTypes = 0x41240000, kAbilities = 0x41250000,
                   kSkills = 0x41260000, kRecords = 0x41270000, kPoints = 0x41280000, kRecordSize = 0x40;
int g_air = 0, g_blocked = 0, g_pushes = 0, g_diamonds = 0;  // this case's shares, percent

uint32_t Roll(uint32_t n) { return uint32_t(Draw() % n); }
uint32_t From(uint32_t low, uint32_t high) { return low + Roll(high - low + 1); }
bool Chance(int percent) { return int(Roll(100)) < percent; }
uint32_t OneOf(std::initializer_list<uint32_t> values) { return *(values.begin() + Roll(uint32_t(values.size()))); }
void Put(uint32_t a, uint32_t v, int size = 4) {
  for (int k = 0; k < size; ++k) SetMemory(a + uint32_t(k), uint8_t(v >> (8 * (size - 1 - k))));
}
uint32_t Get(uint32_t a) {
  return uint32_t(Memory(a)) << 24 | uint32_t(Memory(a + 1)) << 16 | uint32_t(Memory(a + 2)) << 8 | Memory(a + 3);
}
void PutReal(uint32_t a, float v) { Put(a, std::bit_cast<uint32_t>(v)); }
float SomeDamage() { return Chance(15) ? 0.0f : float(Roll(4000)) / 7.0f; }

uint32_t OtherUnit() { return kUnits + From(1, kPool - 1) * kUnitSize; }
uint32_t InPool(uint32_t pool) { return pool + Roll(kPool) * kRecordSize; }

void PutUnit(uint32_t unit) {
  const uint32_t most = From(1, 600);
  Put(unit + 4, Chance(30) ? most : From(0, most));
  Put(unit + 8, Roll(2));
  Put(unit + 0x30, Chance(10));
  Put(unit + 0x40, OneOf({1, 1, 1, 2, 3}));
  Put(unit + 0x44, Roll(2));
  Put(unit + 0x4C, Roll(12), 1);
  Put(unit + 0x4D, Roll(12), 1);
  Put(unit + 0x4E, Roll(3), 2);
  Put(unit + 0x74, Roll(4));
  Put(unit + 0x190, Roll(9));
  Put(unit + 0x198, Roll(3));
  Put(unit + 0x19E, Chance(20), 1);
  Put(unit + 0x278, most);
  PutReal(unit + 0x284, float(Roll(100)) / 3.0f);
  PutReal(unit + 0x288, float(Roll(100)) / 3.0f);
  Put(unit + 0x29D, Chance(10), 1);
  Put(unit + 0x2A4, Chance(40) ? 0 : From(1, 6));
  Put(unit + 0x2A8, Roll(5), 1);
  Put(unit + 0x2B4, Roll(3));
}
void PutShape(uint32_t shape) {
  Put(shape, Chance(g_diamonds) ? 4 : OneOf({1, 1, 1, 2, 3, 4, 4, 5, 5}), 1);
  Put(shape + 1, OneOf({0, 1, 1, 2, 3, 4}), 1);
  Put(shape + 2, Roll(4), 1);
  Put(shape + 3, Roll(4), 1);
  Put(shape + 4, Roll(2), 1);
  Put(shape + 5, Roll(2), 1);
}
void PutType(uint32_t type) {
  Put(type, Chance(g_pushes) ? 3 : OneOf({0, 1, 1, 1, 2, 3, 3, 4}), 2);
  Put(type + 2, Chance(10) ? 7 : Roll(4), 1);
  Put(type + 3, Roll(2), 1);
}
// Up to four tiles, as many as there is room for.
void PutTiles(uint32_t count_at, uint32_t list) {
  const uint32_t count = std::min(Roll(5), Get(count_at));
  for (uint32_t i = 0; i < count * 2; ++i) SetMemory(list + i, uint8_t(Roll(12)));
  Put(count_at, count);
}
void PutCell(uint32_t cell) {
  Put(cell, Roll(40), 1);
  Put(cell + 1, Roll(6), 1);
  Put(cell + 2, Roll(4), 1);
  Put(cell + 3, OneOf({0, 0x20, 0x40, 0x80, 0xC0, 0xC0, 0xC0, 0xC0, 0xD0}), 1);
  Put(cell + 4, Roll(256), 1);
  Put(cell + 5, From(20, 70), 1);
  Put(cell + 6, Roll(20), 1);
}

}  // namespace

void MakeBattle(PPCContext& ctx) {
  g_air = OneOf({0, 20, 70});
  g_blocked = OneOf({0, 10, 40});
  g_pushes = OneOf({0, 0, 80});
  g_diamonds = OneOf({0, 0, 60});
  // The battle's objects.
  const auto object = [](uint32_t k) { return kObjects + k * 0x4000; };
  Put(0x825E1FC4, kObjects);
  uint32_t k = 0;
  for (uint32_t at : {0xCu, 0x10u, 0x24u, 0x30u, 0x3Cu, 0x44u, 0x4Cu, 0x58u, 0x78u}) Put(kObjects + at, object(++k));
  const uint32_t battle = object(1), order_lists = object(6), table = object(8), points = object(9);
  Put(battle + 0x8E4, kUnits);
  uint32_t flags = 0;
  for (uint32_t bit : {0x40000000u, 0x20000000u, 0x04000000u, 0x02000000u}) flags |= Chance(40) ? bit : 0;
  Put(battle + 0xA40, flags | (Chance(80) ? 0x10000000 : 0));
  Put(order_lists + 8, Roll(4));
  Put(table + 8, Roll(6));
  Put(points, object(10));
  Put(object(10) + 4, 0x20);
  Put(points + 0x20 + 8, Roll(4));
  Put(points + 0x20 + 0xC, kPoints);
  for (uint32_t i = 0; i < 4; ++i) {
    Put(kPoints + i * 0xC, Roll(12), 1);
    Put(kPoints + i * 0xC + 1, Roll(12), 1);
    Put(kPoints + i * 0xC + 4, Roll(6));
  }
  // BSAIAct, with the unit it attacked before.
  Put(0x825E2058, object(11));
  Put(object(11) + 0x18, Chance(30) ? 0 : OtherUnit());

  for (uint32_t i = 0; i < kPool; ++i) {
    PutUnit(kUnits + i * kUnitSize);
    PutCell(kCells + i * kRecordSize);
    Put(kCells4 + i * kRecordSize, 0);
    Put(kTiles + i * kRecordSize, Chance(85) ? 0x80 : 0, 1);
    Put(kTiles + i * kRecordSize + 1, Roll(3), 1);
    PutShape(kShapes + i * kRecordSize);
    PutType(kTypes + i * kRecordSize);
    const uint32_t ability = kAbilities + i * kRecordSize, skill = kSkills + i * kRecordSize, record = kRecords + i * kRecordSize;
    Put(ability + 1, OneOf({2, 5, 0x1D, 0x39}), 1);
    Put(ability + 4, OneOf({1, 1, 2, 2, 3, 4}), 1);
    Put(ability + 6, OneOf({10, 40, 50, 60, 61, 100}), 2);
    Put(ability + 8, Roll(6), 2);
    Put(skill, record);
    PutShape(skill + 8);
    PutType(skill + 0x18);
    Put(record + 4, Roll(6), 1);
    Put(record + 5, OneOf({1, 2, 7, 7}), 1);
    Put(record + 8, Roll(4), 1);
    Put(record + 0xC, OneOf({0, 10, 50}), 2);
    Put(record + 0xE, From(1, 5), 2);
    PutType(record + 0x18);
    Put(record + 0x20, Roll(2), 1);
  }
  // The unit itself: often with the gauge for several attacks.
  if (Chance(50)) Put(kUnits + 0x190, From(4, 8));
  Put(kUnits + 0x2E0, Chance(50) ? 0 : object(12));
  Put(object(12) + 4, Roll(4));
  ctx.r4.u64 = From(0, 3);
}

bool AnswerPlanning(PPCContext& ctx, void (*fn)(PPCContext&, u8*), uint32_t& result) {
  const auto is = [fn](std::initializer_list<void (*)(PPCContext&, u8*)> some) {
    return std::find(some.begin(), some.end(), fn) != some.end();
  };
  if (fn == sub_820C0038) {
    result = kObjects + 0x100000 - 0x4000;
  } else if (is({sub_820CB220, sub_8211D3F0})) {
    result = Chance(30) ? 0 : Chance(20) ? kUnits : OtherUnit();
  } else if (fn == sub_820F8A10) {
    result = Chance(g_blocked) ? 0 : InPool(kCells);
  } else if (fn == sub_820F8A58) {
    result = Chance(g_blocked) ? 0 : InPool(kCells4);
  } else if (fn == sub_820F24E8) {
    result = Chance(g_blocked) ? 0 : InPool(kTiles);
  } else if (is({sub_8211F460, sub_8211F468, sub_8211F470, sub_8211F478})) {
    result = InPool(kShapes);
  } else if (is({sub_8211F3F8, sub_8211F400, sub_8211F408, sub_8211F410})) {
    result = InPool(kTypes);
  } else if (is({sub_8211F3D8, sub_8211F3F0})) {
    result = Chance(60) ? 0 : InPool(kSkills);
  } else if (fn == sub_8211F398) {
    result = Chance(30) ? 0 : InPool(kAbilities);
  } else if (fn == sub_821165A8) {
    result = Chance(70) ? 0 : Roll(9);
  } else if (is({sub_8211F058, sub_8211ECF0})) {
    result = Chance(fn == sub_8211F058 ? g_air : 10);
  } else if (is({sub_82175028, sub_820CFDD0, sub_820CFD20})) {
    result = Chance(65);
  } else if (is({sub_8210AFC8, sub_8210B050, sub_8211FBF8, sub_8211FF78})) {
    result = Roll(8);
  } else if (fn == sub_82112A20) {
    result = From(1, 3);
  } else if (fn == sub_82173F30) {
    result = Roll(4);
  } else if (fn == sub_821746A0) {
    result = Chance(10) ? uint32_t(-1) : Roll(5);
  } else if (fn == sub_82174618) {
    result = OneOf({0, 1, 1, 1, 2, 2, 3, 4, 9});
  } else if (fn == sub_8210BD80) {
    result = Roll(12) << 8 | Roll(12);
  } else if (fn == sub_8210B5E0) {  // to a tile, or to a step
    result = Chance(30);
    if (Chance(50)) Put(ctx.r9.u32, 0x41300000);
    if (Chance(50)) Put(ctx.r10.u32, Roll(12) << 8 | Roll(12), 2);
  } else if (fn == sub_8210BE30) {
    result = Chance(20);
  } else if (is({sub_82113D10, sub_82113898})) {
    PutTiles(ctx.r7.u32, ctx.r8.u32);
  } else if (fn == sub_82113FD8) {
    PutTiles(ctx.r8.u32, ctx.r9.u32);
  } else if (fn == sub_82114188) {
    PutTiles(ctx.r6.u32, ctx.r7.u32);
  } else if (fn == sub_82175080) {
    const uint32_t column = Roll(6), row = Roll(6);
    Put(ctx.r3.u32, column << 24 | row << 16 | (column + Roll(3)) << 8 | (row + Roll(3)));
  } else if (fn == sub_8210BF48) {
    const uint32_t count = Roll(5);
    for (uint32_t i = 0; i < count; ++i) Put(ctx.r5.u32 + i * 4, OtherUnit());
    Put(ctx.r4.u32, count);
  } else if (fn == sub_8210B790) {
    const uint32_t before = std::min(Get(ctx.r4.u32), 12u), count = std::min(before + Roll(4), 12u);
    for (uint32_t i = before; i < count; ++i) Put(ctx.r5.u32 + i * 0x28 + 4, Chance(5) ? 0 : InPool(kAbilities));
    Put(ctx.r4.u32, count);
  } else if (fn == sub_8210BCA0) {
    result = Chance(60) ? 0 : ctx.r4.u32 + Roll(std::clamp(ctx.r3.u32, 1u, 12u)) * 0x28;
  } else if (fn == sub_820D1218) {
    Put(ctx.r9.u32, Chance(50) ? 0x20000000 : 0);
    PutReal(ctx.r9.u32 + 4, SomeDamage());
    Put(ctx.r9.u32 + 0x2C, Chance(30) ? 0 : From(1, 6));
    Put(ctx.r9.u32 + 0x30, Roll(101));
  } else if (fn == sub_8210C168) {
    if (Chance(60)) return true;
    const uint32_t plan = ctx.r3.u32;
    PutReal(plan + 0x1C, SomeDamage());
    Put(plan + 0x34, OneOf({0, 1, 1, 2, 3, 8, 9, 13}));
    Put(plan + 0x38, From(0, 4) - 1);
    Put(plan + 0x3C, Roll(5));
    Put(plan + 0x40, Roll(5));
    for (uint32_t i = 0x44; i < 0x48; ++i) SetMemory(plan + i, uint8_t(From(0, 5) - 1));
  } else {
    return false;
  }
  return true;
}

}  // namespace sf3::trace::offline
