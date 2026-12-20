// Native versions of the kernel and XAM imports that ReXGlue 0.14 leaves as placeholders.
//
// The game calls every import through a stub (82560DE4..82561844 in the retail build); the
// recompiled code calls ReXGlue's __imp__<name> directly, and for all but these three that is a
// real C++ implementation. ReXGlue's placeholders (REX_EXPORT_STUB) log once and return without
// setting r3, so the caller sees its own first argument as the result. These define the result.
// Defining __imp__<name> here replaces ReXGlue's definition for the recompiled code
// (docs/site/pages/codegen/hooks.md, "Replacing a kernel export").

#include <atomic>
#include <cstring>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

namespace {

// Clears a 32-bit guest value (zero is the same in either byte order).
void ClearU32(rex::u8* base, uint32_t address) {
  if (address) std::memset(base + address, 0, 4);
}

void LogOnce(std::atomic_flag& seen, const char* what) {
  if (!seen.test_and_set()) REXLOG_INFO("[sf3] {}", what);
}

}  // namespace

// BOOL XCustomGetLastActionPress(DWORD* user_index, DWORD* action_id, DWORD* flags)
// Reports the last custom Guide action the player picked. Nothing adds custom actions here, so
// no action was pressed: FALSE, outputs cleared. The game calls it from its notification loop
// (retail 82180E54) and stores the result.
REX_HOOK_RAW(__imp__XCustomGetLastActionPress) {
  static std::atomic_flag seen;
  LogOnce(seen, "XCustomGetLastActionPress: no custom actions");
  ClearU32(base, ctx.r3.u32);
  ClearU32(base, ctx.r4.u32);
  ClearU32(base, ctx.r5.u32);
  ctx.r3.u64 = 0;
}

// XAM ordinal 0x1D7, "Refresh". The game (retail wrapper 82181A78) creates a 384x128 A8R8G8B8
// texture, locks it, and asks this to fill it; a nonzero result means failure, and the game then
// frees the texture and carries on without it. There is nothing to fill it with, so report
// failure, which is what the game already got by accident from the placeholder.
REX_HOOK_RAW(__imp__Refresh) {
  static std::atomic_flag seen;
  LogOnce(seen, "Refresh: no image, reporting failure");
  ctx.r3.u64 = 0x80004005;  // E_FAIL
}

// NTSTATUS XeKeysGetKey(u16 key, void* buffer, u32* buffer_size)
// Console keys do not exist here. Report failure and an empty buffer instead of the
// placeholder's accidental success (r3 = the key number, a positive status).
REX_HOOK_RAW(__imp__XeKeysGetKey) {
  static std::atomic_flag seen;
  LogOnce(seen, "XeKeysGetKey: no console keys");
  ClearU32(base, ctx.r5.u32);
  ctx.r3.u64 = 0xC0000001;  // STATUS_UNSUCCESSFUL
}
