// sf3 - the battle's AI, actions and effects, native (retail build): the list, the hooks and the
// check. The code itself is in
//   sf3_battlecombat_ai.cpp       the AI's states, its targets, boost points, an attack's area
//   sf3_battlecombat_plan.cpp     the AI's decision (AiPlan_Actions)
//   sf3_battlecombat_actions.cpp  the attack, its hits and what they do, turn order, rewards
//   sf3_battlecombat_effects.cpp  units flying and being pulled, effect tasks and their lists
//
// leafgen: calls only.
//
// SF3_NATIVE_BATTLECOMBAT=off runs the recompiled originals. =check runs, for every call the game
// makes, the original once from a copy that records its loads, stores and calls, then the native
// version on that record, and logs any difference (sf3_trace.h). It needs a build with
// generated/retail/sf3_trace_orig.inc (python3 tools/tracegen.py). tools/tracecheck/run.sh makes the
// same comparison on made-up data without the game.

#ifdef SF3_RETAIL

#include <cstdint>
#include <iterator>

#include "sf3_trace.h"

#ifndef SF3_COMBAT_SITES
#define SF3_COMBAT_SITES "sites/retail/battlecombat_sites.h"
#endif

#define SF3_COMBAT(name, symbol, result)                       \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);         \
  namespace sf3::combat {                                      \
  void Native_##name(PPCContext& ctx, u8* base);               \
  }
#include SF3_COMBAT_SITES
#undef SF3_COMBAT

namespace {
constexpr uint32_t AddressOf(const char* symbol) {  // "sub_82114648"
  uint32_t v = 0;
  for (const char* c = symbol + 4; *c; ++c) v = v << 4 | uint32_t(*c <= '9' ? *c - '0' : *c - 'A' + 10);
  return v;
}
}  // namespace

#ifdef SF3_TRACE_OFFLINE

namespace sf3::combat {
#define SF3_COMBAT(name, symbol, result) {#name, AddressOf(#symbol), nullptr, Native_##name, trace::Result::result},
const trace::Function kFunctions[] = {
#include SF3_COMBAT_SITES
};
#undef SF3_COMBAT
extern const trace::Function* const kFunctionTable;
extern const int kFunctionCount;
const trace::Function* const kFunctionTable = kFunctions;
const int kFunctionCount = int(std::size(kFunctions));
}  // namespace sf3::combat

#else  // in the game

#include <atomic>
#include <cstdlib>
#include <map>
#include <mutex>
#include <string>
#include <string_view>

#include <rex/logging/log_category.h>

#include "sf3_journal.h"

namespace {

using namespace sf3;

#define SF3_COMBAT(name, symbol, result) \
  {#name, AddressOf(#symbol), __imp__##symbol, combat::Native_##name, trace::Result::result},
const trace::Function kFunctions[] = {
#include SF3_COMBAT_SITES
};
#undef SF3_COMBAT
#define SF3_COMBAT(name, symbol, result) kCombat_##name,
enum FunctionIndex {
#include SF3_COMBAT_SITES
};
#undef SF3_COMBAT

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_BATTLECOMBAT");
    const std::string_view v = value ? value : "";
    Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    if (m == Mode::kCheck && !trace::Available(kFunctions[0].address)) {
      REXLOG_WARN("[sf3 battlecombat] no check: this build has no generated/retail/sf3_trace_orig.inc "
                  "(run tools/tracegen.py, then build); running the originals");
      m = Mode::kOff;
    }
    if (m == Mode::kCheck) trace::g_on = true;
    REXLOG_INFO("[sf3 battlecombat] battle AI, actions and effects ({} functions): {}", std::size(kFunctions),
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_BATTLECOMBAT=check)"
                                    : "recompiled originals (SF3_NATIVE_BATTLECOMBAT=off)");
    return m;
  }();
  return mode;
}

std::atomic<uint32_t> g_called[std::size(kFunctions)];

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const trace::Function& f = kFunctions[index];
  static std::atomic<uint32_t> total{0}, failures{0};
  const std::string why = trace::Check(f, ctx, base);
  if (!why.empty()) {
    static std::mutex mutex;
    static std::map<uint32_t, int> reported;
    ++failures;
    std::lock_guard lock(mutex);
    if (reported[index]++ < 5) REXLOG_WARN("[sf3 battlecombat] {} differs: {}", f.name, why);
  }
  static std::atomic<int> different{0};
  if (g_called[index]++ == 0)
    REXLOG_INFO("[sf3 battlecombat] first checked call: {} ({} of {} functions called)", f.name, ++different, std::size(kFunctions));
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 battlecombat] {} calls checked, {} differences so far", n, failures.load());
}

inline void Run(uint32_t index, PPCContext& ctx, u8* base) {
  const Mode mode = GetMode();
  const trace::Function& f = kFunctions[index];
  if (mode == Mode::kOff) return f.original(ctx, base);
  if (mode == Mode::kCheck) return Checked(index, ctx, base);
  if (g_called[index].load(std::memory_order_relaxed) == 0 && g_called[index]++ == 0)
    REXLOG_INFO("[sf3 battlecombat] first call: {}", f.name);
  f.native(ctx, base);
}

}  // namespace

// Three of the functions are hooked by sf3_battleqol.cpp already, which calls these for the game's
// own part.
#define SF3_COMBAT_WRAPPED
#define SF3_COMBAT(name, symbol, result) \
  extern "C" void sf3_combat_##symbol(PPCContext& ctx, u8* base) { Run(kCombat_##name, ctx, base); }
#include SF3_COMBAT_SITES
#undef SF3_COMBAT
#undef SF3_COMBAT_WRAPPED

#define SF3_COMBAT_HOOKED
#define SF3_COMBAT(name, symbol, result) \
  REX_HOOK_RAW(symbol) {                 \
    if (::sf3::Journaling()) [[unlikely]] /* another area's check records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);  \
    Run(kCombat_##name, ctx, base);      \
  }
#include SF3_COMBAT_SITES
#undef SF3_COMBAT
#undef SF3_COMBAT_HOOKED

#endif  // SF3_TRACE_OFFLINE

#endif  // SF3_RETAIL
