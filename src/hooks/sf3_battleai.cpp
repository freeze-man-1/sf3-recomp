// sf3 - the battle AI's path and target helpers, native (retail build).
//
// The AI moves a unit along the movement grid's path (see sf3_movegrid.cpp: the grid is at
// Load32(Load32(825E1FC4) + 0x24), the stage's terrain at +0x10). A path step is two bytes (row,
// column); grid +1A8 is the path's last step and +1AC its first. A target list entry is 0x28 bytes:
// +0, +4, +8 what it hits (any non-zero: a real target), +0x14 its score (float), +0x18 a tie-break,
// +0x21 a byte whose top bit marks it unusable when it hits nothing.
//
// SF3_NATIVE_BATTLEAI=off runs the recompiled originals. =check runs the originals, and
//   - on the first call, runs the pure functions on random inputs (SF3_BATTLEAI_TEST_SEED),
//   - for every call the game makes, runs the native version too and compares.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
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

#define SF3_AI(name, symbol, result, output)                    \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/battleai_sites.h"
#undef SF3_AI

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820C8BD8)  // the global flag word at +C4 +147E
SF3_GUEST(sub_820F2530)  // Terrain_TilePosition(map, row, column, out xyz)
SF3_GUEST(sub_820F9790)  // MoveGrid_FindPath
SF3_GUEST(sub_82112440)  // BoostPoint_IsActive
SF3_GUEST(sub_8211CD10)  // BattleUnit_IsEnemy
SF3_GUEST(sub_8211EE08)  // BattleUnit_HasCondition
SF3_GUEST(sub_8211F280)  // BattleUnit_SeesHidden
SF3_GUEST(sub_8211FB40)  // BattleUnit_IsBoss
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }

constexpr uint32_t kBattle = 0x825E1FC4;
constexpr uint32_t kZero = 0x82000CDC;     // 0.0f
constexpr uint32_t kNear = 0x82003708;     // 0.0001f
constexpr uint32_t kNearNeg = 0x82003704;  // -0.0001f

uint32_t Grid(const u8* base) { return Load32(base, Load32(base, kBattle) + 0x24); }
uint32_t Terrain(const u8* base) { return Load32(base, Load32(base, kBattle) + 0x10); }
uint32_t Cell8(const u8* base, uint32_t grid, int32_t row, int32_t col) {
  const int32_t cols = LoadS32(base, grid + 8);
  if (col < 0 || col >= cols || row < 0 || row >= LoadS32(base, grid + 4)) return 0;
  return Load32(base, grid + 0xC) + (uint32_t(cols) * uint32_t(row) + uint32_t(col)) * 8;
}
uint32_t CellOf(const u8* base, uint32_t grid, uint32_t step) {
  return Cell8(base, grid, LoadS8(base, step), LoadS8(base, step + 1));
}
uint32_t TileAt(const u8* base, uint32_t map, int32_t a, int32_t b) {
  if (a < 0 || b < 0 || a >= LoadS32(base, map) || b >= LoadS32(base, map + 4)) return 0;
  return map + (uint32_t(a) * 0x28 + uint32_t(b) + 0x12) * 2;
}
uint32_t PathNext(const u8* base, uint32_t grid, uint32_t step) {
  const uint32_t last = Load32(base, grid + 0x1A8);
  return last == 0 || step == last ? 0 : step + 2;
}
uint32_t PathPrev(const u8* base, uint32_t grid, uint32_t step) {
  return step == Load32(base, grid + 0x1AC) ? 0 : step - 2;
}

// Two floats the same within 0.0001 (a NaN difference counts as the same, as in the original).
bool Near(const u8* base, float d) { return !(d > LoadF32(base, kNear)) && !(d < LoadF32(base, kNearNeg)); }
bool SameXZ(const u8* base, float ax, float az, float bx, float bz) {
  return Near(base, bx - ax) && Near(base, bz - az);
}

void Native_Vec_SameXZ(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  Ret(ctx, SameXZ(base, LoadF32(base, a), LoadF32(base, a + 8), LoadF32(base, b), LoadF32(base, b + 8)));
}

// Whether the tile of a path step is at the position (x, z).
bool IsAtPos(PPCContext& ctx, u8* base, float x, float z, uint32_t step) {
  Frame f(ctx, base, 0x70);
  Call(sub_820F2530, ctx, base, Terrain(base), uint64_t(int64_t(LoadS8(base, step))),
       uint64_t(int64_t(LoadS8(base, step + 1))), f.At(0x50));
  return SameXZ(base, x, z, LoadF32(base, f.At(0x50)), LoadF32(base, f.At(0x58)));
}
void Native_AiTile_IsAtPos(PPCContext& ctx, u8* base) {
  const uint32_t v = ctx.r3.u32, step = ctx.r4.u32;
  Ret(ctx, IsAtPos(ctx, base, LoadF32(base, v), LoadF32(base, v + 8), step));
}

void Native_AiMove_Set(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 0x14, ctx.r4.u32);
  Store32(base, self + 0x1C, ctx.r5.u32);
  Store32(base, self + 0x20, ctx.r6.u32);
  Store8(base, self + 0x24, Load8(base, ctx.r7.u32));
  Store8(base, self + 0x25, Load8(base, ctx.r7.u32 + 1));
  Store32(base, self + 0x28, ctx.r8.u32);
}
void Native_AiMove_SetActive(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 0x14, ctx.r4.u32);
  Store32(base, self + 0x1C, ctx.r6.u32);
  Store32(base, self + 0x10, 1);
  Store32(base, self + 0x20, ctx.r5.u32);
  Store8(base, self + 0x24, Load8(base, ctx.r7.u32));
  Store8(base, self + 0x25, Load8(base, ctx.r7.u32 + 1));
  Store32(base, self + 0x28, ctx.r8.u32);
}
void Native_AiStep_Set(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 0x10, ctx.r4.u32);
  Store32(base, self + 0x14, ctx.r5.u32);
  Store64(base, self + 0x20, Load64(base, ctx.r6.u32));
  Store64(base, self + 0x28, Load64(base, ctx.r6.u32 + 8));
}
void Native_AiPlan_MarkDone(PPCContext& ctx, u8* base) { Store32(base, ctx.r3.u32 + 0x30, 1); }

// (plan, r4..r10, and a ninth argument on the stack).
void Native_AiPlan_Init(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const uint32_t ninth = Load32(base, ctx.r1.u32 + 0x54);
  const uint32_t zero = Load32(base, kZero);
  Store32(base, self + 0x54, ctx.r5.u32);
  Store32(base, self + 0x4C, ctx.r4.u32);
  for (uint32_t at : {0x10u, 0x20u, 0x1Cu, 0x24u}) Store32(base, self + at, zero);
  for (uint32_t at : {0x0u, 0x4u, 0x8u, 0xCu, 0x14u, 0x18u, 0x28u, 0x2Cu, 0x30u, 0x34u, 0x3Cu, 0x48u})
    Store32(base, self + at, 0);
  Store32(base, self + 0x38, 0xFFFFFFFF);
  Store32(base, self + 0x40, 4);
  Store32(base, self + 0x44, 0xFFFFFFFF);
  Store32(base, self + 0x50, ctx.r6.u32);
  Store32(base, self + 0x60, ctx.r9.u32);
  Store32(base, self + 0x58, ctx.r7.u32);
  Store32(base, self + 0x5C, ctx.r8.u32);
  Store32(base, self + 0x68, ctx.r10.u32);
  Store32(base, self + 0x6C, ninth);
}

// (count, entries): clears them; each gets -1 at +0xC, +0xD, +0x20, +0x21 and 4 at +0x10.
void Native_AiTargets_Init(PPCContext& ctx, u8* base) {
  const int32_t count = S32(ctx.r3.u64);
  const uint32_t entries = ctx.r4.u32;
  std::memset(base + entries, 0, uint32_t(count) * 0x28);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t e = entries + uint32_t(i) * 0x28;
    Store8(base, e + 0x20, 0xFF);
    Store8(base, e + 0x21, 0xFF);
    Store8(base, e + 0xC, 0xFF);
    Store8(base, e + 0xD, 0xFF);
    Store32(base, e + 0x10, 4);
  }
}

uint32_t ActionCode(PPCContext& ctx, u8* base, const uint8_t (&codes)[6]) {
  const uint32_t action = ctx.r3.u32;
  if (action == 0) return 0;
  Frame f(ctx, base, 0x60);
  if (S32(Call(sub_82112440, ctx, base, action)) == 0) return 0;
  const uint32_t kind = Load32(base, action + 4);
  return kind < 6 ? codes[kind] : 0;
}
void Native_BoostPoint_MoveValue(PPCContext& ctx, u8* base) {
  static constexpr uint8_t kCodes[6] = {4, 5, 3, 4, 3, 1};
  Ret(ctx, ActionCode(ctx, base, kCodes));
}
void Native_BoostPoint_CellValue(PPCContext& ctx, u8* base) {
  static constexpr uint8_t kCodes[6] = {4, 7, 3, 6, 3, 1};
  Ret(ctx, ActionCode(ctx, base, kCodes));
}
void Native_Battle_HasFlag147E(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x60);
  const uint32_t global = uint32_t(Call(sub_820C0038, ctx, base, 0));
  Ret(ctx, S32(Call(sub_820C8BD8, ctx, base, Load32(base, global + 0xC0))) > 0);
}

// From a path step backwards while the cells are reachable (0x80): the earliest such step.
uint32_t LastReachable(const u8* base, uint32_t step) {
  const uint32_t grid = Grid(base);
  uint32_t found = step;
  for (uint32_t p = step; p != 0; p = PathPrev(base, grid, p)) {
    const uint32_t cell = CellOf(base, grid, p);
    if (cell == 0 || !(Load8(base, cell + 3) & 0x80)) break;
    found = p;
  }
  return found;
}
void Native_AiPath_LastReachable(PPCContext& ctx, u8* base) { Ret(ctx, LastReachable(base, ctx.r3.u32)); }

// (stop, start, limit): from start forward to stop, the step whose cell's +4 byte / 2 is the
// highest under the limit; stops early (returning that step) at a cell off the grid or at or over
// the limit or zero. If none was found, start.
uint32_t BestBelow(const u8* base, uint32_t stop, uint32_t start, int32_t limit) {
  const uint32_t grid = Grid(base);
  uint32_t best = 0, best_cell = 0;
  if (start == 0) return 0;
  for (uint32_t p = start; p != 0; p = PathNext(base, grid, p)) {
    if (p == stop) break;
    const uint32_t cell = CellOf(base, grid, p);
    if (cell == 0) return p;
    const uint32_t v = Load8(base, cell + 4) >> 1;
    if (!(int32_t(v) < limit) || v == 0) return p;
    if (best_cell == 0 || v > uint32_t(Load8(base, best_cell + 4) >> 1)) {
      best = p;
      best_cell = cell;
    }
  }
  return best != 0 ? best : start;
}
void Native_AiPath_BestBelow(PPCContext& ctx, u8* base) {
  Ret(ctx, BestBelow(base, ctx.r3.u32, ctx.r4.u32, S32(ctx.r5.u64)));
}

// (list: +2 count, +4 steps of 4 bytes): of the cells started from (0x40), the one with the lowest
// cost; its (row, column), or FFFF.
void Native_AiPath_CheapestStart(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const uint32_t grid = Grid(base);
  uint32_t p = Load32(base, list + 4);
  const uint32_t end = p + (uint32_t(int32_t(int16_t(Load16(base, list + 2)))) << 2);
  uint32_t best = 0;
  uint8_t row = 0xFF, col = 0xFF;
  for (; p != end; p += 4) {
    const uint32_t cell = Cell8(base, grid, LoadS8(base, p), LoadS8(base, p + 1));
    if (cell == 0 || !(Load8(base, cell + 3) & 0x40)) continue;
    if (best != 0 && !(Load8(base, best) > Load8(base, cell))) continue;
    best = cell;
    row = Load8(base, p);
    col = Load8(base, p + 1);
  }
  Ret(ctx, uint32_t(row) << 8 | col);
}

// (step, x z as passed by value, through, limit): finds the path to the step's tile (through
// tiles other units hold when `through`, which the original passes on in r6) and picks the step to
// stop at; sets the path's first step to it. 0 if there is no path, or if the unit is already
// there.
uint32_t ChooseStep(PPCContext& ctx, u8* base, uint32_t step, float x, float z, uint32_t through, int32_t limit) {
  const uint32_t grid = Grid(base);
  uint32_t found;
  {
    Frame f(ctx, base, 0x70);
    found = uint32_t(Call(sub_820F9790, ctx, base, grid, uint64_t(int64_t(LoadS8(base, step))),
                          uint64_t(int64_t(LoadS8(base, step + 1))), through));
  }
  if (found == 0) return 0;
  if (Load32(base, grid + 0x1AC) != found) {
    uint32_t q = LastReachable(base, found);
    if (limit != 0) q = BestBelow(base, found, q, limit);
    if (q == 0 || q == Load32(base, grid + 0x1AC)) return found;
    if (q != found) {
      Store32(base, grid + 0x1AC, q);
      return found;
    }
  }
  return IsAtPos(ctx, base, x, z, found) ? 0 : found;
}
float High(uint64_t v) { return std::bit_cast<float>(uint32_t(v >> 32)); }
void Native_AiMove_ChooseStep(PPCContext& ctx, u8* base) {
  const uint32_t step = ctx.r3.u32;
  const float x = High(ctx.r4.u64), z = High(ctx.r5.u64);
  const int32_t limit = S32(ctx.r7.u64);
  Ret(ctx, ChooseStep(ctx, base, step, x, z, ctx.r6.u32, limit));
}

// (step, direct, x z by value, through, limit, found out, tile out): with `direct`, whether the unit can
// stop on the step's tile itself (walkable, reachable, not where it is), into the tile out;
// otherwise the step chosen toward it, into the found out.
uint32_t TryTile(PPCContext& ctx, u8* base, uint32_t step, bool direct, float x, float z, uint32_t through, int32_t limit,
                 uint32_t found_out, uint32_t tile_out) {
  if (!direct) {
    const uint32_t found = ChooseStep(ctx, base, step, x, z, through, limit);
    Store32(base, found_out, found);
    return found != 0;
  }
  const uint32_t tile = TileAt(base, Terrain(base), LoadS8(base, step), LoadS8(base, step + 1));
  const uint32_t cell = CellOf(base, Grid(base), step);
  if (tile == 0 || cell == 0) return 0;
  if (!(Load8(base, tile) & 0x80) || !(Load8(base, cell + 3) & 0x80)) return 0;
  if (IsAtPos(ctx, base, x, z, step)) return 0;
  Store8(base, tile_out, Load8(base, step));
  Store8(base, tile_out + 1, Load8(base, step + 1));
  return 1;
}
void Native_AiMove_TryTile(PPCContext& ctx, u8* base) {
  Ret(ctx, TryTile(ctx, base, ctx.r3.u32, S32(ctx.r4.u64) != 0, High(ctx.r5.u64), High(ctx.r6.u64), ctx.r7.u32, S32(ctx.r8.u64),
                   ctx.r9.u32, ctx.r10.u32));
}

// (unit, step, found out, tile out): whether the unit can move toward the step (bosses: onto it).
void Native_AiMove_CanReach(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, step = ctx.r4.u32, found_out = ctx.r5.u32, tile_out = ctx.r6.u32;
  if (Load8(base, step + 1) >= 0x80) return Ret(ctx, 0);
  const float x = LoadF32(base, unit + 0x10), z = LoadF32(base, unit + 0x18);
  bool boss;
  {
    Frame f(ctx, base, 0x90);
    boss = S32(Call(sub_8211FB40, ctx, base, unit)) != 0;
  }
  Ret(ctx, TryTile(ctx, base, step, boss, x, z, 0, 0, found_out, tile_out));
}

// (last index, entries): the best entry with a score above 0: real targets first, then the
// higher score, then the lower tie-break.
void Native_AiTargets_Best(PPCContext& ctx, u8* base) {
  const int32_t last = S32(ctx.r3.u64);
  uint32_t best = 0;
  if (last < 0) return Ret(ctx, 0);
  const float zero = LoadF32(base, kZero);
  auto real = [&](uint32_t e) { return Load32(base, e + 4) != 0 || Load32(base, e) != 0 || Load32(base, e + 8) != 0; };
  for (int32_t i = 0; i <= last; ++i) {
    const uint32_t e = ctx.r4.u32 + uint32_t(i) * 0x28;
    const float score = LoadF32(base, e + 0x14);
    if (!(score > zero)) continue;
    const bool is_real = real(e);
    if (!is_real && Load8(base, e + 0x21) >= 0x80) continue;
    bool take;
    if (best == 0) {
      take = true;
    } else if (is_real != real(best)) {
      take = is_real;
    } else {
      const float other = LoadF32(base, best + 0x14);
      take = other < score || (other == score && LoadS32(base, best + 0x18) > LoadS32(base, e + 0x18));
    }
    if (take) best = e;
  }
  Ret(ctx, best);
}

// (unit, target): whether the unit can aim at the target.
void Native_AiTarget_CanSee(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, target = ctx.r4.u32;
  if (Load32(base, target + 0x30) != 0 || LoadS32(base, target + 0x44) == 0) return Ret(ctx, 0);
  Frame f(ctx, base, 0x70);
  if (S32(Call(sub_8211CD10, ctx, base, unit, target)) == 0) return Ret(ctx, 0);
  if (S32(Call(sub_8211F280, ctx, base, unit, target)) != 0) return Ret(ctx, 1);
  Ret(ctx, S32(Call(sub_8211EE08, ctx, base, target, 5)) == 0);
}

// (plan, out, step): out +7 = the sum of the plan's units' grid distances to the step, 0..255.
void Native_AiPlan_DistanceSum(PPCContext& ctx, u8* base) {
  const uint32_t plan = ctx.r3.u32, out = ctx.r4.u32, step = ctx.r5.u32;
  int32_t sum = 0;
  if (LoadS32(base, plan + 0x68) != 0) {
    int32_t i = 0;
    do {
      const uint32_t unit = Load32(base, Load32(base, plan + 0x6C) + uint32_t(i) * 4);
      if (unit != 0) {
        const int32_t dr = LoadS8(base, step) - LoadS8(base, unit + 0x4C);
        const int32_t dc = LoadS8(base, step + 1) - LoadS8(base, unit + 0x4D);
        sum += (dc < 0 ? -dc : dc) + (dr < 0 ? -dr : dr);
      }
      ++i;
    } while (i != LoadS32(base, plan + 0x68));
    sum = std::clamp(sum, 0, 255);
  }
  Store8(base, out + 7, uint8_t(sum));
}

// --- Check ----------------------------------------------------------------------------------------

enum class Result { Int, Void };
enum class Output { None, Object, Plan, Targets, Byte7, Path, TryOut, ReachOut };
using NativeFn = void (*)(PPCContext&, u8*);
using GuestFn = void (*)(PPCContext& __restrict, u8*);
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_AI(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/battleai_sites.h"
};
#undef SF3_AI
#define SF3_AI(name, symbol, result, output) kAi_##name,
enum FunctionIndex {
#include "sites/retail/battleai_sites.h"
};
#undef SF3_AI

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_BATTLEAI");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 battleai] battle AI helpers: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_BATTLEAI=check)"
                                    : "recompiled originals (SF3_NATIVE_BATTLEAI=off)");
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
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 battleai] {} differs: {}", name, what);
}

void Compare(const Function& f, PPCContext& ctx, u8* base, std::vector<Range> ranges) {
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000 || r.size == 0; });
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
    Fail(f.name, std::format("r3 is {:08X}, native {:08X} (args {:08X} {:08X} {:016X} {:016X} {:08X} {:08X} {:08X} {:08X}, "
                             "grid {:08X})",
                             ctx.r3.u32, n3, args.r3.u32, args.r4.u32, args.r5.u64, args.r6.u64, args.r7.u32,
                             args.r8.u32, args.r9.u32, args.r10.u32, Load32(base, kBattle) ? Grid(base) : 0));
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
  const uint32_t grid = Load32(base, kBattle) != 0 ? Grid(base) : 0;
  const Range path = {grid != 0 ? grid + 0x18 : 0, 0x198};
  switch (f.output) {
    case Output::None: return {};
    case Output::Object: return {{ctx.r3.u32, 0x34}};
    case Output::Plan: return {{ctx.r3.u32, 0x70}};
    case Output::Targets: return {{ctx.r4.u32, uint32_t(std::clamp(S32(ctx.r3.u64), 0, 0x200)) * 0x28}};
    case Output::Byte7: return {{ctx.r4.u32 + 7, 1}};
    case Output::Path: return {path};
    case Output::TryOut: return {path, {ctx.r9.u32, 4}, {ctx.r10.u32, 2}};
    case Output::ReachOut: return {path, {ctx.r5.u32, 4}, {ctx.r6.u32, 2}};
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

// The functions that only read and write their arguments, on random inputs in a block of their
// own. The stack stays 0x100 inside the block's end (a callee writes into its caller's frame).
void SelfTest(PPCContext& ctx, u8* base) {
  constexpr uint32_t kRegion = 0x4000;
  const PPCContext saved = ctx;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  ctx = saved;
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const uint32_t data = R, entries = R + 0x400, units = R + 0x2C00, stack = R + kRegion - 0x100;
  const char* seed = std::getenv("SF3_BATTLEAI_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  const float kFloats[] = {0.0f, -0.0f, 0.00005f, -0.00005f, 0.0001f, -0.0001f, 0.0002f, 1.0f, -1.0f, 12.5f};
  auto random_float = [&] {
    return rng.Chance(70) ? kFloats[rng.Between(0, 9)] : float(rng.Between(-2000, 2000)) / 1000.0f;
  };
  for (int n = 0; n < 3000; ++n) {
    for (uint32_t i = 0; i < 0x400; i += 4) Store32(base, data + i, rng.Next());
    for (uint32_t i = 0; i < 0x2800; i += 4) Store32(base, entries + i, rng.Chance(50) ? 0 : rng.Next());
    for (uint32_t e = entries; e < entries + 0x2800; e += 0x28) {
      StoreF32(base, e + 0x14, random_float());
      Store32(base, e + 0x18, uint32_t(rng.Between(-3, 3)));
    }
    for (uint32_t i = 0; i < 0x100; i += 4) Store32(base, units + i, entries + uint32_t(rng.Between(0, 0xFF)) * 0x28);
    for (uint32_t i = 0; i < 0x40; i += 4) Store32(base, stack + i, rng.Next());
    for (const uint32_t index : {kAi_Vec_SameXZ, kAi_AiMove_Set, kAi_AiMove_SetActive, kAi_AiStep_Set, kAi_AiPlan_MarkDone,
                                 kAi_AiPlan_Init, kAi_AiTargets_Init, kAi_AiTargets_Best, kAi_AiPlan_DistanceSum}) {
      const Function& f = kFunctions[index];
      PPCContext c = saved;
      c.r1.u64 = stack;
      c.r3.u64 = data + uint32_t(rng.Between(0, 0x30)) * 4;
      c.r4.u64 = data + 0x100 + uint32_t(rng.Between(0, 0x30)) * 4;
      c.r5.u64 = rng.Next();
      c.r6.u64 = data + 0x200 + uint32_t(rng.Between(0, 0x30)) * 4;
      c.r7.u64 = data + 0x300 + uint32_t(rng.Between(0, 0x30)) * 2;
      c.r8.u64 = rng.Next();
      c.r9.u64 = rng.Next();
      c.r10.u64 = rng.Next();
      switch (index) {
        case kAi_Vec_SameXZ:
          for (const uint32_t a : {c.r3.u32, c.r3.u32 + 8, c.r4.u32, c.r4.u32 + 8}) StoreF32(base, a, random_float());
          break;
        case kAi_AiTargets_Init:
          c.r3.u64 = uint32_t(rng.Between(0, 40));
          c.r4.u64 = entries;
          break;
        case kAi_AiTargets_Best:
          c.r3.u64 = uint32_t(rng.Between(-2, 60));
          c.r4.u64 = entries + uint32_t(rng.Between(0, 4)) * 0x28;
          break;
        case kAi_AiPlan_DistanceSum:
          Store32(base, c.r3.u32 + 0x68, uint32_t(rng.Between(0, 40)));
          Store32(base, c.r3.u32 + 0x6C, units);
          c.r5.u64 = data + 0x380 + uint32_t(rng.Between(0, 0x30)) * 2;
          if (rng.Chance(20)) Store32(base, units + uint32_t(rng.Between(0, 39)) * 4, 0);
          break;
        default: break;
      }
      Compare(f, c, base, OutputsOf(f, c, base));
    }
  }
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 battleai] self-test: {} cases, {} differ", g_cases.exchange(0), g_failures.load());
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  static std::atomic<bool> tested{false};
  if (!tested.exchange(true)) SelfTest(ctx, base);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 battleai] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 battleai] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_AI(name, symbol, result, output)                                      \
  REX_HOOK_RAW(symbol) {                                                          \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                  \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                    \
    if (mode == Mode::kCheck) return Checked(kAi_##name, ctx, base);              \
    static std::atomic_flag called;                                               \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 battleai] first call: " #name); \
    Native_##name(ctx, base);                                                     \
  }
#include "sites/retail/battleai_sites.h"

#endif  // SF3_RETAIL
