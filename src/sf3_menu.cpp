// sf3 - in-game menu: Escape (ui.bind.menu), or Guide / Back+Start on a controller, opens
// Resume / Settings / Achievements / Back to launcher / Quit.
//
// The game keeps running behind the menu; the menu only takes the input. Back to launcher restarts
// the process with SF3_SHOW_LAUNCHER=1, which shows the launcher even when sf3.skip_launcher is on.
//
// Settings opens the SDK settings overlay, and Achievements the SDK achievements overlay (also F7,
// sf3_achievements.cpp); neither has a close button of its own or blocks game input. While one is
// open from the menu, a small bar (OverlayBar) blocks the game input and offers "Back to menu";
// Escape or B also go back.
//
// The SDK hides pads from everything while a menu is open, so PadWatcher reads the controllers
// straight from SDL: it opens the menu, and while a menu holds the input it feeds the pad to ImGui
// so the menu and the settings can be used with a controller.

#include "sf3_menu.h"
#include "sf3_settings.h"
#include "sf3_achievements.h"

#include <rex/app/app.h>
#include <rex/platform/process.h>
#include <rex/gpu/graphics_system.h>
#include <rex/settings_registry.h>
#include <rex/hid/input_system.h>
#include <rex/input_keys.h>
#include <rex/logging/log_category.h>

#include <imgui.h>

#include <SDL3/SDL.h>

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdint>
#include <cstdlib>
#include <memory>
#include <string>
#include <thread>
#include <vector>

namespace {

constexpr ImVec4 kPanel{0.085f, 0.10f, 0.16f, 0.97f};
constexpr ImVec4 kPanelHi{0.13f, 0.15f, 0.23f, 1.0f};
constexpr ImVec4 kGold{0.91f, 0.74f, 0.36f, 1.0f};
constexpr ImVec4 kGoldDim{0.62f, 0.50f, 0.25f, 1.0f};
constexpr ImVec4 kText{0.90f, 0.91f, 0.95f, 1.0f};
constexpr ImVec4 kTextDim{0.58f, 0.61f, 0.70f, 1.0f};
constexpr ImVec4 kBad{0.95f, 0.45f, 0.42f, 1.0f};

// The SDK overlay open from the menu ("settings" or "achievements"), else null. UI thread only.
const char* g_from_menu = nullptr;
// ImGui frame the menu last drew in, -1 before it ever showed. UI thread only.
int g_menu_frame = -1;

bool PadBackPressed() {
  return ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) && !ImGui::IsAnyItemActive() &&
         !ImGui::IsPopupOpen("", ImGuiPopupFlags_AnyPopupId);
}

// Shown under an SDK overlay while it is open from the menu.
class OverlayBar final : public rex::ui::DialogBase {
 public:
  // window: the overlay's ImGui window, which gets the focus.
  OverlayBar(rex::ui::IUISystem& ui, const char* window) : ui_(ui), window_(window) {}

  bool Draw(ImGuiIO& io) override {
    // Gone when Escape went back to the menu, or when F4 or F7 closed the overlay.
    if (!g_from_menu || !ui_.IsAnyOverlayVisible()) {
      g_from_menu = nullptr;
      return false;
    }
    if (first_frame_) {
      ImGui::SetWindowFocus(window_);
      first_frame_ = false;
    }
    bool back = PadBackPressed();
    ImGui::SetNextWindowPos({io.DisplaySize.x * 0.5f, io.DisplaySize.y - 16.0f}, ImGuiCond_Always,
                            {0.5f, 1.0f});
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kPanel);
    ImGui::PushStyleColor(ImGuiCol_Border, kGoldDim);
    ImGui::PushStyleColor(ImGuiCol_Text, kText);
    ImGui::PushStyleColor(ImGuiCol_Button, kPanelHi);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{0.20f, 0.23f, 0.34f, 1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kGoldDim);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {16, 10});
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.2f);
    ImGui::Begin("##sf3_settings_bar", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
    if (ImGui::Button("Back to menu", {180, 36})) back = true;
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (36 - ImGui::GetTextLineHeight()) * 0.5f);
    ImGui::TextColored(kTextDim, "Esc or B on a controller");
    ImGui::End();
    ImGui::PopFont();
    ImGui::PopStyleVar(2);
    ImGui::PopStyleColor(6);
    if (back) {
      ui_.ShowOverlay(g_from_menu, false);
      g_from_menu = nullptr;
      ui_.ShowOverlay("menu", true);
      return false;
    }
    return true;
  }

 private:
  rex::ui::IUISystem& ui_;
  const char* window_;
  bool first_frame_ = true;
};

// overlay: the SDK overlay's name; window: its ImGui window.
void OpenFromMenu(rex::ui::IUISystem& ui, const char* overlay, const char* window) {
  ui.ShowOverlay("menu", false);
  if (g_from_menu && g_from_menu != overlay) ui.ShowOverlay(g_from_menu, false);
  ui.ShowOverlay(overlay, true);
  if (!g_from_menu) ui.AddDialog(std::make_unique<OverlayBar>(ui, window));
  g_from_menu = overlay;
}
void OpenSettingsFromMenu(rex::ui::IUISystem& ui) {
  OpenFromMenu(ui, "settings", "Settings##rex");
}
void OpenAchievementsFromMenu(rex::ui::IUISystem& ui) {
  OpenFromMenu(ui, "achievements", "Achievements##overlay");
}

// Writes a setting now and saves it to the config file, so it stays on for the next start.
void SetAndSave(const char* name, const char* text) {
  auto& settings = REX_SETTINGS();
  if (auto r = settings.SetText(rex::SettingLayer::kRuntime, name, text); !r) return;
  if (auto config = settings.Find("app.config_file")) {
    if (auto r = settings.Save((*config)->GetText()); !r) {
      REXLOG_WARN("[sf3] could not save {}", name);
    }
  }
}

// The game's frame rate in the top right corner, while sf3.show_fps is on.
class FpsCounter final : public rex::ui::DialogBase {
 public:
  explicit FpsCounter(rex::gpu::IGraphicsSystem& graphics) : graphics_(graphics) {}

  bool Draw(ImGuiIO& io) override {
    if (!Sf3Config().show_fps.Get()) return true;
    const rex::gpu::FrameStats stats = graphics_.GetFrameStats();
    if (stats.frame_count == 0) return true;
    ImGui::SetNextWindowPos({io.DisplaySize.x - 10, 10}, ImGuiCond_Always, {1, 0});
    ImGui::SetNextWindowBgAlpha(0.45f);
    ImGui::Begin("##sf3_fps", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs |
                     ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_AlwaysAutoResize |
                     ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav);
    ImGui::Text("%.0f FPS  %.1f ms", stats.fps, stats.frame_time_ms);
    ImGui::End();
    return true;
  }

 private:
  rex::gpu::IGraphicsSystem& graphics_;
};

class Sf3Menu final : public rex::ui::DialogBase {
 public:
  explicit Sf3Menu(rex::ui::IUISystem& ui) : ui_(ui) {}
  void OnShow() override {
    confirm_ = Confirm::kNone;
    focus_first_ = true;
  }

  // Escape while an overlay is open from the menu goes back to the menu.
  bool OnToggle() override {
    if (g_from_menu) {
      ui_.ShowOverlay(g_from_menu, false);
      g_from_menu = nullptr;
    }
    return false;
  }

  bool Draw(ImGuiIO& io) override {
    g_menu_frame = ImGui::GetFrameCount();
    // Dim the game behind the menu.
    ImGui::GetBackgroundDrawList()->AddRectFilled({0, 0}, io.DisplaySize,
                                                  IM_COL32(0, 0, 0, 150));
    bool open = true;
    const ImVec2 size{360, confirm_ == Confirm::kNone ? 359.0f : 240.0f};
    ImGui::SetNextWindowPos({io.DisplaySize.x * 0.5f, io.DisplaySize.y * 0.5f}, ImGuiCond_Always,
                            {0.5f, 0.5f});
    ImGui::SetNextWindowSize(size);
    ImGui::PushStyleColor(ImGuiCol_WindowBg, kPanel);
    ImGui::PushStyleColor(ImGuiCol_Border, kGoldDim);
    ImGui::PushStyleColor(ImGuiCol_Text, kText);
    ImGui::PushStyleColor(ImGuiCol_Button, kPanelHi);
    ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{0.20f, 0.23f, 0.34f, 1});
    ImGui::PushStyleColor(ImGuiCol_ButtonActive, kGoldDim);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 8.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 1.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, {24, 20});
    ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
    ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {8, 10});
    ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.25f);
    ImGui::Begin("##sf3_menu", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                     ImGuiWindowFlags_NoSavedSettings);

    const float width = ImGui::GetContentRegionAvail().x;
    const ImVec2 button{width, 44};
    const bool pad_back = PadBackPressed();
    if (focus_first_) {
      ImGui::SetWindowFocus();
    }
    if (confirm_ == Confirm::kNone) {
      ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.6f);
      ImGui::TextColored(kGold, "Menu");
      ImGui::PopFont();
      ImGui::Spacing();
      if (focus_first_) {
        ImGui::SetKeyboardFocusHere();
        ImGui::SetNavCursorVisible(true);
        focus_first_ = false;
      }
      if (ImGui::Button("Resume", button) || pad_back) open = false;
      if (ImGui::Button("Settings", button)) {
        // Hiding the menu from inside its own Draw is safe; ShowOverlay only edits the list.
        rex::ui::IUISystem& ui = ui_;
        ui.PostTask([&ui] { OpenSettingsFromMenu(ui); });
      }
      const sf3::achievements::Count count = sf3::achievements::Counted();
      char achievements[64];
      std::snprintf(achievements, sizeof(achievements), "Achievements  %zu/%zu", count.unlocked,
                    count.total);
      if (ImGui::Button(achievements, button)) {
        rex::ui::IUISystem& ui = ui_;
        ui.PostTask([&ui] { OpenAchievementsFromMenu(ui); });
      }
      bool show_fps = Sf3Config().show_fps.Get();
      if (ImGui::Checkbox("Show FPS", &show_fps)) {
        SetAndSave("sf3.show_fps", show_fps ? "true" : "false");
      }
      if (ImGui::Button("Back to launcher", button)) {
        confirm_ = Confirm::kLauncher;
        focus_first_ = true;
      }
      if (ImGui::Button("Quit game", button)) {
        confirm_ = Confirm::kQuit;
        focus_first_ = true;
      }
      ImGui::TextColored(kTextDim, "Esc or B closes this menu.");
    } else {
      ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.4f);
      ImGui::TextColored(kGold, confirm_ == Confirm::kQuit ? "Quit the game?" : "Back to launcher?");
      ImGui::PopFont();
      ImGui::PushTextWrapPos(0);
      ImGui::TextColored(kBad, "Progress since your last save will be lost.");
      ImGui::PopTextWrapPos();
      ImGui::Spacing();
      const ImVec2 half{(width - 8) * 0.5f, 44};
      if (focus_first_) {
        ImGui::SetKeyboardFocusHere(1);  // Cancel
        ImGui::SetNavCursorVisible(true);
        focus_first_ = false;
      }
      if (ImGui::Button(confirm_ == Confirm::kQuit ? "Quit" : "Restart", half)) {
        if (confirm_ == Confirm::kQuit) {
          rex::app::RequestShutdown(0);
        } else {
          rex::platform::SetEnvironmentValue("SF3_SHOW_LAUNCHER", "1");
          rex::app::RequestRestart();
        }
        open = false;
      }
      ImGui::SameLine();
      if (ImGui::Button("Cancel", half) || pad_back) {
        confirm_ = Confirm::kNone;
        focus_first_ = true;
      }
    }

    ImGui::End();
    ImGui::PopFont();
    ImGui::PopStyleVar(5);
    ImGui::PopStyleColor(6);
    return open;
  }

 private:
  enum class Confirm { kNone, kQuit, kLauncher };
  rex::ui::IUISystem& ui_;
  Confirm confirm_ = Confirm::kNone;
  bool focus_first_ = true;
};

// Always present in game. Draws nothing.
class PadWatcher final : public rex::ui::DialogBase {
 public:
  PadWatcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input) : ui_(ui), input_(input) {}

  bool Draw(ImGuiIO& io) override {
    TestPresses();
    uint32_t buttons = 0;
    float lx = 0, ly = 0;
    int count = 0;
    // The hid driver refreshes SDL only when the game reads a pad, and the SDK stops those reads
    // while a menu holds the input. Refresh here so the menu sees the pad change.
    SDL_UpdateGamepads();
    if (SDL_JoystickID* ids = SDL_GetGamepads(&count)) {
      for (int i = 0; i < count; ++i) {
        SDL_Gamepad* pad = SDL_GetGamepadFromID(ids[i]);
        if (!pad) continue;
        for (int b = 0; b < SDL_GAMEPAD_BUTTON_COUNT; ++b) {
          if (SDL_GetGamepadButton(pad, static_cast<SDL_GamepadButton>(b))) buttons |= 1u << b;
        }
        const float x = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTX) / 32767.0f;
        const float y = SDL_GetGamepadAxis(pad, SDL_GAMEPAD_AXIS_LEFTY) / 32767.0f;
        if (std::abs(x) > std::abs(lx)) lx = x;
        if (std::abs(y) > std::abs(ly)) ly = y;
      }
      SDL_free(ids);
    }

    // Guide, or Back and Start together, toggles the menu.
    constexpr uint32_t kGuide = 1u << SDL_GAMEPAD_BUTTON_GUIDE;
    constexpr uint32_t kBackStart = (1u << SDL_GAMEPAD_BUTTON_BACK) | (1u << SDL_GAMEPAD_BUTTON_START);
    bool chord = (buttons & kGuide) || (buttons & kBackStart) == kBackStart;
    // SF3_MENU_TEST=stress:<s>: from <s> seconds on, open and close the menu every few frames.
    if (stress_at_.time_since_epoch().count() != 0 &&
        std::chrono::steady_clock::now() >= stress_at_) {
      if (++stress_frame_ % 4 == 0) {
        ui_.ToggleOverlay("menu");
        if (stress_frame_ % 400 == 0) REXLOG_INFO("[sf3] stress toggles {}", stress_frame_ / 4);
      }
    }
    if (fake_chord_at_.time_since_epoch().count() != 0 &&
        std::chrono::steady_clock::now() >= fake_chord_at_) {
      fake_chord_at_ = {};
      chord = true;
    }
    if (chord && !chord_down_) {
      REXLOG_INFO("[sf3] controller menu shortcut");
      if (g_from_menu) {
        ui_.ShowOverlay(g_from_menu, false);
        g_from_menu = nullptr;
        ui_.ShowOverlay("menu", true);
      } else {
        ui_.ToggleOverlay("menu");
      }
    }
    chord_down_ = chord;

    // Hide the pads from the game while the menu or the settings from it show.
    //
    // Not WantsExclusiveInput: then the SDK releases its block on the UI thread, and that can
    // deadlock (ReXGlue 0.14.0). The game thread reads a pad while holding the input lock and waits
    // for the UI thread to pump SDL; ReleaseUIBlock on the UI thread waits for that lock. Taking
    // the block is lock free, so it happens here; the release runs on a thread of its own, which can
    // wait for the UI thread.
    const bool want_block =
        g_from_menu || (g_menu_frame >= 0 && g_menu_frame >= ImGui::GetFrameCount() - 1);
    if (want_block && !blocked_) {
      input_.AcquireUIBlock();
    } else if (!want_block && blocked_) {
      rex::hid::IInputSystem& input = input_;
      std::thread([&input] { input.ReleaseUIBlock(); }).detach();
    }
    blocked_ = want_block;

    // While the menu holds the input, the pad drives ImGui. Release everything when it stops.
    const bool feed = blocked_;
    if (feed) {
      io.ConfigFlags |= ImGuiConfigFlags_NavEnableGamepad;
      io.BackendFlags |= ImGuiBackendFlags_HasGamepad;
    }
    if (!feed) {
      buttons = 0;
      lx = ly = 0;
    }
    if (feed || fed_) {
      Feed(io, buttons, lx, ly);
    }
    if (feed && (buttons & ~last_buttons_)) {
      REXLOG_INFO("[sf3] menu pad press 0x{:x}", buttons & ~last_buttons_);
    }
    last_buttons_ = buttons;
    fed_ = feed;
    return true;
  }

 private:
  static void Feed(ImGuiIO& io, uint32_t buttons, float lx, float ly) {
    struct Map {
      SDL_GamepadButton button;
      ImGuiKey key;
    };
    static constexpr Map kMap[] = {
        {SDL_GAMEPAD_BUTTON_SOUTH, ImGuiKey_GamepadFaceDown},
        {SDL_GAMEPAD_BUTTON_EAST, ImGuiKey_GamepadFaceRight},
        {SDL_GAMEPAD_BUTTON_WEST, ImGuiKey_GamepadFaceLeft},
        {SDL_GAMEPAD_BUTTON_NORTH, ImGuiKey_GamepadFaceUp},
        {SDL_GAMEPAD_BUTTON_DPAD_UP, ImGuiKey_GamepadDpadUp},
        {SDL_GAMEPAD_BUTTON_DPAD_DOWN, ImGuiKey_GamepadDpadDown},
        {SDL_GAMEPAD_BUTTON_DPAD_LEFT, ImGuiKey_GamepadDpadLeft},
        {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, ImGuiKey_GamepadDpadRight},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, ImGuiKey_GamepadL1},
        {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, ImGuiKey_GamepadR1},
        {SDL_GAMEPAD_BUTTON_BACK, ImGuiKey_GamepadBack},
        {SDL_GAMEPAD_BUTTON_START, ImGuiKey_GamepadStart},
    };
    for (const Map& m : kMap) {
      io.AddKeyEvent(m.key, (buttons >> m.button) & 1);
    }
    constexpr float kDead = 0.35f;
    auto axis = [&](ImGuiKey key, float v) {
      const float a = v > kDead ? (v - kDead) / (1 - kDead) : 0.0f;
      io.AddKeyAnalogEvent(key, a > 0, a);
    };
    axis(ImGuiKey_GamepadLStickLeft, -lx);
    axis(ImGuiKey_GamepadLStickRight, lx);
    axis(ImGuiKey_GamepadLStickUp, -ly);
    axis(ImGuiKey_GamepadLStickDown, ly);
  }

  // SF3_MENU_TEST=press:<button>@<s>,...: a virtual gamepad presses each button (a, b, x, y,
  // start, back, up, down, left, right) for a moment <s> seconds after start, for tests that need
  // to get past a screen without a real pad or keyboard focus.
  struct TestPress {
    SDL_GamepadButton button;
    std::chrono::steady_clock::time_point at;
    bool down = false, done = false;
  };
  void TestPresses() {
    if (!press_parsed_) {
      press_parsed_ = true;
      const char* t = std::getenv("SF3_MENU_TEST");
      if (!t || std::string(t).rfind("press:", 0) != 0) return;
      const auto start = std::chrono::steady_clock::now();
      std::string list = t + 6;
      size_t pos = 0;
      while (pos < list.size()) {
        size_t end = list.find(',', pos);
        if (end == std::string::npos) end = list.size();
        const std::string item = list.substr(pos, end - pos);
        pos = end + 1;
        const size_t at = item.find('@');
        if (at == std::string::npos) continue;
        const SDL_GamepadButton b = SDL_GetGamepadButtonFromString(item.substr(0, at).c_str());
        if (b == SDL_GAMEPAD_BUTTON_INVALID) continue;
        presses_.push_back({b, start + std::chrono::milliseconds(
                                           static_cast<int>(std::atof(item.c_str() + at + 1) * 1000))});
      }
      SDL_VirtualJoystickDesc desc;
      SDL_INIT_INTERFACE(&desc);
      desc.type = SDL_JOYSTICK_TYPE_GAMEPAD;
      desc.naxes = SDL_GAMEPAD_AXIS_COUNT;
      desc.nbuttons = SDL_GAMEPAD_BUTTON_COUNT;
      desc.name = "sf3 test pad";
      if (SDL_JoystickID id = SDL_AttachVirtualJoystick(&desc)) test_pad_ = SDL_OpenJoystick(id);
      REXLOG_INFO("[sf3] test pad {} with {} press(es)", test_pad_ ? "attached" : "failed",
                  presses_.size());
    }
    if (!test_pad_) return;
    const auto now = std::chrono::steady_clock::now();
    for (auto& p : presses_) {
      if (p.done || now < p.at) continue;
      const bool down = now < p.at + std::chrono::milliseconds(250);
      if (down != p.down) {
        SDL_SetJoystickVirtualButton(test_pad_, p.button, down);
        if (down) REXLOG_INFO("[sf3] test pad press {}", SDL_GetGamepadStringForButton(p.button));
        p.down = down;
      }
      if (!down) p.done = true;
    }
  }

  rex::ui::IUISystem& ui_;
  rex::hid::IInputSystem& input_;
  bool press_parsed_ = false;
  SDL_Joystick* test_pad_ = nullptr;
  std::vector<TestPress> presses_;
  bool blocked_ = false;
  // SF3_MENU_TEST=pad:<s> presses the controller shortcut after <s> seconds.
  std::chrono::steady_clock::time_point fake_chord_at_ = [] {
    const char* t = std::getenv("SF3_MENU_TEST");
    if (!t || std::string(t).rfind("pad:", 0) != 0) return std::chrono::steady_clock::time_point{};
    return std::chrono::steady_clock::now() + std::chrono::seconds(std::atoi(t + 4));
  }();
  std::chrono::steady_clock::time_point stress_at_ = [] {
    const char* t = std::getenv("SF3_MENU_TEST");
    if (!t || std::string(t).rfind("stress:", 0) != 0) return std::chrono::steady_clock::time_point{};
    return std::chrono::steady_clock::now() + std::chrono::seconds(std::atoi(t + 7));
  }();
  int stress_frame_ = 0;
  bool chord_down_ = false;
  bool fed_ = false;
  uint32_t last_buttons_ = 0;
};

std::unique_ptr<rex::ui::IDialog> MakeMenu(rex::ui::IUISystem& ui) {
  return std::make_unique<Sf3Menu>(ui);
}

constexpr rex::ui::OverlayConfig kOverlays[] = {
    {"menu", {rex::VirtualKey::kEscape}, MakeMenu},
};

}  // namespace

rex::Result<void> AddSf3Menu(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
                             rex::gpu::IGraphicsSystem& graphics) {
  REX_TRY_VOID(ui.AddOverlays(kOverlays));
  ui.AddDialog(std::make_unique<PadWatcher>(ui, input));
  ui.AddDialog(std::make_unique<FpsCounter>(graphics));
  // Testing without a keyboard: SF3_MENU_TEST=open shows the menu at start, =settings shows the
  // settings as the menu's Settings button does, =achievements the achievements likewise,
  // =quit:<s> does what Quit does after <s> seconds, =pad:<s> presses the controller shortcut after
  // <s> seconds, =stress:<s> opens and closes the menu every 4 frames from <s> seconds on,
  // =press:start@30,a@35 presses buttons on a virtual pad.
  if (const char* test = std::getenv("SF3_MENU_TEST")) {
    const std::string t = test;
    if (t == "open") {
      ui.ShowOverlay("menu", true);
    } else if (t == "settings") {
      OpenSettingsFromMenu(ui);
    } else if (t == "achievements") {
      OpenAchievementsFromMenu(ui);
    } else if (t.rfind("quit:", 0) == 0) {
      const int seconds = std::atoi(t.c_str() + 5);
      std::thread([seconds] {
        std::this_thread::sleep_for(std::chrono::seconds(seconds));
        rex::app::RequestShutdown(0);
      }).detach();
    }
  }
  return {};
}
