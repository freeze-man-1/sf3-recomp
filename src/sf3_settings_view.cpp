// sf3 - the settings of the launcher and the in-game menu. See sf3_settings_view.h.

#include "sf3_settings_view.h"

#include "sf3_achievements.h"
#include "sf3_disc.h"
#include "sf3_pad.h"
#include "sf3_ui.h"
#include "native/sf3_native_gpu.h"

#include <rex/hid/input_system.h>
#include <rex/input_keys.h>
#include <rex/logging/log_category.h>
#include <rex/path_settings.h>
#include <rex/setting.h>
#include <rex/settings_registry.h>
#include <rex/ui/ui_system.h>

#include <SDL3/SDL.h>
#include <imgui.h>

#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>

#ifndef SF3_VERSION
#define SF3_VERSION "dev"
#endif

namespace fs = std::filesystem;
using namespace sf3::ui;
using sf3::pad::Input;

namespace {

// ImGui's keys as ReXGlue's virtual keys, for the key capture: while a menu is open ReXGlue gives the
// keys to ImGui and not to its input system, so the capture reads them from ImGui. The pairs are
// the reverse of ReXGlue's own table in src/ui/imgui_host.cpp.
struct ImGuiKeyToVk {
  ImGuiKey imgui;
  rex::VirtualKey vk;
};
const ImGuiKeyToVk kImGuiKeys[] = {
    {ImGuiKey_Tab, rex::VirtualKey::kTab},
    {ImGuiKey_LeftArrow, rex::VirtualKey::kLeft},
    {ImGuiKey_RightArrow, rex::VirtualKey::kRight},
    {ImGuiKey_UpArrow, rex::VirtualKey::kUp},
    {ImGuiKey_DownArrow, rex::VirtualKey::kDown},
    {ImGuiKey_Home, rex::VirtualKey::kHome},
    {ImGuiKey_End, rex::VirtualKey::kEnd},
    {ImGuiKey_PageUp, rex::VirtualKey::kPrior},
    {ImGuiKey_PageDown, rex::VirtualKey::kNext},
    {ImGuiKey_Insert, rex::VirtualKey::kInsert},
    {ImGuiKey_Delete, rex::VirtualKey::kDelete},
    {ImGuiKey_Backspace, rex::VirtualKey::kBack},
    {ImGuiKey_Enter, rex::VirtualKey::kReturn},
    {ImGuiKey_Escape, rex::VirtualKey::kEscape},
    {ImGuiKey_Space, rex::VirtualKey::kSpace},
    {ImGuiKey_A, rex::VirtualKey::kA},
    {ImGuiKey_B, rex::VirtualKey::kB},
    {ImGuiKey_C, rex::VirtualKey::kC},
    {ImGuiKey_D, rex::VirtualKey::kD},
    {ImGuiKey_E, rex::VirtualKey::kE},
    {ImGuiKey_F, rex::VirtualKey::kF},
    {ImGuiKey_G, rex::VirtualKey::kG},
    {ImGuiKey_H, rex::VirtualKey::kH},
    {ImGuiKey_I, rex::VirtualKey::kI},
    {ImGuiKey_J, rex::VirtualKey::kJ},
    {ImGuiKey_K, rex::VirtualKey::kK},
    {ImGuiKey_L, rex::VirtualKey::kL},
    {ImGuiKey_M, rex::VirtualKey::kM},
    {ImGuiKey_N, rex::VirtualKey::kN},
    {ImGuiKey_O, rex::VirtualKey::kO},
    {ImGuiKey_P, rex::VirtualKey::kP},
    {ImGuiKey_Q, rex::VirtualKey::kQ},
    {ImGuiKey_R, rex::VirtualKey::kR},
    {ImGuiKey_S, rex::VirtualKey::kS},
    {ImGuiKey_T, rex::VirtualKey::kT},
    {ImGuiKey_U, rex::VirtualKey::kU},
    {ImGuiKey_V, rex::VirtualKey::kV},
    {ImGuiKey_W, rex::VirtualKey::kW},
    {ImGuiKey_X, rex::VirtualKey::kX},
    {ImGuiKey_Y, rex::VirtualKey::kY},
    {ImGuiKey_Z, rex::VirtualKey::kZ},
    {ImGuiKey_0, rex::VirtualKey::k0},
    {ImGuiKey_1, rex::VirtualKey::k1},
    {ImGuiKey_2, rex::VirtualKey::k2},
    {ImGuiKey_3, rex::VirtualKey::k3},
    {ImGuiKey_4, rex::VirtualKey::k4},
    {ImGuiKey_5, rex::VirtualKey::k5},
    {ImGuiKey_6, rex::VirtualKey::k6},
    {ImGuiKey_7, rex::VirtualKey::k7},
    {ImGuiKey_8, rex::VirtualKey::k8},
    {ImGuiKey_9, rex::VirtualKey::k9},
    {ImGuiKey_F1, rex::VirtualKey::kF1},
    {ImGuiKey_F2, rex::VirtualKey::kF2},
    {ImGuiKey_F3, rex::VirtualKey::kF3},
    {ImGuiKey_F4, rex::VirtualKey::kF4},
    {ImGuiKey_F5, rex::VirtualKey::kF5},
    {ImGuiKey_F6, rex::VirtualKey::kF6},
    {ImGuiKey_F7, rex::VirtualKey::kF7},
    {ImGuiKey_F8, rex::VirtualKey::kF8},
    {ImGuiKey_F9, rex::VirtualKey::kF9},
    {ImGuiKey_F10, rex::VirtualKey::kF10},
    {ImGuiKey_F11, rex::VirtualKey::kF11},
    {ImGuiKey_F12, rex::VirtualKey::kF12},
    {ImGuiKey_LeftShift, rex::VirtualKey::kShift},
    {ImGuiKey_LeftCtrl, rex::VirtualKey::kControl},
    {ImGuiKey_LeftAlt, rex::VirtualKey::kMenu},
    {ImGuiKey_CapsLock, rex::VirtualKey::kCapital},
    {ImGuiKey_NumLock, rex::VirtualKey::kNumLock},
    {ImGuiKey_ScrollLock, rex::VirtualKey::kScroll},
    {ImGuiKey_PrintScreen, rex::VirtualKey::kSnapshot},
    {ImGuiKey_Pause, rex::VirtualKey::kPause},
    {ImGuiKey_GraveAccent, rex::VirtualKey::kOem3},
    {ImGuiKey_Minus, rex::VirtualKey::kOemMinus},
    {ImGuiKey_Equal, rex::VirtualKey::kOemPlus},
    {ImGuiKey_LeftBracket, rex::VirtualKey::kOem4},
    {ImGuiKey_RightBracket, rex::VirtualKey::kOem6},
    {ImGuiKey_Backslash, rex::VirtualKey::kOem5},
    {ImGuiKey_Semicolon, rex::VirtualKey::kOem1},
    {ImGuiKey_Apostrophe, rex::VirtualKey::kOem7},
    {ImGuiKey_Comma, rex::VirtualKey::kOemComma},
    {ImGuiKey_Period, rex::VirtualKey::kOemPeriod},
    {ImGuiKey_Slash, rex::VirtualKey::kOem2},
    {ImGuiKey_Keypad0, rex::VirtualKey::kNumpad0},
    {ImGuiKey_Keypad1, rex::VirtualKey::kNumpad1},
    {ImGuiKey_Keypad2, rex::VirtualKey::kNumpad2},
    {ImGuiKey_Keypad3, rex::VirtualKey::kNumpad3},
    {ImGuiKey_Keypad4, rex::VirtualKey::kNumpad4},
    {ImGuiKey_Keypad5, rex::VirtualKey::kNumpad5},
    {ImGuiKey_Keypad6, rex::VirtualKey::kNumpad6},
    {ImGuiKey_Keypad7, rex::VirtualKey::kNumpad7},
    {ImGuiKey_Keypad8, rex::VirtualKey::kNumpad8},
    {ImGuiKey_Keypad9, rex::VirtualKey::kNumpad9},
    {ImGuiKey_KeypadAdd, rex::VirtualKey::kAdd},
    {ImGuiKey_KeypadSubtract, rex::VirtualKey::kSubtract},
    {ImGuiKey_KeypadMultiply, rex::VirtualKey::kMultiply},
    {ImGuiKey_KeypadDivide, rex::VirtualKey::kDivide},
    {ImGuiKey_KeypadDecimal, rex::VirtualKey::kDecimal},
};

// The mouse buttons a key can be: middle and the two side buttons (left cancels, right clears).
const std::pair<ImGuiMouseButton, rex::VirtualKey> kMouseKeys[] = {
    {ImGuiMouseButton_Middle, rex::VirtualKey::kMButton},
    {3, rex::VirtualKey::kXButton1},
    {4, rex::VirtualKey::kXButton2},
};

bool AnyCaptureKeyDown() {
  for (const auto& k : kImGuiKeys) {
    if (ImGui::IsKeyDown(k.imgui)) return true;
  }
  return false;
}

// ---------------------------------------------------------------------------------------------
// The game's inputs, as the Controls tab lists them.

struct Action {
  const char* name;
  const char* does;     // what it does in the game, or null
  int pad;              // the game's pad input it is (sf3::pad::Input), -1 for a stick direction
  const char* stick;    // for a stick direction: how the controller does it
  const char* keybind;  // the keys: ReXGlue's setting
};

constexpr Action kActions[] = {
    {"Confirm", "Choose, talk; the battle wheel's A command", sf3::pad::kA, nullptr, "hid.keybind_a"},
    {"Cancel", "Go back; the battle wheel's B command", sf3::pad::kB, nullptr, "hid.keybind_b"},
    {"Command X", "The battle wheel's X command", sf3::pad::kX, nullptr, "hid.keybind_x"},
    {"Command Y", "The battle wheel's Y command", sf3::pad::kY, nullptr, "hid.keybind_y"},
    {"Command LB", "The battle wheel's LB command", sf3::pad::kLB, nullptr,
     "hid.keybind_left_shoulder"},
    {"Command RB", "The battle wheel's RB command", sf3::pad::kRB, nullptr,
     "hid.keybind_right_shoulder"},
    {"Left trigger", nullptr, sf3::pad::kLT, nullptr, "hid.keybind_left_trigger"},
    {"Right trigger", nullptr, sf3::pad::kRT, nullptr, "hid.keybind_right_trigger"},
    {"Start", "Pause; closes the level-up screen", sf3::pad::kStart, nullptr, "hid.keybind_start"},
    {"Back", nullptr, sf3::pad::kBack, nullptr, "hid.keybind_back"},
    {"Left stick press", nullptr, sf3::pad::kLS, nullptr, "hid.keybind_lstick_press"},
    {"Right stick press", nullptr, sf3::pad::kRS, nullptr, "hid.keybind_rstick_press"},
    {"D-pad up", nullptr, sf3::pad::kUp, nullptr, "hid.keybind_dpad_up"},
    {"D-pad down", nullptr, sf3::pad::kDown, nullptr, "hid.keybind_dpad_down"},
    {"D-pad left", nullptr, sf3::pad::kLeft, nullptr, "hid.keybind_dpad_left"},
    {"D-pad right", nullptr, sf3::pad::kRight, nullptr, "hid.keybind_dpad_right"},
    {"Move up", "The cursor and the menus", -1, "Left stick up", "hid.keybind_lstick_up"},
    {"Move down", nullptr, -1, "Left stick down", "hid.keybind_lstick_down"},
    {"Move left", nullptr, -1, "Left stick left", "hid.keybind_lstick_left"},
    {"Move right", nullptr, -1, "Left stick right", "hid.keybind_lstick_right"},
    {"Right stick up", nullptr, -1, "Right stick up", "hid.keybind_rstick_up"},
    {"Right stick down", nullptr, -1, "Right stick down", "hid.keybind_rstick_down"},
    {"Right stick left", nullptr, -1, "Right stick left", "hid.keybind_rstick_left"},
    {"Right stick right", nullptr, -1, "Right stick right", "hid.keybind_rstick_right"},
};
constexpr int kActionCount = static_cast<int>(std::size(kActions));

// The keyboard preset "Arrow keys": the arrows move, Z / X confirm and cancel.
struct KeyPreset {
  const char* keybind;
  const char* keys;
};
constexpr KeyPreset kArrowKeys[] = {
    {"hid.keybind_a", "Z,Space"},          {"hid.keybind_b", "X,Backspace"},
    {"hid.keybind_x", "C"},                {"hid.keybind_y", "V"},
    {"hid.keybind_left_shoulder", "A"},    {"hid.keybind_right_shoulder", "S"},
    {"hid.keybind_left_trigger", "Q"},     {"hid.keybind_right_trigger", "W"},
    {"hid.keybind_start", "Return"},       {"hid.keybind_back", "Tab"},
    {"hid.keybind_lstick_press", "F"},     {"hid.keybind_rstick_press", "G"},
    {"hid.keybind_dpad_up", "Shift+Up"},   {"hid.keybind_dpad_down", "Shift+Down"},
    {"hid.keybind_dpad_left", "Shift+Left"}, {"hid.keybind_dpad_right", "Shift+Right"},
    {"hid.keybind_lstick_up", "Up"},       {"hid.keybind_lstick_down", "Down"},
    {"hid.keybind_lstick_left", "Left"},   {"hid.keybind_lstick_right", "Right"},
    {"hid.keybind_rstick_up", "I"},        {"hid.keybind_rstick_down", "K"},
    {"hid.keybind_rstick_left", "J"},      {"hid.keybind_rstick_right", "L"},
};

// Every setting the tabs show, for "Reset every setting".
constexpr const char* kResettable[] = {
    "ui.fullscreen", "ui.fullscreen_exclusive", "ui.window_width", "ui.window_height",
    "gpu.vsync", "sf3.show_fps", "gpu.frame_limit", "gpu.xenos.present_letterbox",
    "gpu.resolution_scale_x", "gpu.resolution_scale_y", "gpu.xenos.swap_post_effect",
    "gpu.anisotropic_override", "sf3.battle_msaa", "gpu.driver",
    "gpu.xenos.async_shader_compilation", "gpu.xenos.store_shaders", "apu.gain",
    "sf3.music_volume", "apu.mute", "apu.mute_unfocused", "apu.force_stereo", "hid.mnk_mode",
    "hid.mnk_mouse", "hid.mnk_sensitivity", "hid.vibration", "hid.left_stick_deadzone",
    "hid.right_stick_deadzone", "hid.background_input", "kernel.user_language",
    "ui.sdl.video_driver", "gpu.vulkan.device", "sf3.walk_through_allies", "sf3.cursor_walk",
    "sf3.click_to_move", "sf3.fast_walk", "sf3.fast_ai_turns", "sf3.damage_forecast",
    "sf3.threat_range", "sf3.threat_key", "sf3.auto_collect_items"};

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

// Sets "section.key = value" in a TOML file of [section] tables, keeping everything else. With
// no value, removes the key.
bool PatchToml(const fs::path& file, const std::string& full_name,
               const std::optional<std::string>& value) {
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
        if (value) {
          lines[i] = key + " = " + *value;
        } else {
          lines.erase(lines.begin() + static_cast<std::ptrdiff_t>(i));
        }
        done = true;
      }
    }
  }
  if (!done && value) {
    if (section_line >= 0) {
      // After the section's last line that is not blank, so the blank line before the next
      // section stays where it was.
      int at = insert_at >= 0 ? insert_at : static_cast<int>(lines.size());
      while (at - 1 > section_line && trim(lines[at - 1]).empty()) --at;
      lines.insert(lines.begin() + at, key + " = " + *value);
    } else {
      if (!lines.empty() && !trim(lines.back()).empty()) lines.emplace_back();
      lines.push_back("[" + section + "]");
      lines.push_back(key + " = " + *value);
    }
  }
  std::ofstream out(file, std::ios::trunc);
  for (const auto& line : lines) out << line << "\n";
  return static_cast<bool>(out);
}

// What was written for a setting the start froze, which keeps its old value until the next start.
struct FrozenEntry {
  std::string text;                 // the value it gets at the next start
  std::optional<std::string> toml;  // its entry, nullopt when removed
};
// The registry's Save writes a frozen setting's old value back, so every later save writes these
// again.
std::map<std::string, FrozenEntry>& FrozenEntries() {
  static std::map<std::string, FrozenEntry> entries;
  return entries;
}

float ControlX() { return Px(380); }

ImU32 Col(const ImVec4& c, float alpha = 1.0f) {
  return ImGui::ColorConvertFloat4ToU32({c.x, c.y, c.z, c.w * alpha});
}

// A key cap drawn at a place (the binding cells).
void DrawKey(ImDrawList* list, ImVec2 p, float h, const std::string& text, bool dim) {
  ImFont* font = GetFont(Font::kText);
  const float fs = TextSize() * 0.86f;
  const ImVec2 ts = font->CalcTextSizeA(fs, FLT_MAX, 0, text.c_str());
  const float w = ts.x + Px(14);
  const float a = dim ? 0.45f : 1.0f;
  list->AddRectFilled(p, {p.x + w, p.y + h}, Col({0.03f, 0.035f, 0.06f, 1}, a), Px(3));
  list->AddRectFilled({p.x, p.y + h - Px(3)}, {p.x + w, p.y + h}, Col(kGoldDim, 0.4f * a), Px(3));
  list->AddRect(p, {p.x + w, p.y + h}, Col(kIvory, 0.45f * a), Px(3), 0, Px(1));
  list->AddText(font, fs, {p.x + Px(7), p.y + (h - ts.y) * 0.5f - Px(1)}, Col(kIvory, a),
                text.c_str());
}

// A clickable cell of the bindings list. Returns true when chosen.
bool Cell(const char* id, float width, bool enabled, bool* hot_out) {
  const float h = ImGui::GetFrameHeight();
  const ImVec2 p = ImGui::GetCursorScreenPos();
  ImGui::BeginDisabled(!enabled);
  const bool pressed = ImGui::InvisibleButton(id, {width, h}, ImGuiButtonFlags_EnableNav);
  ImGui::EndDisabled();
  const bool hot = enabled && (ImGui::IsItemHovered() || NavFocused());
  ImDrawList* list = ImGui::GetWindowDrawList();
  if (enabled) {
    list->AddRectFilled(p, {p.x + width, p.y + h}, Col(hot ? kNightTop : kNightHi, hot ? 1.0f : 0.6f),
                        Px(3));
    if (hot) list->AddRect(p, {p.x + width, p.y + h}, Col(kGoldBright), Px(3), 0, Px(1.5f));
  }
  if (hot_out) *hot_out = hot;
  return pressed;
}

}  // namespace

// ---------------------------------------------------------------------------------------------

Sf3SettingsView::Sf3SettingsView(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
                                 rex::ISettingsRegistry& settings, Where where)
    : ui_(ui), input_(input), settings_(settings), where_(where) {}

Sf3SettingsView::~Sf3SettingsView() = default;

std::string Sf3SettingsView::Value(const std::string& name) const {
  if (auto it = staged_.find(name); it != staged_.end()) return it->second;
  if (auto it = FrozenEntries().find(name); it != FrozenEntries().end()) return it->second.text;
  auto s = settings_.Find(name);
  return s ? (*s)->GetText() : std::string{};
}

std::string Sf3SettingsView::Default(const std::string& name) const {
  auto s = settings_.Find(name);
  return s ? (*s)->GetDefaultText() : std::string{};
}

void Sf3SettingsView::Set(const std::string& name, const std::string& text, bool save) {
  auto s = settings_.Find(name);
  if (!s) return;
  if (auto ok = (*s)->Check(text); !ok) {
    SetStatus("Not a valid value for " + name + ": " + text, true);
    return;
  }
  reset_.erase(name);
  // Back to the value it has. Not for a frozen setting written since: its entry needs the change.
  if (text == (*s)->GetText() && !FrozenEntries().count(name)) {
    staged_.erase(name);
  } else {
    staged_[name] = text;
  }
  if (save) save_requested_ = true;
}

void Sf3SettingsView::ResetToDefault(const std::string& name) {
  auto s = settings_.Find(name);
  if (!s) return;
  // A default the port sets at start (ShownDefault) is not the registry's: write it.
  if (ShownDefault(name) != Default(name)) {
    Set(name, ShownDefault(name));
    return;
  }
  // Else the entry leaves sf3.toml, even when the value already is the default.
  staged_[name] = Default(name);
  reset_.insert(name);
}

bool Sf3SettingsView::NeedsRestart(const std::string& name) const {
  auto s = settings_.Find(name);
  if (!s) return false;
  const auto mode = (*s)->GetConstraints().mode;
  return (*s)->IsFrozen() || mode == rex::SettingMode::kRequiresRestart ||
         mode == rex::SettingMode::kInitOnly;
}

bool Sf3SettingsView::RestartPending() const {
  if (restart_pending_) return true;
  for (const auto& [name, text] : staged_) {
    if (NeedsRestart(name)) return true;
  }
  return false;
}

bool Sf3SettingsView::Save() {
  save_requested_ = false;
  if (staged_.empty()) return true;
  auto config_setting = settings_.Find("app.config_file");
  if (!config_setting) {
    SetStatus("No config file setting.", true);
    return false;
  }
  const fs::path config((*config_setting)->GetText());
  auto& frozen = FrozenEntries();
  bool pads = false;
  bool restart = false;
  for (const auto& [name, text] : staged_) {
    auto s = settings_.Find(name);
    if (!s) continue;
    if (NeedsRestart(name)) restart = true;
    if (name.rfind("sf3.pad_", 0) == 0) pads = true;
    const bool reset = reset_.count(name) != 0;
    if ((*s)->IsFrozen()) {
      frozen[name] = {text, reset ? std::nullopt
                                  : std::optional<std::string>(TomlValue((*s)->GetType(), text))};
      continue;
    }
    // A reset returns the setting to the default layer, which the save removes from the file.
    const auto r = reset ? settings_.Reset(name)
                         : settings_.SetText(rex::SettingLayer::kRuntime, name, text);
    if (!r) {
      SetStatus("Could not set " + name + ".", true);
      return false;
    }
  }
  if (auto r = settings_.Save(config); !r) {
    SetStatus("Could not write " + config.string() + ".", true);
    return false;
  }
  for (const auto& [name, entry] : frozen) {
    if (!PatchToml(config, name, entry.toml)) {
      SetStatus("Could not write " + name + " to " + config.string() + ".", true);
      return false;
    }
  }
  staged_.clear();
  reset_.clear();
  if (pads) sf3::pad::Reload();
  if (restart) restart_pending_ = true;
  SetStatus(restart ? "Saved. Some changes apply at the next start." : "Saved.", false);
  return true;
}

bool Sf3SettingsView::HasWork() const { return save_requested_ || browse_for_.has_value(); }

void Sf3SettingsView::Tick() {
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
    if (chosen && !chosen->empty()) Set(name, chosen->front().string());
  }
  if (save_requested_) Save();
}

// ---------------------------------------------------------------------------------------------
// Rows

void Sf3SettingsView::RowLabel(const char* label, const std::string& name) {
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(label);
  if (!name.empty() && NeedsRestart(name)) {
    ImGui::SameLine();
    PushFont(Font::kBold, 0.7f);
    ImGui::AlignTextToFramePadding();
    ImGui::TextColored(kGoldDim, "NEXT START");
    PopFont();
  }
  ImGui::SameLine(ControlX());
}

void Sf3SettingsView::RowEnd(const char* help, const std::string& shown_default) {
  std::string text = help ? help : "";
  if (!shown_default.empty()) text += (text.empty() ? "" : " ") + shown_default + " by default.";
  if (!text.empty()) Explain(text.c_str());
  ImGui::Dummy({0, Px(8)});
}

std::string Sf3SettingsView::ShownDefault(const std::string& name) const {
  // The port sets these at the title layer (main.cpp OnConfigure): that is their default here.
  if (name == "hid.mnk_mode") return "true";
  if (name == "gpu.driver" && Sf3ThisBuild() == Sf3Build::kRetail) return "null";
  return Default(name);
}

void Sf3SettingsView::ToggleRow(const char* label, const std::string& name, const char* help) {
  ImGui::PushID(name.c_str());
  RowLabel(label, name);
  bool value = Value(name) == "true";
  ImGui::SetCursorPosY(ImGui::GetCursorPosY() + (ImGui::GetFrameHeight() - Px(26)) * 0.5f);
  if (Toggle("##v", &value)) Set(name, value ? "true" : "false");
  RowEnd(help, ShownDefault(name) == "true" ? "On" : "Off");
  ImGui::PopID();
}

void Sf3SettingsView::ComboRow(const char* label, const std::string& name,
                               const std::vector<std::pair<std::string, std::string>>& items,
                               const char* help) {
  ImGui::PushID(name.c_str());
  RowLabel(label, name);
  const std::string current = Value(name);
  std::string preview = current;
  for (const auto& [text, shown] : items) {
    if (text == current) preview = shown;
  }
  ImGui::SetNextItemWidth(Px(340));
  if (ImGui::BeginCombo("##v", preview.c_str())) {
    for (const auto& [text, shown] : items) {
      if (ImGui::Selectable(shown.c_str(), text == current)) Set(name, text);
    }
    ImGui::EndCombo();
  }
  std::string def;
  for (const auto& [text, shown] : items) {
    if (text == ShownDefault(name)) def = shown;
  }
  RowEnd(help, def);
  ImGui::PopID();
}

void Sf3SettingsView::SliderRow(const char* label, const std::string& name, float min, float max,
                                const char* format, const char* help, float display_scale) {
  ImGui::PushID(name.c_str());
  RowLabel(label, name);
  float value = static_cast<float>(std::atof(Value(name).c_str())) * display_scale;
  // The value shows beside the bar, not in it, where the handle would cover it. The bar and the
  // value together are as wide as the other controls.
  const float value_width = Px(72);
  const float gap = Px(12);
  ImGui::SetNextItemWidth(Px(340) - value_width - gap);
  if (ImGui::SliderFloat("##v", &value, min * display_scale, max * display_scale, "",
                         ImGuiSliderFlags_NoInput)) {
    const double stored = std::round(value / display_scale * 1000.0) / 1000.0;
    char text[32];
    std::snprintf(text, sizeof(text), "%g", stored);
    Set(name, text, false);  // written when the slider is let go
  }
  if (ImGui::IsItemDeactivatedAfterEdit()) save_requested_ = true;
  char shown[32];
  std::snprintf(shown, sizeof(shown), format, value);
  ImGui::SameLine(0, gap);
  const float text_w = ImGui::CalcTextSize(shown).x;
  ImGui::SetCursorPosX(ImGui::GetCursorPosX() + std::max(0.0f, value_width - text_w));
  ImGui::AlignTextToFramePadding();
  ImGui::TextUnformatted(shown);
  char def[32];
  std::snprintf(def, sizeof(def), format,
                static_cast<float>(std::atof(ShownDefault(name).c_str())) * display_scale);
  RowEnd(help, def);
  ImGui::PopID();
}

void Sf3SettingsView::FolderRow(const char* label, const std::string& name, const char* help,
                                bool allow_image) {
  ImGui::PushID(name.c_str());
  RowLabel(label, name);
  std::string value = Value(name);
  char buffer[1024];
  std::snprintf(buffer, sizeof(buffer), "%s", value.c_str());
  const float buttons = allow_image ? Px(290) : Px(130);
  ImGui::SetNextItemWidth(std::max(Px(120), ImGui::GetContentRegionAvail().x - buttons));
  if (ImGui::InputText("##v", buffer, sizeof(buffer), ImGuiInputTextFlags_EnterReturnsTrue) ||
      ImGui::IsItemDeactivatedAfterEdit()) {
    Set(name, buffer);
  }
  ImGui::SameLine();
  const float bh = ImGui::GetFrameHeight();
  if (Button(allow_image ? "Folder..." : "Browse...", {Px(124), bh})) browse_for_ = name;
  if (allow_image) {
    ImGui::SameLine();
    if (Button("Disc image...", {Px(150), bh})) {
      browse_for_ = name;
      browse_image_ = true;
    }
  }
  RowEnd(help);
  ImGui::PopID();
}

void Sf3SettingsView::LanguageRow() {
  ComboRow("Console language", "kernel.user_language",
           {{"1", "English"}, {"2", "Japanese"}, {"3", "German"}, {"4", "French"},
            {"5", "Spanish"}, {"6", "Italian"}, {"7", "Korean"}, {"8", "Chinese (Traditional)"},
            {"9", "Portuguese"}, {"10", "Chinese (Simplified)"}, {"11", "Polish"},
            {"12", "Russian"}},
           "The language the console reports. The disc is the English release, so another "
           "language may change nothing.");
}

void Sf3SettingsView::DisplayModeRow() {
  ImGui::PushID("display_mode");
  const bool fs_on = Value("ui.fullscreen") == "true";
  const bool exclusive = Value("ui.fullscreen_exclusive") == "true";
  const int mode = !fs_on ? 0 : (exclusive ? 2 : 1);
  RowLabel("Display mode", "ui.fullscreen");
  static const char* kModes[] = {"Windowed", "Borderless fullscreen", "Exclusive fullscreen"};
  ImGui::SetNextItemWidth(Px(340));
  if (ImGui::BeginCombo("##v", kModes[mode])) {
    for (int i = 0; i < 3; ++i) {
      if (ImGui::Selectable(kModes[i], i == mode)) {
        Set("ui.fullscreen", i == 0 ? "false" : "true");
        Set("ui.fullscreen_exclusive", i == 2 ? "true" : "false");
      }
    }
    ImGui::EndCombo();
  }
  const char* def = Default("ui.fullscreen") != "true"                 ? kModes[0]
                    : Default("ui.fullscreen_exclusive") == "true" ? kModes[2]
                                                                   : kModes[1];
  RowEnd("A window, or the whole screen.", def);
  ImGui::PopID();
}

void Sf3SettingsView::ResolutionRow() {
  ImGui::PushID("res_scale");
  const std::string x = Value("gpu.resolution_scale_x");
  RowLabel("Internal resolution", "gpu.resolution_scale_x");
  static const std::pair<const char*, const char*> kScales[] = {
      {"1", "1x (1280x720, original)"}, {"2", "2x (2560x1440)"}, {"3", "3x (3840x2160)"},
      {"4", "4x (5120x2880)"}};
  const char* preview = x.c_str();
  for (const auto& [v, label] : kScales) {
    if (x == v) preview = label;
  }
  ImGui::SetNextItemWidth(Px(340));
  if (ImGui::BeginCombo("##v", preview)) {
    for (const auto& [v, label] : kScales) {
      if (ImGui::Selectable(label, x == v)) {
        Set("gpu.resolution_scale_x", v);
        Set("gpu.resolution_scale_y", v);
      }
    }
    ImGui::EndCombo();
  }
  RowEnd("Draws the game at a multiple of 720p: higher is sharper and slower.", "1x");
  ImGui::PopID();
}

void Sf3SettingsView::WindowSizeRow() {
  ImGui::PushID("window_size");
  const std::string w = Value("ui.window_width");
  const std::string h = Value("ui.window_height");
  RowLabel("Window size", "ui.window_width");
  static const std::pair<const char*, const char*> kSizes[] = {
      {"0x0", "Automatic"}, {"1280x720", "1280 x 720"}, {"1600x900", "1600 x 900"},
      {"1920x1080", "1920 x 1080"}, {"2560x1440", "2560 x 1440"}};
  const std::string current = w + "x" + h;
  const char* preview = current.c_str();
  for (const auto& [v, label] : kSizes) {
    if (current == v) preview = label;
  }
  ImGui::SetNextItemWidth(Px(340));
  if (ImGui::BeginCombo("##v", preview)) {
    for (const auto& [v, label] : kSizes) {
      if (ImGui::Selectable(label, current == v)) {
        const std::string s = v;
        const auto x = s.find('x');
        Set("ui.window_width", s.substr(0, x));
        Set("ui.window_height", s.substr(x + 1));
      }
    }
    ImGui::EndCombo();
  }
  RowEnd("The window's size when it is not fullscreen.",
         Default("ui.window_width") == "0" ? "Automatic" : "");
  ImGui::PopID();
}

bool Sf3SettingsView::NativeRenderer() const {
  return Sf3ThisBuild() == Sf3Build::kRetail && Value("gpu.driver") == "null";
}

// ---------------------------------------------------------------------------------------------
// Tabs

void Sf3SettingsView::DrawDisplay() {
  const bool native = NativeRenderer();
  if (Sf3ThisBuild() == Sf3Build::kRetail) {
    Section("RENDERER");
    ComboRow("Renderer", "gpu.driver", {{"null", "Native (faster)"}, {"any", "Emulated (ReXGlue)"}},
             "Native draws the game with the port's own Vulkan renderer. Emulated runs ReXGlue's "
             "emulation of the Xbox 360's GPU: slower, but with every option below.");
  }
  Section("SCREEN");
  DisplayModeRow();
  WindowSizeRow();
  ToggleRow("VSync", "gpu.vsync",
            "Waits for the display's refresh, so the picture never tears.");
  ComboRow("Frame rate limit", "gpu.frame_limit",
           {{"0", "Off"}, {"30", "30 fps"}, {"60", "60 fps"}, {"120", "120 fps"}, {"240", "240 fps"}},
           "The most frames a second. With VSync on the game keeps to the display's rate, so 120 "
           "and 240 need VSync off. The game's animations keep their speed at any rate.");
  ToggleRow("Keep the aspect ratio", "gpu.xenos.present_letterbox",
            "Black bars instead of a stretched picture when the window is not 16:9.");

  Section("QUALITY");
  ResolutionRow();
  ComboRow("Anti-aliasing", "gpu.xenos.swap_post_effect",
           {{"none", "Off"}, {"fxaa", "FXAA"}, {"fxaa_extreme", "FXAA (extreme)"}},
           "Smooths jagged edges on the finished picture. Cheap; softens it a little.");
  if (native) {
    ToggleRow("MSAA (4x)", "sf3.battle_msaa",
              "Smooths the edges of 3D objects with 4 samples a pixel: sharper than FXAA, costs "
              "more. Can be combined with FXAA.");
  }
  ComboRow("Texture filtering", "gpu.anisotropic_override",
           {{"-1", "As the game sets it"}, {"0", "Off"}, {"2", "Anisotropic 2x"},
            {"3", "Anisotropic 4x"}, {"4", "Anisotropic 8x"}, {"5", "Anisotropic 16x"}},
           "Keeps textures sharp on surfaces seen at an angle, like the ground.");

  Section("PERFORMANCE");
  ToggleRow("Show the frame rate", "sf3.show_fps",
            "The game's frames a second in the top right corner.");
  if (!native) {
    ToggleRow("Compile shaders in the background", "gpu.xenos.async_shader_compilation",
              "No stutter the first time an effect appears; an object can be missing for a moment "
              "instead.");
    ToggleRow("Keep compiled shaders on disk", "gpu.xenos.store_shaders",
              "Effects seen once start at once the next time.");
    ToggleRow("Battle anti-aliasing (4x MSAA)", "sf3.battle_msaa",
              "The game draws battles four times to smooth edges. Off is about 20% faster.");
  }
  Explain("In game, F3 shows the frame times.");

  Section("SYSTEM");
#ifndef _WIN32
  ComboRow("Window system", "ui.sdl.video_driver",
           {{"", "Automatic"}, {"wayland", "Wayland"}, {"x11", "X11 (XWayland)"}},
           nullptr);
#endif
  {
    // The cards by name when the native renderer has listed them (Vulkan's order, which both
    // renderers index), else by number.
    std::vector<std::pair<std::string, std::string>> cards = {{"-1", "Automatic"}};
    const std::vector<std::string> names = sf3::native::GpuNames();
    for (size_t i = 0; i < std::max<size_t>(names.size(), names.empty() ? 3 : 0); ++i)
      cards.emplace_back(std::to_string(i), i < names.size() ? names[i] : "Card " + std::to_string(i));
    ComboRow("Graphics card", "gpu.vulkan.device", cards,
             "On a laptop with two GPUs, choose the dedicated one if the picture stays black.");
  }
}

void Sf3SettingsView::DrawAudio() {
  Section("VOLUME");
  SliderRow("Master volume", "apu.gain", 0.0f, 2.0f, "%.0f%%",
            "Everything the game plays.", 100.0f);
  SliderRow("Music volume", "sf3.music_volume", 0.0f, 2.0f, "%.0f%%",
            "Battle and map music, on top of the master volume.", 100.0f);
  ToggleRow("Mute", "apu.mute", "No sound at all.");
  ToggleRow("Mute in the background", "apu.mute_unfocused",
            "Silent while another window has the focus.");
  Section("OUTPUT");
  ToggleRow("Stereo only", "apu.force_stereo",
            "Mixes surround down to two channels even on a surround device.");
}

void Sf3SettingsView::DrawQol() {
  Section("MOVING IN BATTLE");
  ToggleRow("Walk through allies", "sf3.walk_through_allies",
            "Your units can pass over a tile an ally stands on, though not stop there.");
  ToggleRow("Walk to the cursor", "sf3.cursor_walk",
            "In the free cursor (B), A on a tile in range walks the unit there by the shortest "
            "path.");
  ToggleRow("Click a tile to move", "sf3.click_to_move",
            "A left click on a tile in range walks the unit there. The tile under the pointer is "
            "lit, white where a click walks and red where it cannot, with the path in amber.");

  Section("SPEED");
  ToggleRow("Always walk fast", "sf3.fast_walk",
            "Your units walk at the game's fast speed, as if RT were held.");
  ToggleRow("Fast-forward enemy turns", "sf3.fast_ai_turns",
            "The enemy's turns play at the game's fast-forward speed. Holding RT still works as "
            "before.");

  Section("INFORMATION");
  ToggleRow("Damage forecast", "sf3.damage_forecast",
            "When you choose an attack's target, a panel shows the damage of a light, medium and "
            "hard attack, a hard attack's critical hit, and KO when it would finish the target.");
  ToggleRow("Enemy threat range", "sf3.threat_range",
            "On your turn, hold the key below (or Back on a controller) to light every tile an "
            "enemy could attack on its next turn.");
  ComboRow("Threat range key", "sf3.threat_key",
           {{"T", "T"}, {"R", "R"}, {"Y", "Y"}, {"H", "H"}, {"N", "N"}, {"M", "M"}}, nullptr);

  Section("ITEMS");
  ToggleRow("Collect items from broken boxes", "sf3.auto_collect_items",
            "A box you break gives its item at once, as a chest does, instead of leaving an orb "
            "to walk onto.");
}

// ---------------------------------------------------------------------------------------------
// Controls

bool Sf3SettingsView::Capturing() const { return capture_ != Capture::kNone; }

void Sf3SettingsView::CancelCapture() {
  capture_ = Capture::kNone;
}

void Sf3SettingsView::AssignPad(int game, int button) {
  sf3::pad::Map map;
  for (int i = 0; i < sf3::pad::kCount; ++i) {
    map[i] = sf3::pad::Parse(Value(sf3::pad::SettingName(static_cast<Input>(i))))
                 .value_or(static_cast<Input>(i));
  }
  const Input old = map[game];
  for (int other = 0; other < sf3::pad::kCount; ++other) {
    if (other != game && map[other] == button) {
      map[other] = old;  // the button's old job takes this one's old button
      Set(sf3::pad::SettingName(static_cast<Input>(other)), sf3::pad::Name(old));
    }
  }
  Set(sf3::pad::SettingName(static_cast<Input>(game)), sf3::pad::Name(static_cast<Input>(button)));
  REXLOG_INFO("[sf3 controls] {} on the controller's {}", sf3::pad::Name(static_cast<Input>(game)),
              sf3::pad::Name(static_cast<Input>(button)));
}

void Sf3SettingsView::AssignKey(int action, int slot, const std::string& key) {
  auto mine = SplitList(Value(kActions[action].keybind));
  mine.resize(2);
  const std::string old = mine[slot];
  if (IEquals(old, key)) return;
  // Another input that had the key takes this one's old key in exchange.
  for (int other = 0; other < kActionCount; ++other) {
    if (other == action) {
      if (IEquals(mine[1 - slot], key)) mine[1 - slot] = old;
      continue;
    }
    auto theirs = SplitList(Value(kActions[other].keybind));
    theirs.resize(2);
    bool changed = false;
    for (auto& k : theirs) {
      if (IEquals(k, key)) {
        k = old;
        changed = true;
      }
    }
    if (changed) Set(kActions[other].keybind, JoinList(theirs));
  }
  mine[slot] = key;
  Set(kActions[action].keybind, JoinList(mine));
  REXLOG_INFO("[sf3 controls] {} on the key {}", kActions[action].name, key);
}

void Sf3SettingsView::ClearKey(int action, int slot) {
  auto mine = SplitList(Value(kActions[action].keybind));
  mine.resize(2);
  mine[slot].clear();
  Set(kActions[action].keybind, JoinList(mine));
}

void Sf3SettingsView::ApplyPadPreset(int preset) {
  for (int i = 0; i < sf3::pad::kCount; ++i) {
    Input to = static_cast<Input>(i);
    if (preset == 1 && i == sf3::pad::kA) to = sf3::pad::kB;
    if (preset == 1 && i == sf3::pad::kB) to = sf3::pad::kA;
    const std::string name = sf3::pad::SettingName(static_cast<Input>(i));
    if (to == static_cast<Input>(i)) {
      ResetToDefault(name);
    } else {
      Set(name, sf3::pad::Name(to));
    }
  }
}

void Sf3SettingsView::ApplyKeyPreset(int preset) {
  for (const Action& a : kActions) {
    const char* keys = nullptr;
    if (preset == 1) {
      for (const KeyPreset& k : kArrowKeys) {
        if (std::string(k.keybind) == a.keybind) keys = k.keys;
      }
    }
    if (keys) {
      Set(a.keybind, keys);
    } else {
      ResetToDefault(a.keybind);
    }
  }
}

void Sf3SettingsView::UpdateCapture() {
  if (capture_ == Capture::kPad) {
    const sf3::pad::Physical pads = sf3::pad::ReadPhysical();
    const uint32_t held = pads.held & ((1u << sf3::pad::kCount) - 1);
    if (!capture_released_) {
      if (held == 0) capture_released_ = true;
    } else if (held) {
      int button = 0;
      while (!(held & (1u << button))) ++button;
      AssignPad(kActions[capture_action_].pad, button);
      CancelCapture();
      return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) ||
        std::chrono::steady_clock::now() - capture_since_ > std::chrono::seconds(6)) {
      CancelCapture();
    }
  } else if (capture_ == Capture::kKey) {
    // Keys held when the capture began (Enter or Space on the cell) count once released.
    if (!capture_released_) {
      if (!AnyCaptureKeyDown()) capture_released_ = true;
      return;
    }
    if (ImGui::IsKeyPressed(ImGuiKey_Escape, false) || ImGui::IsMouseClicked(ImGuiMouseButton_Left) ||
        std::chrono::steady_clock::now() - capture_since_ > std::chrono::seconds(10)) {
      CancelCapture();
      return;
    }
    std::optional<rex::VirtualKey> vk;
    for (const auto& k : kImGuiKeys) {
      if (k.vk != rex::VirtualKey::kEscape && ImGui::IsKeyPressed(k.imgui, false)) {
        vk = k.vk;
        break;
      }
    }
    for (const auto& [button, key] : kMouseKeys) {
      if (!vk && ImGui::IsMouseClicked(button)) vk = key;
    }
    if (vk) {
      rex::InputSource source;
      source.type = rex::InputSourceType::kKey;
      source.code = static_cast<uint16_t>(*vk);
      const std::string text = input_.InputSourceToString(source);
      if (!text.empty()) AssignKey(capture_action_, capture_slot_, text);
      CancelCapture();
    }
  }
}

void Sf3SettingsView::DrawCaptureModal() {
  if (capture_open_popup_) {
    ImGui::OpenPopup("##sf3_capture");
    capture_open_popup_ = false;
  }
  const ImVec2 display = ImGui::GetIO().DisplaySize;
  ImGui::SetNextWindowPos({display.x * 0.5f, display.y * 0.5f}, ImGuiCond_Always, {0.5f, 0.5f});
  ImGui::SetNextWindowSize({Px(460), 0});
  ImGui::PushStyleColor(ImGuiCol_PopupBg, {0.059f, 0.067f, 0.114f, 0.99f});
  ImGui::PushStyleColor(ImGuiCol_Border, kGold);
  ImGui::PushStyleVar(ImGuiStyleVar_WindowPadding, ImVec2{Px(28), Px(22)});
  ImGui::PushStyleVar(ImGuiStyleVar_WindowBorderSize, Px(1.5f));
  if (ImGui::BeginPopupModal("##sf3_capture", nullptr,
                             ImGuiWindowFlags_NoTitleBar | ImGuiWindowFlags_NoMove |
                                 ImGuiWindowFlags_NoResize | ImGuiWindowFlags_NoSavedSettings |
                                 ImGuiWindowFlags_NoNav)) {
    if (capture_ == Capture::kNone) {
      ImGui::CloseCurrentPopup();
    } else {
      const Action& a = kActions[capture_action_];
      ImDrawList* list = ImGui::GetWindowDrawList();
      const ImVec2 p = ImGui::GetCursorScreenPos();
      const float w = SpacedText(list, GetFont(Font::kBold), Px(14), p, Col(kGold),
                                 capture_ == Capture::kPad ? "SET A BUTTON" : "SET A KEY", Px(2.6f));
      ImGui::Dummy({w, Px(22)});
      PushFont(Font::kTitle, 1.35f);
      ImGui::TextColored(kGoldBright, "%s", a.name);
      PopFont();
      ImGui::PushTextWrapPos(0);
      if (capture_ == Capture::kPad) {
        ImGui::TextUnformatted("Press the controller button for it.");
        Explain("The button that had another job takes this one's old button. Escape cancels; "
                "so does waiting six seconds.");
      } else {
        ImGui::Text("Press the key for it (%s key).", capture_slot_ == 0 ? "first" : "second");
        Explain("A key that had another job takes this one's old key. Escape or a left click cancels; "
                "so does waiting ten seconds.");
      }
      ImGui::PopTextWrapPos();
    }
    ImGui::EndPopup();
  }
  ImGui::PopStyleVar(2);
  ImGui::PopStyleColor(2);
}

void Sf3SettingsView::DrawFaceButtons() {
  // The four face buttons as on the controller, each with the job it has now.
  sf3::pad::Map map;
  for (int i = 0; i < sf3::pad::kCount; ++i) {
    map[i] = sf3::pad::Parse(Value(sf3::pad::SettingName(static_cast<Input>(i))))
                 .value_or(static_cast<Input>(i));
  }
  auto job = [&](Input button) -> std::string {
    for (int g = 0; g < sf3::pad::kCount; ++g) {
      if (map[g] != button) continue;
      for (const Action& a : kActions) {
        if (a.pad == g) return a.name;
      }
    }
    return "nothing";
  };
  const float r = Px(24);
  const float gap = Px(58);
  const float h = 2 * gap + 2 * r + Px(8);
  const ImVec2 p = ImGui::GetCursorScreenPos();
  const float width = ImGui::GetContentRegionAvail().x;
  const ImVec2 c{p.x + width * 0.5f, p.y + h * 0.5f};
  ImDrawList* list = ImGui::GetWindowDrawList();
  ImFont* font = GetFont(Font::kText);
  const float fs = TextSize();
  struct Place {
    Input button;
    ImVec2 at;
    int side;  // -1 text on the left, 1 on the right
  };
  const Place places[] = {{sf3::pad::kY, {c.x, c.y - gap}, 1},
                          {sf3::pad::kX, {c.x - gap * 1.25f, c.y}, -1},
                          {sf3::pad::kB, {c.x + gap * 1.25f, c.y}, 1},
                          {sf3::pad::kA, {c.x, c.y + gap}, 1}};
  for (const Place& pl : places) {
    DrawGlyph(list, pl.at, r, pl.button);
    const std::string text = job(pl.button);
    const float tw = font->CalcTextSizeA(fs, FLT_MAX, 0, text.c_str()).x;
    const float x = pl.side > 0 ? pl.at.x + r + Px(12) : pl.at.x - r - Px(12) - tw;
    list->AddText(font, fs, {x, pl.at.y - fs * 0.68f}, Col(kIvory), text.c_str());
  }
  ImGui::Dummy({width, h});
}

void Sf3SettingsView::DrawBindings() {
  const float width = ImGui::GetContentRegionAvail().x;
  const float pad_w = Px(200), key_w = Px(170);
  if (!ImGui::BeginTable("bindings", 4,
                         ImGuiTableFlags_RowBg | ImGuiTableFlags_BordersInnerH |
                             ImGuiTableFlags_PadOuterX,
                         {width, 0}))
    return;
  ImGui::TableSetupColumn("ACTION", ImGuiTableColumnFlags_WidthStretch);
  ImGui::TableSetupColumn("CONTROLLER", ImGuiTableColumnFlags_WidthFixed, pad_w);
  ImGui::TableSetupColumn("KEY", ImGuiTableColumnFlags_WidthFixed, key_w);
  ImGui::TableSetupColumn("SECOND KEY", ImGuiTableColumnFlags_WidthFixed, key_w);
  ImGui::TableNextRow(ImGuiTableRowFlags_Headers);
  for (int c = 0; c < 4; ++c) {
    ImGui::TableSetColumnIndex(c);
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = SpacedText(ImGui::GetWindowDrawList(), GetFont(Font::kBold), Px(12.5f),
                               {p.x, p.y + Px(4)}, Col(kGoldDim), ImGui::TableGetColumnName(c),
                               Px(2.2f));
    ImGui::Dummy({w, Px(24)});
  }
  for (int i = 0; i < kActionCount; ++i) {
    const Action& a = kActions[i];
    ImGui::PushID(i);
    ImGui::TableNextRow(0, ImGui::GetFrameHeight() + Px(6));
    ImGui::TableSetColumnIndex(0);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(a.name);
    if (a.does) {
      ImGui::SameLine();
      PushFont(Font::kText, 0.82f);
      ImGui::AlignTextToFramePadding();
      ImGui::TextColored(kMuted, "%s", a.does);
      PopFont();
    }

    // The controller's button.
    ImGui::TableSetColumnIndex(1);
    {
      bool hot = false;
      const ImVec2 p = ImGui::GetCursorScreenPos();
      const float h = ImGui::GetFrameHeight();
      const bool enabled = a.pad >= 0;
      if (Cell("##pad", pad_w - Px(8), enabled, &hot) && enabled) {
        capture_ = Capture::kPad;
        capture_action_ = i;
        capture_released_ = false;
        capture_since_ = std::chrono::steady_clock::now();
        capture_open_popup_ = true;
      }
      ImDrawList* list = ImGui::GetWindowDrawList();
      ImFont* font = GetFont(Font::kText);
      const float fs = TextSize() * 0.86f;
      if (enabled) {
        const Input b = sf3::pad::Parse(Value(sf3::pad::SettingName(static_cast<Input>(a.pad))))
                            .value_or(static_cast<Input>(a.pad));
        const float r = h * 0.36f;
        const bool wide = b == sf3::pad::kLB || b == sf3::pad::kRB || b == sf3::pad::kLT ||
                          b == sf3::pad::kRT || b == sf3::pad::kStart || b == sf3::pad::kBack;
        const float gw = wide ? r * 3.0f : r * 2.0f;
        DrawGlyph(list, {p.x + Px(8) + gw * 0.5f, p.y + h * 0.5f}, r, b);
        list->AddText(font, fs, {p.x + Px(16) + gw, p.y + (h - fs * 1.35f) * 0.5f},
                      Col(b == a.pad ? kIvory : kGoldBright), sf3::pad::Label(b));
      } else {
        list->AddText(font, fs, {p.x + Px(8), p.y + (h - fs * 1.35f) * 0.5f}, Col(kMuted),
                      a.stick);
      }
    }

    // The two keys.
    auto keys = SplitList(Value(a.keybind));
    keys.resize(2);
    for (int slot = 0; slot < 2; ++slot) {
      ImGui::TableSetColumnIndex(2 + slot);
      ImGui::PushID(slot);
      bool hot = false;
      const ImVec2 p = ImGui::GetCursorScreenPos();
      const float h = ImGui::GetFrameHeight();
      if (Cell("##key", key_w - Px(8), true, &hot)) {
        capture_ = Capture::kKey;
        capture_action_ = i;
        capture_slot_ = slot;
        capture_since_ = std::chrono::steady_clock::now();
        capture_open_popup_ = true;
        capture_released_ = false;
      }
      // Right-click, Delete or X on the controller clears the key.
      if (!keys[slot].empty() &&
          ((ImGui::IsItemHovered() && ImGui::IsMouseClicked(ImGuiMouseButton_Right)) ||
           (ImGui::IsItemFocused() && (ImGui::IsKeyPressed(ImGuiKey_Delete, false) ||
                                       ImGui::IsKeyPressed(ImGuiKey_GamepadFaceLeft, false))))) {
        ClearKey(i, slot);
      }
      ImDrawList* list = ImGui::GetWindowDrawList();
      if (keys[slot].empty()) {
        list->AddText(GetFont(Font::kText), TextSize() * 0.86f,
                      {p.x + Px(10), p.y + (h - TextSize() * 0.86f * 1.35f) * 0.5f},
                      Col(kMuted, 0.6f), "\xe2\x80\x94");
      } else {
        DrawKey(list, {p.x + Px(6), p.y + Px(4)}, h - Px(8), keys[slot],
                keys[slot] != SplitList(Default(a.keybind)).at(0) && false);
      }
      ImGui::PopID();
    }
    ImGui::PopID();
  }
  ImGui::EndTable();
}

void Sf3SettingsView::DrawControls() {
  UpdateCapture();
  ImGui::Dummy({0, Px(6)});
  Segmented("layout", "Controller", "Keyboard and mouse", &layout_,
            std::min(Px(560), ImGui::GetContentRegionAvail().x));
  if (layout_ == 0) {
    Section("FACE BUTTONS");
    DrawFaceButtons();
    const float half = (ImGui::GetContentRegionAvail().x - Px(10)) * 0.5f;
    if (Button("Default (as on the Xbox 360)", {half, Px(40)})) ApplyPadPreset(0);
    ImGui::SameLine(0, Px(10));
    if (Button("Confirm on the right (A and B swapped)", {half, Px(40)})) ApplyPadPreset(1);
    Explain("Choose a controller button in the list below, then press the button that should do "
            "that job; the button that had that job takes the old one. The game's menus follow it, "
            "as play does. These settings always choose with A and go back with B.");
  } else {
    Section("PRESETS");
    const float half = (ImGui::GetContentRegionAvail().x - Px(10)) * 0.5f;
    if (Button("Default keys (WASD moves)", {half, Px(40)})) ApplyKeyPreset(0);
    ImGui::SameLine(0, Px(10));
    if (Button("Arrow keys (Z confirms, X cancels)", {half, Px(40)})) ApplyKeyPreset(1);
    Explain("Choose a key in the list below, then press the new key; a key that had another job "
            "takes the old one. Right-click, Delete or X on a controller clears a key. These "
            "settings always choose with Enter or Space and go back with Escape.");
  }

  Section("ACTIONS");
  DrawBindings();
  ImGui::Dummy({0, Px(4)});
  if (layout_ == 0) {
    if (Button("Reset the controller to its defaults")) ApplyPadPreset(0);
  } else {
    if (Button("Reset the keys to their defaults")) ApplyKeyPreset(0);
  }

  if (layout_ == 0) {
    Section("CONTROLLER");
    ToggleRow("Vibration", "hid.vibration", "The controller rumbles when the game asks.");
    SliderRow("Left stick dead zone", "hid.left_stick_deadzone", 0.0f, 0.5f, "%.2f",
              "How far the stick moves before the game sees it; raise it if the cursor drifts.");
    SliderRow("Right stick dead zone", "hid.right_stick_deadzone", 0.0f, 0.5f, "%.2f");
    ToggleRow("Controller works in the background", "hid.background_input",
              "The game takes the controller even while another window has the focus.");
  } else {
    Section("KEYBOARD AND MOUSE");
    ToggleRow("Keyboard acts as a controller", "hid.mnk_mode",
              "The keys above play the game.");
    ToggleRow("Mouse moves the right stick", "hid.mnk_mouse", nullptr);
    SliderRow("Mouse sensitivity", "hid.mnk_sensitivity", 0.1f, 5.0f, "%.2f", nullptr);
  }
  if (Capturing()) DrawCaptureModal();
}

void Sf3SettingsView::DrawAchievements() {
  using sf3::achievements::Entry;
  const std::vector<Entry> list = sf3::achievements::List();
  size_t unlocked = 0;
  unsigned score = 0, score_max = 0;
  for (const Entry& e : list) {
    score_max += e.gamerscore;
    if (e.unlocked) {
      ++unlocked;
      score += e.gamerscore;
    }
  }
  size_t total = list.size();
  if (list.empty()) {  // the launcher: the game is not loaded, only the saved unlocks are known
    total = 40;
    score_max = 1000;
    unlocked = sf3::achievements::CountSaved(REX_PATHS().user_root.Get().string());
    score = static_cast<unsigned>(unlocked * 25);
  }

  Section("PROGRESS");
  {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    PushFont(Font::kTitle, 1.6f);
    ImGui::TextColored(kGoldBright, "%zu / %zu", unlocked, total);
    PopFont();
    ImGui::SameLine();
    ImGui::SetCursorPosY(ImGui::GetCursorPosY() + Px(10));
    ImGui::TextColored(kMuted, "unlocked   \xc2\xb7   %u / %u gamerscore", score, score_max);
    const float y = ImGui::GetCursorScreenPos().y + Px(2);
    const float frac = total ? static_cast<float>(unlocked) / total : 0.0f;
    dl->AddRectFilled({p.x, y}, {p.x + w, y + Px(10)}, Col(kNightHi), Px(5));
    if (frac > 0)
      dl->AddRectFilledMultiColor({p.x, y}, {p.x + w * frac, y + Px(10)}, Col(kGoldDim), Col(kGold),
                                  Col(kGold), Col(kGoldDim));
    dl->AddRect({p.x, y}, {p.x + w, y + Px(10)}, Col(kGoldDim), Px(5), 0, Px(1));
    ImGui::Dummy({w, Px(20)});
  }
  Explain("The game awards them at the end of a mission: battle records, and the characters who "
          "joined your army. They are kept on this PC only, in achievements/415407D3.toml in the "
          "saves folder.");

  if (list.empty()) {
    Section("THE LIST");
    Explain("The names show here once the game runs: open the menu in game (Escape, or Guide on a "
            "controller) and choose Achievements, or press F7. docs/ACHIEVEMENTS.md says how to "
            "unlock each one.");
    return;
  }
  if (on_open_achievement_list) {
    if (Button("Open the list with icons (F7)")) on_open_achievement_list();
  }
  Section("THE LIST");
  ImFont* bold = GetFont(Font::kBold);
  for (const Entry& e : list) {
    ImDrawList* dl = ImGui::GetWindowDrawList();
    const ImVec2 p = ImGui::GetCursorScreenPos();
    const float w = ImGui::GetContentRegionAvail().x;
    const float h = Px(54);
    dl->AddRectFilled(p, {p.x + w, p.y + h}, Col(e.unlocked ? kNightHi : kNight, 0.9f), Px(3));
    if (e.unlocked) dl->AddRectFilled(p, {p.x + Px(3), p.y + h}, Col(kGold));
    // A medallion: lit when unlocked.
    const ImVec2 c{p.x + Px(30), p.y + h * 0.5f};
    dl->AddCircleFilled(c, Px(16), Col(e.unlocked ? kGoldDim : kNightTop));
    dl->AddCircle(c, Px(16), Col(e.unlocked ? kGoldBright : kMuted, e.unlocked ? 1.0f : 0.5f), 0,
                  Px(1.5f));
    if (e.unlocked) {
      dl->AddQuadFilled({c.x, c.y - Px(8)}, {c.x + Px(8), c.y}, {c.x, c.y + Px(8)},
                        {c.x - Px(8), c.y}, Col(kGoldBright));
    }
    const float fs = TextSize();
    dl->AddText(bold, fs, {p.x + Px(60), p.y + Px(6)}, Col(e.unlocked ? kGoldBright : kIvory, e.unlocked ? 1.0f : 0.75f),
                e.name.c_str());
    dl->AddText(GetFont(Font::kText), fs * 0.82f, {p.x + Px(60), p.y + Px(29)}, Col(kMuted),
                e.description.c_str());
    char score_text[16];
    std::snprintf(score_text, sizeof(score_text), "%uG", e.gamerscore);
    const float sw = bold->CalcTextSizeA(fs, FLT_MAX, 0, score_text).x;
    dl->AddText(bold, fs, {p.x + w - sw - Px(16), p.y + (h - fs * 1.3f) * 0.5f},
                Col(e.unlocked ? kGold : kMuted, e.unlocked ? 1.0f : 0.6f), score_text);
    ImGui::Dummy({w, h});
  }
}

void Sf3SettingsView::DrawAbout() {
  Section("SPECTRAL FORCE 3 RECOMP");
  PushFont(Font::kTitle, 1.3f);
  ImGui::TextColored(kGoldBright, "Version %s", SF3_VERSION);
  PopFont();
  ImGui::PushTextWrapPos(0);
  ImGui::TextUnformatted(
      "A native PC port of Spectral Force 3 [North America], AT-2003 (415407D3), made by static "
      "recompilation with ReXGlue 0.14.0. Nothing of the game comes with it: your PC builds the "
      "game from your own disc.");
  ImGui::PopTextWrapPos();
  ImGui::Dummy({0, Px(4)});
  Explain("Spectral Force 3 is a game by Idea Factory. This project is not affiliated with Idea "
          "Factory or Microsoft. Source code under the MIT License: "
          "github.com/freeze-man-1/sf3-recomp. Fonts: Noto Serif Display and Noto Sans (SIL Open "
          "Font License 1.1). Built with ReXGlue, Dear ImGui, SDL3 and FFmpeg; THIRD_PARTY.md "
          "lists their licences.");

  Section("FILES");
  auto config = settings_.Find("app.config_file");
  const std::string config_path = config ? (*config)->GetText() : "";
  auto log_root = settings_.Find("app.log_root");
  const std::string logs = log_root ? (*log_root)->GetText() : "";
  const std::string saves = REX_PATHS().user_root.Get().string();
  auto path_row = [&](const char* label, const std::string& path, bool folder) {
    ImGui::PushID(label);
    ImGui::AlignTextToFramePadding();
    ImGui::TextUnformatted(label);
    ImGui::SameLine(Px(160));
    ImGui::AlignTextToFramePadding();
    PushFont(Font::kText, 0.86f);
    ImGui::TextColored(kMuted, "%s", path.c_str());
    PopFont();
    ImGui::SameLine(std::max(ImGui::GetCursorPosX() + Px(10), ImGui::GetContentRegionMax().x - Px(110)));
    if (Button("Open", {Px(100), ImGui::GetFrameHeight()})) {
      SDL_OpenURL(("file://" + (folder ? path : fs::path(path).parent_path().string())).c_str());
    }
    ImGui::PopID();
  };
  path_row("Settings", config_path, false);
  path_row("Saves", saves, true);
  path_row("Logs", logs, true);

  Section("RESET");
  if (reset_armed_) {
    if (Button("Press again to reset every setting", {0, 0}, ButtonKind::kDanger)) {
      ResetAll();
      reset_armed_ = false;
    }
    ImGui::SameLine();
    if (Button("Keep them")) reset_armed_ = false;
  } else if (Button("Reset every setting to its default")) {
    reset_armed_ = true;
  }
  Explain("Every setting of these tabs, the controller's buttons and the keys. The game folder and "
          "your saves stay as they are.");
  if (on_open_all_settings) {
    Section("EVERY SETTING");
    if (Button("ReXGlue's settings list (F4)")) on_open_all_settings();
    Explain("Every setting ReXGlue has, by its own names, for what the tabs do not show.");
  }
}

// ---------------------------------------------------------------------------------------------

void Sf3SettingsView::ResetAll() {
  for (const char* name : kResettable) ResetToDefault(name);
  ApplyKeyPreset(0);
  ApplyPadPreset(0);
}

bool Sf3SettingsView::RunTestItem(const std::string& item) {
  if (item == "reset") {
    ResetAll();
    return true;
  }
  const auto eq = item.find('=');
  if (eq == std::string::npos) return false;
  const std::string left = item.substr(0, eq), right = item.substr(eq + 1);
  if (left.rfind("pad:", 0) == 0) {  // pad:<game's button>=<controller button>
    const auto game = sf3::pad::Parse(left.substr(4));
    const auto button = sf3::pad::Parse(right);
    if (game && button) AssignPad(*game, *button);
    return true;
  }
  if (left.rfind("key:", 0) == 0) {  // key:<action index>=<key>
    const int action = std::atoi(left.c_str() + 4);
    if (action >= 0 && action < kActionCount) AssignKey(action, 0, right);
    return true;
  }
  Set(left, right);
  return true;
}
