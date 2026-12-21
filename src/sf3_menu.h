// sf3 - in-game menu overlay (Escape, Guide or Back+Start): Resume, Settings, Achievements,
// Back to launcher, Quit.
#pragma once

#include <rex/hid/input_system.h>
#include <rex/result.h>
#include <rex/ui/ui_system.h>

/** Adds the menu overlay and its hotkey setting ui.bind.menu. Call from OnInit. */
namespace rex::gpu {
class IGraphicsSystem;
}

rex::Result<void> AddSf3Menu(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
                             rex::gpu::IGraphicsSystem& graphics);
