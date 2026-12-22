// sf3 - battle maps and events, native (retail build).
//
// The battle's lists of placed characters and map events, and the screen fades: a fade (0x180 bytes)
// has four steps of 0x3C bytes at +40 that each take a colour (four ints, 0..255) from one value to
// another over a time, and two sequences of 0x20 bytes at +140 that play steps one after another
// (the first a pulse there and back, the second a single flash).
//
// SF3_NATIVE_BATTLEMAP=off runs the recompiled originals. =check runs the originals, and
//   - on the first call, runs the fades and lists on random input (SF3_BATTLEMAP_TEST_SEED),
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
#include "sf3_journal.h"

#define SF3_MAP(name, symbol, result, output)                   \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/battlemap_sites.h"
#undef SF3_MAP

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820CB378)  // IdValueList_Find
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
void RetS(PPCContext& ctx, int32_t v) { ctx.r3.s64 = v; }
int32_t ToInt(double v) {
  if (std::isnan(v)) return std::numeric_limits<int32_t>::min();
  return int32_t(std::clamp(v, -2147483648.0, 2147483647.0));
}

// ------------------------------------------------------------------------------------------------
// Map layout, placed characters and the battle's lists
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kBattle = 0x825E1FC4;  // the battle's objects

// "Bearing" of a placed character: W 0, E 1, N 2, S 3 (anything else 1).
void Native_Bearing_FromLetter(PPCContext& ctx, u8*) {
  switch (ctx.r3.u32 & 0xFFFF) {
    case 'E': return Ret(ctx, 1);
    case 'N': return Ret(ctx, 2);
    case 'S': return Ret(ctx, 3);
    case 'W': return Ret(ctx, 0);
    default: return Ret(ctx, 1);
  }
}
// (unit, list id): the unit is active and on one of the tiles of a list of the battle's tile lists
// (entries of 4 bytes: column, row).
void Native_Unit_OnListedTile(PPCContext& ctx, u8* base) {
  const uint32_t unit = ctx.r3.u32, id = ctx.r4.u32;
  const uint32_t lists = Load32(base, Load32(base, kBattle) + 0x44);
  const uint32_t list = uint32_t(Call(sub_820CB378, ctx, base, lists, id, 0, Load32(base, lists + 8) - 1));
  if (unit == 0 || Load32(base, unit + 0x30) != 0 || list == 0) return Ret(ctx, 0);
  const uint32_t tiles = Load32(base, list + 4);
  const uint32_t end = tiles + uint32_t(int32_t(int16_t(Load16(base, list + 2)))) * 4;
  for (uint32_t t = tiles; t != end; t += 4)
    if (LoadS8(base, t) == LoadS8(base, unit + 0x4C) && Load8(base, t + 1) == Load8(base, unit + 0x4D)) return Ret(ctx, 1);
  Ret(ctx, 0);
}

// The placed characters: +C count, +10 entries of 0x34 bytes (+0 id, +2C kind, +30 shown); +1C/+20
// an array of pointers.
constexpr uint32_t kActorSize = 0x34;
uint32_t ActorsEnd(const u8* base, uint32_t list) { return Load32(base, list + 0x10) + Load32(base, list + 0xC) * kActorSize; }
void Native_Actors_FindById(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, end = ActorsEnd(base, list);
  for (uint32_t a = Load32(base, list + 0x10); a != end; a += kActorSize)
    if (LoadS32(base, a) == S32(ctx.r4.u64)) return Ret(ctx, a);
  Ret(ctx, 0);
}
void Native_Actors_At(PPCContext& ctx, u8* base) {
  const int32_t i = S32(ctx.r4.u64);
  if (i < 0 || i >= LoadS32(base, ctx.r3.u32 + 0x1C)) return Ret(ctx, 0);
  Ret(ctx, Load32(base, Load32(base, ctx.r3.u32 + 0x20) + uint32_t(i) * 4));
}
// Characters of kind 1 with an id from 100000 to 199999 (ones picked from a table).
void Native_Actors_CountRecruits(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, end = ActorsEnd(base, list);
  int32_t n = 0;
  for (uint32_t a = Load32(base, list + 0x10); a != end; a += kActorSize) {
    const int32_t id = LoadS32(base, a);
    n += Load8(base, a + 0x2C) == 1 && id >= 100000 && id < 200000;
  }
  RetS(ctx, n);
}
// (list, &count (in: room), ids): the ids of the shown characters; 0 if there was not room.
void Native_Actors_CollectShown(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, count = ctx.r4.u32, out = ctx.r5.u32;
  const int32_t room = LoadS32(base, count);
  Store32(base, count, 0);
  const uint32_t end = ActorsEnd(base, list);
  for (uint32_t a = Load32(base, list + 0x10); a < end; a += kActorSize) {
    const int32_t n = LoadS32(base, count);
    if (n >= room) return Ret(ctx, 0);
    if (Load8(base, a + 0x30) == 0) continue;
    Store32(base, out + uint32_t(n) * 4, Load32(base, a));
    Store32(base, count, uint32_t(n + 1));
  }
  Ret(ctx, 1);
}
// (events, character, nation): up to 16 characters that change nation (list at +6C: +C count, +10
// pairs).
void Native_MapEvents_AddNation(PPCContext& ctx, u8* base) {
  const uint32_t list = Load32(base, ctx.r3.u32 + 0x6C);
  const int32_t n = LoadS32(base, list + 0xC);
  if (n >= 0x10) return;
  Store32(base, list + uint32_t(n + 2) * 8, ctx.r4.u32);
  Store32(base, Load32(base, ctx.r3.u32 + 0x6C) + uint32_t(LoadS32(base, list + 0xC)) * 8 + 0x14, ctx.r5.u32);
  const uint32_t l = Load32(base, ctx.r3.u32 + 0x6C);
  Store32(base, l + 0xC, Load32(base, l + 0xC) + 1);
}
// (events, key): the value of a key in the pairs at +54 (count) / +58.
void Native_MapEvents_FindValue(PPCContext& ctx, u8* base) {
  const uint32_t at = Load32(base, ctx.r3.u32 + 0x58), end = at + Load32(base, ctx.r3.u32 + 0x54) * 8;
  for (uint32_t p = at; p != end; p += 8)
    if (LoadS32(base, p) == S32(ctx.r4.u64)) return Ret(ctx, Load32(base, p + 4));
  Ret(ctx, 0);
}
// Either of the two byte pairs at +8 is positive in both.
void Native_Pairs_AnyPositive(PPCContext& ctx, u8* base) {
  for (uint32_t i = 0; i < 2; ++i)
    if (LoadS8(base, ctx.r3.u32 + 8 + i * 2) > 0 && LoadS8(base, ctx.r3.u32 + 9 + i * 2) > 0) return Ret(ctx, 1);
  Ret(ctx, 0);
}

// ------------------------------------------------------------------------------------------------
// Screen fades
// ------------------------------------------------------------------------------------------------

// Step: +0 vtable (82004B28), +4 time, +8 length, +C from, +1C to, +2C to - from.
// Sequence: +0 its steps (pointers), +4 playing, +8 colour when not playing, +18 steps, +1C current.
constexpr uint32_t kStepSize = 0x3C, kSteps = 0x40, kStepPointers = 0x130, kSequences = 0x140, kSequenceSize = 0x20;
constexpr uint32_t kStepVtable = 0x82004B28, kStepColor = 0x8212D0D8;

void Scale(u8* base, uint32_t c, double t) {
  for (uint32_t i = 0; i < 16; i += 4)
    Store32(base, c + i, uint32_t(ToInt(float(double(float(double(LoadS32(base, c + i)))) * t))));
}
void AddClamped(u8* base, uint32_t c, uint32_t add) {
  for (uint32_t i = 0; i < 16; i += 4)
    Store32(base, c + i, uint32_t(std::clamp(int32_t(Load32(base, c + i) + Load32(base, add + i)), 0, 255)));
}
void Copy16(u8* base, uint32_t to, uint32_t from) {
  for (uint32_t i = 0; i < 16; i += 4) Store32(base, to + i, Load32(base, from + i));
}
void StepColor(u8* base, uint32_t step, double t, uint32_t out) {
  if (t < 1.0) {
    Copy16(base, out, step + 0x2C);
    Scale(base, out, t);
    AddClamped(base, out, step + 0xC);
  } else {
    Copy16(base, out, step + 0x1C);
  }
}
void SetStep(u8* base, uint32_t step, uint32_t from, uint32_t to) {
  Copy16(base, step + 0xC, from);
  Copy16(base, step + 0x1C, to);
  Copy16(base, step + 0x2C, to);
  const uint32_t c1 = Load32(base, step + 0x30), c2 = Load32(base, step + 0x34), c3 = Load32(base, step + 0x38);
  Store32(base, step + 0x2C, Load32(base, step + 0x2C) - Load32(base, from));
  Store32(base, step + 0x30, c1 - Load32(base, from + 4));
  Store32(base, step + 0x34, c2 - Load32(base, from + 8));
  Store32(base, step + 0x38, c3 - Load32(base, from + 0xC));
}
uint32_t StepOf(const u8* base, uint32_t sequence) {
  return Load32(base, Load32(base, sequence) + Load32(base, sequence + 0x1C) * 4);
}
void Restart(u8* base, uint32_t sequence) {
  Store32(base, sequence + 0x1C, 0);
  Store32(base, sequence + 4, 1);
  for (int32_t i = 0; i < LoadS32(base, sequence + 0x18); ++i)
    StoreF32(base, Load32(base, Load32(base, sequence) + uint32_t(i) * 4) + 4, 0.0f);
}
// An ARGB colour as four ints: R, G, B, A.
struct Color4 {
  uint32_t c[4];
};
Color4 Split(uint32_t argb) { return {{argb >> 16 & 0xFF, argb >> 8 & 0xFF, argb & 0xFF, argb >> 24}}; }

void Native_Color4_Scale(PPCContext& ctx, u8* base) { Scale(base, ctx.r3.u32, ctx.f1.f64); }
void Native_Color4_AddClamped(PPCContext& ctx, u8* base) { AddClamped(base, ctx.r3.u32, ctx.r4.u32); }
void Native_FadeStep_Color(PPCContext& ctx, u8* base) { StepColor(base, ctx.r3.u32, ctx.f1.f64, ctx.r5.u32); }
void Native_FadeStep_Set(PPCContext& ctx, u8* base) { SetStep(base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32); }
void Native_FadeSequence_Color(PPCContext& ctx, u8* base) {
  const uint32_t sequence = ctx.r3.u32, out = ctx.r4.u32;
  if (Load32(base, sequence + 4) == 0) return Copy16(base, out, sequence + 8);
  const uint32_t step = StepOf(base, sequence);
  // The step's colour is a virtual call; every step the game makes is a FadeStep.
  if (Load32(base, Load32(base, step)) != kStepColor) return __imp__sub_8212D230(ctx, base);
  const float time = LoadF32(base, step + 4), length = LoadF32(base, step + 8);
  StepColor(base, step, length > 0.0f ? double(time / length) : 1.0, out);
}
void Native_FadeSequence_Restart(PPCContext& ctx, u8* base) { Restart(base, ctx.r3.u32); }
void Native_FadeSequence_Advance(PPCContext& ctx, u8* base) {
  const uint32_t sequence = ctx.r3.u32;
  if (Load32(base, sequence + 4) == 0) return;
  const uint32_t step = StepOf(base, sequence);
  const float time = LoadF32(base, step + 4);
  if (!(time > LoadF32(base, step + 8))) return StoreF32(base, step + 4, float(double(time) + ctx.f1.f64));
  const int32_t next = LoadS32(base, sequence + 0x1C) + 1, count = LoadS32(base, sequence + 0x18);
  Store32(base, sequence + 0x1C, uint32_t(next));
  if (next < count) return;
  Store32(base, sequence + 0x1C, uint32_t(count - 1));
  Store32(base, sequence + 4, 0);
}
void Native_Fade_IsPlaying(PPCContext& ctx, u8* base) {
  for (uint32_t i = 0; i < 2; ++i)
    if (Load32(base, ctx.r3.u32 + kSequences + i * kSequenceSize + 4) != 0) return Ret(ctx, 1);
  Ret(ctx, 0);
}
void Native_Fade_Stop(PPCContext& ctx, u8* base) {
  for (uint32_t i = 0; i < 2; ++i) Store32(base, ctx.r3.u32 + kSequences + i * kSequenceSize + 4, 0);
}
void Native_Fade_Init(PPCContext& ctx, u8* base) {
  const uint32_t fade = ctx.r3.u32;
  for (uint32_t i = 0; i < 4; ++i) Store32(base, fade + kSteps + i * kStepSize, kStepVtable);
  for (uint32_t i = 0; i < 4; ++i) Store32(base, fade + kStepPointers + i * 4, fade + kSteps + i * kStepSize);
  for (uint32_t i = 0; i < 2; ++i) {
    Store32(base, fade + kSequences + i * kSequenceSize, fade + kStepPointers + i * 8);
    Store32(base, fade + kSequences + i * kSequenceSize + 0x18, 2);
  }
}
// Writes the colours where the original keeps them on its stack, so that the steps read them the
// same way.
void StartSteps(PPCContext& ctx, u8* base, uint32_t fade, bool pulse) {
  Frame frame(ctx, base, 0x80);
  const uint32_t a = frame.At(0x50), b = frame.At(0x60);
  const Color4 ca = Split(ctx.r4.u32), cb = Split(ctx.r5.u32);
  for (uint32_t i = 0; i < 4; ++i) {
    Store32(base, a + i * 4, ca.c[i]);
    Store32(base, b + i * 4, cb.c[i]);
  }
  const uint32_t sequence = fade + kSequences + (pulse ? 0 : kSequenceSize);
  if (pulse) {
    StoreF32(base, fade + kSteps + 8, float(ctx.f1.f64));
    StoreF32(base, fade + kSteps + kStepSize + 8, float(ctx.f2.f64));
    SetStep(base, fade + kSteps, a, b);
    SetStep(base, fade + kSteps + kStepSize, b, a);
    Store32(base, sequence + 0x18, 2);
    Copy16(base, sequence + 8, a);
  } else {
    StoreF32(base, fade + kSteps + 2 * kStepSize + 8, float(ctx.f1.f64));
    SetStep(base, fade + kSteps + 2 * kStepSize, a, b);
    Store32(base, sequence + 0x18, 1);
    Copy16(base, sequence + 8, b);
  }
  Restart(base, sequence);
}
// (fade, from, to, time): one step on the second sequence; it stays at "to".
void Native_Fade_StartFlash(PPCContext& ctx, u8* base) { StartSteps(ctx, base, ctx.r3.u32, false); }
// (fade, from, to, time there, time back): two steps on the first sequence.
void Native_Fade_StartPulse(PPCContext& ctx, u8* base) { StartSteps(ctx, base, ctx.r3.u32, true); }

// Overlays (two of 0x20 bytes): +0 image, +4/+8 size, +10/+14 objects, +18 shown, +1C.
void Native_Overlay_Reset(PPCContext& ctx, u8* base) {
  for (uint32_t at : {0x18u, 0x10u, 0x14u, 0x4u, 0x8u, 0x1Cu}) Store32(base, ctx.r3.u32 + at, 0);
}
void Native_Overlays_FindFree(PPCContext& ctx, u8* base) {
  for (uint32_t i = 0; i < 2; ++i)
    if (Load32(base, ctx.r3.u32 + i * 0x20 + 0x18) == 0) return Ret(ctx, ctx.r3.u32 + i * 0x20);
  Ret(ctx, 0);
}

// ================================================================================================
// Check (SF3_NATIVE_BATTLEMAP=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Result { Int, Void };
enum class Output { None, Collect, NationList, Color, ColorR4, ColorR5, Step, Sequence, Fade, Overlay };
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_MAP(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/battlemap_sites.h"
};
#undef SF3_MAP
#define SF3_MAP(name, symbol, result, output) kMap_##name,
enum FunctionIndex {
#include "sites/retail/battlemap_sites.h"
};
#undef SF3_MAP

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_BATTLEMAP");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 battlemap] battle map lists and fades: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_BATTLEMAP=check)"
                                    : "recompiled originals (SF3_NATIVE_BATTLEMAP=off)");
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
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 battlemap] {} differs: {}", name, what);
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

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  const uint32_t r3 = ctx.r3.u32;
  switch (f.output) {
    case Output::None: return {};
    case Output::Collect: {
      const int32_t room = std::clamp(LoadS32(base, ctx.r4.u32), 0, 4096);
      return {{ctx.r4.u32, 4}, {ctx.r5.u32, uint32_t(room) * 4}};
    }
    case Output::NationList: return {{Load32(base, r3 + 0x6C), 0x10 + 0x10 * 8 + 8}};
    case Output::Color: return {{r3, 16}};
    case Output::ColorR4: return {{ctx.r4.u32, 16}};
    case Output::ColorR5: return {{ctx.r5.u32, 16}};
    case Output::Step: return {{r3, kStepSize}};
    case Output::Sequence: {
      std::vector<Range> out = {{r3, kSequenceSize}};
      const int32_t n = std::clamp(LoadS32(base, r3 + 0x18), 0, 8);
      for (int32_t i = 0; i < n; ++i) out.push_back({Load32(base, Load32(base, r3) + uint32_t(i) * 4), kStepSize});
      return out;
    }
    case Output::Fade: return {{r3, 0x180}};
    case Output::Overlay: return {{r3, 0x20}};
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

// The fades and lists on random input.
void SelfTest(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  constexpr uint32_t kRegion = 0x2000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const char* seed = std::getenv("SF3_BATTLEMAP_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  const uint32_t fade = R, data = R + 0x200, out = R + 0x1800, stack = R + kRegion - 0x100;
  auto color = [&](uint32_t at) {
    for (uint32_t i = 0; i < 16; i += 4)
      Store32(base, at + i, uint32_t(rng.Chance(80) ? rng.Between(0, 255) : rng.Between(-300, 600)));
  };
  auto time = [&]() { return rng.Chance(10) ? 0.0f : float(rng.Between(-100, 3000)) / 997.0f; };
  for (int n = 0; n < 3000; ++n) {
    // A fade as the game makes it, with random colours, times and state.
    ctx = saved;
    ctx.r1.u64 = stack;
    ctx.r3.u64 = fade;
    for (uint32_t i = 0; i < 0x180; i += 4) Store32(base, fade + i, rng.Next());
    Native_Fade_Init(ctx, base);
    for (uint32_t s = 0; s < 4; ++s) {
      const uint32_t step = fade + kSteps + s * kStepSize;
      StoreF32(base, step + 4, time());
      StoreF32(base, step + 8, time());
      for (uint32_t c = 0xC; c < kStepSize; c += 16) color(step + c);
    }
    for (uint32_t q = 0; q < 2; ++q) {
      const uint32_t sequence = fade + kSequences + q * kSequenceSize;
      Store32(base, sequence + 4, rng.Chance(70));
      Store32(base, sequence + 0x18, uint32_t(rng.Between(1, 2)));
      Store32(base, sequence + 0x1C, uint32_t(rng.Between(0, LoadS32(base, sequence + 0x18) - 1)));
      color(sequence + 8);
    }
    // Lists.
    for (uint32_t i = 0; i < 0x1000; i += 4) Store32(base, data + i, rng.Next() % 8 == 0 ? rng.Next() : uint32_t(rng.Between(-2, 250000)));
    const uint32_t actors = data, entries = data + 0x40, pairs = data + 0x800, nations = data + 0x900;
    Store32(base, actors + 0xC, uint32_t(rng.Between(0, 20)));
    Store32(base, actors + 0x10, entries);
    Store32(base, actors + 0x1C, uint32_t(rng.Between(-1, 20)));
    Store32(base, actors + 0x20, entries);
    for (uint32_t i = 0; i < 20; ++i) {
      Store8(base, entries + i * kActorSize + 0x2C, uint8_t(rng.Between(0, 2)));
      Store8(base, entries + i * kActorSize + 0x30, uint8_t(rng.Chance(50) ? 0 : rng.Between(1, 255)));
    }
    Store32(base, actors + 0x54, uint32_t(rng.Between(0, 16)));
    Store32(base, actors + 0x58, pairs);
    Store32(base, actors + 0x6C, nations);
    Store32(base, nations + 0xC, uint32_t(rng.Between(0, 17)));
    Store32(base, out + 0x100, uint32_t(rng.Between(-1, 22)));
    for (size_t index = 0; index < std::size(kFunctions); ++index) {
      if (index == kMap_Unit_OnListedTile) continue;  // needs the battle; checked on the game's calls
      const Function& f = kFunctions[index];
      PPCContext c = saved;
      c.r1.u64 = stack;
      c.r3.u64 = fade;
      c.r4.u64 = rng.Next();
      c.r5.u64 = rng.Next();
      c.f1.f64 = rng.Chance(15) ? double(rng.Between(-1, 2)) : double(float(rng.Between(-500, 1500)) / 1000.0f);
      c.f2.f64 = double(float(rng.Between(0, 3000)) / 1000.0f);
      const uint32_t step = fade + kSteps + uint32_t(rng.Between(0, 3)) * kStepSize;
      const uint32_t sequence = fade + kSequences + uint32_t(rng.Between(0, 1)) * kSequenceSize;
      switch (index) {
        case kMap_Bearing_FromLetter:
          c.r3.u64 = (rng.Chance(50) ? std::u16string_view(u"ENSWX")[rng.Between(0, 4)] : rng.Next() & 0x7F) |
                     (rng.Chance(20) ? rng.Next() << 16 : 0);
          break;
        case kMap_Actors_FindById:
          c.r4.u64 = rng.Chance(70) ? Load32(base, entries + uint32_t(rng.Between(0, 21)) * kActorSize) : rng.Next();
          [[fallthrough]];
        case kMap_Actors_At:
          if (index == kMap_Actors_At) c.r4.u64 = uint32_t(rng.Between(-2, 22));
          [[fallthrough]];
        case kMap_Actors_CountRecruits:
        case kMap_MapEvents_AddNation:
          c.r3.u64 = actors;
          break;
        case kMap_MapEvents_FindValue:
          c.r3.u64 = actors;
          c.r4.u64 = rng.Chance(70) ? Load32(base, pairs + uint32_t(rng.Between(0, 17)) * 8) : rng.Next();
          break;
        case kMap_Actors_CollectShown:
          c.r3.u64 = actors;
          c.r4.u64 = out + 0x100;
          c.r5.u64 = out + 0x200;
          break;
        case kMap_Pairs_AnyPositive: c.r3.u64 = data + 0x40 + uint32_t(rng.Between(0, 64)) * 4; break;
        case kMap_Color4_Scale: color(out); c.r3.u64 = out; break;
        case kMap_Color4_AddClamped: color(out); color(out + 0x10); c.r3.u64 = out; c.r4.u64 = out + 0x10; break;
        case kMap_FadeStep_Color: c.r3.u64 = step; c.r5.u64 = out; break;
        case kMap_FadeStep_Set: color(out); color(out + 0x10); c.r3.u64 = step; c.r4.u64 = out; c.r5.u64 = out + 0x10; break;
        case kMap_FadeSequence_Color: c.r3.u64 = sequence; c.r4.u64 = out; break;
        case kMap_FadeSequence_Restart:
        case kMap_FadeSequence_Advance: c.r3.u64 = sequence; break;
        case kMap_Overlay_Reset:
        case kMap_Overlays_FindFree:
          c.r3.u64 = data;
          if (rng.Chance(50)) Store32(base, data + 0x18, 0);
          if (rng.Chance(50)) Store32(base, data + 0x38, 0);
          break;
        default: break;
      }
      std::vector<Range> ranges = OutputsOf(f, c, base);
      ranges.push_back({fade, 0x180});
      ranges.push_back({data, 0x1000});
      ranges.push_back({out, 0x300});
      Compare(f, c, base, ranges);
    }
  }
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 battlemap] self-test: {} cases, {} differ", g_cases.exchange(0), g_failures.load());
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  static std::atomic<bool> tested{false};
  if (!tested.exchange(true)) SelfTest(ctx, base);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 battlemap] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 battlemap] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_MAP(name, symbol, result, output)                                       \
  REX_HOOK_RAW(symbol) {                                                            \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kMap_##name, ctx, base);               \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 battlemap] first call: " #name);  \
    Native_##name(ctx, base);                                                       \
  }
#include "sites/retail/battlemap_sites.h"

#endif  // SF3_RETAIL
