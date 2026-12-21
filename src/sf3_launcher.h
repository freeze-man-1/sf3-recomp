// sf3 - in-process launcher: an ImGui screen shown before the game loads. Tabs: Game (Play, the
// game file, launcher options), then the settings of Sf3SettingsView (Display, Audio, Controls,
// Achievements, About). Mouse, keyboard (Enter, arrows, Q / E for tabs) or a controller alone (A
// choose, LB / RB tabs, Start plays).
#pragma once

#include "sf3_settings_view.h"

#include <rex/ui/ui_system.h>

#include <string>

namespace rex {
class ISettingsRegistry;
namespace hid {
class IInputSystem;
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
  void DrawGame();
  void DrawGameFolderStatus();

  rex::ui::IUISystem& ui_;
  Sf3SettingsView view_;

  int tab_ = 0;
  bool focus_play_ = true;
  Result result_ = Result::kNone;
  bool play_requested_ = false;
  bool start_down_ = true;  // Start on a controller plays; wait for it to be up first

  std::string detected_root_;  // the game folder detected_build_ belongs to
  int detected_build_ = 0;     // Sf3Build
};
