// sf3 - Direct3D without its GPU command buffer (sf3_native_d3d.cpp). Retail build.

#pragma once

#include <stop_token>

namespace rex {
class IGuestInterrupts;
}

namespace sf3::native::d3d {

/** With the native renderer, unless SF3_D3D_DIRECT=0: Direct3D writes no draws and submits nothing. */
bool Direct();

/** The game's frame ended (its present): waits for the guest's next vblank, the pace. */
void OnFrame();

/**
 * The GPU interrupt thread's body (sf3_native_driver.cpp starts it): raises interrupt 1 for each
 * queued Direct3D callback, as the GPU would, until stop is requested.
 */
void RunInterrupts(rex::IGuestInterrupts& interrupts, std::stop_token stop);

}  // namespace sf3::native::d3d
