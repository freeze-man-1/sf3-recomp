// sf3 - the battle's movement grid, native (retail build).
//
// A movement grid (0x1D0 bytes) covers the battle stage: +4 rows, +8 columns, +C cells of 8 bytes
// (+0 cost, +1 tie-break, +3 flags: 0x80 reachable, 0x40 started from, 0x20 taken by another unit,
// 0x08 reached through a reachable cell), +10 cells of 4 bytes (+0 distance, +1 extra cost, +2
// flags: 0x80, 0x40, 0x10 in range, 0x20), +14..+17 the search area (first column, first row,
// last column, last row), +18 a path of up to 200 (row, column) steps, +1A8 its last step, +1AC
// its first, +1B4/+1B8 the target column and row, +1BC the highest step a unit can climb (jump + 1),
// +1C0 the distance limit (move + 2), +1C4 climbing costs extra.
//
// SF3_NATIVE_MOVEGRID=off runs the recompiled originals. =check runs the originals, and
//   - on the first search, runs every search on copies of that grid with random cells
//     (SF3_MOVEGRID_TEST_SEED),
//   - for every call the game makes, runs the native version too and compares.

#ifdef SF3_RETAIL

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

#define SF3_GRID(name, symbol, result, output)                  \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/movegrid_sites.h"
#undef SF3_GRID

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }

constexpr uint32_t kBattle = 0x825E1FC4;  // the battle's objects; +10 the stage's terrain
constexpr uint32_t kSlots = 0x825E202C;

uint32_t Tile(const u8* base, uint32_t map, int32_t a, int32_t b) {
  if (a < 0 || b < 0 || a >= LoadS32(base, map) || b >= LoadS32(base, map + 4)) return 0;
  return map + (uint32_t(a) * 0x28 + uint32_t(b) + 0x12) * 2;
}
uint32_t Terrain(const u8* base) { return Load32(base, Load32(base, kBattle) + 0x10); }
int32_t Height(const u8* base, uint32_t tile) { return LoadS8(base, tile + 1); }

uint32_t Cell(const u8* base, uint32_t grid, int32_t row, int32_t col, bool eight) {
  const int32_t cols = LoadS32(base, grid + 8);
  if (col < 0 || col >= cols || row < 0 || row >= LoadS32(base, grid + 4)) return 0;
  return Load32(base, grid + (eight ? 0xC : 0x10)) + (uint32_t(cols) * uint32_t(row) + uint32_t(col)) * (eight ? 8 : 4);
}
uint32_t Cell8(const u8* base, uint32_t grid, int32_t row, int32_t col) { return Cell(base, grid, row, col, true); }
uint32_t Cell4(const u8* base, uint32_t grid, int32_t row, int32_t col) { return Cell(base, grid, row, col, false); }

void Native_Terrain_TileAt(PPCContext& ctx, u8* base) { Ret(ctx, Tile(base, ctx.r3.u32, S32(ctx.r4.u64), S32(ctx.r5.u64))); }
void Native_MoveGrid_Cell8(PPCContext& ctx, u8* base) { Ret(ctx, Cell8(base, ctx.r3.u32, S32(ctx.r4.u64), S32(ctx.r5.u64))); }
void Native_MoveGrid_Cell4(PPCContext& ctx, u8* base) { Ret(ctx, Cell4(base, ctx.r3.u32, S32(ctx.r4.u64), S32(ctx.r5.u64))); }
void Native_MoveGrid_Cell8At(PPCContext& ctx, u8* base) {
  Ret(ctx, Cell8(base, ctx.r3.u32, LoadS8(base, ctx.r4.u32), LoadS8(base, ctx.r4.u32 + 1)));
}
void Native_MoveGrid_Cell4At(PPCContext& ctx, u8* base) {
  Ret(ctx, Cell4(base, ctx.r3.u32, LoadS8(base, ctx.r4.u32), LoadS8(base, ctx.r4.u32 + 1)));
}
void Clear(u8* base, uint32_t grid, bool eight) {
  const uint32_t cells = Load32(base, grid + (eight ? 0xC : 0x10));
  if (cells == 0) return;
  std::memset(base + cells, 0, Load32(base, grid + 8) * Load32(base, grid + 4) * (eight ? 8 : 4));
}
void Native_MoveGrid_Clear8(PPCContext& ctx, u8* base) { Clear(base, ctx.r3.u32, true); }
void Native_MoveGrid_Clear4(PPCContext& ctx, u8* base) { Clear(base, ctx.r3.u32, false); }
// (grid, count, (row, column) bytes, flags): sets the flags on those cells.
void Native_MoveGrid_MarkTiles(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, end = ctx.r5.u32 + ctx.r4.u32 * 2;
  for (uint32_t p = ctx.r5.u32; p != end; p += 2) {
    const uint32_t cell = Cell8(base, grid, LoadS8(base, p), LoadS8(base, p + 1));
    if (cell != 0) Store8(base, cell + 3, uint8_t(Load8(base, cell + 3) | ctx.r6.u32));
  }
}
void Native_MoveGrid_PathNext(PPCContext& ctx, u8* base) {
  const uint32_t last = Load32(base, ctx.r3.u32 + 0x1A8);
  Ret(ctx, last == 0 || ctx.r4.u32 == last ? 0 : ctx.r4.u32 + 2);
}
void Native_MoveGrid_PathPrev(PPCContext& ctx, u8* base) {
  Ret(ctx, ctx.r4.u32 == Load32(base, ctx.r3.u32 + 0x1AC) ? 0 : ctx.r4.u32 - 2);
}

// The search area, column by column. Its bounds are read again after every cell, as the original
// does.
template <typename Visit>
bool ForArea(const u8* base, uint32_t grid, Visit visit) {
  bool changed = false;
  for (int32_t col = LoadS8(base, grid + 0x14); col <= LoadS8(base, grid + 0x16); ++col)
    for (int32_t row = LoadS8(base, grid + 0x15); row <= LoadS8(base, grid + 0x17); ++row) changed |= visit(row, col);
  return changed;
}
struct Pos {
  int32_t row, col;
};
// Up, right, down, left; the byte versions are what the passes keep on their stack.
std::array<Pos, 4> Around(int32_t row, int32_t col) { return {{{row - 1, col}, {row, col + 1}, {row + 1, col}, {row, col - 1}}}; }
std::array<Pos, 4> AroundBytes(int32_t row, int32_t col) {
  std::array<Pos, 4> out = Around(row, col);
  for (Pos& p : out) p = {int8_t(p.row), int8_t(p.col)};
  return out;
}
// The step from tile to next can be climbed (the difference in height is below the limit).
bool Climbable(int32_t step, int32_t limit) { return step < limit && step > -limit; }

// Distances within the unit's move: through cells in range (flag 0x10), 1 a step, plus the height
// climbed when that costs extra, plus the cell's extra cost; below the limit.
void Native_MoveGrid_SpreadRange(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, map = Terrain(base);
  Ret(ctx, ForArea(base, grid, [&](int32_t row, int32_t col) {
        const uint32_t tile = Tile(base, map, row, col), cell = Cell4(base, grid, row, col);
        if (tile == 0 || cell == 0 || !(Load8(base, cell + 2) & 0x10)) return false;
        const std::array<Pos, 4> around = Around(row, col);
        uint32_t tiles[4], cells[4];
        for (int i = 0; i < 4; ++i) tiles[i] = Tile(base, map, around[i].row, around[i].col);
        for (int i = 0; i < 4; ++i) cells[i] = Cell4(base, grid, around[i].row, around[i].col);
        int32_t best = 0xFF;
        for (int i = 0; i < 4; ++i) {
          if (tiles[i] == 0 || cells[i] == 0 || Load8(base, cells[i]) == 0) continue;
          const int32_t step = Height(base, tile) - Height(base, tiles[i]);
          if (!Climbable(step, LoadS32(base, grid + 0x1BC))) continue;
          int32_t cost = Load8(base, cells[i]) + 1;
          if (step > 0 && LoadS32(base, grid + 0x1C4) != 0) cost += step;
          cost += Load8(base, cells[i] + 1);
          if (cost >= LoadS32(base, grid + 0x1C0) || best <= cost) continue;
          best = cost;
        }
        const int32_t now = Load8(base, cell);
        if (now != 0 ? best >= now : best == 0xFF) return false;
        Store8(base, cell, uint8_t(best));
        return true;
      }));
}
// Reachable (0x80): a free cell in range next to a reachable free cell it can climb to.
void Native_MoveGrid_SpreadReach(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, map = Terrain(base);
  Ret(ctx, ForArea(base, grid, [&](int32_t row, int32_t col) {
        const uint32_t cell = Cell8(base, grid, row, col), tile = Tile(base, map, row, col), range = Cell4(base, grid, row, col);
        if (cell == 0 || tile == 0 || range == 0) return false;
        const uint8_t flags = Load8(base, cell + 3);
        if ((flags & 0x80) || (flags & 0x20) || Load8(base, range) == 0) return false;
        const std::array<Pos, 4> around = Around(row, col);
        uint32_t tiles[4], cells[4];
        for (int i = 0; i < 4; ++i) tiles[i] = Tile(base, map, around[i].row, around[i].col);
        for (int i = 0; i < 4; ++i) cells[i] = Cell8(base, grid, around[i].row, around[i].col);
        for (int i = 0; i < 4; ++i) {
          if (tiles[i] == 0 || cells[i] == 0) continue;
          const uint8_t f = Load8(base, cells[i] + 3);
          if (!(f & 0x80) || (f & 0x20)) continue;
          if (!Climbable(Height(base, tile) - Height(base, tiles[i]), LoadS32(base, grid + 0x1BC))) continue;
          Store8(base, cell + 3, uint8_t(Load8(base, cell + 3) | 0x80));
          return true;
        }
        return false;
      }));
}
// Distances from where the search started, over walkable tiles (0x40) and free cells; a step out of
// the reachable cells costs 10 more. A way through reachable cells is preferred.
void Native_MoveGrid_SpreadDistance(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, map = Terrain(base);
  Ret(ctx, ForArea(base, grid, [&](int32_t row, int32_t col) {
        const uint32_t tile = Tile(base, map, row, col), cell = Cell8(base, grid, row, col);
        if (tile == 0 || cell == 0 || !(Load8(base, tile) & 0x40) || (Load8(base, cell + 3) & 0x20)) return false;
        int32_t best = 0xFF, best_reachable = 0;
        for (const Pos& p : AroundBytes(row, col)) {
          const uint32_t next = Cell8(base, grid, p.row, p.col), next_tile = Tile(base, map, p.row, p.col);
          if (next_tile == 0 || next == 0 || Load8(base, next) == 0) continue;
          const int32_t step = Height(base, tile) - Height(base, next_tile);
          if (!Climbable(step, LoadS32(base, grid + 0x1BC))) continue;
          int32_t cost = Load8(base, next) + 1;
          if (step > 0 && LoadS32(base, grid + 0x1C4) != 0) cost += step;
          const bool reachable = Load8(base, next + 3) & 0x80;
          if (!(Load8(base, cell + 3) & 0x80) && reachable) cost += 10;
          const bool take = best == 0xFF || (best_reachable == 0 ? (reachable || best > cost) : (reachable && best > cost));
          if (!take) continue;
          best = cost;
          best_reachable = Load8(base, next + 3) >> 7;
        }
        if (best == 0xFF) return false;
        const int32_t now = Load8(base, cell);
        const bool through_reachable = (Load8(base, cell + 3) >> 3) & 1;
        if (now != 0) {
          if (!through_reachable && best_reachable != 0) {
          } else if (through_reachable && best_reachable == 0) {
            return false;
          } else if (!(now > best)) {
            return false;
          }
        }
        Store8(base, cell, uint8_t(best));
        Store8(base, cell + 3, uint8_t((Load8(base, cell + 3) & 0xF7) | 0x40 | (best_reachable << 3 & 8)));
        return true;
      }));
}
// The same for a boss: cells it started from (0x40) are not entered again and cost 20 more to step
// from.
void Native_MoveGrid_SpreadBossDistance(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, map = Terrain(base);
  Ret(ctx, ForArea(base, grid, [&](int32_t row, int32_t col) {
        const uint32_t tile = Tile(base, map, row, col), cell = Cell8(base, grid, row, col);
        if (tile == 0 || cell == 0 || !(Load8(base, tile) & 0x40) || (Load8(base, cell + 3) & 0x40)) return false;
        int32_t best = 0xFF;
        for (const Pos& p : AroundBytes(row, col)) {
          const uint32_t next = Cell8(base, grid, p.row, p.col), next_tile = Tile(base, map, p.row, p.col);
          if (next_tile == 0 || next == 0 || Load8(base, next) == 0) continue;
          const int32_t step = Height(base, tile) - Height(base, next_tile);
          if (!Climbable(step, LoadS32(base, grid + 0x1BC))) continue;
          int32_t cost = Load8(base, next) + 1;
          if (step > 0 && LoadS32(base, grid + 0x1C4) != 0) cost += step;
          if (Load8(base, next + 3) & 0x40) cost += 20;
          if (best > cost) best = cost;
        }
        const int32_t now = Load8(base, cell);
        if (now != 0 ? best >= now : best == 0xFF) return false;
        Store8(base, cell, uint8_t(best));
        return true;
      }));
}
// (grid, row, column, through taken cells): the way down the distances to the target, at most 200
// steps; the last step, or 0 if there is none.
void Native_MoveGrid_FindPath(PPCContext& ctx, u8* base) {
  const uint32_t grid = ctx.r3.u32, map = Terrain(base), path = grid + 0x18;
  const bool through_taken = S32(ctx.r6.u64) != 0;
  const int32_t target_col = LoadS32(base, grid + 0x1B4), target_row = LoadS32(base, grid + 0x1B8);
  Store32(base, grid + 0x1AC, path);
  Store32(base, grid + 0x1A8, 0);
  int32_t row = S32(ctx.r4.u64), col = S32(ctx.r5.u64);
  const uint32_t start = Cell8(base, grid, row, col);
  uint32_t tile = Tile(base, map, row, col);
  if (tile == 0 || start == 0 || Load8(base, start) == 0) return Ret(ctx, 0);
  Store8(base, path + 1, uint8_t(col));
  Store8(base, path, uint8_t(row));
  if (row == target_row && col == target_col) {
    Store32(base, grid + 0x1A8, path);
    return Ret(ctx, path);
  }
  int32_t cost = Load8(base, start), steps = 1;
  uint32_t write = path + 2;
  do {
    const std::array<Pos, 4> around = {{{int8_t(row - 1), int8_t(col)},
                                        {int8_t(row + 1), int8_t(col)},
                                        {int8_t(row), int8_t(col - 1)},
                                        {int8_t(row), int8_t(col + 1)}}};
    int32_t best_step = 0x7FFFFFFF, best_tie = 0x7FFFFFFF, best_reachable = 0, best_cost = 0xFF, best = -1;
    for (int i = 0; i < 4; ++i) {
      const Pos p = around[i];
      const uint32_t next = Cell8(base, grid, p.row, p.col), next_tile = Tile(base, map, p.row, p.col);
      if (next == 0 || next_tile == 0) continue;
      const int32_t next_cost = Load8(base, next);
      const bool open = next_cost != 0 && ((Load8(base, next + 3) & 0x40) || through_taken);
      if (!open && !(p.col == target_col && p.row == target_row)) continue;
      const int32_t step = std::abs(Height(base, tile) - Height(base, next_tile));
      if (step >= LoadS32(base, grid + 0x1BC) || !(cost > next_cost)) continue;
      const int32_t reachable = Load8(base, next + 3) >> 7, tie = Load8(base, next + 1);
      bool take;
      if (best_reachable == 0 && reachable != 0) {
        take = true;
      } else if (best_reachable != 0 && reachable == 0) {
        take = false;
      } else {
        take = best_step > step || (best_step == step && (best_tie > tie || (best_tie == tie && best_cost > next_cost)));
      }
      if (!take) continue;
      best_tie = tie;
      best_reachable = reachable;
      best_step = step;
      best_cost = next_cost;
      best = i;
    }
    if (best < 0) return Ret(ctx, 0);
    row = around[best].row;
    col = around[best].col;
    const uint32_t entry = write;
    write += 2;
    ++steps;
    cost = best_cost;
    Store8(base, entry + 1, uint8_t(col));
    Store8(base, entry, uint8_t(row));
    tile = Tile(base, map, row, col);
    if (col == target_col && row == target_row) {
      Store32(base, grid + 0x1A8, entry);
      return Ret(ctx, entry);
    }
  } while (steps < 200);
  Ret(ctx, 0);
}

void Native_TilePos_Copy(PPCContext& ctx, u8* base) {
  Store8(base, ctx.r3.u32, Load8(base, ctx.r4.u32));
  Store8(base, ctx.r3.u32 + 1, Load8(base, ctx.r4.u32 + 1));
}
void Native_MoveSlots_Clear(PPCContext& ctx, u8* base) {
  std::memset(base + kSlots, 0, 0x28);
  Ret(ctx, kSlots);
}
void Native_MoveSlots_Get(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, kSlots + ctx.r3.u32 * 4)); }
void Native_MoveSlots_Set(PPCContext& ctx, u8* base) { Store32(base, kSlots + ctx.r3.u32 * 4, ctx.r4.u32); }

// ================================================================================================
// Check (SF3_NATIVE_MOVEGRID=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Result { Int, Void };
enum class Output { None, Cells8, Cells4, Path, Pos, Slots };
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_GRID(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/movegrid_sites.h"
};
#undef SF3_GRID
#define SF3_GRID(name, symbol, result, output) kGrid_##name,
enum FunctionIndex {
#include "sites/retail/movegrid_sites.h"
};
#undef SF3_GRID

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_MOVEGRID");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 movegrid] movement grid and searches: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_MOVEGRID=check)"
                                    : "recompiled originals (SF3_NATIVE_MOVEGRID=off)");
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
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 movegrid] {} differs: {}", name, what);
}

void Compare(const Function& f, PPCContext& ctx, u8* base, std::vector<Range> ranges) {
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000; });
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  f.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const uint32_t sp = ctx.r1.u32;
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

uint32_t CellCount(const u8* base, uint32_t grid) {
  return std::min<uint32_t>(Load32(base, grid + 4) * Load32(base, grid + 8), 0x40000);
}

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  const uint32_t r3 = ctx.r3.u32;
  switch (f.output) {
    case Output::None: return {};
    case Output::Cells8: return {{Load32(base, r3 + 0xC), CellCount(base, r3) * 8}};
    case Output::Cells4: return {{Load32(base, r3 + 0x10), CellCount(base, r3) * 4}};
    case Output::Path: return {{r3 + 0x18, 0x190}, {r3 + 0x1A8, 8}};
    case Output::Pos: return {{r3, 2}};
    case Output::Slots: return {{kSlots, 0x28}};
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

// Every function on copies of a real grid (the stage's own terrain) with random cells and areas.
void SelfTest(PPCContext& ctx, u8* base, uint32_t real_grid) {
  const int32_t rows = LoadS32(base, real_grid + 4), cols = LoadS32(base, real_grid + 8);
  if (rows <= 0 || cols <= 0 || rows > 200 || cols > 200 || Load32(base, kBattle) == 0 || Terrain(base) == 0) return;
  const PPCContext saved = ctx;
  // The block: the grid (aligned to 0x100), the lists, the cells, then 0x1000 bytes of stack. The
  // stack pointer stays 0x100 inside the block's end: a callee writes into its caller's frame
  // above it, and past the end is the next heap block's header.
  const uint32_t cells = uint32_t(rows * cols), size = 0x400 + cells * 12 + 0x1000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, size + 0x100));
  if (raw == 0) return;
  const uint32_t grid = (raw + 0xFF) & ~0xFFu, list = grid + 0x200, cells8 = grid + 0x400, cells4 = cells8 + cells * 8;
  const uint32_t stack = grid + size - 0x100;
  const char* seed = std::getenv("SF3_MOVEGRID_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  std::memcpy(base + grid, base + real_grid, 0x1D0);
  Store32(base, grid + 0xC, cells8);
  Store32(base, grid + 0x10, cells4);
  const uint32_t map = Terrain(base);
  for (int n = 0; n < 400; ++n) {
    for (uint32_t i = 0; i < cells; ++i) {
      const uint32_t c8 = cells8 + i * 8, c4 = cells4 + i * 4;
      Store8(base, c8, uint8_t(rng.Chance(30) ? 0 : rng.Between(1, 40)));
      Store8(base, c8 + 1, uint8_t(rng.Between(0, 6)));
      Store8(base, c8 + 2, uint8_t(rng.Next()));
      Store8(base, c8 + 3, uint8_t((rng.Chance(40) ? 0x80 : 0) | (rng.Chance(20) ? 0x40 : 0) | (rng.Chance(15) ? 0x20 : 0) |
                                   (rng.Chance(20) ? 0x08 : 0) | (rng.Chance(10) ? rng.Next() & 0x17 : 0)));
      Store32(base, c8 + 4, rng.Next());
      Store8(base, c4, uint8_t(rng.Chance(30) ? 0 : rng.Between(1, 40)));
      Store8(base, c4 + 1, uint8_t(rng.Chance(70) ? 0 : rng.Between(1, 4)));
      Store8(base, c4 + 2, uint8_t((rng.Chance(70) ? 0x10 : 0) | (rng.Next() & 0xEF)));
      Store8(base, c4 + 3, uint8_t(rng.Next()));
    }
    const int32_t c0 = rng.Between(-1, cols - 1), r0 = rng.Between(-1, rows - 1);
    Store8(base, grid + 0x14, uint8_t(c0));
    Store8(base, grid + 0x15, uint8_t(r0));
    Store8(base, grid + 0x16, uint8_t(std::min(c0 + rng.Between(0, 14), cols)));
    Store8(base, grid + 0x17, uint8_t(std::min(r0 + rng.Between(0, 14), rows)));
    Store32(base, grid + 0x1B4, uint32_t(rng.Between(0, cols - 1)));
    Store32(base, grid + 0x1B8, uint32_t(rng.Between(0, rows - 1)));
    Store32(base, grid + 0x1BC, uint32_t(rng.Between(1, 7)));
    Store32(base, grid + 0x1C0, uint32_t(rng.Between(2, 14)));
    Store32(base, grid + 0x1C4, uint32_t(rng.Chance(50)));
    for (size_t index = 0; index < std::size(kFunctions); ++index) {
      const Function& f = kFunctions[index];
      PPCContext c = saved;
      c.r1.u64 = stack;
      c.r3.u64 = grid;
      c.r4.u64 = uint32_t(rng.Between(-2, rows + 1));
      c.r5.u64 = uint32_t(rng.Between(-2, cols + 1));
      c.r6.u64 = rng.Chance(50) ? 0 : rng.Next();
      std::vector<Range> ranges = {{grid, 0x200}, {cells8, cells * 12}};
      switch (index) {
        case kGrid_Terrain_TileAt: c.r3.u64 = map; break;
        case kGrid_MoveGrid_Cell8At:
        case kGrid_MoveGrid_Cell4At:
          Store8(base, list, uint8_t(rng.Between(-2, rows + 1)));
          Store8(base, list + 1, uint8_t(rng.Between(-2, cols + 1)));
          c.r4.u64 = list;
          break;
        case kGrid_MoveGrid_MarkTiles:
          c.r4.u64 = uint32_t(rng.Between(0, 8));
          for (uint32_t i = 0; i < 16; ++i) Store8(base, list + i, uint8_t(rng.Between(-2, std::max(rows, cols) + 1)));
          c.r5.u64 = list;
          c.r6.u64 = 1u << rng.Between(0, 7);
          break;
        case kGrid_MoveGrid_PathNext:
        case kGrid_MoveGrid_PathPrev:
          Store32(base, grid + 0x1AC, grid + 0x18);
          Store32(base, grid + 0x1A8, rng.Chance(10) ? 0 : grid + 0x18 + uint32_t(rng.Between(0, 20)) * 2);
          c.r4.u64 = grid + 0x18 + uint32_t(rng.Between(0, 21)) * 2;
          break;
        case kGrid_MoveGrid_FindPath:
          c.r4.u64 = uint32_t(rng.Between(-1, rows));
          c.r5.u64 = uint32_t(rng.Between(-1, cols));
          break;
        case kGrid_MoveGrid_Clear8:
        case kGrid_MoveGrid_Clear4:
          if (!rng.Chance(5)) continue;  // they would leave the searches nothing to search
          break;
        case kGrid_TilePos_Copy: c.r3.u64 = list + 0x20; c.r4.u64 = list; break;
        case kGrid_MoveSlots_Clear:
        case kGrid_MoveSlots_Get:
        case kGrid_MoveSlots_Set:
          continue;  // the game's own slots; checked on its calls
        default: break;
      }
      Compare(f, c, base, ranges);
    }
  }
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 movegrid] self-test on a {}x{} grid: {} cases, {} differ", rows, cols, g_cases.exchange(0), g_failures.load());
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  static std::atomic<bool> tested{false};
  if (index >= kGrid_MoveGrid_SpreadRange && index <= kGrid_MoveGrid_FindPath && Load32(base, ctx.r3.u32 + 0xC) != 0 &&
      !tested.exchange(true))
    SelfTest(ctx, base, ctx.r3.u32);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 movegrid] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 movegrid] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_GRID(name, symbol, result, output)                                      \
  REX_HOOK_RAW(symbol) {                                                            \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kGrid_##name, ctx, base);              \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 movegrid] first call: " #name);   \
    Native_##name(ctx, base);                                                       \
  }
#include "sites/retail/movegrid_sites.h"

#endif  // SF3_RETAIL
