// Native C++ versions of the game's C runtime (82209C00..82222C00) and some of the system library after
// it (to 82227000), retail build: math, number conversion, printf, scanf, checked string functions, heap
// wrappers, per-thread data, locks, UTF-8, block copies and shader profile names. The plain
// string and memory functions (memcpy, strncmp, ...) are in sf3_crt.cpp. Addresses are in
// src/sites/retail/crt_runtime_sites.h.
//
// The runtime is Microsoft's Visual C++ 2005 one, built for the Xbox 360. The functions follow the
// recompiled code, not the C standard: the math functions use the same polynomials with the same
// constants (read from guest memory) and the same fused operations, so results match bit for bit,
// and printf has the original's limits and digit generation. Shared helpers work on host values;
// the functions below them read the arguments from the guest registers.
//
// Still recompiled: the compiler's register save/restore helpers, setjmp/longjmp and the stack
// probe, C++ exception handling, the file functions, the math error reports, and start-up and
// exit. None of them is a plain function of its arguments, or the game hardly uses them.
//
// SF3_NATIVE_CRT=off runs the recompiled originals. =check runs the originals, with a self-test on
// the first sprintf: each testable function runs as the original and natively on the same random
// input (SF3_CRT_TEST_SEED), and results, memory, errno and the other per-thread data must match.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <bit>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <map>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

// The functions here: originals and hooked symbols.
#define SF3_CRTRT(name, symbol)                                 \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/crt_runtime_sites.h"
#undef SF3_CRTRT

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_82181678)  // GetCurrentThreadId
SF3_GUEST(sub_821818C0)  // XPhysicalAlloc
SF3_GUEST(sub_821819B8)  // XPhysicalSize
SF3_GUEST(sub_821819C0)  // XPhysicalFree
SF3_GUEST(sub_82182C48)  // SleepEx
SF3_GUEST(sub_82186B28)  // _msize
SF3_GUEST(sub_822180E0)  // _filbuf
SF3_GUEST(sub_82222E28)  // _filwbuf
SF3_GUEST(sub_8221E700)  // _getbuf
SF3_GUEST(sub_82225430)  // DebugPrintTrap
SF3_GUEST(sub_82181800)  // GetLastError
SF3_GUEST(sub_82182E08)  // SetLastError
SF3_GUEST(sub_821832F8)  // XRegisterThreadNotifyRoutine
SF3_GUEST(sub_821848C0)  // HeapSize
SF3_GUEST(sub_82185620)  // HeapAlloc
SF3_GUEST(sub_82185F10)  // HeapFree
SF3_GUEST(sub_82186200)  // HeapReAlloc
SF3_GUEST(sub_82186B60)  // GetProcessHeap
SF3_GUEST(sub_8220C0D8)  // _amsg_exit
SF3_GUEST(sub_821E88B8)  // operator delete
SF3_GUEST(sub_82212160)  // _flsbuf
SF3_GUEST(sub_82212EB8)  // _invalid_parameter
SF3_GUEST(sub_82212F00)  // _invoke_watson
SF3_GUEST(sub_82216B10)  // _handle_qnan2
SF3_GUEST(sub_82216C68)  // _except2
SF3_GUEST(sub_822239F0)  // OutputDebugStringA
SF3_GUEST(sub_82223CF8)  // OutputDebugStringW
#undef SF3_GUEST
extern "C" void __imp__RtlEnterCriticalSection(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlLeaveCriticalSection(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlInitializeCriticalSection(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlNtStatusToDosError(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlUnicodeToMultiByteN(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlMultiByteToUnicodeN(PPCContext& __restrict, u8*);
extern "C" void __imp__KeTlsAlloc(PPCContext& __restrict, u8*);
extern "C" void __imp__KeTlsFree(PPCContext& __restrict, u8*);
extern "C" void __imp__KeTlsGetValue(PPCContext& __restrict, u8*);
extern "C" void __imp__KeTlsSetValue(PPCContext& __restrict, u8*);

namespace {

using namespace sf3;

constexpr uint32_t kEBadF = 9, kENoMem = 0xC, kEInval = 0x16, kERange = 0x22, kEIlSeq = 0x2A;

// Globals.
constexpr uint32_t kFlsIndex = 0x825C9334;      // index of the per-thread data
constexpr uint32_t kGetValueIndex = 0x825C9338;  // TLS slot that holds the "get value" function
constexpr uint32_t kTlsAllocFn = 0x8263FB78, kTlsGetFn = 0x8263FB7C, kTlsSetFn = 0x8263FB80,
                   kTlsFreeFn = 0x8263FB84;
constexpr uint32_t kErrnoNoPtd = 0x825C98A8, kDosErrnoNoPtd = 0x825C98AC;
constexpr uint32_t kNewHandler = 0x8263FBC0, kPurecallHandler = 0x8263FBC8, kNewMode = 0x8263FBEC;
constexpr uint32_t kLockTable = 0x825C99C8;  // 36 entries: CRITICAL_SECTION*, kind (1 = static)
constexpr uint32_t kStaticLocks = 0x8263FBF0;
constexpr uint32_t kInitLockFn = 0x8263FD7C;
constexpr uint32_t kIob = 0x825C93D8;             // stdin, stdout, stderr, ...
constexpr uint32_t kLocale = 0x825C99C0;          // the initial locale
constexpr uint32_t kLocaleChar = 0x825CA0D8;      // character classes for the wide functions
constexpr uint32_t kCtypeInfo = 0x825C98E0;       // locale information for the is* functions
constexpr uint32_t kLconv = 0x825C9E00;
constexpr uint32_t kOnExitBegin = 0x82654BF4, kOnExitEnd = 0x82654BF0;

constexpr uint32_t kPosInf = 0x825C98B0, kNan = 0x825C98B8;

// --- Calls into the guest -----------------------------------------------------------------------

// Calls with a frame of their own, so that a native function without one does not let the callee
// write over its caller's stack.
uint32_t G(GuestFn fn, PPCContext& ctx, u8* base, uint64_t r3 = 0, uint64_t r4 = 0, uint64_t r5 = 0,
           uint64_t r6 = 0, uint64_t r7 = 0) {
  Frame frame(ctx, base, 0x80);
  return uint32_t(Call(fn, ctx, base, r3, r4, r5, r6, r7));
}
uint32_t Indirect(uint32_t fn, PPCContext& ctx, u8* base, uint64_t r3 = 0, uint64_t r4 = 0) {
  return G(rex::ppc::ResolveFunction(fn), ctx, base, r3, r4);
}

void Ret(PPCContext& ctx, int64_t v) { ctx.r3.s64 = v; }
void RetF(PPCContext& ctx, double v) { ctx.f1.f64 = v; }

double LoadF64(const u8* base, uint32_t a) { return std::bit_cast<double>(Load64(base, a)); }
double LoadF32D(const u8* base, uint32_t a) { return double(LoadF32(base, a)); }

// --- Per-thread data, errno ---------------------------------------------------------------------

uint32_t FlsGetter(PPCContext& ctx, u8* base) {
  uint32_t fn = G(__imp__KeTlsGetValue, ctx, base, Load32(base, kGetValueIndex));
  if (!fn) {
    fn = Load32(base, kTlsGetFn);
    G(__imp__KeTlsSetValue, ctx, base, Load32(base, kGetValueIndex), fn);
  }
  return fn;
}

void InitPtd(PPCContext& ctx, u8* base, uint32_t ptd) {
  Store32(base, ptd + 0x14, 1);           // rand seed
  Store32(base, ptd + 0x5C, 0x825C9AE8);  // signal actions
  Store32(base, ptd, G(sub_82181678, ctx, base));
  Store32(base, ptd + 4, ~0u);
}

uint32_t Calloc(PPCContext& ctx, u8* base, uint32_t count, uint32_t size);
void Free(PPCContext& ctx, u8* base, uint32_t p);

// The thread's _tiddata, created on first use; 0 if that fails. Keeps the last error.
uint32_t GetPtdNoExit(PPCContext& ctx, u8* base) {
  const uint32_t last_error = G(sub_82181800, ctx, base);
  const uint32_t index = Load32(base, kFlsIndex);
  const uint32_t getter = FlsGetter(ctx, base);
  uint32_t ptd = Indirect(getter, ctx, base, index);
  if (ptd == 1) {
    ptd = 0;  // being created: the allocation below came back here
  } else if (ptd == 0) {
    if (Indirect(Load32(base, kTlsSetFn), ctx, base, Load32(base, kFlsIndex), 1)) {
      ptd = Calloc(ctx, base, 1, 0xC4);
      const uint32_t set = Load32(base, kTlsSetFn);
      if (!ptd) {
        Indirect(set, ctx, base, Load32(base, kFlsIndex), 0);
      } else if (Indirect(set, ctx, base, Load32(base, kFlsIndex), ptd)) {
        InitPtd(ctx, base, ptd);
      } else {
        Free(ctx, base, ptd);
        ptd = 0;
      }
    }
  }
  G(sub_82182E08, ctx, base, last_error);
  return ptd;
}

uint32_t GetPtd(PPCContext& ctx, u8* base) {
  const uint32_t ptd = GetPtdNoExit(ctx, base);
  if (!ptd) G(sub_8220C0D8, ctx, base, 0x10);
  return ptd;
}

uint32_t ErrnoAddress(PPCContext& ctx, u8* base) {
  const uint32_t ptd = GetPtdNoExit(ctx, base);
  return ptd ? ptd + 8 : kErrnoNoPtd;
}
uint32_t DosErrnoAddress(PPCContext& ctx, u8* base) {
  const uint32_t ptd = GetPtdNoExit(ctx, base);
  return ptd ? ptd + 0xC : kDosErrnoNoPtd;
}
void SetErrno(PPCContext& ctx, u8* base, uint32_t e) { Store32(base, ErrnoAddress(ctx, base), e); }

// Sets errno and reports an invalid argument, as the checked functions do; returns the error.
uint32_t Invalid(PPCContext& ctx, u8* base, uint32_t e) {
  SetErrno(ctx, base, e);
  G(sub_82212EB8, ctx, base);
  return e;
}

// Windows error -> errno.
uint32_t ErrnoFromOsError(const u8* base, uint32_t os) {
  for (uint32_t i = 0; i < 0x2D; ++i)
    if (Load32(base, 0x825C9740 + i * 8) == os) return Load32(base, 0x825C9744 + i * 8);
  if (os - 0x13 <= 0x11) return 13;          // EACCES
  return os - 0xBC <= 0xE ? 8 : kEInval;     // ENOEXEC
}
void SetErrnoFromLastError(PPCContext& ctx, u8* base) {
  const uint32_t e = ErrnoAddress(ctx, base);
  Store32(base, e, ErrnoFromOsError(base, G(sub_82181800, ctx, base)));
}

void Native_getptd_noexit(PPCContext& ctx, u8* base) { Ret(ctx, GetPtdNoExit(ctx, base)); }
void Native_getptd(PPCContext& ctx, u8* base) { Ret(ctx, GetPtd(ctx, base)); }
void Native_errno(PPCContext& ctx, u8* base) { Ret(ctx, ErrnoAddress(ctx, base)); }
void Native_doserrno(PPCContext& ctx, u8* base) { Ret(ctx, DosErrnoAddress(ctx, base)); }
void Native_get_errno_from_oserr(PPCContext& ctx, u8* base) {
  Ret(ctx, ErrnoFromOsError(base, ctx.r3.u32));
}
void Native_dosmaperr(PPCContext& ctx, u8* base) {
  const uint32_t os = ctx.r3.u32;
  Store32(base, DosErrnoAddress(ctx, base), os);
  const uint32_t at = ErrnoAddress(ctx, base);
  const uint32_t e = ErrnoFromOsError(base, os);
  Store32(base, at, e);
  Ret(ctx, e);
}

void Native_crtTlsAlloc(PPCContext& ctx, u8* base) { __imp__KeTlsAlloc(ctx, base); }
void Native_set_flsgetvalue(PPCContext& ctx, u8* base) { Ret(ctx, FlsGetter(ctx, base)); }

void FreeFls(PPCContext& ctx, u8* base, uint32_t ptd) {
  if (!ptd) return;
  for (uint32_t off : {0x24u, 0x2Cu, 0x34u, 0x3Cu, 0x44u, 0x48u})
    if (const uint32_t p = Load32(base, ptd + off)) Free(ctx, base, p);
  if (const uint32_t p = Load32(base, ptd + 0x5C); p != 0x825C9AE8) Free(ctx, base, p);
  Free(ctx, base, ptd);
}
void Native_freefls(PPCContext& ctx, u8* base) { FreeFls(ctx, base, ctx.r3.u32); }

void Native_freeptd(PPCContext& ctx, u8* base) {
  uint32_t ptd = ctx.r3.u32;
  if (Load32(base, kFlsIndex) != ~0u) {
    if (!ptd && G(__imp__KeTlsGetValue, ctx, base, Load32(base, kGetValueIndex))) {
      const uint32_t index = Load32(base, kFlsIndex);
      const uint32_t getter = G(__imp__KeTlsGetValue, ctx, base, Load32(base, kGetValueIndex));
      ptd = Indirect(getter, ctx, base, index);
    }
    Indirect(Load32(base, kTlsSetFn), ctx, base, Load32(base, kFlsIndex), 0);
    FreeFls(ctx, base, ptd);
  }
  if (const uint32_t slot = Load32(base, kGetValueIndex); slot != ~0u)
    G(__imp__KeTlsSetValue, ctx, base, slot, 0);
}

// --- Heap ---------------------------------------------------------------------------------------

constexpr uint32_t kMaxRequest = 0xFFFFF000;

uint32_t ProcessHeap(PPCContext& ctx, u8* base) { return G(sub_82186B60, ctx, base); }

uint32_t CallNewHandler(PPCContext& ctx, u8* base, uint32_t size) {
  const uint32_t handler = Load32(base, kNewHandler);
  return handler && Indirect(handler, ctx, base, size) ? 1 : 0;
}

uint32_t Malloc(PPCContext& ctx, u8* base, uint32_t size) {
  if (size > kMaxRequest) {
    CallNewHandler(ctx, base, size);
    SetErrno(ctx, base, kENoMem);
    return 0;
  }
  for (;;) {
    const uint32_t heap = ProcessHeap(ctx, base);
    if (const uint32_t p = G(sub_82185620, ctx, base, heap, 0, size ? size : 1)) return p;
    if (Load32(base, kNewMode) == 0) SetErrno(ctx, base, kENoMem);
    else if (CallNewHandler(ctx, base, size)) continue;
    SetErrno(ctx, base, kENoMem);
    return 0;
  }
}

void Free(PPCContext& ctx, u8* base, uint32_t p) {
  if (!p) return;
  if (!G(sub_82185F10, ctx, base, ProcessHeap(ctx, base), 0, p)) SetErrnoFromLastError(ctx, base);
}

uint32_t Realloc(PPCContext& ctx, u8* base, uint32_t old, uint32_t size) {
  if (!old) return Malloc(ctx, base, size);
  if (!size) {
    Free(ctx, base, old);
    return 0;
  }
  while (size <= kMaxRequest) {
    const uint32_t heap = ProcessHeap(ctx, base);
    Frame frame(ctx, base, 0x80);
    if (const uint32_t p = uint32_t(Call(sub_82186200, ctx, base, heap, 0, old, size))) return p;
    if (Load32(base, kNewMode) == 0 || !CallNewHandler(ctx, base, size)) {
      SetErrnoFromLastError(ctx, base);
      return 0;
    }
  }
  CallNewHandler(ctx, base, size);
  SetErrno(ctx, base, kENoMem);
  return 0;
}

// error receives ENOMEM when there is no memory (an overflow reports through errno instead).
uint32_t CallocImpl(PPCContext& ctx, u8* base, uint32_t count, uint32_t size, uint32_t* error) {
  if (count && kMaxRequest / count < size) {
    Invalid(ctx, base, kENoMem);
    return 0;
  }
  uint32_t bytes = count * size;
  if (!bytes) bytes = 1;
  for (;;) {
    if (bytes <= kMaxRequest) {
      const uint32_t heap = ProcessHeap(ctx, base);
      if (const uint32_t p = G(sub_82185620, ctx, base, heap, 8, bytes)) return p;
    }
    if (Load32(base, kNewMode) == 0 || !CallNewHandler(ctx, base, bytes)) {
      if (error) *error = kENoMem;
      return 0;
    }
  }
}

uint32_t Calloc(PPCContext& ctx, u8* base, uint32_t count, uint32_t size) {
  uint32_t error = 0;
  const uint32_t p = CallocImpl(ctx, base, count, size, &error);
  if (!p && error) SetErrno(ctx, base, error);
  return p;
}

uint32_t MSize(PPCContext& ctx, u8* base, uint32_t p) {
  if (!p) {
    Invalid(ctx, base, kEInval);
    return ~0u;
  }
  return G(sub_821848C0, ctx, base, ProcessHeap(ctx, base), 0, p);
}

void Native_malloc(PPCContext& ctx, u8* base) { Ret(ctx, Malloc(ctx, base, ctx.r3.u32)); }
void Native_free(PPCContext& ctx, u8* base) { Free(ctx, base, ctx.r3.u32); }
void Native_operator_delete_array(PPCContext& ctx, u8* base) { sub_821E88B8(ctx, base); }
void Native_realloc(PPCContext& ctx, u8* base) {
  Ret(ctx, Realloc(ctx, base, ctx.r3.u32, ctx.r4.u32));
}
void Native_calloc_impl(PPCContext& ctx, u8* base) {
  const uint32_t at = ctx.r5.u32;
  uint32_t error = 0;
  Ret(ctx, CallocImpl(ctx, base, ctx.r3.u32, ctx.r4.u32, &error));
  if (at && error) Store32(base, at, error);
}
void Native_calloc(PPCContext& ctx, u8* base) {
  Ret(ctx, Calloc(ctx, base, ctx.r3.u32, ctx.r4.u32));
}
void Native_recalloc(PPCContext& ctx, u8* base) {
  const uint32_t old = ctx.r3.u32, count = ctx.r4.u32, size = ctx.r5.u32;
  if (count && kMaxRequest / count < size) {
    Invalid(ctx, base, kENoMem);
    return Ret(ctx, 0);
  }
  const uint32_t bytes = count * size;
  const uint32_t old_size = old ? MSize(ctx, base, old) : 0;
  const uint32_t p = Realloc(ctx, base, old, bytes);
  if (p && old_size < bytes) std::memset(base + p + old_size, 0, bytes - old_size);
  Ret(ctx, p);
}
void Native_msize(PPCContext& ctx, u8* base) { Ret(ctx, int32_t(MSize(ctx, base, ctx.r3.u32))); }
void Native_callnewh(PPCContext& ctx, u8* base) { Ret(ctx, CallNewHandler(ctx, base, ctx.r3.u32)); }

// --- Locks --------------------------------------------------------------------------------------

uint32_t InitLock(PPCContext& ctx, u8* base, uint32_t cs, uint32_t spin) {
  uint32_t fn = Load32(base, kInitLockFn);
  if (!fn) {
    fn = 0x82215F78;
    Store32(base, kInitLockFn, fn);
  }
  return Indirect(fn, ctx, base, cs, spin);
}

void Lock(PPCContext& ctx, u8* base, uint32_t n);
void Unlock(PPCContext& ctx, u8* base, uint32_t n) {
  G(__imp__RtlLeaveCriticalSection, ctx, base, Load32(base, kLockTable + n * 8));
}

uint32_t InitLockNumber(PPCContext& ctx, u8* base, uint32_t n) {
  const uint32_t slot = kLockTable + n * 8;
  if (Load32(base, slot)) return 1;
  const uint32_t cs = Malloc(ctx, base, 0x1C);
  if (!cs) {
    SetErrno(ctx, base, kENoMem);
    return 0;
  }
  uint32_t ok = 1;
  Lock(ctx, base, 10);
  if (Load32(base, slot)) {
    Free(ctx, base, cs);  // another thread was first
  } else if (InitLock(ctx, base, cs, 4000)) {
    Store32(base, slot, cs);
  } else {
    Free(ctx, base, cs);
    SetErrno(ctx, base, kENoMem);
    ok = 0;
  }
  Unlock(ctx, base, 10);
  return ok;
}

void Lock(PPCContext& ctx, u8* base, uint32_t n) {
  const uint32_t slot = kLockTable + n * 8;
  if (!Load32(base, slot) && !InitLockNumber(ctx, base, n)) G(sub_8220C0D8, ctx, base, 0x11);
  G(__imp__RtlEnterCriticalSection, ctx, base, Load32(base, slot));
}

void Native_lock(PPCContext& ctx, u8* base) { Lock(ctx, base, ctx.r3.u32); }
void Native_unlock(PPCContext& ctx, u8* base) { Unlock(ctx, base, ctx.r3.u32); }
void Native_lockexit(PPCContext& ctx, u8* base) { Lock(ctx, base, 8); }
void Native_unlockexit(PPCContext& ctx, u8* base) { Unlock(ctx, base, 8); }
void Native_mtinitlocknum(PPCContext& ctx, u8* base) {
  Ret(ctx, InitLockNumber(ctx, base, ctx.r3.u32));
}
void Native_crtInitCritSecAndSpinCount(PPCContext& ctx, u8* base) {
  Ret(ctx, InitLock(ctx, base, ctx.r3.u32, ctx.r4.u32));
}
void Native_crtInitCritSecNoSpinCount(PPCContext& ctx, u8* base) {
  G(__imp__RtlInitializeCriticalSection, ctx, base, ctx.r3.u32);
  Ret(ctx, 1);
}

uint32_t InitLocks(PPCContext& ctx, u8* base) {
  uint32_t cs = kStaticLocks;
  for (uint32_t i = 0; i < 36; ++i) {
    const uint32_t slot = kLockTable + i * 8;
    if (Load32(base, slot + 4) != 1) continue;
    Store32(base, slot, cs);
    if (!InitLock(ctx, base, cs, 4000)) {
      Store32(base, slot, 0);
      return 0;
    }
    cs += 0x1C;
  }
  return 1;
}
void DeleteLocks(PPCContext& ctx, u8* base) {
  for (uint32_t i = 0; i < 36; ++i) {
    const uint32_t slot = kLockTable + i * 8;
    const uint32_t cs = Load32(base, slot);
    if (cs && Load32(base, slot + 4) != 1) {
      Free(ctx, base, cs);
      Store32(base, slot, 0);
    }
  }
}
void Native_mtinitlocks(PPCContext& ctx, u8* base) { Ret(ctx, InitLocks(ctx, base)); }
void Native_mtdeletelocks(PPCContext& ctx, u8* base) { DeleteLocks(ctx, base); }

// FILE locks: the first 20 streams share the numbered locks from 16, the others have their own.
void Native_lock_file(PPCContext& ctx, u8* base) {
  const uint32_t f = ctx.r3.u32;
  if (f >= kIob && f <= kIob + 0x260) {
    Lock(ctx, base, (f - kIob) / 32 + 16);
    Store32(base, f + 0xC, Load32(base, f + 0xC) | 0x8000);
  } else {
    G(__imp__RtlEnterCriticalSection, ctx, base, f + 0x20);
  }
}
void Native_unlock_file(PPCContext& ctx, u8* base) {
  const uint32_t f = ctx.r3.u32;
  if (f >= kIob && f <= kIob + 0x260) {
    Store32(base, f + 0xC, Load32(base, f + 0xC) & ~0x8000u);
    Unlock(ctx, base, (f - kIob) / 32 + 16);
  } else {
    G(__imp__RtlLeaveCriticalSection, ctx, base, f + 0x20);
  }
}
void Native_lock_file2(PPCContext& ctx, u8* base) {
  const int32_t i = ctx.r3.s32;
  const uint32_t f = ctx.r4.u32;
  if (i < 20) {
    Lock(ctx, base, i + 16);
    Store32(base, f + 0xC, Load32(base, f + 0xC) | 0x8000);
  } else {
    G(__imp__RtlEnterCriticalSection, ctx, base, f + 0x20);
  }
}
void Native_unlock_file2(PPCContext& ctx, u8* base) {
  const int32_t i = ctx.r3.s32;
  const uint32_t f = ctx.r4.u32;
  if (i < 20) {
    Store32(base, f + 0xC, Load32(base, f + 0xC) & ~0x8000u);
    Unlock(ctx, base, i + 16);
  } else {
    G(__imp__RtlLeaveCriticalSection, ctx, base, f + 0x20);
  }
}

// --- Start-up and exit lists, handlers ----------------------------------------------------------

void Native_onexitinit(PPCContext& ctx, u8* base) {
  const uint32_t list = Calloc(ctx, base, 32, 4);
  Store32(base, kOnExitBegin, list);
  Store32(base, kOnExitEnd, list);
  if (!list) return Ret(ctx, 0x18);
  Store32(base, list, 0);
  Ret(ctx, 0);
}

uint32_t OnExit(PPCContext& ctx, u8* base, uint32_t fn) {
  Lock(ctx, base, 8);
  uint32_t result = 0;
  uint32_t end = Load32(base, kOnExitEnd);
  const uint32_t begin = Load32(base, kOnExitBegin);
  const uint32_t used = end - begin;
  bool room = end >= begin && used + 4 >= 4;
  if (room) {
    const uint32_t size = MSize(ctx, base, begin);
    if (size < used + 4) {
      const uint32_t grow = size < 0x800 ? size : 0x800;
      uint32_t p = 0;
      if (grow + size >= size) p = Realloc(ctx, base, begin, grow + size);
      if (!p && size + 16 >= size) p = Realloc(ctx, base, begin, size + 16);
      room = p != 0;
      if (p) {
        Store32(base, kOnExitBegin, p);
        end = p + (int32_t(used) >> 2) * 4;
      }
    }
  }
  if (room) {
    Store32(base, end, fn);
    Store32(base, kOnExitEnd, end + 4);
    result = fn;
  }
  Unlock(ctx, base, 8);
  return result;
}
void Native_onexit(PPCContext& ctx, u8* base) { Ret(ctx, OnExit(ctx, base, ctx.r3.u32)); }
void Native_atexit(PPCContext& ctx, u8* base) { Ret(ctx, OnExit(ctx, base, ctx.r3.u32) ? 0 : -1); }

void Native_initterm(PPCContext& ctx, u8* base) {
  const uint32_t end = ctx.r4.u32;
  for (uint32_t p = ctx.r3.u32; p < end; p += 4)
    if (const uint32_t fn = Load32(base, p)) Indirect(fn, ctx, base);
}

void InitPointers(PPCContext& ctx, u8* base) {
  Store32(base, kNewHandler, 0);
  Store32(base, kInitLockFn, 0);
  Store32(base, 0x82654BE0, 0);  // invalid parameter handler
  Store32(base, kPurecallHandler, 0);
  Store32(base, 0x8263FD78, 0x82215EA0);  // what _inconsistency calls: terminate
  Store32(base, 0x825C9330, 0x8220C2F8);  // how _amsg_exit exits: _exit
}
void Native_init_pointers(PPCContext& ctx, u8* base) { InitPointers(ctx, base); }

void MtTerm(PPCContext& ctx, u8* base) {
  if (const uint32_t i = Load32(base, kFlsIndex); i != ~0u) {
    Indirect(Load32(base, kTlsFreeFn), ctx, base, i);
    Store32(base, kFlsIndex, ~0u);
  }
  if (const uint32_t i = Load32(base, kGetValueIndex); i != ~0u) {
    G(__imp__KeTlsFree, ctx, base, i);
    Store32(base, kGetValueIndex, ~0u);
  }
  DeleteLocks(ctx, base);
}
void Native_mtterm(PPCContext& ctx, u8* base) { MtTerm(ctx, base); }

void Native_mtinit(PPCContext& ctx, u8* base) {
  Store32(base, kTlsAllocFn, 0x8220C908);
  Store32(base, kTlsGetFn, 0x825615E4);
  Store32(base, kTlsSetFn, 0x825615F4);
  Store32(base, kTlsFreeFn, 0x82561604);
  const uint32_t slot = G(__imp__KeTlsAlloc, ctx, base);
  Store32(base, kGetValueIndex, slot);
  if (slot == ~0u || !G(__imp__KeTlsSetValue, ctx, base, slot, Load32(base, kTlsGetFn)))
    return Ret(ctx, 0);
  InitPointers(ctx, base);
  if (InitLocks(ctx, base)) {
    const uint32_t index = Indirect(Load32(base, kTlsAllocFn), ctx, base, 0x8220CB10);
    Store32(base, kFlsIndex, index);
    if (index != ~0u) {
      const uint32_t ptd = Calloc(ctx, base, 1, 0xC4);
      if (ptd && Indirect(Load32(base, kTlsSetFn), ctx, base, Load32(base, kFlsIndex), ptd)) {
        InitPtd(ctx, base, ptd);
        Store32(base, 0x8263FB74, 0x82216080);  // frees the data when a thread ends
        G(sub_821832F8, ctx, base, 0x8263FB6C, 1);
        return Ret(ctx, 1);
      }
    }
  }
  MtTerm(ctx, base);
  Ret(ctx, 0);
}

#define SF3_SETTER(name, address) \
  void Native_##name(PPCContext& ctx, u8* base) { Store32(base, address, ctx.r3.u32); }
SF3_SETTER(initp_heap_handler, kNewHandler)
SF3_SETTER(initp_misc_purevirt, kPurecallHandler)
SF3_SETTER(initp_misc_invarg, 0x82654BE0)
SF3_SETTER(initp_misc_initcritsec, kInitLockFn)
#undef SF3_SETTER
void Native_initp_eh_hooks(PPCContext& ctx, u8* base) { Store32(base, 0x8263FD78, 0x82215EA0); }
void Native_crt_debugger_hook(PPCContext& ctx, u8* base) { Store32(base, 0x82654AD0, 0); }
void Native_get_sigabrt(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, 0x8263FD98)); }
void Native_set_abort_behavior(PPCContext& ctx, u8* base) {
  const uint32_t flags = ctx.r3.u32, mask = ctx.r4.u32, old = Load32(base, 0x825C93D0);
  Store32(base, 0x825C93D0, (old & ~mask) | (flags & mask));
  Ret(ctx, old);
}
void Native_SetImageBase(PPCContext& ctx, u8* base) {
  const uint32_t v = ctx.r3.u32;
  Store32(base, GetPtd(ctx, base) + 0x90, v);
}
void Native_GetImageBase(PPCContext& ctx, u8* base) {
  Ret(ctx, Load32(base, GetPtd(ctx, base) + 0x90));
}
void Native_iob_func(PPCContext& ctx, u8* base) { Ret(ctx, int32_t(kIob)); }
void Native_fileno(PPCContext& ctx, u8* base) {
  if (!ctx.r3.u32) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  Ret(ctx, Load32(base, ctx.r3.u32 + 0x10));
}

// rand: the Visual C++ generator, with the seed per thread.
void Native_srand(PPCContext& ctx, u8* base) {
  const uint32_t seed = ctx.r3.u32;
  Store32(base, GetPtd(ctx, base) + 0x14, seed);
}
void Native_rand(PPCContext& ctx, u8* base) {
  const uint32_t ptd = GetPtd(ctx, base);
  const uint32_t seed = Load32(base, ptd + 0x14) * 214013 + 2531011;
  Store32(base, ptd + 0x14, seed);
  Ret(ctx, (seed >> 16) & 0x7FFF);
}

// --- Math ---------------------------------------------------------------------------------------

// PowerPC operations, as the recompiled code does them.
double Fmadd(double a, double c, double b) { return std::fma(a, c, b); }
double Fmsub(double a, double c, double b) { return std::fma(a, c, -b); }
double Fnmsub(double a, double c, double b) { return -std::fma(a, c, -b); }
int64_t Fctid(double v) {
  return std::isnan(v) ? INT64_MIN : v >= 0x1p63 ? INT64_MAX : simde_mm_cvtsd_si64(simde_mm_load_sd(&v));
}
int64_t Fctidz(double v) {
  return std::isnan(v) ? INT64_MIN : v >= 0x1p63 ? INT64_MAX : simde_mm_cvttsd_si64(simde_mm_load_sd(&v));
}
int32_t Fctiwz(double v) {
  return std::isnan(v)           ? INT_MIN
         : v >= double(INT_MAX) ? INT_MAX
                                 : simde_mm_cvttsd_si32(simde_mm_load_sd(&v));
}
double Fsel(double s, double a, double b) { return s >= 0.0 ? a : b; }

uint64_t Bits(double v) { return std::bit_cast<uint64_t>(v); }
double FromBits(uint64_t v) { return std::bit_cast<double>(v); }
uint32_t Top16(double v) { return uint32_t(Bits(v) >> 48); }
double WithTop16(double v, uint32_t top) {
  return FromBits((Bits(v) & 0x0000FFFFFFFFFFFFull) | uint64_t(top & 0xFFFF) << 48);
}
bool SignBit(double v) { return Bits(v) >> 63; }

// Sets the exponent so that the value is in [0.5, 1) times 2^e.
double SetExp(double v, int32_t e) {
  return WithTop16(v, (uint32_t(e + 0x3FE) << 4) | (Top16(v) & 0x800F));
}
int32_t GetExp(double v) { return int16_t(((Top16(v) >> 4) & 0x7FF) - 0x3FE); }

// Splits into a mantissa in [0.5, 1) and an exponent (frexp).
double Decomp(double v, int32_t* exponent) {
  if (v == 0.0) {
    *exponent = 0;
    return v;
  }
  if ((Top16(v) & 0x7FF0) == 0) {  // denormal
    const bool negative = v < 0.0;
    uint64_t bits = Bits(v);
    int32_t e = -0x3FD;
    while (!(bits >> 48 & 0x10)) {
      bits <<= 1;
      --e;
    }
    uint32_t top = uint32_t(bits >> 48) & 0xFFEF;
    if (negative) top |= 0x8000;
    *exponent = e;
    return WithTop16(FromBits(bits), (top & 0x800F) | 0x3FE0);
  }
  *exponent = int32_t((Top16(v) >> 4) & 0x7FF) - 0x3FE;
  return WithTop16(v, (Top16(v) & 0x800F) | 0x3FE0);
}

// 1: +infinity, 2: -infinity, 3: quiet NaN, 4: signalling NaN, 0: a number.
int SpType(double v) {
  const uint64_t b = Bits(v);
  if (b == 0x7FF0000000000000ull) return 1;
  if (b == 0xFFF0000000000000ull) return 2;
  const uint32_t top = Top16(v) & 0x7FF8;
  if (top == 0x7FF8) return 3;
  return top == 0x7FF0 && (b & 0x0007FFFFFFFFFFFFull) ? 4 : 0;
}

double CopySign(double v, double sign) {
  return FromBits((Bits(v) & ~(1ull << 63)) | (Bits(sign) & (1ull << 63)));
}

// Rounds to a whole number: 2^52 added and taken away again.
double Frnd(double v) {
  if (v == 0.0 || std::fabs(v) >= 0x1p52) return v;
  if (v < 0.0) {
    const volatile double t = v - 0x1p52;
    return t + 0x1p52;
  }
  const volatile double t = v + 0x1p52;
  return t - 0x1p52;
}

// 0: not a whole number, 1: odd, 2: even.
int IntType(double v) {
  if ((Top16(v) & 0x7FF0) == 0 && (Bits(v) & 0x000FFFFFFFFFFFFFull)) return 0;
  if (!(double(Fctid(v)) == v)) return 0;
  const double half = v * 0.5;
  return double(Fctid(half)) == half ? 2 : 1;
}

// The polynomial sin and cos share, over the remainder r after removing n half turns.
double SinCosPolynomial(const u8* base, double r, int64_t n) {
  const uint32_t t = 0x825C9160;
  const double z = r * r;
  double p = Fmadd(LoadF64(base, t + 0x70), z, LoadF64(base, t + 0x68));
  for (uint32_t off : {0x60u, 0x58u, 0x50u, 0x48u, 0x40u, 0x38u}) p = Fmadd(p, z, LoadF64(base, t + off));
  p = Fmadd(p, z, 1.0);
  const double v = p * r;
  return n & 1 ? -v : v;
}
double Sin(const u8* base, double v) {
  const uint32_t t = 0x825C9160;
  const double x = std::fabs(v);
  const double n = double(Fctid(LoadF64(base, t + 8) * x));
  double r = Fnmsub(LoadF64(base, t + 0x28), n, x);
  r = Fnmsub(LoadF64(base, t + 0x30), n, r);
  double s = SinCosPolynomial(base, r, Fctidz(n));
  s = s * Fsel(v, LoadF32D(base, t + 0x1C), LoadF32D(base, t + 0x20));
  if (Bits(x) == 0) return v;
  return Fsel(x - LoadF64(base, t + 0x10), LoadF64(base, kNan), s);
}
double Cos(const u8* base, double v) {
  const uint32_t t = 0x825C9160;
  const double x = std::fabs(v);
  const double shifted = LoadF64(base, t) + x;
  const double n = double(Fctid(LoadF64(base, t + 8) * shifted));
  const double m = n - LoadF32D(base, t + 0x24);
  double r = Fnmsub(LoadF64(base, t + 0x28), m, x);
  r = Fnmsub(LoadF64(base, t + 0x30), m, r);
  const double c = SinCosPolynomial(base, r, Fctidz(n));
  if (x == LoadF32D(base, t + 0x18)) return LoadF32D(base, t + 0x1C);
  return Fsel(shifted - LoadF64(base, t + 0x10), LoadF64(base, kNan), c);
}

double Tan(const u8* base, double v) {
  if (v == 0.0) return v;
  const uint32_t a = 0x8201C138;
  const int64_t k = Fctid(v * LoadF64(base, a));
  const double n = double(k);
  double r = Fnmsub(LoadF64(base, 0x825C9298), n, v);
  r = Fnmsub(LoadF64(base, 0x825C92A0), n, r);
  const double z = r * r;
  double p = Fnmsub(z, LoadF64(base, 0x8201C1A8), LoadF64(base, a + 0x20));
  double q = Fmsub(z, LoadF64(base, a + 0x50), LoadF64(base, 0x8201C1A0));
  p = Fmsub(p, z, LoadF64(base, 0x8201C198));
  q = Fmadd(q, z, LoadF64(base, a + 0x40));
  p = Fmadd(p, z, LoadF64(base, a + 0x30));
  q = Fmsub(q, z, LoadF64(base, 0x8201C190));
  p = p * r;
  q = Fmadd(q, z, LoadF64(base, a + 0x30));
  const double result = k & 1 ? q / -p : p / q;
  return Fsel(std::fabs(v) - LoadF64(base, a + 0x10), LoadF64(base, kNan), result);
}

// Angle for a ratio in [0, 1], in the eighth of a turn that octant names.
double AtanReduced(const u8* base, double x, int octant) {
  const uint32_t t = 0x825C91E0;
  if (x > LoadF64(base, t + 0x18)) {
    const double s = LoadF64(base, t + 0x28);
    ++octant;
    x = Fmsub(s, x, LoadF32D(base, t + 0xB0)) / (s + x);
  }
  const double z = x * x;
  double p = Fmadd(LoadF64(base, t + 0x50), z, LoadF64(base, t + 0x48));
  double q = LoadF64(base, t + 0x70) + z;
  p = Fmadd(p, z, LoadF64(base, t + 0x40));
  q = Fmadd(q, z, LoadF64(base, t + 0x68));
  p = Fmadd(p, z, LoadF64(base, t + 0x38));
  q = Fmadd(q, z, LoadF64(base, t + 0x60));
  p = p * z;
  q = Fmadd(q, z, LoadF64(base, t + 0x58));
  double r = p * x / q + x;
  if (octant > 1) r = -r;
  return LoadF64(base, t + 0x80 + 8 * octant) + r;
}
double Atan(const u8* base, double v) {
  const uint32_t t = 0x825C91E0;
  const double x = std::fabs(v), one = LoadF32D(base, t + 0xB0);
  double r;
  if (!(x > one)) r = AtanReduced(base, x, 0);
  else if (x > LoadF64(base, t + 0x30)) r = LoadF64(base, t + 8);
  else r = AtanReduced(base, one / x, 2);
  if (Bits(x) == 0) return v;
  return Fsel(v, r, -r);
}
double Atan2(const u8* base, double y, double x) {
  const uint32_t t = 0x825C91E0;
  const double zero = LoadF32D(base, t + 0xA8), pi = LoadF64(base, t + 0x10);
  double r;
  if (x == zero) {
    if (y == zero) {
      if (!SignBit(x)) return y;
      return SignBit(y) ? -pi : pi;
    }
    r = LoadF64(base, t + 8);
  } else {
    double small = std::fabs(y), large = std::fabs(x);
    int octant = 0;
    if (small > large) {
      std::swap(small, large);
      octant = 2;
    }
    r = AtanReduced(base, small / large, octant);
  }
  r = Fsel(x, r, pi - r);
  return SignBit(y) ? -r : r;
}

double AsinCos(const u8* base, double v, bool cosine) {
  const uint32_t t = 0x825C92B0;
  double x = std::fabs(v), z;
  const double half = LoadF32D(base, t + 0xC);
  int i;
  if (x > half) {
    i = cosine ? 0 : 1;
    z = (LoadF32D(base, t + 4) - x) * half;
    x = -(std::sqrt(z) * LoadF32D(base, t + 8));
  } else {
    i = cosine ? 1 : 0;
    z = x * x;
    if (!cosine && v == LoadF32D(base, t)) return v;
  }
  double p = Fmadd(LoadF64(base, t + 0x50), z, LoadF64(base, t + 0x48));
  double q = LoadF64(base, t + 0x78) + z;
  p = Fmadd(p, z, LoadF64(base, t + 0x40));
  q = Fmadd(q, z, LoadF64(base, t + 0x70));
  p = Fmadd(p, z, LoadF64(base, t + 0x38));
  q = Fmadd(q, z, LoadF64(base, t + 0x68));
  p = Fmadd(p, z, LoadF64(base, t + 0x30));
  q = Fmadd(q, z, LoadF64(base, t + 0x60));
  p = p * z;
  q = Fmadd(q, z, LoadF64(base, t + 0x58));
  const double r = p * x / q + x;
  if (!cosine) {
    const double a = r + LoadF64(base, t + 0x10 + 8 * i);
    return Fsel(v, a, -a);
  }
  return Fsel(v, LoadF64(base, t + 0x10 + 8 * i) - r, LoadF64(base, t + 0x20 + 8 * i) + r);
}

double Log(const u8* base, double v) {
  if (v == 1.0) return 0.0;
  uint32_t top = Top16(v);
  if ((top & 0x7FF0) == 0x7FF0)
    return v > LoadF64(base, 0x8201C398) ? v : -LoadF64(base, kNan);
  if (!(v > 0.0)) return -LoadF64(base, v == 0.0 ? kPosInf : kNan);
  int32_t n;
  if (v < LoadF64(base, 0x8201C390)) {  // denormal
    v = v * LoadF64(base, 0x8201C388);
    top = Top16(v);
    n = int32_t((top >> 4) & 0x7FF) - 0x433;
  } else {
    n = int32_t((top >> 4) & 0xFFF) - 0x3FE;
  }
  const uint32_t t = 0x8201C310;
  const double m = WithTop16(v, (top & 0x800F) | 0x3FE0);
  double num, den;
  if (m > LoadF64(base, t)) {  // sqrt(0.5)
    num = (m - 0.5) - 0.5;
    den = (m + 1.0) * 0.5;
  } else {
    --n;
    num = m - 0.5;
    den = (num + 1.0) * 0.5;
  }
  const double z = num / den, w = z * z, e = double(n);
  double p = Fnmsub(w, LoadF64(base, 0x8201C380), LoadF64(base, t + 0x28));
  double q = w - LoadF64(base, 0x8201C378);
  p = Fmsub(p, w, LoadF64(base, 0x8201C370));
  q = Fmadd(q, w, LoadF64(base, t + 0x40));
  p = p * w;
  q = Fmsub(q, w, LoadF64(base, 0x8201C368));
  const double r = Fmsub(p / q + 1.0, z, e * LoadF64(base, 0x8201C360));
  return Fmadd(e, LoadF64(base, t + 8), r);
}

// e^v / 2 over the range reduced by n * ln 2 (the shared part of exp and the hyperbolics' helper).
double ExpReduced(const u8* base, double v, double n) {
  const uint32_t t = 0x825C9360;
  double r = Fnmsub(LoadF64(base, t + 0x28), n, v);
  r = Fnmsub(LoadF64(base, t + 0x30), n, r);
  const double z = r * r;
  double p = Fmadd(LoadF64(base, t + 0x48), z, LoadF64(base, t + 0x40));
  double q = Fmadd(LoadF64(base, t + 0x60), z, LoadF64(base, t + 0x58));
  p = Fmadd(p, z, LoadF64(base, t + 0x38));
  q = Fmadd(q, z, LoadF64(base, t + 0x50));
  p = p * r;
  return p / (q - p);
}
double Exp(const u8* base, double v) {
  const uint32_t t = 0x825C9360;
  const double n = double(Fctid(LoadF64(base, t + 0x20) * v));
  double r = ExpReduced(base, v, n) + LoadF32D(base, t + 0x6C);
  const uint32_t e = uint32_t(Fctiwz(n)) + 1;
  if (e != 0) r = WithTop16(r, ((GetExp(r) + e + 0x3FE) << 4) | (Top16(r) & 0x800F));
  r = Fsel(v - LoadF64(base, t), LoadF64(base, t + 0x10), r);
  return Fsel(LoadF64(base, t + 8) - v, LoadF32D(base, t + 0x68), r);
}

// pow(x, y) when x or y is infinite.
double PowInfinite(const u8* base, double x, double y, double unset) {
  const double inf = LoadF64(base, kPosInf), ax = std::fabs(x);
  if (Bits(y) == 0x7FF0000000000000ull) return ax > 1.0 ? inf : ax < 1.0 ? 0.0 : 1.0;
  if (Bits(y) == 0xFFF0000000000000ull)
    return ax > 1.0 ? 0.0 : ax < 1.0 ? inf : LoadF64(base, kNan);
  if (Bits(x) == 0x7FF0000000000000ull) return y > 0.0 ? inf : Fsel(y, 1.0, 0.0);
  if (Bits(x) == 0xFFF0000000000000ull) {
    const int type = IntType(y);
    if (y > 0.0) return type == 1 ? -inf : inf;
    if (y < 0.0) return type == 1 ? LoadF64(base, 0x825C98D0) : 0.0;
    return 1.0;
  }
  return unset;
}

double Pow(const u8* base, double x, double y) {
  const double inf = LoadF64(base, kPosInf);
  if (y == 0.0) return 1.0;
  if (x == 0.0) {
    const int type = IntType(y);
    if (y < 0.0) return type == 1 ? CopySign(inf, x) : inf;
    if (y > 0.0) return type == 1 ? x : 0.0;
  }
  if ((Top16(x) & 0x7FF0) == 0x7FF0 || (Top16(y) & 0x7FF0) == 0x7FF0) {
    if (SpType(x) >= 3 || SpType(y) >= 3) return x + y;
    return PowInfinite(base, x, y, 0.0);
  }
  double sign = 1.0;
  if (x < 0.0) {
    const int type = IntType(y);
    if (type == 0) return LoadF64(base, kNan);
    if (type == 1) sign = -1.0;
    x = -x;
  }
  const auto overflow = [&] { return inf * sign; };
  const auto underflow = [&] { return sign * 0.0; };
  if (std::fabs(y) > LoadF64(base, 0x825C9340)) {
    if (y < 0.0) x = 1.0 / x;
    return x > 1.0 ? overflow() : x < 1.0 ? underflow() : sign;
  }
  int32_t exponent;
  double m = Decomp(x, &exponent);
  double r;
  int32_t e;
  if (!(y > 128.0) && IntType(x) && IntType(y) && y > 0.0) {
    // Small whole powers of whole numbers: by squaring.
    int32_t n = Fctiwz(y);
    r = 1.0;
    e = int32_t(uint32_t(n) * uint32_t(exponent));
    for (; n; n >>= 1) {
      if (n & 1) r = r * m;
      m = m * m;
    }
    e += GetExp(r);
    if (e > 0xA00) return inf * r * sign;
    if (e < -0x9FD) return r * sign * 0.0;
  } else {
    // 2^(y log2 x), with log2 x and the product split into sixteenths and the rest.
    const uint32_t t = 0x8201C1B0;
    int32_t i = 1;
    if (!(m > LoadF64(base, t + 0x48))) i = 9;
    if (!(m > LoadF64(base, t + 0x20 + 8 * i))) i += 4;
    if (!(m > LoadF64(base, t + 0x10 + 8 * i))) i += 2;
    const int32_t k = exponent * 16 - i;
    const double sixteenth = 0.0625;
    double high, low;
    if ((k < 0 ? -k : k) == 1) {
      low = Log(base, x) * LoadF64(base, t + 0xD8);
      high = 0.0;
    } else {
      const double a = LoadF64(base, t + 8 + 8 * i);
      double s = (m - a) - LoadF64(base, t + 0x90 + 8 * ((i + 1) / 2));
      s = s / (a + m);
      s = s * 2.0;
      const double z = s * s;
      const double c = s * LoadF64(base, t + 0xE0);
      double p = Fmadd(z, LoadF64(base, t + 0x100), LoadF64(base, t + 0xF8));
      p = Fmadd(p, z, LoadF64(base, t + 0xF0));
      p = Fmadd(p, z, LoadF64(base, t + 0xE8));
      p = p * z * s;
      low = Fmadd(p, LoadF64(base, t + 0xD8), c) + s;
      high = double(k) * sixteenth;
    }
    const auto sixteenths = [&](double v) { return double(Fctid(v * 16.0)) * sixteenth; };
    const double y1 = sixteenths(y);
    const double w = Fmadd(y - y1, high, low * y);
    const double w1 = sixteenths(w);
    const double u = Fmadd(y1, high, w1);
    const double u1 = sixteenths(u);
    double rest = (u - u1) + (w - w1);
    const double rest1 = sixteenths(rest);
    const double whole = (u1 + rest1) * 16.0;
    rest = rest - rest1;
    if (whole > LoadF64(base, t + 0x140)) return overflow();
    if (whole < LoadF64(base, t + 0x148)) return underflow();
    int32_t n = Fctiwz(whole);
    if (rest > 0.0) {
      ++n;
      rest = rest - sixteenth;
    }
    const int32_t q = (n < 0 ? 0 : 1) + n / 16;
    double p = Fmadd(rest, LoadF64(base, t + 0x138), LoadF64(base, t + 0x130));
    for (uint32_t off : {0x128u, 0x120u, 0x118u, 0x110u, 0x108u}) p = Fmadd(p, rest, LoadF64(base, t + off));
    p = Fmadd(p, rest, 1.0);
    r = p * LoadF64(base, t + 8 + 8 * (q * 16 - n));
    e = GetExp(r) + q;
  }
  if (e > 0x400) return overflow();
  if (e < -0x3FD) return underflow();
  return SetExp(r, e) * sign;
}

// The math error reports save and restore the floating-point control word.
uint32_t ControlFp(PPCContext& ctx, uint32_t value, uint32_t mask) {
  const uint32_t now = uint32_t(ctx.fpscr.LoadFromHost());
  ctx.fpscr.StoreToHost(((value ^ 0xF8) & mask) | (now & ~mask));
  return now ^ 0xF8;
}

double Ldexp(PPCContext& ctx, u8* base, double v, int32_t n) {
  constexpr uint32_t kMask = 0xC007FEFF;
  const uint32_t old = ControlFp(ctx, 0xF8, kMask);
  const auto except = [&](uint32_t code, double second, double result) {
    Frame frame(ctx, base, 0x80);
    ctx.f1.f64 = v;
    ctx.f2.f64 = second;
    ctx.f3.f64 = result;
    Call(sub_82216C68, ctx, base, code, 0x19, 0, 0, 0, old);
    return ctx.f1.f64;
  };
  const double dn = double(n);
  if ((Top16(v) & 0x7FF0) == 0x7FF0) {
    const int type = SpType(v);
    if (type == 3) {
      Frame frame(ctx, base, 0x80);
      ctx.f1.f64 = v;
      ctx.f2.f64 = dn;
      Call(sub_82216B10, ctx, base, 0x19, 0, 0, old);
      return ctx.f1.f64;
    }
    if (type != 1 && type != 2) return except(8, dn, v + 1.0);
  } else if (v != 0.0) {
    int32_t e;
    const double m = Decomp(v, &e);
    const int64_t sum = int64_t(e) + n;
    if (sum < INT_MIN) return except(0x12, dn, m * 0.0);
    if (sum > 0xA00) return except(0x11, dn, CopySign(LoadF64(base, kPosInf), m));
    if (sum > 0x400) return except(0x11, dn, SetExp(m, int32_t(sum) - 0x600));
    if (sum < -0x9FD) return except(0x12, dn, m * 0.0);
    if (sum < -0x3FD) return except(0x12, dn, SetExp(m, int32_t(sum) + 0x600));
    v = SetExp(m, int32_t(sum));
  }
  ControlFp(ctx, old, kMask);
  return v;
}

#define SF3_MATH(name, expression)                \
  void Native_##name(PPCContext& ctx, u8* base) { \
    ctx.fpscr.DisableFlushMode();                 \
    const double x = ctx.f1.f64;                  \
    RetF(ctx, expression);                        \
  }
SF3_MATH(sin, Sin(base, x))
SF3_MATH(cos, Cos(base, x))
SF3_MATH(tan, Tan(base, x))
SF3_MATH(atan, Atan(base, x))
SF3_MATH(atan2, Atan2(base, x, ctx.f2.f64))
SF3_MATH(asin, AsinCos(base, x, false))
SF3_MATH(acos, AsinCos(base, x, true))
SF3_MATH(asincos, AsinCos(base, x, ctx.r4.s32 != 0))
SF3_MATH(log, Log(base, x))
SF3_MATH(log10, Log(base, x) * LoadF64(base, 0x8201C328))
SF3_MATH(exp, Exp(base, x))
SF3_MATH(pow, Pow(base, x, ctx.f2.f64))
SF3_MATH(ldexp, Ldexp(ctx, base, x, ctx.r4.s32))
SF3_MATH(frnd, Frnd(x))
SF3_MATH(set_exp, SetExp(x, ctx.r4.s32))
SF3_MATH(add_exp, WithTop16(x, ((((Top16(x) >> 4) & 0x7FF) + ctx.r4.u32) << 4) | (Top16(x) & 0x800F)))
SF3_MATH(copysign, CopySign(x, ctx.f2.f64))
SF3_MATH(chgsign, FromBits(Bits(x) ^ (1ull << 63)))
#undef SF3_MATH

void Native_ceil(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const double x = ctx.f1.f64, ax = std::fabs(x), t = double(Fctidz(x));
  const double r = Fsel(LoadF64(base, 0x8201C130) - ax, Fsel(t - x, t, t + 1.0), x);
  RetF(ctx, Fsel(-ax, x, r));
}
void Native_floor(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const double x = ctx.f1.f64, ax = std::fabs(x), t = double(Fctidz(x));
  const double r = Fsel(LoadF64(base, 0x8201C130) - ax, Fsel(x - t, t, t - 1.0), x);
  RetF(ctx, Fsel(-ax, x, r));
}
void Native_exphlp(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const double v = ctx.f1.f64, n = Frnd(LoadF64(base, 0x825C9380) * v);
  const double r = ExpReduced(base, v, n) + 0.5;
  Store32(base, ctx.r4.u32, uint32_t(GetExp(r)) + uint32_t(Fctiwz(n)) + 1);
  RetF(ctx, r);
}
void Native_decomp(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  int32_t e;
  const double m = Decomp(ctx.f1.f64, &e);
  Store32(base, ctx.r4.u32, e);
  RetF(ctx, m);
}
void Native_powhlp(PPCContext& ctx, u8* base) {
  ctx.fpscr.DisableFlushMode();
  const double x = ctx.f1.f64, y = ctx.f2.f64;
  const uint32_t at = ctx.r5.u32;
  const double r = PowInfinite(base, x, y, LoadF64(base, at));
  Store64(base, at, Bits(r));
  Ret(ctx, Bits(y) == 0xFFF0000000000000ull && std::fabs(x) == 1.0);
}
void Native_get_exp(PPCContext& ctx, u8*) { Ret(ctx, GetExp(ctx.f1.f64)); }
void Native_sptype(PPCContext& ctx, u8*) { Ret(ctx, SpType(ctx.f1.f64)); }
void Native_d_inttype(PPCContext& ctx, u8*) {
  ctx.fpscr.DisableFlushMode();
  Ret(ctx, IntType(ctx.f1.f64));
}
void Native_finite(PPCContext& ctx, u8*) { Ret(ctx, (Top16(ctx.f1.f64) & 0x7FF0) != 0x7FF0); }
void Native_isnan(PPCContext& ctx, u8*) { Ret(ctx, SpType(ctx.f1.f64) >= 3); }
void Native_fpclass(PPCContext& ctx, u8*) {
  const double v = ctx.f1.f64;
  const bool negative = SignBit(v);
  int c;
  switch (SpType(v)) {
    case 1: c = 0x200; break;
    case 2: c = 4; break;
    case 3: c = 2; break;
    case 4: c = 1; break;
    default:
      if (v == 0.0) c = negative ? 0x20 : 0x40;
      else if ((Top16(v) & 0x7FF0) == 0) c = negative ? 0x10 : 0x80;
      else c = negative ? 8 : 0x100;
  }
  Ret(ctx, c);
}
void Native_ultod(PPCContext& ctx, u8*) {  // rounds toward zero
  const uint64_t v = ctx.r3.u64;
  if (!v) return RetF(ctx, 0.0);
  const int shift = __builtin_clzll(v);
  RetF(ctx, FromBits(uint64_t(0x43E - shift) << 52 | ((v << shift) >> 11 & 0xFFFFFFFFFFFFFull)));
}

void Native_ctrlfp(PPCContext& ctx, u8*) { Ret(ctx, ControlFp(ctx, ctx.r3.u32, ctx.r4.u32)); }
void Native_statfp(PPCContext& ctx, u8*) { Ret(ctx, uint32_t(ctx.fpscr.LoadFromHost())); }
uint32_t AbstractControl(uint32_t fpscr) {
  uint32_t r = 0x80000;
  switch (fpscr & 3) {
    case 1: r |= 0x300; break;
    case 2: r |= 0x200; break;
    case 3: r |= 0x100; break;
  }
  if (fpscr & 0x08) r |= 1;
  if (fpscr & 0x20) r |= 2;
  if (fpscr & 0x40) r |= 4;
  if (fpscr & 0x10) r |= 8;
  if (fpscr & 0x80) r |= 0x10;
  return r;
}
void Native_abstract_cw(PPCContext& ctx, u8*) { Ret(ctx, AbstractControl(ctx.r3.u32)); }

// --- Character classes --------------------------------------------------------------------------

constexpr uint32_t kUpper = 1, kDigit = 4, kSpace = 8, kHex = 0x80, kAlpha = 0x103;

// Class bits from the locale's table; the plain is* functions do not check the index.
uint32_t CtypeRaw(const u8* base, uint32_t c, uint32_t mask) {
  return Load16(base, Load32(base, kCtypeInfo + 0xC8) + c * 2) & mask;
}
uint32_t LocaleCtype(const u8* base, uint8_t c, uint32_t mask) {
  return Load16(base, Load32(base, Load32(base, kLocale) + 0xC8) + c * 2) & mask;
}
uint32_t IsWideType(const u8* base, uint32_t c, uint32_t mask) {
  c &= 0xFFFF;
  return c < 0x100 ? Load16(base, Load32(base, kLocaleChar) + c * 2) & mask & 0xFFFF : 0;
}

void Native_isalpha(PPCContext& ctx, u8* base) { Ret(ctx, CtypeRaw(base, ctx.r3.u32, kAlpha)); }
void Native_isdigit(PPCContext& ctx, u8* base) { Ret(ctx, CtypeRaw(base, ctx.r3.u32, kDigit)); }
void Native_isxdigit(PPCContext& ctx, u8* base) { Ret(ctx, CtypeRaw(base, ctx.r3.u32, kHex)); }
void Native_isspace(PPCContext& ctx, u8* base) { Ret(ctx, CtypeRaw(base, ctx.r3.u32, kSpace)); }
void Native_isalnum(PPCContext& ctx, u8* base) { Ret(ctx, CtypeRaw(base, ctx.r3.u32, kAlpha | kDigit)); }
void Native_isleadbyte(PPCContext& ctx, u8* base) { Ret(ctx, LocaleCtype(base, ctx.r3.u8, 0x8000)); }
void Native_isctype_l(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  if (c + 1 > 0x100) return Ret(ctx, 0);
  Ret(ctx, Load16(base, Load32(base, Load32(base, kLocale) + 0xC8) + c * 2) & ctx.r4.u32);
}
void Native_iswctype(PPCContext& ctx, u8* base) { Ret(ctx, IsWideType(base, ctx.r3.u32, ctx.r4.u32)); }
void Native_tolower(PPCContext& ctx, u8*) {
  if (ctx.r3.u32 - 'A' <= 25) Ret(ctx, ctx.r3.u32 + 32);
}
void Native_towlower(PPCContext& ctx, u8*) {
  const uint32_t c = ctx.r3.u16;
  if (c == 0xFFFF) return;
  Ret(ctx, c - 'A' <= 25 ? c + 32 : c);
}

// Digit value of a character in any of the scripts the runtime knows, or -1.
int32_t WideDigit(uint32_t c) {
  c &= 0xFFFF;
  static constexpr uint16_t kZeros[] = {0x30,  0x660, 0x6F0, 0x966, 0x9E6, 0xA66,  0xAE6,  0xB66,  0xC66, 0xCE6,
                                        0xD66, 0xE50, 0xED0, 0xF20, 0x1040, 0x17E0, 0x1810, 0xFF10};
  for (uint32_t zero : kZeros)
    if (c - zero < 10) return int32_t(c - zero);
  return -1;
}
void Native_wchartodigit(PPCContext& ctx, u8*) { Ret(ctx, WideDigit(ctx.r3.u32)); }

// --- Strings ------------------------------------------------------------------------------------

// Characters in guest memory: 1 byte, or 2 bytes big-endian.
template <int W>
uint32_t LoadC(const u8* base, uint32_t a) {
  if constexpr (W == 1) return Load8(base, a);
  else return Load16(base, a);
}
template <int W>
void StoreC(u8* base, uint32_t a, uint32_t v) {
  if constexpr (W == 1) Store8(base, a, uint8_t(v));
  else Store16(base, a, uint16_t(v));
}
template <int W>
uint32_t Length(const u8* base, uint32_t s) {
  uint32_t n = 0;
  while (LoadC<W>(base, s + n * W)) ++n;
  return n;
}

void Native_strcpy_s(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, from = ctx.r5.u32;
  if (!to || !size) return Ret(ctx, Invalid(ctx, base, kEInval));
  if (!from) {
    Store8(base, to, 0);
    return Ret(ctx, Invalid(ctx, base, kEInval));
  }
  for (uint32_t i = 0; i < size; ++i) {
    const uint8_t c = Load8(base, from + i);
    Store8(base, to + i, c);
    if (!c) return Ret(ctx, 0);
  }
  Store8(base, to, 0);
  Ret(ctx, Invalid(ctx, base, kERange));
}
void Native_strcat_s(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, from = ctx.r5.u32;
  if (!to || !size) return Ret(ctx, Invalid(ctx, base, kEInval));
  if (!from) {
    Store8(base, to, 0);
    return Ret(ctx, Invalid(ctx, base, kEInval));
  }
  uint32_t i = 0;
  while (i < size && Load8(base, to + i)) ++i;
  if (i == size) {
    Store8(base, to, 0);
    return Ret(ctx, Invalid(ctx, base, kEInval));
  }
  for (uint32_t j = 0; i < size; ++i, ++j) {
    const uint8_t c = Load8(base, from + j);
    Store8(base, to + i, c);
    if (!c) return Ret(ctx, 0);
  }
  Store8(base, to, 0);
  Ret(ctx, Invalid(ctx, base, kERange));
}
void Native_memcpy_s(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, from = ctx.r5.u32, n = ctx.r6.u32;
  if (!n) return Ret(ctx, 0);
  if (!to) return Ret(ctx, Invalid(ctx, base, kEInval));
  if (from && size >= n) {
    std::memmove(base + to, base + from, n);
    return Ret(ctx, 0);
  }
  std::memset(base + to, 0, size);
  if (!from) return Ret(ctx, Invalid(ctx, base, kEInval));
  Ret(ctx, Invalid(ctx, base, kERange));
}
void Native_memmove_s(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, from = ctx.r5.u32, n = ctx.r6.u32;
  if (!n) return Ret(ctx, 0);
  if (!to || !from) return Ret(ctx, Invalid(ctx, base, kEInval));
  if (size < n) return Ret(ctx, Invalid(ctx, base, kERange));
  std::memmove(base + to, base + from, n);
  Ret(ctx, 0);
}
// A plain forward copy (bytes to a word boundary, words, bytes): overlapping copies repeat data.
void Native_memcpy_words(PPCContext& ctx, u8* base) {
  uint32_t to = ctx.r3.u32, from = ctx.r4.u32, n = ctx.r5.u32;
  if (to - from >= n) {
    std::memmove(base + to, base + from, n);
    return;
  }
  for (; n && (to & 3); --n) Store8(base, to++, Load8(base, from++));
  for (; n >= 4; n -= 4, to += 4, from += 4) Store32(base, to, Load32(base, from));
  for (; n; --n) Store8(base, to++, Load8(base, from++));
}

void ChangeCase(PPCContext& ctx, u8* base, uint8_t first) {
  const uint32_t s = ctx.r3.u32;
  if (!s) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, 0);
  }
  for (uint32_t p = s; const uint8_t c = Load8(base, p); ++p)
    if (uint8_t(c - first) < 26) Store8(base, p, c ^ 0x20);
}
void Native_strupr(PPCContext& ctx, u8* base) { ChangeCase(ctx, base, 'a'); }
void Native_strlwr(PPCContext& ctx, u8* base) { ChangeCase(ctx, base, 'A'); }

void Native_wcsicmp(PPCContext& ctx, u8* base) {
  uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  if (!a || !b) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, 0x7FFFFFFF);
  }
  const auto lower = [](uint32_t c) { return c - 'A' <= 25 ? c + 32 : c; };
  for (;; a += 2, b += 2) {
    const uint32_t x = lower(Load16(base, a)), y = lower(Load16(base, b));
    if (!x || x != y) return Ret(ctx, int32_t(x) - int32_t(y));
  }
}

struct ByteSet {
  uint8_t bits[32] = {};
  ByteSet(const u8* base, uint32_t s) {
    for (; const uint8_t c = Load8(base, s); ++s) bits[c >> 3] |= 1 << (c & 7);
  }
  bool Has(uint8_t c) const { return bits[c >> 3] >> (c & 7) & 1; }
};
void Native_strcspn(PPCContext& ctx, u8* base) {
  const ByteSet set(base, ctx.r4.u32);
  uint32_t n = 0;
  for (uint8_t c; (c = Load8(base, ctx.r3.u32 + n)) && !set.Has(c);) ++n;
  Ret(ctx, n);
}
void Native_strtok(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32, delimiters = ctx.r4.u32;
  const uint32_t ptd = GetPtd(ctx, base);
  const ByteSet set(base, delimiters);
  uint32_t p = s ? s : Load32(base, ptd + 0x18);
  while (const uint8_t c = Load8(base, p)) {
    if (!set.Has(c)) break;
    ++p;
  }
  const uint32_t token = p;
  for (; const uint8_t c = Load8(base, p); ++p) {
    if (set.Has(c)) {
      Store8(base, p++, 0);
      break;
    }
  }
  Store32(base, ptd + 0x18, p);
  Ret(ctx, token == p ? 0 : token);
}
void Native_wcstok(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32, delimiters = ctx.r4.u32;
  const uint32_t ptd = GetPtd(ctx, base);
  const auto is_delimiter = [&](uint32_t c) {
    for (uint32_t d = delimiters; const uint32_t v = Load16(base, d); d += 2)
      if (v == c) return true;
    return false;
  };
  uint32_t p = s ? s : Load32(base, ptd + 0x1C);
  while (Load16(base, p) && is_delimiter(Load16(base, p))) p += 2;
  const uint32_t token = p;
  for (; const uint32_t c = Load16(base, p); p += 2) {
    if (is_delimiter(c)) {
      Store16(base, p, 0);
      p += 2;
      break;
    }
  }
  Store32(base, ptd + 0x1C, p);
  Ret(ctx, token == p ? 0 : token);
}
void Native_strdup(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  if (!s) return Ret(ctx, 0);
  const uint32_t size = Length<1>(base, s) + 1;
  const uint32_t p = Malloc(ctx, base, size);
  if (p) std::memcpy(base + p, base + s, size);
  Ret(ctx, p);
}

// Single characters and strings between wide and multibyte, in the "C" locale: one byte each.
uint32_t WcToMbS(PPCContext& ctx, u8* base, uint32_t length_at, uint32_t to, uint32_t size, uint32_t c) {
  if (!to && size) {
    if (length_at) Store32(base, length_at, 0);
    return 0;
  }
  if (length_at) Store32(base, length_at, ~0u);
  if (size > 0x7FFFFFFF) return Invalid(ctx, base, kEInval);
  if (c > 0xFF) {
    if (to && size) std::memset(base + to, 0, size);
    SetErrno(ctx, base, kEIlSeq);
    return kEIlSeq;
  }
  if (to) {
    if (!size) return Invalid(ctx, base, kERange);
    Store8(base, to, uint8_t(c));
  }
  if (length_at) Store32(base, length_at, 1);
  return 0;
}
void Native_wctomb_s_l(PPCContext& ctx, u8* base) {
  Ret(ctx, WcToMbS(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u16));
}
void Native_wctomb_s(PPCContext& ctx, u8* base) { Native_wctomb_s_l(ctx, base); }
void Native_mbtowc_l(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, from = ctx.r4.u32;
  if (!from || !ctx.r5.u32) return Ret(ctx, 0);
  const uint8_t c = Load8(base, from);
  if (to) Store16(base, to, c);
  Ret(ctx, c != 0);
}
void Native_mbstowcs_l_helper(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, from = ctx.r4.u32, n = ctx.r5.u32;
  if (to) {
    if (!n) return Ret(ctx, 0);
    Store16(base, to, 0);
  }
  if (!from || n > 0x7FFFFFFF) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  if (!to) return Ret(ctx, Length<1>(base, from));
  uint32_t i = 0;
  for (; i < n; ++i) {
    const uint8_t c = Load8(base, from + i);
    Store16(base, to + i * 2, c);
    if (!c) break;
  }
  Ret(ctx, i);
}
void Native_mbstowcs(PPCContext& ctx, u8* base) { Native_mbstowcs_l_helper(ctx, base); }

bool CLocale(const u8* base) { return Load32(base, Load32(base, kLocale) + 0x14) == 0; }
// Returns the length, or -1; only for the "C" locale.
int32_t WcsToMbs(PPCContext& ctx, u8* base, uint32_t to, uint32_t from, uint32_t n) {
  if (to && !n) return 0;
  if (!from || n > 0x7FFFFFFF) {
    Invalid(ctx, base, kEInval);
    return -1;
  }
  if (!to) return int32_t(Length<2>(base, from));
  uint32_t i = 0;
  for (; i < n; ++i) {
    const uint32_t c = Load16(base, from + i * 2);
    if (c > 0xFF) {
      SetErrno(ctx, base, kEIlSeq);
      return -1;
    }
    Store8(base, to + i, uint8_t(c));
    if (!c) break;
  }
  return int32_t(i);
}
void Native_wcstombs_l(PPCContext& ctx, u8* base) {
  if (!CLocale(base)) return __imp__sub_8220FB58(ctx, base);
  Ret(ctx, WcsToMbs(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32));
}
void Native_wcstombs(PPCContext& ctx, u8* base) {
  ctx.r6.u64 = 0;
  Native_wcstombs_l(ctx, base);
}
void Native_wcstombs_s_l(PPCContext& ctx, u8* base) {
  if (!CLocale(base)) return __imp__sub_8220FE30(ctx, base);
  const uint32_t length_at = ctx.r3.u32, to = ctx.r4.u32, size = ctx.r5.u32, from = ctx.r6.u32, n = ctx.r7.u32;
  if (to ? size == 0 : size != 0) return Ret(ctx, Invalid(ctx, base, kEInval));
  if (to) Store8(base, to, 0);
  if (length_at) Store32(base, length_at, 0);
  const int32_t converted = WcsToMbs(ctx, base, to, from, n > size ? size : n);
  if (converted == -1) {
    if (to) Store8(base, to, 0);
    return Ret(ctx, Load32(base, ErrnoAddress(ctx, base)));
  }
  uint32_t count = uint32_t(converted) + 1, result = 0;
  if (to) {
    if (count > size) {
      if (n != ~0u) {
        Store8(base, to, 0);
        if (size <= count) return Ret(ctx, Invalid(ctx, base, kERange));
      }
      count = size;
      result = 0x50;  // STRUNCATE
    }
    Store8(base, to + count - 1, 0);
  }
  if (length_at) Store32(base, length_at, count);
  Ret(ctx, result);
}
void Native_wcstombs_s(PPCContext& ctx, u8* base) {
  ctx.r8.u64 = 0;
  Native_wcstombs_s_l(ctx, base);
}

// --- Integers to and from text ------------------------------------------------------------------

template <int W, typename T>
uint32_t IntToText(PPCContext& ctx, u8* base, T value, uint32_t to, uint32_t size, uint32_t radix, bool negative) {
  if (!to || !size) return Invalid(ctx, base, kEInval);
  StoreC<W>(base, to, 0);
  if (size <= (negative ? 2u : 1u)) return Invalid(ctx, base, kERange);
  if (radix - 2 > 34) return Invalid(ctx, base, kEInval);
  uint32_t n = 0;
  if (negative) {
    StoreC<W>(base, to, '-');
    n = 1;
    value = T(0) - value;
  }
  const uint32_t first = n;
  do {
    const uint32_t digit = uint32_t(value % radix);
    value /= radix;
    StoreC<W>(base, to + n++ * W, digit > 9 ? digit + 'a' - 10 : digit + '0');
  } while (value && n < size);
  if (n >= size) {
    StoreC<W>(base, to, 0);
    return Invalid(ctx, base, kERange);
  }
  StoreC<W>(base, to + n * W, 0);
  for (uint32_t a = first, b = n - 1; a < b; ++a, --b) {  // the digits came out last first
    const uint32_t x = LoadC<W>(base, to + a * W), y = LoadC<W>(base, to + b * W);
    StoreC<W>(base, to + a * W, y);
    StoreC<W>(base, to + b * W, x);
  }
  return 0;
}
void Native_xtow_s(PPCContext& ctx, u8* base) {
  Ret(ctx, IntToText<2>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.s32 != 0));
}
void Native_itow_s(PPCContext& ctx, u8* base) {
  const bool negative = ctx.r6.s32 == 10 && ctx.r3.s32 < 0;
  Ret(ctx, IntToText<2>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, negative));
}
void Native_ultow_s(PPCContext& ctx, u8* base) {
  Ret(ctx, IntToText<2>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, false));
}
void Native_x64tow_s(PPCContext& ctx, u8* base) {
  Ret(ctx, IntToText<2>(ctx, base, ctx.r3.u64, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.s32 != 0));
}
void Native_i64tow_s(PPCContext& ctx, u8* base) {
  const bool negative = ctx.r6.s32 == 10 && ctx.r3.s64 < 0;
  Ret(ctx, IntToText<2>(ctx, base, ctx.r3.u64, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, negative));
}
void Native_xtoa_s(PPCContext& ctx, u8* base) {
  Ret(ctx, IntToText<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.s32 != 0));
}
void Native_ultoa_s(PPCContext& ctx, u8* base) {
  Ret(ctx, IntToText<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, false));
}

// strtol and strtoul, narrow and wide.
template <int W>
uint32_t TextToInt(PPCContext& ctx, u8* base, uint32_t s, uint32_t end_at, int32_t radix, bool is_unsigned) {
  if (end_at) Store32(base, end_at, s);
  if (!s || (radix != 0 && (radix < 2 || radix > 36))) {
    Invalid(ctx, base, kEInval);
    return 0;
  }
  uint32_t p = s;
  const auto next = [&] {
    const uint32_t c = LoadC<W>(base, p);
    p += W;
    return c;
  };
  const auto is_space = [&](uint32_t c) {
    return W == 1 ? LocaleCtype(base, uint8_t(c), kSpace) != 0 : IsWideType(base, c, kSpace) != 0;
  };
  // Digit value, or 36 and up.
  const auto digit = [&](uint32_t c) -> uint32_t {
    if constexpr (W == 1) {
      if (LocaleCtype(base, uint8_t(c), kDigit)) return uint32_t(int8_t(c) - '0');
      if (!LocaleCtype(base, uint8_t(c), kAlpha)) return ~0u;
      const int32_t v = int8_t(c);
      return uint32_t((v >= 'a' && v <= 'z' ? v - 32 : v) - 'A' + 10);
    } else {
      if (const int32_t v = WideDigit(c); v != -1) return uint32_t(v);
      if (c - 'a' <= 25) return c - 'a' + 10;
      return c - 'A' <= 25 ? c - 'A' + 10 : ~0u;
    }
  };
  const auto is_zero = [&](uint32_t c) { return W == 1 ? c == '0' : WideDigit(c) == 0; };

  uint32_t c = next();
  while (is_space(c)) c = next();
  bool negative = false;
  if (c == '-' || c == '+') {
    negative = c == '-';
    c = next();
  }
  const bool hex_prefix = is_zero(c) && (LoadC<W>(base, p) == 'x' || LoadC<W>(base, p) == 'X');
  if (radix == 0) radix = !is_zero(c) ? 10 : hex_prefix ? 16 : 8;
  if (radix == 16 && hex_prefix) {
    p += W;
    c = next();
  }
  const uint32_t limit = ~0u / uint32_t(radix), last = ~0u % uint32_t(radix);
  uint32_t value = 0;
  bool any = false, overflow = false;
  for (uint32_t d; (d = digit(c)) < uint32_t(radix); c = next()) {
    any = true;
    if (value < limit || (value == limit && d <= last)) {
      value = value * uint32_t(radix) + d;
    } else {
      overflow = true;
      if (!end_at) break;  // no one asks where the number ends
    }
  }
  p -= W;
  if (!any) {
    if (end_at) p = s;
    value = 0;
  } else if (overflow || (!is_unsigned && value > (negative ? 0x80000000u : 0x7FFFFFFFu))) {
    SetErrno(ctx, base, kERange);
    value = is_unsigned ? ~0u : negative ? 0x80000000u : 0x7FFFFFFFu;
  }
  if (end_at) Store32(base, end_at, p);
  return negative ? 0 - value : value;
}
void Native_strtol_l(PPCContext& ctx, u8* base) {
  if (int32_t(Load32(base, Load32(base, kLocale) + 0xAC)) > 1) return __imp__sub_82214058(ctx, base);
  Ret(ctx, int32_t(TextToInt<1>(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.u32 & 1)));
}
void Native_wcstol_l(PPCContext& ctx, u8* base) {
  Ret(ctx, int32_t(TextToInt<2>(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.u32 & 1)));
}
void Native_strtol(PPCContext& ctx, u8* base) {
  Ret(ctx, int32_t(TextToInt<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.s32, false)));
}
void Native_strtoul(PPCContext& ctx, u8* base) {
  Ret(ctx, int32_t(TextToInt<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.s32, true)));
}
void Native_wcstol(PPCContext& ctx, u8* base) {
  Ret(ctx, int32_t(TextToInt<2>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.s32, false)));
}
void Native_atoi(PPCContext& ctx, u8* base) {
  Ret(ctx, int32_t(TextToInt<1>(ctx, base, ctx.r3.u32, 0, 10, false)));
}
void Native_wtoi(PPCContext& ctx, u8* base) {
  Ret(ctx, int32_t(TextToInt<2>(ctx, base, ctx.r3.u32, 0, 10, false)));
}

// --- Text to floating point ---------------------------------------------------------------------

// The runtime's working format: sign and exponent, then an 80-bit mantissa (16 of them guard
// bits), most significant word first.
struct Ld12 {
  uint16_t top = 0;
  unsigned __int128 mantissa = 0;  // 80 bits
};
constexpr unsigned __int128 kMask80 = (static_cast<unsigned __int128>(1) << 80) - 1;
constexpr unsigned __int128 kMask96 = (static_cast<unsigned __int128>(1) << 96) - 1;

uint16_t Word(const Ld12& v, int i) { return uint16_t(v.mantissa >> (80 - 16 * i)); }  // i = 1..5

// x *= y. The low partial products are left out, as in the original.
void Multiply(Ld12& x, const Ld12& y) {
  const uint32_t ex = x.top & 0x7FFF, ey = y.top & 0x7FFF;
  const uint16_t sign = (x.top ^ y.top) & 0x8000;
  uint32_t sum = ex + ey;
  const auto infinity = [&] {
    x.top = sign | 0x7FFF;
    x.mantissa = static_cast<unsigned __int128>(0x8000) << 64;
  };
  if (ex >= 0x7FFF || ey >= 0x7FFF || sum > 0xBFFD) return infinity();
  if (sum <= 0x3FBF) {
    x = {};
    return;
  }
  if (ex == 0) {
    ++sum;
    if (x.mantissa == 0) {
      x.top = 0;
      return;
    }
  }
  if (ey == 0) {
    ++sum;
    if (y.mantissa == 0) {
      x = {};
      return;
    }
  }
  uint16_t t[7] = {};  // t[1..6]: the 96-bit product
  for (int i = 0; i < 5; ++i) {
    const int p = 4 - i;  // where the carry goes; the product is added at p + 1
    for (int j = 0; j < 5 - i; ++j) {
      const uint32_t product = uint32_t(Word(y, 1 + j)) * Word(x, 5 - i - j);
      const uint32_t old = uint32_t(t[p + 1]) << 16 | t[p + 2];
      const uint32_t now = old + product;
      t[p + 1] = uint16_t(now >> 16);
      t[p + 2] = uint16_t(now);
      if (now < old) ++t[p];
    }
  }
  unsigned __int128 m = 0;
  for (int i = 1; i <= 6; ++i) m = m << 16 | t[i];
  int32_t e = int16_t(uint16_t(sum - 0x3FFE));
  while (e > 0 && !(m >> 95)) {
    m = m << 1 & kMask96;
    --e;
  }
  if (e <= 0) {
    bool sticky = false;
    for (--e; e < 0; ++e) {
      sticky |= bool(m & 1);
      m >>= 1;
    }
    if (sticky) m |= 1;
  }
  unsigned __int128 top80 = m >> 16;
  if ((m & 0xFFFF) > 0x8000 || (m & 0x1FFFF) == 0x18000) {
    if (++top80 > kMask80) {
      top80 = static_cast<unsigned __int128>(0x8000) << 64;
      ++e;
    }
  }
  if (e >= 0x7FFF) return infinity();
  x.top = uint16_t(e) | sign;
  x.mantissa = top80;
}

Ld12 LoadLd12(const u8* base, uint32_t a) {
  Ld12 v;
  v.top = Load16(base, a);
  for (int i = 1; i <= 5; ++i) v.mantissa = v.mantissa << 16 | Load16(base, a + 2 * i);
  return v;
}

// x *= 10^power, from the runtime's tables of 1..7, 8..56, 64..448, ... (and the negative ones).
void MultiplyPowerOfTen(const u8* base, Ld12& x, int32_t power) {
  if (power == 0) return;
  uint32_t table = 0x825CA110 - 0x60;
  if (power < 0) {
    power = -power;
    table = 0x825CA270 - 0x60;
  }
  while (power) {
    table += 0x54;
    const int32_t digit = power & 7;
    power >>= 3;
    if (!digit) continue;
    Ld12 factor = LoadLd12(base, table + digit * 12);
    if (uint16_t(factor.mantissa) >= 0x8000) {
      // The table value is rounded; take one off the 32 bits above its last word.
      const uint32_t mid = uint32_t(factor.mantissa >> 16) - 1;
      factor.mantissa = (factor.mantissa & ~(static_cast<unsigned __int128>(0xFFFFFFFFu) << 16)) |
                        static_cast<unsigned __int128>(mid) << 16;
    }
    Multiply(x, factor);
  }
}

// Decimal digits to the working format.
Ld12 FromDigits(const uint8_t* digits, uint32_t count) {
  unsigned __int128 v = 0;
  for (uint32_t i = 0; i < count; ++i) v = (v * 10 + int8_t(digits[i])) & kMask96;
  uint32_t e = 0x404E;
  while (!(v >> 64)) {
    v = v << 16 & kMask96;
    e -= 16;
  }
  while (!(v >> 64 & 0x8000)) {
    v = v << 1 & kMask96;
    --e;
  }
  return {uint16_t(e), v & kMask80};
}

// Reads a number. Returns flags: 1 underflow, 2 overflow, 4 nothing to read. end receives the
// address after the number. (__strgtold12)
template <int W>
uint32_t ReadNumber(PPCContext& ctx, u8* base, Ld12& out, uint32_t& end, uint32_t s, bool exact,
                    int32_t scale, int32_t decimals, bool exponent_needs_letter, uint32_t locale) {
  if (!locale) {
    Invalid(ctx, base, kEInval);
    return 0;
  }
  uint8_t digits[26] = {};
  uint32_t count = 0;
  int32_t adjust = 0, exponent = 0, exponent_sign = 1;
  uint16_t sign = 0;
  bool any = false, point = false, has_exponent = false;
  uint32_t p = s, start = s;
  while (true) {
    const uint32_t c = LoadC<W>(base, p);
    if (c != ' ' && c != '\t' && c != '\n' && c != '\r') break;
    p += W;
  }
  const int32_t decimal_point = int8_t(Load8(base, Load32(base, Load32(base, kLconv))));
  const auto is_digit = [](int32_t c) { return c >= '0' && c <= '9'; };

  int state = 0;
  while (state != 10) {
    int32_t c = W == 1 ? int8_t(LoadC<W>(base, p)) : int32_t(LoadC<W>(base, p));
    p += W;
    const auto next = [&] {
      c = W == 1 ? int8_t(LoadC<W>(base, p)) : int32_t(LoadC<W>(base, p));
      p += W;
    };
    // What can follow the digits: a signed exponent without a letter, a letter, or the end.
    const auto after_digits = [&] {
      if (c == '+' || c == '-') {
        p -= W;
        state = 11;
      } else if (c == 'D' || c == 'E' || c == 'd' || c == 'e') {
        state = 6;
      } else {
        p -= W;
        state = 10;
      }
    };
    switch (state) {
      case 0:  // start
        if (c >= '1' && c <= '9') { state = 3; p -= W; }
        else if (c == decimal_point) state = 5;
        else if (c == '+') { state = 2; sign = 0; }
        else if (c == '-') { state = 2; sign = 0x8000; }
        else if (c == '0') state = 1;
        else { p -= W; state = 10; }
        break;
      case 1:  // leading zeros
        any = true;
        if (c >= '1' && c <= '9') { state = 3; p -= W; }
        else if (c == decimal_point) state = 4;
        else if (c == '0') state = 1;
        else after_digits();
        break;
      case 2:  // after the sign
        if (c >= '1' && c <= '9') { state = 3; p -= W; }
        else if (c == decimal_point) state = 5;
        else if (c == '0') state = 1;
        else { p = start; state = 10; }
        break;
      case 3:  // whole part
        any = true;
        for (; is_digit(c); next()) {
          if (count < 25) digits[count++] = uint8_t(c - '0');
          else ++adjust;
        }
        if (c == decimal_point) state = 4;
        else after_digits();
        break;
      case 4:  // fraction
        any = point = true;
        if (count == 0)
          for (; c == '0'; next()) --adjust;
        for (; is_digit(c); next()) {
          if (count < 25) {
            digits[count++] = uint8_t(c - '0');
            --adjust;
          }
        }
        after_digits();
        break;
      case 5:  // a point with no whole part
        point = true;
        if (is_digit(c)) { state = 4; p -= W; }
        else { p = start; state = 10; }
        break;
      case 6:  // after the exponent letter
        start = p - 2 * W;
        if (c >= '1' && c <= '9') { state = 9; p -= W; }
        else if (c == '+') state = 7;
        else if (c == '-') { state = 7; exponent_sign = -1; }
        else if (c == '0') state = 8;
        else { p = start; state = 10; }
        break;
      case 7:  // after the exponent sign
        if (c >= '1' && c <= '9') { state = 9; p -= W; }
        else if (c == '0') state = 8;
        else { p = start; state = 10; }
        break;
      case 8:  // exponent zeros
        has_exponent = true;
        while (c == '0') next();
        if (c >= '1' && c <= '9') { state = 9; p -= W; }
        else { p -= W; state = 10; }
        break;
      case 9: {  // exponent digits
        has_exponent = true;
        int32_t e = 0;
        for (; is_digit(c); next()) {
          e = e * 10 + c - '0';
          if (e > 0x1450) {
            e = 0x1451;
            break;
          }
        }
        exponent = e;
        while (is_digit(c)) next();
        p -= W;
        state = 10;
        break;
      }
      case 11:  // a sign right after the digits
        if (exponent_needs_letter) {
          start = p - W;
          if (c == '+') state = 7;
          else if (c == '-') { state = 7; exponent_sign = -1; }
          else { p = start; state = 10; }
        } else {
          p -= W;
          state = 10;
        }
        break;
    }
  }
  end = p;

  uint32_t result = 0;
  out = {};
  if (!any) {
    result = 4;
  } else {
    if (count > 24) {
      if (int8_t(digits[23]) >= 5) ++digits[23];
      count = 24;
      ++adjust;
    }
    if (count) {
      while (digits[count - 1] == 0) {
        --count;
        ++adjust;
      }
      Ld12 v = FromDigits(digits, count);
      int32_t e = adjust + (exponent_sign < 0 ? -exponent : exponent);
      if (!has_exponent) e += scale;
      if (!point) e -= decimals;
      if (e > 0x1450) {
        out.top = 0x7FFF;
        out.mantissa = static_cast<unsigned __int128>(0x8000) << 64;
        result = 2;
      } else if (e < -0x1450) {
        result = 1;
      } else {
        if (e && !exact) v.mantissa &= ~static_cast<unsigned __int128>(0xFFFF);
        MultiplyPowerOfTen(base, v, e);
        out = v;
      }
    }
  }
  out.top |= sign;
  return result;
}

// Packs the working format into a double or a float. Returns 1 overflow, 2 underflow. (_ld12cvt)
struct FloatFormat {
  int32_t max_exponent, min_exponent, precision, exponent_bits, size, bias;
};
constexpr FloatFormat kDouble = {1024, -1023, 53, 11, 64, 1023}, kFloat = {128, -127, 24, 8, 32, 127};

int PackNumber(const Ld12& v, const FloatFormat& f, uint64_t* out) {
  using U = unsigned __int128;
  const bool negative = v.top & 0x8000;
  U m = v.mantissa << 16;
  int32_t e = int32_t(v.top & 0x7FFF) - 0x3FFF;
  int status = 0;
  const auto bit = [](int i) { return static_cast<U>(1) << (95 - i); };
  // Rounds to precision bits, ties down; returns true if it carried out of the top.
  const auto round = [&] {
    const U below = bit(f.precision) - 1;
    bool carry = false;
    if ((m & bit(f.precision)) && (m & below)) {
      m += bit(f.precision - 1);
      carry = m > kMask96;
      m &= kMask96;
    }
    m &= ~below;
    return carry;
  };
  if (e == -0x3FFF) {
    status = m ? 2 : 0;
    m = 0;
    e = 0;
  } else {
    const U saved = m;
    const int32_t original = e;
    if (round()) ++e;
    if (e < f.min_exponent - f.precision) {
      m = 0;
      e = 0;
      status = 2;
    } else if (e <= f.min_exponent) {
      m = saved >> (f.min_exponent - original);
      round();
      m >>= f.exponent_bits + 1;
      e = 0;
      status = 2;
    } else if (e >= f.max_exponent) {
      m = bit(0) >> f.exponent_bits;
      e = f.max_exponent + f.bias;
      status = 1;
    } else {
      e += f.bias;
      m = (m & ~bit(0)) >> f.exponent_bits;
    }
  }
  const uint32_t high = uint32_t(m >> 64) | uint32_t(e) << (31 - f.exponent_bits) | (negative ? 0x80000000u : 0);
  *out = f.size == 64 ? uint64_t(high) << 32 | uint32_t(m >> 32) : high;
  return status;
}

void StoreLd12(u8* base, uint32_t a, const Ld12& v) {
  Store16(base, a, v.top);
  for (int i = 1; i <= 5; ++i) Store16(base, a + 2 * i, Word(v, i));
}

template <int W>
void StrGToLd12(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, end_at = ctx.r4.u32;
  Ld12 v;
  uint32_t end = 0;
  const uint32_t flags = ReadNumber<W>(ctx, base, v, end, ctx.r5.u32, ctx.r6.s32 != 0, ctx.r7.s32, ctx.r8.s32,
                                       ctx.r9.s32 != 0, ctx.r10.u32);
  if (end) {
    Store32(base, end_at, end);
    StoreLd12(base, out, v);
  }
  Ret(ctx, flags);
}
void Native_strgtold12_l(PPCContext& ctx, u8* base) { StrGToLd12<1>(ctx, base); }
void Native_wstrgtold12_l(PPCContext& ctx, u8* base) { StrGToLd12<2>(ctx, base); }

void Native_ld12tod(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r4.u32;
  uint64_t v;
  Ret(ctx, PackNumber(LoadLd12(base, ctx.r3.u32), kDouble, &v));
  Store64(base, to, v);
}
void Native_ld12tof(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r4.u32;
  uint64_t v;
  Ret(ctx, PackNumber(LoadLd12(base, ctx.r3.u32), kFloat, &v));
  Store32(base, to, uint32_t(v));
}
void Native_mtold12(PPCContext& ctx, u8* base) {
  const uint32_t digits = ctx.r3.u32, count = ctx.r4.u32, to = ctx.r5.u32;
  StoreLd12(base, to, FromDigits(base + digits, count));
}

// Text to a double, with the C library's flags: 0x200 no digits, 0x80 overflow, 0x100 underflow.
template <int W>
uint32_t TextToDouble(PPCContext& ctx, u8* base, uint32_t s, uint32_t locale, uint64_t* value, uint32_t* length) {
  Ld12 v;
  uint32_t end = 0;
  const uint32_t flags = ReadNumber<W>(ctx, base, v, end, s, false, 0, 0, false, locale);
  *length = (end - s) / (W == 1 ? 1 : 2);
  if (flags & 4) {
    *value = 0;
    return 0x200;
  }
  const int status = PackNumber(v, kDouble, value);
  uint32_t result = 0;
  if ((flags & 2) || status == 1) result = 0x80;
  if ((flags & 1) || status == 2) result |= 0x100;
  return result;
}
template <int W>
void FltIn(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, s = ctx.r4.u32;
  uint64_t value;
  uint32_t length;
  const uint32_t flags = TextToDouble<W>(ctx, base, s, ctx.r8.u32, &value, &length);
  Store32(base, out, flags);
  Store32(base, out + 4, length);
  Store64(base, out + 0x10, value);
  Ret(ctx, out);
}
void Native_fltin2(PPCContext& ctx, u8* base) { FltIn<1>(ctx, base); }
void Native_wfltin2(PPCContext& ctx, u8* base) { FltIn<2>(ctx, base); }

template <int W>
void AtoF(PPCContext& ctx, u8* base) {
  uint32_t s = ctx.r3.u32;
  ctx.fpscr.DisableFlushMode();
  if (!s) {
    Invalid(ctx, base, kEInval);
    return RetF(ctx, 0.0);
  }
  while (W == 1 ? LocaleCtype(base, Load8(base, s), kSpace) : IsWideType(base, Load16(base, s), kSpace)) s += W;
  uint64_t value;
  uint32_t length;
  TextToDouble<W>(ctx, base, s, kLocale, &value, &length);
  RetF(ctx, FromBits(value));
}
void Native_atof_l(PPCContext& ctx, u8* base) { AtoF<1>(ctx, base); }
void Native_atof(PPCContext& ctx, u8* base) { AtoF<1>(ctx, base); }
void Native_wtof_l(PPCContext& ctx, u8* base) { AtoF<2>(ctx, base); }
void Native_wtof(PPCContext& ctx, u8* base) { AtoF<2>(ctx, base); }

// For scanf: 3 underflow or 4 overflow as the original reports them, 0 otherwise.
uint32_t AtoFlt(PPCContext& ctx, u8* base, uint32_t to, uint32_t s, const FloatFormat& f) {
  Ld12 v;
  uint32_t end = 0;
  const uint32_t flags = ReadNumber<1>(ctx, base, v, end, s, false, 0, 0, false, kLocale);
  uint64_t value;
  const int status = PackNumber(v, f, &value);
  if (f.size == 64) Store64(base, to, value);
  else Store32(base, to, uint32_t(value));
  if (flags & 3) return flags & 1 ? 4 : 3;
  return status == 1 ? 3 : status == 2 ? 4 : 0;
}
void Native_atodbl_l(PPCContext& ctx, u8* base) { Ret(ctx, AtoFlt(ctx, base, ctx.r3.u32, ctx.r4.u32, kDouble)); }
void Native_atoflt_l(PPCContext& ctx, u8* base) { Ret(ctx, AtoFlt(ctx, base, ctx.r3.u32, ctx.r4.u32, kFloat)); }
void Native_fassign_l(PPCContext& ctx, u8* base) {
  const bool is_double = ctx.r3.s32 != 0;
  AtoFlt(ctx, base, ctx.r4.u32, ctx.r5.u32, is_double ? kDouble : kFloat);
}

// --- Floating point to text ---------------------------------------------------------------------

struct Decimal {
  int16_t exponent = 0;      // the value is 0.digits * 10^exponent
  char sign = ' ';           // ' ' or '-'
  uint8_t length = 0;
  char digits[28] = {};
  uint32_t written = 2;      // bytes of digits the original writes, with leftovers after the end
  int status = 1;            // 0 for infinities and NaNs, whose digits are "1#INF" and so on
};

// Up to 21 significant digits. With fixed, count is digits after the point. ($I10_OUTPUT)
Decimal ToDecimal(const u8* base, uint16_t top, uint64_t mantissa, int32_t count, bool fixed) {
  Decimal d;
  const bool negative = top & 0x8000;
  d.sign = negative ? '-' : ' ';
  const uint32_t e = top & 0x7FFF;
  const uint32_t high = uint32_t(mantissa >> 32), low = uint32_t(mantissa);
  const auto zero = [&] {
    d.exponent = 0;
    d.length = 1;
    std::memcpy(d.digits, "0", 2);
    return d;
  };
  if (e == 0 && mantissa == 0) return zero();
  if (e == 0x7FFF) {
    d.exponent = 1;
    d.status = 0;
    const bool infinite = high == 0x80000000 && low == 0;
    const char* name = !infinite && !(high & 0x40000000)                 ? "1#SNAN"
                       : negative && high == 0xC0000000 && low == 0 ? "1#IND"
                       : infinite                                        ? "1#INF"
                                                                         : "1#QNAN";
    std::strcpy(d.digits, name);
    d.length = uint8_t(std::strlen(name));
    d.written = d.length + 1u;
    return d;
  }
  // An estimate of the decimal exponent, then the value scaled to [0.1, 1).
  const uint32_t log = (((high >> 23) & 0x1FE) + (e >> 8)) * 0x4D + e * 0x4D10 - 0x134312F4u;
  int16_t exponent = int16_t(int32_t(log) >> 16);
  Ld12 v{uint16_t(e), static_cast<unsigned __int128>(mantissa) << 16};
  MultiplyPowerOfTen(base, v, -int32_t(exponent));
  if (v.top >= 0x3FFF) {
    ++exponent;
    Ld12 tenth{0x3FFB, 0};
    for (int i = 0; i < 10; ++i) tenth.mantissa = tenth.mantissa << 8 | 0xCC;
    Multiply(v, tenth);
  }
  d.exponent = exponent;
  if (fixed) {
    count += exponent;
    if (count <= 0) return zero();
  }
  if (count > 21) count = 21;
  const int32_t shift = int32_t(v.top) - 0x3FFE;
  unsigned __int128 m = v.mantissa << 8;  // the whole part is above bit 88
  if (shift < 0) m >>= uint32_t(-shift) & 0xFF;
  char text[26];
  const int32_t n = count + 1 > 0 ? count + 1 : 0;
  for (int32_t i = 0; i < n; ++i) {
    m = m * 10 & kMask96;
    text[i] = char('0' + uint32_t(m >> 88));
    m &= (static_cast<unsigned __int128>(1) << 88) - 1;
  }
  // The last digit only rounds the others.
  int32_t last = n - 2;
  if (n > 0 && text[n - 1] >= '5') {
    while (last >= 0 && text[last] == '9') text[last--] = '0';
    if (last < 0) {
      ++last;
      ++d.exponent;
    }
    ++text[last];
  } else {
    while (last >= 0 && text[last] == '0') --last;
  }
  std::memcpy(d.digits, text, n);
  d.written = uint32_t(std::max(n, last + 2));
  if (last < 0) {
    d.written = uint32_t(std::max(n, 2));
    return zero();
  }
  d.length = uint8_t(last + 1);
  d.digits[last + 1] = 0;
  return d;
}

// Double to the 80-bit format $I10_OUTPUT takes. (__dtold)
void ToLongDouble(uint64_t bits, uint16_t* top, uint64_t* mantissa) {
  const uint16_t sign = uint16_t(bits >> 48) & 0x8000;
  const uint32_t e = uint32_t(bits >> 52) & 0x7FF;
  const uint64_t fraction = bits & 0x000FFFFFFFFFFFFFull;
  if (e == 0 && !fraction) {
    *top = sign;
    *mantissa = 0;
    return;
  }
  uint32_t exponent = e == 0x7FF ? 0x7FFF : e == 0 ? 0x3C01 : e + 0x3C00;
  uint64_t m = fraction << 11 | (e ? 1ull << 63 : 0);
  while (!(m >> 63)) {
    m <<= 1;
    --exponent;
  }
  *top = uint16_t(exponent) | sign;
  *mantissa = m;
}

// What the formatters share: sign, position of the decimal point, 17 digits. (_fltout2)
Decimal FltOut(const u8* base, uint64_t bits) {
  uint16_t top;
  uint64_t mantissa;
  ToLongDouble(bits, &top, &mantissa);
  return ToDecimal(base, top, mantissa, 17, false);
}

// Rounds the digits to count places into guest memory; a carry moves the point. (_fptostr)
uint32_t DigitsToText(PPCContext& ctx, u8* base, uint32_t to, uint32_t size, int32_t count, const char* digits,
                      int32_t* point) {
  if (!to || !size) return Invalid(ctx, base, kEInval);
  Store8(base, to, 0);
  const int32_t wanted = count > 0 ? count : 0;
  if (size <= uint32_t(wanted) + 1) return Invalid(ctx, base, kERange);
  Store8(base, to, '0');
  uint32_t at = to + 1;
  for (int32_t i = 0; i < wanted; ++i) Store8(base, at++, *digits ? *digits++ : '0');
  Store8(base, at, 0);
  if (count >= 0 && *digits >= '5') {
    while (Load8(base, --at) == '9') Store8(base, at, '0');
    Store8(base, at, Load8(base, at) + 1);
  }
  if (Load8(base, to) == '1') ++*point;
  else std::memmove(base + to, base + to + 1, Length<1>(base, to + 1) + 1);
  return 0;
}

uint8_t DecimalPoint(const u8* base) { return Load8(base, Load32(base, Load32(base, kLconv))); }
void ShiftText(u8* base, uint32_t s, int32_t by) {
  std::memmove(base + s + by, base + s, Length<1>(base, s) + 1);
}
uint32_t Remaining(uint32_t size, uint32_t used) { return size == ~0u ? ~0u : size - used; }

// d.ddde+ddd, from digits already in place after the sign. (_cftoe2_l)
uint32_t FinishE(PPCContext& ctx, u8* base, uint32_t to, uint32_t size, int32_t places, bool upper, Decimal& d,
                 bool from_g) {
  if (!to || !size) return Invalid(ctx, base, kEInval);
  if (size <= uint32_t(places > 0 ? places : 0) + 9) return Invalid(ctx, base, kERange);
  const bool negative = d.sign == '-';
  if (from_g && places > 0) ShiftText(base, to + negative, 1);
  uint32_t p = to;
  if (negative) Store8(base, p++, '-');
  if (places > 0) {
    Store8(base, p, Load8(base, p + 1));
    ++p;
    Store8(base, p, DecimalPoint(base));
  }
  p += places + (from_g ? 0 : 1);
  std::memcpy(base + p, "e+000", 6);
  if (upper) Store8(base, p, 'E');
  if (d.digits[0] != '0') {
    int32_t e = d.exponent - 1;
    if (e < 0) {
      e = -e;
      Store8(base, p + 1, '-');
    }
    if (e >= 100) {
      Store8(base, p + 2, uint8_t(Load8(base, p + 2) + e / 100));
      e %= 100;
    }
    if (e >= 10) {
      Store8(base, p + 3, uint8_t(Load8(base, p + 3) + e / 10));
      e %= 10;
    }
    Store8(base, p + 4, uint8_t(Load8(base, p + 4) + e));
  }
  if ((Load32(base, 0x8263FDAC) & 1) && Load8(base, p + 2) == '0')  // two-digit exponents
    std::memmove(base + p + 2, base + p + 3, 3);
  return 0;
}

// Digits for a formatter, with the point kept as a full int.
struct Digits : Decimal {
  int32_t point;
  explicit Digits(const Decimal& d) : Decimal(d), point(d.exponent) {}
};

uint32_t FormatE(PPCContext& ctx, u8* base, uint64_t v, uint32_t to, uint32_t size, int32_t places, bool upper) {
  Digits d(FltOut(base, v));
  if (!to || !size) return Invalid(ctx, base, kEInval);
  const uint32_t negative = d.sign == '-', more = places > 0;
  if (const uint32_t e = DigitsToText(ctx, base, to + negative + more, Remaining(size, negative + more), places + 1,
                                      d.digits, &d.point)) {
    Store8(base, to, 0);
    return e;
  }
  d.exponent = int16_t(d.point);
  return FinishE(ctx, base, to, size, places, upper, d, false);
}

// ddd.ddd, from digits already in place after the sign. (_cftof2_l)
uint32_t FinishF(PPCContext& ctx, u8* base, uint32_t to, uint32_t size, int32_t places, const Digits& d,
                 bool from_g) {
  if (!to || !size) return Invalid(ctx, base, kEInval);
  const bool negative = d.sign == '-';
  if (from_g && d.point - 1 == places) {
    const uint32_t at = to + negative + d.point - 1;
    Store8(base, at, '0');
    Store8(base, at + 1, 0);
  }
  uint32_t p = to;
  if (negative) Store8(base, p++, '-');
  if (d.point <= 0) {
    ShiftText(base, p, 1);
    Store8(base, p++, '0');
  } else {
    p += d.point;
  }
  if (places > 0) {
    ShiftText(base, p, 1);
    Store8(base, p++, DecimalPoint(base));
    if (d.point < 0) {
      int32_t zeros = -d.point;
      if (!from_g && places < zeros) zeros = places;
      if (zeros) ShiftText(base, p, zeros);
      std::memset(base + p, '0', zeros);
    }
  }
  return 0;
}

uint32_t FormatF(PPCContext& ctx, u8* base, uint64_t v, uint32_t to, uint32_t size, int32_t places) {
  Digits d(FltOut(base, v));
  if (!to || !size) return Invalid(ctx, base, kEInval);
  const uint32_t negative = d.sign == '-';
  if (const uint32_t e = DigitsToText(ctx, base, to + negative, Remaining(size, negative), d.point + places,
                                      d.digits, &d.point)) {
    Store8(base, to, 0);
    return e;
  }
  return FinishF(ctx, base, to, size, places, d, false);
}

uint32_t FormatG(PPCContext& ctx, u8* base, uint64_t v, uint32_t to, uint32_t size, int32_t places, bool upper) {
  Digits d(FltOut(base, v));
  if (!to || !size) return Invalid(ctx, base, kEInval);
  const uint32_t negative = d.sign == '-';
  const int32_t before = d.point - 1;
  if (const uint32_t e = DigitsToText(ctx, base, to + negative, Remaining(size, negative), places, d.digits,
                                      &d.point)) {
    Store8(base, to, 0);
    return e;
  }
  const int32_t magnitude = d.point - 1;
  if (magnitude < -4 || magnitude >= places) {
    d.exponent = int16_t(d.point);
    return FinishE(ctx, base, to, size, places, upper, d, true);
  }
  if (before < magnitude) Store8(base, to + negative + Length<1>(base, to + negative) - 1, 0);
  return FinishF(ctx, base, to, size, places, d, true);
}

// 0xh.hhhp+ddd. (_cftoa_l) The original takes the double apart with a bit-field in little-endian
// order, so on the big-endian Xbox %a prints wrong numbers: the sign is the lowest bit, the exponent
// the 11 bits above it, and the fraction the rest. Kept as it is.
uint32_t FormatA(PPCContext& ctx, u8* base, uint64_t v, uint32_t to, uint32_t size, int32_t places, bool upper) {
  if (places < 0) places = 0;
  if (!to || !size) return Invalid(ctx, base, kEInval);
  Store8(base, to, 0);
  if (size <= uint32_t(places) + 11) return Invalid(ctx, base, kERange);
  const uint8_t x = upper ? 'X' : 'x', power = upper ? 'P' : 'p';
  uint32_t p = to;
  const uint64_t value = v;
  v = value << 63 | (value >> 1 & 0x7FF) << 52 | value >> 12;
  if (((v >> 52) & 0x7FF) == 0x7FF) {
    if (const uint32_t e = FormatE(ctx, base, value, to + 2, Remaining(size, 2), places, false)) {
      Store8(base, to, 0);
      return e;
    }
    if (Load8(base, to + 2) == '-') Store8(base, p++, '-');
    Store8(base, p, '0');
    Store8(base, p + 1, x);
    for (uint32_t q = p + 2 + Length<1>(base, p + 2); q > p + 2;) {
      if (Load8(base, --q) == 'e') {
        Store8(base, q, power);
        Store8(base, q + 3, 0);
        break;
      }
    }
    return 0;
  }
  if (v >> 63) Store8(base, p++, '-');
  Store8(base, p++, '0');
  Store8(base, p++, x);
  const uint32_t letters = upper ? 'A' - '0' - 10 : 'a' - '0' - 10;
  const uint64_t mask52 = 0x000FFFFFFFFFFFFFull;
  int32_t bias = 0x3FF;
  if (((v >> 52) & 0x7FF) == 0) {
    Store8(base, p++, '0');
    bias = v & mask52 ? 0x3FE : 0;
  } else {
    Store8(base, p++, '1');
  }
  const uint32_t point = p++;
  Store8(base, point, places ? DecimalPoint(base) : 0);
  if (v & mask52) {
    uint64_t mask = 0xFull << 48;
    int32_t shift = 48;
    for (; places > 0 && shift >= 0; --places, shift -= 4, mask >>= 4) {
      const uint32_t digit = uint32_t((v & mask52 & mask) >> shift) + '0';
      Store8(base, p++, uint8_t(digit > '9' ? digit + letters : digit));
    }
    if (shift >= 0 && ((v & mask52 & mask) >> shift) > 8) {  // round up
      uint32_t q = p - 1;
      for (uint8_t c; (c = Load8(base, q)) == 'f' || c == 'F'; --q) Store8(base, q, '0');
      if (q == point) Store8(base, q - 1, Load8(base, q - 1) + 1);
      else Store8(base, q, uint8_t(Load8(base, q) == '9' ? letters + 0x3A : Load8(base, q) + 1));
    }
  }
  for (; places > 0; --places) Store8(base, p++, '0');
  if (Load8(base, point) == 0) p = point;
  Store8(base, p++, power);
  int64_t e = int64_t((v >> 52) & 0x7FF) - bias;
  Store8(base, p++, e < 0 ? '-' : '+');
  if (e < 0) e = -e;
  const uint32_t first = p;
  Store8(base, p, '0');
  for (int32_t unit : {1000, 100, 10}) {
    if (p != first || e >= unit) {
      Store8(base, p++, uint8_t('0' + e / unit));
      e %= unit;
    }
  }
  Store8(base, p++, uint8_t('0' + e));
  Store8(base, p, 0);
  return 0;
}

// Formats a double by its printf letter. (_cfltcvt_l)
uint32_t FormatFloat(PPCContext& ctx, u8* base, uint64_t v, uint32_t to, uint32_t size, int32_t letter,
                     int32_t places, bool upper) {
  switch (letter) {
    case 'e': case 'E': return FormatE(ctx, base, v, to, size, places, upper);
    case 'f': return FormatF(ctx, base, v, to, size, places);
    case 'a': case 'A': return FormatA(ctx, base, v, to, size, places, upper);
    default: return FormatG(ctx, base, v, to, size, places, upper);
  }
}

// Adds a decimal point if there is none, before the exponent. (_forcdecpt_l)
void ForceDecimalPoint(const u8*, u8* base, uint32_t s) {
  const auto lower = [](uint8_t c) { return uint8_t(c - 'A') < 26 ? uint8_t(c + 32) : c; };
  if (lower(Load8(base, s)) != 'e') {
    do ++s;
    while (CtypeRaw(base, Load8(base, s), kDigit));
  }
  if (lower(Load8(base, s)) == 'x') s += 2;
  uint8_t held = Load8(base, s);
  Store8(base, s, DecimalPoint(base));
  do {
    const uint8_t c = Load8(base, ++s);
    Store8(base, s, held);
    const bool last = held == 0;
    held = c;
    if (last) break;
  } while (true);
}
// Drops zeros at the end of the fraction, and the point if nothing is left. (_cropzeros_l)
void CropZeros(u8* base, uint32_t s) {
  const uint8_t point = DecimalPoint(base);
  while (Load8(base, s) && Load8(base, s) != point) ++s;
  if (!Load8(base, s++)) return;
  while (Load8(base, s) && Load8(base, s) != 'e' && Load8(base, s) != 'E') ++s;
  uint32_t tail = s--;
  while (Load8(base, s) == '0') --s;
  if (Load8(base, s) == point) --s;
  uint8_t c;
  do {
    c = Load8(base, tail++);
    Store8(base, ++s, c);
  } while (c);
}

void Native_dtold(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32;
  uint16_t top;
  uint64_t mantissa;
  ToLongDouble(Load64(base, ctx.r4.u32), &top, &mantissa);
  Store16(base, to, top);
  Store32(base, to + 2, uint32_t(mantissa >> 32));
  Store32(base, to + 6, uint32_t(mantissa));
}
void Native_fltout2(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r4.u32, text = ctx.r5.u32, size = ctx.r6.u32;
  const Decimal d = FltOut(base, ctx.r3.u64);
  Store32(base, out, uint32_t(d.sign));
  Store32(base, out + 4, uint32_t(int32_t(d.exponent)));
  Store32(base, out + 8, d.status);
  if (d.length + 1u <= size) std::memcpy(base + text, d.digits, d.length + 1);
  else G(sub_82212F00, ctx, base);
  Store32(base, out + 0xC, text);
  Ret(ctx, out);
}
void Native_I10_OUTPUT(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r7.u32;
  const uint64_t a = ctx.r3.u64, b = ctx.r4.u64;
  const Decimal d = ToDecimal(base, uint16_t(a >> 48), a << 16 | b >> 48, ctx.r5.s32, ctx.r6.u32 & 1);
  Store16(base, out, uint16_t(d.exponent));
  Store8(base, out + 2, uint8_t(d.sign));
  Store8(base, out + 3, d.length);
  std::memcpy(base + out + 4, d.digits, d.written);
  Ret(ctx, d.status);
}
void Native_fptostr(PPCContext& ctx, u8* base) {
  const uint32_t flt = ctx.r6.u32;
  int32_t point = int32_t(Load32(base, flt + 4));
  const int32_t before = point;
  const uint32_t r = DigitsToText(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.s32,
                                  reinterpret_cast<const char*>(base + Load32(base, flt + 0xC)), &point);
  if (point != before) Store32(base, flt + 4, uint32_t(point));
  Ret(ctx, r);
}
Digits LoadDigits(const u8* base, uint32_t flt) {
  Decimal d;
  d.sign = Load32(base, flt) == '-' ? '-' : ' ';
  d.exponent = int16_t(Load32(base, flt + 4));
  d.digits[0] = char(Load8(base, Load32(base, flt + 0xC)));
  Digits r(d);
  r.point = int32_t(Load32(base, flt + 4));
  return r;
}
void Native_cftoe2_l(PPCContext& ctx, u8* base) {
  Digits d = LoadDigits(base, ctx.r7.u32);
  Ret(ctx, FinishE(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.s32, ctx.r6.s32 != 0, d, ctx.r8.u8 != 0));
}
void Native_cftof2_l(PPCContext& ctx, u8* base) {
  const Digits d = LoadDigits(base, ctx.r6.u32);
  Ret(ctx, FinishF(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.s32, d, ctx.r7.u8 != 0));
}
void Native_cftoe_l(PPCContext& ctx, u8* base) {
  Ret(ctx, FormatE(ctx, base, Load64(base, ctx.r3.u32), ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.s32 != 0));
}
void Native_cftoa_l(PPCContext& ctx, u8* base) {
  Ret(ctx, FormatA(ctx, base, Load64(base, ctx.r3.u32), ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.s32 != 0));
}
void Native_cftof_l(PPCContext& ctx, u8* base) {
  Ret(ctx, FormatF(ctx, base, Load64(base, ctx.r3.u32), ctx.r4.u32, ctx.r5.u32, ctx.r6.s32));
}
void Native_cftog_l(PPCContext& ctx, u8* base) {
  Ret(ctx, FormatG(ctx, base, Load64(base, ctx.r3.u32), ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.s32 != 0));
}
void Native_cfltcvt_l(PPCContext& ctx, u8* base) {
  Ret(ctx, FormatFloat(ctx, base, Load64(base, ctx.r3.u32), ctx.r4.u32, ctx.r5.u32, ctx.r6.s32, ctx.r7.s32,
                       ctx.r8.s32 != 0));
}
void Native_cfltcvt(PPCContext& ctx, u8* base) { Native_cfltcvt_l(ctx, base); }
void Native_forcdecpt_l(PPCContext& ctx, u8* base) { ForceDecimalPoint(base, base, ctx.r3.u32); }
void Native_cropzeros_l(PPCContext& ctx, u8* base) { CropZeros(base, ctx.r3.u32); }
void Native_forcdecpt(PPCContext& ctx, u8* base) { ForceDecimalPoint(base, base, ctx.r3.u32); }
void Native_cropzeros(PPCContext& ctx, u8* base) { CropZeros(base, ctx.r3.u32); }
void Native_fassign(PPCContext& ctx, u8* base) { Native_fassign_l(ctx, base); }
void Native_positive(PPCContext& ctx, u8* base) { Ret(ctx, !(LoadF64(base, ctx.r3.u32) < 0.0)); }

// --- printf -------------------------------------------------------------------------------------

// FILE: +0 next byte, +4 bytes left, +8 buffer, +0xC flags (0x40: a string), +0x10 file number.
constexpr uint32_t kIsString = 0x40;

// Writes one character and counts it; the count becomes -1 on an error.
void PutChar(PPCContext& ctx, u8* base, uint32_t file, uint32_t c, int32_t& count) {
  if (!((Load32(base, file + 0xC) & kIsString) && !Load32(base, file + 8))) {
    const int32_t left = int32_t(Load32(base, file + 4)) - 1;
    Store32(base, file + 4, uint32_t(left));
    int32_t r;
    if (left >= 0) {
      const uint32_t at = Load32(base, file);
      Store8(base, at, uint8_t(c));
      Store32(base, file, at + 1);
      r = uint8_t(c);
    } else {
      r = int32_t(G(sub_82212160, ctx, base, uint64_t(int64_t(int8_t(c))), file));
    }
    if (r == -1) {
      count = -1;
      return;
    }
  }
  ++count;
}
uint32_t FPutWcNoLock(PPCContext& ctx, u8* base, uint32_t c, uint32_t file) {
  if (Load32(base, file + 0xC) & kIsString) {
    const int32_t left = int32_t(Load32(base, file + 4)) - 2;
    if (left >= 0) {
      Store32(base, file + 4, uint32_t(left));
      const uint32_t at = Load32(base, file);
      Store16(base, at, uint16_t(c));
      Store32(base, file, at + 2);
      return c;
    }
  }
  return G(__imp__sub_8221F6E0, ctx, base, c, file);
}
void PutWChar(PPCContext& ctx, u8* base, uint32_t file, uint32_t c, int32_t& count) {
  if (!((Load32(base, file + 0xC) & kIsString) && !Load32(base, file + 8))) {
    if ((FPutWcNoLock(ctx, base, c, file) & 0xFFFF) == 0xFFFF) {
      count = -1;
      return;
    }
  }
  ++count;
}

// The two printf cores: output is W bytes a character.
template <int W>
struct Printer {
  PPCContext& ctx;
  u8* base;
  uint32_t file;
  int32_t count = 0;

  void Put(uint32_t c) {
    if constexpr (W == 1) PutChar(ctx, base, file, c, count);
    else PutWChar(ctx, base, file, c, count);
  }
  void Pad(uint32_t c, int32_t n) {
    while (n-- > 0) {
      Put(c);
      if (count == -1) return;
    }
  }
  bool BadCharacter() { return Load32(base, ErrnoAddress(ctx, base)) == kEIlSeq; }
  // Writes n characters read with at(i).
  template <typename F>
  void Text(int32_t n, F at) {
    if ((Load32(base, file + 0xC) & kIsString) && !Load32(base, file + 8)) {
      count += n;
      return;
    }
    for (int32_t i = 0; i < n; ++i) {
      Put(at(i));
      if (count == -1) {
        if (!BadCharacter()) return;
        Put('?');
      }
    }
  }
};

enum : uint32_t {
  kPlus = 1, kBlank = 2, kLeft = 4, kZero = 8, kLong = 0x10, kShort = 0x20, kSigned = 0x40, kAlternate = 0x80,
  kNegative = 0x100, kOctalPrefix = 0x200, kWide = 0x800, kLongLong = 0x1000, kInt64 = 0x8000,
};

// Narrow output needs the file not to be in a Unicode text mode.
bool NarrowFileOk(PPCContext& ctx, u8* base, uint32_t file) {
  if (Load32(base, file + 0xC) & kIsString) return true;
  const int32_t fd = int32_t(Load32(base, file + 0x10));
  uint32_t info = 0x825C9D88;
  if (fd != -1 && fd != -2) info = Load32(base, 0x82654AE0 + (fd >> 5) * 4) + (fd & 31) * 64;
  return Load8(base, info + 0x28) == 0;
}

// secure: the _s functions also reject malformed formats.
template <int W>
int32_t Output(PPCContext& ctx, u8* base, uint32_t file, uint32_t format, uint32_t args, bool secure) {
  const auto invalid = [&] {
    Invalid(ctx, base, kEInval);
    return -1;
  };
  if (!file) return invalid();
  if (W == 1 && !NarrowFileOk(ctx, base, file)) return invalid();
  if (!format) return invalid();
  if (file == kIob + 0x20 || file == kIob + 0x40) {  // stdout and stderr go to the debugger
    Frame frame(ctx, base, 0x900);
    const uint32_t buffer = frame.At(0x80);
    // A string stream like vsnprintf's.
    const uint32_t stream = frame.At(0x60);
    Store32(base, stream, buffer);
    Store32(base, stream + 4, 0x200 * W);
    Store32(base, stream + 8, buffer);
    Store32(base, stream + 0xC, 0x42);
    int32_t n = Output<W>(ctx, base, stream, format, args, false);
    for (int i = 0; i < W; ++i) {
      int32_t ignored = 0;
      PutChar(ctx, base, stream, 0, ignored);
    }
    if (n == -1) {
      n = 0x1FF;
      StoreC<W>(base, buffer + 0x1FF * W, 0);
    }
    G(W == 1 ? sub_822239F0 : sub_82223CF8, ctx, base, buffer);
    return n;
  }

  Frame frame(ctx, base, 0x300);
  const uint32_t buffer = frame.At(0x80);  // 0x200 bytes
  Printer<W> out{ctx, base, file};
  uint32_t flags = 0, width = 0, prefix_length = 0, text = buffer, heap = 0;
  int32_t precision = 0, length = 0;
  bool wide_text = false, no_output = false, upper = false;
  uint32_t prefix[2] = {}, letters = 0;
  const auto next_arg = [&] {  // arguments take 8 bytes each
    const uint32_t at = (args + 7) & ~7u;
    args = at + 8;
    return at;
  };
  const auto next_arg32 = [&] { return Load32(base, next_arg() + 4); };

  constexpr uint32_t kStates = 0x8201C920, kStatesSecure = 0x8201CD60;
  uint32_t state = 0;
  for (uint32_t raw = LoadC<W>(base, format); raw; raw = LoadC<W>(base, format)) {
    format += W;
    if (out.count < 0) break;
    const int32_t c = W == 1 ? int32_t(int8_t(raw)) : int32_t(raw);
    const uint32_t table = secure ? kStatesSecure : kStates;
    const uint32_t kind = c >= ' ' && c <= 'x' ? Load8(base, table + c - ' ') & 0xF : 0;
    state = secure ? Load8(base, table + kind * 9 + state) >> 4
                   : uint32_t(int32_t(int8_t(Load8(base, table + kind * 8 + state))) >> 4);
    if (secure && state == 8) return invalid();
    const auto normal = [&]() -> bool {
      if constexpr (W == 1) {
        wide_text = false;
        if (LocaleCtype(base, uint8_t(raw), 0x8000)) {
          out.Put(raw);
          raw = Load8(base, format++);
          if (!raw) return false;
        }
      } else {
        wide_text = true;
      }
      out.Put(raw);
      return true;
    };
    switch (state) {
      case 0:
        if (!normal()) return invalid();
        break;
      case 1:  // after '%'
        upper = no_output = wide_text = false;
        width = prefix_length = flags = 0;
        precision = -1;
        break;
      case 2:
        switch (c) {
          case ' ': flags |= kBlank; break;
          case '#': flags |= kAlternate; break;
          case '+': flags |= kPlus; break;
          case '-': flags |= kLeft; break;
          case '0': flags |= kZero; break;
        }
        break;
      case 3:
        if (c == '*') {
          width = next_arg32();
          if (int32_t(width) < 0) {
            flags |= kLeft;
            width = 0 - width;
          }
        } else {
          width = width * 10 + uint32_t(c) - '0';
        }
        break;
      case 4: precision = 0; break;
      case 5:
        if (c == '*') {
          precision = int32_t(next_arg32());
          if (precision < 0) precision = -1;
        } else {
          precision = int32_t(uint32_t(precision) * 10 + uint32_t(c) - '0');
        }
        break;
      case 6:
        switch (c) {
          case 'h': flags |= kShort; break;
          case 'w': flags |= kWide; break;
          case 'l':
            if (LoadC<W>(base, format) == 'l') {
              format += W;
              flags |= kLongLong;
            } else {
              flags |= kLong;
            }
            break;
          case 'I': {
            const uint32_t a = LoadC<W>(base, format), b = a ? LoadC<W>(base, format + W) : 0;
            if (a == '6' && b == '4') {
              format += 2 * W;
              flags |= kInt64;
            } else if (a == '3' && b == '2') {
              format += 2 * W;
              flags &= ~uint32_t(kInt64);
            } else if (a != 'd' && a != 'i' && a != 'o' && a != 'u' && a != 'x' && a != 'X') {
              state = 0;
              if (!normal()) return invalid();
            }
            break;
          }
        }
        break;
      case 7: {
        int32_t radix = 0;
        switch (c) {
          case 'C':
            if (!(flags & (kLong | kShort | kWide))) flags |= W == 1 ? kWide : kShort;
            [[fallthrough]];
          case 'c': {
            const uint32_t at = next_arg();
            if constexpr (W == 1) {
              if (flags & (kLong | kWide)) {
                Store32(base, frame.At(0x60), uint32_t(length));
                if (WcToMbS(ctx, base, frame.At(0x60), buffer, 0x200, Load16(base, at + 6))) no_output = true;
                length = int32_t(Load32(base, frame.At(0x60)));
              } else {
                Store8(base, buffer, Load8(base, at + 7));
                length = 1;
              }
            } else {
              wide_text = true;
              length = 1;
              if (flags & kShort) {
                const uint8_t v = Load8(base, at + 7);
                Store16(base, buffer, v);
              } else {
                Store16(base, buffer, Load16(base, at + 6));
              }
            }
            text = buffer;
            break;
          }
          case 'Z': {  // a counted string
            const uint32_t s = next_arg32();
            if (!s || !Load32(base, s + 4)) {
              text = Load32(base, 0x8201C914);  // "(null)"
              length = int32_t(Length<1>(base, text));
            } else {
              text = Load32(base, s + 4);
              length = int16_t(Load16(base, s));
              wide_text = flags & kWide;
              if (wide_text) length /= 2;
            }
            break;
          }
          case 'S':
            if (!(flags & (kLong | kShort | kWide))) flags |= W == 1 ? kWide : kShort;
            [[fallthrough]];
          case 's': {
            const int32_t limit = precision == -1 ? INT_MAX : precision;
            text = next_arg32();
            const bool wide = W == 1 ? (flags & (kLong | kWide)) != 0 : !(flags & kShort);
            if (!text) text = Load32(base, wide ? 0x8201C918 : 0x8201C914);
            length = 0;
            if (wide) {
              wide_text = true;
              while (length != limit && Load16(base, text + length * 2)) ++length;
            } else if constexpr (W == 1) {
              while (length != limit && Load8(base, text + length)) ++length;
            } else {
              for (uint32_t p = text; length < limit; ++length, ++p) {
                const uint8_t v = Load8(base, p);
                if (!v) break;
                if (LocaleCtype(base, v, 0x8000)) ++p;
              }
            }
            break;
          }
          case 'n': {
            const uint32_t to = next_arg32();
            if (Load32(base, 0x8263FDB0) != (Load32(base, 0x825CA3D0) | 1)) return invalid();  // %n is off
            if (flags & kShort) Store16(base, to, uint16_t(out.count));
            else Store32(base, to, uint32_t(out.count));
            no_output = true;
            break;
          }
          case 'A': case 'E': case 'G':
            upper = true;
            [[fallthrough]];
          case 'a': case 'e': case 'f': case 'g': {
            const int32_t letter = c | 0x20;
            flags |= kSigned;
            text = buffer;
            uint32_t size = 0x200;
            if (precision < 0) precision = 6;
            else if (precision == 0 && letter == 'g') precision = 1;
            if (precision > 0x200) precision = 0x200;
            if (precision > 0xA3) {
              heap = Malloc(ctx, base, uint32_t(precision) + 0x15D);
              if (heap) {
                text = heap;
                size = uint32_t(precision) + 0x15D;
              } else {
                precision = 0xA3;
              }
            }
            FormatFloat(ctx, base, Load64(base, next_arg()), text, size, letter, precision, upper);
            if ((flags & kAlternate) && precision == 0) ForceDecimalPoint(base, base, text);
            if (letter == 'g' && !(flags & kAlternate)) CropZeros(base, text);
            if (Load8(base, text) == '-') {
              flags |= kNegative;
              ++text;
            }
            length = int32_t(Length<1>(base, text));
            break;
          }
          case 'd': case 'i': flags |= kSigned; radix = 10; break;
          case 'u': radix = 10; break;
          case 'p':
            precision = 8;
            [[fallthrough]];
          case 'X': case 'x':
            radix = 16;
            letters = c == 'x' ? 0x27 : 7;
            if (flags & kAlternate) {
              prefix[0] = '0';
              prefix[1] = letters + 0x51;
              prefix_length = 2;
            }
            break;
          case 'o':
            radix = 8;
            if (flags & kAlternate) flags |= kOctalPrefix;
            break;
        }
        if (radix) {
          uint64_t v;
          const uint32_t at = next_arg();
          if (flags & (kInt64 | kLongLong)) v = Load64(base, at);
          else if (flags & kShort) v = flags & kSigned ? uint64_t(int64_t(int16_t(Load16(base, at + 6)))) : Load16(base, at + 6);
          else v = flags & kSigned ? uint64_t(int64_t(int32_t(Load32(base, at + 4)))) : Load32(base, at + 4);
          if ((flags & kSigned) && int64_t(v) < 0) {
            v = 0 - v;
            flags |= kNegative;
          }
          if (!(flags & (kInt64 | kLongLong))) v = uint32_t(v);
          if (precision < 0) {
            precision = 1;
          } else {
            flags &= ~uint32_t(kZero);
            if (precision > 0x200) precision = 0x200;
          }
          if (v == 0) prefix_length = 0;
          const uint32_t last = buffer + 0x1FF;
          uint32_t p = last;
          while (precision-- > 0 || v) {
            uint32_t digit = uint32_t(v % uint32_t(radix)) + '0';
            v /= uint32_t(radix);
            if (digit > '9') digit += letters;
            Store8(base, p--, uint8_t(digit));
          }
          length = int32_t(last - p);
          text = p + 1;
          if ((flags & kOctalPrefix) && (length == 0 || Load8(base, text) != '0')) {
            Store8(base, --text, '0');
            ++length;
          }
        }
        if (!no_output) {
          if (flags & kSigned) {
            const uint32_t sign = flags & kNegative ? '-' : flags & kPlus ? '+' : flags & kBlank ? ' ' : 0;
            if (sign) {
              prefix[0] = sign;
              prefix_length = 1;
            }
          }
          const int32_t padding = int32_t(width - uint32_t(length) - prefix_length);
          if (!(flags & (kLeft | kZero))) out.Pad(' ', padding);
          out.Text(int32_t(prefix_length), [&](int32_t i) { return prefix[i]; });
          if ((flags & kZero) && !(flags & kLeft)) out.Pad('0', padding);
          if constexpr (W == 1) {
            if (wide_text && length > 0) {
              const uint32_t size_at = frame.At(0x60), bytes = frame.At(0x68);
              for (int32_t i = 0; i < length; ++i) {
                if (WcToMbS(ctx, base, size_at, bytes, 6, Load16(base, text + i * 2)) || !Load32(base, size_at)) {
                  out.count = -1;
                  break;
                }
                out.Text(int32_t(Load32(base, size_at)), [&](int32_t j) { return Load8(base, bytes + j); });
              }
            } else {
              out.Text(length, [&](int32_t i) { return Load8(base, text + i); });
            }
          } else {
            if (!wide_text && length > 0) {
              for (int32_t i = 0; i < length; ++i) {
                const uint8_t v = Load8(base, text + i);
                if (!v) {
                  out.count = -1;
                  break;
                }
                out.Put(v);
              }
            } else {
              out.Text(length, [&](int32_t i) { return Load16(base, text + i * 2); });
            }
          }
          if (out.count >= 0 && (flags & kLeft)) out.Pad(' ', padding);
        }
        if (heap) {
          Free(ctx, base, heap);
          heap = 0;
        }
        break;
      }
    }
  }
  if (secure && state != 0 && state != 7) return invalid();
  return out.count;
}

void Native_output_l(PPCContext& ctx, u8* base) {
  Ret(ctx, Output<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r6.u32, false));
}
void Native_output_s_l(PPCContext& ctx, u8* base) {
  Ret(ctx, Output<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r6.u32, true));
}
void Native_woutput_l(PPCContext& ctx, u8* base) {
  Ret(ctx, Output<2>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r6.u32, false));
}

// Formats into memory, with the terminator written through the stream as the original does (so it
// is lost when the text fills the buffer).
template <int W>
int32_t Format(PPCContext& ctx, u8* base, uint32_t to, uint32_t bytes, uint32_t format, uint32_t args) {
  Frame frame(ctx, base, 0xA0);
  const uint32_t stream = frame.At(0x60);
  Store32(base, stream, to);
  Store32(base, stream + 4, bytes);
  Store32(base, stream + 8, to);
  Store32(base, stream + 0xC, 0x42);
  const int32_t n = Output<W>(ctx, base, stream, format, args, false);
  if (to) {
    for (int i = 0; i < W; ++i) {
      int32_t ignored = 0;
      PutChar(ctx, base, stream, 0, ignored);
    }
  }
  return n;
}

void Native_sprintf(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, format = ctx.r4.u32;
  const uint32_t args = ctx.r1.u32 + 0x20;  // the caller's home area for r5..r10
  Store64(base, args, ctx.r5.u64);
  Store64(base, args + 8, ctx.r6.u64);
  Store64(base, args + 16, ctx.r7.u64);
  Store64(base, args + 24, ctx.r8.u64);
  Store64(base, args + 32, ctx.r9.u64);
  Store64(base, args + 40, ctx.r10.u64);
  if (!format || !to) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  Ret(ctx, Format<1>(ctx, base, to, 0x7FFFFFFF, format, args));
}
void Native_vsnprintf_l(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, format = ctx.r5.u32;
  if (!format || (size && !to)) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  Ret(ctx, Format<1>(ctx, base, to, size > 0x7FFFFFFF ? 0x7FFFFFFF : size, format, ctx.r7.u32));
}
void Native_vsnprintf(PPCContext& ctx, u8* base) {
  ctx.r7.u64 = ctx.r6.u64;
  Native_vsnprintf_l(ctx, base);
}
void Native_vswprintf_l(PPCContext& ctx, u8* base) {
  if (!ctx.r4.u32 || !ctx.r3.u32) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  Ret(ctx, Format<2>(ctx, base, ctx.r3.u32, 0x7FFFFFFF, ctx.r4.u32, ctx.r6.u32));
}
void Native_vswprintf(PPCContext& ctx, u8* base) {
  ctx.r6.u64 = ctx.r5.u64;
  Native_vswprintf_l(ctx, base);
}
void Native_vsnwprintf_l(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, format = ctx.r5.u32;
  if (!format || (size && !to)) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  Ret(ctx, Format<2>(ctx, base, to, size > 0x3FFFFFFF ? 0x7FFFFFFF : size * 2, format, ctx.r7.u32));
}
void Native_vsnwprintf(PPCContext& ctx, u8* base) {
  ctx.r7.u64 = ctx.r6.u64;
  Native_vsnwprintf_l(ctx, base);
}

// For the _s functions: -2 when the text does not fit.
int32_t FormatChecked(PPCContext& ctx, u8* base, uint32_t to, uint32_t size, uint32_t format, uint32_t args,
                      uint32_t output, uint32_t locale) {
  if (!format || (size && !to)) {
    Invalid(ctx, base, kEInval);
    return -1;
  }
  Frame frame(ctx, base, 0xA0);
  const uint32_t stream = frame.At(0x60);
  Store32(base, stream, to);
  Store32(base, stream + 4, size > 0x7FFFFFFF ? 0x7FFFFFFF : size);
  Store32(base, stream + 8, to);
  Store32(base, stream + 0xC, 0x42);
  const int32_t n = output ? int32_t(G(rex::ppc::ResolveFunction(output), ctx, base, stream, format, locale, args))
                           : Output<1>(ctx, base, stream, format, args, true);
  if (!to) return n;
  if (n >= 0) {
    int32_t ok = 0;
    PutChar(ctx, base, stream, 0, ok);
    if (ok != -1) return n;
  }
  Store8(base, to + size - 1, 0);
  return int32_t(Load32(base, stream + 4)) < 0 ? -2 : -1;
}
void Native_vsnprintf_helper(PPCContext& ctx, u8* base) {
  const uint32_t output = ctx.r3.u32;
  Ret(ctx, FormatChecked(ctx, base, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r8.u32,
                         output == 0x8221EB50 ? 0 : output, ctx.r7.u32));
}
void Native_vsprintf_s_l(PPCContext& ctx, u8* base) {
  const uint32_t to = ctx.r3.u32, size = ctx.r4.u32, format = ctx.r5.u32;
  if (!format || !to || !size) {
    Invalid(ctx, base, kEInval);
    return Ret(ctx, -1);
  }
  const int32_t n = FormatChecked(ctx, base, to, size, format, ctx.r7.u32, 0, 0);
  if (n < 0) Store8(base, to, 0);
  if (n == -2) {
    Invalid(ctx, base, kERange);
    return Ret(ctx, -1);
  }
  Ret(ctx, n);
}
void Native_vsprintf_s(PPCContext& ctx, u8* base) {
  ctx.r7.u64 = ctx.r6.u64;
  Native_vsprintf_s_l(ctx, base);
}

void Native_write_char(PPCContext& ctx, u8* base) {
  const uint32_t at = ctx.r5.u32;
  int32_t count = int32_t(Load32(base, at));
  PutChar(ctx, base, ctx.r4.u32, ctx.r3.u32, count);
  Store32(base, at, uint32_t(count));
}
void Native_write_string(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32, at = ctx.r6.u32;
  Printer<1> out{ctx, base, ctx.r5.u32, int32_t(Load32(base, at))};
  out.Text(ctx.r4.s32, [&](int32_t i) { return Load8(base, s + i); });
  Store32(base, at, uint32_t(out.count));
}
void Native_write_wchar(PPCContext& ctx, u8* base) {
  const uint32_t at = ctx.r5.u32;
  int32_t count = int32_t(Load32(base, at));
  PutWChar(ctx, base, ctx.r4.u32, ctx.r3.u16, count);
  Store32(base, at, uint32_t(count));
}
void Native_fputwc_nolock(PPCContext& ctx, u8* base) {
  Ret(ctx, FPutWcNoLock(ctx, base, ctx.r3.u16, ctx.r4.u32));
}
void Native_get_printf_count_output(PPCContext& ctx, u8* base) {
  Ret(ctx, Load32(base, 0x8263FDB0) == (Load32(base, 0x825CA3D0) | 1));
}

// --- qsort --------------------------------------------------------------------------------------

// Elements that compare equal must end up in the original's order, so this makes the same
// comparisons and swaps: median of three, then the runs to each side, selection sort up to 8.
void Native_qsort(PPCContext& ctx, u8* base) {
  const uint32_t first = ctx.r3.u32, n = ctx.r4.u32, size = ctx.r5.u32, compare = ctx.r6.u32;
  if ((!first && n) || !size || !compare) {
    Invalid(ctx, base, kEInval);
    return;
  }
  if (n < 2) return;
  const auto fn = rex::ppc::ResolveFunction(compare);
  Frame frame(ctx, base, 0x1A0);
  const auto cmp = [&](uint32_t a, uint32_t b) { return int32_t(Call(fn, ctx, base, a, b)); };
  const auto swap = [&](uint32_t a, uint32_t b) {
    if (a != b) std::swap_ranges(base + a, base + a + size, base + b);
  };
  uint32_t stack[30][2];
  int depth = 0;
  uint32_t lo = first, hi = first + (n - 1) * size;
  while (true) {
    const uint32_t count = (hi - lo) / size + 1;
    if (count <= 8) {
      for (; hi > lo; hi -= size) {
        uint32_t max = lo;
        for (uint32_t p = lo + size; p <= hi; p += size)
          if (cmp(p, max) > 0) max = p;
        swap(max, hi);
      }
    } else {
      uint32_t mid = lo + (count >> 1) * size;
      if (cmp(lo, mid) > 0) swap(lo, mid);
      if (cmp(lo, hi) > 0) swap(lo, hi);
      if (cmp(mid, hi) > 0) swap(mid, hi);
      uint32_t l = lo, h = hi;
      while (true) {
        if (mid > l) {
          do l += size;
          while (l < mid && cmp(l, mid) <= 0);
        }
        if (mid <= l) {
          do l += size;
          while (l <= hi && cmp(l, mid) <= 0);
        }
        do h -= size;
        while (h > mid && cmp(h, mid) > 0);
        if (h < l) break;
        swap(l, h);
        if (mid == h) mid = l;
      }
      h += size;
      if (mid < h) {
        do h -= size;
        while (h > mid && cmp(h, mid) == 0);
      }
      if (mid >= h) {
        do h -= size;
        while (h > lo && cmp(h, mid) == 0);
      }
      const bool low_larger = int32_t(h - lo) >= int32_t(hi - l);
      if (low_larger) {
        if (lo < h) {
          stack[depth][0] = lo;
          stack[depth++][1] = h;
        }
        if (l < hi) {
          lo = l;
          continue;
        }
      } else {
        if (l < hi) {
          stack[depth][0] = l;
          stack[depth++][1] = hi;
        }
        if (lo < h) {
          hi = h;
          continue;
        }
      }
    }
    if (--depth < 0) return;
    lo = stack[depth][0];
    hi = stack[depth][1];
  }
}

// --- scanf --------------------------------------------------------------------------------------

constexpr uint32_t kInputL = 0x82216EB8, kWInputL = 0x8221A488, kWInputSL = 0x8221B570;
constexpr uint32_t kFltConvert = 0x825C9660;  // conversion functions; +0x1C converts text

// String streams in the "C" locale are native; anything else runs the recompiled code.
bool NativeStream(const u8* base, uint32_t file) {
  return (Load32(base, file + 0xC) & kIsString) && CLocale(base);
}

// Reads a character from a string stream: -1 at the end (0xFFFF for wide characters).
template <int W>
int32_t StreamGet(PPCContext& ctx, u8* base, uint32_t file) {
  const int32_t left = int32_t(Load32(base, file + 4)) - W;
  Store32(base, file + 4, uint32_t(left));
  if (left < 0) {
    if constexpr (W == 1) return int32_t(G(sub_822180E0, ctx, base, file));
    else return int32_t(G(sub_82222E28, ctx, base, file) & 0xFFFF);
  }
  const uint32_t at = Load32(base, file);
  Store32(base, file, at + W);
  return int32_t(LoadC<W>(base, at));
}

// Steps a string stream back over c, which must be the character before the position. A string is
// never written to, so a different character fails.
template <int W>
bool StreamUnget(PPCContext& ctx, u8* base, uint32_t c, uint32_t file) {
  if (W == 1 ? c == ~0u : (c & 0xFFFF) == 0xFFFF) return false;
  const uint32_t flags = Load32(base, file + 0xC);
  if (!(flags & 1) && (!(flags & 0x80) || (flags & 2))) return false;
  if (!Load32(base, file + 8)) G(sub_8221E700, ctx, base, file);
  uint32_t at = Load32(base, file);
  const uint32_t start = Load32(base, file + 8);
  if (W == 1 ? at == start : at < start + 2) {
    if (Load32(base, file + 4)) return false;
    if (W == 2 && Load32(base, file + 0x18) < 2) return false;
    at = start + W;
  }
  if (LoadC<W>(base, at - W) != (W == 1 ? c & 0xFF : c & 0xFFFF)) {
    Store32(base, file, at);
    return false;
  }
  Store32(base, file, at - W);
  Store32(base, file + 4, Load32(base, file + 4) + W);
  Store32(base, file + 0xC, (Load32(base, file + 0xC) & ~0x10u) | 1);
  return true;
}

void Native_ungetc_nolock(PPCContext& ctx, u8* base) {
  if (!(Load32(base, ctx.r4.u32 + 0xC) & kIsString)) return __imp__sub_82220DC8(ctx, base);
  const uint32_t c = ctx.r3.u32;
  Ret(ctx, StreamUnget<1>(ctx, base, c, ctx.r4.u32) ? int32_t(c & 0xFF) : -1);
}
void Native_ungetwc_nolock(PPCContext& ctx, u8* base) {
  if (!(Load32(base, ctx.r4.u32 + 0xC) & kIsString)) return __imp__sub_82221B10(ctx, base);
  const uint64_t c = ctx.r3.u64;
  Ret(ctx, StreamUnget<2>(ctx, base, uint32_t(c), ctx.r4.u32) ? int64_t(c) : -1);
}
void Native_fgetwc_nolock(PPCContext& ctx, u8* base) {
  if (!(Load32(base, ctx.r3.u32 + 0xC) & kIsString)) return __imp__sub_822218A0(ctx, base);
  Ret(ctx, StreamGet<2>(ctx, base, ctx.r3.u32));
}

// The scanf cores: input and format are W bytes a character. The secure one takes a buffer size
// after the pointer for %c, %s and %[.
template <int W, bool kSecure>
struct Scanner {
  PPCContext& ctx;
  u8* base;
  uint32_t file;
  int32_t c = 0;         // the last character read
  int32_t consumed = 0;  // characters read, for %n
  // The conversion in progress.
  int32_t width = 0, width_digits = 0;
  bool stop = false;  // a number has used its width

  static bool IsEnd(int32_t v) { return W == 1 ? v == -1 : v == 0xFFFF; }
  bool Is(int32_t v, uint32_t mask) const {
    if constexpr (W == 1) return CtypeRaw(base, v & 0xFF, mask) != 0;
    else return v < 0x100 && CtypeRaw(base, uint32_t(v), mask) != 0;
  }
  bool IsSpace(int32_t v) const {
    if constexpr (W == 1) return Is(v, kSpace);
    else return IsWideType(base, uint32_t(v), kSpace) != 0;
  }
  int32_t Read() {
    ++consumed;
    return StreamGet<W>(ctx, base, file);
  }
  void Back(int32_t v) {
    if (!IsEnd(v)) StreamUnget<W>(ctx, base, uint32_t(v), file);
  }
  void ReadSign(bool* negative) {
    if (c == '-') *negative = true;
    else if (c != '+') return;
    if (--width == 0 && width_digits) stop = true;
    else c = Read();
  }

  // Digits into value, in the conversion's base; returns how many, and leaves the next character
  // unread. prefix_digits are those the caller has seen.
  template <typename T>
  int32_t ReadDigits(int32_t conversion, T& value, int32_t count) {
    while (!stop) {
      bool ok;
      if (conversion == 'x' || conversion == 'p') {
        ok = Is(c, kHex);
        if (ok) {
          value <<= 4;
          if (!Is(c, kDigit)) c = (c & ~0x20) - 7;
        }
      } else {
        ok = Is(c, kDigit) && (conversion != 'o' || c < '8');
        if (ok) value *= conversion == 'o' ? 8 : 10;
      }
      if (!ok) {
        --consumed;
        Back(c);
        break;
      }
      ++count;
      value += T(int64_t(c - '0'));
      if (width_digits && --width == 0) break;
      c = Read();
    }
    return count;
  }

  // The text of a floating-point number; returns the number of digits.
  int32_t ReadFloat(std::string& text) {
    int32_t digits = 0;
    if (c == '-') text += '-';
    if (c == '-' || c == '+') {
      --width;
      c = Read();
    }
    if (!width_digits) width = -1;
    const auto read_digits = [&](int32_t& left) {
      while (Is(c, kDigit)) {
        if (left-- == 0) return false;
        ++digits;
        text += char(c);
        c = Read();
      }
      return true;
    };
    read_digits(width);
    {
      const uint8_t point = Load8(base, Load32(base, Load32(base, Load32(base, kLocale) + 0xBC)));
      const int32_t expected = W == 1 ? int32_t(int8_t(point)) : int32_t(point);
      if (int32_t(int8_t(c)) == expected && width-- != 0) {
        c = Read();
        text += char(point);
        read_digits(width);
      }
    }
    if (digits && (c == 'e' || c == 'E') && width != 0) {
      int32_t left = width - 1;
      text += 'e';
      c = Read();
      if (c == '-' || c == '+') {
        if (c == '-') text += '-';
        if (left-- == 0) left = 0;
        else c = Read();
      }
      read_digits(left);
    }
    --consumed;
    Back(c);
    return digits;
  }

  bool StoreFloat(uint32_t to, int32_t size, const std::string& text) {
    const uint32_t bytes = uint32_t(text.size()) + 1;
    Frame frame(ctx, base, 0x200);
    const uint32_t heap = bytes > 0x180 ? Malloc(ctx, base, bytes) : 0;
    if (bytes > 0x180 && !heap) return false;
    const uint32_t at = heap ? heap : frame.At(0x60);
    std::memcpy(base + at, text.c_str(), bytes);
    Frame call(ctx, base, 0x80);
    Call(rex::ppc::ResolveFunction(Load32(base, kFltConvert + 0x1C)), ctx, base, uint64_t(int64_t(size - 1)), to, at,
         kLocale);
    Free(ctx, base, heap);
    return true;
  }

  // The result: the number of values stored, or -1 if the input ended before anything matched.
  int32_t Finish(int32_t count, uint8_t matched, bool mismatch) {
    if (IsEnd(c)) return count || matched ? count : -1;
    if (kSecure && mismatch) Invalid(ctx, base, kEInval);
    return count;
  }

  int32_t Run(uint32_t format, uint32_t args);
};

template <int W, bool kSecure>
int32_t Scanner<W, kSecure>::Run(uint32_t format, uint32_t args) {
  if (!format || !file) {
    Invalid(ctx, base, kEInval);
    return -1;
  }
  int32_t count = 0;    // values stored
  uint8_t matched = 0;  // conversions and literals matched
  bool mismatch = false;
  std::vector<uint8_t> set;
  const auto at = [&](uint32_t i) { return LoadC<W>(base, format + i * W); };

  while (at(0)) {
    if (IsSpace(int32_t(at(0)))) {
      --consumed;
      int32_t v;
      do v = Read();
      while (!IsEnd(v) && IsSpace(v));
      Back(v);
      do format += W;
      while (IsSpace(int32_t(at(0))));
      continue;
    }

    if (at(0) != '%') {
      c = Read();
      const uint32_t expected = at(0);
      format += W;
      if (int32_t(expected) != c) {
        Back(c);
        break;
      }
    } else {
      // Flags, width and size.
      width = width_digits = 0;
      stop = false;
      int8_t suppress = 0, wide = 0, size = 1;
      bool is_64 = false;
      for (bool more = true; more;) {
        format += W;
        const uint32_t f = at(0);
        if (f < 0x100 && CtypeRaw(base, f, kDigit)) {
          width = width * 10 + int32_t(f) - '0';
          ++width_digits;
          continue;
        }
        switch (f) {
          case 'F': case 'N': break;
          case '*': ++suppress; break;
          case 'L': ++size; break;
          case 'h': --size; --wide; break;
          case 'w': ++wide; break;
          case 'l':
            if (at(1) == 'l') {
              format += W;
              is_64 = true;
            } else {
              ++size;
              ++wide;
            }
            break;
          case 'I': {
            const uint32_t next = at(1);
            if (next == '6' && at(2) == '4') {
              format += 2 * W;
              is_64 = true;
            } else if (next == '3' && at(2) == '2') {
              format += 2 * W;
            } else if (next != 'd' && next != 'i' && next != 'o' && next != 'x' && next != 'X') {
              more = false;
            }
            break;
          }
          default: more = false;
        }
      }
      uint32_t to = 0;
      const uint32_t saved_args = args;
      const auto next_arg = [&] {
        const uint32_t slot = (args + 7) & ~7u;
        args = slot + 8;
        return Load32(base, slot + 4);
      };
      if (!suppress) to = next_arg();
      if (wide == 0) {
        const bool capital = at(0) == 'S' || at(0) == 'C';
        wide = capital == (W == 1) ? 1 : -1;
      }
      int32_t conversion = int32_t(at(0) | 0x20);
      if (conversion != 'n') {
        do c = Read();
        while (conversion != 'c' && conversion != '{' && !IsEnd(c) && IsSpace(c));
        if (IsEnd(c)) break;
      }
      if (width_digits && !width) {
        Back(c);
        break;
      }
      const bool is_text = conversion == 'c' || conversion == 's' || conversion == '{';
      uint32_t room = 0;
      if (kSecure && is_text && !suppress) {
        room = next_arg();
        if (!room) {
          if (wide > 0) Store16(base, to, 0);
          else Store8(base, to, 0);
          SetErrno(ctx, base, kENoMem);
          break;
        }
      }

      uint32_t value = 0;
      uint64_t value_64 = 0;
      const auto store = [&] {
        if (is_64) Store64(base, to, value_64);
        else if (size) Store32(base, to, value);
        else Store16(base, to, uint16_t(value));
      };
      bool negative = false;
      switch (conversion) {
        case 'c': case 's': case '{': {
          uint8_t invert = 0;
          if (conversion == 'c' && !width_digits) {
            width_digits = 1;
            ++width;
          }
          if (conversion == '{') {
            format += W;
            if (at(0) == '^') {
              format += W;
              invert = 0xFF;
            }
            set.assign(W == 1 ? 0x20 : 0x2000, 0);
            const auto add = [&](uint32_t v) { set[v >> 3] |= uint8_t(1 << (v & 7)); };
            uint32_t previous = 0;
            if (at(0) == ']') {
              add(']');
              previous = ']';
              format += W;
            }
            while (at(0) != ']') {  // runs past the end of a format without one, like the original
              const uint32_t v = at(0);
              format += W;
              if (v != '-' || !previous || at(0) == ']') {
                add(v);
                previous = v;
              } else {
                const uint32_t last = at(0);
                format += W;
                for (uint32_t i = std::min(previous, last); i <= std::max(previous, last); ++i) add(i);
                previous = 0;
              }
            }
          }
          const bool wide_output = wide > 0;
          uint32_t start = to, end = to;
          --consumed;
          Back(c);
          if (kSecure && conversion != 'c') --room;
          bool overflow = false;
          while (!width_digits || width-- != 0) {
            c = Read();
            const bool ok = !IsEnd(c) && (conversion == 'c' || (conversion == 's' ? !(c >= 9 && c <= 13) && c != ' '
                                                                   : ((set[uint32_t(c) >> 3] ^ invert) >> (c & 7) & 1)));
            if (!ok) {
              --consumed;
              Back(c);
              break;
            }
            if (suppress) {
              start += W;
              continue;
            }
            if (kSecure && !room) {
              overflow = true;
              break;
            }
            if (wide_output) {
              Store16(base, end, uint16_t(c));
              end += 2;
              --room;
            } else if (W == 1) {
              Store8(base, end, uint8_t(c));
              ++end;
            } else if (WcToMbS(ctx, base, 0, end, kSecure ? room : 5, uint32_t(c)) == 0) {
              ++end;
              --room;
            }
          }
          if (overflow) {
            SetErrno(ctx, base, kENoMem);
            if (wide_output) Store16(base, start, 0);
            else Store8(base, start, 0);
            return Finish(count, matched, mismatch);
          }
          if (start == end) return Finish(count, matched, mismatch);
          if (!suppress) {
            ++count;
            if (conversion != 'c') {
              if (wide_output) Store16(base, end, 0);
              else Store8(base, end, 0);
            }
          }
          break;
        }

        case 'd': case 'i': case 'o': case 'p': case 'u': case 'x': {
          int32_t digits = 0;
          if (conversion == 'p') size = 1;
          ReadSign(&negative);
          if (conversion == 'i' || conversion == 'x') {
            const bool any = conversion == 'i';
            if (any) conversion = 'd';
            if (c == '0') {
              c = Read();
              if (c == 'x' || c == 'X') {
                c = Read();
                if (width_digits) {
                  width -= 2;
                  if (width < 1) stop = true;
                }
                conversion = 'x';
              } else {
                digits = 1;
                if (any) {
                  if (width_digits && --width == 0) stop = true;
                  conversion = 'o';
                } else {
                  --consumed;
                  Back(c);
                  c = '0';
                }
              }
            }
          }
          digits = is_64 ? ReadDigits(conversion, value_64, digits) : ReadDigits(conversion, value, digits);
          if (negative) {
            value = 0 - value;
            value_64 = 0 - value_64;
          }
          if (!digits) return Finish(count, matched, mismatch);
          if (!suppress) {
            ++count;
            store();
          }
          break;
        }

        case 'e': case 'f': case 'g': {
          std::string text;
          if (!ReadFloat(text)) return Finish(count, matched, mismatch);
          if (!suppress) {
            ++count;
            if (!StoreFloat(to, size, text)) return Finish(count, matched, mismatch);
          }
          break;
        }

        case 'n':
          value = uint32_t(consumed);
          if (!suppress && G(sub_8221E8A0, ctx, base)) store();
          break;

        default:  // a literal, such as %%
          if (int32_t(at(0)) != c) {
            Back(c);
            mismatch = true;
            return Finish(count, matched, mismatch);
          }
          --matched;
          if (!suppress) args = saved_args;
      }
      ++matched;
      format += W;
    }
    if (IsEnd(c) && !(at(0) == '%' && at(1) == 'n')) break;
  }
  return Finish(count, matched, mismatch);
}

uint32_t ScanFormat(PPCContext& ctx, u8* base, uint32_t core, uint32_t file, uint32_t format, uint32_t locale,
                    uint32_t args) {
  switch (core) {
    case kInputL: if (CLocale(base)) return uint32_t(Scanner<1, false>{ctx, base, file}.Run(format, args)); break;
    case kWInputL: if (CLocale(base)) return uint32_t(Scanner<2, false>{ctx, base, file}.Run(format, args)); break;
    case kWInputSL: if (CLocale(base)) return uint32_t(Scanner<2, true>{ctx, base, file}.Run(format, args)); break;
  }
  return G(rex::ppc::ResolveFunction(core), ctx, base, file, format, locale, args);
}

template <int W, bool kSecure>
void InputCore(PPCContext& ctx, u8* base, GuestFn original) {
  const uint32_t file = ctx.r3.u32;
  if (file && !NativeStream(base, file)) return original(ctx, base);
  Ret(ctx, Scanner<W, kSecure>{ctx, base, file}.Run(ctx.r4.u32, ctx.r6.u32));
}
void Native_input_l(PPCContext& ctx, u8* base) { InputCore<1, false>(ctx, base, __imp__sub_82216EB8); }
void Native_winput_l(PPCContext& ctx, u8* base) { InputCore<2, false>(ctx, base, __imp__sub_8221A488); }
void Native_winput_s_l(PPCContext& ctx, u8* base) { InputCore<2, true>(ctx, base, __imp__sub_8221B570); }

// Runs a scanf core on a string.
template <int W>
int32_t ScanString(PPCContext& ctx, u8* base, uint32_t core, uint32_t s, uint32_t format, uint32_t locale,
                   uint32_t args) {
  if (!s || !format) {
    Invalid(ctx, base, kEInval);
    return -1;
  }
  const uint32_t length = Length<W>(base, s);
  Frame frame(ctx, base, 0x80);
  const uint32_t file = frame.At(0x50);
  Store32(base, file, s);
  Store32(base, file + 4, length <= 0x7FFFFFFFu / W ? length * W : 0x7FFFFFFF);
  Store32(base, file + 8, s);
  Store32(base, file + 0xC, 0x49);
  return int32_t(ScanFormat(ctx, base, core, file, format, locale, args));
}
void Native_vscan_fn(PPCContext& ctx, u8* base) {
  Ret(ctx, ScanString<1>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32));
}
void Native_vwscan_fn(PPCContext& ctx, u8* base) {
  Ret(ctx, ScanString<2>(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32));
}
template <int W>
void ScanVarargs(PPCContext& ctx, u8* base, uint32_t core) {
  const uint32_t args = ctx.r1.u32 + 0x20;  // the caller's home area for r5..r10
  Store64(base, args, ctx.r5.u64);
  Store64(base, args + 8, ctx.r6.u64);
  Store64(base, args + 16, ctx.r7.u64);
  Store64(base, args + 24, ctx.r8.u64);
  Store64(base, args + 32, ctx.r9.u64);
  Store64(base, args + 40, ctx.r10.u64);
  Ret(ctx, ScanString<W>(ctx, base, core, ctx.r3.u32, ctx.r4.u32, 0, args));
}
void Native_sscanf(PPCContext& ctx, u8* base) { ScanVarargs<1>(ctx, base, kInputL); }
void Native_swscanf(PPCContext& ctx, u8* base) { ScanVarargs<2>(ctx, base, kWInputL); }
void Native_swscanf_s(PPCContext& ctx, u8* base) { ScanVarargs<2>(ctx, base, kWInputSL); }

// Makes room for a number's text: the first buffer is on the stack, later ones on the heap.
template <int W>
void CheckFloatString(PPCContext& ctx, u8* base) {
  const uint32_t used = ctx.r3.u32, size_at = ctx.r4.u32, text_at = ctx.r5.u32, first = ctx.r6.u32,
                 on_heap_at = ctx.r7.u32;
  const uint32_t size = Load32(base, size_at);
  if (used != size) return Ret(ctx, 1);
  const uint32_t text = Load32(base, text_at);
  uint32_t grown;
  if (text == first) {
    grown = Calloc(ctx, base, size, 2 * W);
    Store32(base, text_at, grown);
    if (!grown) return Ret(ctx, 0);
    Store32(base, on_heap_at, 1);
    std::memcpy(base + grown, base + first, size * W);
  } else {
    grown = G(sub_8220BE88, ctx, base, text, size, 2 * W);
    if (!grown) return Ret(ctx, 0);
    Store32(base, text_at, grown);
  }
  Store32(base, size_at, size * 2);
  Ret(ctx, 1);
}
void Native_check_float_string(PPCContext& ctx, u8* base) { CheckFloatString<1>(ctx, base); }
void Native_wcheck_float_string(PPCContext& ctx, u8* base) { CheckFloatString<2>(ctx, base); }

// --- Small runtime functions --------------------------------------------------------------------

void Native_chvalidator(PPCContext& ctx, u8* base) { Native_iswctype(ctx, base); }
void Native_mbsrchr(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32, c = ctx.r4.u32 & 0xFF;
  uint32_t found = 0;
  for (uint32_t p = s;; ++p) {
    const uint32_t v = Load8(base, p);
    if (v == c) found = p;
    if (!v) break;
  }
  Ret(ctx, found);
}
void Native_errcode(PPCContext& ctx, u8*) {
  const uint32_t flags = ctx.r3.u32;
  Ret(ctx, flags & 0x20 ? 5 : flags & 8 ? 1 : flags & 4 ? 2 : flags & 1 ? 3 : (flags << 1) & 4);
}
void Native_set_errno_from_matherr(PPCContext& ctx, u8* base) {
  const int32_t error = ctx.r3.s32;
  if (error == 1) SetErrno(ctx, base, 0x21);  // EDOM
  else if (error == 2 || error == 3) SetErrno(ctx, base, kERange);
}
void Native_NLG_Notify(PPCContext& ctx, u8* base) {
  Store32(base, 0x825C9C64, ctx.r3.u32);
  Store32(base, 0x825C9C6C, ctx.r4.u32);
  Store32(base, 0x825C9C68, ctx.r5.u32);
}
void Native_getfpscr(PPCContext& ctx, u8* base) { Native_statfp(ctx, base); }
void Native_setfpscr(PPCContext& ctx, u8*) {
  ctx.fpscr.DisableFlushMode();
  ctx.fpscr.StoreToHost(ctx.r3.u32);
}
void Native_set_statfp(PPCContext& ctx, u8*) {
  const uint32_t now = uint32_t(ctx.fpscr.LoadFromHost());
  ctx.fpscr.DisableFlushMode();
  ctx.fpscr.StoreToHost(now | ctx.r3.u32);
}
void Native_clrfp(PPCContext& ctx, u8*) {
  const uint32_t now = uint32_t(ctx.fpscr.LoadFromHost());
  ctx.fpscr.DisableFlushMode();
  ctx.fpscr.StoreToHost(now & 4);
  Ret(ctx, 4);
}
void Native_fpreset(PPCContext& ctx, u8*) { Ret(ctx, AbstractControl(ControlFp(ctx, 0, 0xFFF80700))); }
void Native_get_fmode(PPCContext& ctx, u8* base) {
  if (!ctx.r3.u32) return Ret(ctx, Invalid(ctx, base, kEInval));
  Store32(base, ctx.r3.u32, Load32(base, 0x8263FEC8));
  Ret(ctx, 0);
}

// --- Heap and system wrappers -------------------------------------------------------------------

uint32_t LocalAlloc(PPCContext& ctx, u8* base, uint32_t flags, uint32_t size) {
  return G(sub_82185620, ctx, base, ProcessHeap(ctx, base), (flags >> 3) & 8, size);
}
uint32_t LocalFree(PPCContext& ctx, u8* base, uint32_t p) {
  return G(sub_82185F10, ctx, base, ProcessHeap(ctx, base), 0, p) ? 0 : p;
}
void Native_LocalAlloc(PPCContext& ctx, u8* base) { Ret(ctx, LocalAlloc(ctx, base, ctx.r3.u32, ctx.r4.u32)); }
void Native_LocalFree(PPCContext& ctx, u8* base) { Ret(ctx, LocalFree(ctx, base, ctx.r3.u32)); }

// Attributes: top bit = physical memory; then bit 30 = zero it, bits 28..29 = caching,
// bits 24..27 = log2 of the alignment (0 = 4 KB).
constexpr uint32_t kPhysical = 0x80000000;
void Native_XMemAlloc(PPCContext& ctx, u8* base) {
  const uint32_t size = ctx.r3.u32;
  uint32_t attributes = ctx.r4.u32;
  if (!(attributes & kPhysical)) return Ret(ctx, LocalAlloc(ctx, base, (attributes >> 24) & 0x40, size));
  if (!(attributes & 0x0F000000)) attributes |= 0x0C000000;
  const uint32_t protect = Load32(base, 0x825CA4F4 + ((attributes >> 26) & 0xC));
  const uint32_t p = G(sub_821818C0, ctx, base, size, ~0ull, 1u << ((attributes >> 24) & 0xF), protect);
  if (p && (attributes & 0x40000000)) std::memset(base + p, 0, size);
  Ret(ctx, p);
}
void Native_XMemFree(PPCContext& ctx, u8* base) {
  const uint32_t p = ctx.r3.u32;
  if (!(ctx.r4.u32 & kPhysical)) return Ret(ctx, LocalFree(ctx, base, p));
  if (p) sub_821819C0(ctx, base);
}
void Native_XMemSize(PPCContext& ctx, u8* base) {
  if (ctx.r4.u32 & kPhysical) sub_821819B8(ctx, base);
  else sub_82186B28(ctx, base);
}
void Native_Sleep(PPCContext& ctx, u8* base) {
  ctx.r4.u64 = 0;
  sub_82182C48(ctx, base);
}
void Native_DebugPrintString(PPCContext& ctx, u8* base) {
  const uint32_t string = ctx.r3.u32;  // length, text
  ctx.r4.u64 = Load16(base, string);
  ctx.r3.u64 = Load32(base, string + 4);
  sub_82225430(ctx, base);
}
void Native_SetRect(PPCContext& ctx, u8* base) {
  const uint32_t rect = ctx.r3.u32;
  Store32(base, rect, ctx.r4.u32);
  Store32(base, rect + 4, ctx.r5.u32);
  Store32(base, rect + 8, ctx.r6.u32);
  Store32(base, rect + 12, ctx.r7.u32);
  Ret(ctx, 1);
}

// Memory, in 128-byte blocks: a remainder is left alone. Other alignments than the callers' run the
// original, whose vector stores round addresses down.
void Native_XMemSet(PPCContext& ctx, u8* base) {
  if (ctx.r3.u32 & 0x7F) return __imp__sub_82222FF0(ctx, base);
  std::memset(base + ctx.r3.u32, ctx.r4.u8, ctx.r5.u32 & ~0x7Fu);
}
// The streaming copies differ only in how they use the cache.
void Native_XMemCpyStreaming(PPCContext& ctx, u8* base) {
  std::memmove(base + ctx.r3.u32, base + ctx.r4.u32, ctx.r5.u32);
}
void CopyBlocks(PPCContext& ctx, u8* base, bool aligned_source, GuestFn original) {
  const uint32_t to = ctx.r3.u32, from = ctx.r4.u32, size = ctx.r5.u32;
  if ((to & 0x7F) || !size || (size & 0x7F) || (aligned_source && (from & 0xF))) return original(ctx, base);
  std::memmove(base + to, base + from, size);
}
void Native_XMemCpyStreaming_Variant1(PPCContext& ctx, u8* base) { CopyBlocks(ctx, base, true, __imp__sub_82223E50); }
void Native_XMemCpyStreaming_Variant2(PPCContext& ctx, u8* base) { CopyBlocks(ctx, base, false, __imp__sub_82224174); }
void Native_XMemCpyStreaming_Variant3(PPCContext& ctx, u8* base) { CopyBlocks(ctx, base, true, __imp__sub_82224640); }
void Native_XMemCpyStreaming_Variant4(PPCContext& ctx, u8* base) { CopyBlocks(ctx, base, false, __imp__sub_822249D0); }
void Native_XMemCpyStreaming_Variant5(PPCContext& ctx, u8* base) { CopyBlocks(ctx, base, false, __imp__sub_82224EF0); }

// --- UTF-8 and the system code page -------------------------------------------------------------

constexpr uint32_t kUtf8 = 0xFDE9, kInsufficientBuffer = 0x7A;

int32_t FailWith(PPCContext& ctx, u8* base, uint32_t error) {
  G(sub_82182E08, ctx, base, error);
  return 0;
}

// Returns the bytes needed; size 0 only counts. Surrogates are converted one by one.
int32_t Utf16ToUtf8(PPCContext& ctx, u8* base, uint32_t from, int32_t n, uint32_t to, int32_t size) {
  if (n == -1) n = int32_t(Length<2>(base, from)) + 1;
  int32_t count = 0;
  const auto put = [&](uint32_t v) {
    if (++count <= size && to) Store8(base, to++, uint8_t(v));
  };
  for (; n > 0; --n, from += 2) {
    const uint32_t c = Load16(base, from);
    if (c <= 0x7F) {
      put(c);
      continue;
    }
    if (c <= 0x7FF) {
      put(0xC0 | c >> 6);
    } else {
      put(0xE0 | c >> 12);
      put(0x80 | (c >> 6 & 0x3F));
    }
    put(0x80 | (c & 0x3F));
  }
  return size && size < count ? FailWith(ctx, base, kInsufficientBuffer) : count;
}
void Native_Utf16ToUtf8(PPCContext& ctx, u8* base) {
  Ret(ctx, Utf16ToUtf8(ctx, base, ctx.r3.u32, ctx.r4.s32, ctx.r5.u32, ctx.r6.s32));
}

int32_t Utf8ToUtf16(PPCContext& ctx, u8* base, uint32_t from, int32_t n, uint32_t to, int32_t size) {
  constexpr uint32_t kExtra = 0x825CA548, kOffsets = 0x825CA530;  // by lead byte; by extra bytes
  const auto constant = [&](uint32_t i) { return Load32(base, 0x825CA510 + i * 4); };
  if (n == -1) n = int32_t(Length<1>(base, from)) + 1;
  int32_t count = 0, at = 0;
  const auto put = [&](uint32_t v) {
    if (++count > size) return;
    Store16(base, to, uint16_t(v));
    to += 2;
  };
  if (n <= 0) return size && size < count ? FailWith(ctx, base, kInsufficientBuffer) : count;
  do {
    const uint32_t extra = uint16_t(int8_t(Load8(base, kExtra + Load8(base, from + uint32_t(at)))));
    if (at + int32_t(extra) > n) break;
    uint32_t c = 0;
    if (extra <= 5)
      for (uint32_t i = 0; i <= extra; ++i) c = (c << 6) + Load8(base, from + uint32_t(at++));
    c -= Load32(base, kOffsets + extra * 4);
    if (c <= constant(1)) {
      put(c);
    } else if (c > constant(2)) {
      put(constant(0));
    } else {
      c -= constant(4);
      put((c >> constant(3)) + constant(6));
      put((c & constant(5)) + constant(7));
    }
  } while (at < n);
  return size && size < count ? FailWith(ctx, base, kInsufficientBuffer) : count;
}
void Native_Utf8ToUtf16(PPCContext& ctx, u8* base) {
  Ret(ctx, Utf8ToUtf16(ctx, base, ctx.r3.u32, ctx.r4.s32, ctx.r5.u32, ctx.r6.s32));
}

// The shared end of the two conversions: checks sizes and calls the kernel's converter.
template <typename Convert>
int32_t ConvertChecked(PPCContext& ctx, u8* base, int32_t n, int32_t size, Convert convert) {
  if (!size) return n;
  if (n < 0 || size < n) return FailWith(ctx, base, kInsufficientBuffer);
  const uint32_t status = convert();
  return int32_t(status) < 0 ? FailWith(ctx, base, G(__imp__RtlNtStatusToDosError, ctx, base, status)) : n;
}
void Native_WideCharToMultiByte(PPCContext& ctx, u8* base) {
  const uint32_t page = ctx.r3.u32, from = ctx.r5.u32, to = ctx.r7.u32;
  int32_t n = ctx.r6.s32;
  const int32_t size = ctx.r8.s32;
  if (ctx.r10.u32) Store32(base, ctx.r10.u32, 0);
  if (page == kUtf8) return Ret(ctx, Utf16ToUtf8(ctx, base, from, n, to, size));
  if (n == -1) n = int32_t(Length<2>(base, from)) + 1;
  Ret(ctx, ConvertChecked(ctx, base, n, size, [&] {
        return G(__imp__RtlUnicodeToMultiByteN, ctx, base, to, uint32_t(size), 0, from, uint32_t(n) * 2);
      }));
}
void Native_MultiByteToWideChar(PPCContext& ctx, u8* base) {
  const uint32_t page = ctx.r3.u32, from = ctx.r5.u32, to = ctx.r7.u32;
  int32_t n = ctx.r6.s32;
  const int32_t size = ctx.r8.s32;
  if (page == kUtf8) return Ret(ctx, Utf8ToUtf16(ctx, base, from, n, to, size));
  if (n == -1) n = int32_t(Length<1>(base, from)) + 1;
  Ret(ctx, ConvertChecked(ctx, base, n, size, [&] {
        return G(__imp__RtlMultiByteToUnicodeN, ctx, base, to, uint32_t(size) * 2, 0, from, uint32_t(n));
      }));
}

// --- Shader profiles ----------------------------------------------------------------------------

// 49 profiles, sorted by name: name, version, flags.
constexpr uint32_t kProfiles = 0x8201E128, kProfileCount = 49, kFail = 0x80004005;
constexpr uint32_t kVs3Swx = 0x8201DFB4, kVs3Xps = 0x8201DFA8, kVs30 = 0x8201DFC8, kPs30 = 0x8201E068;

// Whether a name is a vertex shader one ending in this.
bool IsVertexProfile(const u8* base, uint32_t name, const char* ending) {
  if (Load8(base, name) != 'v') return false;
  const uint32_t n = Length<1>(base, name);
  return n > 3 && !std::memcmp(base + name + n - 3, ending, 3);
}
void Native_ShaderProfile_IsSwxOrXps(PPCContext& ctx, u8* base) {
  Ret(ctx, IsVertexProfile(base, ctx.r3.u32, "swx") || IsVertexProfile(base, ctx.r3.u32, "xps"));
}
void Native_ShaderProfile_Normalize(PPCContext& ctx, u8* base) {
  const uint32_t name = ctx.r3.u32;
  uint32_t r = name;
  if (IsVertexProfile(base, name, "swx")) r = kVs3Swx;
  else if (IsVertexProfile(base, name, "xps")) r = kVs3Xps;
  else if (!(ctx.r4.u32 & 0x100000)) r = Load8(base, name) == 'v' ? kVs30 : Load8(base, name) == 'p' ? kPs30 : name;
  Ret(ctx, r);
}
void FoundProfile(PPCContext& ctx, u8* base, uint32_t index, uint32_t to) {
  if (to) std::memcpy(base + to, base + kProfiles + index * 12, 12);
  Ret(ctx, 0);
}
void Native_ShaderProfile_FindByName(PPCContext& ctx, u8* base) {
  const uint32_t name = ctx.r3.u32, flags = ctx.r4.u32;
  if (!name) return Ret(ctx, 0x8876086C);  // D3DERR_INVALIDCALL
  uint32_t low = 0, high = kProfileCount;
  while (low < high) {
    const uint32_t middle = (low + high) / 2, entry = kProfiles + middle * 12;
    const int order = std::strcmp(reinterpret_cast<const char*>(base + Load32(base, entry)),
                                  reinterpret_cast<const char*>(base + name));
    if (order < 0) {
      low = middle + 1;
    } else if (order > 0) {
      high = middle;
    } else {
      if ((Load32(base, entry + 8) & flags) != flags) break;
      return FoundProfile(ctx, base, middle, ctx.r5.u32);
    }
  }
  Ret(ctx, kFail);
}
void Native_ShaderProfile_FindByVersion(PPCContext& ctx, u8* base) {
  const uint32_t version = ctx.r3.u32, flags = ctx.r4.u32;
  for (uint32_t i = kProfileCount; i-- > 0;) {
    const uint32_t entry = kProfiles + i * 12;
    if (Load32(base, entry + 4) == version && (Load32(base, entry + 8) & flags) == flags)
      return FoundProfile(ctx, base, i, ctx.r5.u32);
  }
  Ret(ctx, kFail);
}

// ================================================================================================
// Self-test (SF3_NATIVE_CRT=check)
// ================================================================================================
//
// Each case runs a function as the recompiled original and natively from the same registers,
// memory and per-thread data, and compares what both left there (any NaN result matches any other:
// its sign depends on the order in which the host compiler puts the operands). The original's inner calls also
// reach originals, because the hooks do not run natives in this mode. Not in it: the functions with
// outside effects (heap, locks, thread data, start-up and exit lists) and one-line accessors.

struct Rng {
  uint64_t s;
  uint32_t Next() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return uint32_t(s >> 21);
  }
  uint64_t Next64() { return uint64_t(Next()) << 32 | Next(); }
  uint32_t Below(uint32_t n) { return n ? Next() % n : 0; }
  bool Chance(uint32_t percent) { return Below(100) < percent; }
};

using NativeFn = void (*)(PPCContext&, u8*);
enum Result { kNone, kR3, kF1 };

struct Tester {
  PPCContext& ctx;
  u8* base;
  uint32_t region;
  uint32_t size;
  uint32_t ptd;
  Rng rng;
  std::vector<u8> before{}, after{};
  bool last_error = false;  // also compare GetLastError
  int cases = 0, failures = 0;
  std::map<std::string, int> by_name{};

  bool Run(const char* name, GuestFn original, NativeFn native, Result kind, std::string_view note = {}) {
    ++cases;
    const PPCContext args = ctx;
    const uint32_t csr = simde_mm_getcsr();
    u8 ptd_before[0xC4], ptd_after[0xC4];
    std::memcpy(ptd_before, base + ptd, 0xC4);
    before.assign(base + region, base + region + size);
    uint32_t e1 = 0, e2 = 0;
    if (last_error) G(sub_82182E08, ctx, base, 1), ctx = args;
    original(ctx, base);
    const uint64_t r3 = ctx.r3.u64, f1 = ctx.f1.u64;
    if (last_error) e1 = G(sub_82181800, ctx, base), G(sub_82182E08, ctx, base, 1);
    after.assign(base + region, base + region + size);
    std::memcpy(ptd_after, base + ptd, 0xC4);
    std::memcpy(base + region, before.data(), size);
    std::memcpy(base + ptd, ptd_before, 0xC4);
    ctx = args;
    simde_mm_setcsr(csr);
    native(ctx, base);
    const uint64_t n3 = ctx.r3.u64, n1 = ctx.f1.u64;
    if (last_error) e2 = G(sub_82181800, ctx, base);
    ctx = args;
    simde_mm_setcsr(csr);
    const bool same_result = (e1 == e2) && (kind == kNone || (kind == kR3 ? uint32_t(r3) == uint32_t(n3)
                                                               : f1 == n1 || (std::isnan(FromBits(f1)) && std::isnan(FromBits(n1)))));
    const bool same_ptd = !std::memcmp(ptd_after, base + ptd, 0xC4);
    const bool same_memory = !std::memcmp(after.data(), base + region, size);
    const bool same = same_result && same_ptd && same_memory;
    if (!same && (++failures, by_name[name]++ < 4)) {
      uint32_t first = 0;
      while (first < size && after[first] == base[region + first]) ++first;
      REXLOG_WARN("[sf3 crt] self-test: {} differs (case {}): r3 {:X}/{:X}, f1 {:X}/{:X}, memory +{:X}, thread data {}; "
                  "args {:X} {:X} {:X} {:X}, {:X} {:X} {}",
                  name, cases, r3, n3, f1, n1, first, same_ptd ? "same" : "differs", args.r3.u64, args.r4.u64,
                  args.r5.u64, args.r6.u64, args.f1.u64, args.f2.u64, note);
      if (first < size)
        REXLOG_WARN("[sf3 crt]   original '{}', native '{}'", Show(after.data() + (first & ~15u)),
                    Show(base + region + (first & ~15u)));
    }
    return same;
  }
  static std::string Show(const u8* p) {
    std::string s;
    for (int i = 0; i < 48; ++i) s += p[i] >= 32 && p[i] < 127 ? char(p[i]) : '.';
    return s;
  }

  // A double: mostly of a moderate size, also whole numbers, special values and random bits.
  double Double(double range) {
    switch (rng.Below(8)) {
      case 0: return double(int32_t(rng.Below(41)) - 20);
      case 1: return FromBits(rng.Next64());
      case 2: {
        static constexpr double kValues[] = {0.0, -0.0, 1.0, -1.0, 0.5, -0.5, 1e-310, -4.9e-324, 1e300, -1e300, INFINITY, -INFINITY, NAN, 0.1, 9.995, 1e16, 2.5, 4503599627370496.0};
        return kValues[rng.Below(std::size(kValues))];
      }
      default: return (double(rng.Next64() >> 11) * 0x1p-53 * 2 - 1) * range;
    }
  }
  template <int W>
  void Put(uint32_t at, std::string_view s) {
    for (size_t i = 0; i < s.size(); ++i) StoreC<W>(base, at + uint32_t(i) * W, uint8_t(s[i]));
    StoreC<W>(base, at + uint32_t(s.size()) * W, 0);
  }
  std::string Text(uint32_t max, std::string_view from) {
    std::string s;
    for (uint32_t n = rng.Below(max + 1); n; --n) s += from[rng.Below(uint32_t(from.size()))];
    return s;
  }
  std::string Number() {
    std::string s = Text(2, " \t");
    if (rng.Chance(40)) s += rng.Chance(50) ? '-' : '+';
    if (rng.Chance(8)) s += "0x";
    s += Text(rng.Chance(20) ? 30 : 8, "0123456789");
    if (rng.Chance(60)) s += "." + Text(rng.Chance(20) ? 30 : 8, "0123456789");
    if (rng.Chance(50)) {
      s += "eEdDx"[rng.Below(5)];
      if (rng.Chance(50)) s += rng.Chance(50) ? '-' : '+';
      s += Text(rng.Chance(10) ? 6 : 3, "0123456789");
    }
    if (rng.Chance(15)) s += Text(4, "abcxyz.+-e 5");
    return s;
  }
};

// Argument of a conversion, with a format that uses it.
std::string RandomFormat(Tester& t, uint32_t args, uint32_t narrow, uint32_t wide, uint32_t counted, uint32_t count_to,
                         bool wide_output) {
  std::string f;
  uint32_t arg = args;
  const auto put = [&](uint64_t v) {
    Store64(t.base, arg, v);
    arg += 8;
  };
  for (int n = 1 + t.rng.Below(4); n > 0; --n) {
    f += t.Text(4, "ab 1:,");
    if (t.rng.Chance(5)) f += "%%";
    f += '%';
    f += t.Text(3, "-+ #0");
    if (t.rng.Chance(40)) {
      if (t.rng.Chance(20)) {
        f += '*';
        put(uint32_t(int32_t(t.rng.Below(40)) - 20));
      } else {
        f += std::to_string(t.rng.Below(t.rng.Chance(5) ? 300 : 30));
      }
    }
    if (t.rng.Chance(45)) {
      f += '.';
      if (t.rng.Chance(20)) {
        f += '*';
        put(uint32_t(int32_t(t.rng.Below(30)) - 5));
      } else if (t.rng.Chance(85)) {
        f += std::to_string(t.rng.Below(t.rng.Chance(8) ? 600 : 25));
      }
    }
    switch (t.rng.Below(6)) {
      case 0: case 1: {
        f += "eEfgGaA"[t.rng.Below(7)];
        put(Bits(t.Double(t.rng.Chance(50) ? 100.0 : 1e12)));
        break;
      }
      case 2: case 3: {
        static constexpr const char* kSizes[] = {"", "", "", "h", "l", "ll", "I64", "I32", "I", "w"};
        const std::string_view size = kSizes[t.rng.Below(std::size(kSizes))];
        f += size;
        f += "diuxXop"[t.rng.Below(size == "I" ? 6 : 7)];  // %Ip is text, and would shift the arguments
        const uint64_t v = t.rng.Next64();
        put(t.rng.Chance(20) ? 0 : t.rng.Chance(50) ? uint64_t(int64_t(int32_t(v) >> 20)) : v);
        break;
      }
      case 4: {
        static constexpr const char* kSizes[] = {"", "", "", "h", "l", "w"};
        const char* size = kSizes[t.rng.Below(std::size(kSizes))];
        const bool capital = t.rng.Chance(30);
        const bool is_wide = *size == 'h' ? false : *size ? true : capital != wide_output;
        f += size;
        f += capital ? 'S' : 's';
        put(t.rng.Chance(10) ? 0 : is_wide ? wide : narrow);
        break;
      }
      case 5:
        switch (t.rng.Below(8)) {
          case 0: f += 'Z'; put(t.rng.Chance(20) ? 0 : counted); break;
          case 1: f += t.rng.Chance(50) ? "n" : "hn"; put(count_to); break;
          case 2: f += "ykm!"[t.rng.Below(4)]; break;  // not conversions
          default:
            if (t.rng.Chance(40)) f += "hlw"[t.rng.Below(3)];
            f += t.rng.Chance(30) ? 'C' : 'c';
            put(t.rng.Chance(8) ? 0x2460 : 1 + t.rng.Below(255));
        }
    }
  }
  f += t.Text(3, "xyz ");
  if (t.rng.Chance(3)) f += '%';
  return f;
}

// Sort order of the test's records: their first word. Run through the guest's own strcmp-like
// comparison is not possible, so qsort uses the runtime's wcscmp over 2-character keys.
constexpr uint32_t kCompareFn = 0x8220A690;

// A scanf format, the arguments for it and input that mostly fits it. Output goes to slots of 0x40
// bytes at out; a secure format also has buffer sizes.
struct ScanCase {
  std::string format, input;
};
ScanCase RandomScan(Tester& t, uint32_t args, uint32_t out, bool secure) {
  ScanCase r;
  Rng& rng = t.rng;
  const auto arg = [&](uint32_t v) {
    Store32(t.base, args, rng.Next());
    Store32(t.base, args + 4, v);
    args += 8;
  };
  for (int n = 1 + rng.Below(4); n > 0; --n, out += 0x40) {
    if (rng.Chance(30)) {
      const std::string literal = t.Text(3, " ,:a\t");
      r.format += literal;
      r.input += rng.Chance(85) ? literal : t.Text(3, " ,:a");
    }
    if (rng.Chance(6)) {
      r.format += "%%";
      r.input += rng.Chance(80) ? "%" : "x";
    }
    r.format += '%';
    const bool suppress = rng.Chance(12);
    if (suppress) r.format += '*';
    if (rng.Chance(30)) r.format += std::to_string(rng.Below(rng.Chance(15) ? 400 : 9));
    if (!suppress) arg(out);
    if (rng.Chance(40)) r.input += ' ';
    switch (rng.Below(10)) {
      case 0: case 1: case 2: {
        static constexpr const char* kSizes[] = {"", "", "", "h", "l", "ll", "I64", "I32", "I", "w", "L", "hh", "N"};
        r.format += kSizes[rng.Below(std::size(kSizes))];
        r.format += "diouxXp"[rng.Below(7)];
        if (rng.Chance(40)) r.input += "+-"[rng.Below(2)];
        if (rng.Chance(30)) r.input += rng.Chance(50) ? "0x" : "0";
        r.input += t.Text(rng.Chance(20) ? 24 : 7, rng.Chance(50) ? "0123456789" : "0123456789abcdefABCDEF");
        break;
      }
      case 3: case 4: case 5:
        if (rng.Chance(50)) r.format += "lLh"[rng.Below(3)];
        r.format += "eEfgG"[rng.Below(5)];
        r.input += rng.Chance(4) ? std::string(200 + rng.Below(300), '7') + t.Number() : t.Number();
        break;
      case 6: {
        if (!suppress && secure) arg(rng.Chance(8) ? 0 : 1 + rng.Below(14));
        static constexpr const char* kTypes[] = {"s", "S", "hs", "ls", "ws", "c", "C", "hc", "lc"};
        r.format += kTypes[rng.Below(std::size(kTypes))];
        r.input += t.Text(14, "abcXYZ09.,-\x80\xFE");
        break;
      }
      case 7: case 8: {
        if (!suppress && secure) arg(rng.Chance(8) ? 0 : 1 + rng.Below(14));
        static constexpr const char* kSets[] = {"[a-f0-9]", "[^,]", "[]x-]", "[^]a]", "[z-a]", "[-a]", "[a-]", "h[abc]", "l[A-Za-z ]", "[\xA0-\xF0q]"};
        r.format += kSets[rng.Below(std::size(kSets))];
        r.input += t.Text(14, "abcdefxyz0123-],A \xA5");
        break;
      }
      default:
        if (rng.Chance(20)) r.format += "q";  // not a conversion: matches itself
        else r.format += rng.Chance(25) ? "lln" : rng.Chance(30) ? "hn" : "n";
    }
  }
  if (rng.Chance(12)) r.input = t.Text(12, " 0+-.x9ea%");
  if (rng.Chance(5)) r.input.clear();
  return r;
}

void ScanSelfTest(Tester& t) {
  PPCContext& ctx = t.ctx;
  u8* const base = t.base;
  Rng& rng = t.rng;
  const uint32_t R = t.region, format = R, text = R + 0x1000, args = R + 0x3000, file = R + 0x3100, out = R + 0x3200;
  const uint32_t count_output = Load32(base, 0x8263FDB0);
  const auto set = [&](uint64_t a, uint64_t b, uint64_t c, uint64_t d, uint64_t e = 0) {
    ctx.r3.u64 = a;
    ctx.r4.u64 = b;
    ctx.r5.u64 = c;
    ctx.r6.u64 = d;
    ctx.r7.u64 = e;
  };
  const auto run = [&]<int W>(const char* name, bool secure, uint32_t core, GuestFn original, NativeFn native) {
    std::memset(base + R, 0, 0x3100);
    for (uint32_t i = 0; i < 0x1000; i += 4) Store32(base, file + i, 0xCDCDCDCD);
    const ScanCase c = RandomScan(t, args, out, secure);
    t.Put<W>(format, c.format);
    t.Put<W>(text, c.input);
    if (W == 2 && rng.Chance(10) && !c.input.empty()) Store16(base, text + 2 * rng.Below(uint32_t(c.input.size())), uint16_t(0x100 + rng.Below(0xFE00)));
    // %n needs permission: the value is the security cookie with its lowest bit set.
    Store32(base, 0x8263FDB0, rng.Chance(50) ? Load32(base, 0x825CA3D0) | 1 : count_output);
    const uint32_t length = uint32_t(c.input.size()) * W;
    Store32(base, file, text);
    Store32(base, file + 4, length);
    Store32(base, file + 8, text);
    Store32(base, file + 0xC, 0x49);
    const std::string note = c.format + "' on '" + c.input.substr(0, 60);
    set(file, format, 0, args);
    t.Run(name, original, native, kR3, note);
    Store32(base, 0x8263FDB0, count_output);
    if (rng.Chance(25)) {
      set(core, rng.Chance(97) ? text : text, rng.Chance(95) ? format : 0, 0, args);
      if constexpr (W == 1) t.Run("vscan_fn", __imp__sub_8220DE28, Native_vscan_fn, kR3, note);
      else t.Run("vwscan_fn", __imp__sub_8220FF78, Native_vwscan_fn, kR3, note);
      if (std::count(c.format.begin(), c.format.end(), '%') <= 2) {
        set(text, format, Load64(base, args), Load64(base, args + 8), Load64(base, args + 16));
        ctx.r8.u64 = Load64(base, args + 24);
        ctx.r9.u64 = Load64(base, args + 32);
        ctx.r10.u64 = Load64(base, args + 40);
        if constexpr (W == 1) t.Run("sscanf", __imp__sub_8220DEE8, Native_sscanf, kR3, note);
        else if (secure) t.Run("swscanf_s", __imp__sub_82210090, Native_swscanf_s, kR3, note);
        else t.Run("swscanf", __imp__sub_82210030, Native_swscanf, kR3, note);
      }
    }
    // Single characters, anywhere in the string.
    const uint32_t units = length / W, at = rng.Below(units + 1);
    Store32(base, file, text + at * W);
    Store32(base, file + 4, rng.Chance(20) ? 0 : (units - at) * W);
    Store32(base, file + 0xC, rng.Chance(80) ? 0x49 : 0x40 | (rng.Next() & 0x93));
    Store32(base, file + 0x18, rng.Below(4));
    const uint32_t before = at ? LoadC<W>(base, text + (at - 1) * W) : LoadC<W>(base, text);
    set(rng.Chance(10) ? ~0ull : rng.Chance(80) ? before : rng.Below(0x200), file, 0, 0);
    if constexpr (W == 1) {
      t.Run("ungetc_nolock", __imp__sub_82220DC8, Native_ungetc_nolock, kR3);
    } else {
      t.Run("ungetwc_nolock", __imp__sub_82221B10, Native_ungetwc_nolock, kR3);
      set(file, 0, 0, 0);
      t.Run("fgetwc_nolock", __imp__sub_822218A0, Native_fgetwc_nolock, kR3);
    }
  };
  for (int i = 0; i < 12000; ++i) {
    run.template operator()<1>("input_l", false, kInputL, __imp__sub_82216EB8, Native_input_l);
    run.template operator()<2>("winput_l", false, kWInputL, __imp__sub_8221A488, Native_winput_l);
    run.template operator()<2>("winput_s_l", true, kWInputSL, __imp__sub_8221B570, Native_winput_s_l);
  }
  for (int i = 0; i < 200; ++i) {  // without growing: new blocks would not be at the same address
    Store32(base, R, 10);
    Store32(base, R + 4, R + 0x100);
    set(rng.Below(10), R, R + 4, R + 0x100, R + 8);
    t.Run("check_float_string", __imp__sub_82216E18, Native_check_float_string, kR3);
    t.Run("wcheck_float_string", __imp__sub_8221B4C8, Native_wcheck_float_string, kR3);
  }
}

void RuntimeSelfTest(Tester& t) {
  PPCContext& ctx = t.ctx;
  u8* const base = t.base;
  Rng& rng = t.rng;
  const uint32_t R = t.region;
  const auto set = [&](uint64_t a, uint64_t b = 0, uint64_t c = 0, uint64_t d = 0, uint64_t e = 0, uint64_t f = 0) {
    ctx.r3.u64 = a;
    ctx.r4.u64 = b;
    ctx.r5.u64 = c;
    ctx.r6.u64 = d;
    ctx.r7.u64 = e;
    ctx.r8.u64 = f;
    ctx.r10.u64 = 0;
  };
#define SF3_TEST(name, address, kind) t.Run(#name, __imp__sub_##address, Native_##name, kind)
  for (int i = 0; i < 2000; ++i) {
    set(rng.Below(rng.Chance(80) ? 0x100 : 0x10000), rng.Next()); SF3_TEST(chvalidator, 82215228, kR3);
    t.Put<1>(R, t.Text(20, "abc/\\.\xFE"));
    set(R, "abc/z"[rng.Below(6)]); SF3_TEST(mbsrchr, 82219898, kR3);
    set(rng.Next()); SF3_TEST(errcode, 82216938, kR3);
    set(uint64_t(int64_t(rng.Below(8)) - 2)); SF3_TEST(set_errno_from_matherr, 822168F0, kNone);
    set(0); SF3_TEST(getfpscr, 82216DE4, kR3);
    set(0); SF3_TEST(fpreset, 8220D9D8, kR3);
    set(0); SF3_TEST(clrfp, 82216D90, kR3);
    set(rng.Chance(10) ? 0 : R); SF3_TEST(get_fmode, 82221838, kR3);
    set(R, rng.Next(), rng.Next(), rng.Next(), rng.Next()); SF3_TEST(SetRect, 822239D0, kR3);
  }

  // Blocks of memory. The results of the copies are only their memory, except the first one's.
  for (uint32_t i = 0; i < 0x4000; i += 4) Store32(base, R + i, rng.Next());
  const uint32_t to = R + 0x4000;
  for (int i = 0; i < 1500; ++i) {
    const uint32_t size = rng.Below(rng.Chance(30) ? 0x1800 : 0x300);
    set(to + 0x80 * rng.Below(16), rng.Chance(30) ? 0 : rng.Next(), size); SF3_TEST(XMemSet, 82222FF0, kR3);
    set(to + rng.Below(0x800), R + rng.Below(0x800), size); SF3_TEST(XMemCpyStreaming, 822230E8, kR3);
    const uint32_t blocks = (1 + rng.Below(rng.Chance(30) ? 40 : 6)) * 0x80, dst = to + 0x80 * rng.Below(16);
    const uint32_t src = R + 0x10 * rng.Below(0x80), loose = R + rng.Below(0x800);
    set(dst, src, blocks); SF3_TEST(XMemCpyStreaming_Variant1, 82223E50, kNone);
    set(dst, loose, blocks); SF3_TEST(XMemCpyStreaming_Variant2, 82224174, kNone);
    set(dst, src, blocks); SF3_TEST(XMemCpyStreaming_Variant3, 82224640, kNone);
    set(dst, loose, blocks); SF3_TEST(XMemCpyStreaming_Variant4, 822249D0, kNone);
    set(dst, loose, blocks); SF3_TEST(XMemCpyStreaming_Variant5, 82224EF0, kNone);
  }

  // Text: sizes around what is needed, and lengths with and without the terminator.
  t.last_error = true;
  const auto around = [&](uint32_t n) -> int64_t { return rng.Chance(25) ? 0 : int64_t(rng.Below(n * 2 + 2)); };
  for (int i = 0; i < 6000; ++i) {
    std::memset(base + R, 0, 0x800);
    const uint32_t n = rng.Below(16), out = R + 0x400;
    for (uint32_t k = 0; k < n; ++k)
      Store16(base, R + k * 2, uint16_t(1 + (rng.Chance(40) ? rng.Below(0x7F) : rng.Chance(50) ? rng.Below(0x900) : rng.Below(0xFFFF))));
    const int64_t count = rng.Chance(40) ? -1 : int64_t(rng.Below(n + 2));
    const uint32_t target = rng.Chance(5) ? 0 : out;
    set(R, count, target, around(n * 3)); SF3_TEST(Utf16ToUtf8, 82225050, kR3);
    set(rng.Chance(50) ? 0xFDE9 : rng.Below(3), 0, R, count, out, around(n * 2));
    ctx.r10.u64 = rng.Chance(50) ? R + 0x300 : 0;
    SF3_TEST(WideCharToMultiByte, 82223A30, kR3);
    // Bytes: encoded characters, with some damage.
    std::string s;
    for (uint32_t k = 0; k < n; ++k) {
      const uint32_t c = 1 + (rng.Chance(40) ? rng.Below(0x7F) : rng.Chance(50) ? rng.Below(0xFFFF) : rng.Below(0x150000));
      if (c < 0x80) s += char(c);
      else if (c < 0x800) s += char(0xC0 | c >> 6);
      else if (c < 0x10000) (s += char(0xE0 | c >> 12)) += char(0x80 | (c >> 6 & 0x3F));
      else ((s += char(0xF0 | (c >> 18 & 7))) += char(0x80 | (c >> 12 & 0x3F))) += char(0x80 | (c >> 6 & 0x3F));
      if (c >= 0x80) s += char(0x80 | (c & 0x3F));
      if (rng.Chance(4)) s += char(1 + rng.Below(255));
    }
    std::memset(base + R, 0, 0x100);
    t.Put<1>(R, s);
    const uint32_t bytes = uint32_t(s.size());
    const int64_t length = rng.Chance(40) ? -1 : int64_t(rng.Below(bytes + 2));
    set(R, length, out, around(bytes)); SF3_TEST(Utf8ToUtf16, 82225238, kR3);
    set(rng.Chance(50) ? 0xFDE9 : rng.Below(3), 0, R, length, out, around(bytes)); SF3_TEST(MultiByteToWideChar, 82223BA0, kR3);
  }
  t.last_error = false;

  // Shader profiles: every name in the table, damaged ones, and random versions.
  for (int i = 0; i < 4000; ++i) {
    const uint32_t entry = kProfiles + 12 * rng.Below(kProfileCount);
    std::string name = reinterpret_cast<const char*>(base + Load32(base, entry));
    if (rng.Chance(15)) name = "vs_3_" + std::string(rng.Chance(50) ? "swx" : "xps");
    if (rng.Chance(20)) name += t.Text(2, "0_xs");
    if (rng.Chance(10) && !name.empty()) name[rng.Below(uint32_t(name.size()))] = "vpx0_"[rng.Below(5)];
    t.Put<1>(R, name);
    const uint32_t flags = rng.Chance(60) ? 0 : rng.Chance(60) ? Load32(base, entry + 8) : 1u << rng.Below(32);
    const uint32_t result = rng.Chance(85) ? R + 0x100 : 0;
    set(R); SF3_TEST(ShaderProfile_IsSwxOrXps, 82226728, kR3);
    set(R, flags); SF3_TEST(ShaderProfile_Normalize, 822267D0, kR3);
    set(rng.Chance(98) ? R : 0, flags, result); SF3_TEST(ShaderProfile_FindByName, 822268B8, kR3);
    set(rng.Chance(90) ? Load32(base, entry + 4) : rng.Next(), flags, result);
    SF3_TEST(ShaderProfile_FindByVersion, 82226998, kR3);
  }
#undef SF3_TEST
}

void CrtSelfTest(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  const uint32_t saved_csr = simde_mm_getcsr();
  Frame frame(ctx, base, 0x200);
  constexpr uint32_t kSize = 0x8000;
  const uint32_t raw = Malloc(ctx, base, kSize + 0x100);
  if (!raw) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  std::memset(base + R, 0, kSize);
  const uint32_t ptd = GetPtd(ctx, base);
  u8 saved_ptd[0xC4];
  std::memcpy(saved_ptd, base + ptd, 0xC4);
  // Invalid arguments are part of the test: send their report to an empty function.
  const uint32_t handler = Load32(base, 0x82654BE0), count_output = Load32(base, 0x8263FDB0);
  Store32(base, 0x82654BE0, 0x8221211C);
  ctx.fpscr.DisableFlushMode();
  const char* seed_env = std::getenv("SF3_CRT_TEST_SEED");
  Tester t{ctx, base, R, kSize, ptd, Rng{seed_env ? std::strtoull(seed_env, nullptr, 0) | 1 : 0x5EED5EEDull}};
  Rng& rng = t.rng;
  const int kRounds = 2000;
#define SF3_TEST(name, address, kind) t.Run(#name, __imp__sub_##address, Native_##name, kind)

  // Math.
  const struct {
    const char* name;
    GuestFn original;
    NativeFn native;
    Result kind;
    double range;
  } kMath[] = {
#define SF3_M(name, address, kind, range) {#name, __imp__sub_##address, Native_##name, kind, range}
      SF3_M(sin, 8220A460, kF1, 100.0),       SF3_M(cos, 8220A540, kF1, 100.0),
      SF3_M(tan, 8220B7D8, kF1, 100.0),       SF3_M(atan, 8220B5C0, kF1, 10.0),
      SF3_M(atan2, 8220B6A8, kF1, 10.0),      SF3_M(asin, 8220B9D0, kF1, 1.0),
      SF3_M(acos, 8220BA98, kF1, 1.0),        SF3_M(asincos, 8220B8D8, kF1, 1.0),
      SF3_M(log, 8220E2C0, kF1, 1000.0),      SF3_M(log10, 8220E450, kF1, 1000.0),
      SF3_M(exp, 8220F7B0, kF1, 720.0),       SF3_M(pow, 8220D098, kF1, 30.0),
      SF3_M(ldexp, 8220D618, kF1, 100.0),     SF3_M(floor, 8220B580, kF1, 1000.0),
      SF3_M(ceil, 8220B540, kF1, 1000.0),     SF3_M(frnd, 8221A440, kF1, 1000.0),
      SF3_M(set_exp, 822132A8, kF1, 100.0),   SF3_M(add_exp, 822132E8, kF1, 100.0),
      SF3_M(copysign, 822160E8, kF1, 100.0),  SF3_M(chgsign, 82216120, kF1, 100.0),
      SF3_M(get_exp, 822132D0, kR3, 100.0),   SF3_M(sptype, 82213320, kR3, 100.0),
      SF3_M(d_inttype, 8220CEA0, kR3, 100.0), SF3_M(finite, 82216150, kR3, 100.0),
      SF3_M(isnan, 82216170, kR3, 100.0),     SF3_M(fpclass, 822161B8, kR3, 100.0),
      SF3_M(ultod, 8220D590, kF1, 1.0),       SF3_M(abstract_cw, 8220D7F0, kR3, 1.0),
#undef SF3_M
  };
  for (const auto& m : kMath) {
    for (int i = 0; i < kRounds; ++i) {
      ctx.r3.u64 = rng.Chance(50) ? rng.Next64() : rng.Next64() >> rng.Below(64);
      ctx.r4.s64 = rng.Chance(80) ? int32_t(rng.Below(200)) - 100 : int32_t(rng.Next()) >> rng.Below(22);
      if (m.native == Native_asincos) ctx.r4.u64 = rng.Below(2);
      ctx.f1.f64 = t.Double(m.range);
      ctx.f2.f64 = t.Double(m.range);
      t.Run(m.name, m.original, m.native, m.kind);
    }
  }
  for (int i = 0; i < kRounds; ++i) {
    ctx.r4.u64 = R;
    ctx.f1.f64 = t.Double(700.0);
    if (std::fabs(ctx.f1.f64) < 1e9) SF3_TEST(exphlp, 8220F890, kF1);
    SF3_TEST(decomp, 822133A8, kF1);
    ctx.r5.u64 = R + 8;
    ctx.f2.f64 = t.Double(2.0);
    SF3_TEST(powhlp, 8220CF10, kR3);
  }

  // Character classes: every byte, and random wide characters.
  for (uint32_t i = 0; i < 0x10000; i += i < 0x400 ? 1 : 7) {
    const auto with = [&](uint64_t r4 = 0) {
      ctx.r3.u64 = i;
      ctx.r4.u64 = r4;
    };
    if (i < 0x100) {
      with(); SF3_TEST(isalpha, 8220E220, kR3);
      with(); SF3_TEST(isdigit, 8220E240, kR3);
      with(); SF3_TEST(isxdigit, 8220E260, kR3);
      with(); SF3_TEST(isspace, 8220E280, kR3);
      with(); SF3_TEST(isalnum, 8220E2A0, kR3);
      with(); SF3_TEST(isleadbyte, 8221E9F0, kR3);
      with(); SF3_TEST(tolower, 8221E028, kR3);
    }
    const uint32_t mask = rng.Next() & 0xFFFF;
    with(mask); SF3_TEST(isctype_l, 82214770, kR3);
    with(mask); SF3_TEST(iswctype, 822151E0, kR3);
    with(); SF3_TEST(towlower, 82216058, kR3);
    with(); SF3_TEST(wchartodigit, 8221FB50, kR3);
  }

  // Strings. Small alphabets, so that matches and repeats happen.
  const uint32_t A = R + 0x100, B = R + 0x500, C = R + 0x900;
  for (int i = 0; i < kRounds; ++i) {
    const std::string a = t.Text(30, "abAB ,.z\x81"), b = t.Text(i % 2 ? 4 : 30, "abAB ,.z");
    const auto fill = [&] {
      for (uint32_t k = 0; k < 0xC00; k += 4) Store32(base, R + k, 0xCCCCCCCC);
    };
    const uint32_t size = rng.Below(40), odd = rng.Below(4);
    const uint32_t to = rng.Chance(4) ? 0 : A + odd, from = rng.Chance(4) ? 0 : B + rng.Below(4);
    const auto args = [&](uint64_t r3, uint64_t r4, uint64_t r5 = 0, uint64_t r6 = 0, uint64_t r7 = 0) {
      ctx.r3.u64 = r3;
      ctx.r4.u64 = r4;
      ctx.r5.u64 = r5;
      ctx.r6.u64 = r6;
      ctx.r7.u64 = r7;
    };
    fill();
    t.Put<1>(A + odd, a);
    if (from) t.Put<1>(from, b);
    args(to, size, from); SF3_TEST(strcpy_s, 8220F3A0, kR3);
    args(to, size, from); SF3_TEST(strcat_s, 82219610, kR3);
    args(to, size, from, rng.Below(40)); SF3_TEST(memcpy_s, 8220F618, kR3);
    args(to, size, from, rng.Below(40)); SF3_TEST(memmove_s, 8220F6F0, kR3);
    args(A + odd, A + rng.Below(60), rng.Below(60)); SF3_TEST(memcpy_words, 8220AD98, kR3);
    t.Put<1>(A + odd, a);
    args(to, 0); SF3_TEST(strupr, 82211148, kR3);
    args(to, 0); SF3_TEST(strlwr, 822111D8, kR3);
    t.Put<1>(A, a);
    t.Put<1>(B, t.Text(3, "bB ,"));
    args(A, B); SF3_TEST(strcspn, 8220C460, kR3);
    args(A, B); SF3_TEST(strtok, 8220FA30, kR3);
    args(0, B); SF3_TEST(strtok, 8220FA30, kR3);
    args(rng.Chance(4) ? 0 : A, rng.Chance(8) ? ~0ull : B, 0);
    if (ctx.r4.u32 == ~0u) ctx.r4.u64 = B;
    args(rng.Chance(20) ? 0 : C, rng.Chance(4) ? 0 : A, rng.Below(40)); SF3_TEST(mbstowcs_l_helper, 8220C378, kR3);
    args(C, A, rng.Below(40)); SF3_TEST(mbstowcs, 8220C450, kR3);
    args(rng.Chance(20) ? 0 : C, rng.Chance(10) ? 0 : A, rng.Below(3)); SF3_TEST(mbtowc_l, 8221FB08, kR3);
    fill();
    t.Put<2>(A, a);
    t.Put<2>(B, i % 3 ? a : b);
    if (rng.Chance(10)) Store16(base, A + 2 * rng.Below(6), 0x3042);
    Store16(base, A + 60, 0);
    args(rng.Chance(4) ? 0 : A, B); SF3_TEST(wcsicmp, 8220C840, kR3);
    args(rng.Chance(20) ? 0 : C, rng.Chance(4) ? 0 : A, rng.Below(40)); SF3_TEST(wcstombs_l, 8220FB58, kR3);
    args(C, A, rng.Below(40)); SF3_TEST(wcstombs, 8220FE28, kR3);
    args(rng.Chance(20) ? 0 : R, rng.Chance(10) ? 0 : C, rng.Below(40), A, rng.Chance(30) ? 0xFFFFFFFFu : rng.Below(40));
    SF3_TEST(wcstombs_s_l, 8220FE30, kR3);
    SF3_TEST(wcstombs_s, 8220FF70, kR3);
    args(rng.Chance(20) ? 0 : R, rng.Chance(20) ? 0 : C, rng.Below(6), rng.Below(0x140)); SF3_TEST(wctomb_s_l, 8221E8C8, kR3);
    SF3_TEST(wctomb_s, 8221E9E8, kR3);
    t.Put<2>(B, t.Text(3, "bB ,"));
    args(A, B); SF3_TEST(wcstok, 8220BBB0, kR3);
    args(0, B); SF3_TEST(wcstok, 8220BBB0, kR3);

    // Integers to text.
    fill();
    const uint64_t v = rng.Next64() >> rng.Below(64);
    const uint32_t radix = rng.Chance(60) ? 10 : rng.Below(40), room = rng.Chance(50) ? 70 : rng.Below(20);
    const uint64_t v32 = uint64_t(int64_t(int32_t(rng.Chance(50) ? v : 0 - v)));
    const uint64_t v64 = rng.Chance(50) ? v : 0 - v;
    args(v32, to, room, radix, rng.Below(2)); SF3_TEST(xtow_s, 8220C510, kR3);
    SF3_TEST(xtoa_s, 82219720, kR3);
    SF3_TEST(itow_s, 8220C680, kR3);
    SF3_TEST(ultow_s, 8220C6A0, kR3);
    SF3_TEST(ultoa_s, 82219890, kR3);
    args(v64, to, room, radix, rng.Below(2)); SF3_TEST(x64tow_s, 8220C6A8, kR3);
    SF3_TEST(i64tow_s, 8220C820, kR3);

    // Text to integers.
    std::string n = t.Text(2, " \t\n");
    if (rng.Chance(40)) n += rng.Chance(50) ? '-' : '+';
    if (rng.Chance(30)) n += rng.Chance(50) ? "0x" : "0";
    n += t.Text(12, rng.Chance(60) ? "0123456789" : "0123456789abcdefXz");
    const uint32_t end = rng.Chance(50) ? 0 : R, base_arg = rng.Chance(50) ? 10 : rng.Chance(50) ? 0 : rng.Below(38);
    t.Put<1>(B, n);
    args(rng.Chance(3) ? 0 : B, end, base_arg); SF3_TEST(strtol, 82214348, kR3);
    SF3_TEST(strtoul, 82214368, kR3);
    SF3_TEST(atoi, 8220B1F0, kR3);
    args(kLocale, B, end, base_arg, rng.Below(2)); SF3_TEST(strtol_l, 82214058, kR3);
    t.Put<2>(B, n);
    if (rng.Chance(20)) Store16(base, B + 2 * rng.Below(6), 0xFF10 + rng.Below(10));
    args(B, end, base_arg); SF3_TEST(wcstol, 82214628, kR3);
    SF3_TEST(wtoi, 8220B200, kR3);
    args(kLocale, B, end, base_arg, rng.Below(2)); SF3_TEST(wcstol_l, 82214388, kR3);
    args(rng.Next(), 0); SF3_TEST(srand, 8220A620, kNone);
    SF3_TEST(rand, 8220A650, kR3);
    args(rng.Below(0x200), 0); SF3_TEST(get_errno_from_oserr, 82212F88, kR3);
    SF3_TEST(dosmaperr, 82213060, kNone);
  }

  // Text to floating point.
  for (int i = 0; i < kRounds * 4; ++i) {
    const std::string n = t.Number();
    const auto args = [&](uint64_t r3, uint64_t r4, uint64_t r5 = 0) {
      ctx.r3.u64 = r3;
      ctx.r4.u64 = r4;
      ctx.r5.u64 = r5;
      ctx.r6.u64 = ctx.r7.u64 = 0;
      ctx.r8.u64 = kLocale;
    };
    t.Put<1>(B, n);
    args(B, 0); t.Run("atof", __imp__sub_8220B538, Native_atof, kF1, n);
    args(R, B); t.Run("fltin2", __imp__sub_822146B8, Native_fltin2, kR3, n);
    args(R, B, kLocale); t.Run("atodbl_l", __imp__sub_8221E040, Native_atodbl_l, kR3, n);
    args(R, B, kLocale); t.Run("atoflt_l", __imp__sub_8221E0E8, Native_atoflt_l, kR3, n);
    args(rng.Below(2), R, B); t.Run("fassign", __imp__sub_82211440, Native_fassign, kNone, n);
    args(rng.Below(2), R, B); ctx.r6.u64 = kLocale;
    t.Run("fassign_l", __imp__sub_822113E0, Native_fassign_l, kNone, n);
    const auto strg = [&] {
      args(R, R + 0x20, B);
      ctx.r6.u64 = rng.Below(2);
      ctx.r7.s64 = rng.Chance(70) ? 0 : int32_t(rng.Below(20)) - 10;
      ctx.r8.s64 = rng.Chance(70) ? 0 : int32_t(rng.Below(20)) - 10;
      ctx.r9.u64 = rng.Below(2);
      ctx.r10.u64 = kLocale;
    };
    strg(); t.Run("strgtold12_l", __imp__sub_822147A0, Native_strgtold12_l, kR3, n);
    t.Put<2>(B, n);
    args(B, 0); t.Run("wtof", __imp__sub_8220BBA8, Native_wtof, kF1, n);
    args(R, B); t.Run("wfltin2", __imp__sub_82215128, Native_wfltin2, kR3, n);
    strg(); t.Run("wstrgtold12_l", __imp__sub_82215260, Native_wstrgtold12_l, kR3, n);
    // Working-format values: random mantissas with exponents around both formats' limits.
    Store16(base, R, uint16_t((rng.Chance(80) ? 0x3FFF + int32_t(rng.Below(2400)) - 1200 : 0x3FFF + int32_t(rng.Below(320)) - 160) |
                              (rng.Below(2) << 15)));
    for (int k = 1; k <= 5; ++k) Store16(base, R + 2 * k, rng.Chance(20) ? (rng.Chance(50) ? 0 : 0xFFFF) : uint16_t(rng.Next()));
    Store16(base, R + 2, Load16(base, R + 2) | 0x8000);
    if (rng.Chance(2)) std::memset(base + R, 0, 12);
    args(R, R + 0x10); SF3_TEST(ld12tod, 8221FD40, kR3);
    args(R, R + 0x10); SF3_TEST(ld12tof, 82220438, kR3);
    const uint32_t digits = 1 + rng.Below(24);
    for (uint32_t k = 0; k < digits; ++k) Store8(base, R + 0x40 + k, uint8_t(k ? rng.Below(10) : 1 + rng.Below(9)));
    args(R + 0x40, digits, R); SF3_TEST(mtold12, 82220B30, kNone);
  }

  // Floating point to text.
  for (int i = 0; i < kRounds * 4; ++i) {
    for (uint32_t k = 0; k < 0x300; k += 4) Store32(base, R + k, 0xCCCCCCCC);
    const double v = t.Double(rng.Chance(50) ? 100.0 : 1e15);
    const uint32_t P = R + 0x400;
    Store64(base, P, Bits(v));
    const int32_t places = rng.Chance(90) ? int32_t(rng.Below(20)) : int32_t(rng.Below(60)) - 3;
    const uint32_t size = rng.Chance(80) ? 0x200 : rng.Below(40), upper = rng.Below(2);
    const auto args = [&](uint64_t r6, uint64_t r7 = 0, uint64_t r8 = 0) {
      ctx.r3.u64 = P;
      ctx.r4.u64 = R;
      ctx.r5.u64 = size;
      ctx.r6.u64 = r6;
      ctx.r7.u64 = r7;
      ctx.r8.u64 = r8;
      ctx.r9.u64 = 0;
    };
    const std::string note = std::to_string(v);
    const uint64_t p64 = uint64_t(int64_t(places));
    // %f of a huge number needs its whole length.
    const bool fits = size == 0x200 && std::fabs(v) < 1e300;
    args(p64, upper); t.Run("cftoe_l", __imp__sub_822116D0, Native_cftoe_l, kR3, note);
    args(p64, upper); t.Run("cftoa_l", __imp__sub_822117E8, Native_cftoa_l, kR3, note);
    if (fits || std::fabs(v) < 1e15) {
      args(p64); t.Run("cftof_l", __imp__sub_82211DF8, Native_cftof_l, kR3, note);
    }
    if (places > 0) {
      args(p64, upper); t.Run("cftog_l", __imp__sub_82211EE0, Native_cftog_l, kR3, note);
    }
    if (fits && places > 0) {
      args("eEfgGaA"[rng.Below(7)], p64, upper); t.Run("cfltcvt_l", __imp__sub_82212030, Native_cfltcvt_l, kR3, note);
      args("eEfgGaA"[rng.Below(7)], p64, upper); t.Run("cfltcvt", __imp__sub_82212080, Native_cfltcvt, kR3, note);
    }
    ctx.r3.u64 = P; SF3_TEST(positive, 822113C0, kR3);
    ctx.r3.u64 = R; ctx.r4.u64 = P; SF3_TEST(dtold, 8221E318, kNone);
    ctx.r3.u64 = Bits(v); ctx.r4.u64 = R; ctx.r5.u64 = R + 0x20; ctx.r6.u64 = 0x16;
    t.Run("fltout2", __imp__sub_8221E3F8, Native_fltout2, kR3, note);
    uint16_t top;
    uint64_t mantissa;
    ToLongDouble(Bits(v), &top, &mantissa);
    ctx.r3.u64 = uint64_t(top) << 48 | mantissa >> 16;
    ctx.r4.u64 = mantissa << 48;
    ctx.r5.u64 = rng.Below(24);
    ctx.r6.u64 = rng.Below(2);
    ctx.r7.u64 = R;
    t.Run("I10_OUTPUT", __imp__sub_82221FC8, Native_I10_OUTPUT, kR3, note);
    // Text clean-up, on what %e and %f make.
    if (std::isfinite(v) && std::fabs(v) < 1e15) {
      char text[128];
      std::snprintf(text, sizeof text, rng.Chance(50) ? "%.*e" : "%.*f", int(rng.Below(8)), v);
      t.Put<1>(R, text);
      ctx.r3.u64 = R; t.Run("forcdecpt", __imp__sub_82211448, Native_forcdecpt, kNone, text);
      ctx.r3.u64 = R; ctx.r4.u64 = 0; t.Run("forcdecpt_l", __imp__sub_82211268, Native_forcdecpt_l, kNone, text);
      ctx.r3.u64 = R; t.Run("cropzeros", __imp__sub_82211450, Native_cropzeros, kNone, text);
      ctx.r3.u64 = R; ctx.r4.u64 = 0; t.Run("cropzeros_l", __imp__sub_82211308, Native_cropzeros_l, kNone, text);
    }
    // Rounding digits into a buffer.
    Store32(base, P + 4, rng.Below(30));
    Store32(base, P + 0xC, P + 0x20);
    t.Put<1>(P + 0x20, std::string(1, char('1' + rng.Below(9))) + t.Text(16, "0123456789999"));
    ctx.r3.u64 = R; ctx.r4.u64 = rng.Below(40); ctx.r5.u64 = uint64_t(int64_t(int32_t(rng.Below(22)) - 2)); ctx.r6.u64 = P;
    SF3_TEST(fptostr, 8221E190, kR3);
  }

  // printf, each way in.
  const uint32_t args = R + 0x4000, format = R + 0x4100, narrow = R + 0x4400, wide = R + 0x4500, counted = R + 0x4600;
  Store32(base, 0x8263FDB0, Load32(base, 0x825CA3D0) | 1);  // allow %n
  for (int i = 0; i < kRounds * 6; ++i) {
    const bool wide_output = i % 3 == 2;
    for (uint32_t k = 0; k < 0x3000; k += 4) Store32(base, R + k, 0xCCCCCCCC);
    t.Put<1>(narrow, t.Text(20, "Spectral Force"));
    t.Put<2>(wide, t.Text(20, "Wide Text 3"));
    if (rng.Chance(5)) Store16(base, wide, 0x3042);
    Store16(base, counted, uint16_t(rng.Below(8) * 2));
    Store32(base, counted + 4, wide);
    const std::string f = RandomFormat(t, args, narrow, wide, counted, R + 0x4700, wide_output);
    if (wide_output) t.Put<2>(format, f);
    else t.Put<1>(format, f);
    const uint32_t size = rng.Chance(60) ? 0x1000 : rng.Below(60), to = R + 0x10;
    const auto set = [&](uint64_t r3, uint64_t r4, uint64_t r5, uint64_t r6, uint64_t r7 = 0, uint64_t r8 = 0) {
      ctx.r3.u64 = r3;
      ctx.r4.u64 = r4;
      ctx.r5.u64 = r5;
      ctx.r6.u64 = r6;
      ctx.r7.u64 = r7;
      ctx.r8.u64 = r8;
    };
    if (wide_output) {
      set(to, format, 0, args); t.Run("vswprintf_l", __imp__sub_8220A6D8, Native_vswprintf_l, kR3, f);
      set(to, format, args, 0); t.Run("vswprintf", __imp__sub_8220A7D0, Native_vswprintf, kR3, f);
      set(to, size, format, 0, args); t.Run("vsnwprintf_l", __imp__sub_8221F9C8, Native_vsnwprintf_l, kR3, f);
      set(to, size, format, args); t.Run("vsnwprintf", __imp__sub_8221FAF8, Native_vsnwprintf, kR3, f);
    } else {
      set(to, size, format, 0, args); t.Run("vsnprintf_l", __imp__sub_8220DD28, Native_vsnprintf_l, kR3, f);
      set(to, size, format, args); t.Run("vsnprintf", __imp__sub_8220DE18, Native_vsnprintf, kR3, f);
      if (size) {
        set(to, size, format, 0, args); t.Run("vsprintf_s_l", __imp__sub_822131E8, Native_vsprintf_s_l, kR3, f);
        set(to, size, format, args); t.Run("vsprintf_s", __imp__sub_82213298, Native_vsprintf_s, kR3, f);
        set(i % 2 ? 0x8221EB50 : 0x82212330, to, size, format, 0, args);
        t.Run("vsnprintf_helper", __imp__sub_822130D0, Native_vsnprintf_helper, kR3, f);
      }
      set(to, format, Load64(base, args), Load64(base, args + 8), Load64(base, args + 16), Load64(base, args + 24));
      ctx.r9.u64 = Load64(base, args + 32);
      ctx.r10.u64 = Load64(base, args + 40);
      // Six arguments go in registers; the rest would come from the stack.
      if (std::count(f.begin(), f.end(), '%') + std::count(f.begin(), f.end(), '*') <= 6)
        t.Run("sprintf", __imp__sub_82209E00, Native_sprintf, kR3, f);
    }
    // The stream writers and cores, on a string stream.
    const uint32_t stream = R + 0x4800, count_at = R + 0x4840;
    const auto string_stream = [&] {
      Store32(base, stream, to);
      Store32(base, stream + 4, 0x2000);
      Store32(base, stream + 8, rng.Chance(10) ? 0 : to);
      Store32(base, stream + 0xC, 0x42);
      Store32(base, count_at, rng.Below(10));
    };
    string_stream();
    if (wide_output) {
      set(stream, format, 0, args); t.Run("woutput_l", __imp__sub_82213508, Native_woutput_l, kR3, f);
      set(0x41 + rng.Below(500), stream, count_at, 0); SF3_TEST(write_wchar, 822134A0, kNone);
      Store32(base, stream + 8, to);
      set(0x41 + rng.Below(500), stream, 0, 0); SF3_TEST(fputwc_nolock, 8221F6E0, kR3);
    } else {
      set(stream, format, 0, args); t.Run("output_l", __imp__sub_82212330, Native_output_l, kR3, f);
      set(stream, format, 0, args); t.Run("output_s_l", __imp__sub_8221EB50, Native_output_s_l, kR3, f);
      set(0x41 + rng.Below(50), stream, count_at, 0); SF3_TEST(write_char, 8221EA20, kNone);
      set(narrow, rng.Below(20), stream, count_at); SF3_TEST(write_string, 8221EAB8, kNone);
    }
  }
  Store32(base, 0x8263FDB0, count_output);

  // qsort: records of a short wide key and a serial number, with many equal keys.
  for (int i = 0; i < kRounds / 4; ++i) {
    const uint32_t size = 6 + 2 * rng.Below(8), count = rng.Below(i % 4 ? 30 : 300), keys = 1 + rng.Below(60);
    for (uint32_t k = 0; k < count; ++k) {
      Store16(base, R + k * size, uint16_t(0x41 + rng.Below(keys)));
      Store16(base, R + k * size + 2, 0);
      for (uint32_t j = 4; j < size; j += 2) Store16(base, R + k * size + j, uint16_t(k + j));
    }
    ctx.r3.u64 = R;
    ctx.r4.u64 = count;
    ctx.r5.u64 = size;
    ctx.r6.u64 = kCompareFn;
    SF3_TEST(qsort, 8220AE40, kNone);
  }

  ScanSelfTest(t);
  RuntimeSelfTest(t);
#undef SF3_TEST

  Store32(base, 0x82654BE0, handler);
  std::memcpy(base + ptd, saved_ptd, 0xC4);
  Free(ctx, base, raw);
  REXLOG_INFO("[sf3 crt] self-test: {} cases, {} differ", t.cases, t.failures);
  ctx = saved;
  simde_mm_setcsr(saved_csr);
}

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_CRT");
    const std::string_view v = value ? value : "";
    return v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
  }();
  return mode;
}

void MaybeSelfTest(std::string_view name, PPCContext& ctx, u8* base) {
  static std::atomic_flag done;
  if (GetMode() == Mode::kCheck && name == "sprintf" && !done.test_and_set()) CrtSelfTest(ctx, base);
}

}  // namespace

// Logs the first call of each native function, to show which ones a session reached.
#define SF3_CRTRT(name, symbol)                                                         \
  REX_HOOK_RAW(symbol) {                                                                \
    /* a check elsewhere records the calls with an effect it must not repeat (sf3_journal.h) */ \
    if constexpr (std::string_view(#symbol) == "sub_8220A650" ||                          \
                  std::string_view(#symbol) == "sub_8220A620" ||                          \
                  std::string_view(#symbol) == "sub_8220BCC8") {                          \
      if (::sf3::Journaling()) [[unlikely]]                                               \
        return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);          \
    }                                                                                     \
    static const bool native = GetMode() == Mode::kNative;                              \
    if (!native) {                                                                      \
      MaybeSelfTest(#name, ctx, base);                                                  \
      return __imp__##symbol(ctx, base);                                                \
    }                                                                                   \
    static std::atomic_flag called;                                                     \
    if (!called.test(std::memory_order_relaxed) && !called.test_and_set())              \
      REXLOG_INFO("[sf3 crt] first call: " #name);                                      \
    Native_##name(ctx, base);                                                           \
  }
#include "sites/retail/crt_runtime_sites.h"

#endif  // SF3_RETAIL
