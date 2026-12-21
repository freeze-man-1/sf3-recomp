// sf3 - achievements: the 40 the game declares in its XDBF, unlocked when the game awards them.
//
// ReXGlue 0.14.0 does the work (sf3_achievements.cpp says what and where); the port logs each
// unlock with its name, counts them for the in-game menu, and can award one from a test flag.
#pragma once

#include <cstddef>
#include <string>
#include <vector>

namespace rex::kernel {
class TitleRuntime;
}

namespace sf3::achievements {

/** Logs what was loaded and starts listening for unlocks. Call once the title is launched. */
void Attach(rex::kernel::TitleRuntime& title);

/** Stops listening and stops the test flag's thread. Call before the title stops. */
void Detach();

struct Count {
  size_t unlocked = 0;
  size_t total = 0;
  unsigned gamerscore = 0;      // of the unlocked ones
  unsigned gamerscore_max = 0;  // of all of them
};

/** The unlocked achievements so far; all zero before Attach. Any thread. */
Count Counted();

struct Entry {
  unsigned id = 0;
  std::string name;
  std::string description;  // the unlocked text, or the locked one while locked
  unsigned gamerscore = 0;
  bool unlocked = false;
};
/** Every achievement in id order; empty before Attach. Any thread. */
std::vector<Entry> List();

/** The unlocks saved in a user folder (achievements/415407D3.toml), before the game runs. */
size_t CountSaved(const std::string& user_root);

}  // namespace sf3::achievements
