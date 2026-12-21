// sf3 - achievements: the 40 the game declares in its XDBF, unlocked when the game awards them.
//
// ReXGlue 0.14.0 does the work (sf3_achievements.cpp says what and where); the port logs each
// unlock with its name, counts them for the in-game menu, and can award one from a test flag.
#pragma once

#include <cstddef>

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

}  // namespace sf3::achievements
