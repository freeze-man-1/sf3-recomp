Spectral Force 3 recomp for Linux (x86-64)
==========================================

An unofficial, fan-made PC port of Spectral Force 3 (Xbox 360). No game code or data is in this
folder: the game is built on your PC from your own copy of the game.

Needs: 64-bit Linux with glibc 2.35 or newer (Ubuntu 22.04, Debian 12, Fedora 36 or newer), a
graphics driver with Vulkan (Mesa or NVIDIA), about 3 GB of free disk space, and your copy of
Spectral Force 3 [North America] (AT-2003, title ID 415407D3) for Xbox 360: a disc image (.iso) or a
folder with the disc's files (default.xex and the rest). Nothing else has to be installed: the
compiler is in tools/build.

With RecompLauncher (easiest)
-----------------------------
Add Spectral Force 3 in RecompLauncher, run Easy Setup and choose your disc image or folder. It
checks the copy, builds the game (below) and starts it.

By hand
-------
1. Unpack the whole folder somewhere you can write to (the AppImage needs no unpacking).
2. Build the game once, from a terminal in this folder:
     ./spectralforce3 --prepare --game="$HOME/Games/Spectral Force 3 [North America].iso"
   It recompiles the game's code from your disc and builds it with the compiler, CMake and sources
   in tools/build. It takes a while (about 10 minutes on a 4-core PC; up to 2 GB of memory per
   core) and prints its progress. The game goes to the game/ folder (from the AppImage, to
   ~/.local/share/sf3-recomp/game). Run it again after updating the release; it says "Already
   built" when nothing changed.
3. Start ./spectralforce3 (or the AppImage). The game's launcher opens: pick your disc image or
   folder on its Game page and press Play.

In the game, Escape (or the controller's Guide button, or Back+Start) opens the menu: Settings,
Back to launcher, Quit. Xbox and other controllers work as they are.

Where things go
---------------
  Saves      ~/.local/share/sf3-recomp/user
  Settings   game/sf3.toml
  Logs       game/logs/sf3_NNN.log, one per run (the highest number is the last run)
With RecompLauncher everything goes to the game's recompdata folder instead (its Saves and Logs
buttons open them).

If it does not build, start or crashes
--------------------------------------
Open an issue at https://github.com/freeze-man-1/sf3-recomp/issues with:
  1. For a build: the lines it printed last. For the game: the newest game/logs/sf3_NNN.log. A
     crash writes its report at the end of that log.
  2. What you did and what you saw.
  3. Your distribution and version, and graphics card.
Never attach your disc image, its files, or the game/ folder.

Spectral Force 3 recomp is not affiliated with, endorsed by or sponsored by Idea Factory or Atlus.
Spectral Force is a trademark of its owner and is used here only to say which game this works
with. The licences of everything in this folder are in licenses/, tools/licenses/ and tools/build.
