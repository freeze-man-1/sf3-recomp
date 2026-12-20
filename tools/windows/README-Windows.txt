Spectral Force 3 recomp for Windows (x64)
=========================================

An unofficial, fan-made PC port of Spectral Force 3 (Xbox 360). No game code or data is in this
folder: the game is built on your PC from your own copy of the game.

Needs: Windows 10 or 11, 64-bit, a graphics driver with Vulkan (any recent NVIDIA, AMD or Intel
driver), about 2 GB of free disk space, and your copy of Spectral Force 3 (USA, Japan) for Xbox
360: a disc image (.iso) or a folder with the disc's files (default.xex and the rest). Nothing
else has to be installed.

With RecompLauncher (easiest)
-----------------------------
Add Spectral Force 3 in RecompLauncher, run Easy Setup and choose your disc image or folder. It
checks the copy, builds the game (below) and starts it.

By hand
-------
1. Unzip the whole folder somewhere you can write to, for example your Documents folder (not
   inside Program Files).
2. Build the game once, from a command prompt in this folder:
     spectralforce3.exe --prepare --game="D:\Games\Spectral Force 3 (USA, Japan).iso"
   It recompiles the game's code from your disc with the compiler in tools\build and checks that
   every file is exactly the one this release was made with. It takes a while (about 10 minutes
   on a 4-core PC; up to 2 GB of memory per core) and prints its progress. The game goes to the
   game\ folder. Run it again after updating the release; it says "Already built" when nothing
   changed.
3. Double-click spectralforce3.exe. The game's launcher opens: pick your disc image or folder on
   its Game page and press Play.
4. Windows SmartScreen may say "Windows protected your PC" because the program is not signed:
   click "More info", then "Run anyway".

In the game, Escape (or the controller's Guide button, or Back+Start) opens the menu: Settings,
Back to launcher, Quit. Xbox and other controllers work as they are.

Where things go
---------------
  Saves      %APPDATA%\sf3-recomp\user  (paste it into Explorer's address bar)
  Settings   game\sf3.toml
  Logs       game\logs\sf3_NNN.log, one per run (the highest number is the last run)
With RecompLauncher everything goes to the game's recompdata folder instead (its Saves and Logs
buttons open them).

If it does not build, start or crashes
--------------------------------------
Open an issue at https://github.com/freeze-man-1/sf3-recomp/issues with:
  1. For a build: the lines it printed last. For the game: the newest game\logs\sf3_NNN.log. A
     crash writes its report at the end of that log.
  2. What you did and what you saw (a photo of an error box is fine).
  3. Your Windows version (Win+R, type winver) and graphics card.
Never attach your disc image, its files, or the game\ folder.

Spectral Force 3 recomp is not affiliated with, endorsed by or sponsored by Idea Factory or Atlus.
Spectral Force is a trademark of its owner and is used here only to say which game this works
with. The licences of everything in this folder are in licenses\ and tools\licenses\.
