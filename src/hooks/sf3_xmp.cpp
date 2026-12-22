// Native C++ versions of the game's XMP (Xbox music player) functions, retail build.
//
// Each XMP function packs its arguments into a message on its stack frame, sends it to the XMP
// system app (0xFA) with XMsgStartIORequest(Ex) or XMsgInProcessCall, and turns the result into a
// Win32 error code. These do the same, with the same frame layout, so the system side sees
// exactly what the recompiled code sent. Addresses are in src/sites/retail/xmp_sites.h.
//
// The music hooks in sf3_bgm.cpp are inserted at the start of the recompiled functions; a
// replaced function no longer runs that code, so each native version calls its hook itself.
//
// SF3_NATIVE_XMP=off runs the recompiled originals (with the hooks inserted as before). There is
// no check mode: each call sends a message, which must not happen twice.

#ifdef SF3_RETAIL

#include <atomic>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string_view>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_journal.h"

// The music hooks (src/hooks/sf3_bgm.cpp).
extern "C" void Sf3XmpCreate(u32 songs, u32 count, u32 song_handles_out, u32 handle_out);
extern "C" void Sf3XmpPlay(u32 playlist, u32 song);
extern "C" void Sf3XmpDelete(u32 playlist);
extern "C" void Sf3XmpStop();
extern "C" void Sf3XmpPause();
extern "C" void Sf3XmpSetVolume(f64 volume);
extern "C" void Sf3XmpSetController(PPCRegister& xmp_client, PPCRegister& controller,
                                    PPCRegister& playback_client);
extern "C" void Sf3XmpMsg08();
extern "C" void Sf3XmpMsg09();
extern "C" void Sf3XmpMsg1B();

// Imports (ReXGlue's implementations).
extern "C" void __imp__XMsgStartIORequest(PPCContext& __restrict, u8*);
extern "C" void __imp__XMsgStartIORequestEx(PPCContext& __restrict, u8*);
extern "C" void __imp__XMsgInProcessCall(PPCContext& __restrict, u8*);
extern "C" void __imp__XamGetSystemVersion(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlEnterCriticalSection(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlLeaveCriticalSection(PPCContext& __restrict, u8*);

// Guest functions, the originals, and the replaced symbols (which the wrappers call).
#define SF3_XMP(name, symbol)                                      \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#define SF3_XMP_CALLS(name, symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/xmp_sites.h"
#undef SF3_XMP
#undef SF3_XMP_CALLS

namespace {

constexpr uint32_t kXmpApp = 0xFA;
constexpr uint32_t kErrorFunctionFailed = 0x65B;
constexpr int32_t kOutOfMemory = int32_t(0x8007000E);  // HRESULT_FROM_WIN32(ERROR_OUTOFMEMORY)

// A stack frame on the guest stack, like the original's stwu; popped when it goes out of scope.
class Frame {
 public:
  Frame(PPCContext& ctx, u8* base, uint32_t size)
      : ctx_(ctx), base_(base), saved_(ctx.r1.u64), sp_(ctx.r1.u32 - size) {
    Store(0, ctx.r1.u32);  // back chain
    ctx.r1.u64 = sp_;
  }
  ~Frame() { ctx_.r1.u64 = saved_; }
  Frame(const Frame&) = delete;
  Frame& operator=(const Frame&) = delete;

  uint32_t At(uint32_t offset) const { return sp_ + offset; }
  void Store(uint32_t offset, uint32_t value) {
    value = __builtin_bswap32(value);
    std::memcpy(base_ + sp_ + offset, &value, 4);
  }
  uint32_t Load(uint32_t offset) const {
    uint32_t value;
    std::memcpy(&value, base_ + sp_ + offset, 4);
    return __builtin_bswap32(value);
  }
  // The 8-byte block {0x00080002, 0} that the Ex requests pass when the client is 0.
  uint32_t SystemClientBlock(uint32_t offset) {
    Store(offset, 0x00080002);
    Store(offset + 4, 0);
    return At(offset);
  }

 private:
  PPCContext& ctx_;
  u8* base_;
  uint64_t saved_;
  uint32_t sp_;
};

using GuestFn = void (*)(PPCContext&, u8*);

int32_t Call(GuestFn fn, PPCContext& ctx, u8* base, uint32_t r3, uint32_t r4 = 0, uint32_t r5 = 0,
             uint32_t r6 = 0, uint32_t r7 = 0, uint32_t r8 = 0) {
  ctx.r3.u64 = r3;
  ctx.r4.u64 = r4;
  ctx.r5.u64 = r5;
  ctx.r6.u64 = r6;
  ctx.r7.u64 = r7;
  ctx.r8.u64 = r8;
  fn(ctx, base);
  return ctx.r3.s32;
}

int32_t ExtendedError(PPCContext& ctx, u8* base) {
  return Call(sub_82182390 /* XGetOverlappedExtendedError */, ctx, base, 0);
}

// HRESULT to the Win32 error the XMP API returns: the code of a FACILITY_WIN32 failure, else
// ERROR_FUNCTION_FAILED.
uint32_t ToWin32(int32_t hr) {
  uint32_t value = uint32_t(hr);
  return (value & 0x1FFF0000) == 0x00070000 ? (value & 0xFFFF) : kErrorFunctionFailed;
}

void Return(PPCContext& ctx, uint32_t error) { ctx.r3.u64 = error; }

// XMsgStartIORequest, then for a synchronous call the request's own result.
void SendRequest(PPCContext& ctx, u8* base, uint32_t message, uint32_t payload, uint32_t size,
                 uint32_t overlapped) {
  int32_t result = Call(__imp__XMsgStartIORequest, ctx, base, kXmpApp, message, overlapped,
                        payload, size);
  if (result >= 0 && overlapped == 0) result = ExtendedError(ctx, base);
  Return(ctx, result < 0 ? ToWin32(result) : 0);
}

// XMsgStartIORequestEx, always synchronous; returns the HRESULT.
int32_t SendRequestEx(PPCContext& ctx, u8* base, uint32_t message, uint32_t payload,
                      uint32_t size, uint32_t client_block) {
  int32_t result = Call(__imp__XMsgStartIORequestEx, ctx, base, kXmpApp, message, 0, payload,
                        size, client_block);
  if (result < 0) return result;
  return ExtendedError(ctx, base);
}

void InProcessCall(PPCContext& ctx, u8* base, uint32_t message, uint32_t payload) {
  int32_t result = Call(__imp__XMsgInProcessCall, ctx, base, kXmpApp, message, payload, 0);
  Return(ctx, result < 0 ? ToWin32(result) : 0);
}

// Memory attributes of a playlist buffer, by XMP client.
uint32_t PlaylistAttributes(uint32_t client) {
  return client == 0 ? 0x208C8002 : client == 2 ? 0x208C8001 : 0;
}

// --- Internal XMP functions: the client comes first (our names; see retail_labels.tsv) -------

// XMPInternal_SendSimpleCommand(value, message, overlapped): a one-word request. The word goes in the caller's parameter
// save area (sp + 0x14 on entry), as in the original.
void Native_Internal_SendSimpleCommand(PPCContext& ctx, u8* base) {
  uint32_t value = ctx.r3.u32, message = ctx.r4.u32, overlapped = ctx.r5.u32;
  uint32_t payload = ctx.r1.u32 + 0x14;
  uint32_t be = __builtin_bswap32(value);
  std::memcpy(base + payload, &be, 4);
  Frame frame(ctx, base, 0x60);
  SendRequest(ctx, base, message, payload, 4, overlapped);
}

// DWORD XMPPause(XOVERLAPPED* overlapped)
void Native_Pause(PPCContext& ctx, u8* base) {
  Sf3XmpPause();
  uint32_t overlapped = ctx.r3.u32;
  ctx.r3.u64 = 2;
  ctx.r4.u64 = 0x00070005;
  ctx.r5.u64 = overlapped;
  Native_Internal_SendSimpleCommand(ctx, base);
}

// DWORD XMPPlayTitlePlaylist(playlist, song, overlapped)
void Native_PlayTitlePlaylist(PPCContext& ctx, u8* base) {
  uint32_t playlist = ctx.r3.u32, song = ctx.r4.u32, overlapped = ctx.r5.u32;
  Sf3XmpPlay(playlist, song);
  Frame frame(ctx, base, 0x80);
  frame.Store(0x50, 2);
  frame.Store(0x54, playlist);
  frame.Store(0x58, song);
  SendRequest(ctx, base, 0x00070002, frame.At(0x50), 12, overlapped);
}

// DWORD XMPInternal_CreateTitlePlaylist(client, songs, count, r6, r7, r8 song handles, r9 playlist handle)
// Asks XMP how big the playlist buffer must be, allocates it, and creates the playlist in it.
void Native_Internal_CreateTitlePlaylist(PPCContext& ctx, u8* base) {
  const uint32_t client = ctx.r3.u32, songs = ctx.r4.u32, count = ctx.r5.u32, a6 = ctx.r6.u32,
                 a7 = ctx.r7.u32, song_handles = ctx.r8.u32, handle = ctx.r9.u32;
  Sf3XmpCreate(songs, count, song_handles, handle);
  Frame frame(ctx, base, 0x100);

  frame.Store(0x50, 0);  // buffer size, filled in by the first request
  frame.Store(0x60, client);
  frame.Store(0x64, count);
  frame.Store(0x68, frame.At(0x50));
  int32_t result = SendRequestEx(ctx, base, 0x0007002E, frame.At(0x60), 12,
                                 client == 0 ? frame.SystemClientBlock(0x58) : 0);
  if (result < 0) return Return(ctx, ToWin32(result));

  const uint32_t attributes = PlaylistAttributes(client);
  const uint32_t size = frame.Load(0x50);
  const uint32_t buffer = uint32_t(Call(sub_822233C8 /* XMemAlloc */, ctx, base, size, attributes));
  if (buffer == 0) return Return(ctx, ToWin32(kOutOfMemory));

  frame.Store(0x70, client);
  frame.Store(0x74, buffer);
  frame.Store(0x78, size);
  frame.Store(0x7C, songs);
  frame.Store(0x80, count);
  frame.Store(0x84, a7);
  frame.Store(0x88, a6);
  frame.Store(0x8C, song_handles);
  frame.Store(0x90, handle);
  result = SendRequestEx(ctx, base, 0x0007000D, frame.At(0x70), 0x24,
                         client == 0 ? frame.SystemClientBlock(0x58) : 0);
  if (result >= 0) return Return(ctx, 0);
  Call(sub_82223460 /* XMemFree */, ctx, base, buffer, attributes);
  Return(ctx, ToWin32(result));
}

// DWORD XMPInternal_DeleteTitlePlaylist(client, playlist): deletes it and frees its buffer.
void Native_Internal_DeleteTitlePlaylist(PPCContext& ctx, u8* base) {
  const uint32_t client = ctx.r3.u32, playlist = ctx.r4.u32;
  Sf3XmpDelete(playlist);
  Frame frame(ctx, base, 0x80);
  frame.Store(0x58, client);
  frame.Store(0x5C, playlist);
  int32_t result = SendRequestEx(ctx, base, 0x00070013, frame.At(0x58), 8,
                                 client == 0 ? frame.SystemClientBlock(0x50) : 0);
  if (result < 0) return Return(ctx, ToWin32(result));
  Call(sub_82223460 /* XMemFree */, ctx, base, playlist, PlaylistAttributes(client));
  Return(ctx, 0);
}

// DWORD XMPInternal_SetPlaybackBehavior(client, mode, repeat, flags, overlapped)
void Native_Internal_SetPlaybackBehavior(PPCContext& ctx, u8* base) {
  Sf3XmpMsg08();
  const uint32_t a3 = ctx.r3.u32, a4 = ctx.r4.u32, a5 = ctx.r5.u32, a6 = ctx.r6.u32,
                 overlapped = ctx.r7.u32;
  Frame frame(ctx, base, 0x70);
  frame.Store(0x50, a3);
  frame.Store(0x54, a4);
  frame.Store(0x58, a5);
  frame.Store(0x5C, a6);
  SendRequest(ctx, base, 0x00070008, frame.At(0x50), 0x10, overlapped);
}

// DWORD XMPInternal_GetStatus(client, status_out)
void Native_Internal_GetStatus(PPCContext& ctx, u8* base) {
  Sf3XmpMsg09();
  const uint32_t a3 = ctx.r3.u32, a4 = ctx.r4.u32;
  Frame frame(ctx, base, 0x60);
  frame.Store(0x50, a3);
  frame.Store(0x54, a4);
  InProcessCall(ctx, base, 0x00070009, frame.At(0x50));
}

// DWORD XMPInternal_SetVolume(client, float volume, overlapped)
void Native_Internal_SetVolume(PPCContext& ctx, u8* base) {
  Sf3XmpSetVolume(ctx.f1.f64);
  const uint32_t client = ctx.r3.u32, overlapped = ctx.r5.u32;
  const uint32_t volume = std::bit_cast<uint32_t>(static_cast<float>(ctx.f1.f64));
  Frame frame(ctx, base, 0x70);
  frame.Store(0x50, client);
  frame.Store(0x54, volume);
  SendRequest(ctx, base, 0x0007000C, frame.At(0x50), 8, overlapped);
}

// DWORD XMPInternal_SetPlaybackController(client, controller, playback_client). The music hook may change
// playback_client (see sf3_bgm.cpp), so it runs first, as it did before the original.
void Native_Internal_SetPlaybackController(PPCContext& ctx, u8* base) {
  Sf3XmpSetController(ctx.r3, ctx.r4, ctx.r5);
  const uint32_t client = ctx.r3.u32, controller = ctx.r4.u32, playback_client = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  frame.Store(0x58, client);
  frame.Store(0x5C, controller);
  frame.Store(0x60, playback_client);
  int32_t result = SendRequestEx(ctx, base, 0x0007001A, frame.At(0x58), 12,
                                 client == 0 ? frame.SystemClientBlock(0x50) : 0);
  Return(ctx, result < 0 ? ToWin32(result) : 0);
}

// DWORD XMPInternal_GetPlaybackController(client, controller_out, playback_client_out)
void Native_Internal_GetPlaybackController(PPCContext& ctx, u8* base) {
  Sf3XmpMsg1B();
  const uint32_t a3 = ctx.r3.u32, a4 = ctx.r4.u32, a5 = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  frame.Store(0x50, a3);
  frame.Store(0x54, a4);
  frame.Store(0x58, a5);
  InProcessCall(ctx, base, 0x0007001B, frame.At(0x50));
}

// DWORD XMPInternal_Stop(client, r4 unused, overlapped)
void Native_Internal_Stop(PPCContext& ctx, u8* base) {
  Sf3XmpStop();
  const uint32_t client = ctx.r3.u32, overlapped = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  frame.Store(0x50, client);
  frame.Store(0x54, 0);
  SendRequest(ctx, base, 0x00070004, frame.At(0x50), 8, overlapped);
}

// --- The public XMP API (XDK names): wrappers that pass the title client, 2 ----------------------

constexpr uint64_t kTitleClient = 2;

// DWORD XMPCreateTitlePlaylist(songs, count, flags, name, song_handles, playlist_handle)
void Native_CreateTitlePlaylist(PPCContext& ctx, u8* base) {
  ctx.r9.u64 = ctx.r8.u64;
  ctx.r8.u64 = ctx.r7.u64;
  ctx.r7.u64 = ctx.r6.u64;
  ctx.r6.u64 = ctx.r5.u64;
  ctx.r5.u64 = ctx.r4.u64;
  ctx.r4.u64 = ctx.r3.u64;
  ctx.r3.u64 = kTitleClient;
  sub_824F5E00(ctx, base);
}

// DWORD XMPDeleteTitlePlaylist(playlist)
void Native_DeleteTitlePlaylist(PPCContext& ctx, u8* base) {
  ctx.r4.u64 = ctx.r3.u64;
  ctx.r3.u64 = kTitleClient;
  sub_824F5FB0(ctx, base);
}

// DWORD XMPStop(overlapped)
void Native_Stop(PPCContext& ctx, u8* base) {
  ctx.r5.u64 = ctx.r3.u64;
  ctx.r4.u64 = 0;
  ctx.r3.u64 = kTitleClient;
  sub_824F6338(ctx, base);
}

// DWORD XMPSetPlaybackBehavior(mode, repeat, flags, overlapped)
void Native_SetPlaybackBehavior(PPCContext& ctx, u8* base) {
  ctx.r7.u64 = ctx.r6.u64;
  ctx.r6.u64 = ctx.r5.u64;
  ctx.r5.u64 = ctx.r4.u64;
  ctx.r4.u64 = ctx.r3.u64;
  ctx.r3.u64 = kTitleClient;
  sub_824F60A0(ctx, base);
}

// DWORD XMPGetStatus(status_out)
void Native_GetStatus(PPCContext& ctx, u8* base) {
  ctx.r4.u64 = ctx.r3.u64;
  ctx.r3.u64 = kTitleClient;
  sub_824F6138(ctx, base);
}

// DWORD XMPSetVolume(float volume, overlapped)
void Native_SetVolume(PPCContext& ctx, u8* base) {
  ctx.r5.u64 = ctx.r4.u64;
  ctx.r3.u64 = kTitleClient;
  sub_824F61A0(ctx, base);
}

// --- Taking over the music from the player's own background music -------------------------------
//
// On dashboards before 0x0008A100 (system version bits 8..23) the game keeps the state itself,
// under a lock: whether it has taken over, and whether the player's music was the controller then.

constexpr uint32_t kLock = 0x825E00E4;       // critical section
constexpr uint32_t kTaken = 0x8264DC34;      // 1 while the game has the music
constexpr uint32_t kWasDefault = 0x8264DC38;  // 1 if the controller was 0 when it took over

uint32_t LoadGuest(const u8* base, uint32_t address) {
  uint32_t value;
  std::memcpy(&value, base + address, 4);
  return __builtin_bswap32(value);
}
void StoreGuest(u8* base, uint32_t address, uint32_t value) {
  value = __builtin_bswap32(value);
  std::memcpy(base + address, &value, 4);
}

bool OldDashboard(PPCContext& ctx, u8* base) {
  uint32_t version = uint32_t(Call(__imp__XamGetSystemVersion, ctx, base, 0));
  return (version & 0x00FFFF00) < 0x0008A100;
}

uint64_t SetController(PPCContext& ctx, u8* base, uint32_t controller, uint32_t playback_client) {
  Call(sub_824F6228, ctx, base, kTitleClient, controller, playback_client);
  return ctx.r3.u64;
}

// DWORD XMPOverrideBackgroundMusic(void)
void Native_OverrideBackgroundMusic(PPCContext& ctx, u8* base) {
  if (!OldDashboard(ctx, base)) return void(ctx.r3.u64 = SetController(ctx, base, 0, 1));
  Frame frame(ctx, base, 0x80);
  Call(__imp__RtlEnterCriticalSection, ctx, base, kLock);
  uint64_t result;
  if (LoadGuest(base, kTaken) == 1) {
    result = kErrorFunctionFailed;
  } else {
    Call(sub_824F62D0, ctx, base, kTitleClient, frame.At(0x50), frame.At(0x54));
    result = ctx.r3.u64;
    bool taken = false;
    if (result == 0) {
      StoreGuest(base, kWasDefault, frame.Load(0x50) == 0 ? 1 : 0);
      result = SetController(ctx, base, 0, 1);
      taken = result == 0;
    }
    if (!taken) StoreGuest(base, kWasDefault, 0);
    StoreGuest(base, kTaken, taken ? 1 : 0);
  }
  Call(__imp__RtlLeaveCriticalSection, ctx, base, kLock);
  ctx.r3.u64 = result;
}

// DWORD XMPRestoreBackgroundMusic(void)
void Native_RestoreBackgroundMusic(PPCContext& ctx, u8* base) {
  if (!OldDashboard(ctx, base)) return void(ctx.r3.u64 = SetController(ctx, base, 4, 0));
  Frame frame(ctx, base, 0x80);
  Call(__imp__RtlEnterCriticalSection, ctx, base, kLock);
  uint64_t result;
  if (LoadGuest(base, kTaken) == 0) {
    result = kErrorFunctionFailed;
  } else {
    result = SetController(ctx, base, LoadGuest(base, kWasDefault) == 1 ? 0 : 4, 0);
    StoreGuest(base, kWasDefault, 0);
    StoreGuest(base, kTaken, 0);
  }
  Call(__imp__RtlLeaveCriticalSection, ctx, base, kLock);
  ctx.r3.u64 = result;
}

// --- Small helpers in the same object -----------------------------------------------------------

// StoreOne(DWORD* p): sets *p to 1.
void Native_StoreOne(PPCContext& ctx, u8* base) { StoreGuest(base, ctx.r3.u32, 1); }

// XMPInternal_LockObject_Destructor: scalar deleting destructor of the XMP state object at
// 825E00E0 (vtable 820A2398): resets the vtable, frees the object when bit 0 of r4 is set,
// returns the object.
void Native_Internal_LockObject_Destructor(PPCContext& ctx, u8* base) {
  const uint64_t self = ctx.r3.u64;
  StoreGuest(base, ctx.r3.u32, 0x820A2398);
  if (ctx.r4.u32 & 1) {
    Frame frame(ctx, base, 0x60);
    sub_821E88B8(ctx, base);  // operator delete(self); r3 is still self
  }
  ctx.r3.u64 = self;
}

// XuiInternal_FreeNodeList: frees a singly linked list (next pointer at +4) with XuiFree and clears its head at *r3.
void Native_XuiInternal_FreeNodeList(PPCContext& ctx, u8* base) {
  const uint32_t head = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t node = LoadGuest(base, head); node != 0;) {
    uint32_t next = LoadGuest(base, node + 4);
    Call(sub_82506EF0, ctx, base, node);
    node = next;
  }
  StoreGuest(base, head, 0);
}

// XuiInternal_UnusedForward: calls 82507FC0(r4, r5 + 4). Nothing calls it.
void Native_XuiInternal_UnusedForward(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = ctx.r4.u64;
  ctx.r4.u64 = ctx.r5.u64 + 4;
  sub_82507FC0(ctx, base);
}

bool NativeEnabled() {
  static const bool enabled = [] {
    const char* value = std::getenv("SF3_NATIVE_XMP");
    bool on = !(value && std::string_view(value) == "off");
    REXLOG_INFO("[sf3 xmp] XMP functions: {}",
                on ? "native" : "recompiled originals (SF3_NATIVE_XMP=off)");
    return on;
  }();
  return enabled;
}

}  // namespace

// Logs the first call of each native function, to show which ones a session reached.
#define SF3_XMP(name, symbol)                                                    \
  REX_HOOK_RAW(symbol) {                                                         \
    if (::sf3::Journaling()) [[unlikely]] /* a journal check records it */       \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    if (!NativeEnabled()) return __imp__##symbol(ctx, base);                     \
    static std::atomic_flag called;                                              \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 xmp] first call: " #name);     \
    Native_##name(ctx, base);                                                    \
  }
#define SF3_XMP_CALLS(name, symbol)
#include "sites/retail/xmp_sites.h"

#endif  // SF3_RETAIL
