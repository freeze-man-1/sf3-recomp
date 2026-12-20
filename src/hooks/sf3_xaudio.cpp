// sf3 - XAudio's source voice API, routed to the native mixer (sf3_sfx.h), retail build.
//
// The engine's own voices (sound effects, the wave bank's voice lines) are made natively in
// sf3_sound.cpp. The last user of XAudio is the movie player's audio renderer (82416598 ..
// 824169C0, in the media codec range): a two-channel 44.1 kHz voice fed with up to 16 packets of
// decoded PCM, whose packet callback (824164E8) counts the packet as free and may call the
// player back. These hooks make that voice native and pass every other voice to XAudio:
//
//   823F11B8 XAudioCreateSourceVoice(init, out voice): a native streaming voice when the init's
//            packet callback (+0x50) is the movie renderer's; sample type +0 (0 32-bit float,
//            1 16-bit, 2 8-bit), channels +4, rate +8, callback context +0x58.
//   823F0C48 AddRef, 823F0CB0 Release, 823F0D18 GetState (bit 0 of the first byte: running),
//   823F0D70 SetFormat (type, channels, rate as in the init: the renderer creates every voice as
//   16-bit 44.1 kHz stereo and then sets the movie's own format, e.g. float at 48 kHz for the
//   first intro movie), 823F0DC8 SubmitPacket
//   (+0 data, +4 bytes, +0x54 context), 823F0E28 FlushPackets, 823F0E80 Start, 823F0EC8 Stop,
//   823F0F20 Discontinuity (stop after the queued packets), 823F0F88 GetPosition (samples played,
//   used for the movie's A/V sync), 823F0FE0 SetVolume (f1).
//
// With every voice native, XAudio has nothing left to play, so it is never connected to the
// audio driver: 823F8FA0 registers XAudio's render client with the kernel
// (XAudioRegisterRenderDriverClient), and the hook keeps it unregistered. The driver then never
// asks for frames, XAudio's mixing threads (82353DC8, 82353E90) stay asleep, and ReXGlue opens
// no audio device of its own (Sf3App::GetRequirements in main.cpp). XAudio's objects are still
// made and counted as before.
//
// XAudio ran the packet callbacks on its mixing thread. They now run on a guest thread of their
// own ("sf3 movie audio callbacks", a ReXGlue host worker thread like its audio worker, started
// with the first movie voice), which the mixer wakes when packets have finished playing. The
// player cannot do it itself: while 16 packets are queued its submit (82416850) returns
// "pending" without calling XAudio, and it waits for a callback to free one.
//
// SF3_SFX_OUTPUT=xaudio leaves all of this to XAudio.

#ifdef SF3_RETAIL

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <unordered_map>

#include <rex/kernel/object/kernel_thread.h>
#include <rex/kernel/thread_registry.h>
#include <rex/kernel/thread_state.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "sf3_guest.h"
#include "sf3_movie.h"
#include "sf3_sfx.h"

#define SF3_XAUDIO(symbol)                                         \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_XAUDIO(sub_823F0C48)
SF3_XAUDIO(sub_823F0CB0)
SF3_XAUDIO(sub_823F0D18)
SF3_XAUDIO(sub_823F0D70)
SF3_XAUDIO(sub_823F0DC8)
SF3_XAUDIO(sub_823F0E28)
SF3_XAUDIO(sub_823F0E80)
SF3_XAUDIO(sub_823F0EC8)
SF3_XAUDIO(sub_823F0F20)
SF3_XAUDIO(sub_823F0F88)
SF3_XAUDIO(sub_823F0FE0)
SF3_XAUDIO(sub_823F11B8)
SF3_XAUDIO(sub_823F8FA0)
#undef SF3_XAUDIO

namespace {

using sf3::Call;
using sf3::Frame;
using sf3::Load32;
using sf3::Load8;
using sf3::Store32;
using sf3::Store8;

constexpr uint32_t kMovieCallback = 0x824164E8;  // the movie audio renderer's packet callback

void Ok(PPCContext& ctx) { ctx.r3.u64 = 0; }

// XAudio's sample types: 0 32-bit float, 1 16-bit, 2 8-bit (0 when unknown).
int Bits(uint8_t type) { return type == 0 ? 32 : type == 1 ? 16 : type == 2 ? 8 : 0; }

// The format of each movie voice, for the native movie audio (sf3_movie.cpp).
struct VoiceFormat {
  int bits = 0, channels = 0;
};
std::mutex g_formats_mutex;
std::unordered_map<uint32_t, VoiceFormat> g_formats;

void SetVoiceFormat(uint32_t voice, int bits, int channels) {
  std::lock_guard lock(g_formats_mutex);
  g_formats[voice] = {bits, channels};
}

VoiceFormat GetVoiceFormat(uint32_t voice) {
  std::lock_guard lock(g_formats_mutex);
  auto it = g_formats.find(voice);
  return it == g_formats.end() ? VoiceFormat{} : it->second;
}

// Runs the callbacks of the packets the mixer has played, on this guest thread.
void DeliverCallbacks(PPCContext& ctx, u8* base) {
  uint32_t fn, voice_context, packet_context;
  if (!sf3::sfx::PopCallback(&fn, &voice_context, &packet_context)) return;
  const PPCContext saved = ctx;
  do {
    Frame frame(ctx, base, 0x70);
    const uint32_t data = frame.At(0x50);
    Store32(base, data, voice_context);
    Store32(base, data + 4, packet_context);
    Call(rex::ppc::ResolveFunction(fn), ctx, base, data);
  } while (sf3::sfx::PopCallback(&fn, &voice_context, &packet_context));
  ctx = saved;
}

// Starts the thread that runs the packet callbacks (once; called on a guest thread).
void StartCallbackThread(u8* base) {
  static std::once_flag once;
  std::call_once(once, [base] {
    using rex::kernel::KernelThread;
    auto& runtime = rex::kernel::GetCurrent();
    auto thread = std::make_unique<KernelThread>(runtime, 64 * 1024, 0, [base]() {
      PPCContext& ctx = *KernelThread::GetCallingThread()->GetThreadState()->GetContext();
      while (!KernelThread::IsStopPending()) {
        if (sf3::sfx::WaitCallback(50)) DeliverCallbacks(ctx, base);
      }
      return 0;
    });
    thread->SetName("sf3 movie audio callbacks");
    if (!runtime.GetThreadRegistry().Launch(std::move(thread)))
      REXLOG_ERROR("[sf3 xaudio] could not start the movie audio callback thread");
  });
}

}  // namespace

// A voice call: native when r3 is a native handle, else XAudio's own function.
#define SF3_VOICE_HOOK(symbol, body)                              \
  REX_HOOK_RAW(symbol) {                                          \
    const uint32_t voice = ctx.r3.u32;                            \
    if (!sf3::sfx::IsHandle(voice)) return __imp__##symbol(ctx, base); \
    body;                                                         \
    Ok(ctx);                                                      \
  }

SF3_VOICE_HOOK(sub_823F0C48, sf3::sfx::AddRef(voice))
SF3_VOICE_HOOK(sub_823F0CB0, sf3::sfx::Release(voice))
SF3_VOICE_HOOK(sub_823F0D18, Store8(base, ctx.r4.u32, sf3::sfx::Running(voice) ? 1 : 0))
SF3_VOICE_HOOK(sub_823F0D70, {
  SetVoiceFormat(voice, Bits(Load8(base, ctx.r4.u32)), Load8(base, ctx.r4.u32 + 4));
  sf3::sfx::SetFormat(voice, Bits(Load8(base, ctx.r4.u32)), Load8(base, ctx.r4.u32 + 4),
                      Load32(base, ctx.r4.u32 + 8));
})
REX_HOOK_RAW(sub_823F0DC8) {
  const uint32_t voice = ctx.r3.u32;
  if (!sf3::sfx::IsHandle(voice)) return __imp__sub_823F0DC8(ctx, base);
  // A native movie's audio replaces the guest decoder's samples here, in submit order.
  const VoiceFormat format = GetVoiceFormat(voice);
  sf3::movie::ReplaceAudio(base + Load32(base, ctx.r4.u32), Load32(base, ctx.r4.u32 + 4),
                           format.bits, format.channels);
  sf3::sfx::Submit(voice, base + Load32(base, ctx.r4.u32), Load32(base, ctx.r4.u32 + 4),
                   Load32(base, ctx.r4.u32 + 0x54));
  Ok(ctx);
}
SF3_VOICE_HOOK(sub_823F0E28, sf3::sfx::Flush(voice))
SF3_VOICE_HOOK(sub_823F0E80, sf3::sfx::Start(voice))
SF3_VOICE_HOOK(sub_823F0EC8, sf3::sfx::Stop(voice))
SF3_VOICE_HOOK(sub_823F0F20, sf3::sfx::EndOfStream(voice))
SF3_VOICE_HOOK(sub_823F0F88, Store32(base, ctx.r4.u32, sf3::sfx::Position(voice)))
SF3_VOICE_HOOK(sub_823F0FE0, sf3::sfx::SetVolume(voice, float(ctx.f1.f64)))

REX_HOOK_RAW(sub_823F11B8) {
  const uint32_t init = ctx.r3.u32, out = ctx.r4.u32;
  if (sf3::sfx::Enabled() && Load32(base, init + 0x50) == kMovieCallback) {
    const uint32_t handle = sf3::sfx::CreateStream(Load8(base, init + 4), Load32(base, init + 8),
                                                   Bits(Load8(base, init)), kMovieCallback,
                                                   Load32(base, init + 0x58));
    if (handle != 0) {
      SetVoiceFormat(handle, Bits(Load8(base, init)), Load8(base, init + 4));
      StartCallbackThread(base);
      static std::atomic_flag logged;
      if (!logged.test_and_set())
        REXLOG_INFO("[sf3 xaudio] movie audio plays natively ({} channels, {} Hz)",
                    Load8(base, init + 4), Load32(base, init + 8));
      Store32(base, out, handle);
      return Ok(ctx);
    }
  }
  if (sf3::sfx::Enabled()) {  // an XAudio voice, which nothing plays now (none seen so far)
    static std::atomic_flag logged;
    if (!logged.test_and_set())
      REXLOG_WARN("[sf3 xaudio] an XAudio voice was made (callback {:08X}); it will be silent",
                  Load32(base, init + 0x50));
  }
  __imp__sub_823F11B8(ctx, base);
}

// XAudio's render client (this, callback): registers it with the kernel's audio driver, or
// unregisters it when callback is 0. Native output keeps it unregistered (see the top).
REX_HOOK_RAW(sub_823F8FA0) {
  if (!sf3::sfx::Enabled() || ctx.r4.u32 == 0) return __imp__sub_823F8FA0(ctx, base);
  static std::atomic_flag logged;
  if (!logged.test_and_set())
    REXLOG_INFO("[sf3 xaudio] all audio is native: XAudio is not connected to the audio driver");
  Store32(base, ctx.r3.u32 + 24, 0);  // no driver client, so the unregister later skips it
  Ok(ctx);
}

#endif  // SF3_RETAIL
