// sf3 - the native renderer (replacing ReXGlue's Xenos GPU emulation), step 4: the skeleton.
//
// With SF3_NATIVE_GPU=1 ReXGlue runs its null Xenos driver, which keeps the game's fences,
// interrupts and VdSwap working but draws nothing, and this renderer owns the window instead: its
// own Vulkan instance, device and swap chain on the window's X11 or Wayland handles, presented by
// its own thread from before the launcher until the game stops. Each frame is a clear, its colour
// following the game's frames (counted at 821AA610, just before VdSwap), with ReXGlue's ImGui
// overlays (the launcher, the in-game menu, the FPS counter) on top. The game's draws come in
// later steps (ROADMAP.md, "Native renderer").
#pragma once

#include <string>
#include <vector>

namespace rex::ui {
class IUISystem;
}
namespace rex::gpu {
class IGraphicsSystem;
}

namespace sf3::native {

// SF3_NATIVE_GPU=1. Read once.
bool Enabled();

// Starts the renderer and its present thread. Called on the main thread once the app has started
// (the window is open), before the launcher.
void Attach(rex::ui::IUISystem& ui, rex::gpu::IGraphicsSystem& graphics);

// Stops the present thread. Called on the main thread after the game stops (Sf3App::OnStop),
// before the window closes. Does nothing when not started.
void Detach();

// The GPUs Vulkan lists, in its order (gpu.vulkan.device indexes this list), once the renderer
// has started; empty before, or when not native. Safe from any thread.
std::vector<std::string> GpuNames();

// One game frame: counts it. Called on the game's render thread from the 821AA610 hook; never
// waits for the display.
void OnFrame();

}  // namespace sf3::native
