# SF3-Recomp: Spectral Force 3 for PC

**Play Spectral Force 3 (Xbox 360, 2008) as a native Windows and Linux game: its own Vulkan renderer, up to 4K
internal resolution, MSAA in battles, a settings launcher and an in-game menu. No emulator. The game is built on
your own PC from your own disc.**

A static recompilation of the Xbox 360 strategy RPG by Idea Factory, built with the
[ReXGlue SDK](https://github.com/rexglue/rexglue-sdk).

[Download the latest release](https://github.com/freeze-man-1/sf3-recomp/releases/latest) ·
[Changelog](CHANGELOG.md) ·
[Developer notes](NOTES.md)

<a href="https://recomplauncher.com"><picture><source media="(prefers-color-scheme: dark)" srcset="https://recomplauncher.com/assets/press/launcher/badge-light.svg"><img alt="Get it on RecompLauncher" src="https://recomplauncher.com/assets/press/launcher/badge-dark.svg" height="48"></picture></a>

> SF3-Recomp is an unofficial, fan-made project. It is not affiliated with, endorsed by or sponsored by Idea Factory
> or Atlus. Spectral Force is a trademark of its owner and is used here only to say which game this works with.
> **No game code or data is included: you build the game from your own disc.**

## What it is

SF3-Recomp turns the game's Xbox 360 machine code into C++ with ReXGlue's recompiler and compiles it for your PC.
The console's graphics, sound, file and controller parts are handled by native code, so the game runs as an
ordinary PC program.

## The launcher and in-game menu

Every setting is in one menu, before the game and while you play (Escape, or Guide on a controller), in tabs:
Game, Display, Audio, Controls, QoL, Achievements and About. The controller's buttons and the keys can be changed on the
Controls tab, and it all works with a controller alone.

<p align="center">
  <img src="docs/screenshots/launcher-controls.png" alt="The Controls tab: the face buttons and the actions they do, with presets and keys" width="720">
</p>
<p align="center">
  <img src="docs/screenshots/launcher-display.png" alt="The Display tab: renderer, display mode, window size, VSync, frame rate limit" width="356">
  <img src="docs/screenshots/launcher-audio.png" alt="The Audio tab: volume sliders and slide switches" width="356">
</p>

The QoL tab holds the battle options: walking through allies, walking to a tile you pick or click, faster walks
and enemy turns, a damage forecast, the enemies' threat range and items from broken boxes.

<p align="center">
  <img src="docs/screenshots/launcher-qol.png" alt="The QoL tab: walk through allies, walk to the cursor, click a tile to move, always walk fast, fast-forward enemy turns" width="356">
  <img src="docs/screenshots/launcher-qol-2.png" alt="The QoL tab, further down: damage forecast, enemy threat range and its key, collect items from broken boxes" width="356">
</p>

## Features

- **Native renderer:** the game's Direct3D calls are drawn with the port's own Vulkan renderer (ReXGlue's emulation
  of the Xbox 360 GPU is there too, under Renderer).
- **Better picture:** internal resolution up to 3x (4K), 4x MSAA for 3D battles, anisotropic texture filtering,
  VSync and a frame-rate target.
- **Launcher and menu:** a themed, tabbed settings launcher before the game (game, display, audio, controls, QoL,
  achievements) and the same tabs in an in-game menu (Escape, or the controller's Guide button), usable with a
  controller alone.
- **Your own controls:** change any controller button or key; the game and its menus follow.
- **Battle quality of life** (QoL tab): walk through allies, click or pick a tile to walk there with the path shown,
  always walk fast, fast-forward enemy turns, a damage forecast before you attack, the enemies' threat range on a
  key, and items from broken boxes collected at once.
- **Saves kept safe:** saves live in your user folder with their last 5 backups.
- **Achievements:** the game's 40 achievements (1000 gamerscore) unlock as you play, with a notification, and are
  kept on your PC. See [the list](docs/ACHIEVEMENTS.md).
- **Music and movies** from your disc, decoded natively.
- **Windows and Linux,** and [RecompLauncher](https://recomplauncher.com), which checks your copy, builds the game
  and starts it.

## Quick start

1. Get your own copy of **Spectral Force 3 [North America]** for Xbox 360 (AT-2003, title ID 415407D3), as a disc image (`.iso`) or a folder with
   the disc's files (`default.xex` and the rest). A devkit disc works too.
2. **With RecompLauncher (easiest):** add Spectral Force 3, run Easy Setup and choose your disc. Done.
3. **By hand:** download the [latest release](https://github.com/freeze-man-1/sf3-recomp/releases/latest) for
   Windows (`.zip`) or Linux (`.tar.xz`) and unpack it somewhere you can write to. Then build the game once:

   ```sh
   spectralforce3.exe --prepare --game="D:\Games\Spectral Force 3.iso"     # Windows
   ./spectralforce3 --prepare --game=~/Games/sf3.iso                       # Linux
   ```

   This recompiles the game's code from your disc with the compiler that comes in `tools/build`, translates the
   renderer's shaders from its effect files, and checks that every file is exactly the one the release was made
   with. It takes about 10 minutes and up to 2 GB of memory per processor core. Run it again after an update (it
   says "Already built" when nothing changed).
4. Start `spectralforce3`. The game's launcher opens: pick your disc on the Game tab and press **Play**.

### Requirements

- A 64-bit PC with a **Vulkan 1.2** graphics driver (any recent NVIDIA, AMD or Intel driver).
- **Windows 10 or 11:** nothing else to install. The release carries its own compiler (llvm-mingw).
- **Linux (x86-64):** nothing else to install either; the release carries its own clang.
- About 2 GB of disk space for the release and the built game.

### Controls

Xbox controllers and other gamepads work out of the box. On the keyboard:

| Key | Does |
|---|---|
| WASD | left stick |
| Shift + arrow keys | D-pad |
| Space / Backspace | A / B |
| Enter or X | Start |
| Escape, or Guide (Back + Start) on a controller | menu: resume, settings, achievements, back to launcher, quit |
| F7 | the achievements list |

Every key and every controller button can be changed on the **Controls** tab of the launcher or the in-game menu:
choose an action, press the new button or key, and the action that had it takes the old one. There are presets
(A and B swapped; arrow keys). The launcher and the menu work with a controller alone: A chooses, B goes back,
LB / RB switch tabs, and Start plays.

### Where things are kept

| What | Windows | Linux |
|---|---|---|
| Saves | `%APPDATA%\sf3-recomp\user` | `~/.local/share/sf3-recomp/user` |
| Achievements | `achievements\415407D3.toml` in the saves folder | `achievements/415407D3.toml` in the saves folder |
| Settings | `game\sf3.toml` | `game/sf3.toml` |
| Logs | `game\logs\` | `game/logs/` |

Under RecompLauncher all of these go to the game's `recompdata` folder instead (its Saves and Logs buttons open them).

## FAQ

**Which copy of the game works?** The retail disc, Spectral Force 3 [North America], AT-2003 (title ID 415407D3). The devkit disc
works as well. Other games, and the Japanese-only release, do not.

**Do I need an emulator or an Xbox 360?** No. The game runs as a normal PC program; you need only your own copy.

**Can I download the game ready to play?** No. Nothing of the game is in this repository or the release, so it is
built from your own disc.

**Windows says "Windows protected your PC".** The program is not signed. Click **More info**, then **Run anyway**.

**Something went wrong.** Open an [issue](https://github.com/freeze-man-1/sf3-recomp/issues) with the last lines the
build printed, or the newest log from `game/logs` (a crash writes its report at its end), and your system. Never
attach your disc image, its files or the built game.

## Building from source

See [NOTES.md](NOTES.md) for setup (the game files under `assets/`, which never go into git), then:

```sh
cmake --preset linux-amd64 -DCMAKE_PREFIX_PATH=~/xbox-recomp/rexglue-bin/linux-amd64
cmake --build --preset linux-amd64-relwithdebinfo
```

Windows builds are cross-compiled on Linux with [llvm-mingw](https://github.com/mstorsjo/llvm-mingw). ReXGlue
publishes no Windows build, so the SDK is built for MinGW first, with `tools/windows/rexglue-sdk-0.14.0-mingw.patch`:

```sh
# llvm-mingw-<version>-ucrt-ubuntu-22.04-x86_64.tar.xz unpacked to ~/xbox-recomp/llvm-mingw
tools/windows/build_sdk_mingw.sh          # -> ~/xbox-recomp/rexglue-bin/win-amd64-mingw
cmake --preset win-amd64-mingw -DSF3_FFMPEG_TARBALL=<ffmpeg-8.0.1.tar.xz>
cmake --build --preset win-amd64-mingw-relwithdebinfo
```

### Releases

GitHub Actions builds the releases (`.github/workflows/release.yml`, on Ubuntu 22.04) on every push, and publishes
them when a `v*` tag is pushed, with the notes from [CHANGELOG.md](CHANGELOG.md). `tools/release/build_linux.sh` and
`tools/release/build_windows.sh` do the work and run anywhere with the packages of `tools/release/linux_packages.sh`.

No release holds game data. Each carries what builds the game on the player's PC (`tools/build`: this project's
sources, the ReXGlue SDK, FFmpeg, clang, CMake and Ninja), and `spectralforce3 --prepare` builds it from their disc
with CMake, as any build of this project. `tools/release/check_no_game_data.sh` checks the sources and every release
folder before it is packed.

## Contributing

Bug reports and pull requests are welcome. Never commit or attach game files, disc images, saves or recompiled code:
`.gitignore` keeps `assets/` and `generated/` out, and both packaging scripts refuse to ship the game's files.

## Credits

- The [ReXGlue SDK](https://github.com/rexglue/rexglue-sdk) and its contributors, the recompiler and runtime this is
  built on.
- [XenosRecomp](https://github.com/hedge-dev/XenosRecomp) (shader translation), Microsoft's
  [DirectXShaderCompiler](https://github.com/microsoft/DirectXShaderCompiler), [SDL3](https://libsdl.org/),
  [FFmpeg](https://ffmpeg.org/) (LGPL build, for movies and music), [Dear ImGui](https://github.com/ocornut/imgui)
  and [llvm-mingw](https://github.com/mstorsjo/llvm-mingw). Licences: [THIRD_PARTY.md](THIRD_PARTY.md) and each
  release's `licenses/` folder.
