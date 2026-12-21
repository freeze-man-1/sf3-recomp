// sf3 - controller remapping. See sf3_pad.h.

#include "sf3_pad.h"

#include <rex/driver_module.h>
#include <rex/driver_registration.h>
#include <rex/hid/input_driver.h>
#include <rex/logging/log_category.h>
#include <rex/module.h>
#include <rex/settings_registry.h>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <map>
#include <memory>
#include <mutex>
#include <string>

namespace sf3::pad {
namespace {

struct Info {
  const char* name;
  const char* setting;
  const char* label;
  const char* short_name;
  uint16_t bit;  // rex::hid::PadButton, 0 for a trigger
};

using rex::hid::PadButton;
constexpr Info kInfo[kCount] = {
    {"A", "sf3.pad_a", "A", "A", rex::hid::kPadA},
    {"B", "sf3.pad_b", "B", "B", rex::hid::kPadB},
    {"X", "sf3.pad_x", "X", "X", rex::hid::kPadX},
    {"Y", "sf3.pad_y", "Y", "Y", rex::hid::kPadY},
    {"LB", "sf3.pad_lb", "LB", "LB", rex::hid::kPadLeftShoulder},
    {"RB", "sf3.pad_rb", "RB", "RB", rex::hid::kPadRightShoulder},
    {"LT", "sf3.pad_lt", "LT", "LT", 0},
    {"RT", "sf3.pad_rt", "RT", "RT", 0},
    {"Start", "sf3.pad_start", "Start", "Start", rex::hid::kPadStart},
    {"Back", "sf3.pad_back", "Back", "Back", rex::hid::kPadBack},
    {"LS", "sf3.pad_ls", "Left stick press", "L3", rex::hid::kPadLeftThumb},
    {"RS", "sf3.pad_rs", "Right stick press", "R3", rex::hid::kPadRightThumb},
    {"Up", "sf3.pad_up", "D-pad up", "Up", rex::hid::kPadDPadUp},
    {"Down", "sf3.pad_down", "D-pad down", "Down", rex::hid::kPadDPadDown},
    {"Left", "sf3.pad_left", "D-pad left", "Left", rex::hid::kPadDPadLeft},
    {"Right", "sf3.pad_right", "D-pad right", "Right", rex::hid::kPadDPadRight},
};

// The map packed four bits an input, so a pad read takes it in one load.
uint64_t Pack(const Map& map) {
  uint64_t v = 0;
  for (int i = 0; i < kCount; ++i) v |= static_cast<uint64_t>(map[i] & 0xF) << (4 * i);
  return v;
}
Map Unpack(uint64_t v) {
  Map map;
  for (int i = 0; i < kCount; ++i) map[i] = static_cast<Input>((v >> (4 * i)) & 0xF);
  return map;
}
std::atomic<uint64_t> g_map{Pack(Identity())};

// XInput's threshold for a trigger read as a button.
constexpr uint8_t kTriggerThreshold = 30;

// The game's inputs from the pad's own: each of the game's inputs reads the button the map names.
rex::hid::PadState Remap(const rex::hid::PadState& in, const Map& map) {
  rex::hid::PadState out = in;
  uint16_t remapped = 0;
  for (const Info& i : kInfo) remapped |= i.bit;
  out.buttons = static_cast<uint16_t>(in.buttons & ~remapped);
  out.left_trigger = out.right_trigger = 0;
  auto level = [&](Input source) -> uint8_t {  // 0..255
    if (source == kLT) return in.left_trigger;
    if (source == kRT) return in.right_trigger;
    return (in.buttons & kInfo[source].bit) ? 255 : 0;
  };
  for (int game = 0; game < kCount; ++game) {
    const uint8_t v = level(map[game]);
    const bool analog = map[game] == kLT || map[game] == kRT;
    if (game == kLT) {
      out.left_trigger = v;
    } else if (game == kRT) {
      out.right_trigger = v;
    } else if (analog ? v > kTriggerThreshold : v != 0) {
      out.buttons |= kInfo[game].bit;
    }
  }
  return out;
}

uint16_t RemapPresses(uint16_t presses, const Map& map) {
  uint16_t out = presses;
  for (const Info& i : kInfo) out &= ~i.bit;
  for (int game = 0; game < kCount; ++game) {
    const uint16_t source = kInfo[map[game]].bit;
    if (source && (presses & source) && kInfo[game].bit) out |= kInfo[game].bit;
  }
  return out;
}

rex::IInterfaceFactory* g_factory = nullptr;

class Driver final : public rex::hid::IInputDriver {
 public:
  std::string_view GetName() const override { return "sdl3"; }

  rex::Result<void> Initialize(rex::IDriverContext& context) override {
    if (!g_factory) return rex::Err(rex::ErrorCategory::kNotFound, "sf3 pad: no interface factory");
    for (rex::IDriverModule* module : g_factory->FindAll<rex::IDriverModule>()) {
      for (const rex::DriverRegistration& r : module->GetDrivers()) {
        if (r.type != rex::DriverType::kInput || r.name != "sdl3" || r.create == &Create) continue;
        inner_owner_ = r.create();
      }
    }
    if (!inner_owner_)
      return rex::Err(rex::ErrorCategory::kNotFound, "sf3 pad: ReXGlue's SDL3 driver (rexhid-sdl3) not loaded");
    inner_ = static_cast<rex::hid::IInputDriver*>(inner_owner_.get());
    Reload();
    REXLOG_INFO("[sf3 pad] ReXGlue's SDL3 pads, with the controller mapping of sf3.pad_*");
    return inner_->Initialize(context);
  }
  void Shutdown() override { inner_->Shutdown(); }

  rex::u64 GetDeviceRevision() const override { return inner_->GetDeviceRevision(); }
  void EnumerateDevices(std::vector<rex::hid::PadDevice>& out) override {
    inner_->EnumerateDevices(out);
  }
  rex::Result<rex::hid::PadState> GetDeviceState(rex::hid::PadDeviceID id) override {
    auto state = inner_->GetDeviceState(id);
    if (!state) return state;
    const rex::hid::PadState out = Remap(*state, Unpack(g_map.load(std::memory_order_relaxed)));
    // SF3_PAD_LOG=1 logs each change of a pad's buttons, as the pad has them and as the game gets
    // them.
    if (log_) {
      std::lock_guard lock(log_mutex_);
      auto& [last_in, last_out] = last_[id.value];
      if (state->buttons != last_in || out.buttons != last_out) {
        REXLOG_INFO("[sf3 pad] pad {}: buttons 0x{:04x} -> the game's 0x{:04x}", id.value,
                    state->buttons, out.buttons);
        last_in = state->buttons;
        last_out = out.buttons;
      }
    }
    return out;
  }
  rex::Result<rex::hid::PadCapabilities> GetDeviceCapabilities(rex::hid::PadDeviceID id) override {
    return inner_->GetDeviceCapabilities(id);
  }
  rex::Result<void> SetDeviceVibration(rex::hid::PadDeviceID id,
                                       const rex::hid::PadVibration& vibration) override {
    return inner_->SetDeviceVibration(id, vibration);
  }
  rex::u16 TakeDevicePresses(rex::hid::PadDeviceID id) override {
    return RemapPresses(inner_->TakeDevicePresses(id), Unpack(g_map.load(std::memory_order_relaxed)));
  }

  static std::unique_ptr<rex::IDriver> Create() { return std::make_unique<Driver>(); }

 private:
  std::unique_ptr<rex::IDriver> inner_owner_;
  rex::hid::IInputDriver* inner_ = nullptr;
  const bool log_ = [] {
    const char* v = std::getenv("SF3_PAD_LOG");
    return v && *v == '1';
  }();
  std::mutex log_mutex_;
  std::map<uint64_t, std::pair<uint16_t, uint16_t>> last_;  // per pad: as it has, as the game gets
};

constexpr rex::DriverRegistration kDrivers[] = {
    {rex::DriverType::kInput, "sdl3", rex::GraphicsFamily::kNone, &Driver::Create}};

class Module final : public rex::IModule, public rex::IDriverModule {
 public:
  REX_MODULE_SERVES(rex::IDriverModule)
  std::string_view GetName() const override { return "sf3pad"; }
  rex::Result<void> Connect(rex::IInterfaceFactory& factory) override {
    g_factory = &factory;
    return {};
  }
  void Disconnect() override { g_factory = nullptr; }
  rex::Result<void> Init() override { return {}; }
  void Shutdown() override {}
  rex::IInterface* QueryInterface(std::string_view name, rex::u32 version) override {
    return rex::FindModuleInterface<rex::IDriverModule>(*this, name, version);
  }
  std::span<const rex::DriverRegistration> GetDrivers() const override { return kDrivers; }
};

}  // namespace

const char* Name(Input input) { return kInfo[input].name; }
const char* SettingName(Input input) { return kInfo[input].setting; }
const char* Label(Input input) { return kInfo[input].label; }
const char* Short(Input input) { return kInfo[input].short_name; }

std::optional<Input> Parse(std::string_view text) {
  for (int i = 0; i < kCount; ++i) {
    const std::string_view name = kInfo[i].name;
    if (name.size() == text.size() &&
        std::equal(name.begin(), name.end(), text.begin(), [](char a, char b) {
          return std::tolower(static_cast<unsigned char>(a)) ==
                 std::tolower(static_cast<unsigned char>(b));
        }))
      return static_cast<Input>(i);
  }
  return std::nullopt;
}

Map Identity() {
  Map map;
  for (int i = 0; i < kCount; ++i) map[i] = static_cast<Input>(i);
  return map;
}

Map Current() { return Unpack(g_map.load()); }

void Reload() {
  Map map = Identity();
  auto& settings = REX_SETTINGS();
  for (int i = 0; i < kCount; ++i) {
    auto s = settings.Find(kInfo[i].setting);
    if (!s) continue;
    if (auto input = Parse((*s)->GetText())) map[i] = *input;
  }
  g_map.store(Pack(map));
  std::string text;
  for (int i = 0; i < kCount; ++i) {
    if (map[i] == i) continue;
    if (!text.empty()) text += ", ";
    text += std::string(kInfo[i].name) + " <- " + kInfo[map[i]].name;
  }
  REXLOG_INFO("[sf3 pad] controller mapping: {}", text.empty() ? "as the Xbox 360" : text);
}

rex::IModule& GetModule() {
  static Module module;
  return module;
}

Physical ReadPhysical() {
  struct ButtonMap {
    SDL_GamepadButton button;
    uint32_t bit;
  };
  static constexpr ButtonMap kButtons[] = {
      {SDL_GAMEPAD_BUTTON_SOUTH, 1u << kA},
      {SDL_GAMEPAD_BUTTON_EAST, 1u << kB},
      {SDL_GAMEPAD_BUTTON_WEST, 1u << kX},
      {SDL_GAMEPAD_BUTTON_NORTH, 1u << kY},
      {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 1u << kLB},
      {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 1u << kRB},
      {SDL_GAMEPAD_BUTTON_START, 1u << kStart},
      {SDL_GAMEPAD_BUTTON_BACK, 1u << kBack},
      {SDL_GAMEPAD_BUTTON_LEFT_STICK, 1u << kLS},
      {SDL_GAMEPAD_BUTTON_RIGHT_STICK, 1u << kRS},
      {SDL_GAMEPAD_BUTTON_DPAD_UP, 1u << kUp},
      {SDL_GAMEPAD_BUTTON_DPAD_DOWN, 1u << kDown},
      {SDL_GAMEPAD_BUTTON_DPAD_LEFT, 1u << kLeft},
      {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 1u << kRight},
      {SDL_GAMEPAD_BUTTON_GUIDE, kGuideBit},
  };
  Physical p;
  // The hid driver refreshes SDL only when the game reads a pad, and the SDK stops those reads
  // while a menu holds the input (and before the game runs). Refresh here.
  SDL_UpdateGamepads();
  int count = 0;
  if (SDL_JoystickID* ids = SDL_GetGamepads(&count)) {
    for (int i = 0; i < count; ++i) {
      SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
      if (!pad) continue;
      for (const ButtonMap& m : kButtons) {
        if (SDL_GetGamepadButton(pad, m.button)) p.held |= m.bit;
      }
      if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) > 32767 * 0.3f) p.held |= 1u << kLT;
      if (SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) > 32767 * 0.3f) p.held |= 1u << kRT;
      const float x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
      const float y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
      if (std::abs(x) > std::abs(p.lx)) p.lx = x;
      if (std::abs(y) > std::abs(p.ly)) p.ly = y;
    }
    SDL_free(ids);
  }
  return p;
}

void FeedImGui(ImGuiIO& io, const Physical& pads, bool active) {
  static bool fed = false;
  if (!active && !fed) return;
  if (active) {
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
    io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
  }
  const uint32_t held = active ? pads.held : 0;
  struct KeyMap {
    Input input;
    ImGuiKey key;
  };
  static constexpr KeyMap kKeys[] = {
      {kA, ImGuiKey_GamepadFaceDown},       {kB, ImGuiKey_GamepadFaceRight},
      {kX, ImGuiKey_GamepadFaceLeft},       {kY, ImGuiKey_GamepadFaceUp},
      {kUp, ImGuiKey_GamepadDpadUp},        {kDown, ImGuiKey_GamepadDpadDown},
      {kLeft, ImGuiKey_GamepadDpadLeft},    {kRight, ImGuiKey_GamepadDpadRight},
      {kLB, ImGuiKey_GamepadL1},            {kRB, ImGuiKey_GamepadR1},
      {kLT, ImGuiKey_GamepadL2},            {kRT, ImGuiKey_GamepadR2},
      {kBack, ImGuiKey_GamepadBack},        {kStart, ImGuiKey_GamepadStart},
  };
  for (const KeyMap& m : kKeys) io.AddKeyEvent(m.key, (held >> m.input) & 1);
  constexpr float kDead = 0.35f;
  auto axis = [&](ImGuiKey key, float v) {
    const float a = active && v > kDead ? (v - kDead) / (1 - kDead) : 0.0f;
    io.AddKeyAnalogEvent(key, a > 0, a);
  };
  axis(ImGuiKey_GamepadLStickLeft, -pads.lx);
  axis(ImGuiKey_GamepadLStickRight, pads.lx);
  axis(ImGuiKey_GamepadLStickUp, -pads.ly);
  axis(ImGuiKey_GamepadLStickDown, pads.ly);
  fed = active;
}

}  // namespace sf3::pad
