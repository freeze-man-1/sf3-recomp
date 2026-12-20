// sf3 - settings of the port itself (scope "sf3"), next to the SDK's ui.*, gpu.*, apu.* and hid.*.
#pragma once

#include <rex/setting.h>

class Sf3Settings : public rex::SettingOwner {
 public:
  Sf3Settings() : SettingOwner("sf3") {}

  REX_SETTING(bool, skip_launcher, false, "Start the game directly, without the launcher");
  REX_SETTING(f64, music_volume, 1.0, "Music volume as a factor of the game's own level",
              rex::Range{0.0, 2.0});
  REX_SETTING(bool, show_fps, false, "Show the game's frame rate in the top right corner");
  REX_SETTING(bool, battle_msaa, false,
              "Draw battles with the game's 4x MSAA (four tiled passes; about 20% slower)");
};

/** The port's settings, registered by Sf3App::OnConfigure. */
Sf3Settings& Sf3Config();
