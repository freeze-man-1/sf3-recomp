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

## Features

- **Native renderer:** the game's Direct3D calls are drawn with the port's own Vulkan renderer (ReXGlue's emulation
  of the Xbox 360 GPU is there too, under Renderer).
- **Better picture:** internal resolution up to 3x (4K), 4x MSAA for 3D battles, anisotropic texture filtering,
  VSync and a frame-rate target.
- **Launcher and menu:** a settings launcher before the game (graphics, audio, controls, game folder) and an in-game
  menu (Escape, or the controller's Guide button).
- **Saves kept safe:** saves live in your user folder with their last 5 backups.
- **Music and movies** from your disc, decoded natively.
- **Windows and Linux,** and [RecompLauncher](https://recomplauncher.com), which checks your copy, builds the game
  and starts it.

## Quick start

1. Get your own copy of **Spectral Force 3** for Xbox 360 (USA, Japan), as a disc image (`.iso`) or a folder with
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
4. Start `spectralforce3`. The game's launcher opens: pick your disc on the Game page and press **Play**.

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
| Escape, or Guide (Back + Start) on a controller | menu: settings, back to launcher, quit |

Every key can be changed on the launcher's Controls page.

### Where things are kept

| What | Windows | Linux |
|---|---|---|
| Saves | `%APPDATA%\sf3-recomp\user` | `~/.local/share/sf3-recomp/user` |
| Settings | `game\sf3.toml` | `game/sf3.toml` |
| Logs | `game\logs\` | `game/logs/` |

Under RecompLauncher all of these go to the game's `recompdata` folder instead (its Saves and Logs buttons open them).

## FAQ

**Which copy of the game works?** The retail disc, Spectral Force 3 (USA, Japan), title ID 415407D3. The devkit disc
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
tools/package_release.sh RelWithDebInfo   # out/release/SF3Recomp-<version>-Linux-x64.tar.xz
```

Windows releases are cross-compiled on Linux with [llvm-mingw](https://github.com/mstorsjo/llvm-mingw). ReXGlue
publishes no Windows build, so the SDK is built for MinGW first, with `tools/windows/rexglue-sdk-0.14.0-mingw.patch`:

```sh
# llvm-mingw-<version>-ucrt-ubuntu-22.04-x86_64.tar.xz unpacked to ~/xbox-recomp/llvm-mingw, and its
# Windows zip (llvm-mingw-<version>-ucrt-x86_64.zip) to ~/xbox-recomp/llvm-mingw-win; DXC's Windows zip to
# ~/xbox-recomp/dxc-win
tools/windows/build_sdk_mingw.sh          # -> ~/xbox-recomp/rexglue-bin/win-amd64-mingw
cmake --preset win-amd64-mingw -DSF3_FFMPEG_TARBALL=<ffmpeg-8.0.1.tar.xz>
cmake --build --preset win-amd64-mingw-relwithdebinfo
tools/package_windows.sh RelWithDebInfo   # out/release/SF3Recomp-<version>-Windows-x64.zip
```

Neither package holds game data. Each carries a build kit (`tools/build`: ReXGlue's code generator, the compiler and
headers our build used, and our own code, compiled) that makes programs byte-identical to ours from the player's
disc. Packaging proves it: it builds the game once more with the release itself (on Linux directly, for Windows under
Wine) from `assets/`, and fails unless every program and shader matches.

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
