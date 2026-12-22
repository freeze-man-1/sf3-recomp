// sf3 - scene state nodes, native (retail build). See src/sites/retail/scenes_sites.h for the list.
//
// A scene is a tree of state nodes (StateNode_Update 821752D0): +4 the parent, +10 the current
// child, +14 the pending one. These follow the originals exactly.
//
// SF3_NATIVE_SCENES=off runs the recompiled originals. =check runs, for every call the game makes,
// the native version (without its closing call to another function) and then the original on the
// same memory, and compares what they wrote.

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

#define SF3_SCENE(name, symbol, output)                         \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/scenes_sites.h"
#undef SF3_SCENE

// Sf3Audio_PlayCue(manager, cue, 0, 0). Declared from its bare address: tools/leafgen.py takes a
// function named in src/ as hooked by hand and would drop the self-test stub it makes for this one.
#define SF3_GUEST(address) sub_##address
extern "C" void SF3_GUEST(8217D238)(PPCContext& __restrict, u8*);

namespace {

using namespace sf3;

// The body of each function, up to its closing call; Native_* is the whole function.

// MSOrganize_Enter: +40 the number of characters (read again each time round, as the original
// does), +44 the first, linked by +14; each goes into the next slot from +58, and +54 counts them.
void Body_MSOrganize_Enter(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  uint32_t node = Load32(base, self + 0x44);
  if (int32_t(Load32(base, self + 0x40)) <= 0) return;
  uint32_t slot = self + 0x58;
  int32_t i = 0;
  do {
    Store32(base, slot, node);
    ++i;
    Store32(base, self + 0x54, Load32(base, self + 0x54) + 1);
    node = Load32(base, node + 0x14);
    slot += 4;
  } while (i < int32_t(Load32(base, self + 0x40)));
}
void Native_MSOrganize_Enter(PPCContext& ctx, u8* base) {
  Body_MSOrganize_Enter(ctx, base);
  // The original jumps on with the open sound: PlayCue([825E2834], 82001A9C, 0, 0).
  Call(SF3_GUEST(8217D238), ctx, base, Load32(base, 0x825E2834), 0x82001A9C, 0, 0);
}

// BSImpulse_Setup(node, command): +44..+58 cleared, +1B0 = +1AC, +3C the command, the floats at
// +38, +1A4 and +1A8 set to the constant at 82000CDC, +34 = 1, and no child (+10, +14).
void Body_BSImpulse_Setup(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  for (uint32_t i = 0; i < 6; ++i) Store32(base, self + 0x44 + i * 4, 0);
  Store32(base, self + 0x1B0, Load32(base, self + 0x1AC));
  Store32(base, self + 0x3C, ctx.r4.u32);
  Store32(base, self + 0x40, 0);
  Store32(base, self + 0x1B4, 0);
  const uint32_t k = Load32(base, 0x82000CDC);
  Store32(base, self + 0x1B8, 0);
  Store32(base, self + 0x38, k);
  Store32(base, self + 0x1BC, 0);
  Store32(base, self + 0x1A4, k);
  Store32(base, self + 0x30, 0);
  Store32(base, self + 0x1A8, k);
  Store32(base, self + 0x34, 1);
  Store32(base, self + 0x10, 0);
  Store32(base, self + 0x14, 0);
}
void Native_BSImpulse_Setup(PPCContext& ctx, u8* base) { Body_BSImpulse_Setup(ctx, base); }

// ================================================================================================
// Check (SF3_NATIVE_SCENES=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Output { Organize, Impulse };
struct Function {
  const char* name;
  GuestFn original;
  NativeFn body;
  Output output;
};
#define SF3_SCENE(name, symbol, output) {#name, __imp__##symbol, Body_##name, Output::output},
const Function kFunctions[] = {
#include "sites/retail/scenes_sites.h"
};
#undef SF3_SCENE
#define SF3_SCENE(name, symbol, output) kScene_##name,
enum FunctionIndex {
#include "sites/retail/scenes_sites.h"
};
#undef SF3_SCENE

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_SCENES");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 scenes] scene state nodes: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "native, then the originals, compared (SF3_NATIVE_SCENES=check)"
                                    : "recompiled originals (SF3_NATIVE_SCENES=off)");
    return m;
  }();
  return mode;
}

struct Range {
  uint32_t at, size;
};
std::atomic<uint32_t> g_calls[std::size(kFunctions)];
std::atomic<int> g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 scenes] {} differs: {}", name, what);
}

bool Plausible(uint32_t a) { return a >= 0x10000 && a < 0xF0000000u; }

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  std::vector<Range> out;
  const uint32_t self = ctx.r3.u32;
  switch (f.output) {
    case Output::Organize: {
      const int32_t n = std::clamp(int32_t(Load32(base, self + 0x40)), 0, 1024);
      out.push_back({self + 0x54, 4 + uint32_t(n) * 4});
      break;
    }
    case Output::Impulse: out.push_back({self + 0x10, 0x1C0 - 0x10}); break;
  }
  std::erase_if(out, [](const Range& r) { return !Plausible(r.at) || r.size == 0; });
  return out;
}

void Compare(const Function& f, PPCContext& ctx, u8* base) {
  const std::vector<Range> ranges = OutputsOf(f, ctx, base);
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  f.body(ctx, base);
  for (const Range& r : ranges) native.insert(native.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data();
  for (const Range& r : ranges) {
    std::memcpy(base + r.at, from, r.size);
    from += r.size;
  }
  ctx = args;
  f.original(ctx, base);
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
  Compare(f, ctx, base);
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 scenes] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 1000 == 0)
    REXLOG_INFO("[sf3 scenes] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_SCENE(name, symbol, output)                                        \
  REX_HOOK_RAW(symbol) {                                                       \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                               \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                 \
    if (mode == Mode::kCheck) return Checked(kScene_##name, ctx, base);        \
    static std::atomic_flag called;                                            \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 scenes] first call: " #name); \
    Native_##name(ctx, base);                                                  \
  }
#include "sites/retail/scenes_sites.h"

#endif  // SF3_RETAIL
