// sf3 - moving a unit in battle, native (retail build).
//
// How a player's unit moves (seen in a battle and read in the code; docs/qol-ideas.md has more):
//   - The move state (update 821052B8) turns the stick or d-pad into a direction each frame and
//     hands it to the walk (AgentMove_Update 820F5D58). A press in a new direction turns the unit,
//     the next one steps. A step goes ahead only if AgentMove_IsReachableAt finds the reachable flag
//     on the new tile; AgentMove_TryMove slides along the range's edge, and AgentMove_CollectBlocks
//     lists the walls (taken or too steep tiles) around the unit.
//   - The grid is set up for the walking unit by MoveGrid_MarkEnemies (enemies taken, zone of
//     control around them) and MoveGrid_SetupRange (tiles in range, costs, every other unit taken,
//     reachable tiles from the start). Costs pass through allies; reach does not: allies block.
//   - MoveRange_Show draws the reachable tiles in the unit's side's colour.
//   - The AI's walk (8210A848) feeds the same AgentMove_Update a direction to the next path tile.
//
// The grid (0x1D0 bytes) is described in sf3_movegrid.cpp. A unit (0x310 bytes) is described in
// sf3_units.cpp: +10 its position, +30 0 while on the map, +44 side, +4C tile (row, column bytes).
// The battle's objects (825E1FC4): +10 the terrain, +20 the tile highlight, +24 the grid, +3C a list
// of the units on the map (+8 count, +1C pointers), +58 the unit array (+8 count, +C first).
// A list of tiles for the walk (AgentMove_CollectBlocks): +8 entries of 8 bytes (row, column, 0,
// a float 0), +C count, +10 capacity.
//
// SF3_NATIVE_BATTLEMOVE=off runs the recompiled originals. =check runs the originals and, for every
// call the game makes, runs the native version too and compares the memory each one writes (and,
// for MoveRange_Show, the highlight call it makes).

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <bit>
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

#define SF3_MOVE(name, symbol, result, output)                  \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/battlemove_sites.h"
#undef SF3_MOVE

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820F8BB8)  // MoveGrid_SpreadRange
SF3_GUEST(sub_820F8F08)  // MoveGrid_SpreadReach
SF3_GUEST(sub_820F9268)  // MoveGrid_SpreadDistance
SF3_GUEST(sub_820F9538)  // MoveGrid_SpreadBossDistance
SF3_GUEST(sub_82120890)  // UnitArray_UpdateTiles: every unit's tile from its position
SF3_GUEST(sub_8211CCC8)  // BattleUnit_IsAlly
SF3_GUEST(sub_8211CD10)  // BattleUnit_IsEnemy
SF3_GUEST(sub_8211ED08)  // BattleUnit_BaseMove
SF3_GUEST(sub_8211EE08)  // BattleUnit_HasCondition
SF3_GUEST(sub_8211F088)  // BattleUnit_IsDown
SF3_GUEST(sub_8211F200)  // (climbs freely)
SF3_GUEST(sub_8211F460)  // BattleUnit_AttackRange
SF3_GUEST(sub_8211FAC0)  // (moves freely: the AI's climb limit 10)
SF3_GUEST(sub_8211FB40)  // BattleUnit_IsBoss
SF3_GUEST(sub_8211FD60)  // BattleUnit_Move
SF3_GUEST(sub_8211FDB0)  // BattleUnit_Jump
SF3_GUEST(sub_8211FF78)  // BattleUnit_MoveOr99
SF3_GUEST(sub_8217BFF0)  // TileHighlight_Set(highlight, count, 0, colour, tiles)
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }

constexpr uint32_t kBattle = 0x825E1FC4;
constexpr uint32_t kWalk = 0x825E201C;     // +10 the unit walking now, +20 its position
constexpr uint32_t kZero = 0x825E7F40;     // a vector of zeros
constexpr uint32_t kZeroF = 0x82000CDC;    // the float 0
constexpr uint32_t kInputOwner = 0x825C0108;

uint32_t Battle(const u8* base) { return Load32(base, kBattle); }
uint32_t Terrain(const u8* base) { return Load32(base, Battle(base) + 0x10); }
uint32_t TheGrid(const u8* base) { return Load32(base, Battle(base) + 0x24); }

// The FPU as the recompiled code does it: single results are doubles rounded to float.
float F(double v) { return float(v); }
int32_t Fctiwz(double v) {
  if (std::isnan(v)) return std::numeric_limits<int32_t>::min();
  if (v >= 2147483648.0) return std::numeric_limits<int32_t>::max();
  if (v < -2147483648.0) return std::numeric_limits<int32_t>::min();
  return int32_t(v);
}
double Fsel(double test, double a, double b) { return test >= 0.0 ? a : b; }

// ------------------------------------------------------------------------------------------------
// Terrain
// ------------------------------------------------------------------------------------------------

uint32_t TileAt(const u8* base, uint32_t map, int32_t row, int32_t col) {
  if (row < 0 || col < 0 || row >= LoadS32(base, map) || col >= LoadS32(base, map + 4)) return 0;
  return map + (uint32_t(row) * 0x28 + uint32_t(col) + 0x12) * 2;
}

// (terrain, row, column, out): the tile's centre; y is its height times the height scale.
void Native_Terrain_TileToWorld(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32, out = ctx.r6.u32;
  const int32_t row = S32(ctx.r4.u64), col = S32(ctx.r5.u64);
  const double half = std::bit_cast<double>(Load64(base, 0x82001680));  // 0.5
  const double r = double(F(double(row))) + half, c = double(F(double(col))) + half;
  StoreF32(base, out, F(std::fma(r, double(LoadF32(base, map + 8)), double(LoadF32(base, map + 0x14)))));
  StoreF32(base, out + 8, F(std::fma(c, double(LoadF32(base, map + 0xC)), double(LoadF32(base, map + 0x18)))));
  const int32_t height = LoadS8(base, map + (uint32_t(row) * 40 + uint32_t(col)) * 2 + 37);
  StoreF32(base, out + 4, F(double(F(double(height))) * double(LoadF32(base, map + 0x10))));
}

// A position's row and column: (x - corner) / tile size, rounded down (floor) or toward zero.
double Axis(const u8* base, uint32_t map, uint32_t pos, bool z) {
  const double p = LoadF32(base, pos + (z ? 8 : 0)), corner = LoadF32(base, map + (z ? 0x18 : 0x14));
  return double(F(double(F(p - corner)) / double(LoadF32(base, map + (z ? 0xC : 8)))));
}
int32_t AxisFloor(const u8* base, uint32_t map, uint32_t pos, bool z) {
  return Fctiwz(double(F(std::floor(Axis(base, map, pos, z)))));
}
bool InMap(const u8* base, uint32_t map, int32_t row, int32_t col) {
  return row >= 0 && row < LoadS32(base, map) && col >= 0 && col < LoadS32(base, map + 4);
}
// (terrain, position, out row, out column), as ints; whether the tile is on the map.
void Native_Terrain_WorldToTile(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32, pos = ctx.r4.u32;
  const int32_t row = AxisFloor(base, map, pos, false);
  Store32(base, ctx.r5.u32, uint32_t(row));
  const int32_t col = AxisFloor(base, map, pos, true);
  Store32(base, ctx.r6.u32, uint32_t(col));
  Ret(ctx, InMap(base, map, row, col));
}
// The same as bytes.
void Native_Terrain_WorldToTileFloor(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32, pos = ctx.r4.u32;
  Store8(base, ctx.r5.u32, uint8_t(AxisFloor(base, map, pos, false)));
  Store8(base, ctx.r6.u32, uint8_t(AxisFloor(base, map, pos, true)));
  Ret(ctx, InMap(base, map, LoadS8(base, ctx.r5.u32), LoadS8(base, ctx.r6.u32)));
}
// Rounded toward zero, as bytes.
void TileTrunc(u8* base, uint32_t map, uint32_t pos, uint32_t row_out, uint32_t col_out) {
  Store8(base, row_out, uint8_t(Fctiwz(Axis(base, map, pos, false))));
  Store8(base, col_out, uint8_t(Fctiwz(Axis(base, map, pos, true))));
}
void Native_Terrain_WorldToTileTrunc(PPCContext& ctx, u8* base) {
  const uint32_t map = ctx.r3.u32;
  TileTrunc(base, map, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32);
  Ret(ctx, InMap(base, map, LoadS8(base, ctx.r5.u32), LoadS8(base, ctx.r6.u32)));
}

// ------------------------------------------------------------------------------------------------
// The grid for one unit
// ------------------------------------------------------------------------------------------------

uint32_t Cell(const u8* base, uint32_t grid, int32_t row, int32_t col, bool eight) {
  const int32_t cols = LoadS32(base, grid + 8);
  if (col < 0 || col >= cols || row < 0 || row >= LoadS32(base, grid + 4)) return 0;
  return Load32(base, grid + (eight ? 0xC : 0x10)) + (uint32_t(cols) * uint32_t(row) + uint32_t(col)) * (eight ? 8 : 4);
}
uint32_t Cell8(const u8* base, uint32_t grid, int32_t row, int32_t col) { return Cell(base, grid, row, col, true); }
uint32_t Cell4(const u8* base, uint32_t grid, int32_t row, int32_t col) { return Cell(base, grid, row, col, false); }
void SetFlags(u8* base, uint32_t cell, uint8_t flags) {
  if (cell != 0) Store8(base, cell + 3, uint8_t(Load8(base, cell + 3) | flags));
}
bool SameTile(const u8* base, uint32_t a, uint32_t b) {
  return LoadS8(base, a) == LoadS8(base, b) && LoadS8(base, a + 1) == LoadS8(base, b + 1);
}
// Climbing costs nothing for a unit with condition 0x54 or 8211F200.
bool ClimbsFreely(PPCContext& ctx, u8* base, uint32_t unit) {
  return Call(sub_8211EE08, ctx, base, unit, 84) != 0 || Call(sub_8211F200, ctx, base, unit) != 0;
}

// (grid, unit, position): clears the grid, marks the units that are not the unit's allies as taken,
// and adds zone-of-control cost to the free, level, walkable tiles next to its enemies.
void Native_MoveGrid_MarkEnemies(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, unit = ctx.r4.u32, pos = ctx.r5.u32;
  Frame frame(ctx, base, 208);
  const uint32_t here = frame.At(80);  // the unit's tile, (row, column)
  const uint32_t battle = Battle(base), units = Load32(base, battle + 0x58), map = Load32(base, battle + 0x10),
                 list = Load32(base, battle + 0x3C);
  Call(sub_82120890, ctx, base, units);
  TileTrunc(base, map, pos, here, here + 1);
  for (const auto [at, size] : {std::pair{0xCu, 8u}, std::pair{0x10u, 4u}}) {
    const uint32_t cells = Load32(base, grid + at);
    if (cells != 0) std::memset(base + cells, 0, size_t(Load32(base, grid + 8) * Load32(base, grid + 4) * size));
  }
  const uint32_t end = list + 0x1C + Load32(base, list + 8) * 4;
  for (uint32_t p = list + 0x1C; p < end; p += 4) {
    const uint32_t other = Load32(base, p);
    if (Load32(base, other + 0x30) != 0 || other == unit) continue;
    if (Call(sub_8211CCC8, ctx, base, unit, other) != 0) continue;
    if (SameTile(base, here, other + 0x4C)) continue;
    SetFlags(base, Cell8(base, grid, LoadS8(base, other + 0x4C), LoadS8(base, other + 0x4D)), 0x20);
  }
  const uint32_t first = Load32(base, units + 0xC), last = first + Load32(base, units + 8) * 0x310;
  for (uint32_t enemy = first; enemy < last; enemy += 0x310) {
    if (Load32(base, enemy + 0x30) != 0 || enemy == unit) continue;
    if (Call(sub_8211CD10, ctx, base, unit, enemy) == 0) continue;
    // 2 for a slow melee unit (base move 4 or less, attack range exactly 1 to 1), else 1; one less
    // when it is down.
    int32_t cost = 1;
    if (S32(Call(sub_8211ED08, ctx, base, enemy)) <= 4) {
      const uint32_t range = uint32_t(Call(sub_8211F460, ctx, base, enemy));
      if (Load8(base, range) == 1) {
        const uint32_t range2 = uint32_t(Call(sub_8211F460, ctx, base, enemy));
        if (Load8(base, range2 + 1) == 1) cost = 2;
      }
    }
    if (Call(sub_8211F088, ctx, base, enemy) != 0) --cost;
    if (cost <= 0) continue;
    const int32_t row = LoadS8(base, enemy + 0x4C), col = LoadS8(base, enemy + 0x4D);
    const uint32_t its_tile = TileAt(base, map, row, col);
    if (its_tile == 0) continue;
    // Up, down, left, right (the order the original's list has).
    const int32_t around[4][2] = {{int8_t(row - 1), col}, {int8_t(row + 1), col}, {row, int8_t(col - 1)}, {row, int8_t(col + 1)}};
    for (const auto& p : around) {
      if (p[0] == LoadS8(base, here) && p[1] == LoadS8(base, here + 1)) continue;
      const uint32_t tile = TileAt(base, map, p[0], p[1]), c8 = Cell8(base, grid, p[0], p[1]), c4 = Cell4(base, grid, p[0], p[1]);
      if (tile == 0 || c8 == 0 || c4 == 0) continue;
      if (!(Load8(base, tile) & 0x40) || Load8(base, tile + 1) != Load8(base, its_tile + 1)) continue;
      if (Load8(base, c8 + 3) & 0x20) continue;
      uint8_t extra = uint8_t(Load8(base, c4 + 1) + cost), flags = Load8(base, c4 + 2);
      Store8(base, c4 + 1, extra);
      if (!(flags & 0x80)) {
        flags |= 0x80;
      } else {
        if (flags & 0x40) continue;
        Store8(base, c4 + 1, uint8_t(extra + 1));
        flags |= 0x40;
      }
      Store8(base, c4 + 2, flags);
    }
  }
}

// (grid, unit, position, far, any tile): the tiles in range and their costs, then every other unit
// taken and the reachable tiles from the start. far: the move is 99 (the AI's long plans); any tile:
// 0 limits the range to cells already marked 0x20 in their 4-byte half.
void Native_MoveGrid_SetupRange(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, unit = ctx.r4.u32, pos = ctx.r5.u32;
  const bool far = S32(ctx.r6.u64) != 0, any_tile = S32(ctx.r7.u64) != 0;
  Frame frame(ctx, base, 208);
  const uint32_t here = frame.At(80);
  const uint32_t map = Terrain(base), list = Load32(base, Battle(base) + 0x3C);
  const int32_t move = S32(Call(far ? sub_8211FF78 : sub_8211FD60, ctx, base, unit));
  TileTrunc(base, map, pos, here, here + 1);
  const int32_t row = LoadS8(base, here), col = LoadS8(base, here + 1);
  // The area: the move around the tile, within the map.
  Store8(base, grid + 0x15, uint8_t(row - move));
  Store8(base, grid + 0x14, uint8_t(col - move));
  Store8(base, grid + 0x17, uint8_t(row + move));
  Store8(base, grid + 0x16, uint8_t(col + move));
  const int32_t lo[2] = {0, 0}, hi[2] = {int8_t(LoadS32(base, map + 4) - 1), int8_t(LoadS32(base, map) - 1)};
  for (int i = 0; i < 2; ++i) {
    Store8(base, grid + 0x14 + i, uint8_t(std::max<int32_t>(LoadS8(base, grid + 0x14 + i), lo[i])));
    Store8(base, grid + 0x16 + i, uint8_t(std::min<int32_t>(LoadS8(base, grid + 0x16 + i), hi[i])));
  }
  const uint32_t start8 = Cell8(base, grid, row, col), start4 = Cell4(base, grid, row, col);
  if (start8 == 0 || start4 == 0) return;
  for (int32_t r = LoadS8(base, grid + 0x15); r <= LoadS8(base, grid + 0x17); ++r) {
    for (int32_t c = LoadS8(base, grid + 0x14); c <= LoadS8(base, grid + 0x16); ++c) {
      const uint32_t tile = TileAt(base, map, r, c), c8 = Cell8(base, grid, r, c), c4 = Cell4(base, grid, r, c);
      if (tile == 0 || c8 == 0 || c4 == 0 || !(Load8(base, tile) & 0x80) || (Load8(base, c8 + 3) & 0x20)) continue;
      if (!any_tile && !(Load8(base, c4 + 2) & 0x20)) continue;
      if (std::abs(row - r) + std::abs(col - c) > move) continue;
      Store8(base, c4 + 2, uint8_t(Load8(base, c4 + 2) | 0x10));
    }
  }
  Store8(base, start4, 1);
  Store32(base, grid + 0x1BC, uint32_t(S32(Call(sub_8211FDB0, ctx, base, unit)) + 1));
  Store32(base, grid + 0x1C0, uint32_t(move + 2));
  Store32(base, grid + 0x1C4, ClimbsFreely(ctx, base, unit) ? 0 : 1);
  while (Call(sub_820F8BB8, ctx, base, grid) != 0) {
  }
  const uint32_t end = list + 0x1C + Load32(base, list + 8) * 4;
  for (uint32_t p = list + 0x1C; p < end; p += 4) {
    const uint32_t other = Load32(base, p);
    if (Load32(base, other + 0x30) != 0 || other == unit || SameTile(base, here, other + 0x4C)) continue;
    SetFlags(base, Cell8(base, grid, LoadS8(base, other + 0x4C), LoadS8(base, other + 0x4D)), 0x20);
  }
  SetFlags(base, start8, 0x80);
  while (Call(sub_820F8F08, ctx, base, grid) != 0) {
  }
  // A boss planning far ahead may stop on any free tile in range.
  if (!far || Call(sub_8211FB40, ctx, base, unit) == 0) return;
  for (int32_t r = LoadS8(base, grid + 0x15); r <= LoadS8(base, grid + 0x17); ++r) {
    for (int32_t c = LoadS8(base, grid + 0x14); c <= LoadS8(base, grid + 0x16); ++c) {
      const uint32_t c8 = Cell8(base, grid, r, c), c4 = Cell4(base, grid, r, c);
      if (c8 == 0 || c4 == 0 || !(Load8(base, c4 + 2) & 0x10)) continue;
      const uint8_t flags = Load8(base, c8 + 3);
      if (!(flags & 0x80) && !(flags & 0x20)) Store8(base, c8 + 3, uint8_t(flags | 0x90));
    }
  }
}

// (grid, unit): the AI's distances from the unit's tile over the whole stage.
void Native_MoveGrid_SetupDistance(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, unit = ctx.r4.u32;
  Frame frame(ctx, base, 128);
  const uint32_t map = Terrain(base);
  const int32_t row = LoadS8(base, unit + 0x4C), col = LoadS8(base, unit + 0x4D);
  if (const uint32_t start = Cell8(base, grid, row, col)) {
    Store8(base, start, 1);
    Store8(base, start + 3, uint8_t(Load8(base, start + 3) | 0x48));
  }
  Store32(base, grid + 0x1B8, uint32_t(row));
  Store32(base, grid + 0x1B4, uint32_t(col));
  Store8(base, grid + 0x15, 0);
  Store8(base, grid + 0x14, 0);
  Store8(base, grid + 0x17, uint8_t(Load32(base, map) - 1));
  Store8(base, grid + 0x16, uint8_t(Load32(base, map + 4) - 1));
  Store32(base, grid + 0x1C4, ClimbsFreely(ctx, base, unit) ? 0 : 1);
  Store32(base, grid + 0x1BC, Call(sub_8211FAC0, ctx, base, unit) != 0 ? 10u : uint32_t(S32(Call(sub_8211FDB0, ctx, base, unit)) + 1));
  while (Call(sub_820F9268, ctx, base, grid) != 0) {
  }
  if (Call(sub_8211FB40, ctx, base, unit) != 0) {
    for (int32_t r = LoadS8(base, grid + 0x15); r <= LoadS8(base, grid + 0x17); ++r) {
      for (int32_t c = LoadS8(base, grid + 0x14); c <= LoadS8(base, grid + 0x16); ++c) {
        const uint32_t c8 = Cell8(base, grid, r, c);
        if (c8 == 0 || !(Load8(base, c8 + 3) & 0x80) || Load8(base, c8) != 0) continue;
        Store8(base, c8, 2);
        Store8(base, c8 + 3, uint8_t(Load8(base, c8 + 3) | 0x48));
      }
    }
  }
  while (Call(sub_820F9538, ctx, base, grid) != 0) {
  }
}

// (unit): sets the grid up for the unit and highlights its reachable tiles within 14 of it (at most
// 500): green for side 1, red for side 2, yellow for the others. While the unit walks, from where it
// is now.
void Native_MoveRange_Show(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32;
  Frame frame(ctx, base, 1216);
  const uint32_t here = frame.At(80), pos = frame.At(96), tiles = frame.At(112);
  const uint32_t walk = Load32(base, kWalk), battle = Battle(base), grid = Load32(base, battle + 0x24),
                 highlight = Load32(base, battle + 0x20);
  if (unit == Load32(base, walk + 0x10)) {
    std::memcpy(base + pos, base + walk + 0x20, 16);
    TileTrunc(base, Load32(base, battle + 0x10), walk + 0x20, here, here + 1);
  } else {
    std::memcpy(base + pos, base + unit + 0x10, 16);
    std::memcpy(base + here, base + unit + 0x4C, 4);
  }
  Call(sub_820F9BE0, ctx, base, grid, unit, pos);
  Call(sub_820F9F28, ctx, base, grid, unit, pos, 0, 1);
  const int32_t row = LoadS8(base, here), col = LoadS8(base, here + 1);
  uint32_t count = 0;
  for (int32_t r = int8_t(row - 14); r <= int8_t(row + 14) && count < 500; ++r) {
    for (int32_t c = int8_t(col - 14); c <= int8_t(col + 14) && count < 500; ++c) {
      const uint32_t c8 = Cell8(base, grid, r, c);
      if (c8 == 0 || !(Load8(base, c8 + 3) & 0x80)) continue;
      Store8(base, tiles + count * 2, uint8_t(r));
      Store8(base, tiles + count * 2 + 1, uint8_t(c));
      ++count;
    }
  }
  const int32_t side = LoadS32(base, unit + 0x44);
  const uint32_t colour = side == 1 ? 0x7F00FF00u : side == 2 ? 0x7FFF0000u : 0x7FFFFF00u;
  Call(sub_8217BFF0, ctx, base, highlight, count, 0, colour, tiles);
}

// ------------------------------------------------------------------------------------------------
// The walk
// ------------------------------------------------------------------------------------------------

struct Vec {
  float v[4];
};
Vec LoadVec(const u8* base, uint32_t a) {
  return {{LoadF32(base, a), LoadF32(base, a + 4), LoadF32(base, a + 8), LoadF32(base, a + 12)}};
}
void StoreVec(u8* base, uint32_t a, const Vec& v) {
  for (int i = 0; i < 4; ++i) StoreF32(base, a + 4 * i, v.v[i]);
}

// The position's tile is reachable in the grid.
bool ReachableAt(const u8* base, uint32_t pos) {
  const uint32_t map = Terrain(base);
  const int32_t row = AxisFloor(base, map, pos, false), col = AxisFloor(base, map, pos, true);
  const uint32_t c8 = Cell8(base, TheGrid(base), row, col);
  return c8 != 0 && (Load8(base, c8 + 3) & 0x80);
}
void Native_AgentMove_IsReachableAt(PPCContext& ctx, u8* base) { Ret(ctx, ReachableAt(base, ctx.r4.u32)); }

// (agent, position, delta, out): out is position + delta if that tile is reachable, else the
// position; a delta along both axes is tried one axis at a time, the larger first, so the unit
// slides along the edge. Returns whether all of it was taken. sp is the caller's stack pointer: the
// original keeps the new position on its stack, and its w is whatever that stack held.
// lvx/stvx: a 16-byte copy between 16-byte aligned addresses.
void CopyVec(u8* base, uint32_t to, uint32_t from) { std::memmove(base + (to & ~15u), base + (from & ~15u), 16); }

bool TryMove(u8* base, uint32_t sp, uint32_t pos_at, const Vec& delta, uint32_t out) {
  const uint32_t frame = sp - 208, sum_at = frame + 80;
  const float zero = LoadF32(base, kZeroF);
  const bool one_axis = delta.v[1] == zero && (delta.v[0] == zero || delta.v[2] == zero);
  if (one_axis) {
    // The sum is kept at frame+80 (x, y, z; +92 keeps what the stack held).
    for (int i = 0; i < 3; ++i) StoreF32(base, sum_at + 4 * i, F(double(LoadF32(base, pos_at + 4 * i)) + double(delta.v[i])));
    const bool took = ReachableAt(base, sum_at);
    CopyVec(base, out, took ? sum_at : pos_at);
    return took;
  }
  Vec x_only = LoadVec(base, kZero), z_only = LoadVec(base, kZero);
  x_only.v[0] = delta.v[0];
  z_only.v[2] = delta.v[2];
  for (int i = 0; i < 3; ++i) StoreF32(base, sum_at + 4 * i, F(double(LoadF32(base, pos_at + 4 * i)) + double(delta.v[i])));
  const double x = x_only.v[0], z = z_only.v[2];
  const double ax = Fsel(x, x, -x), az = Fsel(z, z, -z);
  // The larger axis first (NaN: z both times, as the original's compares fall).
  const Vec first = ax > az ? x_only : z_only, second = ax <= az ? x_only : z_only;
  StoreVec(base, frame + 96, x_only);
  StoreVec(base, frame + 112, z_only);
  StoreVec(base, frame + 128, first);
  StoreVec(base, frame + 144, second);
  const bool took_first = TryMove(base, frame, pos_at, first, out);
  const bool took_second = TryMove(base, frame, out, second, out);
  return took_first && took_second;
}
void Native_AgentMove_TryMove(PPCContext& ctx, u8* base) {
  Ret(ctx, TryMove(base, ctx.r1.u32, ctx.r4.u32, LoadVec(base, ctx.r5.u32), ctx.r6.u32));
}

void Append(u8* base, uint32_t list, int32_t row, int32_t col) {
  const uint32_t count = Load32(base, list + 0xC);
  if (S32(count) >= LoadS32(base, list + 0x10)) return;
  const uint32_t at = Load32(base, list + 8) + count * 8;
  Store8(base, at, uint8_t(row));
  Store8(base, at + 1, uint8_t(col));
  Store16(base, at + 2, 0);
  Store32(base, at + 4, Load32(base, kZeroF));
  Store32(base, list + 0xC, count + 1);
}
// (agent, area (row, column, row, column), ledges, walls): over the area, tiles taken or off the
// grid and tiles higher or lower than the unit's jump are walls; other height changes are ledges.
// Returns whether it found any of either.
void Native_AgentMove_CollectBlocks(PPCContext& ctx, u8* base) {
  const uint32_t agent = ctx.r3.u32, area = ctx.r4.u32, ledges = ctx.r5.u32, walls = ctx.r6.u32;
  Frame frame(ctx, base, 224);
  const uint32_t map = Terrain(base), grid = TheGrid(base);
  bool found = false;
  for (int32_t r = LoadS8(base, area); r <= LoadS8(base, area + 2); ++r) {
    for (int32_t c = LoadS8(base, area + 1); c <= LoadS8(base, area + 3); ++c) {
      const uint32_t c8 = Cell8(base, grid, r, c);
      if (c8 == 0 || (Load8(base, c8 + 3) & 0x20)) {
        found = true;
        Append(base, walls, r, c);
        continue;
      }
      const int32_t height = LoadS8(base, map + uint32_t(r * 40 + c) * 2 + 37), now = LoadS32(base, agent + 0x7C);
      if (height == now) continue;
      found = true;
      const int32_t step = std::abs(height - now);
      if (step > S32(Call(sub_8211FDB0, ctx, base, Load32(base, agent + 4))))
        Append(base, walls, r, c);
      else
        Append(base, ledges, r, c);
    }
  }
  Ret(ctx, found);
}

// ------------------------------------------------------------------------------------------------
// The pad
// ------------------------------------------------------------------------------------------------

// The input is held by another owner (a menu): reads give nothing.
bool InputBlocked(const u8* base, uint32_t input) {
  const uint32_t owner = Load32(base, input + 0x120), reader = Load32(base, input + 0x128);
  return owner != 0 && reader != owner && reader != Load32(base, kInputOwner);
}
// (out, input, out moving): the stick as a vector, and whether it is off centre.
void Native_Input_StickDirection(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, input = ctx.r4.u32, moving = ctx.r5.u32;
  if (InputBlocked(base, input)) {
    const float zero = LoadF32(base, kZeroF);
    if (moving != 0) Store32(base, moving, 0);
    StoreVec(base, out & ~15u, {{zero, zero, zero, zero}});
    return;
  }
  if (moving != 0) {
    const float zero = LoadF32(base, kZeroF);
    const Vec v = LoadVec(base, input);
    Store32(base, moving, !(v.v[0] == zero && v.v[1] == zero && v.v[2] == zero));
  }
  CopyVec(base, out, input);
}

// ================================================================================================
// Check (SF3_NATIVE_BATTLEMOVE=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Result { Int, Void };
enum class Output { None, Vec12, Vec16, TileInts, TileBytes, Grid, Highlight, Lists, Stick };
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_MOVE(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/battlemove_sites.h"
};
#undef SF3_MOVE
#define SF3_MOVE(name, symbol, result, output) kMove_##name,
enum FunctionIndex {
#include "sites/retail/battlemove_sites.h"
  kMoveCount
};
#undef SF3_MOVE

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_BATTLEMOVE");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 battlemove] moving units: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_BATTLEMOVE=check)"
                                    : "recompiled originals (SF3_NATIVE_BATTLEMOVE=off)");
    return m;
  }();
  return mode;
}
enum class Side { kNone, kOriginal, kNative };
thread_local Side t_side = Side::kNone;

// The highlight calls MoveRange_Show makes, recorded while it is checked: the native run's is
// recorded instead of made, the original's is recorded and made.
struct HighlightCall {
  uint32_t highlight, count, r5, colour;
  std::vector<u8> tiles;
  bool operator==(const HighlightCall&) const = default;
};
thread_local bool t_record = false;
thread_local std::vector<HighlightCall> t_calls;

struct Range {
  uint32_t at, size;
};
std::atomic<uint32_t> g_calls[kMoveCount];
std::atomic<int> g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 battlemove] {} differs: {}", name, what);
}

uint32_t CellCount(const u8* base, uint32_t grid) {
  return std::min<uint32_t>(Load32(base, grid + 4) * Load32(base, grid + 8), 0x40000);
}
void AddGrid(std::vector<Range>& out, const u8* base, uint32_t grid) {
  if (grid == 0) return;
  out.push_back({grid, 0x1D0});
  out.push_back({Load32(base, grid + 0xC), CellCount(base, grid) * 8});
  out.push_back({Load32(base, grid + 0x10), CellCount(base, grid) * 4});
}
void AddUnits(std::vector<Range>& out, const u8* base) {
  const uint32_t battle = Battle(base);
  if (battle == 0) return;
  const uint32_t units = Load32(base, battle + 0x58);
  if (units == 0) return;
  out.push_back({Load32(base, units + 0xC), std::min<uint32_t>(Load32(base, units + 8), 256) * 0x310});
}
void AddList(std::vector<Range>& out, const u8* base, uint32_t list) {
  out.push_back({list + 8, 0xC});
  out.push_back({Load32(base, list + 8), uint32_t(std::clamp(LoadS32(base, list + 0x10), 0, 4096)) * 8});
}

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  std::vector<Range> out;
  switch (f.output) {
    case Output::None: break;
    case Output::Vec12: out = {{ctx.r6.u32, 12}}; break;
    case Output::Vec16: out = {{ctx.r6.u32 & ~15u, 16}}; break;
    case Output::TileInts: out = {{ctx.r5.u32, 4}, {ctx.r6.u32, 4}}; break;
    case Output::TileBytes: out = {{ctx.r5.u32, 1}, {ctx.r6.u32, 1}}; break;
    case Output::Grid:
      AddGrid(out, base, ctx.r3.u32);
      AddUnits(out, base);
      break;
    case Output::Highlight:
      AddGrid(out, base, TheGrid(base));
      AddUnits(out, base);
      break;
    case Output::Lists:
      AddList(out, base, ctx.r5.u32);
      AddList(out, base, ctx.r6.u32);
      break;
    case Output::Stick: out = {{ctx.r3.u32 & ~15u, 16}, {ctx.r5.u32, 4}}; break;
  }
  std::erase_if(out, [](const Range& r) { return r.at < 0x10000 || r.size == 0; });
  return out;
}

void Compare(const Function& f, PPCContext& ctx, u8* base) {
  const std::vector<Range> ranges = OutputsOf(f, ctx, base);
  const bool highlight = f.output == Output::Highlight;
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_record = highlight;
  t_calls.clear();
  t_side = Side::kNative;
  f.native(ctx, base);
  const std::vector<HighlightCall> native_calls = t_calls;
  const uint32_t n3 = ctx.r3.u32, sp = ctx.r1.u32;
  for (const Range& r : ranges) native.insert(native.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data();
  for (const Range& r : ranges) {
    std::memcpy(base + r.at, from, r.size);
    from += r.size;
  }
  ctx = args;
  t_calls.clear();
  t_side = Side::kOriginal;
  f.original(ctx, base);
  t_side = Side::kNone;
  t_record = false;
  if (f.result == Result::Int && ctx.r3.u32 != n3) Fail(f.name, std::format("r3 is {:08X}, native {:08X}", ctx.r3.u32, n3));
  if (sp != args.r1.u32) Fail(f.name, "the stack pointer moved");
  if (highlight && t_calls != native_calls) {
    const auto Describe = [](const std::vector<HighlightCall>& calls) {
      return calls.empty() ? std::string("none")
                           : std::format("{} tiles, colour {:08X}", calls.back().count, calls.back().colour);
    };
    Fail(f.name, std::format("highlight call: {}, native {}", Describe(t_calls), Describe(native_calls)));
  }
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

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  Compare(f, ctx, base);
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 battlemove] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 battlemove] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

namespace {
void Run(uint32_t index, GuestFn original, NativeFn native, PPCContext& ctx, u8* base) {
  const Mode mode = GetMode();
  if (mode == Mode::kOff) return original(ctx, base);
  if (mode == Mode::kCheck) return Checked(index, ctx, base);
  static std::atomic<bool> called[kMoveCount];
  if (!called[index].exchange(true)) REXLOG_INFO("[sf3 battlemove] first call: {}", kFunctions[index].name);
  native(ctx, base);
}
}  // namespace

// After the range is set up for a unit, the walk-through-allies option may open the allies' tiles
// (src/hooks/sf3_battleqol.cpp). It runs after the original or native version alike, so the check
// still compares the game's own result.
void Sf3AfterSetupRange(PPCContext& ctx, u8* base, uint32_t grid, uint32_t unit, int32_t far);

#define SF3_MOVE(name, symbol, result, output)                                             \
  REX_HOOK_RAW(symbol) {                                                                   \
    const uint32_t r3 = ctx.r3.u32, r4 = ctx.r4.u32;                                       \
    const int32_t r6 = int32_t(ctx.r6.u32);                                                \
    Run(kMove_##name, __imp__##symbol, Native_##name, ctx, base);                          \
    if (kMove_##name == kMove_MoveGrid_SetupRange) Sf3AfterSetupRange(ctx, base, r3, r4, r6); \
  }
#include "sites/retail/battlemove_sites.h"

// The tile highlight: recorded while MoveRange_Show is checked (see HighlightCall).
extern "C" void __imp__sub_8217BFF0(PPCContext& __restrict, u8*);
REX_HOOK_RAW(sub_8217BFF0) {
  if (t_record && t_side != Side::kNone) {
    HighlightCall call{ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, {}};
    const uint32_t n = std::min<uint32_t>(ctx.r4.u32, 500) * 2;
    call.tiles.assign(base + ctx.r7.u32, base + ctx.r7.u32 + n);
    t_calls.push_back(std::move(call));
    if (t_side == Side::kNative) return;
  }
  __imp__sub_8217BFF0(ctx, base);
}

#endif  // SF3_RETAIL
