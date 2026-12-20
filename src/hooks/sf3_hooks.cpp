// sf3 - ReXGlue Recompiled Project

#include "sf3_generated.h"

#include <rex/ppc/midasm.h>

#include <atomic>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>

// Diagnostic: measure the level of every audio frame the game submits.
// 0x8235A680 is the game's `bl XAudioSubmitRenderDriverFrame`; r4 = guest sample buffer
// (256 samples x 6 channels, big-endian f32). Enabled with SF3_AUDIO_PROBE=1.
namespace {
std::atomic<unsigned> g_frames{0}, g_loud{0}, g_bad{0};
std::atomic<float> g_peak{0.0f};
const bool g_probe = std::getenv("SF3_AUDIO_PROBE") != nullptr;
}  // namespace

REX_MIDASM_HOOK(Sf3AudioProbe, (const uint8_t* samples)) {
  if (!g_probe || !samples) return;
  float peak = 0.0f;
  bool bad = false;
  for (int i = 0; i < 256 * 6; ++i) {
    uint32_t w;
    std::memcpy(&w, samples + i * 4, 4);
    w = __builtin_bswap32(w);
    float f;
    std::memcpy(&f, &w, 4);
    if (!std::isfinite(f)) bad = true;
    else if (std::fabs(f) > peak) peak = std::fabs(f);
  }
  if (bad) ++g_bad;
  if (peak > g_peak.load()) g_peak = peak;
  if (peak > 1e-5f) ++g_loud;
  const unsigned n = ++g_frames;
  if ((n & (n - 1)) == 0 || n % 400 == 0) {
    std::fprintf(stderr, "[sf3 audio] frames=%u nonsilent=%u peak=%.5f nonfinite=%u\n",
                 g_frames.load(), g_loud.exchange(0), g_peak.exchange(0.0f), g_bad.exchange(0));
  }
}

// FIX: voice-mix barrier race (sub_82352CB8, the game's XAudio voice threads on CPU 4 and 5).
// Each participant sets its CPU byte in a shared 8-byte word and spins until the word equals the
// expected pattern; the last one clears it to 0. There is no generation count, so a thread that
// is descheduled while spinning can miss the clear: the other thread has already re-armed the word
// for the next round, and both spin forever (audio callback hangs -> silence). Real hardware never
// deschedules these threads; a 4-core host does. Track a generation per barrier word: a spinner
// whose round already completed returns exactly as if it had seen the clear.
#include <mutex>
#include <thread>
#include <unordered_map>

namespace {
std::atomic<u64>& BarrierGeneration(u32 flag_addr) {
  static std::mutex mutex;
  static std::unordered_map<u32, std::atomic<u64>> generations;
  std::lock_guard lock(mutex);
  return generations[flag_addr];
}
struct BarrierEntry {
  u32 flag_addr = 0;
  std::atomic<u64>* generation = nullptr;
  u64 snapshot = 0;
};
thread_local BarrierEntry t_barrier;
}  // namespace

// Entry, before this thread sets its byte: remember the round it joins.
REX_MIDASM_HOOK(Sf3BarrierEnter, (u32 flag_addr)) {
  if (t_barrier.flag_addr != flag_addr || !t_barrier.generation) {
    t_barrier.flag_addr = flag_addr;
    t_barrier.generation = &BarrierGeneration(flag_addr);
  }
  t_barrier.snapshot = t_barrier.generation->load(std::memory_order_acquire);
}

// Wait: leave once the round completed, and give the host core away while spinning.
REX_MIDASM_RETURN_IF(Sf3BarrierWait, (u32 flag_addr)) {
  if (t_barrier.generation && t_barrier.flag_addr == flag_addr &&
      t_barrier.generation->load(std::memory_order_acquire) != t_barrier.snapshot) {
    return true;
  }
  std::this_thread::yield();
  return false;
}

// Clear, after the last participant zeroed the word: the round is complete.
REX_MIDASM_HOOK(Sf3BarrierDone, (u32 flag_addr)) {
  BarrierGeneration(flag_addr).fetch_add(1, std::memory_order_acq_rel);
}

// Where the bodies above attach: one file per game build, so each build's codegen (which scans
// src/hooks plus its own src/sites/<build>) sees only its own addresses.
#ifdef SF3_RETAIL
#include "sites/retail/hook_sites.h"
#else
#include "sites/devkit/hook_sites.h"
#endif
