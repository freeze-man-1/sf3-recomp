// sf3 - settings of the port itself (scope "sf3"), next to the SDK's ui.*, gpu.*, apu.* and hid.*.
#pragma once

#include <rex/setting.h>

#include <string>

class Sf3Settings : public rex::SettingOwner {
 public:
  Sf3Settings() : SettingOwner("sf3") {}

  REX_SETTING(bool, skip_launcher, false, "Start the game directly, without the launcher");
  REX_SETTING(f64, music_volume, 1.0, "Music volume as a factor of the game's own level",
              rex::Range{0.0, 2.0});
  REX_SETTING(bool, show_fps, false, "Show the game's frame rate in the top right corner");
  REX_SETTING(bool, battle_msaa, false,
              "Draw battles with the game's 4x MSAA (four tiled passes; about 20% slower)");
  // Controller mapping (sf3_pad.h): the controller button that does the game's <name> button's job.
  REX_SETTING(std::string, pad_a, "A", "Controller button for the game's A");
  REX_SETTING(std::string, pad_b, "B", "Controller button for the game's B");
  REX_SETTING(std::string, pad_x, "X", "Controller button for the game's X");
  REX_SETTING(std::string, pad_y, "Y", "Controller button for the game's Y");
  REX_SETTING(std::string, pad_lb, "LB", "Controller button for the game's LB");
  REX_SETTING(std::string, pad_rb, "RB", "Controller button for the game's RB");
  REX_SETTING(std::string, pad_lt, "LT", "Controller button for the game's LT");
  REX_SETTING(std::string, pad_rt, "RT", "Controller button for the game's RT");
  REX_SETTING(std::string, pad_start, "Start", "Controller button for the game's Start");
  REX_SETTING(std::string, pad_back, "Back", "Controller button for the game's Back");
  REX_SETTING(std::string, pad_ls, "LS", "Controller button for the game's LS");
  REX_SETTING(std::string, pad_rs, "RS", "Controller button for the game's RS");
  REX_SETTING(std::string, pad_up, "Up", "Controller button for the game's Up");
  REX_SETTING(std::string, pad_down, "Down", "Controller button for the game's Down");
  REX_SETTING(std::string, pad_left, "Left", "Controller button for the game's Left");
  REX_SETTING(std::string, pad_right, "Right", "Controller button for the game's Right");
  REX_SETTING(bool, walk_through_allies, true,
              "In battle, your units can walk through tiles their allies stand on (not stop there)");
  REX_SETTING(bool, cursor_walk, true,
              "In battle, A on a tile in the free cursor (B) walks the unit there");
  REX_SETTING(bool, click_to_move, true,
              "In battle, a left click on a tile in range walks the unit there; the tile under the pointer is lit");
  REX_SETTING(bool, fast_walk, true,
              "In battle, your units always walk at the fast speed (as if RT were held)");
  REX_SETTING(bool, fast_ai_turns, true,
              "In battle, the AI's turns play at the game's fast-forward speed (as if RT were held)");
  REX_SETTING(bool, damage_forecast, true,
              "In battle, the attack target shows the damage of a light, middle and heavy attack");
  REX_SETTING(bool, threat_range, true,
              "In battle, holding the threat key lights every tile an enemy could attack on its next turn");
  REX_SETTING(std::string, threat_key, "T", "The key to hold for the enemies' threat range (a key name, e.g. T)");
  REX_SETTING(bool, auto_collect_items, true,
              "In battle, a box you break gives its item at once instead of leaving an orb to walk onto");
};

/** The port's settings, registered by Sf3App::OnConfigure. */
Sf3Settings& Sf3Config();
