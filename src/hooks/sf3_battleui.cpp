// sf3 - the battle stage and the battle UI, native (retail build): the hooks and the check. The
// functions are in sf3_battleui_stage.cpp, _boards.cpp, _menus.cpp and _numbers.cpp. See
// src/sites/retail/battleui_sites.h for the list and NOTES.md ("Battle stage and battle UI") for how
// they fit together.
//
// SF3_NATIVE_BATTLEUI=off runs the recompiled originals. =check runs, for every call the game
// makes, the native version and then a traced copy of the original (tools/refgen.py) that answers
// its calls from the native run, and compares the calls, the memory written and the result
// (src/hooks/sf3_battleui_check.h). Without the traced copies (no Python at build time) check runs
// the native versions alone and says so.

#ifdef SF3_RETAIL

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <format>
#include <map>
#include <mutex>
#include <set>
#include <string>
#include <string_view>
#include <tuple>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_battleui.h"
#include "sf3_battleui_check.h"
#include "sf3_guest.h"
#include "sf3_journal.h"
#if __has_include("sf3_battleui_ref.inc")
#define SF3_HAVE_REFS 1
#include "sf3_retail_pch.h"
#endif

#define SF3_BATTLEUI(name, symbol, result)                      \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/battleui_sites.h"
#undef SF3_BATTLEUI

namespace {

// ================================================================================================
// Dispatch and check (SF3_NATIVE_BATTLEUI=check)
// ================================================================================================

#ifdef SF3_HAVE_REFS
// The traced copies of the originals, with their own memory macros (the rest of this file has no
// use for the recompiler's).
#include "sf3_ref_macros.h"
#include "sf3_battleui_ref.inc"
constexpr bool kHaveRefs = true;
sf3::GuestFn RefOf(uint32_t address) {
  for (const RefFunction& r : kRefFunctions)
    if (r.address == address) return r.fn;
  return nullptr;
}
#else
constexpr bool kHaveRefs = false;
sf3::GuestFn RefOf(uint32_t) { return nullptr; }
#endif

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_BATTLEUI");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 battleui] battle stage and UI: {}",
                m == Mode::kNative ? "native"
                : m == Mode::kCheck
                    ? (kHaveRefs ? "native, checked against traced originals (SF3_NATIVE_BATTLEUI=check)"
                                 : "native; no traced originals in this build, so nothing is checked")
                    : "recompiled originals (SF3_NATIVE_BATTLEUI=off)");
    return m;
  }();
  return mode;
}

struct Function {
  const char* name;
  uint32_t address;
  void (*native)(sf3::check::Env);
  sf3::check::Result result;
};
#define SF3_BATTLEUI(name, symbol, result) \
  {#name, uint32_t(std::stoul(std::string(#symbol).substr(4), nullptr, 16)), sf3::battleui::Native_##name, sf3::check::Result::result},
const Function kFunctions[] = {
#include "sites/retail/battleui_sites.h"
};
#undef SF3_BATTLEUI
#define SF3_BATTLEUI(name, symbol, result) kBattleUi_##name,
enum FunctionIndex {
#include "sites/retail/battleui_sites.h"
};
#undef SF3_BATTLEUI

std::atomic<uint32_t> g_calls[std::size(kFunctions)];
std::atomic<uint32_t> g_total{0};
std::atomic<int> g_failures{0};

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  static sf3::GuestFn refs[std::size(kFunctions)];
  static std::once_flag once;
  std::call_once(once, [] {
    int missing = 0;
    for (size_t i = 0; i < std::size(kFunctions); ++i)
      if (!(refs[i] = RefOf(kFunctions[i].address))) ++missing;
    if (missing) REXLOG_INFO("[sf3 battleui] {} functions have no traced original and run unchecked", missing);
  });
  if (!refs[index]) return f.native({ctx, base});
  thread_local std::vector<sf3::check::Recording::Note> notes;
  const std::string what = sf3::check::Run(f.native, refs[index], f.result, ctx, base, notes);
  if (std::getenv("SF3_BATTLEUI_NOTES")) {  // each once, to look through by hand
    static std::mutex mutex;
    static std::set<std::tuple<uint32_t, uint32_t, int>> seen;
    std::lock_guard lock(mutex);
    for (const auto& n : notes)
      if (seen.insert({index, n.target, n.reg}).second)
        REXLOG_INFO("[sf3 battleui] note {} {:08X} {}{}", f.name, n.target, n.reg > 100 ? 'f' : 'r', n.reg % 100);
  }
  if (!what.empty()) {
    static std::mutex mutex;
    static std::map<std::string, int> reported;
    ++g_failures;
    std::lock_guard lock(mutex);
    if (reported[f.name]++ < 3) REXLOG_WARN("[sf3 battleui] {} differs: {}", f.name, what);
  }
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 battleui] first checked call: {}", f.name);
  const uint32_t n = ++g_total;
  if ((n & (n - 1)) == 0 || n % 10000 == 0)
    REXLOG_INFO("[sf3 battleui] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_BATTLEUI(name, symbol, result)                                        \
  REX_HOOK_RAW(symbol) {                                                          \
    if (::sf3::Journaling()) [[unlikely]] /* another area's check records it */    \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);    \
    const Mode mode = GetMode();                                                  \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                    \
    if (mode == Mode::kCheck) return Checked(kBattleUi_##name, ctx, base);        \
    static std::atomic_flag called;                                               \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 battleui] first call: " #name); \
    sf3::battleui::Native_##name({ctx, base});                                                   \
  }
#include "sites/retail/battleui_sites.h"

#endif  // SF3_RETAIL
