// Native C++ versions of the Xbox system library (XAPI) functions at 82181000..82187000, retail
// build. Addresses and names are in src/sites/retail/xapi_sites.h.
//
// Most of these are thin layers over the kernel: they build the kernel's argument structures on the
// same stack frame offsets as the original, call the same import, and turn an NTSTATUS into a
// Win32 error with RtlNtStatusToDosError. A few are the game's own code or D3D code that the
// linker placed in this range. The heap allocator itself is in sf3_heap.cpp.
//
// SF3_NATIVE_XAPI selects:
//   native (default)  the native versions run.
//   off               the recompiled originals run.
//   check             the originals run, and on the first ReadFile a self-test runs every function
//                     that only computes or writes memory (memset, string compare, the D3D state
//                     setters, the scissor packet writer, HeapSize, ...) both ways on generated
//                     inputs and compares the results. The rest call the kernel and cannot run twice.

#ifdef SF3_RETAIL

#include <atomic>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "sf3_guest.h"
#include "sf3_journal.h"
#include "sf3_saves.h"

// Imports (ReXGlue's implementations).
#define SF3_IMPORT(name) extern "C" void __imp__##name(PPCContext& __restrict, u8*);
SF3_IMPORT(XGetVideoMode)
SF3_IMPORT(XamInputGetCapabilities)
SF3_IMPORT(XamInputGetState)
SF3_IMPORT(XamShowSigninUI)
SF3_IMPORT(XamShowDeviceSelectorUI)
SF3_IMPORT(XamShowMessageBoxUI)
SF3_IMPORT(Refresh)
SF3_IMPORT(XamContentCreateEx)
SF3_IMPORT(XamContentDelete)
SF3_IMPORT(XamContentClose)
SF3_IMPORT(XamContentSetThumbnail)
SF3_IMPORT(XamContentGetCreator)
SF3_IMPORT(XamContentCreateEnumerator)
SF3_IMPORT(XamContentGetDeviceState)
SF3_IMPORT(XamContentGetDeviceData)
SF3_IMPORT(XMsgStartIORequest)
SF3_IMPORT(XamEnumerate)
SF3_IMPORT(XamUserGetName)
SF3_IMPORT(XamUserGetSigninState)
SF3_IMPORT(XamNotifyCreateListener)
SF3_IMPORT(XGetGameRegion)
SF3_IMPORT(XamShowMessageBoxUIEx)
SF3_IMPORT(XGetLanguage)
SF3_IMPORT(XGetAVPack)
SF3_IMPORT(XamLoaderTerminateTitle)
SF3_IMPORT(XamGetExecutionId)
SF3_IMPORT(vswprintf)
SF3_IMPORT(NtClose)
SF3_IMPORT(NtSetInformationFile)
SF3_IMPORT(NtOpenFile)
SF3_IMPORT(RtlInitAnsiString)
SF3_IMPORT(FscSetCacheElementCount)
SF3_IMPORT(NtSetEvent)
SF3_IMPORT(NtClearEvent)
SF3_IMPORT(NtCreateEvent)
SF3_IMPORT(NtWaitForMultipleObjectsEx)
SF3_IMPORT(MmAllocatePhysicalMemoryEx)
SF3_IMPORT(MmQueryAllocationSize)
SF3_IMPORT(MmFreePhysicalMemory)
SF3_IMPORT(MmQueryAddressProtect)
SF3_IMPORT(NtWaitForSingleObjectEx)
SF3_IMPORT(NtWriteFile)
SF3_IMPORT(ExGetXConfigSetting)
SF3_IMPORT(XexCheckExecutablePrivilege)
SF3_IMPORT(DbgPrint)
SF3_IMPORT(RtlNtStatusToDosError)
SF3_IMPORT(KeDelayExecutionThread)
SF3_IMPORT(ExCreateThread)
SF3_IMPORT(ObDereferenceObject)
SF3_IMPORT(KeSetBasePriorityThread)
SF3_IMPORT(ObReferenceObjectByHandle)
SF3_IMPORT(NtSuspendThread)
SF3_IMPORT(KeSetAffinityThread)
SF3_IMPORT(RtlLeaveCriticalSection)
SF3_IMPORT(RtlEnterCriticalSection)
SF3_IMPORT(RtlImageXexHeaderField)
SF3_IMPORT(HalReturnToFirmware)
SF3_IMPORT(ExTerminateThread)
SF3_IMPORT(NtFreeVirtualMemory)
SF3_IMPORT(KeBugCheckEx)
SF3_IMPORT(KeGetCurrentProcessType)
#undef SF3_IMPORT

// The originals of the replaced functions, and the guest functions the native code calls.
#define SF3_XAPI(name, symbol)                                   \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#define SF3_XAPI_CALLS(name, symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/xapi_sites.h"
#undef SF3_XAPI
#undef SF3_XAPI_CALLS

extern "C" void sub_822233C8(PPCContext& __restrict, u8*);  // XMemAlloc
extern "C" void sub_82223460(PPCContext& __restrict, u8*);  // XMemFree

namespace {

using namespace sf3;

// --- Constants and globals ------------------------------------------------------------------------

constexpr uint32_t kStatusPending = 0x103;
constexpr uint32_t kStatusAlerted = 0x101;
constexpr uint32_t kStatusUserApc = 0xC0;
constexpr uint32_t kStatusEndOfFile = 0xC0000011;
constexpr uint32_t kStatusInvalidParameter = 0xC000000D;
constexpr uint32_t kStatusObjectNameCollision = 0xC0000035;
constexpr uint32_t kStatusFileIsADirectory = 0xC00000BA;
constexpr uint32_t kStatusObjectNameExists = 0x40000000;
constexpr uint32_t kWaitTimeout = 0x102;
constexpr uint32_t kErrorFileNotFoundPath = 3;   // ERROR_PATH_NOT_FOUND
constexpr uint32_t kErrorAccessDenied = 5;
constexpr uint32_t kErrorInvalidHandle = 6;
constexpr uint32_t kErrorNotEnoughMemory = 8;
constexpr uint32_t kErrorFileExists = 0x50;
constexpr uint32_t kErrorInvalidParameter = 0x57;
constexpr uint32_t kErrorAlreadyExists = 0xB7;
constexpr uint32_t kErrorIoIncomplete = 0x3E4;
constexpr uint32_t kErrorIoPending = 0x3E5;
constexpr uint32_t kErrorFunctionFailed = 0x65B;

constexpr uint32_t kXgiApp = 0xFB;  // the XAM app that takes achievements and contexts

// Kernel data imports (the loader fills these in).
constexpr uint32_t kXboxProcessInfo = 0x820008C0;     // +0x10: the tick count (KeTimeStampBundle)
constexpr uint32_t kLoadedCommandLine = 0x82000778;   // the command line string
constexpr uint32_t kDebugMonitorData = 0x8200077C;    // points to the debugger's callbacks, or 0
constexpr uint32_t kLoadedImage = 0x82000768;         // points to the title's image
constexpr uint32_t kExThreadObjectType = 0x82000788;

// XAPI's data.
constexpr uint32_t kFileFunctions = 0x825C0BB8;       // table of the file system calls (NtClose...)
constexpr uint32_t kThreadNotifyLock = 0x825C0BEC;
constexpr uint32_t kThreadNotifyList = 0x825C0C08;
constexpr uint32_t kCompareTable = 0x825C0C10;        // 256 character weights
constexpr uint32_t kCompareResults = 0x825C1010;      // result for each comparison state
constexpr uint32_t kProcessHeap = 0x826505B0;
constexpr uint32_t kTopLevelFilter = 0x826505B8;
constexpr uint32_t kStringTable = 0x82006F10;         // counted UTF-16 strings, one after another
constexpr uint32_t kThreadStartup = 0x821834A0;       // XapiThreadStartup, given to ExCreateThread
constexpr uint32_t kFpInit = 0x8201C120;              // _FPinit, or 0
constexpr uint32_t kInitTermXapiBegin = 0x825C0000, kInitTermXapiEnd = 0x825C000C;
constexpr uint32_t kInitTermCBegin = 0x825C00B8, kInitTermCEnd = 0x825C00C4;
constexpr uint32_t kInitTermCppBegin = 0x825C0010, kInitTermCppEnd = 0x825C00B4;
constexpr uint32_t kNoPhysicalLargePages = 0x825E2844;
constexpr uint32_t kHaveCommandLine = 0x825E284C;
constexpr uint32_t kStartupMarks = 0x82654BF0;        // two words xstart sets to -1

// The game's globals.
constexpr uint32_t kRichPresenceManager = 0x825E283C;
constexpr uint32_t kGameAllocator = 0x825C8DB0;       // {alloc(size, flags, file, line), free(p)}
constexpr uint32_t kRichPresenceFile = 0x82006DFC;    // ".\_d3d9\RichPresenceManager..." path
constexpr uint32_t kD3DDevice = 0x825E86D8;
constexpr uint32_t kVideoDefaults = 0x825C0B28;       // 0x1C bytes, then 0x1C more
constexpr uint32_t kVideoTail = 0x825C0B74;           // 5 words
constexpr uint32_t kReturnValueFormat = 0x82007980;   // "[XAPI RETURN VALUE] %d\n"

uint64_t Imp(GuestFn fn, PPCContext& ctx, u8* base, uint64_t r3, uint64_t r4 = 0, uint64_t r5 = 0,
             uint64_t r6 = 0, uint64_t r7 = 0, uint64_t r8 = 0) {
  return Call(fn, ctx, base, r3, r4, r5, r6, r7, r8);
}

// Calls the guest function at a guest address (a function pointer the game or kernel stored).
uint64_t CallAt(uint32_t address, PPCContext& ctx, u8* base) {
  rex::ppc::ResolveFunction(address)(ctx, base);
  return ctx.r3.u64;
}

GuestFn FileFunction(u8* base, uint32_t offset) {
  return rex::ppc::ResolveFunction(Load32(base, Load32(base, kFileFunctions) + offset));
}

bool Failed(uint32_t status) { return int32_t(status) < 0; }

void CopyGuest(u8* base, uint32_t dst, uint32_t src, uint32_t n) {
  std::memcpy(base + dst, base + src, n);
}

// --- Thread error state ---------------------------------------------------------------------------
// r13 points to the processor control block: +0x100 the current thread, +0x150 nonzero at DPC
// level (no thread error then). The thread keeps its Win32 error at +0x160.

void SetError(PPCContext& ctx, u8* base, uint32_t error) {
  const uint32_t pcr = ctx.r13.u32;
  if (Load32(base, pcr + 0x150) != 0) return;
  Store32(base, Load32(base, pcr + 0x100) + 0x160, error);
}

uint32_t GetError(PPCContext& ctx, u8* base) {
  const uint32_t pcr = ctx.r13.u32;
  if (Load32(base, pcr + 0x150) != 0) return 0;
  return Load32(base, Load32(base, pcr + 0x100) + 0x160);
}

// XapiSetLastNtError: the Win32 error for an NTSTATUS becomes the thread's error. Returns it.
uint32_t SetNtError(PPCContext& ctx, u8* base, uint32_t status) {
  const uint32_t error = uint32_t(Imp(__imp__RtlNtStatusToDosError, ctx, base, status));
  SetError(ctx, base, error);
  ctx.r3.u64 = error;
  return error;
}

void Return(PPCContext& ctx, uint64_t value) { ctx.r3.u64 = value; }

// --- Waits ----------------------------------------------------------------------------------------

// BaseFormatTimeOut: milliseconds to a relative NT time at `out`; INFINITE gives no timeout (0).
uint32_t FormatTimeOut(u8* base, uint32_t out, uint32_t milliseconds) {
  if (int32_t(milliseconds) == -1) return 0;
  Store64(base, out, uint64_t(milliseconds) * uint64_t(-10000));
  return out;
}

uint32_t WaitSingle(PPCContext& ctx, u8* base, uint32_t handle, uint32_t milliseconds,
                    uint32_t alertable) {
  Frame frame(ctx, base, 0x80);
  const uint32_t timeout = FormatTimeOut(base, frame.At(0x50), milliseconds);
  uint32_t status;
  do {
    status = uint32_t(
        Imp(__imp__NtWaitForSingleObjectEx, ctx, base, handle, 1, alertable & 0xFF, timeout));
    if (Failed(status)) {
      SetNtError(ctx, base, status);
      return 0xFFFFFFFF;
    }
  } while (alertable != 0 && status == kStatusAlerted);
  return status;
}

uint32_t WaitMultiple(PPCContext& ctx, u8* base, uint32_t count, uint32_t handles, uint32_t wait_all,
                      uint32_t milliseconds, uint32_t alertable) {
  Frame frame(ctx, base, 0x190);
  if (count > 0x40) {
    SetNtError(ctx, base, kStatusInvalidParameter);
    return 0xFFFFFFFF;
  }
  CopyGuest(base, frame.At(0x60), handles, count * 4);
  const uint32_t timeout = FormatTimeOut(base, frame.At(0x50), milliseconds);
  const uint32_t wait_type = wait_all == 0 ? 1 : 0;  // WaitAny : WaitAll
  uint32_t status;
  do {
    status = uint32_t(Imp(__imp__NtWaitForMultipleObjectsEx, ctx, base, int64_t(int8_t(count)),
                          frame.At(0x60), wait_type, 1, alertable & 0xFF, timeout));
    if (Failed(status)) {
      SetNtError(ctx, base, status);
      return 0xFFFFFFFF;
    }
  } while (alertable != 0 && status == kStatusAlerted);
  return status;
}

// --- The game's code at the start of the range ----------------------------------------------------

void Native_Sf3_LoadTileTexture(PPCContext& ctx, u8* base) {
  const uint32_t obj = ctx.r3.u32, index = ctx.r4.u32, arg = ctx.r5.u32;
  Frame frame(ctx, base, 0xB0);
  if (index >= 2) return Return(ctx, 0);
  const uint32_t slot = obj + 0xF10 + index * 4;
  auto recount = [&] {
    Store32(base, obj + 0xF18, 0);
    for (uint32_t i = 0; i < 2; ++i)
      if (Load32(base, obj + 0xF10 + i * 4) != 0)
        Store32(base, obj + 0xF18, Load32(base, obj + 0xF18) + 1);
  };
  if (Load32(base, slot) != 0) {
    Call(sub_82194B68, ctx, base, Load32(base, slot));  // D3DResource_Release
    Store32(base, slot, 0);
  }
  Store32(base, frame.At(0x7C), slot);
  Store32(base, frame.At(0x74), 0);
  Store32(base, frame.At(0x6C), 0);
  Store32(base, frame.At(0x64), 0);
  Store32(base, frame.At(0x5C), 0xFFFFFFFF);
  Store32(base, frame.At(0x54), 0xFFFFFFFF);
  ctx.r9.u64 = 0x18280186;
  ctx.r10.u64 = 1;
  ctx.r3.u64 = Load32(base, kD3DDevice);
  ctx.r4.u64 = arg;
  ctx.r5.u64 = 0x180;
  ctx.r6.u64 = 0x80;
  ctx.r7.u64 = 1;
  ctx.r8.u64 = 0;
  sub_821ACA40(ctx, base);
  if (ctx.r3.s32 < 0) {
    Store32(base, slot, 0);
    recount();
    return Return(ctx, 0);
  }
  if (Call(sub_82181A78, ctx, base, Load32(base, slot), 0) != 0) {  // XamRefresh_Wrapper
    Call(sub_82194B68, ctx, base, Load32(base, slot));
    Store32(base, slot, 0);
    recount();
    return Return(ctx, 0);
  }
  recount();
  Store32(base, obj + 0xF1C, index);
  Return(ctx, 1);
}

void Native_RichPresence_ClearOtherUsers(PPCContext& ctx, u8* base) {
  const uint32_t obj = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t channel = 1; channel < 4; ++channel) {
    Call(sub_8217FDB8, ctx, base, Load32(base, obj), channel, 2, 3);
    Call(sub_8217FDC8, ctx, base, Load32(base, obj), channel, 0);
  }
}

void SetPresenceMode(PPCContext& ctx, u8* base, uint32_t mode) {
  const uint32_t obj = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t manager = uint32_t(Call(sub_8217E160, ctx, base, 0));  // Sf3Audio_GetManager
  Store32(base, obj, manager);
  Call(sub_8217FDB8, ctx, base, manager, Load32(base, manager + 4), 2, mode);
  const uint32_t again = Load32(base, obj);
  Call(sub_8217FDC8, ctx, base, again, Load32(base, again + 4), 0);
  Call(sub_82181290, ctx, base, obj);
}
void Native_RichPresence_SetMode0(PPCContext& ctx, u8* base) { SetPresenceMode(ctx, base, 0); }
void Native_RichPresence_SetMode1(PPCContext& ctx, u8* base) { SetPresenceMode(ctx, base, 1); }
void Native_RichPresence_SetMode2(PPCContext& ctx, u8* base) { SetPresenceMode(ctx, base, 2); }

void Native_RichPresenceManager_Destroy(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  const uint32_t manager = Load32(base, kRichPresenceManager);
  if (manager == 0) return Return(ctx, 0);
  ctx.r3.u64 = manager;
  CallAt(Load32(base, kGameAllocator + 4), ctx, base);
  Store32(base, kRichPresenceManager, 0);
}

void Native_RichPresenceManager_Create(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  const uint32_t manager = Load32(base, kRichPresenceManager);
  if (manager != 0) return Return(ctx, manager);
  ctx.r3.u64 = 4;
  ctx.r4.u64 = 0;
  ctx.r5.u64 = kRichPresenceFile;
  ctx.r6.u64 = 0x45;
  Store32(base, kRichPresenceManager, uint32_t(CallAt(Load32(base, kGameAllocator), ctx, base)));
}

void Native_Sf3VideoSettings_Init(PPCContext& ctx, u8* base) {
  const uint32_t obj = ctx.r3.u32;
  Store32(base, obj, 1);
  Store32(base, obj + 4, 0xFFFFFFFF);
  CopyGuest(base, obj + 8, kVideoDefaults, 0x1C);
  CopyGuest(base, obj + 0x24, kVideoDefaults + 0x1C, 0x1C);
  for (uint32_t offset = 0x40; offset <= 0x50; offset += 4) Store32(base, obj + offset, 0);
  Return(ctx, obj + 0x24);  // memcpy's result, left in r3
}

// Reads the language (its result is not used), copies the settings at +8 to +0x24, asks for the
// video mode into a buffer it then drops, and resets the five words at +0x40.
void Native_Sf3VideoSettings_Update(PPCContext& ctx, u8* base) {
  const uint32_t obj = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  Call(sub_82182578, ctx, base, obj);  // XGetLanguage
  Store32(base, obj + 4, Load32(base, obj));
  CopyGuest(base, obj + 0x24, obj + 8, 0x1C);
  std::memset(base + frame.At(0x50), 0, 0x30);
  Imp(__imp__XGetVideoMode, ctx, base, frame.At(0x50));
  for (uint32_t i = 0; i < 5; ++i) Store32(base, obj + 0x40 + i * 4, Load32(base, kVideoTail + i * 4));
}

// --- Process, memory, input, events ---------------------------------------------------------------

void Native_GetTickCount(PPCContext& ctx, u8* base) {
  Return(ctx, Load32(base, Load32(base, kXboxProcessInfo) + 0x10));
}

// swprintf(buffer, format, ...): homes the variable arguments r5..r10 in the caller's parameter
// area and passes vswprintf a pointer to them.
void Native_swprintf(PPCContext& ctx, u8* base) {
  const uint32_t caller = ctx.r1.u32;
  Store64(base, caller + 0x20, ctx.r5.u64);
  Store64(base, caller + 0x28, ctx.r6.u64);
  Store64(base, caller + 0x30, ctx.r7.u64);
  Store64(base, caller + 0x38, ctx.r8.u64);
  Store64(base, caller + 0x40, ctx.r9.u64);
  Store64(base, caller + 0x48, ctx.r10.u64);
  Frame frame(ctx, base, 0x60);
  Store32(base, frame.At(0x50), frame.At(0x80));
  ctx.r5.u64 = frame.At(0x80);
  __imp__vswprintf(ctx, base);
}

void Native_XInputGetCapabilities(PPCContext& ctx, u8* base) { __imp__XamInputGetCapabilities(ctx, base); }

void Native_XInputGetState(PPCContext& ctx, u8* base) {
  ctx.r5.u64 = ctx.r4.u64;
  ctx.r4.u64 = 1;
  __imp__XamInputGetState(ctx, base);
}

// The cache holds 4 KB elements.
void Native_XSetFileCacheSize(PPCContext& ctx, u8* base) {
  const uint32_t bytes = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t elements = (bytes >> 12) + ((bytes & 0xFFF) != 0 ? 1 : 0);
  const uint32_t status = uint32_t(Imp(__imp__FscSetCacheElementCount, ctx, base, 0, elements));
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    return Return(ctx, 0);
  }
  Return(ctx, 1);
}

void Native_GetCurrentThreadId(PPCContext& ctx, u8* base) {
  Return(ctx, Load32(base, Load32(base, ctx.r13.u32 + 0x100) + 0x14C));
}

// TRUE, or FALSE with the thread error set from the status.
void ReturnStatus(PPCContext& ctx, u8* base, uint32_t status) {
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    return Return(ctx, 0);
  }
  Return(ctx, 1);
}

void Native_SetEvent(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  ReturnStatus(ctx, base, uint32_t(Imp(__imp__NtSetEvent, ctx, base, ctx.r3.u32, 0)));
}

void Native_ResetEvent(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  ReturnStatus(ctx, base, uint32_t(Imp(__imp__NtClearEvent, ctx, base, ctx.r3.u32)));
}

void Native_WaitForSingleObject(PPCContext& ctx, u8* base) {
  Return(ctx, WaitSingle(ctx, base, ctx.r3.u32, ctx.r4.u32, 0));
}

void Native_CloseHandle(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  FileFunction(base, 4)(ctx, base);  // NtClose, with the caller's registers
  ReturnStatus(ctx, base, ctx.r3.u32);
}

// XapiCreateThread(attributes, stack size, start, parameter, flags, processor, thread id out):
// starts the thread at XapiThreadStartup(start, parameter), suspended if CREATE_SUSPENDED (4),
// on the given processor unless it is -1.
void Native_XapiCreateThread(PPCContext& ctx, u8* base) {
  const uint32_t start = ctx.r5.u32, parameter = ctx.r6.u32, flags = ctx.r7.u32;
  const uint32_t processor = ctx.r8.u32, thread_id = ctx.r9.u32;
  Frame frame(ctx, base, 0x60);
  uint32_t create_flags = (flags >> 2) & 1;
  if (int32_t(processor) != -1) {
    const uint32_t shift = processor & 0x3F;
    create_flags |= (shift < 32 ? 1u << shift : 0u) << 24;
  }
  ctx.r3.u64 = frame.At(0x50);
  ctx.r5.u64 = thread_id;
  ctx.r6.u64 = kThreadStartup;
  ctx.r7.u64 = start;
  ctx.r8.u64 = parameter;
  ctx.r9.u64 = create_flags;
  __imp__ExCreateThread(ctx, base);  // r4 (stack size) and r10 as the caller left them
  if (ctx.r3.s32 < 0) {
    SetNtError(ctx, base, ctx.r3.u32);
    return Return(ctx, 0);
  }
  Return(ctx, Load32(base, frame.At(0x50)));
}

void Native_CreateThread(PPCContext& ctx, u8* base) {
  ctx.r9.u64 = ctx.r8.u64;
  ctx.r8.u64 = 0xFFFFFFFFFFFFFFFFull;
  Native_XapiCreateThread(ctx, base);
}

// BaseFormatObjectAttributes(attributes, string, name): a named object under BaseNamedObjects (-4)
// with OBJ_OPENIF.
uint32_t FormatObjectAttributes(PPCContext& ctx, u8* base, uint32_t attributes, uint32_t string,
                                uint32_t name) {
  Frame frame(ctx, base, 0x70);
  Imp(__imp__RtlInitAnsiString, ctx, base, string, name);
  Store32(base, attributes + 4, string);
  Store32(base, attributes, 0xFFFFFFFC);
  Store32(base, attributes + 8, 0x80);
  return attributes;
}

void Native_BaseFormatObjectAttributes(PPCContext& ctx, u8* base) {
  Return(ctx, FormatObjectAttributes(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32));
}

void Native_CreateEventA(PPCContext& ctx, u8* base) {
  const uint32_t manual_reset = ctx.r4.u32, initial_state = ctx.r5.u32, name = ctx.r6.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t attributes =
      name != 0 ? FormatObjectAttributes(ctx, base, frame.At(0x60), frame.At(0x58), name) : 0;
  const uint32_t type = manual_reset == 0 ? 1 : 0;  // SynchronizationEvent : NotificationEvent
  const uint32_t status = uint32_t(Imp(__imp__NtCreateEvent, ctx, base, frame.At(0x50), attributes,
                                       type, initial_state & 0xFF));
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    return Return(ctx, 0);
  }
  SetError(ctx, base, status == kStatusObjectNameExists ? kErrorAlreadyExists : 0);
  Return(ctx, Load32(base, frame.At(0x50)));
}

void Native_GetLastError(PPCContext& ctx, u8* base) { Return(ctx, GetError(ctx, base)); }
void Native_GetLastError_Thunk(PPCContext& ctx, u8* base) { Native_GetLastError(ctx, base); }

void Native_WaitForMultipleObjectsEx(PPCContext& ctx, u8* base) {
  Return(ctx, WaitMultiple(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32));
}

void Native_WaitForMultipleObjects(PPCContext& ctx, u8* base) {
  Return(ctx, WaitMultiple(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, 0));
}

// The protection loses bit 0x20000000 when large physical pages are off.
uint32_t PhysicalProtect(u8* base, uint32_t protect) {
  return Load32(base, kNoPhysicalLargePages) != 0 ? protect & ~0x20000000u : protect;
}

uint32_t ReturnPhysical(PPCContext& ctx, u8* base, uint32_t address) {
  if (address == 0) SetError(ctx, base, kErrorNotEnoughMemory);
  return address;
}

// XPhysicalAlloc(size, address, alignment, protect): anywhere when address is MAXULONG_PTR, else
// exactly [address, address + size).
void Native_XPhysicalAlloc(PPCContext& ctx, u8* base) {
  const uint32_t size = ctx.r3.u32, address = ctx.r4.u32;
  uint32_t alignment = ctx.r5.u32;
  const uint32_t protect = PhysicalProtect(base, ctx.r6.u32);
  Frame frame(ctx, base, 0x60);
  uint32_t low = 0, high = 0xFFFFFFFF;
  if (int32_t(address) != -1) {
    low = address;
    high = size + address - 1;
    alignment = 0;
  }
  const uint32_t result = uint32_t(
      Imp(__imp__MmAllocatePhysicalMemoryEx, ctx, base, 0, size, protect, low, high, alignment));
  Return(ctx, ReturnPhysical(ctx, base, result));
}

void Native_XPhysicalAllocEx(PPCContext& ctx, u8* base) {
  const uint32_t size = ctx.r3.u32, low = ctx.r4.u32, high = ctx.r5.u32, alignment = ctx.r6.u32;
  const uint32_t protect = PhysicalProtect(base, ctx.r7.u32);
  Frame frame(ctx, base, 0x60);
  const uint32_t result = uint32_t(
      Imp(__imp__MmAllocatePhysicalMemoryEx, ctx, base, 0, size, protect, low, high, alignment));
  Return(ctx, ReturnPhysical(ctx, base, result));
}

void Native_XPhysicalSize(PPCContext& ctx, u8* base) { __imp__MmQueryAllocationSize(ctx, base); }

void Native_XPhysicalFree(PPCContext& ctx, u8* base) {
  ctx.r4.u64 = ctx.r3.u64;
  ctx.r3.u64 = 0;
  __imp__MmFreePhysicalMemory(ctx, base);
}

void Native_XQueryMemoryProtect(PPCContext& ctx, u8* base) { __imp__MmQueryAddressProtect(ctx, base); }

// --- System UI, content, users --------------------------------------------------------------------

void Native_XShowSigninUI(PPCContext& ctx, u8* base) { __imp__XamShowSigninUI(ctx, base); }
void Native_XShowDeviceSelectorUI(PPCContext& ctx, u8* base) {
  __imp__XamShowDeviceSelectorUI(ctx, base);
}

// Passes its nine arguments on: the ninth is on the stack, so it moves into this frame.
void Native_XShowMessageBoxUI(PPCContext& ctx, u8* base) {
  const uint32_t caller = ctx.r1.u32;
  Frame frame(ctx, base, 0x60);
  Store32(base, frame.At(0x54), Load32(base, caller + 0x54));
  __imp__XamShowMessageBoxUI(ctx, base);
}

// Fills the tile description the XAM call takes from a D3D texture header.
void Native_XapiTileDescFromTexture(PPCContext& ctx, u8* base) {
  const uint32_t desc = ctx.r3.u32, texture = ctx.r4.u32;
  const uint32_t word = Load32(base, texture);
  uint32_t format = 0x30000 | (std::rotl(word, 4) & 0xFF00) | Load8(base, texture + 7);
  if (word & 0x00100000) format |= 0x01000000;
  if (word & 0x40000000) format |= 0x02000000;
  if (word & 0x00200000) format |= 0x40000000;
  Store32(base, desc, format);
  Store32(base, desc + 4, 0);
  Store32(base, desc + 8, 0xFFFF0000);
  Store32(base, desc + 0xC, 0xFFFF0000);
  CopyGuest(base, desc + 0x10, texture + 0x1C, 0x18);
  Return(ctx, desc + 0x10);
}

// Locks the texture, has XAM write into it (import 0x1D7, "Refresh" in ReXGlue's table), unlocks.
// Without a texture it passes XAM no buffer.
void Native_XamRefresh_Wrapper(PPCContext& ctx, u8* base) {
  const uint32_t texture = ctx.r3.u32, arg = ctx.r4.u32;
  Frame frame(ctx, base, 0xA0);
  if (texture == 0) {
    Return(ctx, Imp(__imp__Refresh, ctx, base, 0, 0, arg));
    return;
  }
  Call(sub_821971F0, ctx, base, texture, 0, frame.At(0x50), 0, 0);  // D3DTexture_LockRect
  Call(sub_82181A10, ctx, base, frame.At(0x60), texture);          // XapiTileDescFromTexture
  const uint64_t result =
      Imp(__imp__Refresh, ctx, base, frame.At(0x60), Load32(base, frame.At(0x54)), arg);
  Call(sub_82195748, ctx, base, texture, 0);  // D3DTexture_UnlockRect
  Return(ctx, result);
}

// XContentCreateEx(user, root, data, flags, disposition, license, cache size, content size,
// overlapped): checks the arguments, adds a flag for type-1 content, and passes them on.
void Native_XContentCreateEx(PPCContext& ctx, u8* base) {
  const uint32_t data = ctx.r5.u32;
  uint32_t flags = ctx.r6.u32;
  const uint32_t caller = ctx.r1.u32;
  Frame frame(ctx, base, 0x70);
  if (data == 0 || Load32(base, data) == 0 || (flags & 0x90) == 0x90)
    return Return(ctx, kErrorInvalidParameter);
  const uint32_t type = Load32(base, data + 4);
  if (type == 1 && (flags & 0x80) == 0) flags |= 0x10;
  if (type == 1) sf3::saves::BackupBeforeWrite(flags);  // saved games: keep the last versions
  if ((type & 0xFFFFFF00) != 0 && (flags & 0xF) != 3) return Return(ctx, kErrorInvalidParameter);
  ctx.r6.u64 = (ctx.r6.u64 & ~0xFFFFFFFFull) | flags;
  Store32(base, frame.At(0x54), Load32(base, caller + 0x54));
  __imp__XamContentCreateEx(ctx, base);
}

void Native_XContentDelete(PPCContext& ctx, u8* base) { __imp__XamContentDelete(ctx, base); }
void Native_XContentClose(PPCContext& ctx, u8* base) { __imp__XamContentClose(ctx, base); }
void Native_XContentSetThumbnail(PPCContext& ctx, u8* base) { __imp__XamContentSetThumbnail(ctx, base); }
void Native_XContentGetCreator(PPCContext& ctx, u8* base) { __imp__XamContentGetCreator(ctx, base); }
void Native_XContentCreateEnumerator(PPCContext& ctx, u8* base) {
  __imp__XamContentCreateEnumerator(ctx, base);
}
void Native_XContentGetDeviceState(PPCContext& ctx, u8* base) {
  __imp__XamContentGetDeviceState(ctx, base);
}
void Native_XContentGetDeviceData(PPCContext& ctx, u8* base) { __imp__XamContentGetDeviceData(ctx, base); }

// XContentCreate(user, root, data, flags, disposition, license, overlapped): XContentCreateEx with
// no cache and no content size.
void Native_XContentCreate(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x70);
  Store32(base, frame.At(0x54), ctx.r9.u32);
  Store32(base, frame.At(0x60), 0);
  Store32(base, frame.At(0x64), 0);
  ctx.r10.u64 = Load64(base, frame.At(0x60));
  ctx.r9.u64 = 0;
  Native_XContentCreateEx(ctx, base);
}

void Native_XEnumerate(PPCContext& ctx, u8* base) {
  ctx.r8.u64 = ctx.r7.u64;
  ctx.r7.u64 = ctx.r6.u64;
  ctx.r6.u64 = ctx.r5.u64;
  ctx.r5.u64 = ctx.r4.u64;
  ctx.r4.u64 = 0;
  __imp__XamEnumerate(ctx, base);
}

// A request to the XGI app: ERROR_IO_PENDING with an overlapped, else the thread error decides.
uint32_t XgiRequest(PPCContext& ctx, u8* base, uint32_t message, uint32_t overlapped,
                    uint32_t payload, uint32_t size) {
  const uint32_t status =
      uint32_t(Imp(__imp__XMsgStartIORequest, ctx, base, kXgiApp, message, overlapped, payload, size));
  if (Failed(status)) return kErrorFunctionFailed;
  if (overlapped != 0) return kErrorIoPending;
  return GetError(ctx, base) != 0 ? kErrorFunctionFailed : 0;
}

void Native_XUserWriteAchievements(PPCContext& ctx, u8* base) {
  const uint32_t count = ctx.r3.u32, achievements = ctx.r4.u32, overlapped = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  Store32(base, frame.At(0x54), achievements);
  Store32(base, frame.At(0x50), count);
  Return(ctx, XgiRequest(ctx, base, 0x000B0008, overlapped, frame.At(0x50), 8));
}

// The payload is {user, (4 bytes left as they are), 0 (8 bytes), context id, value}.
void Native_XUserSetContextEx(PPCContext& ctx, u8* base) {
  const uint32_t user = ctx.r3.u32, context = ctx.r4.u32, value = ctx.r5.u32;
  const uint32_t overlapped = ctx.r6.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, frame.At(0x60), context);
  Store32(base, frame.At(0x50), user);
  Store32(base, frame.At(0x64), value);
  Store64(base, frame.At(0x58), 0);
  Return(ctx, XgiRequest(ctx, base, 0x000B0006, overlapped, frame.At(0x50), 0x18));
}

void Native_XUserSetContext(PPCContext& ctx, u8* base) {
  ctx.r6.u64 = 0;
  Native_XUserSetContextEx(ctx, base);
}

void Native_XUserGetName(PPCContext& ctx, u8* base) { __imp__XamUserGetName(ctx, base); }
void Native_XUserGetSigninState(PPCContext& ctx, u8* base) { __imp__XamUserGetSigninState(ctx, base); }

// XGetOverlappedResult(overlapped, result out, wait).
void Native_XGetOverlappedResult(PPCContext& ctx, u8* base) {
  const uint32_t overlapped = ctx.r3.u32, result = ctx.r4.u32, wait = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, overlapped) == kErrorIoPending) {
    const uint32_t event = Load32(base, overlapped + 0xC);
    const uint32_t waited =
        wait != 0 && event != 0 ? WaitSingle(ctx, base, event, 0xFFFFFFFF, 0) : kWaitTimeout;
    if (waited == kWaitTimeout) return Return(ctx, kErrorIoIncomplete);
    if (waited != 0) return Return(ctx, GetError(ctx, base));
  }
  if (result != 0) Store32(base, result, Load32(base, overlapped + 4));
  Return(ctx, Load32(base, overlapped));
}

// --- Files ----------------------------------------------------------------------------------------
// OVERLAPPED: +0 status, +4 bytes transferred, +8 offset low, +0xC offset high, +0x10 event.

void Native_ReadFile(PPCContext& ctx, u8* base) {
  const uint32_t file = ctx.r3.u32, buffer = ctx.r4.u32, length = ctx.r5.u32;
  const uint32_t read = ctx.r6.u32, overlapped = ctx.r7.u32;
  Frame frame(ctx, base, 0x90);
  const GuestFn nt_read_file = FileFunction(base, 0x10);
  if (read != 0) Store32(base, read, 0);
  uint32_t status;
  if (overlapped != 0) {
    const uint32_t event = Load32(base, overlapped + 0x10);
    Store32(base, overlapped, kStatusPending);
    Store32(base, frame.At(0x5C), Load32(base, overlapped + 8));
    Store32(base, frame.At(0x58), Load32(base, overlapped + 0xC));
    // An event handle with bit 0 set asks for no completion-port notification.
    const uint32_t apc_context = (event & 1) != 0 ? 0 : overlapped;
    ctx.r3.u64 = file;
    ctx.r4.u64 = event;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = apc_context;
    ctx.r7.u64 = overlapped;
    ctx.r8.u64 = buffer;
    ctx.r9.u64 = length;
    ctx.r10.u64 = frame.At(0x58);
    nt_read_file(ctx, base);
    status = ctx.r3.u32;
    if (!Failed(status) && status != kStatusPending) {
      if (read != 0) Store32(base, read, Load32(base, overlapped + 4));
      return Return(ctx, 1);
    }
    if (status == kStatusEndOfFile && read != 0) Store32(base, read, 0);
  } else {
    ctx.r3.u64 = file;
    ctx.r4.u64 = 0;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = 0;
    ctx.r7.u64 = frame.At(0x50);
    ctx.r8.u64 = buffer;
    ctx.r9.u64 = length;
    ctx.r10.u64 = 0;
    nt_read_file(ctx, base);
    status = ctx.r3.u32;
    if (status == kStatusPending) {
      status = uint32_t(Imp(__imp__NtWaitForSingleObjectEx, ctx, base, file, 1, 0, 0));
      if (!Failed(status)) status = Load32(base, frame.At(0x50));
    }
    // The original writes the count without checking `read` on these paths.
    if (!Failed(status)) {
      Store32(base, read, Load32(base, frame.At(0x54)));
      return Return(ctx, 1);
    }
    if (status == kStatusEndOfFile) {
      Store32(base, read, 0);
      return Return(ctx, 1);
    }
    if ((status & 0xC0000000) == 0x80000000) Store32(base, read, Load32(base, frame.At(0x54)));
  }
  SetNtError(ctx, base, status);
  Return(ctx, 0);
}

// CreateFile's dwFlagsAndAttributes to NtCreateFile's CreateOptions.
uint32_t CreateOptions(uint32_t flags) {
  uint32_t options = 0;
  if (flags & 0x80000000) options |= 0x2;     // FILE_FLAG_WRITE_THROUGH: FILE_WRITE_THROUGH
  if (flags & 0x08000000) options |= 0x4;     // FILE_FLAG_SEQUENTIAL_SCAN: FILE_SEQUENTIAL_ONLY
  if (flags & 0x20000000) options |= 0x8;     // FILE_FLAG_NO_BUFFERING
  if (flags & 0x10000000) options |= 0x800;   // FILE_FLAG_RANDOM_ACCESS
  if (flags & 0x02000000) options |= 0x4000;  // FILE_FLAG_BACKUP_SEMANTICS: FILE_OPEN_FOR_BACKUP_INTENT
  else options |= 0x40;                       // FILE_NON_DIRECTORY_FILE
  if (!(flags & 0x40000000)) options |= 0x20; // not FILE_FLAG_OVERLAPPED: FILE_SYNCHRONOUS_IO_NONALERT
  if (flags & 0x04000000) options |= 0x1000;  // FILE_FLAG_DELETE_ON_CLOSE
  return options;
}

void Native_CreateFileA(PPCContext& ctx, u8* base) {
  const uint32_t name = ctx.r3.u32, share = ctx.r5.u32;
  uint32_t access = ctx.r4.u32;
  const uint32_t disposition = ctx.r7.u32, flags = ctx.r8.u32;
  Frame frame(ctx, base, 0xC0);
  uint32_t nt_disposition;
  switch (disposition) {
    case 1: nt_disposition = 2; break;  // CREATE_NEW: FILE_CREATE
    case 2: nt_disposition = 5; break;  // CREATE_ALWAYS: FILE_OVERWRITE_IF
    case 3: nt_disposition = 1; break;  // OPEN_EXISTING: FILE_OPEN
    case 4: nt_disposition = 3; break;  // OPEN_ALWAYS: FILE_OPEN_IF
    case 5:                             // TRUNCATE_EXISTING: FILE_OVERWRITE, needs GENERIC_WRITE
      if (access & 0x40000000) {
        nt_disposition = 4;
        break;
      }
      [[fallthrough]];
    default:
      SetNtError(ctx, base, kStatusInvalidParameter);
      return Return(ctx, 0xFFFFFFFF);
  }
  const uint32_t string = frame.At(0x68);
  Imp(__imp__RtlInitAnsiString, ctx, base, string, name);
  const uint32_t length = Load16(base, string);
  const bool ends_in_backslash = length > 1 && Load8(base, name + length - 1) == '\\';
  // OBJECT_ATTRIBUTES {root -3, name, OBJ_CASE_INSENSITIVE}
  Store32(base, frame.At(0x78), 0xFFFFFFFD);
  Store32(base, frame.At(0x80), 0x40);
  Store32(base, frame.At(0x7C), string);
  if (flags & 0x04000000) access |= 0x10000;  // DELETE for FILE_FLAG_DELETE_ON_CLOSE
  Store32(base, frame.At(0x54), CreateOptions(flags));
  ctx.r3.u64 = frame.At(0x60);
  ctx.r4.u64 = access | 0x00100000 | 0x80;  // SYNCHRONIZE | FILE_READ_ATTRIBUTES
  ctx.r5.u64 = frame.At(0x78);
  ctx.r6.u64 = frame.At(0x70);
  ctx.r7.u64 = 0;
  ctx.r8.u64 = flags & 0x7FA7;  // file attributes
  ctx.r9.u64 = share;
  ctx.r10.u64 = nt_disposition;
  FileFunction(base, 0xC)(ctx, base);  // NtCreateFile
  const uint32_t status = ctx.r3.u32;
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    if (status == kStatusObjectNameCollision) SetError(ctx, base, kErrorFileExists);
    else if (status == kStatusFileIsADirectory)
      SetError(ctx, base, ends_in_backslash ? kErrorFileNotFoundPath : kErrorAccessDenied);
    return Return(ctx, 0xFFFFFFFF);
  }
  const uint32_t information = Load32(base, frame.At(0x74));
  const bool existed = (disposition == 2 && information == 3) ||  // FILE_OVERWRITTEN
                       (disposition == 4 && information == 1);    // FILE_OPENED
  SetError(ctx, base, existed ? kErrorAlreadyExists : 0);
  Return(ctx, Load32(base, frame.At(0x60)));
}

// GetOverlappedResult(file, overlapped, transferred out, wait).
void Native_GetOverlappedResult(PPCContext& ctx, u8* base) {
  const uint32_t file = ctx.r3.u32, overlapped = ctx.r4.u32, transferred = ctx.r5.u32;
  const uint32_t wait = ctx.r6.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, overlapped) == kStatusPending) {
    uint32_t waited = kWaitTimeout;
    if (wait != 0) {
      const uint32_t event = Load32(base, overlapped + 0x10);
      waited = WaitSingle(ctx, base, event != 0 ? event : file, 0xFFFFFFFF, 0);
    }
    if (waited == kWaitTimeout) {
      SetError(ctx, base, kErrorIoIncomplete);
      return Return(ctx, 0);
    }
    if (waited != 0) return Return(ctx, 0);
  }
  Store32(base, transferred, Load32(base, overlapped + 4));
  ReturnStatus(ctx, base, Load32(base, overlapped));
}

void Native_WriteFile(PPCContext& ctx, u8* base) {
  const uint32_t file = ctx.r3.u32, buffer = ctx.r4.u32, length = ctx.r5.u32;
  const uint32_t written = ctx.r6.u32, overlapped = ctx.r7.u32;
  Frame frame(ctx, base, 0x80);
  if (written != 0) Store32(base, written, 0);
  uint32_t status;
  if (overlapped != 0) {
    const uint32_t event = Load32(base, overlapped + 0x10);
    Store32(base, overlapped, kStatusPending);
    Store32(base, frame.At(0x5C), Load32(base, overlapped + 8));
    Store32(base, frame.At(0x58), Load32(base, overlapped + 0xC));
    const uint32_t apc_context = (event & 1) != 0 ? 0 : overlapped;
    ctx.r3.u64 = file;
    ctx.r4.u64 = event;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = apc_context;
    ctx.r7.u64 = overlapped;
    ctx.r8.u64 = buffer;
    ctx.r9.u64 = length;
    ctx.r10.u64 = frame.At(0x58);
    __imp__NtWriteFile(ctx, base);
    status = ctx.r3.u32;
    // Warnings count as success here.
    if ((status & 0xC0000000) != 0xC0000000 && status != kStatusPending) {
      if (written != 0) Store32(base, written, Load32(base, overlapped + 4));
      return Return(ctx, 1);
    }
  } else {
    ctx.r3.u64 = file;
    ctx.r4.u64 = 0;
    ctx.r5.u64 = 0;
    ctx.r6.u64 = 0;
    ctx.r7.u64 = frame.At(0x50);
    ctx.r8.u64 = buffer;
    ctx.r9.u64 = length;
    ctx.r10.u64 = 0;
    __imp__NtWriteFile(ctx, base);
    status = ctx.r3.u32;
    if (status == kStatusPending) {
      status = uint32_t(Imp(__imp__NtWaitForSingleObjectEx, ctx, base, file, 1, 0, 0));
      if (!Failed(status)) status = Load32(base, frame.At(0x50));
    }
    // As in ReadFile, the count is written without checking `written`.
    if (!Failed(status)) {
      Store32(base, written, Load32(base, frame.At(0x54)));
      return Return(ctx, 1);
    }
    if ((status & 0xC0000000) == 0x80000000) Store32(base, written, Load32(base, frame.At(0x54)));
  }
  SetNtError(ctx, base, status);
  Return(ctx, 0);
}

// GetFileSizeEx(file, size out): NtQueryInformationFile for FileNetworkOpenInformation (0x22).
uint32_t FileSizeEx(PPCContext& ctx, u8* base, uint32_t file, uint32_t size) {
  Frame frame(ctx, base, 0xB0);
  ctx.r3.u64 = file;
  ctx.r4.u64 = frame.At(0x50);
  ctx.r5.u64 = frame.At(0x60);
  ctx.r6.u64 = 0x38;
  ctx.r7.u64 = 0x22;
  FileFunction(base, 0x20)(ctx, base);
  if (ctx.r3.s32 < 0) {
    SetNtError(ctx, base, ctx.r3.u32);
    return 0;
  }
  Store64(base, size, Load64(base, frame.At(0x88)));  // EndOfFile
  return 1;
}

void Native_GetFileSizeEx(PPCContext& ctx, u8* base) {
  Return(ctx, FileSizeEx(ctx, base, ctx.r3.u32, ctx.r4.u32));
}

void Native_GetFileSize(PPCContext& ctx, u8* base) {
  const uint32_t file = ctx.r3.u32, high = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (FileSizeEx(ctx, base, file, frame.At(0x50)) == 0) return Return(ctx, 0xFFFFFFFF);
  if (high != 0) Store32(base, high, Load32(base, frame.At(0x50)));
  const uint32_t low = Load32(base, frame.At(0x54));
  if (low == 0xFFFFFFFF) SetError(ctx, base, 0);
  Return(ctx, low);
}

void Native_XGetOverlappedExtendedError(PPCContext& ctx, u8* base) {
  const uint32_t overlapped = ctx.r3.u32;
  if (overlapped == 0) return Return(ctx, GetError(ctx, base));
  if (Load32(base, overlapped) == kErrorIoPending) return Return(ctx, kErrorIoIncomplete);
  Return(ctx, Load32(base, overlapped + 0x18));
}

void Native_XNotifyCreateListener(PPCContext& ctx, u8* base) {
  ctx.r4.u64 = 3;
  __imp__XamNotifyCreateListener(ctx, base);
}

void Native_lstrcpyW(PPCContext& ctx, u8* base) { sub_8220B288(ctx, base); }

// The original fills with stvx and zeroes whole cache lines with dcbzl; the bytes it leaves are
// those of memset. It returns the destination.
void Native_XMemSet(PPCContext& ctx, u8* base) {
  std::memset(base + ctx.r3.u32, ctx.r4.u32 & 0xFF, ctx.r5.u32);
}

// --- Start-up -------------------------------------------------------------------------------------

// XGetLanguage: the console's language setting (XCONFIG user category 3, setting 9), or for an
// unset or unknown one a default from the game region: Japanese (2) in Japan, 7 elsewhere in Asia,
// English (1) otherwise.
void Native_XGetLanguage(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  Store16(base, frame.At(0x50), 0);
  const uint32_t status = uint32_t(Imp(__imp__ExGetXConfigSetting, ctx, base, 3, 9, frame.At(0x54),
                                       4, frame.At(0x50)));
  uint32_t language;
  if (Failed(status)) {
    language = 0;
    Store32(base, frame.At(0x54), 0);
  } else {
    language = Load32(base, frame.At(0x54));
  }
  if (language != 0 && language <= 12) return Return(ctx, language);
  const uint32_t region = uint32_t(Imp(__imp__XGetGameRegion, ctx, base, 0));
  if ((region & 0xFF00) == 0x100) return Return(ctx, region == 0x101 ? 2 : 7);
  Return(ctx, 1);
}

// Shows a one-button message box and waits for it to close. Returns NtClose's status.
void Native_XapiShowMessageBoxSync(PPCContext& ctx, u8* base) {
  const uint32_t text = ctx.r3.u32, button = ctx.r4.u32, arg = ctx.r5.u32;
  Frame frame(ctx, base, 0xB0);
  Store32(base, frame.At(0xCC), button);  // the button array: this one string
  Store32(base, frame.At(0x70), 0);        // XOVERLAPPED at +0x70, its event at +0x7C
  std::memset(base + frame.At(0x74), 0, 0x18);
  Store32(base, frame.At(0x68), 0);
  Store32(base, frame.At(0x6C), 0);
  const uint32_t status =
      uint32_t(Imp(__imp__NtCreateEvent, ctx, base, frame.At(0x7C), 0, 1, 0));
  if (Failed(status)) return Return(ctx, status);
  Store32(base, frame.At(0x54), frame.At(0x68));
  Store32(base, frame.At(0x5C), frame.At(0x70));
  ctx.r9.u64 = 1;
  ctx.r10.u64 = arg;
  const uint32_t result = uint32_t(Imp(__imp__XamShowMessageBoxUIEx, ctx, base, 0xFF, 0, text, 1,
                                       frame.At(0xCC), 0));
  Store32(base, frame.At(0x60), result);
  if (result == kErrorIoPending) Call(sub_82181D40, ctx, base, frame.At(0x70), frame.At(0x60), 1);
  Imp(__imp__NtClose, ctx, base, Load32(base, frame.At(0x7C)));
}

// XapiLoadString(index, buffer, buffer length): copies string `index` of XAPI's string table, cut
// to fit with its terminator.
void Native_XapiLoadString(PPCContext& ctx, u8* base) {
  const uint32_t index = ctx.r3.u32, buffer = ctx.r4.u32, capacity = ctx.r5.u32;
  uint32_t p = kStringTable;
  for (uint32_t i = 0; i <= index; ++i) {
    const uint32_t length = Load16(base, p);
    p += 2;
    if (i != index) {
      p += length * 2;
      continue;
    }
    uint32_t n = 0;
    while (n < length && n < capacity - 1) {
      Store16(base, buffer + n * 2, Load16(base, p + n * 2));
      ++n;
    }
    Store16(base, buffer + n * 2, 0);
    p += n * 2;
  }
}

// A title that cannot run at PAL50 (executable privilege 0xA) on a PAL console set to 50 Hz shows a
// message in the console's language and is then terminated by xstart. Returns 1 if it showed it.
void Native_XapiCheckPal50Incompatible(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x320);
  if (uint32_t(Imp(__imp__XexCheckExecutablePrivilege, ctx, base, 0xA)) == 0) return Return(ctx, 0);
  const uint32_t av_pack = uint32_t(Imp(__imp__XGetAVPack, ctx, base, 0));
  if (av_pack == 3 || av_pack == 6 || av_pack == 8 || av_pack == 4) return Return(ctx, 0);
  if (Imp(__imp__ExGetXConfigSetting, ctx, base, 2, 2, frame.At(0x54), 4, frame.At(0x50)) & 0xFFFFFFFF)
    return Return(ctx, 0);
  if ((Load32(base, frame.At(0x54)) & 0xFF00) != 0x300) return Return(ctx, 0);
  if (Imp(__imp__ExGetXConfigSetting, ctx, base, 3, 0xA, frame.At(0x58), 4, frame.At(0x50)) & 0xFFFFFFFF)
    return Return(ctx, 0);
  const uint32_t video_flags = Load32(base, frame.At(0x58));
  if (!(video_flags & 0x00800000) && (video_flags & 0x00400000)) return Return(ctx, 0);
  uint32_t language = uint32_t(Imp(__imp__XGetLanguage, ctx, base, 0));
  Store16(base, frame.At(0x100), 0);
  std::memset(base + frame.At(0x102), 0, 0x1FE);
  Store16(base, frame.At(0xC0), 0);
  std::memset(base + frame.At(0xC2), 0, 0x3E);
  static constexpr uint32_t kMessage[10] = {9, 9, 0xD, 0xB, 0xA, 0x10, 0xC, 0xE, 0x11, 0xF};
  static constexpr uint32_t kButton[10] = {0, 0, 4, 2, 1, 7, 3, 5, 8, 6};
  for (uint32_t i = 0; i < 10; ++i) {
    Store32(base, frame.At(0x60 + i * 4), kMessage[i]);
    Store32(base, frame.At(0x90 + i * 4), kButton[i]);
  }
  if (language >= 0xA) language = 1;
  Call(sub_821826C0, ctx, base, kMessage[language], frame.At(0x100), 0x100);
  Call(sub_821826C0, ctx, base, kButton[language], frame.At(0xC0), 0x20);
  Call(sub_82182608, ctx, base, frame.At(0x100), frame.At(0xC0), 1);
  Return(ctx, 1);
}

// The title's entry point: process start-up, the PAL50 check, C runtime start-up, the command
// line split into argv, main, C runtime exit, and termination.
void Native_xstart(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x1F0);
  Store32(base, kStartupMarks, 0xFFFFFFFF);
  Store32(base, kStartupMarks + 4, 0xFFFFFFFF);
  // Registers pass from one call to the next as in the original, which sets r3 only where noted.
  sub_82183440(ctx, base);  // XapiInitProcess
  ctx.r3.u64 = 1;
  sub_82183290(ctx, base);  // XapiCallThreadNotifyRoutines(create)
  sub_82182748(ctx, base);  // XapiCheckPal50Incompatible
  if (ctx.r3.u32 != 0) __imp__XamLoaderTerminateTitle(ctx, base);
  sub_8220CC58(ctx, base);  // _mtinit
  sub_82183218(ctx, base);  // XapiInitTerm
  ctx.r3.u64 = 1;
  sub_82183138(ctx, base);  // _cinit(TRUE)
  uint32_t argc = 0, argv = 0;
  if (Load32(base, kHaveCommandLine) != 0) {
    // argv[] at +0x70, the split strings at +0xC0. Spaces and tabs separate arguments, quotes
    // group them and are dropped; each separator leaves a 0 in the buffer. At most 17 arguments.
    uint32_t slot = frame.At(0x70), out = frame.At(0xC0);
    argv = frame.At(0x70);
    sub_82183128(ctx, base);  // GetCommandLineA
    uint32_t p = ctx.r3.u32;
    if (p != 0) {
      for (;;) {
        uint8_t c = Load8(base, p);
        while (c == ' ' || c == '\t') {
          Store8(base, out++, 0);
          c = Load8(base, ++p);
        }
        if (c == 0) break;
        Store32(base, slot, out);
        slot += 4;
        ++argc;
        bool quoted = false;
        for (;;) {
          if (c == '"') quoted = !quoted;
          else Store8(base, out++, c);
          c = Load8(base, ++p);
          if (c == 0 || (!quoted && (c == ' ' || c == '\t'))) break;
        }
        if (c == 0 || argc > 16) break;
      }
      Store8(base, out, 0);
    }
    Store32(base, slot, 0);
    Store32(base, slot + 4, 0);
  }
  ctx.r3.u64 = argc;
  ctx.r4.u64 = argv;
  ctx.r5.u64 = 0;
  sub_82179550(ctx, base);  // main
  const uint32_t result = ctx.r3.u32;
  sub_8220C308(ctx, base);  // _cexit, with main's result still in r3
  ctx.r3.u64 = kReturnValueFormat;
  ctx.r4.u64 = result;
  __imp__DbgPrint(ctx, base);
  __imp__XamLoaderTerminateTitle(ctx, base);
}

// The __except filters around main and around a thread's routine.
void ExceptionFilter(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  Call(sub_82183098, ctx, base, ctx.r3.u32);  // UnhandledExceptionFilter
}
void Native_xstart_ExceptionFilter(PPCContext& ctx, u8* base) { ExceptionFilter(ctx, base); }
void Native_XapiThreadStartup_ExceptionFilter(PPCContext& ctx, u8* base) {
  ExceptionFilter(ctx, base);
}

// --- Errors, waits, threads -----------------------------------------------------------------------

void Native_XapiSetLastNtError(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  SetNtError(ctx, base, ctx.r3.u32);
}
void Native_XapiSetLastNtError_Thunk(PPCContext& ctx, u8* base) { Native_XapiSetLastNtError(ctx, base); }

void Native_SetLastError(PPCContext& ctx, u8* base) { SetError(ctx, base, ctx.r3.u32); }
void Native_SetLastError_Thunk(PPCContext& ctx, u8* base) { Native_SetLastError(ctx, base); }

// DeleteFileA: opens the file for DELETE and sets its delete disposition.
void Native_DeleteFileA(PPCContext& ctx, u8* base) {
  const uint32_t name = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  Imp(__imp__RtlInitAnsiString, ctx, base, frame.At(0x58), name);
  Store32(base, frame.At(0x68), 0xFFFFFFFD);
  Store32(base, frame.At(0x70), 0x40);
  Store32(base, frame.At(0x6C), frame.At(0x58));
  uint32_t status = uint32_t(Imp(__imp__NtOpenFile, ctx, base, frame.At(0x54), 0x10000,
                                 frame.At(0x68), frame.At(0x60), 7, 0x4040));
  if (!Failed(status)) {
    const uint32_t handle = Load32(base, frame.At(0x54));
    Store8(base, frame.At(0x50), 1);
    status = uint32_t(Imp(__imp__NtSetInformationFile, ctx, base, handle, frame.At(0x60),
                          frame.At(0x50), 1, 0xD));
    Imp(__imp__NtClose, ctx, base, handle);
  }
  ReturnStatus(ctx, base, status);
}

// SleepEx(milliseconds, alertable): returns WAIT_IO_COMPLETION (0xC0) if an APC ended it, else 0.
void Native_SleepEx(PPCContext& ctx, u8* base) {
  const uint32_t milliseconds = ctx.r3.u32, alertable = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (int32_t(milliseconds) == -1) Store64(base, frame.At(0x50), 0x8000000000000000ull);
  else Store64(base, frame.At(0x50), uint64_t(milliseconds) * uint64_t(-10000));
  uint32_t status;
  do {
    status = uint32_t(
        Imp(__imp__KeDelayExecutionThread, ctx, base, 1, alertable, frame.At(0x50)));
  } while ((alertable & 0xFF) != 0 && status == kStatusAlerted);
  Return(ctx, status == kStatusUserApc ? kStatusUserApc : 0);
}

void Native_WaitForSingleObjectEx(PPCContext& ctx, u8* base) {
  Return(ctx, WaitSingle(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32));
}

void Native_BaseFormatTimeOut(PPCContext& ctx, u8* base) {
  Return(ctx, FormatTimeOut(base, ctx.r3.u32, ctx.r4.u32));
}

// Checks that the running title's id has the given high 16 bits (its publisher). 0 if so.
void Native_XGetExecutionId_Wrapper(PPCContext& ctx, u8* base) {
  const uint32_t expected = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  if (expected == 0) return Return(ctx, kErrorFunctionFailed);
  if (Failed(uint32_t(Imp(__imp__XamGetExecutionId, ctx, base, frame.At(0x50)))))
    return Return(ctx, kErrorFunctionFailed);
  const uint32_t id = Load32(base, frame.At(0x50));
  Return(ctx, Load16(base, id + 0xC) == (expected >> 16) ? 0 : kErrorFunctionFailed);
}

// Looks up a thread handle's object for the duration of `body`.
template <typename Body>
uint32_t WithThread(PPCContext& ctx, u8* base, uint32_t handle, uint32_t out, Body body) {
  const uint32_t status = uint32_t(Imp(__imp__ObReferenceObjectByHandle, ctx, base, handle,
                                       Load32(base, kExThreadObjectType), out));
  if (Failed(status)) return status;
  const uint32_t thread = Load32(base, out);
  const uint32_t result = body(thread);
  Imp(__imp__ObDereferenceObject, ctx, base, Load32(base, out));
  return result;
}

// SetThreadPriority: THREAD_PRIORITY_TIME_CRITICAL (15) and IDLE (-15) become 16 and -16.
void Native_SetThreadPriority(PPCContext& ctx, u8* base) {
  const uint32_t handle = ctx.r3.u32, priority = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t status = WithThread(ctx, base, handle, frame.At(0x50), [&](uint32_t thread) {
    uint32_t p = priority;
    if (int32_t(p) == 15) p = 16;
    else if (int32_t(p) == -15) p = uint32_t(-16);
    Imp(__imp__KeSetBasePriorityThread, ctx, base, thread, int64_t(int32_t(p)));
    return 0u;
  });
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    return Return(ctx, 0);
  }
  Return(ctx, 1);
}

void Native_SuspendThread(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  const uint32_t status = uint32_t(Imp(__imp__NtSuspendThread, ctx, base, ctx.r3.u32, frame.At(0x50)));
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    return Return(ctx, 0xFFFFFFFF);
  }
  Return(ctx, Load32(base, frame.At(0x50)));
}

void Native_SetUnhandledExceptionFilter(PPCContext& ctx, u8* base) {
  const uint32_t previous = Load32(base, kTopLevelFilter);
  Store32(base, kTopLevelFilter, ctx.r3.u32);
  Return(ctx, previous);
}

// XSetThreadProcessor(thread, processor 0..5): returns the previous processor (the highest bit of
// the old affinity), or -1.
void Native_XSetThreadProcessor(PPCContext& ctx, u8* base) {
  const uint32_t handle = ctx.r3.u32, processor = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  uint32_t status = kStatusInvalidParameter;
  if (processor < 6) {
    status = WithThread(ctx, base, handle, frame.At(0x50), [&](uint32_t thread) {
      return uint32_t(
          Imp(__imp__KeSetAffinityThread, ctx, base, thread, 1u << processor, frame.At(0x54)));
    });
  }
  if (Failed(status)) {
    SetNtError(ctx, base, status);
    return Return(ctx, 0xFFFFFFFF);
  }
  const uint32_t previous = Load32(base, frame.At(0x54));
  Return(ctx, previous != 0 ? 31 - std::countl_zero(previous) : 0);
}

void Native_GetCurrentProcessorNumber(PPCContext& ctx, u8* base) {
  Return(ctx, Load8(base, ctx.r13.u32 + 0x10C));
}

// UnhandledExceptionFilter: the debugger's callback first (kind 10); if it does not take the
// exception, the filter set with SetUnhandledExceptionFilter. -1 (continue execution) only if
// that filter says so, else 0 (continue search).
void Native_UnhandledExceptionFilter(PPCContext& ctx, u8* base) {
  const uint32_t pointers = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  uint32_t handled = 0;
  const uint32_t debugger = Load32(base, Load32(base, kDebugMonitorData));
  if (debugger != 0) {
    ctx.r3.u64 = 10;
    ctx.r4.u64 = 0;
    handled = uint32_t(CallAt(Load32(base, debugger + 0x18), ctx, base));
  }
  if (handled == 0) {
    const uint32_t filter = Load32(base, kTopLevelFilter);
    if (filter != 0) {
      ctx.r3.u64 = pointers;
      if (int32_t(CallAt(filter, ctx, base)) == -1) return Return(ctx, 0xFFFFFFFF);
    }
  }
  Return(ctx, 0);
}

void Native_GetCommandLineA(PPCContext& ctx, u8* base) { Return(ctx, Load32(base, kLoadedCommandLine)); }

// _initterm_e over [begin, end): calls each entry until one returns nonzero; returns that.
uint32_t InitTermE(PPCContext& ctx, u8* base, uint32_t begin, uint32_t end) {
  ctx.r3.u64 = 0;
  for (uint32_t p = begin; p < end && ctx.r3.u32 == 0; p += 4) {
    const uint32_t fn = Load32(base, p);
    if (fn != 0) CallAt(fn, ctx, base);
  }
  return ctx.r3.u32;
}

// _cinit(init floating point): _FPinit, the C initializers (stopping at an error), the C++ ones.
void Native__cinit(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x70);
  const uint32_t fp_init = Load32(base, kFpInit);
  if (fp_init != 0) CallAt(fp_init, ctx, base);
  const uint32_t error = InitTermE(ctx, base, kInitTermCBegin, kInitTermCEnd);
  if (error != 0) return Return(ctx, error);
  for (uint32_t p = kInitTermCppBegin; p < kInitTermCppEnd; p += 4) {
    const uint32_t fn = Load32(base, p);
    if (fn != 0 && fn != 0xFFFFFFFF) CallAt(fn, ctx, base);
  }
  Return(ctx, 0);
}

void Native_XapiInitTerm(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x70);
  Return(ctx, InitTermE(ctx, base, kInitTermXapiBegin, kInitTermXapiEnd));
}

// Calls every registered thread notification routine (+8 of each list entry) with `create`.
void Native_XapiCallThreadNotifyRoutines(PPCContext& ctx, u8* base) {
  const uint32_t create = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Imp(__imp__RtlEnterCriticalSection, ctx, base, kThreadNotifyLock);
  for (uint32_t entry = Load32(base, kThreadNotifyList); entry != kThreadNotifyList;) {
    const uint32_t next = Load32(base, entry);
    ctx.r3.u64 = create;
    CallAt(Load32(base, entry + 8), ctx, base);
    entry = next;
  }
  Imp(__imp__RtlLeaveCriticalSection, ctx, base, kThreadNotifyLock);
}

// XRegisterThreadNotifyRoutine(entry, register): adds the entry at the list's tail or removes it.
void Native_XRegisterThreadNotifyRoutine(PPCContext& ctx, u8* base) {
  const uint32_t entry = ctx.r3.u32, add = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  Imp(__imp__RtlEnterCriticalSection, ctx, base, kThreadNotifyLock);
  if (add != 0) {
    const uint32_t tail = Load32(base, kThreadNotifyList + 4);
    Store32(base, entry, kThreadNotifyList);
    Store32(base, entry + 4, tail);
    Store32(base, tail, entry);
    Store32(base, kThreadNotifyList + 4, entry);
  } else {
    const uint32_t next = Load32(base, entry), previous = Load32(base, entry + 4);
    Store32(base, previous, next);
    Store32(base, next + 4, previous);
  }
  Imp(__imp__RtlLeaveCriticalSection, ctx, base, kThreadNotifyLock);
}

// Creates the process heap with the size in the XEX header (field 0x20401, default 1 MB). A size
// of 0 in the header means no heap, and counts as success.
void Native_XapiCreateProcessHeap(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0xA0);
  uint32_t reserve = 0x100000;
  const uint32_t image = Load32(base, Load32(base, kLoadedImage));
  if (image != 0) {
    const uint32_t field = uint32_t(
        Imp(__imp__RtlImageXexHeaderField, ctx, base, Load32(base, image + 0x58), 0x20401));
    if (field != 0) {
      reserve = Load32(base, field);
      if (reserve == 0) return Return(ctx, 1);
    }
  }
  std::memset(base + frame.At(0x50), 0, 0x30);  // RTL_HEAP_PARAMETERS
  Store32(base, frame.At(0x50), 0x30);
  uint32_t heap = Load32(base, kProcessHeap);
  if (heap == 0) {
    heap = uint32_t(Call(sub_82185078, ctx, base, 2, 0, reserve, 0x1000, 0, frame.At(0x50)));
    Store32(base, kProcessHeap, heap);
  }
  Return(ctx, heap != 0 ? 1 : 0);
}

// Without a process heap the title cannot run: tell the debugger (kind 2) and reboot.
void Native_XapiInitProcess(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  if (Call(sub_82183368, ctx, base, 0) & 0xFFFFFFFF) return;
  const uint32_t debugger = Load32(base, Load32(base, kDebugMonitorData));
  if (debugger != 0) {
    ctx.r3.u64 = 2;
    ctx.r4.u64 = 0;
    CallAt(Load32(base, debugger + 0x18), ctx, base);
  }
  Imp(__imp__HalReturnToFirmware, ctx, base, 1);
}

// Every thread XapiCreateThread makes starts here: notifications, the routine, notifications,
// and the routine's result as the exit code.
void Native_XapiThreadStartup(PPCContext& ctx, u8* base) {
  const uint32_t start = ctx.r3.u32, parameter = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, frame.At(0x50), 0);
  Call(sub_82183290, ctx, base, 1);
  ctx.r3.u64 = parameter;
  Store32(base, frame.At(0x50), uint32_t(CallAt(start, ctx, base)));
  Call(sub_82183290, ctx, base, 0);
  Imp(__imp__ExTerminateThread, ctx, base, Load32(base, frame.At(0x50)));
}

// XapiCompareStringA(flags, string1, length1, string2, length2) with the weights in kCompareTable:
// bit 0x10000 marks characters that only count when the rest is equal (word sort, without
// SORT_STRINGSORT 0x1000), 0x20000 symbols skipped with NORM_IGNORESYMBOLS (4), 0x100000 upper
// case letters folded with NORM_IGNORECASE (1). A length of -1 means up to the terminator.
// Returns 1, 2 or 3 (less, equal, greater), or 0 with ERROR_INVALID_PARAMETER.
void Native_XapiCompareStringA(PPCContext& ctx, u8* base) {
  const uint32_t flags = ctx.r3.u32;
  uint32_t s1 = ctx.r4.u32, s2 = ctx.r6.u32;
  int32_t n1 = ctx.r5.s32, n2 = ctx.r7.s32;
  Frame frame(ctx, base, 0x80);
  const bool ignore_case = flags & 1, word_sort = !(flags & 0x1000), ignore_symbols = flags & 4;
  if (s1 == 0 || s2 == 0 || n1 < -1 || n2 < -1) {
    SetError(ctx, base, kErrorInvalidParameter);
    return Return(ctx, 0);
  }
  uint32_t state = 0;  // the deferred word-sort result, an index into kCompareResults
  auto result = [&] { Return(ctx, Load32(base, kCompareResults + state * 4)); };
  auto ends = [&] {
    if (n1 == 0 && n2 == 0) return result();
    Return(ctx, n1 != 0 ? 1 : 3);
  };
  while (n1 != 0) {
    if (n2 == 0) return ends();
    const uint8_t c1 = Load8(base, s1), c2 = Load8(base, s2);
    if (c1 == 0 && c2 == 0) return result();
    if (c1 == 0) return Return(ctx, 1);
    if (c2 == 0) return Return(ctx, 3);
    uint32_t w1 = Load32(base, kCompareTable + c1 * 4), w2 = Load32(base, kCompareTable + c2 * 4);
    bool advance1 = true, advance2 = true;
    bool decided = false;
    if (word_sort) {
      const bool d1 = w1 & 0x10000, d2 = w2 & 0x10000;
      if (d1 && d2) {
        if (w1 < w2) state = 7;
        else if (w1 > w2) state = 0xB;
        decided = true;
      } else if (d1) {
        state = (state == 0 ? 4 : state) | 1;
        advance2 = false;
        decided = true;
      } else if (d2) {
        state = (state == 0 ? 8 : state) | 2;
        advance1 = false;
        decided = true;
      }
    }
    if (!decided && ignore_symbols) {
      if (w1 & 0x20000) {
        advance2 = false;
        decided = true;
      } else if (w2 & 0x20000) {
        advance1 = false;
        decided = true;
      }
    }
    if (!decided) {
      if (ignore_case) {
        if (w1 & 0x100000) w1 = (c1 + 0x20u) | 0x80000;
        if (w2 & 0x100000) w2 = (c2 + 0x20u) | 0x80000;
      }
      if (w1 < w2) return Return(ctx, 1);
      if (w1 > w2) return Return(ctx, 3);
    }
    if (advance2) {
      --n2;
      ++s2;
    }
    if (advance1) {
      --n1;
      ++s1;
    }
  }
  if (n2 == 0) return result();
  ends();
}

// Releases a heap segment's memory (base at +0x20) unless the caller supplied it (flag 1 at +0x14).
void Native_RtlpDestroyHeapSegment(PPCContext& ctx, u8* base) {
  const uint32_t seg = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  if (Load32(base, seg + 0x14) & 1) return Return(ctx, 0);
  Store32(base, frame.At(0x50), 0);
  Store32(base, frame.At(0x54), Load32(base, seg + 0x20));
  Imp(__imp__NtFreeVirtualMemory, ctx, base, frame.At(0x54), frame.At(0x50), 0x8000, 0);
}

// --- The heap's small functions -------------------------------------------------------------------

// HeapSize(heap, flags, block): the block's size from its header, or -1 if it is free. A heap of
// another process type is a bug check.
void Native_HeapSize(PPCContext& ctx, u8* base) {
  const uint32_t heap = ctx.r3.u32, block = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, heap + 0x14) & 0x00040000) {
    const uint32_t type = uint32_t(Imp(__imp__KeGetCurrentProcessType, ctx, base, 0));
    if (Load8(base, heap + 0x17B) != type) {
      Imp(__imp__KeBugCheckEx, ctx, base, 0xF4, heap, Load32(base, frame.At(0x68)), 0x1414, block);
    }
  }
  const uint8_t flags = Load8(base, block - 0xB);
  if (!(flags & 1)) return Return(ctx, 0xFFFFFFFF);
  if (flags & 8) return Return(ctx, Load32(base, block - 0x18) - Load16(base, block - 0x10) - 0x30);
  Return(ctx, (uint32_t(Load16(base, block - 0x10)) << 4) - Load8(base, block - 0xA));
}

void Native_RtlCreateHeap_ExceptionFilter(PPCContext& ctx, u8* base) { Return(ctx, 1); }
void Native_HeapReAlloc_ExceptionFilter(PPCContext& ctx, u8* base) { Return(ctx, 1); }

// Handles everything but STATUS_NO_MEMORY.
void Native_HeapReAlloc_ExceptionFilterNoMemory(PPCContext& ctx, u8* base) {
  Return(ctx, Load32(base, Load32(base, ctx.r3.u32)) != 0xC0000017 ? 1 : 0);
}

// The heap functions' __finally blocks: release the heap's lock (at heap+0x580) if they took it.
// The function itself calls the second entry with the flag and heap in its registers; the
// exception dispatcher calls the first, which reads them from the function's frame (r12 + offset).
void LeaveHeapLock(PPCContext& ctx, u8* base, uint32_t locked, uint32_t heap) {
  Frame frame(ctx, base, 0x70);
  if (locked != 0) Imp(__imp__RtlLeaveCriticalSection, ctx, base, Load32(base, heap + 0x580));
}
void Native_HeapAlloc_Finally(PPCContext& ctx, u8* base) {
  const uint32_t f = ctx.r12.u32 - 0x140;
  LeaveHeapLock(ctx, base, Load32(base, f + 0x68), Load32(base, f + 0x7C));
}
void Native_HeapAlloc_FinallyInline(PPCContext& ctx, u8* base) {
  LeaveHeapLock(ctx, base, ctx.r22.u32, ctx.r28.u32);
}
void Native_HeapFree_Finally(PPCContext& ctx, u8* base) {
  const uint32_t f = ctx.r12.u32 - 0xB0;
  LeaveHeapLock(ctx, base, Load32(base, f + 0x54), Load32(base, f + 0x64));
}
void Native_HeapFree_FinallyInline(PPCContext& ctx, u8* base) {
  LeaveHeapLock(ctx, base, ctx.r25.u32, ctx.r30.u32);
}
void Native_HeapReAlloc_Finally(PPCContext& ctx, u8* base) {
  const uint32_t f = ctx.r12.u32 - 0x140;
  LeaveHeapLock(ctx, base, Load32(base, f + 0x60), Load32(base, f + 0x54));
}
void Native_HeapReAlloc_FinallyInline(PPCContext& ctx, u8* base) {
  const uint32_t f = ctx.r12.u32 - 0x140;
  LeaveHeapLock(ctx, base, Load32(base, f + 0x60), ctx.r21.u32);
}

void Native_HeapDestroy(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  if (uint32_t(Call(sub_82184220, ctx, base, ctx.r3.u32)) == 0) return Return(ctx, 1);  // RtlDestroyHeap
  SetError(ctx, base, kErrorInvalidHandle);
  Return(ctx, 0);
}

void Native_get_heap_handle(PPCContext& ctx, u8* base) { Return(ctx, Load32(base, kProcessHeap)); }

void Native__msize(PPCContext& ctx, u8* base) {
  const uint32_t block = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  ctx.r3.u64 = Load32(base, kProcessHeap);
  ctx.r4.u64 = 0;
  ctx.r5.u64 = block;
  sub_821848C0(ctx, base);  // HeapSize
}

// --- D3D device functions at the end of the range -------------------------------------------------

constexpr uint32_t kDeviceDirty = 0x10;  // 64-bit dirty flags

void MarkDirty(u8* base, uint32_t device, uint64_t bits) {
  Store64(base, device + kDeviceDirty, Load64(base, device + kDeviceDirty) | bits);
}

void Native_D3DDevice_Set2948Bits0to2(PPCContext& ctx, u8* base) {
  const uint32_t device = ctx.r3.u32;
  Store32(base, device + 0x2948, (Load32(base, device + 0x2948) & ~7u) | (ctx.r4.u32 & 7));
  MarkDirty(base, device, 0x40);
}
void Native_D3DDevice_Get2948Bits0to2(PPCContext& ctx, u8* base) {
  Return(ctx, Load32(base, ctx.r3.u32 + 0x2948) & 7);
}
void Native_D3DDevice_Set2948Bits3to10(PPCContext& ctx, u8* base) {
  const uint32_t device = ctx.r3.u32;
  Store32(base, device + 0x2948,
          (Load32(base, device + 0x2948) & ~0x7F8u) | ((ctx.r4.u32 << 3) & 0x7F8));
  MarkDirty(base, device, 0x40);
}
void Native_D3DDevice_Get2948Bits3to10(PPCContext& ctx, u8* base) {
  Return(ctx, (Load32(base, ctx.r3.u32 + 0x2948) >> 3) & 0xFF);
}
void Native_D3DDevice_Set293CBit3(PPCContext& ctx, u8* base) {
  const uint32_t device = ctx.r3.u32;
  Store32(base, device + 0x293C, (Load32(base, device + 0x293C) & ~8u) | ((ctx.r4.u32 << 3) & 8));
  MarkDirty(base, device, 0x200 | 0x40000);
}
void Native_D3DDevice_Get293CBit3(PPCContext& ctx, u8* base) {
  Return(ctx, (Load32(base, ctx.r3.u32 + 0x293C) >> 3) & 1);
}

// The four copies of the word at +0x2E48 (+0x2938, +0x2958, +0x295C, +0x2960), as rebuilt when bit
// 30 of +0x2E4C is clear: the low half kept, bits 0x1010 and bits 0..15 shifted into the high
// half without bits 20 and 28.
uint32_t Expand2E48(uint32_t word) {
  const uint32_t high = ((((word & 0x1010) | ((word << 4) & 0x000FFFF0)) << 12) & 0xFFFF0000) &
                        ~0x00100000u & ~0x10000000u;
  return high | (word & 0xFFFF);
}

void Native_D3DDevice_Set2E4CBit31(PPCContext& ctx, u8* base) {
  const uint32_t device = ctx.r3.u32, on = ctx.r4.u32;
  const uint32_t control = (Load32(base, device + 0x2E4C) & 0x7FFFFFFF) | (on << 31);
  Store32(base, device + 0x2E4C, control);
  uint32_t word = Load32(base, device + 0x2E48);
  if (!(control & 0x40000000)) word = Expand2E48(word);
  if (on == 0) word = 0x00010001;
  Store32(base, device + 0x295C, word);
  Store32(base, device + 0x2938, word);
  Store32(base, device + 0x2958, word);
  Store32(base, device + 0x2960, word);
  MarkDirty(base, device, 0x407);
}
void Native_D3DDevice_Get2E4CBit31(PPCContext& ctx, u8* base) {
  Return(ctx, Load32(base, ctx.r3.u32 + 0x2E4C) >> 31);
}
void Native_D3DDevice_Set2E48Bits5to7(PPCContext& ctx, u8* base) {
  const uint32_t device = ctx.r3.u32;
  const uint32_t control = Load32(base, device + 0x2E4C);
  Store32(base, device + 0x2E48,
          (Load32(base, device + 0x2E48) & ~0xE0u) | ((ctx.r4.u32 << 5) & 0xE0));
  if (!(control & 0x80000000)) return;
  uint32_t word = Load32(base, device + 0x2E48);
  if (!(control & 0x40000000)) word = Expand2E48(word);
  Store32(base, device + 0x2938, word);
  Store32(base, device + 0x2958, word);
  Store32(base, device + 0x295C, word);
  Store32(base, device + 0x2960, word);
  MarkDirty(base, device, 0x407);
}

// Writes the window scissor (left, top, right, bottom) into the command buffer (+0x30, limit
// +0x38). Without predicated tiling it is one register write at 0x2080. With tiling (+0x2ABC bit
// 0x10, or bit 0x20 with every tile's saved rectangle matching), it writes the rectangle clipped
// to each tile (count +0x31CC, rectangles at +0x31D0, offsets at +0x32C0) under that tile's
// predicate, then an unpredicated full one if +0x2ABF bit 0x20 and +0x2ABC bit 0x40 are set,
// and finally the two words at +0x31A4 and +0x31A8.
void Native_D3DDevice_WriteTiledScissor(PPCContext& ctx, u8* base) {
  const uint32_t device = ctx.r3.u32;
  const int32_t left = ctx.r4.s32, top = ctx.r5.s32, right = ctx.r6.s32, bottom = ctx.r7.s32;
  Frame frame(ctx, base, 0xB0);
  uint32_t p = Load32(base, device + 0x30);
  auto kick_if_full = [&] {
    if (p > Load32(base, device + 0x38)) p = uint32_t(Call(sub_82193C18, ctx, base, device));
  };
  auto put = [&](uint32_t value) {
    p += 4;
    Store32(base, p, value);
  };
  auto xy = [](int32_t x, int32_t y) {
    return ((uint32_t(y) << 16) & 0x3FFF0000) | (uint32_t(x) & 0x3FFF);
  };
  kick_if_full();
  const uint8_t mode = Load8(base, device + 0x2ABC);
  bool tiled = false;
  if (mode & 0x10) {
    tiled = true;
  } else if (mode & 0x20) {
    tiled = true;
    for (uint32_t i = 0; i < 5; ++i) {
      const uint32_t saved = Load32(base, device + 0x3098 + i * 4);
      if (Load32(base, device + 0x31B8 + i * 4) != saved && saved != 0) tiled = false;
    }
  }
  uint64_t r3 = 0;
  if (!tiled) {
    put(0x00022080);
    put(0);
    put(xy(left, top));
    r3 = p;
    put(xy(right, bottom));
    Store32(base, device + 0x30, p);
    return Return(ctx, r3);
  }
  constexpr uint32_t kPredicate = 0xC0006000, kEndPredicate = 0xC0006100;
  put(kEndPredicate);
  put(0);
  r3 = p;
  for (uint32_t i = 0; i < Load32(base, device + 0x31CC); ++i) {
    const uint32_t rect = device + 0x31D0 + i * 16, offset = device + 0x32C0 + i * 8;
    const int32_t tile_left = int32_t(Load32(base, rect)), tile_top = int32_t(Load32(base, rect + 4));
    const int32_t tile_right = int32_t(Load32(base, rect + 8));
    const int32_t tile_bottom = int32_t(Load32(base, rect + 12));
    const uint32_t offset_x = Load32(base, offset), offset_y = Load32(base, offset + 4);
    int32_t l = left > tile_left ? left : tile_left;
    int32_t t = top > tile_top ? top : tile_top;
    int32_t r = right < tile_right ? right : tile_right;
    int32_t b = bottom < tile_bottom ? bottom : tile_bottom;
    if (!(l < r && t < b)) l = t = r = b = 0;
    put(kPredicate);
    const uint32_t shift = (i * 2) & 0x3F;
    r3 = shift < 32 ? 3u << shift : 0;
    put(uint32_t(r3));
    put(0xC0032D01);
    put(0x00040080);
    put(((uint32_t(-int32_t(offset_y)) << 16) & 0x7FFF0000) | (uint32_t(-int32_t(offset_x)) & 0x7FFF));
    put(xy(l, t));
    put(xy(r, b));
    Store32(base, device + 0x30, p);
    if (p > Load32(base, device + 0x38)) {
      r3 = Call(sub_82193C18, ctx, base, device);
      p = uint32_t(r3);
    }
  }
  if ((Load8(base, device + 0x2ABF) & 0x20) && (Load8(base, device + 0x2ABC) & 0x40)) {
    put(kPredicate);
    put(1);
    put(0xC0022D01);
    put(0x00040081);
    put(xy(left, top));
    put(xy(right, bottom));
  }
  put(kPredicate);
  put(Load32(base, device + 0x31A4));
  put(kEndPredicate);
  put(Load32(base, device + 0x31A8));
  Store32(base, device + 0x30, p);
  Return(ctx, r3);
}

// --- Mode and self-test ---------------------------------------------------------------------------

enum class Mode { kNative, kOff, kCheck };

Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_XAPI");
    std::string_view v = value ? value : "";
    Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 xapi] XAPI functions: {}",
                m == Mode::kOff     ? "recompiled originals (SF3_NATIVE_XAPI=off)"
                : m == Mode::kCheck ? "originals, with a self-test of the pure ones (SF3_NATIVE_XAPI=check)"
                                    : "native");
    return m;
  }();
  return mode;
}

uint32_t Alloc(PPCContext& ctx, u8* base, uint32_t size) {
  Frame frame(ctx, base, 0x80);
  return uint32_t(Call(sub_822233C8, ctx, base, size, 0x24810000));
}
void Free(PPCContext& ctx, u8* base, uint32_t address) {
  Frame frame(ctx, base, 0x80);
  Call(sub_82223460, ctx, base, address, 0x24810000);
}

struct SelfTest {
  PPCContext& ctx;
  u8* base;
  uint32_t scratch;  // kScratch bytes of guest memory
  uint32_t seed = 0x5F3A;
  int runs = 0, failures = 0;
  static constexpr uint32_t kScratch = 0x8000;

  uint32_t Next() { return seed = seed * 1664525 + 1013904223; }
  void Randomize(uint32_t address, uint32_t length) {
    for (uint32_t i = 0; i < length; ++i) base[address + i] = uint8_t(Next() >> 24);
  }

  // Runs the original and the native version from the same memory and registers and compares r3
  // and the bytes of [scratch, scratch + kScratch) and the thread error.
  void Run(const char* name, GuestFn original, GuestFn native, uint64_t r3, uint64_t r4 = 0,
           uint64_t r5 = 0, uint64_t r6 = 0, uint64_t r7 = 0) {
    const std::vector<u8> before(base + scratch, base + scratch + kScratch);
    const uint32_t error_before = GetError(ctx, base);
    uint64_t result[2];
    uint32_t error[2];
    std::vector<u8> after[2];
    for (int side = 0; side < 2; ++side) {
      std::memcpy(base + scratch, before.data(), kScratch);
      SetError(ctx, base, error_before);
      Call(side == 0 ? original : native, ctx, base, r3, r4, r5, r6, r7);
      result[side] = ctx.r3.u64 & 0xFFFFFFFF;
      error[side] = GetError(ctx, base);
      after[side].assign(base + scratch, base + scratch + kScratch);
    }
    SetError(ctx, base, error_before);
    ++runs;
    std::string what;
    if (result[0] != result[1]) what = "r3";
    else if (error[0] != error[1]) what = "thread error";
    else if (after[0] != after[1]) {
      size_t i = 0;
      while (after[0][i] == after[1][i]) ++i;
      what = "memory at +" + std::to_string(i);
    }
    if (!what.empty() && ++failures <= 20) {
      REXLOG_WARN("[sf3 xapi] self-test {}({:X}, {:X}, {:X}, {:X}, {:X}): {} differs ({:X} vs {:X})",
                  name, r3, r4, r5, r6, r7, what, result[0], result[1]);
    }
  }

  void All() {
    const uint32_t s = scratch;
#define SF3_RUN(name, symbol, ...) Run(#name, __imp__##symbol, Native_##name, __VA_ARGS__)
    // XMemSet: alignments, the short path, whole cache lines, zero and other bytes.
    const uint32_t sizes[] = {0, 1, 15, 16, 17, 31, 127, 128, 129, 255, 256, 300, 513, 1000, 2100};
    for (uint32_t size : sizes) {
      for (uint32_t align : {0u, 1u, 7u, 15u, 64u, 127u}) {
        for (uint32_t value : {0u, 0xABu, 0x1FFu}) {
          Randomize(s, 0x1000);
          SF3_RUN(XMemSet, sub_821823C8, s + 0x100 + align, value, size);
        }
      }
    }
    // XapiCompareStringA on strings that mix letters, cases, digits, symbols and high bytes.
    const char kChars[] = "aAbBzZ09 -'_.!~\xC0\xE9\xFF\x7F";
    for (int i = 0; i < 1500; ++i) {
      const uint32_t a = s + 0x2000, b = s + 0x2100;
      const uint32_t la = Next() % 8, lb = (Next() & 1) ? la : Next() % 8;
      for (uint32_t k = 0; k <= la; ++k)
        base[a + k] = k == la ? 0 : uint8_t(kChars[Next() % (sizeof(kChars) - 1)]);
      for (uint32_t k = 0; k <= lb; ++k)
        base[b + k] = k == lb ? 0 : (k < la && (Next() & 1)) ? base[a + k]
                                                            : uint8_t(kChars[Next() % (sizeof(kChars) - 1)]);
      const uint32_t flags[] = {0, 1, 4, 5, 0x1000, 0x1001, 0x1004, 0x1005};
      const uint32_t f = flags[Next() % 8];
      const int32_t lengths[] = {-1, int32_t(la), int32_t(la) / 2, 0, int32_t(la) + 1};
      const int32_t n1 = lengths[Next() % 5], n2 = (Next() & 1) ? -1 : int32_t(lb);
      SF3_RUN(XapiCompareStringA, sub_82183520, f, a, uint32_t(n1), b, uint32_t(n2));
    }
    SF3_RUN(XapiCompareStringA, sub_82183520, 0, 0, 1, s, 1);
    SF3_RUN(XapiCompareStringA, sub_82183520, 0, s, uint32_t(-2), s, 1);
    // XapiLoadString: every string, buffers that cut it.
    for (uint32_t index = 0; index < 20; ++index)
      for (uint32_t capacity : {1u, 2u, 5u, 0x20u, 0x100u}) {
        Randomize(s, 0x300);
        SF3_RUN(XapiLoadString, sub_821826C0, index, s + 0x10, capacity);
      }
    // BaseFormatTimeOut, BaseFormatObjectAttributes.
    for (uint32_t ms : {0u, 1u, 1000u, 0xFFFFFFFEu, 0x80000000u, 0xFFFFFFFFu})
      SF3_RUN(BaseFormatTimeOut, sub_82182E10, s + 8, ms);
    std::memcpy(base + s + 0x200, "\\Device\\Harddisk0\\x", 20);
    SF3_RUN(BaseFormatObjectAttributes, sub_82182DB0, s + 0x40, s + 0x60, s + 0x200);
    // The texture tile description.
    for (int i = 0; i < 50; ++i) {
      Randomize(s, 0x100);
      SF3_RUN(XapiTileDescFromTexture, sub_82181A10, s + 0x80, s);
    }
    // XGetOverlappedExtendedError.
    Store32(base, s, kErrorIoPending);
    SF3_RUN(XGetOverlappedExtendedError, sub_82182390, s);
    Store32(base, s, 0);
    Store32(base, s + 0x18, 0x1234);
    SF3_RUN(XGetOverlappedExtendedError, sub_82182390, s);
    SF3_RUN(XGetOverlappedExtendedError, sub_82182390, 0);
    // The video settings.
    Randomize(s, 0x60);
    SF3_RUN(Sf3VideoSettings_Init, sub_821814B0, s);
    // HeapSize on made-up block headers (the heap's flags without the process-type check).
    for (int i = 0; i < 200; ++i) {
      Randomize(s, 0x200);
      Store32(base, s + 0x14, Load32(base, s + 0x14) & ~0x00040000u);
      SF3_RUN(HeapSize, sub_821848C0, s, 0, s + 0x100);
    }
    // The D3D state setters on a made-up device.
    const uint32_t dev = s + 0x1000;  // fields up to +0x32E0
    for (int i = 0; i < 60; ++i) {
      Randomize(dev, 0x3400);
      const uint32_t v = (Next() & 3) == 0 ? 0 : Next();
      SF3_RUN(D3DDevice_Set2948Bits0to2, sub_82186E60, dev, v);
      SF3_RUN(D3DDevice_Get2948Bits0to2, sub_82186E80, dev);
      SF3_RUN(D3DDevice_Set2948Bits3to10, sub_82186E90, dev, v);
      SF3_RUN(D3DDevice_Get2948Bits3to10, sub_82186EB0, dev);
      SF3_RUN(D3DDevice_Set293CBit3, sub_82186EC0, dev, v);
      SF3_RUN(D3DDevice_Get293CBit3, sub_82186EE8, dev);
      SF3_RUN(D3DDevice_Set2E4CBit31, sub_82186EF8, dev, v & 1);
      SF3_RUN(D3DDevice_Get2E4CBit31, sub_82186F78, dev);
      SF3_RUN(D3DDevice_Set2E48Bits5to7, sub_82186F88, dev, v);
    }
    // The scissor writer, with room in the command buffer so it never kicks.
    for (int i = 0; i < 300; ++i) {
      Randomize(dev, 0x3400);
      const uint32_t buffer = s + 0x5000;
      Store32(base, dev + 0x30, buffer);
      Store32(base, dev + 0x38, buffer + 0x2000);
      Store32(base, dev + 0x31CC, Next() % 5);
      if ((Next() & 3) == 0) {  // saved rectangles that match, for the bit-0x20 case
        for (uint32_t k = 0; k < 5; ++k)
          Store32(base, dev + 0x3098 + k * 4, (Next() & 1) ? 0 : Load32(base, dev + 0x31B8 + k * 4));
      }
      for (uint32_t k = 0; k < 4; ++k) {  // tile rectangles and offsets in a sensible range
        for (uint32_t j = 0; j < 4; ++j) Store32(base, dev + 0x31D0 + k * 16 + j * 4, Next() % 1400);
        Store32(base, dev + 0x32C0 + k * 8, Next() % 1400);
        Store32(base, dev + 0x32C4 + k * 8, Next() % 800);
      }
      auto coord = [&] { return uint32_t(int32_t(Next() % 1500) - 100); };
      SF3_RUN(D3DDevice_WriteTiledScissor, sub_82186B70, dev, coord(), coord(), coord(), coord());
    }
#undef SF3_RUN
  }
};

void RunSelfTestOnce(PPCContext& ctx, u8* base) {
  static std::atomic_flag tested;
  if (tested.test_and_set()) return;
  // Guest calls must run on the thread's own register file: save and restore it around the test.
  const PPCContext saved = ctx;
  const uint32_t scratch = Alloc(ctx, base, SelfTest::kScratch);
  if (scratch == 0) {
    REXLOG_WARN("[sf3 xapi] self-test: no memory");
  } else {
    SelfTest test{ctx, base, scratch};
    test.All();
    REXLOG_INFO("[sf3 xapi] self-test done: {} of {} runs differ", test.failures, test.runs);
    Free(ctx, base, scratch);
  }
  ctx = saved;
}

}  // namespace

// Logs the first call of each native function, to show which ones a session reached.
#define SF3_XAPI(name, symbol)                                                         \
  REX_HOOK_RAW(symbol) {                                                               \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                       \
    if (mode != Mode::kNative) {                                                       \
      if (mode == Mode::kCheck && std::string_view(#name) == "ReadFile")               \
        RunSelfTestOnce(ctx, base);                                                    \
      return __imp__##symbol(ctx, base);                                               \
    }                                                                                  \
    static std::atomic_flag called;                                                    \
    if (!called.test(std::memory_order_relaxed) && !called.test_and_set())             \
      REXLOG_INFO("[sf3 xapi] first call: " #name);                                    \
    Native_##name(ctx, base);                                                          \
  }
#define SF3_XAPI_CALLS(name, symbol)
#include "sites/retail/xapi_sites.h"

#endif  // SF3_RETAIL
