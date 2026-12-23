# Changelog

## 0.1.5

- **Much more of the game is native code:** 82% of the game's own code by size, up from 28% in 0.1.4. New in this
  version: the world map, missions, title and party select; dialogue, message boxes and the shared screens; the battle
  AI, attacks and effects; the battle stage and its screens; saves, settings and the application itself. The game
  should play as before: the native code was compared with the original as it ran, with no differences left.
- [NOTES.md](NOTES.md) describes the code and what was tested. Some rarely used parts, such as healing and buffs in
  battle and the ending, have not been seen in a full game yet.
- **Known problems:** in testing the game froze once at "Cassius has joined the party" and once left a crash report
  while closing. Neither came back in many tries. If the game freezes or crashes, please report it with the log, and
  say what you were doing. Save often.
- This version is built anew on your PC the first time, as every update is (about 10 minutes).

## 0.1.4

- **A QoL tab** in the launcher and the in-game menu, for the battle options below. Each is on by default and can
  be turned off there.
- **Walk through allies:** your units can pass over a tile an ally stands on, though not end their move there.
- **Walk to a tile:** in the free cursor (B), A on a tile in range walks the unit there by the shortest path.
- **Click to move:** a left click on a tile in range walks the unit there. The tile under the pointer is lit, white
  where a click walks and red where it can't, and the path to it is shown in amber.
- **Faster battles:** your units always walk at the fast speed, and enemy turns play fast-forwarded, as if RT were
  held.
- **Damage forecast:** when you pick an attack's target, a panel shows the damage of a light, medium and hard
  attack, a hard attack's critical hit and its chance, the target's chance to dodge, and KO when it would finish
  the target.
- **Enemy threat range:** on your turn, hold T (or Back on a controller) to light every tile an enemy could attack
  next turn. The key can be changed on the QoL tab.
- **Items from broken boxes** are collected at once, as from a chest, with no orb to walk onto.
- More of the game is native code: battle movement, the move range, the attack ranges, the save block and some
  of the menus.

## 0.1.3

- **A new launcher and in-game menu**, in the colours of the game's own menus: a night-blue panel framed in gold,
  titles in spaced capitals, and tabs: **Game, Display, Audio, Controls, Achievements, About**. Every setting of
  0.1.2 is still there; on/off settings are slide switches, and each says in a line what it does and what it is by
  default. Changes are saved to `sf3.toml` at once.
- **The in-game menu has the same tabs** (Escape, or Guide / Back + Start on a controller): Resume, Back to the
  launcher and Quit on its Game tab, and every setting while you play. The achievements are listed on their tab,
  with your progress; ReXGlue's own lists (F4, F7) are still a button away.
- **Controls you can change, for the controller too.** The Controls tab lists the game's actions, each with its
  controller button and two keys. Choose one and press the new button or key; if another action had it, the two
  swap. Presets: the Xbox 360's layout, or A and B swapped (confirm on the right); the default keys, or arrow
  keys. The game and its menus follow the controller's new buttons. Saved in `sf3.toml` (`sf3.pad_*` and
  `hid.keybind_*`).
- **The menus work with a controller alone**: A chooses, B goes back, LB / RB switch tabs, Start plays from the
  launcher. With a keyboard: arrows, Enter, Escape, Q / E for tabs. And with the mouse.
- **Reset** (every setting, the controller or the keys) takes the entries out of `sf3.toml` instead of writing
  each default into it.
- Escape closes the in-game menu as well as opening it; while you set a key it only cancels that.
- A setting that applies at the next start (such as the renderer) keeps the value you chose last, even when you
  change it back in the same session or change other settings after it.
- The sliders (volumes, dead zones, mouse sensitivity) show their value beside the bar, clear of the handle.
- Fonts: Noto Serif Display and Noto Sans (SIL Open Font License 1.1), see THIRD_PARTY.md.

## 0.1.2

- **Achievements:** the game's 40 achievements (25 gamerscore each, 1000 in all) unlock when the game awards them,
  with a notification in the bottom right corner. They are kept in `achievements/415407D3.toml` in your saves folder
  and listed under **Achievements** in the in-game menu (or F7). The list and how to get each one:
  [docs/ACHIEVEMENTS.md](docs/ACHIEVEMENTS.md).

## 0.1.1

- **Linux: runs on Ubuntu 22.04 and other systems with glibc 2.35 or newer** (0.1.0 needed glibc 2.38).
- **Linux: an AppImage** of the same folder as the tarball, for players who want one file.
- Releases are now built by GitHub Actions from the public sources on every version tag. The release carries this
  project's sources, the ReXGlue SDK, clang, CMake and Ninja, and your PC builds the game from your disc with them, as
  before (`spectralforce3 --prepare`, or RecompLauncher's Easy Setup). Still nothing of the game in it.
- A game built by 0.1.0 is built again once after the update.

## 0.1.0

The first release, for Windows (x64) and Linux (x64).

- Plays the retail disc, Spectral Force 3 [North America], AT-2003 (415407D3); the devkit disc works too.
- The game is built on your PC from your own disc (`spectralforce3 --prepare`, or RecompLauncher's Easy Setup). The
  release carries no game code or data, and every file the build makes is checked against ours.
- Native Vulkan renderer, with internal resolution up to 3x, 4x MSAA in battles, anisotropic filtering, VSync and a
  frame-rate target. ReXGlue's emulated renderer is there too.
- A settings launcher before the game and an in-game menu (Escape, or Guide on a controller).
- Music and movies from the disc, decoded natively; saves in your user folder with their last 5 backups.
