// sf3 - in-process launcher. See sf3_launcher.h.
//
// Every change is written to sf3.toml at once (Sf3SettingsView). A change that only applies on
// the next start makes Play restart the process first (SF3_AUTOPLAY=1 skips the launcher in the
// new process).

#include "sf3_launcher.h"

#include "sf3_disc.h"
#include "sf3_pad.h"
#include "sf3_ui.h"

#include <rex/platform/process.h>
#include <rex/hid/input_system.h>
#include <rex/settings_registry.h>

#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cstdlib>
#include <filesystem>

namespace fs = std::filesystem;
using namespace sf3::ui;

namespace {

constexpr const char* kTabs[] = {"GAME", "DISPLAY", "AUDIO", "CONTROLS", "QOL", "ACHIEVEMENTS", "ABOUT"};
constexpr int kTabCount = static_cast<int>(std::size(kTabs));

bool IEquals(const std::string& a, const std::string& b) {
  return a.size() == b.size() && std::equal(a.begin(), a.end(), b.begin(), [](char x, char y) {
           return std::tolower(static_cast<unsigned char>(x)) ==
                  std::tolower(static_cast<unsigned char>(y));
         });
}

bool HasEntry(const fs::path& dir, const std::string& name, bool want_dir) {
  std::error_code ec;
  for (const auto& e : fs::directory_iterator(dir, ec)) {
    if (IEquals(e.path().filename().string(), name) &&
        (want_dir ? e.is_directory(ec) : e.is_regular_file(ec))) {
      return true;
    }
  }
  return false;
}

// Checks the game folder. Returns an empty string when it looks right.
std::string CheckGameFolder(const std::string& text) {
  if (text.empty()) return "No game chosen.";
  const fs::path path(text);
  std::error_code ec;
  if (!fs::exists(path, ec)) return "The game was not found there (is the disc mounted?).";
  if (fs::is_regular_file(path, ec)) {
    std::string ext = path.extension().string();
    std::transform(ext.begin(), ext.end(), ext.begin(), ::tolower);
    if (ext == ".iso" || ext == ".xiso") return {};
    return "This is a file, not a folder or a disc image.";
  }
  if (!HasEntry(path, "default.xex", false)) return "default.xex is missing from this folder.";
  if (!HasEntry(path, "360Resource", true)) return "360Resource is missing from this folder.";
  return {};
}

}  // namespace

Sf3Launcher::Sf3Launcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
                         rex::ISettingsRegistry& settings)
    : ui_(ui), view_(ui, input, settings, Sf3SettingsView::Where::kLauncher) {
  if (const char* page = std::getenv("SF3_LAUNCHER_PAGE")) {  // for screenshots
    tab_ = std::clamp(std::atoi(page), 0, kTabCount - 1);
  }
}

Sf3Launcher::~Sf3Launcher() = default;

void Sf3Launcher::Tick() {
  // SF3_LAUNCHER_TEST="name=value;pad:A=B;key:0=K;reset;save|play|quit": sets values, remaps, resets,
  // presses a button, so the launcher can be tested without a mouse. Runs once.
  if (const char* test = std::getenv("SF3_LAUNCHER_TEST")) {
    std::string script = test;
    rex::platform::UnsetEnvironmentValue("SF3_LAUNCHER_TEST");
    size_t start = 0;
    while (start <= script.size()) {
      size_t end = script.find(';', start);
      if (end == std::string::npos) end = script.size();
      const std::string item = script.substr(start, end - start);
      if (item == "save") {
        view_.Save();
      } else if (item == "play") {
        play_requested_ = true;
      } else if (item == "quit") {
        result_ = Result::kQuit;
      } else if (!item.empty()) {
        view_.RunTestItem(item);
      }
      start = end + 1;
    }
  }
  view_.Tick();
  if (play_requested_) {
    play_requested_ = false;
    const std::string problem = CheckGameFolder(view_.Value("title.game_root"));
    if (!problem.empty()) {
      view_.SetStatus(problem, true);
      tab_ = 0;
      return;
    }
    if (view_.Save()) result_ = view_.RestartPending() ? Result::kRestartAndPlay : Result::kPlay;
  }
}

void Sf3Launcher::DrawGameFolderStatus() {
  const std::string root = view_.Value("title.game_root");
  const std::string problem = CheckGameFolder(root);
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() + Px(380));
  if (problem.empty()) {
    if (root != detected_root_) {  // reads the disc, so only when the folder changes
      detected_root_ = root;
      detected_build_ = static_cast<int>(Sf3DetectBuild(root));
    }
    const auto build = static_cast<Sf3Build>(detected_build_);
    if (build == Sf3Build::kUnknown) {
      ImGui::TextColored(kBad, "%s", Sf3BuildLabel(build));
      Explain("This default.xex is neither the devkit nor the retail build this port was made "
              "from, so it will not start. The port needs Spectral Force 3 [North America], "
              "AT-2003 (415407D3).");
    } else {
      ImGui::TextColored(kGood, "Game found: %s", Sf3BuildLabel(build));
    }
  } else {
    ImGui::TextColored(kBad, "%s", problem.c_str());
  }
}

void Sf3Launcher::DrawGame() {
  ImGui::Dummy({0, Px(8)});
  if (focus_play_) {
    ImGui::SetKeyboardFocusHere();
    focus_play_ = false;
  }
  const bool restart = view_.RestartPending();
  if (Button(restart ? "Play  (restarts to apply your changes)" : "Play",
             {ImGui::GetContentRegionAvail().x, Px(64)}, ButtonKind::kPrimary)) {
    play_requested_ = true;
  }
  ImGui::Dummy({0, Px(4)});

  Section("GAME");
  view_.FolderRow("Game file", "title.game_root",
                  "Your disc, a copy of its files (the folder with default.xex and 360Resource), "
                  "or a disc image (.iso) of Spectral Force 3 [North America], AT-2003 "
                  "(415407D3). The devkit disc works too; each has its own program, picked when "
                  "you press Play.",
                  true);
  DrawGameFolderStatus();
  ImGui::Dummy({0, Px(6)});
  view_.LanguageRow();

  Section("LAUNCHER");
  view_.ToggleRow("Skip the launcher", "sf3.skip_launcher",
                  "From the next start the game starts at once. Back to launcher in the in-game "
                  "menu (Escape, or Guide on a controller) comes back here.");

  Section("FOLDERS");
  view_.FolderRow("Saves", "app.user_root",
                  "Where your saves, achievements and the shader cache are kept. Every build "
                  "shares it.",
                  false);
  view_.FolderRow("Mods", "title.game_vfs_overlay",
                  "Files here replace the disc's files with the same path, for example "
                  "360Resource/MEDIA/BGM/4000200.wma.",
                  false);

  ImGui::Dummy({0, Px(10)});
  if (Button("Quit", {Px(160), Px(40)})) result_ = Result::kQuit;
}

bool Sf3Launcher::Draw(ImGuiIO& io) {
  io.ConfigFlags |= ImGuiConfigFlags_NavEnableKeyboard;
  const sf3::pad::Physical pads = sf3::pad::ReadPhysical();
  sf3::pad::FeedImGui(io, pads, true);
  // Start on a controller plays (from any tab), once it has been up.
  const bool start = (pads.held >> sf3::pad::kStart) & 1;
  if (start && !start_down_ && !view_.Capturing()) play_requested_ = true;
  start_down_ = start;

  const PanelConfig config{"##sf3_launcher", "SPECTRAL FORCE 3", "INNOCENT RAGE", "LAUNCHER",
                           kTabs, kTabCount, true};
  BeginPanel(config, io, &tab_, !view_.Capturing());
  switch (tab_) {
    case 0: DrawGame(); break;
    case 1: view_.DrawDisplay(); break;
    case 2: view_.DrawAudio(); break;
    case 3: view_.DrawControls(); break;
    case 4: view_.DrawQol(); break;
    case 5: view_.DrawAchievements(); break;
    case 6: view_.DrawAbout(); break;
  }
  EndPanel({{sf3::pad::kA, nullptr, "choose"},
            {sf3::pad::kLB, nullptr, nullptr},
            {sf3::pad::kRB, nullptr, "tabs"},
            {sf3::pad::kStart, nullptr, "play"},
            {-1, "Q", nullptr},
            {-1, "E", "tabs"}},
           view_.Status(), view_.StatusError() ? kBad : kGood);
  return true;
}
