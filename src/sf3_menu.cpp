// sf3 - in-game menu: Escape (ui.bind.menu), or Guide / Back+Start on a controller, opens the
// launcher's panel over the game: Game (Resume, Back to launcher, Quit), and the settings tabs of
// Sf3SettingsView (Display, Audio, Controls, Achievements, About). LB / RB or Q / E switch tabs, A
// chooses, B or Escape resumes.
//
// The game keeps running behind the menu; the menu only takes the input. Back to launcher restarts
// the process with SF3_SHOW_LAUNCHER=1, which shows the launcher even when sf3.skip_launcher is on.
//
// The About tab can open the SDK settings overlay (every ReXGlue setting, also F4), and the
// Achievements tab the SDK achievements list with icons (also F7, sf3_achievements.cpp); neither
// has a close button of its own or blocks game input. While one is open from the menu, a small bar
// (OverlayBar) blocks the game input and offers "Back to menu"; Escape or B also go back.
//
// The SDK hides pads from everything while a menu is open, so PadWatcher reads the controllers
// straight from SDL: it opens the menu, and while a menu holds the input it feeds the pad to ImGui
// so the menu and the settings can be used with a controller.

#include "sf3_menu.h"
#include "sf3_settings.h"
#include "sf3_achievements.h"
#include "sf3_pad.h"
#include "sf3_settings_view.h"
#include "sf3_ui.h"

#include <rex/app/app.h>
#include <rex/platform/process.h>
#include <rex/gpu/graphics_system.h>
#include <rex/settings_registry.h>
#include <rex/hid/input_system.h>
#include <rex/input_keys.h>
#include <rex/logging/log_category.h>

#include <imgui.h>

#include <SDL3/SDL.h>

#include <algorithm>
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

// The bar under an SDK overlay opened from the menu, in the menu's colours.
constexpr ImVec4 kPanel{0.071f, 0.082f, 0.137f, 0.97f};
constexpr ImVec4 kPanelHi{0.122f, 0.137f, 0.216f, 1.0f};
constexpr ImVec4 kGoldDim = sf3::ui::kGoldDim;
constexpr ImVec4 kText = sf3::ui::kIvory;
constexpr ImVec4 kTextDim = sf3::ui::kMuted;

// The SDK overlay open from the menu ("settings" or "achievements"), else null. UI thread only.
const char* g_from_menu = nullptr;
// ImGui frame the menu last drew in, -1 before it ever showed. UI thread only.
int g_menu_frame = -1;

// B goes back; with escape, so does Escape. Not in a list that is open (ImGui closes it).
bool PadBackPressed(bool escape = false) {
  const bool pressed = ImGui::IsKeyPressed(ImGuiKey_GamepadFaceRight, false) ||
                       (escape && ImGui::IsKeyPressed(ImGuiKey_Escape, false));
  return pressed && !ImGui::IsAnyItemActive() &&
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

// The view behind the menu's settings tabs. It lives as long as the process: a write it posts to
// the UI thread may run after the menu closed.
Sf3SettingsView* g_view = nullptr;
bool g_view_tick_posted = false;  // UI thread
int g_first_tab = 0;              // SF3_MENU_TEST=open:<tab>

constexpr const char* kTabs[] = {"GAME", "DISPLAY", "AUDIO", "CONTROLS", "QOL", "ACHIEVEMENTS", "ABOUT"};
constexpr int kTabCount = static_cast<int>(std::size(kTabs));

class Sf3Menu final : public rex::ui::DialogBase {
 public:
  explicit Sf3Menu(rex::ui::IUISystem& ui) : ui_(ui), tab_(g_first_tab) {}
  void OnShow() override {
    confirm_ = Confirm::kNone;
    focus_first_ = true;
    if (g_view) g_view->CancelCapture();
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
    io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
    Sf3SettingsView& view = *g_view;
    bool open = true;
    // B or Escape goes back: out of a confirmation, else closes the menu. Not while a remap waits
    // for a button or a key (B may be the one, and Escape cancels it), nor in a list that is open
    // (ImGui closes it). Escape is ReXGlue's menu key, but its bind runs only for keys ImGui leaves
    // alone, and the menu keeps the keyboard: so the menu handles Escape itself. Not on the first
    // frame, which may still see the Escape that opened the menu.
    const bool pad_back = PadBackPressed(!focus_first_) && !view.Capturing();
    if (focus_first_) ImGui::SetNextWindowFocus();
    const sf3::ui::PanelConfig config{"##sf3_menu", "SPECTRAL FORCE 3", "INNOCENT RAGE", "MENU",
                                      kTabs, kTabCount, false};
    sf3::ui::BeginPanel(config, io, &tab_, !view.Capturing() && confirm_ == Confirm::kNone);
    if (tab_ != 0) confirm_ = Confirm::kNone;
    switch (tab_) {
      case 0: open = DrawGame(pad_back); break;
      case 1: view.DrawDisplay(); break;
      case 2: view.DrawAudio(); break;
      case 3: view.DrawControls(); break;
      case 4: view.DrawQol(); break;
      case 5: view.DrawAchievements(); break;
      case 6: view.DrawAbout(); break;
    }
    if (tab_ != 0 && pad_back) open = false;
    focus_first_ = false;
    sf3::ui::EndPanel({{sf3::pad::kA, nullptr, "choose"},
                       {sf3::pad::kB, nullptr, "resume"},
                       {sf3::pad::kLB, nullptr, nullptr},
                       {sf3::pad::kRB, nullptr, "tabs"},
                       {-1, "Esc", "resume"},
                       {-1, "Q", nullptr},
                       {-1, "E", "tabs"}},
                      view.Status(), view.StatusError() ? sf3::ui::kBad : sf3::ui::kGood);
    // Writes run on the UI thread outside the frame.
    if (view.HasWork() && !g_view_tick_posted) {
      g_view_tick_posted = true;
      ui_.PostTask([] {
        g_view_tick_posted = false;
        g_view->Tick();
      });
    }
    return open;
  }

 private:
  enum class Confirm { kNone, kQuit, kLauncher };

  // Returns false to close the menu.
  bool DrawGame(bool pad_back) {
    using namespace sf3::ui;
    const float width = ImGui::GetContentRegionAvail().x;
    ImGui::Dummy({0, Px(8)});
    if (confirm_ != Confirm::kNone) {
      Section(confirm_ == Confirm::kQuit ? "QUIT THE GAME" : "BACK TO THE LAUNCHER");
      PushFont(Font::kTitle, 1.4f);
      ImGui::TextColored(kGoldBright, "%s",
                         confirm_ == Confirm::kQuit ? "Quit the game?" : "Back to the launcher?");
      PopFont();
      ImGui::TextColored(kBad, "Progress since your last save will be lost.");
      ImGui::Dummy({0, Px(10)});
      const float half = (width - Px(10)) * 0.5f;
      if (focus_first_ || refocus_) {
        ImGui::SetKeyboardFocusHere(1);  // Cancel
        ImGui::SetNavCursorVisible(true);
        refocus_ = false;
      }
      if (Button(confirm_ == Confirm::kQuit ? "Quit" : "Restart into the launcher",
                 {half, Px(52)}, ButtonKind::kDanger)) {
        if (confirm_ == Confirm::kQuit) {
          rex::app::RequestShutdown(0);
        } else {
          rex::platform::SetEnvironmentValue("SF3_SHOW_LAUNCHER", "1");
          rex::app::RequestRestart();
        }
        return false;
      }
      ImGui::SameLine(0, Px(10));
      if (Button("Cancel", {half, Px(52)}) || pad_back) {
        confirm_ = Confirm::kNone;
        refocus_ = true;
      }
      return true;
    }
    if (focus_first_ || refocus_) {
      ImGui::SetKeyboardFocusHere();
      ImGui::SetNavCursorVisible(true);
      refocus_ = false;
    }
    if (Button("Resume", {width, Px(64)}, ButtonKind::kPrimary) || pad_back) return false;
    ImGui::Dummy({0, Px(4)});
    const float half = (width - Px(10)) * 0.5f;
    if (Button("Back to the launcher", {half, Px(46)})) {
      confirm_ = Confirm::kLauncher;
      refocus_ = true;
    }
    ImGui::SameLine(0, Px(10));
    if (Button("Quit the game", {half, Px(46)}, ButtonKind::kDanger)) {
      confirm_ = Confirm::kQuit;
      refocus_ = true;
    }
    Section("GAME");
    g_view->ToggleRow("Show the frame rate", "sf3.show_fps",
                      "The game's frames a second in the top right corner.");
    g_view->ToggleRow("Skip the launcher", "sf3.skip_launcher",
                      "From the next start the game starts at once; Back to the launcher above "
                      "still shows it.");
    Explain("The game keeps running behind this menu; it only takes the controller and keys. "
            "Settings are saved at once to sf3.toml.");
    return true;
  }

  rex::ui::IUISystem& ui_;
  int tab_ = 0;
  Confirm confirm_ = Confirm::kNone;
  bool focus_first_ = true;
  bool refocus_ = false;
};

// Always present in game. Draws nothing.
class PadWatcher final : public rex::ui::DialogBase {
 public:
  PadWatcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input) : ui_(ui), input_(input) {}

  bool Draw(ImGuiIO& io) override {
    TestPresses();
    const sf3::pad::Physical pads = sf3::pad::ReadPhysical();

    // Guide, or Back and Start together, toggles the menu.
    constexpr uint32_t kBackStart = (1u << sf3::pad::kBack) | (1u << sf3::pad::kStart);
    bool chord = (pads.held & sf3::pad::kGuideBit) || (pads.held & kBackStart) == kBackStart;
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
    // Not while a remap waits for a controller button: Guide would close the menu under it.
    if (chord && !chord_down_ && !(g_view && g_view->Capturing())) {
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

    // While the menu holds the input, the pad drives ImGui (A choose, B back, LB / RB tabs).
    sf3::pad::FeedImGui(io, pads, blocked_);
    const uint32_t buttons = blocked_ ? pads.held : 0;
    if (buttons & ~last_buttons_) {
      REXLOG_INFO("[sf3] menu pad press 0x{:x}", buttons & ~last_buttons_);
    }
    last_buttons_ = buttons;
    return true;
  }

 private:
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
      // A tap: ImGui repeats a nav move held past about 0.2 s.
      const bool down = now < p.at + std::chrono::milliseconds(120);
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
  if (!g_view) {
    g_view = new Sf3SettingsView(ui, input, REX_SETTINGS(), Sf3SettingsView::Where::kInGame);
    g_view->on_open_all_settings = [&ui] { ui.PostTask([&ui] { OpenSettingsFromMenu(ui); }); };
    g_view->on_open_achievement_list = [&ui] {
      ui.PostTask([&ui] { OpenAchievementsFromMenu(ui); });
    };
  }
  if (const char* test = std::getenv("SF3_MENU_TEST"); test && std::string(test).rfind("open:", 0) == 0) {
    g_first_tab = std::clamp(std::atoi(test + 5), 0, kTabCount - 1);
  }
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
    if (t == "open" || t.rfind("open:", 0) == 0) {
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
