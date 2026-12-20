// sf3 - in-process launcher. See sf3_launcher.h.
//
// Edits are staged and written on Save or Play. A setting that can still change is written at the
// runtime layer and saved with SettingsRegistry::Save. A setting frozen since startup (init only)
// cannot be written any more, so its line is patched into the config file directly. Either kind
// that only applies on the next start makes Play restart the process first (SF3_AUTOPLAY=1 skips
// the launcher in the new process).

#include "sf3_launcher.h"

#include "sf3_disc.h"
#include "native/sf3_native_gpu.h"

#include <rex/app/app.h>
#include <rex/platform/process.h>
#include <rex/hid/binding.h>
#include <rex/hid/input_system.h>
#include <rex/input_keys.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>

namespace fs = std::filesystem;

namespace {

// Palette: deep blue panels, gold accents.
constexpr ImVec4 kBg{0.055f, 0.067f, 0.11f, 1.0f};
constexpr ImVec4 kPanel{0.085f, 0.10f, 0.16f, 1.0f};
constexpr ImVec4 kPanelHi{0.13f, 0.15f, 0.23f, 1.0f};
constexpr ImVec4 kGold{0.91f, 0.74f, 0.36f, 1.0f};
constexpr ImVec4 kGoldDim{0.62f, 0.50f, 0.25f, 1.0f};
constexpr ImVec4 kText{0.90f, 0.91f, 0.95f, 1.0f};
constexpr ImVec4 kTextDim{0.58f, 0.61f, 0.70f, 1.0f};
constexpr ImVec4 kGood{0.45f, 0.82f, 0.52f, 1.0f};
constexpr ImVec4 kBad{0.95f, 0.45f, 0.42f, 1.0f};

constexpr float kLabelWidth = 340.0f;

struct KeyAction {
  const char* label;
  const char* setting;
};

constexpr KeyAction kKeyActions[] = {
    {"A (confirm)", "hid.keybind_a"},
    {"B (cancel)", "hid.keybind_b"},
    {"X", "hid.keybind_x"},
    {"Y", "hid.keybind_y"},
    {"Start", "hid.keybind_start"},
    {"Back", "hid.keybind_back"},
    {"LB", "hid.keybind_left_shoulder"},
    {"RB", "hid.keybind_right_shoulder"},
    {"LT", "hid.keybind_left_trigger"},
    {"RT", "hid.keybind_right_trigger"},
    {"D-pad up", "hid.keybind_dpad_up"},
    {"D-pad down", "hid.keybind_dpad_down"},
    {"D-pad left", "hid.keybind_dpad_left"},
    {"D-pad right", "hid.keybind_dpad_right"},
    {"Left stick up", "hid.keybind_lstick_up"},
    {"Left stick down", "hid.keybind_lstick_down"},
    {"Left stick left", "hid.keybind_lstick_left"},
    {"Left stick right", "hid.keybind_lstick_right"},
    {"Left stick press", "hid.keybind_lstick_press"},
    {"Right stick up", "hid.keybind_rstick_up"},
    {"Right stick down", "hid.keybind_rstick_down"},
    {"Right stick left", "hid.keybind_rstick_left"},
    {"Right stick right", "hid.keybind_rstick_right"},
    {"Right stick press", "hid.keybind_rstick_press"},
};

std::vector<std::string> SplitList(const std::string& text) {
  std::vector<std::string> out;
  std::string part;
  for (char c : text) {
    if (c == ',') {
      out.push_back(part);
      part.clear();
    } else {
      part.push_back(c);
    }
  }
  out.push_back(part);
  for (auto& p : out) {
    while (!p.empty() && p.front() == ' ') p.erase(p.begin());
    while (!p.empty() && p.back() == ' ') p.pop_back();
  }
  return out;
}

std::string JoinList(const std::vector<std::string>& parts) {
  std::string out;
  for (const auto& p : parts) {
    if (p.empty()) continue;
    if (!out.empty()) out += ",";
    out += p;
  }
  return out;
}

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
  if (text.empty()) return "No game folder chosen.";
  const fs::path path(text);
  std::error_code ec;
  if (!fs::exists(path, ec)) return "The folder does not exist (is the disc mounted?).";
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

// TOML value for a setting's text.
std::string TomlValue(rex::SettingType type, const std::string& text) {
  switch (type) {
    case rex::SettingType::kBool:
    case rex::SettingType::kI32:
    case rex::SettingType::kI64:
    case rex::SettingType::kU32:
    case rex::SettingType::kU64:
    case rex::SettingType::kF64:
      return text;
    default: {
      std::string out = "\"";
      for (char c : text) {
        if (c == '\\' || c == '"') out.push_back('\\');
        out.push_back(c);
      }
      return out + "\"";
    }
  }
}

// Sets "section.key = value" in a TOML file of [section] tables, keeping everything else.
bool PatchToml(const fs::path& file, const std::string& full_name, const std::string& value) {
  const auto dot = full_name.rfind('.');
  if (dot == std::string::npos) return false;
  const std::string section = full_name.substr(0, dot);
  const std::string key = full_name.substr(dot + 1);

  std::vector<std::string> lines;
  {
    std::ifstream in(file);
    for (std::string line; std::getline(in, line);) lines.push_back(line);
  }
  auto trim = [](std::string s) {
    s.erase(0, s.find_first_not_of(" \t"));
    s.erase(s.find_last_not_of(" \t\r") + 1);
    return s;
  };
  std::string current;
  int section_line = -1;
  int insert_at = -1;
  bool done = false;
  for (size_t i = 0; i < lines.size() && !done; ++i) {
    const std::string t = trim(lines[i]);
    if (t.size() > 2 && t.front() == '[' && t.back() == ']') {
      if (current == section) insert_at = static_cast<int>(i);
      current = trim(t.substr(1, t.size() - 2));
      if (current == section) section_line = static_cast<int>(i);
      continue;
    }
    if (current == section) {
      const auto eq = t.find('=');
      if (eq != std::string::npos && trim(t.substr(0, eq)) == key) {
        lines[i] = key + " = " + value;
        done = true;
      }
    }
  }
  if (!done) {
    if (section_line >= 0) {
      const int at = insert_at >= 0 ? insert_at : static_cast<int>(lines.size());
      lines.insert(lines.begin() + at, key + " = " + value);
    } else {
      if (!lines.empty() && !trim(lines.back()).empty()) lines.emplace_back();
      lines.push_back("[" + section + "]");
      lines.push_back(key + " = " + value);
    }
  }
  std::ofstream out(file, std::ios::trunc);
  for (const auto& line : lines) out << line << "\n";
  return static_cast<bool>(out);
}

void Help(const char* text) {
  if (!text) return;
  ImGui::SameLine();
  ImGui::TextColored(kTextDim, "(?)");
  if (ImGui::IsItemHovered()) {
    ImGui::BeginTooltip();
    ImGui::PushTextWrapPos(ImGui::GetFontSize() * 28.0f);
    ImGui::TextUnformatted(text);
    ImGui::PopTextWrapPos();
    ImGui::EndTooltip();
  }
}

void SectionTitle(const char* text) {
  ImGui::Spacing();
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.35f);
  ImGui::TextColored(kGold, "%s", text);
  ImGui::PopFont();
  ImGui::PushStyleColor(ImGuiCol_Separator, kGoldDim);
  ImGui::Separator();
  ImGui::PopStyleColor();
  ImGui::Spacing();
}

bool BigButton(const char* label, ImVec2 size, bool primary) {
  ImGui::PushStyleColor(ImGuiCol_Button, primary ? kGold : kPanelHi);
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered,
                        primary ? ImVec4{1.0f, 0.84f, 0.46f, 1.0f} : ImVec4{0.18f, 0.21f, 0.31f, 1});
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, primary ? kGoldDim : kPanel);
  ImGui::PushStyleColor(ImGuiCol_Text, primary ? kBg : kText);
  const bool pressed = ImGui::Button(label, size);
  ImGui::PopStyleColor(4);
  return pressed;
}

}  // namespace

Sf3Launcher::Sf3Launcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
                         rex::ISettingsRegistry& settings)
    : ui_(ui), input_(input), settings_(settings) {
  if (const char* page = std::getenv("SF3_LAUNCHER_PAGE")) {  // for screenshots
    page_ = static_cast<Page>(std::clamp(std::atoi(page), 0, 5));
  }
}

Sf3Launcher::~Sf3Launcher() = default;

std::string Sf3Launcher::Value(const std::string& name) const {
  if (auto it = staged_.find(name); it != staged_.end()) return it->second;
  auto s = settings_.Find(name);
  return s ? (*s)->GetText() : std::string{};
}

std::string Sf3Launcher::Default(const std::string& name) const {
  auto s = settings_.Find(name);
  return s ? (*s)->GetDefaultText() : std::string{};
}

void Sf3Launcher::Stage(const std::string& name, const std::string& text) {
  auto s = settings_.Find(name);
  if (!s) return;
  if (auto ok = (*s)->Check(text); !ok) {
    status_ = "Not a valid value for " + name + ": " + text;
    status_error_ = true;
    return;
  }
  if (text == (*s)->GetText()) {
    staged_.erase(name);
  } else {
    staged_[name] = text;
  }
  status_.clear();
}

bool Sf3Launcher::NeedsRestart(const std::string& name) const {
  auto s = settings_.Find(name);
  if (!s) return false;
  const auto mode = (*s)->GetConstraints().mode;
  return (*s)->IsFrozen() || mode == rex::SettingMode::kRequiresRestart ||
         mode == rex::SettingMode::kInitOnly;
}

bool Sf3Launcher::AnyRestartPending() const {
  if (restart_after_save_) return true;
  for (const auto& [name, text] : staged_) {
    if (NeedsRestart(name)) return true;
  }
  return false;
}

bool Sf3Launcher::Save() {
  auto config_setting = settings_.Find("app.config_file");
  if (!config_setting) {
    status_ = "No config file setting.";
    status_error_ = true;
    return false;
  }
  const fs::path config((*config_setting)->GetText());
  std::vector<std::pair<std::string, std::string>> frozen;
  for (const auto& [name, text] : staged_) {
    auto s = settings_.Find(name);
    if (!s) continue;
    if (NeedsRestart(name)) restart_after_save_ = true;
    if ((*s)->IsFrozen()) {
      frozen.emplace_back(name, TomlValue((*s)->GetType(), text));
      continue;
    }
    if (auto r = settings_.SetText(rex::SettingLayer::kRuntime, name, text); !r) {
      status_ = "Could not set " + name + ".";
      status_error_ = true;
      return false;
    }
  }
  if (auto r = settings_.Save(config); !r) {
    status_ = "Could not write " + config.string() + ".";
    status_error_ = true;
    return false;
  }
  for (const auto& [name, value] : frozen) {
    if (!PatchToml(config, name, value)) {
      status_ = "Could not write " + name + " to " + config.string() + ".";
      status_error_ = true;
      return false;
    }
  }
  staged_.clear();
  status_ = restart_after_save_ ? "Saved. Some changes apply when the game starts."
                                : "Saved.";
  status_error_ = false;
  return true;
}

void Sf3Launcher::Tick() {
  // SF3_LAUNCHER_TEST="name=value;name=value;save|play|quit": stages values and presses a button,
  // so the launcher can be tested without a mouse. Runs once.
  if (const char* test = std::getenv("SF3_LAUNCHER_TEST")) {
    std::string script = test;
    rex::platform::UnsetEnvironmentValue("SF3_LAUNCHER_TEST");
    size_t start = 0;
    while (start <= script.size()) {
      size_t end = script.find(';', start);
      if (end == std::string::npos) end = script.size();
      const std::string item = script.substr(start, end - start);
      if (const auto eq = item.find('='); eq != std::string::npos) {
        Stage(item.substr(0, eq), item.substr(eq + 1));
      } else if (item == "save") {
        save_requested_ = true;
      } else if (item == "play") {
        play_requested_ = true;
      } else if (item == "quit") {
        result_ = Result::kQuit;
      }
      start = end + 1;
    }
  }
  if (browse_for_) {
    const std::string name = *browse_for_;
    browse_for_.reset();
    rex::ui::FileDialogConfig config;
    if (browse_image_) {
      config.mode = rex::ui::FileDialogConfig::Mode::kOpenFile;
      config.title = "Choose a disc image";
      config.filters = {{"Xbox 360 disc image", "iso;xiso"}};
    } else {
      config.mode = rex::ui::FileDialogConfig::Mode::kOpenFolder;
      config.title = "Choose a folder";
    }
    browse_image_ = false;
    const fs::path current(Value(name));
    std::error_code ec;
    if (!current.empty()) {
      config.default_location = fs::is_regular_file(current, ec) ? current.parent_path() : current;
    }
    auto chosen = ui_.ShowFileDialog(config);
    if (chosen && !chosen->empty()) Stage(name, chosen->front().string());
  }
  if (save_requested_) {
    save_requested_ = false;
    Save();
  }
  if (restart_requested_) {
    restart_requested_ = false;
    if (Save()) result_ = Result::kRestartAndPlay;
  }
  if (play_requested_) {
    play_requested_ = false;
    const std::string problem = CheckGameFolder(Value("title.game_root"));
    if (!problem.empty()) {
      status_ = problem;
      status_error_ = true;
      page_ = Page::kGame;
      return;
    }
    const bool restart = AnyRestartPending();
    if (Save()) result_ = restart ? Result::kRestartAndPlay : Result::kPlay;
  }
}

// ---------------------------------------------------------------------------------------------
// Widgets

void Sf3Launcher::Label(const char* label, const std::string& name, const char* help) {
  ImGui::AlignTextToFramePadding();
  const bool changed = staged_.count(name) != 0;
  ImGui::TextColored(changed ? kGold : kText, "%s%s", label, changed ? " *" : "");
  if (NeedsRestart(name)) {
    ImGui::SameLine();
    ImGui::TextColored(kTextDim, "(on start)");
  }
  Help(help);
  ImGui::SameLine(kLabelWidth);
  ImGui::SetNextItemWidth(-FLT_MIN);
}

void Sf3Launcher::Check(const char* label, const std::string& name, const char* help) {
  ImGui::PushID(name.c_str());
  Label(label, name, help);
  bool value = Value(name) == "true";
  if (ImGui::Checkbox("##v", &value)) Stage(name, value ? "true" : "false");
  ImGui::PopID();
}

void Sf3Launcher::Combo(const char* label, const std::string& name,
                        const std::vector<std::pair<std::string, std::string>>& items,
                        const char* help) {
  ImGui::PushID(name.c_str());
  Label(label, name, help);
  const std::string current = Value(name);
  std::string preview = current;
  for (const auto& [text, shown] : items) {
    if (text == current) preview = shown;
  }
  ImGui::SetNextItemWidth(320.0f);
  if (ImGui::BeginCombo("##v", preview.c_str())) {
    for (const auto& [text, shown] : items) {
      if (ImGui::Selectable(shown.c_str(), text == current)) Stage(name, text);
    }
    ImGui::EndCombo();
  }
  ImGui::PopID();
}

void Sf3Launcher::SliderF(const char* label, const std::string& name, float min, float max,
                          const char* format, const char* help, float display_scale) {
  ImGui::PushID(name.c_str());
  Label(label, name, help);
  float value = static_cast<float>(std::atof(Value(name).c_str())) * display_scale;
  ImGui::SetNextItemWidth(320.0f);
  if (ImGui::SliderFloat("##v", &value, min * display_scale, max * display_scale, format)) {
    const double stored = std::round(value / display_scale * 1000.0) / 1000.0;
    char text[32];
    std::snprintf(text, sizeof(text), "%g", stored);
    Stage(name, text);
  }
  ImGui::PopID();
}

void Sf3Launcher::Folder(const char* label, const std::string& name, const char* help,
                         bool allow_image) {
  ImGui::PushID(name.c_str());
  Label(label, name, help);
  std::string value = Value(name);
  char buffer[1024];
  std::snprintf(buffer, sizeof(buffer), "%s", value.c_str());
  ImGui::SetNextItemWidth(allow_image ? -240.0f : -120.0f);
  if (ImGui::InputText("##v", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue) ||
      (ImGui::IsItemDeactivatedAfterEdit())) {
    Stage(name, buffer);
  }
  ImGui::SameLine();
  if (ImGui::Button(allow_image ? "Folder..." : "Browse...", {110, 0})) browse_for_ = name;
  if (allow_image) {
    ImGui::SameLine();
    if (ImGui::Button("Disc image...", {110, 0})) {
      browse_for_ = name;
      browse_image_ = true;
    }
  }
  ImGui::PopID();
}

void Sf3Launcher::KeyRow(const char* label, const std::string& name) {
  ImGui::PushID(name.c_str());
  ImGui::TableNextRow();
  ImGui::TableNextColumn();
  ImGui::AlignTextToFramePadding();
  const bool changed = staged_.count(name) != 0;
  ImGui::TextColored(changed ? kGold : kText, "%s%s", label, changed ? " *" : "");
  auto parts = SplitList(Value(name));
  parts.resize(2);
  for (int slot = 0; slot < 2; ++slot) {
    ImGui::TableNextColumn();
    ImGui::PushID(slot);
    const bool capturing = capture_ && capture_name_ == name && capture_slot_ == slot;
    std::string text = capturing ? "Press a key..." : (parts[slot].empty() ? "-" : parts[slot]);
    if (capturing) ImGui::PushStyleColor(ImGuiCol_Button, kGoldDim);
    if (ImGui::Button(text.c_str(), {-FLT_MIN, 0}) && !capture_) {
      capture_ = input_.CreateKeyCapture({});
      capture_name_ = name;
      capture_slot_ = slot;
      capture_->Begin();
    }
    if (capturing) ImGui::PopStyleColor();
    if (ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) {
      parts[slot].clear();
      Stage(name, JoinList(parts));
    }
    ImGui::PopID();
  }
  ImGui::PopID();
}

// ---------------------------------------------------------------------------------------------
// Pages

void Sf3Launcher::DrawSidebar() {
  static const char* kPages[] = {"Home", "Graphics", "Audio", "Controls", "Game", "Advanced"};
  ImGui::Dummy({0, 18});
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.15f);
  for (int i = 0; i < 6; ++i) {
    const bool selected = static_cast<int>(page_) == i;
    ImGui::PushStyleColor(ImGuiCol_Text, selected ? kGold : kText);
    ImGui::PushStyleColor(ImGuiCol_Header, kPanelHi);
    ImGui::PushStyleColor(ImGuiCol_HeaderHovered, kPanelHi);
    if (ImGui::Selectable((std::string("   ") + kPages[i]).c_str(), selected, 0, {0, 38})) {
      page_ = static_cast<Page>(i);
    }
    ImGui::PopStyleColor(3);
  }
  ImGui::PopFont();
}

void Sf3Launcher::DrawGameFolderStatus() {
  const std::string root = Value("title.game_root");
  const std::string problem = CheckGameFolder(root);
  if (problem.empty()) {
    if (root != detected_root_) {  // reads the disc, so only when the folder changes
      detected_root_ = root;
      detected_build_ = static_cast<int>(Sf3DetectBuild(root));
    }
    const auto build = static_cast<Sf3Build>(detected_build_);
    ImGui::TextColored(kGood, "Game found");
    ImGui::SameLine();
    ImGui::TextColored(build == Sf3Build::kUnknown ? kBad : kText, "%s", Sf3BuildLabel(build));
    Help(build == Sf3Build::kUnknown
             ? "This default.xex is neither the devkit nor the retail build this port was made "
               "from, so it will not start."
             : "Both the devkit and the retail disc work; each has its own recompiled program, "
               "picked when you press Play.");
    ImGui::SameLine();
    ImGui::TextColored(kTextDim, "%s", root.c_str());
  } else {
    ImGui::TextColored(kBad, "%s", problem.c_str());
    ImGui::SameLine();
    if (ImGui::SmallButton("Choose the game folder")) browse_for_ = "title.game_root";
    ImGui::SameLine();
    if (ImGui::SmallButton("Choose a disc image")) {
      browse_for_ = "title.game_root";
      browse_image_ = true;
    }
  }
}

void Sf3Launcher::DrawHome() {
  ImGui::Dummy({0, 24});
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 3.0f);
  ImGui::TextColored(kGold, "Spectral Force 3");
  ImGui::PopFont();
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.2f);
  ImGui::TextColored(kTextDim, "Innocent Rage  -  Xbox 360  -  native PC port (ReXGlue)");
  ImGui::PopFont();
  ImGui::Dummy({0, 10});
  DrawGameFolderStatus();
  ImGui::Dummy({0, 24});

  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.6f);
  if (BigButton("PLAY", {260, 64}, true)) play_requested_ = true;
  ImGui::PopFont();

  ImGui::Dummy({0, 20});
  SectionTitle("Quick settings");
  DrawDisplayMode();
  if (Sf3ThisBuild() == Sf3Build::kRetail) DrawRenderer();
  DrawResolutionScale();
  Check("VSync", "gpu.vsync");
  Check("Show FPS", "sf3.show_fps", "The game's frame rate in the top right corner. Also in the in-game menu.");
  SliderF("Music volume", "sf3.music_volume", 0.0f, 2.0f, "%.0f%%", nullptr, 100.0f);
  SliderF("Master volume", "apu.gain", 0.0f, 2.0f, "%.0f%%", nullptr, 100.0f);
}

void Sf3Launcher::DrawDisplayMode() {
  const char* name = "ui.fullscreen";
  ImGui::PushID("display_mode");
  const bool fs_on = Value("ui.fullscreen") == "true";
  const bool exclusive = Value("ui.fullscreen_exclusive") == "true";
  const int mode = !fs_on ? 0 : (exclusive ? 2 : 1);
  Label("Display mode", name, nullptr);
  static const char* kModes[] = {"Windowed", "Borderless fullscreen", "Exclusive fullscreen"};
  ImGui::SetNextItemWidth(320.0f);
  if (ImGui::BeginCombo("##v", kModes[mode])) {
    for (int i = 0; i < 3; ++i) {
      if (ImGui::Selectable(kModes[i], i == mode)) {
        Stage("ui.fullscreen", i == 0 ? "false" : "true");
        Stage("ui.fullscreen_exclusive", i == 2 ? "true" : "false");
      }
    }
    ImGui::EndCombo();
  }
  ImGui::PopID();
}

void Sf3Launcher::DrawResolutionScale() {
  ImGui::PushID("res_scale");
  const std::string x = Value("gpu.resolution_scale_x");
  Label("Internal resolution", "gpu.resolution_scale_x",
        "Renders the game at a multiple of 720p. Higher is sharper and slower.");
  static const std::pair<const char*, const char*> kScales[] = {
      {"1", "1x (1280x720, original)"}, {"2", "2x (2560x1440)"}, {"3", "3x (3840x2160)"},
      {"4", "4x (5120x2880)"}};
  const char* preview = x.c_str();
  for (const auto& [v, label] : kScales) {
    if (x == v) preview = label;
  }
  ImGui::SetNextItemWidth(320.0f);
  if (ImGui::BeginCombo("##v", preview)) {
    for (const auto& [v, label] : kScales) {
      if (ImGui::Selectable(label, x == v)) {
        Stage("gpu.resolution_scale_x", v);
        Stage("gpu.resolution_scale_y", v);
      }
    }
    ImGui::EndCombo();
  }
  ImGui::PopID();
}

void Sf3Launcher::DrawWindowSize() {
  ImGui::PushID("window_size");
  const std::string w = Value("ui.window_width");
  const std::string h = Value("ui.window_height");
  Label("Window size", "ui.window_width", "Size of the window when it is not fullscreen.");
  static const std::pair<const char*, const char*> kSizes[] = {
      {"0x0", "Automatic"}, {"1280x720", "1280 x 720"}, {"1600x900", "1600 x 900"},
      {"1920x1080", "1920 x 1080"}, {"2560x1440", "2560 x 1440"}};
  const std::string current = w + "x" + h;
  const char* preview = current.c_str();
  for (const auto& [v, label] : kSizes) {
    if (current == v) preview = label;
  }
  ImGui::SetNextItemWidth(320.0f);
  if (ImGui::BeginCombo("##v", preview)) {
    for (const auto& [v, label] : kSizes) {
      if (ImGui::Selectable(label, current == v)) {
        const std::string s = v;
        const auto x = s.find('x');
        Stage("ui.window_width", s.substr(0, x));
        Stage("ui.window_height", s.substr(x + 1));
      }
    }
    ImGui::EndCombo();
  }
  ImGui::PopID();
}

bool Sf3Launcher::NativeRenderer() const {
  return Sf3ThisBuild() == Sf3Build::kRetail && Value("gpu.driver") == "null";
}

// The retail build draws with its own renderer (src/native) by default; ReXGlue's emulation of the
// Xbox 360's GPU stays available. The devkit build has only the emulated one.
void Sf3Launcher::DrawRenderer() {
  Combo("Renderer", "gpu.driver", {{"null", "Native (faster)"}, {"any", "Emulated (ReXGlue)"}},
        "Native draws the game with the port's own Vulkan renderer. Emulated runs ReXGlue's "
        "emulation of the Xbox 360's GPU: slower, with resolution scaling and FXAA. Takes effect "
        "at the next start.");
}

void Sf3Launcher::DrawGraphics() {
  const bool native = NativeRenderer();
  if (Sf3ThisBuild() == Sf3Build::kRetail) {
    SectionTitle("Renderer");
    DrawRenderer();
  }
  SectionTitle("Display");
  DrawDisplayMode();
  DrawWindowSize();
  Check("VSync", "gpu.vsync", "Waits for the display refresh. Prevents tearing.");
  Combo("Frame rate target", "gpu.frame_limit",
        {{"0", "Off"}, {"30", "30 fps"}, {"60", "60 fps"}, {"120", "120 fps"}, {"240", "240 fps"}},
        "The most frames a second the game draws. With VSync on the game keeps to the display's "
        "60 Hz, so 120 and 240 need VSync off. The game's animations run on time, not frames, "
        "so they keep their speed at any rate.");
  Check("Keep aspect ratio", "gpu.xenos.present_letterbox",
        "Adds black bars instead of stretching the picture.");

  SectionTitle("Quality");
  DrawResolutionScale();
  Combo("Anti-aliasing", "gpu.xenos.swap_post_effect",
        {{"none", "Off"}, {"fxaa", "FXAA"}, {"fxaa_extreme", "FXAA (extreme)"}},
        "Smooths jagged edges on the final picture. Cheap; softens the picture a little.");
  if (native) {
    // The native renderer's MSAA: the game draws one pass and the GPU adds 4 samples a pixel.
    Check("MSAA (4x)", "sf3.battle_msaa",
          "Smooths the edges of 3D objects by drawing each pixel with 4 samples. Sharper than "
          "FXAA, costs more, more so at a higher internal resolution. Can be combined with FXAA. "
          "Takes effect at the next start.");
  }
  // gpu.anisotropic_override is Xenos' AnisoFilter: 1 is 1x (none), 2 is 2x ... 5 is 16x.
  Combo("Texture filtering", "gpu.anisotropic_override",
        {{"-1", "As the game sets it"}, {"0", "Off"}, {"2", "Anisotropic 2x"},
         {"3", "Anisotropic 4x"}, {"4", "Anisotropic 8x"}, {"5", "Anisotropic 16x"}},
        "Keeps textures sharp on surfaces seen at an angle, like the ground.");

  SectionTitle("Performance");
  if (native) {
    Check("Show FPS", "sf3.show_fps",
          "The game's frame rate in the top right corner. Also in the in-game menu.");
    ImGui::Spacing();
    ImGui::TextColored(kTextDim, "In game: F3 shows frame times, F4 opens every setting.");
    return;
  }
  Check("Compile shaders in the background", "gpu.xenos.async_shader_compilation",
        "Avoids stutter the first time an effect appears. Objects can be missing for a moment.");
  Check("Keep compiled shaders on disk", "gpu.xenos.store_shaders");
  Check("Battle anti-aliasing (4x MSAA)", "sf3.battle_msaa",
        "The game draws battles four times to smooth edges. Off is about 20% faster; FXAA above "
        "smooths edges more cheaply. Takes effect at the next start.");
  Check("Show FPS", "sf3.show_fps", "The game's frame rate in the top right corner. Also in the in-game menu.");
  ImGui::Spacing();
  ImGui::TextColored(kTextDim, "In game: F3 shows frame times, F4 opens every setting.");
}

void Sf3Launcher::DrawAudio() {
  SectionTitle("Volume");
  SliderF("Master volume", "apu.gain", 0.0f, 2.0f, "%.0f%%", nullptr, 100.0f);
  SliderF("Music volume", "sf3.music_volume", 0.0f, 2.0f, "%.0f%%",
          "Battle and map music, on top of the master volume.", 100.0f);
  Check("Mute", "apu.mute");
  Check("Mute when the window is in the background", "apu.mute_unfocused");
  SectionTitle("Output");
  Check("Stereo only", "apu.force_stereo",
        "Mixes surround down to two channels even on a surround device.");
}

void Sf3Launcher::DrawControls() {
  if (capture_) {
    if (auto source = capture_->Poll()) {
      auto parts = SplitList(Value(capture_name_));
      parts.resize(2);
      parts[capture_slot_] = rex::InputSourceToString(*source);
      Stage(capture_name_, JoinList(parts));
      capture_.reset();
    } else if (capture_->WasCanceled()) {
      capture_.reset();
    }
  }

  SectionTitle("Keyboard and mouse");
  Check("Keyboard acts as a controller", "hid.mnk_mode");
  Check("Mouse moves the right stick", "hid.mnk_mouse");
  SliderF("Mouse sensitivity", "hid.mnk_sensitivity", 0.1f, 5.0f, "%.2f");

  SectionTitle("Key bindings");
  ImGui::TextColored(kTextDim,
                     "Click a slot and press a key. Right-click clears it. Hold Escape to cancel.");
  if (ImGui::BeginTable("keys", 3,
                        ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                            ImGuiTableFlags_SizingStretchProp)) {
    ImGui::TableSetupColumn("Button", ImGuiTableColumnFlags_WidthStretch, 1.2f);
    ImGui::TableSetupColumn("Key", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableSetupColumn("Alternative", ImGuiTableColumnFlags_WidthStretch, 1.0f);
    ImGui::TableHeadersRow();
    for (const auto& action : kKeyActions) KeyRow(action.label, action.setting);
    ImGui::EndTable();
  }
  if (ImGui::Button("Reset keys to defaults")) {
    for (const auto& action : kKeyActions) Stage(action.setting, Default(action.setting));
  }

  SectionTitle("Controller");
  Check("Vibration", "hid.vibration");
  SliderF("Left stick dead zone", "hid.left_stick_deadzone", 0.0f, 0.5f, "%.2f");
  SliderF("Right stick dead zone", "hid.right_stick_deadzone", 0.0f, 0.5f, "%.2f");
  Check("Controller works in the background", "hid.background_input");
}

void Sf3Launcher::DrawGame() {
  SectionTitle("Game files");
  Folder("Game folder", "title.game_root",
         "The disc or a copy of it: the folder with default.xex and 360Resource, or a disc image "
         "(.iso). The devkit and the retail disc both work.",
         true);
  ImGui::Dummy({kLabelWidth - 8, 0});
  ImGui::SameLine();
  DrawGameFolderStatus();

  SectionTitle("Language");
  Combo("Console language", "kernel.user_language",
        {{"1", "English"}, {"2", "Japanese"}, {"3", "German"}, {"4", "French"},
         {"5", "Spanish"}, {"6", "Italian"}, {"7", "Korean"}, {"8", "Chinese (Traditional)"},
         {"9", "Portuguese"}, {"10", "Chinese (Simplified)"}, {"11", "Polish"},
         {"12", "Russian"}},
        "The language the console reports. This disc is the English release, so other "
        "languages may not change anything.");

  SectionTitle("Saves and mods");
  Folder("Saves folder", "app.user_root",
         "Where saves, their backups and the shader cache are kept. Shared by every build.");
  Folder("Mods folder", "title.game_vfs_overlay",
         "Files here replace the disc's files with the same path, for example "
         "360Resource/MEDIA/BGM/4000200.wav.");
}

void Sf3Launcher::DrawAdvanced() {
  SectionTitle("Launcher");
  Check("Start the game directly next time", "sf3.skip_launcher",
        "Skips this screen. Start with --sf3.skip_launcher=false to see it again.");

  SectionTitle("Linux");
  Combo("Window system", "ui.sdl.video_driver",
        {{"", "Automatic"}, {"wayland", "Wayland"}, {"x11", "X11 (XWayland)"}});
  {
    // The cards by name when the native renderer has listed them (Vulkan's order, which both
    // renderers index), else by number.
    std::vector<std::pair<std::string, std::string>> cards = {{"-1", "Automatic"}};
    const std::vector<std::string> names = sf3::native::GpuNames();
    for (size_t i = 0; i < std::max<size_t>(names.size(), names.empty() ? 3 : 0); ++i)
      cards.emplace_back(std::to_string(i), i < names.size() ? names[i] : "Card " + std::to_string(i));
    Combo("Graphics card", "gpu.vulkan.device", cards,
          "On laptops with two GPUs, choose the dedicated one if the picture is black. Takes "
          "effect at the next start.");
  }

  SectionTitle("Files");
  auto config = settings_.Find("app.config_file");
  const std::string config_path = config ? (*config)->GetText() : "";
  ImGui::TextColored(kTextDim, "Config file: %s", config_path.c_str());
  auto log_root = settings_.Find("app.log_root");
  const std::string logs = log_root ? (*log_root)->GetText() : "";
  ImGui::TextColored(kTextDim, "Logs: %s", logs.c_str());
  if (ImGui::Button("Open the logs folder")) {
    SDL_OpenURL(("file://" + logs).c_str());
  }
  ImGui::SameLine();
  if (ImGui::Button("Open the config file")) {
    SDL_OpenURL(("file://" + config_path).c_str());
  }

  SectionTitle("Reset");
  if (ImGui::Button("Reset every setting on these pages to its default")) {
    static const char* kAll[] = {
        "ui.fullscreen", "ui.fullscreen_exclusive", "ui.window_width", "ui.window_height",
        "gpu.vsync", "sf3.show_fps", "gpu.frame_limit", "gpu.xenos.present_letterbox", "gpu.resolution_scale_x",
        "gpu.resolution_scale_y", "gpu.xenos.swap_post_effect", "gpu.anisotropic_override",
        "sf3.battle_msaa", "gpu.driver",
        "gpu.xenos.async_shader_compilation", "gpu.xenos.store_shaders", "apu.gain",
        "sf3.music_volume", "apu.mute", "apu.mute_unfocused", "apu.force_stereo",
        "hid.mnk_mouse", "hid.mnk_sensitivity", "hid.vibration", "hid.left_stick_deadzone",
        "hid.right_stick_deadzone", "hid.background_input", "kernel.user_language",
        "ui.sdl.video_driver", "gpu.vulkan.device"};
    for (const char* name : kAll) Stage(name, Default(name));
    for (const auto& action : kKeyActions) Stage(action.setting, Default(action.setting));
  }
}

void Sf3Launcher::DrawFooter() {
  ImGui::PushStyleColor(ImGuiCol_Separator, kPanelHi);
  ImGui::Separator();
  ImGui::PopStyleColor();
  ImGui::Dummy({0, 4});
  if (!status_.empty()) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(status_error_ ? kBad : kGood, "%s", status_.c_str());
  } else if (!staged_.empty()) {
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kGold, "%zu unsaved change%s", staged_.size(),
                       staged_.size() == 1 ? "" : "s");
  } else {
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kTextDim, "Settings are saved to sf3.toml next to the game.");
  }
  const float right = ImGui::GetWindowContentRegionMax().x;
  ImGui::SameLine(right - 3 * 130 - 16);
  if (BigButton("Quit", {130, 36}, false)) result_ = Result::kQuit;
  ImGui::SameLine();
  ImGui::BeginDisabled(staged_.empty());
  if (BigButton("Save", {130, 36}, false)) save_requested_ = true;
  ImGui::EndDisabled();
  ImGui::SameLine();
  if (BigButton(AnyRestartPending() ? "Save & Play" : "Play", {130, 36}, true)) {
    play_requested_ = true;
  }
}

bool Sf3Launcher::Draw(ImGuiIO& io) {
  ImGui::SetNextWindowPos({0, 0});
  ImGui::SetNextWindowSize(io.DisplaySize);
  ImGui::PushStyleColor(ImGuiCol_WindowBg, kBg);
  ImGui::PushStyleColor(ImGuiCol_ChildBg, kBg);
  ImGui::PushStyleColor(ImGuiCol_Text, kText);
  ImGui::PushStyleColor(ImGuiCol_FrameBg, kPanelHi);
  ImGui::PushStyleColor(ImGuiCol_FrameBgHovered, ImVec4{0.18f, 0.21f, 0.31f, 1});
  ImGui::PushStyleColor(ImGuiCol_FrameBgActive, ImVec4{0.22f, 0.25f, 0.36f, 1});
  ImGui::PushStyleColor(ImGuiCol_CheckMark, kGold);
  ImGui::PushStyleColor(ImGuiCol_SliderGrab, kGold);
  ImGui::PushStyleColor(ImGuiCol_SliderGrabActive, kGoldDim);
  ImGui::PushStyleColor(ImGuiCol_Button, kPanelHi);
  ImGui::PushStyleColor(ImGuiCol_ButtonHovered, ImVec4{0.18f, 0.21f, 0.31f, 1});
  ImGui::PushStyleColor(ImGuiCol_ButtonActive, kPanel);
  ImGui::PushStyleColor(ImGuiCol_Header, kPanelHi);
  ImGui::PushStyleColor(ImGuiCol_HeaderHovered, ImVec4{0.18f, 0.21f, 0.31f, 1});
  ImGui::PushStyleColor(ImGuiCol_PopupBg, kPanel);
  ImGui::PushStyleColor(ImGuiCol_TableRowBgAlt, ImVec4{1, 1, 1, 0.025f});
  ImGui::PushStyleColor(ImGuiCol_TableHeaderBg, kPanel);
  ImGui::PushStyleColor(ImGuiCol_ScrollbarBg, kBg);
  ImGui::PushStyleColor(ImGuiCol_ScrollbarGrab, kPanelHi);
  ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabHovered, kGoldDim);
  ImGui::PushStyleColor(ImGuiCol_ScrollbarGrabActive, kGold);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowRounding, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, 0.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FrameRounding, 4.0f);
  ImGui::PushStyleVar(ImGuiStyleVar_FramePadding, {10, 6});
  ImGui::PushStyleVar(ImGuiStyleVar_ItemSpacing, {10, 8});
  ImGui::PushFont(nullptr, ImGui::GetStyle().FontSizeBase * 1.15f);

  ImGui::Begin("SF3 Launcher", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoMove |
                   ImGuiWindowFlags_NoSavedSettings | ImGuiWindowFlags_NoBringToFrontOnFocus);

  const float footer = 60.0f;
  ImGui::PushStyleColor(ImGuiCol_ChildBg, kPanel);
  ImGui::BeginChild("sidebar", {200, -footer});
  DrawSidebar();
  ImGui::EndChild();
  ImGui::PopStyleColor();
  ImGui::SameLine();
  ImGui::BeginChild("page", {0, -footer}, ImGuiChildFlags_AlwaysUseWindowPadding);
  ImGui::Indent(16);
  switch (page_) {
    case Page::kHome: DrawHome(); break;
    case Page::kGraphics: DrawGraphics(); break;
    case Page::kAudio: DrawAudio(); break;
    case Page::kControls: DrawControls(); break;
    case Page::kGame: DrawGame(); break;
    case Page::kAdvanced: DrawAdvanced(); break;
  }
  ImGui::Unindent(16);
  ImGui::EndChild();
  DrawFooter();
  ImGui::End();

  ImGui::PopFont();
  ImGui::PopStyleVar(5);
  ImGui::PopStyleColor(21);
  return true;
}
