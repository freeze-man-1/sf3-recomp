// sf3 - the roster queries, stage object manager and motion helpers, native (retail build).
//
// SF3_NATIVE_STAGEOBJ=off runs the recompiled originals. =check runs the originals, and
//   - on the first call, runs the functions that only touch their arguments on random inputs
//     (SF3_STAGEOBJ_TEST_SEED),
//   - for every call the game makes, runs the native version too and compares.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <climits>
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

#define SF3_STAGE(name, symbol, result, output)                 \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/stageobj_sites.h"
#undef SF3_STAGE

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0088)  // Table_FindByIndexOfId
SF3_GUEST(sub_820C38A8)  // RecordId32_Get
SF3_GUEST(sub_820CB930)  // TableDirect_FindById
SF3_GUEST(sub_820D19F0)  // CharStatus_ServesOtherNation
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }

constexpr uint32_t kManager = 0x825E1808;  // the stage object manager
constexpr uint32_t kDisplay = 0x825E89E4;  // +4 the display scale (float)
constexpr uint32_t kRectScale = 0x82001730;  // 0.6222f
constexpr uint32_t kEntry = 0xB8;          // a roster entry

// The roster's entries, through its virtual base: [this + [[this+4]+4] + 0x10].
uint32_t VirtualBase(const u8* base, uint32_t self) { return self + Load32(base, Load32(base, self + 4) + 4); }
uint32_t Entries(const u8* base, uint32_t self) { return Load32(base, VirtualBase(base, self) + 0x10); }

// (roster, n): up to 32 reserve slots; the end of the used entries moves with it.
void Native_Roster_SetReserve(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const int32_t n = S32(ctx.r4.u64);
  if (n > 32) return Ret(ctx, 0);
  Store32(base, self + 0x14, uint32_t(n));
  Store32(base, VirtualBase(base, self) + 0xC, Load32(base, self + 0x10) + uint32_t(n));
  Ret(ctx, 1);
}

// (roster, nation, count in/out, out or 0): the characters of a nation, into out (at most the count
// passed in; 0 if out fills up), counting all of them.
template <typename Want, typename Value>
uint32_t ListNation(u8* base, uint32_t self, int32_t nation, uint32_t count, uint32_t out, Want want, Value value) {
  const int32_t room = std::max(LoadS32(base, count), 0);
  Store32(base, count, 0);
  const uint32_t first = Entries(base, self);
  const uint32_t end = Load32(base, self + 0x10) * kEntry + first;
  for (uint32_t e = first; e != end; e += kEntry) {
    if (int32_t(Load8(base, Load32(base, e) + 1) & 0x7F) != nation || !want(e)) continue;
    if (out != 0) {
      const int32_t n = LoadS32(base, count);
      if (!(n < room)) return 0;
      Store32(base, uint32_t(n) * 4 + out, value(e));
    }
    Store32(base, count, Load32(base, count) + 1);
  }
  return 1;
}
void Native_Roster_ListNation(PPCContext& ctx, u8* base) {
  Ret(ctx, ListNation(base, ctx.r3.u32, S32(ctx.r4.u64), ctx.r5.u32, ctx.r6.u32, [](uint32_t) { return true; },
                      [](uint32_t e) { return e; }));
}
// The same for the characters that serve another nation; out gets their ids (status +38).
void Native_Roster_ListNationIds(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x90);
  Ret(ctx, ListNation(
               base, ctx.r3.u32, S32(ctx.r4.u64), ctx.r5.u32, ctx.r6.u32,
               [&](uint32_t e) { return S32(Call(sub_820D19F0, ctx, base, e)) != 0; },
               [&](uint32_t e) { return Load32(base, Load32(base, e) + 0x38); }));
}

void Native_CharStatus_IsNation11To14(PPCContext& ctx, u8* base) {
  const int32_t nation = int8_t(Load8(base, Load32(base, ctx.r3.u32) + 9));
  Ret(ctx, nation >= 11 && nation <= 14);
}

// 1..10: 3, 3, 2, 3, 2, 1, 1, 1, 2, 2 (anything else reads the stack; left to the original).
void Native_Nation_TierOf(PPCContext& ctx, u8* base) {
  static constexpr uint8_t kTiers[10] = {3, 3, 2, 3, 2, 1, 1, 1, 2, 2};
  const int32_t n = S32(ctx.r4.u64);
  if (n < 1 || n > 10) return __imp__sub_820D38C0(ctx, base);
  Ret(ctx, kTiers[n - 1]);
}

void Native_StageObjects_SetLoaders(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 8, 0);
  Store32(base, self + 4, 0x820D39E8);     // the model loader (INGAME\%07d.XXM)
  Store32(base, self + 0xC, 0x820D3A70);   // the animation loader (INGAME\%07d.anm)
  Store32(base, self + 0x10, 0);
  Store32(base, self + 0x14, 0x820D3AE8);
  Store32(base, self + 0x18, 0x823A73A8);  // EmptyFunction
  Store32(base, self + 0x8C, 0x820D3A50);
  Store32(base, self + 0x90, 0x820D3AC8);
}
void Native_StageObjects_Instance(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, kManager)); }
void Native_StageObjects_IsLoading(PPCContext& ctx, u8* base) { Ret(ctx, (Load32(base, ctx.r3.u32 + 0x88) & 0xF) != 0); }
void Native_StageObjects_Construct(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 0x20, 0);
  Store32(base, self, 0x820016F0);
  for (uint32_t at : {0x1Cu, 0x28u, 0x2Cu, 0x88u, 0x24u}) Store32(base, self + at, 0);
  Store32(base, kManager, self);
}
void Native_StageObjects_Stage(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r3.u32 + 0x28)); }
void Native_StageObjects_Camera(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r3.u32 + 0x2C)); }

// fctiwz: toward zero; NaN and too small give INT_MIN, too large INT_MAX.
uint32_t ToIntTowardZero(double v) {
  if (std::isnan(v) || v < double(INT_MIN)) return uint32_t(INT_MIN);
  if (v >= double(INT_MAX)) return uint32_t(INT_MAX);
  return uint32_t(int32_t(v));
}
// (rect, a, b, x f1, y f2): +4/+8 (or +C/+10) a and b, +14/+18 (or +1C/+20) x and y scaled.
void SetRect(PPCContext& ctx, u8* base, uint32_t ints, uint32_t sizes) {
  const uint32_t self = ctx.r3.u32;
  const double scale = LoadF32(base, Load32(base, kDisplay) + 4), k = LoadF32(base, kRectScale);
  Store32(base, self + ints, ctx.r4.u32);
  Store32(base, self + ints + 4, ctx.r5.u32);
  const float x = float(double(float(scale * ctx.f1.f64)) * k);
  const float y = float(double(float(scale * ctx.f2.f64)) * k);
  Store32(base, self + sizes, ToIntTowardZero(x));
  Store32(base, self + sizes + 4, ToIntTowardZero(y));
}
void Native_ScreenRect_SetFrom(PPCContext& ctx, u8* base) { SetRect(ctx, base, 4, 0x14); }
void Native_ScreenRect_SetTo(PPCContext& ctx, u8* base) { SetRect(ctx, base, 0xC, 0x1C); }

void Native_Motions_At(PPCContext& ctx, u8* base) {
  const int32_t i = S32(ctx.r4.u64);
  const uint32_t self = ctx.r3.u32;
  Ret(ctx, i >= 0 && i < LoadS32(base, self + 0x18) ? Load32(base, self + 0x1C) + uint32_t(i) * 8 : 0);
}
// Thunks from an interface pointer to the object (its offset is the word before it).
void Native_MotionTable_RecordId(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = ctx.r3.u32 - Load32(base, ctx.r3.u32 - 4);
  sub_820C38A8(ctx, base);
}
void Native_MotionTable_FindById(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = uint32_t(ctx.r3.u32 - Load32(base, ctx.r3.u32 - 4) - 0x14);
  sub_820CB930(ctx, base);
}
void Native_MotionTable_Count(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r4.u32 + 0x14)); }
void Native_MotionTable_FindByIndex(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = uint32_t(ctx.r3.u32 - 0xBC0);
  sub_820C0088(ctx, base);
}
void Native_MotionTable_CountThunk(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r4.u32 + 0x14)); }
void Native_MotionPlayer_SetVtable(PPCContext& ctx, u8* base) { Store32(base, ctx.r3.u32, 0x82001798); }
void Native_MotionPlayer_Stop(PPCContext& ctx, u8* base) {
  Store32(base, ctx.r3.u32 + 8, 2);
  Store32(base, ctx.r3.u32 + 0x14, 0);
}

// --- Check ----------------------------------------------------------------------------------------

enum class Result { Int, Void };
enum class Output { None, Roster, List, Manager, ManagerAndInstance, Rect, Word0, Player };
using NativeFn = void (*)(PPCContext&, u8*);
using GuestFn = void (*)(PPCContext& __restrict, u8*);
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_STAGE(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/stageobj_sites.h"
};
#undef SF3_STAGE
#define SF3_STAGE(name, symbol, result, output) kStage_##name,
enum FunctionIndex {
#include "sites/retail/stageobj_sites.h"
};
#undef SF3_STAGE

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_STAGEOBJ");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 stageobj] roster, stage objects and motions: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_STAGEOBJ=check)"
                                    : "recompiled originals (SF3_NATIVE_STAGEOBJ=off)");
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
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 stageobj] {} differs: {}", name, what);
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
    Fail(f.name, std::format("r3 is {:08X}, native {:08X} (args {:08X} {:08X} {:08X} {:08X})", ctx.r3.u32, n3,
                             args.r3.u32, args.r4.u32, args.r5.u32, args.r6.u32));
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
    case Output::Roster: return {{r3, 0x20}, {VirtualBase(base, r3) + 0xC, 4}};
    case Output::List: {
      const uint32_t room = uint32_t(std::clamp(LoadS32(base, ctx.r5.u32), 0, 0x400));
      return {{ctx.r5.u32, 4}, {ctx.r6.u32, room * 4}};
    }
    case Output::Manager: return {{r3, 0x94}};
    case Output::ManagerAndInstance: return {{r3, 0x94}, {kManager, 4}};
    case Output::Rect: return {{r3, 0x24}};
    case Output::Word0: return {{r3, 4}};
    case Output::Player: return {{r3, 0x18}};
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

// The functions that only touch their arguments, in a block of their own (the stack 0x100 inside
// its end). The roster gets a virtual base and a table of entries pointing to random statuses.
void SelfTest(PPCContext& ctx, u8* base) {
  constexpr uint32_t kRegion = 0x8000;
  const PPCContext saved = ctx;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  ctx = saved;
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const uint32_t obj = R, vbtable = R + 0x100, statuses = R + 0x200, entries = R + 0x1200, out = R + 0x5000,
                 count = R + 0x5800, data = R + 0x5900, stack = R + kRegion - 0x100;
  const char* seed = std::getenv("SF3_STAGEOBJ_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  const uint32_t saved_manager = Load32(base, kManager);
  const uint32_t display = Load32(base, kDisplay);
  for (int n = 0; n < 2000; ++n) {
    const uint32_t chars = uint32_t(rng.Between(0, 60));
    for (uint32_t i = 0; i < 0x1000; i += 4) Store32(base, statuses + i, rng.Next());
    for (uint32_t i = 0; i < 64; ++i) {
      Store32(base, entries + i * kEntry, statuses + uint32_t(rng.Between(0, 0x3F)) * 0x40);
      Store8(base, statuses + i * 0x40 + 1, uint8_t(rng.Between(0, 5) | (rng.Chance(50) ? 0x80 : 0)));
    }
    for (uint32_t i = 0; i < 0x100; i += 4) Store32(base, data + i, rng.Next());
    const uint32_t vb = uint32_t(rng.Between(0x20, 0x60)) & ~3u;
    Store32(base, obj + 4, vbtable);
    Store32(base, vbtable + 4, vb);
    Store32(base, obj + vb + 0x10, entries);
    Store32(base, obj + 0x10, chars);
    for (const uint32_t index : {kStage_Roster_SetReserve, kStage_Roster_ListNation, kStage_CharStatus_IsNation11To14,
                                 kStage_Nation_TierOf, kStage_StageObjects_SetLoaders, kStage_StageObjects_IsLoading,
                                 kStage_StageObjects_Construct, kStage_StageObjects_Stage, kStage_StageObjects_Camera,
                                 kStage_ScreenRect_SetFrom, kStage_ScreenRect_SetTo, kStage_Motions_At,
                                 kStage_MotionTable_Count, kStage_MotionTable_CountThunk,
                                 kStage_MotionPlayer_SetVtable, kStage_MotionPlayer_Stop}) {
      const Function& f = kFunctions[index];
      PPCContext c = saved;
      c.r1.u64 = stack;
      c.r3.u64 = data;
      c.r4.u64 = data + uint32_t(rng.Between(0, 0x20)) * 4;
      c.r5.u64 = rng.Next();
      c.f1.f64 = double(float(rng.Between(-5000, 5000)) / 7.0f);
      c.f2.f64 = rng.Chance(5) ? NAN : double(float(rng.Between(-5000, 5000)) / 3.0f);
      switch (index) {
        case kStage_Roster_SetReserve:
          c.r3.u64 = obj;
          c.r4.u64 = uint32_t(rng.Between(-3, 40));
          break;
        case kStage_Roster_ListNation:
          c.r3.u64 = obj;
          c.r4.u64 = uint32_t(rng.Between(0, 5));
          c.r5.u64 = count;
          Store32(base, count, uint32_t(rng.Between(-2, 70)));
          c.r6.u64 = rng.Chance(20) ? 0 : out;
          break;
        case kStage_CharStatus_IsNation11To14:
          c.r3.u64 = data;
          Store32(base, data, statuses + uint32_t(rng.Between(0, 0x3F)) * 0x40);
          Store8(base, Load32(base, data) + 9, uint8_t(rng.Between(8, 16)));
          break;
        case kStage_Nation_TierOf: c.r4.u64 = uint32_t(rng.Between(1, 10)); break;
        case kStage_Motions_At:
          Store32(base, data + 0x18, uint32_t(rng.Between(-2, 20)));
          c.r4.u64 = uint32_t(rng.Between(-3, 25));
          break;
        default: break;
      }
      Compare(f, c, base, OutputsOf(f, c, base));
    }
  }
  Store32(base, kManager, saved_manager);
  Store32(base, kDisplay, display);
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 stageobj] self-test: {} cases, {} differ", g_cases.exchange(0), g_failures.load());
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  static std::atomic<bool> tested{false};
  if (!tested.exchange(true)) SelfTest(ctx, base);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 stageobj] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 stageobj] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_STAGE(name, symbol, result, output)                                     \
  REX_HOOK_RAW(symbol) {                                                            \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kStage_##name, ctx, base);             \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 stageobj] first call: " #name);   \
    Native_##name(ctx, base);                                                       \
  }
#include "sites/retail/stageobj_sites.h"

#endif  // SF3_RETAIL
