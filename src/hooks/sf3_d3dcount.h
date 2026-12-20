// sf3 - counts of the calls into the game's D3D library, for naming its API (SF3_D3D_COUNT=1).
#pragma once

#include <atomic>
#include <cstdint>

struct PPCContext;

namespace sf3::d3dcount {

/** The D3D library and XGraphics: from the first device function to the end of XGraphics (the
 *  draw functions sit at 82225xxx, past the device functions). */
constexpr uint32_t kLo = 0x82186B60;
constexpr uint32_t kHi = 0x82270000;

/** True with SF3_D3D_COUNT=1; read once, at start-up. */
extern const bool g_on;

/** Counts a call to the function at address (any address; outside the library it is ignored). */
void Hit(uint32_t address, const PPCContext& ctx);

/** Called once a frame, at the present; logs every 10 s. */
void OnFrame();

}  // namespace sf3::d3dcount

#define SF3_D3D_COUNT_HIT(address, ctx)                                    \
  do {                                                                     \
    if (::sf3::d3dcount::g_on && (address) >= ::sf3::d3dcount::kLo &&      \
        (address) < ::sf3::d3dcount::kHi) [[unlikely]]                     \
      ::sf3::d3dcount::Hit((address), (ctx));                              \
  } while (0)
