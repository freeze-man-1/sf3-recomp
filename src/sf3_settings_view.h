// sf3 - the settings both the launcher and the in-game menu show: the Display, Audio, Controls,
// QoL, Achievements and About tabs, and the rows the launcher's Game tab is made of.
//
// A change is written at once: a setting that can still change is set at the runtime layer and
// saved with SettingsRegistry::Save to sf3.toml; one frozen since startup (init only) is patched
// into the file directly. The writes run in Tick, outside a frame. A change that only applies at the
// next start is remembered (RestartPending), so the launcher's Play restarts first.
//
// Controls: a list of the game's inputs with their controller button and two keys each. Choosing a
// cell waits for the new button or key; a button or key another input had goes to that input in
// exchange (the two swap). Controller buttons are sf3.pad_* (sf3_pad.h), keys hid.keybind_*.
#pragma once

#include <chrono>
#include <functional>
#include <map>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <utility>
#include <vector>

namespace rex {
class ISettingsRegistry;
namespace hid {
class IInputSystem;
}  // namespace hid
namespace ui {
class IUISystem;
}
}  // namespace rex

class Sf3SettingsView {
 public:
  enum class Where { kLauncher, kInGame };

  Sf3SettingsView(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
                  rex::ISettingsRegistry& settings, Where where);
  ~Sf3SettingsView();

  // Tabs.
  void DrawDisplay();
  void DrawAudio();
  void DrawControls();
  void DrawQol();
  void DrawAchievements();
  void DrawAbout();

  /** Runs the work that must not happen inside a frame: saving, file dialogs. UI thread. */
  void Tick();
  /** True when Tick has work; the in-game menu then posts it to the UI thread. */
  bool HasWork() const;

  /** A remap waits for a button or a key: tab keys and Back stay off. */
  bool Capturing() const;
  void CancelCapture();

  // Values: a change not yet written, or the setting's current text.
  std::string Value(const std::string& name) const;
  std::string Default(const std::string& name) const;
  /** Changes a setting; it is written at the next Tick (with save false, at a later Set). */
  void Set(const std::string& name, const std::string& text, bool save = true);
  bool NeedsRestart(const std::string& name) const;
  /** Something changed that applies only at the next start. */
  bool RestartPending() const;
  /** Writes the changes now. False and Status() say why when it fails. */
  bool Save();

  const std::string& Status() const { return status_; }
  bool StatusError() const { return status_error_; }
  void SetStatus(std::string text, bool error) {
    status_ = std::move(text);
    status_error_ = error;
  }

  // Rows: a label, a control in the right column, and a short explanation under them.
  void ToggleRow(const char* label, const std::string& name, const char* help = nullptr);
  void ComboRow(const char* label, const std::string& name,
                const std::vector<std::pair<std::string, std::string>>& items,
                const char* help = nullptr);
  void SliderRow(const char* label, const std::string& name, float min, float max,
                 const char* format, const char* help = nullptr, float display_scale = 1.0f);
  void FolderRow(const char* label, const std::string& name, const char* help, bool allow_image);
  void LanguageRow();

  /** In game: opens ReXGlue's settings overlay and its achievements list (with icons). */
  std::function<void()> on_open_all_settings;
  std::function<void()> on_open_achievement_list;

  /** The launcher's test script: "name=value", "pad:<game>=<button>", "key:<game>=<key>", "reset". */
  bool RunTestItem(const std::string& item);

 private:
  void RowLabel(const char* label, const std::string& name);
  void RowEnd(const char* help, const std::string& shown_default = {});
  std::string ShownDefault(const std::string& name) const;
  // Back to the default, the entry removed from sf3.toml at the next save.
  void ResetToDefault(const std::string& name);
  void DisplayModeRow();
  void ResolutionRow();
  void WindowSizeRow();
  bool NativeRenderer() const;

  // Controls.
  void UpdateCapture();
  void DrawCaptureModal();
  void DrawFaceButtons();
  void DrawBindings();
  void AssignPad(int game, int button);
  void AssignKey(int action, int slot, const std::string& key);
  void ClearKey(int action, int slot);
  void ApplyPadPreset(int preset);
  void ApplyKeyPreset(int preset);
  void ResetAll();  // every setting of the tabs, the controller's buttons and the keys

  rex::ui::IUISystem& ui_;
  rex::hid::IInputSystem& input_;
  rex::ISettingsRegistry& settings_;
  Where where_;

  std::map<std::string, std::string> staged_;  // set, not yet written
  std::set<std::string> reset_;                // of staged_: to return to the default
  bool save_requested_ = false;
  bool restart_pending_ = false;
  std::string status_;
  bool status_error_ = false;

  // Deferred to Tick: a file dialog for a setting.
  std::optional<std::string> browse_for_;
  bool browse_image_ = false;

  int layout_ = 0;  // Controls: 0 controller, 1 keyboard and mouse
  bool reset_armed_ = false;

  // A remap in progress.
  enum class Capture { kNone, kPad, kKey };
  Capture capture_ = Capture::kNone;
  int capture_action_ = 0;
  int capture_slot_ = 0;
  bool capture_released_ = false;  // the pad's buttons were all up since the capture began
  bool capture_open_popup_ = false;
  std::chrono::steady_clock::time_point capture_since_;
};
