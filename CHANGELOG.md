# Changelog

## Unreleased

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
