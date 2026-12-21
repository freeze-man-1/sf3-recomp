// sf3 - controller remapping, and the controllers as the menus read them.
//
// The game reads its pads through ReXGlue's input system, which reads them from its SDL3 driver.
// sf3_pad.cpp registers a driver of the same name ("sdl3") that wraps ReXGlue's and changes each
// pad's buttons before the input system (and so the game) sees them: the game's A is whatever
// button sf3.pad_a names, and so on. The keyboard is not a driver (ReXGlue makes it a pad of its
// own from the hid.keybind_* settings), so this leaves it alone.
//
// The menus (launcher, in-game menu) read the controllers straight from SDL instead, without the
// remapping: they always choose with A and go back with B, so a mapping can never lock them out.
#pragma once

#include <array>
#include <cstdint>
#include <optional>
#include <string_view>

struct ImGuiIO;

namespace rex {
class IModule;
}

namespace sf3::pad {

/** The pad inputs that can be remapped, in the order of the settings and the Controls list. */
enum Input : uint8_t {
  kA,
  kB,
  kX,
  kY,
  kLB,
  kRB,
  kLT,
  kRT,
  kStart,
  kBack,
  kLS,
  kRS,
  kUp,
  kDown,
  kLeft,
  kRight,
  kCount
};

/** The setting's text for an input ("A", "LB", "Up"...), also its setting name sf3.pad_<lower>. */
const char* Name(Input input);
/** The setting for the game's input: "sf3.pad_a" ... */
const char* SettingName(Input input);
/** How the button is shown: "A", "LB", "Left stick press", "D-pad up"... */
const char* Label(Input input);
/** Short form for buttons drawn small: "A", "LB", "L3", "Up"... */
const char* Short(Input input);
std::optional<Input> Parse(std::string_view text);

/** For each of the game's inputs, the controller button that drives it. */
using Map = std::array<Input, kCount>;
Map Identity();
Map Current();
/** Reads sf3.pad_* from the settings and uses them from the next pad read on. Any thread. */
void Reload();

/** The module serving the wrapping driver. The app registers it and loads rexhid-sdl3. */
rex::IModule& GetModule();

/** The controllers as they are, read from SDL: bit i is Input i held on any pad, bit 16 Guide. */
struct Physical {
  uint32_t held = 0;
  float lx = 0, ly = 0;  // the left stick, -1..1, the one furthest from the centre
};
constexpr uint32_t kGuideBit = 1u << 16;
Physical ReadPhysical();

/**
 * Drives ImGui's gamepad navigation with the controllers (A choose, B back, D-pad and left stick
 * move, LB/RB for tabs). With active false it releases whatever it pressed. UI thread.
 */
void FeedImGui(ImGuiIO& io, const Physical& pads, bool active);

}  // namespace sf3::pad
