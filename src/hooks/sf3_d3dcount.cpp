// sf3 - counts of the calls into the game's D3D library, for naming its API (SF3_D3D_COUNT=1).
//
// Every function of the library at 82186B60-821B0000 that has a leaf hook (sf3_leaf.cpp) counts
// itself through SF3_D3D_COUNT_HIT; the entry points without one get a counting hook here. Every
// 10 s the log gets each called function's calls per frame and the arguments (r3-r8) of its first
// calls, then the counts start again. Off by default: the check is one load of a constant bool.

#ifdef SF3_RETAIL

#include "sf3_d3dcount.h"
#include "sf3_journal.h"

#include <algorithm>
#include <array>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include <string>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

namespace sf3::d3dcount {

const bool g_on = [] {
  const char* env = std::getenv("SF3_D3D_COUNT");
  return env && *env == '1';
}();

namespace {

constexpr size_t kSlots = (kHi - kLo) / 4;
constexpr int kSamples = 3;

struct Sample {
  uint32_t r[6];
};

std::array<std::atomic<uint32_t>, kSlots> g_calls{};
std::mutex g_mutex;
std::array<std::vector<Sample>, kSlots>* g_samples = new std::array<std::vector<Sample>, kSlots>();
std::atomic<uint32_t> g_frames{0};
std::chrono::steady_clock::time_point g_start = std::chrono::steady_clock::now();

}  // namespace

void Hit(uint32_t address, const PPCContext& ctx) {
  const size_t slot = (address - kLo) / 4;
  const uint32_t n = g_calls[slot].fetch_add(1, std::memory_order_relaxed);
  if (n < kSamples) {
    std::lock_guard lock(g_mutex);
    auto& s = (*g_samples)[slot];
    if (s.size() < kSamples)
      s.push_back({{ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32, ctx.r8.u32}});
  }
}

void OnFrame() {
  if (!g_on) return;
  g_frames.fetch_add(1, std::memory_order_relaxed);
  const auto now = std::chrono::steady_clock::now();
  if (now - g_start < std::chrono::seconds(10)) return;
  const uint32_t frames = std::max(1u, g_frames.exchange(0));
  std::vector<std::pair<uint32_t, uint32_t>> hits;  // (calls, slot)
  for (size_t i = 0; i < kSlots; ++i)
    if (uint32_t n = g_calls[i].exchange(0, std::memory_order_relaxed)) hits.push_back({n, uint32_t(i)});
  std::sort(hits.rbegin(), hits.rend());
  REXLOG_INFO("[sf3 d3d] {} frames, {} functions called", frames, hits.size());
  std::lock_guard lock(g_mutex);
  for (const auto& [n, slot] : hits) {
    std::string args;
    for (const auto& s : (*g_samples)[slot]) {
      char text[96];
      std::snprintf(text, sizeof(text), " (%08X %08X %08X %08X %08X %08X)", s.r[0], s.r[1], s.r[2],
                    s.r[3], s.r[4], s.r[5]);
      args += text;
    }
    REXLOG_INFO("[sf3 d3d] {:08X} {:9.2f} a frame{}", kLo + slot * 4, double(n) / frames, args);
    (*g_samples)[slot].clear();
  }
  g_start = now;
}

}  // namespace sf3::d3dcount

// Entry points the game calls that have no leaf hook (the 2948/293C/2E4C setters, hooked in
// sf3_xapi.cpp and named already, are not counted).
#define SF3_D3D_COUNTED(address)                                       \
  extern "C" void __imp__sub_##address(PPCContext& __restrict, u8*);   \
  REX_HOOK_RAW(sub_##address) {                                        \
    if (sf3::Journaling()) [[unlikely]] /* a journal check records it */ \
      return sf3::JournalCall(0x##address, sub_##address, ctx, base);    \
    SF3_D3D_COUNT_HIT(0x##address##u, ctx);                            \
    __imp__sub_##address(ctx, base);                                   \
  }
SF3_D3D_COUNTED(82187B20)
SF3_D3D_COUNTED(82188088)
SF3_D3D_COUNTED(82189480)
SF3_D3D_COUNTED(8218AD00)
SF3_D3D_COUNTED(8218B048)
SF3_D3D_COUNTED(8218CD40)
SF3_D3D_COUNTED(8218CE20)
SF3_D3D_COUNTED(8218D0C0)
SF3_D3D_COUNTED(8218D3C0)
SF3_D3D_COUNTED(8218D5D8)
SF3_D3D_COUNTED(8218E740)
SF3_D3D_COUNTED(8218FEA8)
SF3_D3D_COUNTED(82194B68)
SF3_D3D_COUNTED(82194C38)
SF3_D3D_COUNTED(82194D60)
SF3_D3D_COUNTED(82195748)
SF3_D3D_COUNTED(821971F0)
SF3_D3D_COUNTED(82197708)
// Every other function of the library without a hook (draws, resolves, clears, internals).
#include "sf3_d3dcount_all.inc"
#undef SF3_D3D_COUNTED

#endif  // SF3_RETAIL
