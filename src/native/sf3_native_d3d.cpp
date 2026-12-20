// sf3 - Direct3D without its GPU command buffer, for the native renderer (ROADMAP.md, "Native
// renderer: Direct3D direct"). Retail build.
//
// In native mode nothing executes the commands Direct3D writes: ReXGlue's null driver walks the
// ring only for fences and interrupts, and the native renderer reads the device's state at each
// draw. Building the commands is still most of the time the game's thread spends in Direct3D.
// With the native renderer (unless SF3_D3D_DIRECT=0) Direct3D stops writing most of them and
// submits nothing, in the steps below.
//
// Step 1, the inline draws. BeginVertices (82225438) and BeginIndexedVertices (82225928) flush the
// changed state as commands, reserve space in the command buffer for the vertices (and indices)
// the game is about to write, and write the draw packet. Here they hand out space in a buffer of
// our own instead and write no commands: the state they did not flush stays marked changed and
// goes out with the next ordinary draw. EndVertices and the UP wrappers (822258D0, 822258E0,
// 82225E48) set the command buffer's write pointer (device +30) from +3484, which these set to
// the pointer as it was, so nothing moves.
//
// Step 2, the ordinary draws. DrawVertices (82225EE8) and DrawIndexedVertices (822262D8) do the
// same flushing, then write the draw packet (split above 65535 vertices; while tiling, the
// packet's address also goes to a list at +33C0). Here: the state (Flush below), no packet.
//
// The hooks also run the native renderer's draw capture around the call (what the leaf stubs for
// these functions did before).
//
// Steps 3 and 4, everything else. Direct3D already has a mode without a GPU: at start-up it sets
// the global 825E2858 when VdIsHSIOTrainingSucceeded fails (the console's link to its GPU did not
// come up), and then the command space getter (82193C18) waits once for what is queued and sets
// device +2ABD bit 1. With that bit Direct3D writes each fence's value itself where the GPU would
// (InsertFence 82193358, at *(+2A90)), drops every submission (82192FB0), its GPU waits return at
// once (GpuWaitPoll 821921D0), and the present does not wait for the display (821A3720). Commands
// are still written, into the ring segments as before, but nothing executes them, so ReXGlue's
// command thread has nothing to do. Direct mode sets the global at the first draw.
// What that mode leaves out:
// - Callbacks. 821935F0 writes the packets that make the GPU raise an interrupt with a callback
//   and its argument, which D3D_GraphicsInterruptCallback (82192B00) then calls; that interrupt
//   never comes. Its callers: InsertCallback (82193F10), the present (8219D8A8: PIX timing
//   8219B6E8, and the swap's 821A30A0, which counts finished frames at +40B4 for the present's
//   frames-in-flight check), and 8219ED18 and the tiling end with 8219EB20 (see the hook of
//   821935F0: that one is not run). Here each is queued and raised as the GPU would, on a thread
//   of our own (RunInterrupts; our graphics driver starts it, sf3_native_driver.cpp), for the CPU
//   the packet names, through ReXGlue's interrupt path. A fence written behind a queued callback
//   is held back with it (InsertFence 82193358), and BlockOnFence waits for the queue to run.
// - The pace: the present used to wait (through fences) for the GPU, which waits for the guest's
//   vblank (60 Hz with VSync, every millisecond without). OnFrame waits for the next vblank,
//   counted at the graphics interrupt callback (82192B00, interrupt 0).
// - The frame count for ReXGlue's frame statistics, which the null driver took from the swaps it
//   executed: the native renderer reports each frame itself.

#ifdef SF3_RETAIL

#include "sf3_native_d3d.h"
#include "sf3_native_draws.h"
#include "sf3_native_gpu.h"
#include "sf3_native_textures.h"
#include "../hooks/sf3_d3dcount.h"
#include "../hooks/sf3_guest.h"

#include <atomic>
#include <chrono>
#include <condition_variable>
#include <stop_token>
#include <cstdint>
#include <cstdlib>
#include <mutex>
#include <utility>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/guest.h>

extern "C" void __imp__sub_82225438(PPCContext& __restrict, u8*);
extern "C" void __imp__sub_82225928(PPCContext& __restrict, u8*);
extern "C" void __imp__sub_82225EE8(PPCContext& __restrict, u8*);
extern "C" void __imp__sub_822262D8(PPCContext& __restrict, u8*);
extern "C" void sub_821DD698(PPCContext& __restrict, u8*);  // the engine's malloc
extern "C" void sub_821A5A38(PPCContext& __restrict, u8*);  // D3DDevice_FlushShaders
extern "C" void __imp__sub_821935F0(PPCContext& __restrict, u8*);  // writes a callback's packets
extern "C" void __imp__sub_82193358(PPCContext& __restrict, u8*);  // InsertFence
extern "C" void __imp__sub_82193520(PPCContext& __restrict, u8*);  // BlockOnFence
extern "C" void __imp__sub_82192B00(PPCContext& __restrict, u8*);  // D3D_GraphicsInterruptCallback

namespace sf3::native::d3d {

bool Direct() {
  static const bool on = [] {
    // On by default with the native renderer; SF3_D3D_DIRECT=0 keeps Direct3D's GPU commands.
    const char* v = std::getenv("SF3_D3D_DIRECT");
    const bool want = !(v && *v == '0');
    const bool on = want && sf3::native::Enabled();
    if (on) REXLOG_INFO("[sf3 d3d] direct: on (Direct3D writes no draws and submits nothing)");
    return on;
  }();
  return on;
}

namespace {

using namespace sf3;

constexpr uint32_t kNoGpu = 0x825E2858;  // Direct3D's "the GPU did not come up"

// Guest memory, for the interrupt thread: set at the first draw.
std::atomic<u8*> g_base{nullptr};

// Direct3D's mode without a GPU, from the first draw on.
void Engage(u8* base) {
  g_base = base;
  static bool engaged = false;
  if (engaged) return;
  engaged = true;
  Store32(base, kNoGpu, 1);
  REXLOG_INFO("[sf3 d3d] Direct3D's no-GPU mode: fences done at once, nothing submitted");
}

// The guest's vblanks, for the pace.
std::mutex g_vblank_mutex;
std::condition_variable g_vblank_wake;
uint64_t g_vblanks = 0;

// What the GPU would still do, in its order: callbacks (callback, argument) and the fences behind
// them (where Direct3D's fence value and ring position go, and the two values). A fence written
// after a callback must not show as passed before the callback ran: 8219ED18 queues the callback
// that hands a buffer to Direct3D's worker, then a fence, and reuses the buffer once the fence
// passes (out of order, the worker read a reused buffer and called address 0).
struct Pending {
  bool fence;
  uint32_t a, b;            // callback and argument, or the fence's address and value
  uint32_t position = 0;    // a fence: the ring position stored after the value
  uint32_t cpu = 2;         // a callback: the guest CPU its interrupt goes to
  uint32_t device = 0;      // a callback: the device, whose +2A94 is the interrupt record
};
std::mutex g_pending_mutex;
std::vector<Pending> g_pending;
std::condition_variable g_drained;  // the queue was run
std::condition_variable_any g_work;  // something was queued, for the interrupt thread
// flags: 821935F0's; the top byte is the mask of CPUs the interrupt goes to (none: CPU 2).
void QueueCallback(uint32_t device, uint32_t flags, uint32_t callback, uint32_t argument) {
  const uint32_t mask = (flags >> 24) & 0x3F;
  Pending p{false, callback, argument};
  p.cpu = mask ? uint32_t(__builtin_ctz(mask)) : 2;
  p.device = device;
  {
    std::lock_guard lock(g_pending_mutex);
    g_pending.push_back(p);
  }
  g_work.notify_one();
}

// The interrupt thread is running entries it took from the queue (guarded by g_pending_mutex).
bool g_in_flight = false;
// Held while a fence's value is written: by InsertFence's hook from saving the old value to
// restoring it, and by the interrupt thread for each fence it writes, so neither undoes the other.
std::mutex g_fence_mutex;

// Entries queued or still running: a new fence must wait behind them.
bool CallbacksPending() {
  std::lock_guard lock(g_pending_mutex);
  return !g_pending.empty() || g_in_flight;
}

void QueueFence(uint32_t address, uint32_t value, uint32_t position) {
  std::lock_guard lock(g_pending_mutex);
  g_pending.push_back({true, address, value, position});
}

// Waits, up to 200 ms, until the interrupt has run what is queued (fences behind callbacks too).
void WaitCallbacks() {
  std::unique_lock lock(g_pending_mutex);
  g_drained.wait_for(lock, std::chrono::milliseconds(200),
                     [] { return g_pending.empty() && !g_in_flight; });
}

// The inline draws' buffer: a ring in guest memory, taken once from the engine's heap. The draw
// capture copies a draw's data before the next draw, so one draw at a time must fit.
constexpr uint32_t kRingBytes = 4u << 20;
uint32_t g_ring = 0, g_ring_at = 0;

uint32_t Take(PPCContext& ctx, u8* base, uint32_t bytes) {
  if (g_ring == 0) {
    const PPCContext saved = ctx;
    const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRingBytes + 0x80));
    ctx = saved;
    if (raw == 0) return 0;
    g_ring = (raw + 0x7F) & ~0x7Fu;
    REXLOG_INFO("[sf3 d3d] inline draw buffer at {:08X}, {} KiB", g_ring, kRingBytes >> 10);
  }
  bytes = (bytes + 15) & ~15u;
  if (bytes > kRingBytes) return 0;
  if (g_ring_at + bytes > kRingBytes) g_ring_at = 0;
  const uint32_t at = g_ring + g_ring_at;
  g_ring_at += bytes;
  return at;
}

// What every draw does to the device before its packet, without the commands. The draws flush
// the state marked changed in five masks (+0 VS constants, +8 PS constants, +10 registers and
// shaders, +18 fetch constants and registers, +20 more registers) and clear them. Most of the
// flushing only writes commands, but FlushShaders (821A5A38, run when +10 & 0x1E0000) also works
// out state from the bound shaders (+2920..+2928, +2954, +2884, +2940, +2E38, +2E40): it still
// runs, its few commands going to the command buffer as before. The fetch constant flush is where
// the texture capture hooks in (821A4B50), so the textures are recorded here.
void Flush(PPCContext& ctx, u8* base, uint32_t dev) {
  textures::RecordDevice(base, dev);
  const uint64_t registers = Load64(base, dev + 0x10);
  if (registers & 0x1E0000) {
    const PPCContext saved = ctx;
    Call(sub_821A5A38, ctx, base, dev, registers);
    ctx = saved;
  }
  for (uint32_t mask = 0; mask <= 0x20; mask += 8) Store64(base, dev + mask, 0);
}

// The inline draws leave their vertex fetch constant marked changed (+18 bit 0) and, when the
// stride changes and +3198 is set, +10 bit 19 (before the flush, so it is cleared again).
void FlushInline(PPCContext& ctx, u8* base, uint32_t dev, uint32_t stride) {
  if (((stride >> 2) & 0xFF) != Load8(base, dev + 0x2E38) && Load32(base, dev + 0x3198) != 0)
    Store64(base, dev + 0x10, Load64(base, dev + 0x10) | 0x80000);
  Flush(ctx, base, dev);
  Store64(base, dev + 0x18, Load64(base, dev + 0x18) | 1);
}

// BeginVertices(device, primitive, vertex count, stride): the space for the vertices, or 0.
bool BeginVertices(PPCContext& ctx, u8* base) {
  const uint32_t dev = ctx.r3.u32;
  const uint32_t dwords = (ctx.r5.u32 * ctx.r6.u32) >> 2;
  const uint32_t vertices = Take(ctx, base, dwords * 4);
  if (vertices == 0) return false;
  FlushInline(ctx, base, dev, ctx.r6.u32);
  Store32(base, dev + 0x3484, Load32(base, dev + 0x30));
  Store32(base, dev + 0x3488, vertices);
  Store32(base, dev + 0x3490, dwords);
  ctx.r3.u64 = vertices;
  return true;
}

// BeginIndexedVertices(device, primitive, base vertex, vertex count, index count, index format,
// stride, &indices, [r1+54] &vertices): 0 (S_OK), with both pointers written.
bool BeginIndexedVertices(PPCContext& ctx, u8* base) {
  const uint32_t dev = ctx.r3.u32;
  const uint32_t vertex_dwords = (ctx.r6.u32 * ctx.r9.u32) >> 2;
  const uint32_t index_dwords = (ctx.r8.u32 & 4) ? ctx.r7.u32 : (ctx.r7.u32 + 1) >> 1;
  const uint32_t vertices = Take(ctx, base, vertex_dwords * 4);
  const uint32_t indices = vertices ? Take(ctx, base, index_dwords * 4) : 0;
  if (vertices == 0 || indices == 0) return false;
  FlushInline(ctx, base, dev, ctx.r9.u32);
  Store32(base, dev + 0x3484, Load32(base, dev + 0x30));
  Store32(base, dev + 0x3488, vertices);
  Store32(base, dev + 0x348C, indices);
  Store32(base, dev + 0x3490, vertex_dwords);
  Store32(base, dev + 0x3494, index_dwords);
  Store32(base, Load32(base, ctx.r1.u32 + 0x54), vertices);
  Store32(base, ctx.r10.u32, indices);
  ctx.r3.u64 = 0;
  return true;
}

// DrawVertices(device, primitive, start, count) and DrawIndexedVertices(device, primitive, base
// vertex, start index, count): the state, then no packet (the draw capture has read the draw).
bool Draw(PPCContext& ctx, u8* base) {
  Engage(base);
  Flush(ctx, base, ctx.r3.u32);
  return true;
}
bool DrawVertices(PPCContext& ctx, u8* base) { return Draw(ctx, base); }
bool DrawIndexedVertices(PPCContext& ctx, u8* base) { return Draw(ctx, base); }

}  // namespace

void RunInterrupts(rex::IGuestInterrupts& interrupts, std::stop_token stop) {
  REXLOG_INFO("[sf3 d3d] GPU interrupt thread started");
  while (!stop.stop_requested()) {
    std::vector<Pending> run;
    {
      std::unique_lock lock(g_pending_mutex);
      if (!g_work.wait(lock, stop, [] { return !g_pending.empty() && g_base; })) break;
      run.swap(g_pending);
      g_in_flight = true;
    }
    u8* base = g_base;
    for (const Pending& p : run) {
      if (p.fence) {
        std::lock_guard fence_lock(g_fence_mutex);
        Store32(base, p.a + 4, p.position);
        Store32(base, p.a, p.b);
        continue;
      }
      // What 821935F0's packets have the GPU do: the callback and its argument into the record,
      // the CPU's bit in its mask (D3D_GraphicsInterruptCallback clears it), then interrupt 1.
      const uint32_t record = Load32(base, p.device + 0x2A94);
      Store32(base, record + 0x10, p.a);
      Store32(base, record + 0x14, p.b);
      Store32(base, record, Load32(base, record) | (1u << p.cpu));
      if (auto r = interrupts.RaiseGraphicsInterrupt(1, p.cpu); !r) {
        static std::atomic_flag seen;
        if (!seen.test_and_set()) REXLOG_ERROR("[sf3 d3d] the GPU interrupt was not raised");
      }
    }
    {
      std::lock_guard lock(g_pending_mutex);
      g_in_flight = false;
    }
    g_drained.notify_all();
  }
}

void OnFrame() {
  static uint64_t seen = 0;
  std::unique_lock lock(g_vblank_mutex);
  // No vblank for 100 ms (none come while the window is being set up): go on.
  g_vblank_wake.wait_for(lock, std::chrono::milliseconds(100), [] { return g_vblanks != seen; });
  seen = g_vblanks;
}

}  // namespace sf3::native::d3d

// 821935F0(device, write pointer, flags, callback, argument): the callback's packets; with no GPU,
// the callback is queued too.
REX_HOOK_RAW(sub_821935F0) {
  using namespace sf3;
  const uint32_t dev = ctx.r3.u32;
  // 8219EB20 hands a command list to Direct3D's worker thread (8219E9A8, the one of the CPU the
  // interrupt goes to), which walks it and uncounts it from +2B00 (8219E568). Its callers:
  // 8219ED18 (command buffers, the movie player's) and the tiling end (8218A848, 8218B048, through
  // InsertCallback). With no GPU, 8219ED18 does not count its buffer unless +541C is set, as the
  // callback never comes there, and tiling counts nothing either: run anyway, the worker took
  // lists nobody counted, +2B00 went below 0 (the idle wait 82193E98 spun for ever: End Game, a
  // skipped movie) and it walked lists that were reused (called address 0: battle start, specials).
  // So it is not run, as with no GPU; nothing in those lists needs the CPU (the commands go
  // nowhere, the native renderer has the draws).
  const bool uncounted = ctx.r6.u32 == 0x8219EB20u && Load32(base, dev + 0x541C) == 0;
  if (sf3::native::d3d::Direct() && (Load8(base, dev + 0x2ABD) & 2) && !uncounted)
    sf3::native::d3d::QueueCallback(ctx.r3.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32);
  __imp__sub_821935F0(ctx, base);
}

// InsertFence(device, write pointer): with no GPU it writes the fence's value (and the ring
// position) itself; behind a callback still queued, that write waits for the callback.
REX_HOOK_RAW(sub_82193358) {
  using namespace sf3;
  namespace d3d = sf3::native::d3d;
  const uint32_t dev = ctx.r3.u32;
  if (!d3d::Direct()) {
    __imp__sub_82193358(ctx, base);
    return;
  }
  std::lock_guard fence_lock(d3d::g_fence_mutex);
  if (!((Load8(base, dev + 0x2ABD) & 2) && d3d::CallbacksPending())) {
    __imp__sub_82193358(ctx, base);
    return;
  }
  const uint32_t at = Load32(base, dev + 0x2A90);
  const uint32_t value = Load32(base, at), position = Load32(base, at + 4);
  __imp__sub_82193358(ctx, base);
  d3d::QueueFence(at, Load32(base, at), Load32(base, at + 4));
  Store32(base, at, value);
  Store32(base, at + 4, position);
}

// BlockOnFence(device, fence, ...): with no GPU it does not wait, so it waits here for what the
// GPU would have done before that fence: the callbacks queued, which the interrupt thread runs.
REX_HOOK_RAW(sub_82193520) {
  SF3_D3D_COUNT_HIT(0x82193520u, ctx);
  if (sf3::native::d3d::Direct()) sf3::native::d3d::WaitCallbacks();
  __imp__sub_82193520(ctx, base);
}

// The graphics interrupt (0 the vblank, 1 the command processor's), from the null driver.
REX_HOOK_RAW(sub_82192B00) {
  SF3_D3D_COUNT_HIT(0x82192B00u, ctx);
  if (ctx.r3.u32 == 0 && sf3::native::d3d::Direct()) {
    {
      std::lock_guard lock(sf3::native::d3d::g_vblank_mutex);
      ++sf3::native::d3d::g_vblanks;
    }
    sf3::native::d3d::g_vblank_wake.notify_all();
  }
  __imp__sub_82192B00(ctx, base);
}

#define SF3_D3D_DIRECT_HOOK(address, direct)                                  \
  REX_HOOK_RAW(sub_##address) {                                               \
    SF3_D3D_COUNT_HIT(0x##address##u, ctx);                                   \
    SF3_NATIVE_DRAW_HIT(0x##address##u, ctx, base);                           \
    if (!(sf3::native::d3d::Direct() && sf3::native::d3d::direct(ctx, base))) \
      __imp__sub_##address(ctx, base);                                        \
    SF3_NATIVE_DRAW_DONE(0x##address##u, ctx, base);                          \
  }
SF3_D3D_DIRECT_HOOK(82225438, BeginVertices)
SF3_D3D_DIRECT_HOOK(82225928, BeginIndexedVertices)
SF3_D3D_DIRECT_HOOK(82225EE8, DrawVertices)
SF3_D3D_DIRECT_HOOK(822262D8, DrawIndexedVertices)

#else  // the other build: Direct3D as it is

#include "sf3_native_d3d.h"

namespace sf3::native::d3d {
bool Direct() { return false; }
void OnFrame() {}
}  // namespace sf3::native::d3d

#endif  // SF3_RETAIL
