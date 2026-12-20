# Changelog

## 0.1.0

The first release, for Windows (x64) and Linux (x64).

- Plays the retail disc, Spectral Force 3 (USA, Japan); the devkit disc works too.
- The game is built on your PC from your own disc (`spectralforce3 --prepare`, or RecompLauncher's Easy Setup). The
  release carries no game code or data, and every file the build makes is checked against ours.
- Native Vulkan renderer, with internal resolution up to 3x, 4x MSAA in battles, anisotropic filtering, VSync and a
  frame-rate target. ReXGlue's emulated renderer is there too.
- A settings launcher before the game and an in-game menu (Escape, or Guide on a controller).
- Music and movies from the disc, decoded natively; saves in your user folder with their last 5 backups.
