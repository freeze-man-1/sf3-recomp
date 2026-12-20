// sf3 - the per-frame wait for the GPU, retail build: sleep instead of spin.
//
// Every frame the game's present (821A3720, which ends in VdSwap) blocks on a fence: Direct3D's
// BlockOnFence (82193520) loops until the GPU's read pointer (device +10896) has passed the
// frame's fence. The loop is 821920C0 (start: notes the fence and the time), then 821921D0 again
// and again (32 db16cyc, the Xenon's pause hint, then a check, with a 5 s hang timeout that
// calls 821A2230) until the fence passes, then 821920F0. On the console that spin is the
// usual way to wait; recompiled it is a tight loop on one host core. A battle profile
// (2026-12-18) put about 84% of the whole process's CPU time in it: the game finishes each
// frame early and spins until the GPU and the display catch up.
//
// Here each wait spins briefly, as before, and then sleeps between checks, so a short wait costs
// nothing extra and a long one costs almost no CPU. The checks themselves are the game's own
// (821921D0 runs unchanged), so the timeout and the hang handling stay as they were.
//
//   SF3_GPU_WAIT=spin   the original spin
//   SF3_FRAME_STATS=1   logs frame times (present to present, timed at 821AA610), the time
//                       spent waiting on fences (821920C0 to 821920F0) and the process's CPU use
//                       every 10 s

#ifdef SF3_RETAIL

#include "sf3_d3dcount.h"
#include "../native/sf3_native_gpu.h"

#include <algorithm>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <mutex>

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#include <windows.h>
#endif
#include <string>
#include <thread>
#include <vector>

#include <time.h>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#define SF3_PRESENT(symbol)                                       \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_PRESENT(sub_821920C0)
SF3_PRESENT(sub_821921D0)
SF3_PRESENT(sub_821920F0)
SF3_PRESENT(sub_821AA610)
#undef SF3_PRESENT

namespace {

using Clock = std::chrono::steady_clock;

bool Sleeps() {
  static const bool sleeps = [] {
    const char* env = std::getenv("SF3_GPU_WAIT");
    const bool spin = env && std::string(env) == "spin";
    REXLOG_INFO("[sf3 present] the wait for the GPU {}", spin ? "spins (SF3_GPU_WAIT=spin)" : "sleeps");
    return !spin;
  }();
  return sleeps;
}

// Checks of the current wait; the first ones run back to back, as on the console.
thread_local int t_checks = 0;
thread_local Clock::time_point t_wait_start{};
constexpr int kSpinChecks = 64;                    // a few microseconds
constexpr auto kSleep = std::chrono::microseconds(100);

// Frame times and CPU use, with SF3_FRAME_STATS.
class FrameStats {
 public:
  void OnWait(Clock::duration waited) {
    std::lock_guard lock(mutex_);
    waited_ += waited;
    ++waits_;
  }

  void OnPresent() {
    const auto now = Clock::now();
    std::lock_guard lock(mutex_);
    if (last_.time_since_epoch().count() != 0)
      frames_ms_.push_back(std::chrono::duration<double, std::milli>(now - last_).count());
    last_ = now;
    if (start_.time_since_epoch().count() == 0) {
      start_ = now;
      cpu_start_ = CpuSeconds();
    }
    if (now - start_ < std::chrono::seconds(10)) return;
    const double wall = std::chrono::duration<double>(now - start_).count();
    const double cpu = CpuSeconds() - cpu_start_;
    std::vector<double> sorted = frames_ms_;
    std::sort(sorted.begin(), sorted.end());
    auto at = [&](double q) { return sorted.empty() ? 0.0 : sorted[size_t(q * double(sorted.size() - 1))]; };
    double sum = 0, square = 0;
    for (double v : frames_ms_) sum += v;
    const double mean = frames_ms_.empty() ? 0.0 : sum / double(frames_ms_.size());
    for (double v : frames_ms_) square += (v - mean) * (v - mean);
    const size_t long_frames = size_t(std::count_if(frames_ms_.begin(), frames_ms_.end(),
                                                    [&](double v) { return v > mean * 1.5; }));
    const double frames = std::max<double>(1.0, double(frames_ms_.size()));
    REXLOG_INFO("[sf3 present] {} frames in {:.1f} s ({:.2f} fps): mean {:.2f} ms, sd {:.2f}, "
                "median {:.2f}, p99 {:.2f}, max {:.2f}, over 1.5x mean {}; GPU wait {:.2f} ms a "
                "frame ({:.1f} waits); CPU {:.0f}% of a core",
                frames_ms_.size(), wall, double(frames_ms_.size()) / wall, mean,
                frames_ms_.empty() ? 0.0 : std::sqrt(square / double(frames_ms_.size())), at(0.5),
                at(0.99), sorted.empty() ? 0.0 : sorted.back(), long_frames,
                std::chrono::duration<double, std::milli>(waited_).count() / frames,
                double(waits_) / frames, 100.0 * cpu / wall);
    frames_ms_.clear();
    waited_ = {};
    waits_ = 0;
    start_ = now;
    cpu_start_ = CpuSeconds();
  }

 private:
  static double CpuSeconds() {
#ifdef _WIN32
    FILETIME created, exited, kernel, user;  // 100 ns units
    if (!GetProcessTimes(GetCurrentProcess(), &created, &exited, &kernel, &user)) return 0;
    auto seconds = [](const FILETIME& f) {
      return double((uint64_t(f.dwHighDateTime) << 32) | f.dwLowDateTime) * 1e-7;
    };
    return seconds(kernel) + seconds(user);
#else
    timespec t{};
    clock_gettime(CLOCK_PROCESS_CPUTIME_ID, &t);
    return double(t.tv_sec) + double(t.tv_nsec) * 1e-9;
#endif
  }

  std::mutex mutex_;
  Clock::time_point last_{}, start_{};
  double cpu_start_ = 0;
  std::vector<double> frames_ms_;
  Clock::duration waited_{};
  uint64_t waits_ = 0;
};

FrameStats* Stats() {
  static FrameStats* stats = std::getenv("SF3_FRAME_STATS") ? new FrameStats : nullptr;
  return stats;
}

}  // namespace

// The start of a wait on a fence.
REX_HOOK_RAW(sub_821920C0) {
  t_checks = 0;
  if (Stats()) t_wait_start = Clock::now();
  __imp__sub_821920C0(ctx, base);
}

// One check of the wait: after the first ones, sleep before each.
REX_HOOK_RAW(sub_821921D0) {
  if (Sleeps() && ++t_checks > kSpinChecks) std::this_thread::sleep_for(kSleep);
  __imp__sub_821921D0(ctx, base);
}

// The end of a wait on a fence.
REX_HOOK_RAW(sub_821920F0) {
  __imp__sub_821920F0(ctx, base);
  if (FrameStats* stats = Stats()) stats->OnWait(Clock::now() - t_wait_start);
}

// Called once per frame by the present (821A3720 itself is wrapped by the leaf code's self-test
// stubs), just before VdSwap: the frame timer.
REX_HOOK_RAW(sub_821AA610) {
  __imp__sub_821AA610(ctx, base);
  if (FrameStats* stats = Stats()) stats->OnPresent();
  sf3::d3dcount::OnFrame();
  if (sf3::native::Enabled()) sf3::native::OnFrame();
}

#endif  // SF3_RETAIL
