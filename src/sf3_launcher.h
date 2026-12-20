// sf3 - in-process launcher: an ImGui screen shown before the game loads.
#pragma once

#include <rex/ui/ui_system.h>

#include <map>
#include <memory>
#include <optional>
#include <string>
#include <vector>

namespace rex {
class ISettingsRegistry;
namespace hid {
class IInputSystem;
class IKeyCapture;
}  // namespace hid
}  // namespace rex

class Sf3Launcher final : public rex::ui::DialogBase {
 public:
  enum class Result { kNone, kPlay, kRestartAndPlay, kQuit };

  Sf3Launcher(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input,
              rex::ISettingsRegistry& settings);
  ~Sf3Launcher() override;

  bool Draw(ImGuiIO& io) override;
  bool WantsExclusiveInput() const override { return true; }

  /** Runs the work that must not happen inside a frame (file dialogs, saving). UI thread. */
  void Tick();

  Result GetResult() const { return result_; }

 private:
  enum class Page { kHome, kGraphics, kAudio, kControls, kGame, kAdvanced };

  // Values: a staged edit, or the setting's current text.
  std::string Value(const std::string& name) const;
  std::string Default(const std::string& name) const;
  void Stage(const std::string& name, const std::string& text);
  bool NeedsRestart(const std::string& name) const;
  bool AnyRestartPending() const;

  // Saves staged edits to the config file. Returns false and sets status_ on an error.
  bool Save();

  // Widgets bound to one setting.
  void Label(const char* label, const std::string& name, const char* help);
  void Check(const char* label, const std::string& name, const char* help = nullptr);
  bool NativeRenderer() const;  // the retail build's own renderer is picked (gpu.driver null)
  void DrawRenderer();
  void Combo(const char* label, const std::string& name,
             const std::vector<std::pair<std::string, std::string>>& items,
             const char* help = nullptr);
  void SliderF(const char* label, const std::string& name, float min, float max,
               const char* format, const char* help = nullptr, float display_scale = 1.0f);
  void Folder(const char* label, const std::string& name, const char* help = nullptr,
              bool allow_image = false);
  void KeyRow(const char* label, const std::string& name);

  void DrawSidebar();
  void DrawHome();
  void DrawGraphics();
  void DrawAudio();
  void DrawControls();
  void DrawGame();
  void DrawAdvanced();
  void DrawFooter();

  void DrawDisplayMode();
  void DrawResolutionScale();
  void DrawWindowSize();
  void DrawGameFolderStatus();
  std::string detected_root_;  // the game folder detected_build_ belongs to
  int detected_build_ = 0;     // Sf3Build

  rex::ui::IUISystem& ui_;
  rex::hid::IInputSystem& input_;
  rex::ISettingsRegistry& settings_;

  Page page_ = Page::kHome;
  Result result_ = Result::kNone;
  std::map<std::string, std::string> staged_;
  std::string status_;
  bool status_error_ = false;
  bool restart_after_save_ = false;  // a saved change waits for the next start

  // Deferred to Tick.
  std::optional<std::string> browse_for_;  // setting name
  bool browse_image_ = false;              // browse_for_ picks a disc image file
  bool save_requested_ = false;
  bool play_requested_ = false;
  bool restart_requested_ = false;

  // Key capture: setting name and slot (0 primary, 1 alternative).
  std::unique_ptr<rex::hid::IKeyCapture> capture_;
  std::string capture_name_;
  int capture_slot_ = 0;
};
