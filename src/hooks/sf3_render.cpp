// sf3 - battle rendering without 4x MSAA and predicated tiling (setting sf3.battle_msaa), retail.
//
// The game draws its 3D scenes through a render-target object whose mode comes from a static
// table at 8201AF48: five 80-byte entries of width, height, tile count, multisample type
// (D3DMULTISAMPLE_*: 0 none, 1 2x, 2 4x) and up to four tile rectangles (x1, y1, x2, y2):
//
//   0  1280x720, 2 tiles (horizontal halves), 2x      3  1280x720, 4 tiles (320-wide strips), 4x
//   1  1280x720, 2 tiles (vertical halves),   2x      4   640x480, 1 tile, 4x
//   2  1280x720, 3 tiles (horizontal thirds), 4x
//
// 821E36C0(object, mode) sets a mode: it releases the object's surfaces, sizes new EDRAM render
// targets from the entry's largest tile and multisample type (821E3650, then 821974A8, which takes
// the type as is), and 821E39E8 (each frame) binds them and calls D3D's BeginTiling (8218A3B8:
// flags, count, rectangles, clear colour, clear depth, stencil) with the entry's tiles. Battles use
// mode 3, so every scene draw is replayed for four strips, each resolved on its own: on the host
// GPU about half of a battle frame (RenderDoc capture, 2026-12-18; see NOTES.md).
//
// With sf3.battle_msaa off (the default), a 1280x720 entry is rewritten just before the game sets
// it to one tile covering the screen with no multisampling. 1280x720 colour and depth without
// MSAA (about 7 MB) fit the 10 MB EDRAM in one piece, and the surfaces, the tile and the resolves
// all follow from the entry, so the scene is drawn once, without the per-strip resolves.

#ifdef SF3_RETAIL

#include <cstdint>

#include <rex/kernel/guest_memory.h>
#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "../native/sf3_native_gpu.h"
#include "sf3_settings.h"

extern "C" void __imp__sub_821E36C0(PPCContext& __restrict, u8*);
extern "C" void sub_821E36C0(PPCContext& __restrict, u8*);

namespace {

constexpr uint32_t kModeTable = 0x8201AF48;
constexpr uint32_t kModeSize = 80;
constexpr uint32_t kModes = 5;

// Read when the game sets the mode, once at start-up, so a change takes effect at the next start.
// The native renderer draws one untiled pass and has no MSAA surfaces: always off there.
bool MsaaOff() { return !Sf3Config().battle_msaa.Get() || sf3::native::Enabled(); }

}  // namespace

// Set the render-target object's mode (object, mode).
REX_HOOK_RAW(sub_821E36C0) {
  const uint32_t mode = ctx.r4.u32;
  if (MsaaOff() && mode < kModes) {
    const uint32_t entry = kModeTable + mode * kModeSize;
    const uint32_t width = sf3::Load32(base, entry), height = sf3::Load32(base, entry + 4);
    if (width == 1280 && height == 720 &&
        (sf3::Load32(base, entry + 8) != 1 || sf3::Load32(base, entry + 12) != 0)) {
      REXLOG_INFO("[sf3 render] mode {}: {} tiles with multisample type {} -> 1 tile without MSAA",
                  mode, sf3::Load32(base, entry + 8), sf3::Load32(base, entry + 12));
      // The table is in .rdata, which the title maps read-only: open it for the rewrite.
      auto* memory = REX_GUEST_MEMORY();
      if (!memory || !memory->Protect(entry, kModeSize, rex::kernel::GuestProtect::kReadWrite)) {
        REXLOG_WARN("[sf3 render] the mode table cannot be made writable; MSAA stays on");
        return __imp__sub_821E36C0(ctx, base);
      }
      sf3::Store32(base, entry + 8, 1);
      sf3::Store32(base, entry + 12, 0);
      const uint32_t rect[4] = {0, 0, width, height};
      for (uint32_t i = 0; i < 4; ++i) sf3::Store32(base, entry + 16 + i * 4, rect[i]);
      for (uint32_t i = 4; i < 16; ++i) sf3::Store32(base, entry + 16 + i * 4, 0);
      (void)memory->Protect(entry, kModeSize, rex::kernel::GuestProtect::kReadOnly);
    }
  }
  __imp__sub_821E36C0(ctx, base);
}

#endif  // SF3_RETAIL
