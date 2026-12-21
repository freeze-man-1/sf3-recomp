// sf3 - battle movement options (sf3_battleqol.cpp, retail only).
#pragma once

namespace rex::hid {
class IInputSystem;
}
namespace rex::ui {
class IUISystem;
}

namespace sf3::battleqol {

// Gives click-to-move the mouse, and the UI to know when an overlay (the menu) has it. Call before
// the title runs; a build without the retail hooks ignores it.
void Attach(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input);

}  // namespace sf3::battleqol
