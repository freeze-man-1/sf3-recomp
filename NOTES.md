# Spectral Force 3 (Title ID 415407D3), recomp base

XEX: devkit-signed (non-retail key), build 2008-04-08, config `ReleaseXBOXNDTool`,
PDB `c:\AG_Project\Xp007en\ReleaseXBOXNDTool\XP007EN_XBOX.pdb` (not on disc). XDK feb06 libs.
Image base 0x82000000, entry 0x821431E0, .text 0x82080000-0x824D3E54 + 7 .embsec_* code sections.

## Two game builds (2026-12-13)
The devkit disc and the retail disc ("Spectral Force 3 [North America]", AT-2003, title ID 415407D3; redump calls it "Spectral Force 3 (USA, Japan)") carry different
default.xex builds; game data is ~99% the same (47 of 3,684 shared files differ, mostly small text
fixes, rebuilt shader .obj files and the voice bank; retail adds IMAGES/ gamer pictures).
| | devkit (assets/default.xex) | retail (assets/retail/default.xex) |
|---|---|---|
| build | 2008-04-08, default.pe, devkit key | 2008-06-22, XP007EN_XBOX.exe, retail key |
| image | 0x610000, .text 0x82080000+0x453E54 | 0x6D0000, .text 0x820C0000+0x4A1854 |
| regions | all | 0xFDFF (NTSC-U + NTSC-J), media id 0x1973322C |
| executable | sf3 (sf3_manifest.toml, generated/default) | sf3_retail (sf3_retail_manifest.toml, generated/retail, SF3_RETAIL) |
Retail adds imports XamContentCreateEx/Delete, ObCreate/DeleteSymbolicLink, NtQueryDirectoryFile,
XMsgInProcessCall (devkit: XMsgSystemProcessCall). Both builds hard-code 360RESOURCEEN\: there is no
Japanese text on either disc (the Japanese release is another disc).
- One build cannot run the other's XEX ("image range in use"), and the devkit XEX overlaid on the retail
  disc dies on the retail shader .obj files (GPU assert fetch stride != 0). Hence two executables.
- Hook bodies are shared (src/hooks); addresses are per build (src/sites/devkit, src/sites/retail),
  each manifest scans src/hooks + its own sites folder. Retail addresses: setjmp 0x8220DF50,
  longjmp 0x8220DA10 (tools/portaddr.py), XMP wrappers matched by XMsg id (create 0x824F5E00, play
  0x824F5D40, delete 0x824F5FB0, stop 0x824F6338, pause stub 0x824F5DE8, volume 0x824F61A0), XAudio
  barrier sub_823F1560 (+0xC enter, 0x823F1648 wait, 0x823F165C done), XAudioSubmitRenderDriverFrame
  call 0x823F91D0.
- src/sf3_disc.cpp tells the builds apart by the XEX image size, from a folder or straight from an
  .iso (XDVDFS). The launcher's Game page has Folder... and Disc image... pickers. Before launching, an executable given the other build's disc starts its sibling
  (rex::platform::Relaunch, same arguments with --title.game_root replaced by the detected game,
  SF3_AUTOPLAY=1) and quits. The launcher shows the build.
- tools/xiso.py lists/extracts files from a disc image; analysis/retail.pe is the decoded retail image.
- Setup on a fresh clone (assets/ is not in git): copy the devkit disc's default.xex to assets/, and
  `python3 tools/xiso.py extract <retail.iso> default.xex assets/retail/default.xex`. For the native
  renderer's shaders, also the 7 effect files: for each of Basic BasicEffect BasicOccluder
  BasicWorld Particle PostProcess Shadow, `python3 tools/xiso.py extract <retail.iso>
  360ResourceEN/<name>.obj assets/retail/fx/<name>.obj` (optional: without them, or without
  XenosRecomp and DXC, the build skips the shaders; cmake/sf3_shaders.cmake).
- Verified: sf3_retail on the retail ISO reaches the opening movie with audio; sf3 given the ISO hands
  over to sf3_retail; sf3 on the devkit disc unchanged. Retail BGM verified in game, songs change (2026-12-13).

## Releases (2026-12-20)
- 0.1.0 was packed here (tools/package_*.sh, removed): a build kit of our build's recorded commands and our code
  compiled, checked byte-identical against our build under Wine. Linux needed glibc 2.38.
- From 0.1.1 GitHub Actions builds releases (.github/workflows/release.yml, tools/release/): Ubuntu 22.04, the ReXGlue
  SDK from source as RelWithDebInfo (its code generator copied in: the SDK installs it only for Release;
  SF3_REXGLUE_TOOL), C++ library static (glibc 2.35+), DXC for Linux built from source (Microsoft's needs glibc 2.38).
  A release ships the sources, SDK, FFmpeg, clang (+ Ubuntu 22.04 sysroot) or llvm-mingw, CMake and Ninja;
  spectralforce3 --prepare runs CMake with tools/build/toolchain.cmake and -DSF3_PROGRAMS=<the one program> (each
  program's codegen reruns when build.ninja is regenerated, so only the one with its XEX is set up). No hash check:
  GitHub never builds the game. prepared.txt names the variant and the release version (SF3_VERSION).
- Public repo freeze-man-1/sf3-recomp: one squashed commit for 0.1.0 (the old history is private, sf3-recomp-private).

## Primary path: ReXGlue v0.14.0
- `rexglue codegen sf3_manifest.toml` -> generated/default (13,246 functions, 0 analysis errors)
- Native build needs clang-20 + the system packages (see apt line); then:
  cmake --preset linux-amd64 -DCMAKE_PREFIX_PATH=~/xbox-recomp/rexglue-bin/linux-amd64
  cmake --build --preset linux-amd64-debug

## Secondary path: XenonRecomp (Unleashed / Lost Odyssey style)
- xenon/sf3.toml (save/restore helpers located), xenon/sf3_switch_tables.toml (206 tables)
- Run with XEX_DEVKIT_KEY=1 (local patch to XenonUtils/xex.cpp adds the zero devkit key)
- Gaps: ~3.2k unimplemented VMX halfword ops (vslh, vsrah, vsubshs...), mostly 0x824xxxxx libs;
  22 switch tables flagged as jumping outside their function (need manual bounds).
- longjmp candidate 0x824ADF90; setjmp not located yet.

## Function identification (analysis/)
Made locally from the game's executable and never committed (they hold its strings): analysis/ is
ignored.
- default.pe: decrypted/decompressed image
- functions_strings.csv: every function and the strings it references
- functions_by_source.txt: 603 functions attributed to 134 source files via assert __FILE__ strings
- symbols_guess.toml: Class::Method names from log strings

## Run log
- Run: ./out/build/linux-amd64/Debug/sf3 --title.game_root=/run/media/local-admin/SF3
  (sf3_retail for the retail disc; either one switches to the other when needed)
- Crash reports print FILE offsets: add 0x1000 before llvm-symbolizer-20 (text vaddr = offset + 0x1000).
- FIXED (2026-12-13): null r31 read of +0x1A4 in sub_8217B8C8 (libjpeg marker reader). D3DX tries JPEG
  first on a PNG; libjpeg error_exit -> guest longjmp, which ran as plain code and returned with jmp_buf
  registers. Fix: setjmp_address = 0x824AE2E0, longjmp_address = 0x824ADF90 in the manifest (27 calls rewritten).
- Now: boots through init, loads all packs/UI, plays the 4 logo movies (~30 s), starts opening movie 2004800.wmv.
  No fault in 40 s. Known: missing SUBTITLE\2004800.sub (not on disc, likely harmless),
  __imp__Refresh stub, GPU "indirect buffer failed" assert on shutdown only.
- Launch with ./run.sh (opens the launcher; SF3_DISC=<folder or .iso> forces a game for one run; keyboard: Enter/X = Start, Space = A, Backspace = B,
  WASD = stick, Shift+arrows = d-pad). Set SF3_DISC to use another game folder.
- FIXED (2026-12-13): silent audio. The game's XAudio voice threads (master 82353DC8 on CPU 4, helper
  82353E90 on CPU 5) meet at a per-CPU byte barrier, sub_82352CB8 (spin at 0x82352D94). It has no
  generation count, so a spinner that is descheduled misses the clear while the other thread re-arms
  the word for the next round -> both spin forever, the audio callback (82353F40) never returns, and
  only the first few silent frames are submitted. Only happens because 6 guest CPUs share 4 host
  cores. Fix in src/sf3_hooks.cpp: Sf3BarrierEnter/Wait/Done mid-asm hooks keep a generation per
  barrier word and yield while spinning. Result: ~183 frames/s, non-silent.
- Diagnostics: SF3_AUDIO_PROBE=1 prints submitted-frame levels ([sf3 audio]), with the count of frames
  holding a NaN or infinity (ReXGlue zeroes such a frame whole).
- Note: XAudioSubmitRenderDriverFrame logging stops after 10 calls by design; don't read it as a stall.
- FIXED (2026-12-13): no battle/background music. BGM goes through the Xbox Music Player
  (XMPCreateTitlePlaylist + XMPPlayTitlePlaylist with one song, MEDIA\BGM\<id>.wma). ReXGlue 0.14 only
  tracks XMP state ("unimplemented: Playlist playback"). src/sf3_bgm.cpp hooks the game's XDK XMP
  wrappers (Create 0x82467A50, Play 0x82467CA8, Delete 0x82467BB8, Stop 0x82467D08, Pause 0x82468068,
  SetVolume 0x82467E68), lets them run, and plays the .wav twin of each song through SDL3, looping until
  XMPStop. Deleting a playlist does not stop it (the game deletes right after Play). Gain =
  game volume x SF3_BGM_GAIN (default 2.0). Songs are read through the game's VFS, so folders and ISOs both work (no SF3_DISC needed).
- CHANGED (2026-12-18): the music plays the .wma the game names, decoded with the bundled FFmpeg
  (WMA v2, 48 kHz stereo), no longer the .wav twin. Every song on the retail disc has both (36
  songs; .wma 182 MB, .wav 617 MB; the .wav is the lossless source the .wma was made from, per
  the WMACONV.bat next to them). A song takes 0.4-0.6 s to decode without FFmpeg's assembly, so a
  thread decodes it while it already plays (Feed waits at the end of what is decoded until the
  whole song is there, then loops). The encoder pads each .wma with 400-1800 frames of silence,
  so the song is cut to the header's play duration, which leaves it within 0.4 ms of the .wav and
  keeps the loop seamless. Checked on 4000200 (title), 4002700 and 4000700 (the first battle):
  the same length and level as the .wav, the lossy difference 35-41 dB below the music, and
  identical (half an LSB) to the ffmpeg command line's decode. FFmpeg's WMA overshoots full
  scale by up to 6 per cent; it is clipped, as the .wav is. A song FFmpeg cannot read falls back
  to its .wav, and SF3_BGM_SOURCE=wav prefers the .wav.
- FIXED (2026-12-13): retail stayed on the title song. Retail Play has no client argument
  (playlist r3, song r4). After each movie retail sends XMPSetPlaybackController with
  playback_client 0, which ReXGlue 0.14 takes as system playback: it ignores Play and status stays
  idle, and both builds only stop/change songs while status is playing. Sf3XmpSetController keeps
  playback_client 1 (devkit never sends the message).
- Test hook: SF3_MENU_TEST=press:start@15,a@20 presses buttons on a virtual SDL gamepad.
- Shutdown GPU assert (command_processor.cpp:638) still fires when the game is closed; harmless.
- Launch defaults (src/main.cpp OnConfigure, title layer): title.game_root = $SF3_DISC or
  /run/media/local-admin/SF3 (SF3_DEFAULT_DISC in main.cpp), hid.mnk_mode = true.
  The bare binary runs with no arguments; command-line flags and the config file still override.
- Launcher (2026-12-13, redesigned 2026-12-20 for 0.1.3): src/sf3_launcher.cpp, an ImGui screen shown by Sf3Main
  (REX_TITLE_APP_MAIN) before LaunchTitle. Tabs: Game (Play, game file, language, skip launcher, folders), then the
  tabs of src/sf3_settings_view.cpp, which the in-game menu shows too: Display, Audio, Controls, Achievements, About.
  The look is src/sf3_ui.cpp (palette, gold frame, spaced capitals, slide toggles, controller glyphs, all ImGui
  primitives); fonts are Noto Serif Display Bold and Noto Sans (OFL, third_party/fonts) compiled in by
  cmake/sf3_fonts.cmake and added to ReXGlue's atlas in Sf3Main (sf3::ui::LoadFonts). Every change is written at
  once (staged, then Save in Tick outside the frame: live settings at the runtime layer + SettingsRegistry::Save,
  frozen init-only ones patched into the TOML); a slider writes when let go. If anything only applies on start,
  Play restarts the process with SF3_AUTOPLAY=1, which skips the launcher once. The "... by default" lines come from
  the settings' defaults (ShownDefault: hid.mnk_mode and gpu.driver are set at the title layer in main.cpp).
  Controller: the launcher reads pads straight from SDL (sf3::pad::ReadPhysical) and feeds ImGui nav; LB/RB, Q/E or
  PageUp/PageDown switch tabs, Start plays.
  Testing without a mouse: SF3_LAUNCHER_PAGE=<0-5> opens a tab; SF3_LAUNCHER_TEST="a.b=v;pad:A=B;key:0=K;reset;save|play|quit"
  sets values, remaps (pad:<game's button>=<controller button>, key:<action row>=<key>) and presses save/play/quit.
  Screenshots: run with --ui.sdl.video_driver=x11 and
  `ffmpeg -f x11grab -window_id <id from xwininfo -root -tree> -i :0 -frames:v 1 out.png`.
  Clicking and pressing in tests, away from the desktop (2026-12-21): a private rootful X server,
  `Xwayland :7 -geometry 1280x800 -decorate`, the game with DISPLAY=:7, and libXtst's XTestFake* calls through
  python ctypes on :7 (no xdotool needed). Add --gpu.vsync=false: a window the compositor hides (another window
  over it, a blanked screen) presents once a second with VSync, and ImGui's navigation then sees almost no frames.
  ImGui pitfalls met here (1.92.5): InvisibleButton leaves out keyboard / pad navigation unless it gets
  ImGuiButtonFlags_EnableNav (every sf3_ui widget is one); and while a menu is open ReXGlue hands the keys to ImGui
  and not to its input system, so IKeyCapture sees nothing: the key capture reads ImGui's keys
  (kImGuiKeys in sf3_settings_view.cpp, the reverse of ReXGlue's table in src/ui/imgui_host.cpp). The test pad
  (SF3_MENU_TEST=press:) taps for 120 ms: ImGui repeats a nav move held past about 0.2 s.
  Saving (Sf3SettingsView::Save): settings at the runtime layer, then ISettingsRegistry::Save. A reset (Reset
  buttons, presets back to the default) calls ISettingsRegistry::Reset, which puts the setting on the default layer,
  and the save removes its entry; mnk_mode and the retail gpu.driver, whose default the port sets at the title layer,
  are written instead. A setting the start froze (IsFrozen, "next start") is patched into the file by PatchToml
  after the save (after the section's last key, the blank line before the next section kept), and remembered for
  the process (FrozenEntries): the registry's Save writes its start value back, so every later save patches it
  again, and the tabs show the value it gets at the next start.
- Controller remapping (2026-12-20, src/sf3_pad.cpp): an input driver named "sdl3" that wraps ReXGlue's SDL3 driver
  (the pattern of the native GPU driver): main.cpp registers its module and loads rexhid-sdl3, which ReXGlue would
  skip because a connected module already serves "sdl3". GetDeviceState and TakeDevicePresses remap the pad before
  InputSystem (and so XInputGetState, the game's menus and the keystroke queue) sees it: the game's button N reads
  the controller button sf3.pad_<n> names (16 settings, a permutation: assigning swaps). Triggers map to buttons
  (pressed above 30) and back (255). The map is one packed atomic, reloaded after a save. The keyboard is not a
  driver (ReXGlue's keyboard pad uses hid.keybind_*), so the Controls tab edits those keys directly and swaps keys on
  a conflict. Our menus read SDL directly, unmapped: they always choose with A and go back with B.
  SF3_PAD_LOG=1 logs each button change of each pad (by the driver's pad id) as the pad has it and as the game
  gets it.
- In-game menu (src/sf3_menu.cpp): Escape (ui.bind.menu) opens the launcher's panel over the game (since 0.1.3):
  Game tab with Resume / Back to launcher (restart with SF3_SHOW_LAUNCHER=1) / Quit, with a confirm for the last
  two, then the settings tabs of Sf3SettingsView (one view for the process; its saves are posted to the UI thread).
  About opens the SDK F4 overlay, Achievements the SDK F7 list; SF3_MENU_TEST=open:<tab> opens it at a tab. Added
  only after the launcher closes so Escape stays free there. The game keeps running behind it.
  Escape closes it through the menu itself, not ui.bind.menu: ReXGlue runs its binds only for keys ImGui leaves
  alone (UISystem::State::OnInputEvent), and the focused menu keeps the keyboard. Escape (like B) backs out of a
  confirm, else resumes; not on the menu's first frame (the Escape that opened it), and not during a remap, where
  it cancels the capture. Guide does not toggle the menu during a controller capture.
  Quit through RequestShutdown exits cleanly (exit 0, no GPU assert; that assert came from SIGINT/kill).
  Controller: Guide, or Back+Start together, toggles it. The SDK hides pads while a menu holds the
  input, so PadWatcher reads them straight from SDL (SDL_GetGamepadFromID on the pads the hid driver
  opened) and, only while a menu holds the input, feeds them to ImGui gamepad nav (A select, B back,
  D-pad/left stick move). The SDK settings overlay has no close button and does not block game
  input; opened from the menu it gets SettingsBar (exclusive input, "Back to menu"), and Escape goes
  back through Sf3Menu::OnToggle.
  Input block: the menu does NOT use WantsExclusiveInput. ReXGlue 0.14.0 deadlocks when the SDK
  releases its block on the UI thread: the game thread reads a pad holding InputSystem's mutex and
  waits for the UI thread to SDL_PumpEvents (RunSynchronous), while ReleaseUIBlock on the UI thread
  waits for that mutex. PadWatcher takes the block itself (AcquireUIBlock is lock free) and releases
  it on a detached thread. The stress hook hung the old way within 100 toggles; 400+ fine after.
  Any SDK overlay that wants exclusive input can still hit this.
  Test hooks: SF3_MENU_TEST=open, =settings, =quit:<s>, =pad:<s>, =stress:<s>.
- Reading the game while it runs (2026-12-17): with SF3_STATE_DIR=<dir>, src/hooks/sf3_teststate.cpp
  answers a request file <dir>/req: `peek <label> <expr> <size> ...` writes <label>.txt (hex, one line
  per pair; an expr is a hex address, [expr] for the word there, and +/- hex), `dump <label>` writes
  <label>.bin (the globals 825E0000..825F0000, the battle object [825E1FC4] and the heap objects it
  points to). It gets the memory base from GlobalManager_Get (820C0038). Off when the variable is unset.
- The battle's command wheel is at [[825E1FC4]+84]+1A74 (built by 820EC0B8, "Group_ButtonState"): six
  button slots from +0x28, 0x1C bytes each, in the order A, B, Y, X, LB, RB; +0 type (0 = empty),
  +4 enabled (0 = greyed), +8 the label as UTF-16 text ("Confirm", "Cursor", "End", "Light", "Med",
  "Hard", "Back", "Skill", "Special", "Teamwork", "BF", "Heal HP", ...). The move wheel has A = Confirm,
  the action wheel A = End, or Light/Med/Hard with a target in reach. On the action-order screen (B
  from the move wheel twice) A does nothing; B goes back.
- tools/battle_driver.py --state-dir <dir> plays a battle from the wheel's labels: steps and Confirm on
  the move wheel, an attack if offered, else End; Back out of menus with nothing to do; A then B on
  anything unchanged for 6 s. It never presses Start: in a battle Start opens the pause menu, and
  the A that follows can quit to the title (it did, twice); the level-up points screen at the end
  of a battle closes only with Start, so press it by hand. After each key it waits for the wheel to change. It stops at the victory
  music (4001600 in the log), a crash report or the game's exit. It won the first battle of a new game
  with no help in about 13 minutes (2026-12-17).

## Native functions

A recompiled function `sub_XXXXXXXX` is a weak symbol; defining it in a hook source (built as an
OBJECT library) replaces it, and the original stays callable as `__imp__sub_XXXXXXXX`. Imports work
the same way through `__imp__<name>` (src/hooks/sf3_imports.cpp). Native functions are listed in
labels/retail_native.tsv, which tools/progress.py reads.

C runtime (src/hooks/sf3_crt.cpp, addresses in src/sites/<build>/crt_sites.h): 17 string and
memory functions. They follow the original code exactly, including its quirks (stricmp returns the
unfolded byte when the second string ends; strchr and strrchr compare against the whole int).
`SF3_NATIVE_CRT=check` runs the original and the native version on every call, logs any difference
in r3 or in the bytes written, and keeps the original's result; `SF3_NATIVE_CRT=off` runs only the
originals. First check (2026-12-13, about 90 s from boot through the intro to the title, both
builds): no differences in at least 2.7 million calls per build; memcpy, memset, wcslen and
wcsncmp ran hundreds of thousands of times each, most of the others only a few times, and strncpy
never ran in devkit.

C runtime, second part (src/hooks/sf3_crt_runtime.cpp, retail only, addresses in
src/sites/retail/crt_runtime_sites.h): 230 more functions: math, number conversion, printf, scanf on strings, checked
string functions, qsort, heap wrappers, per-thread data, locks, start-up lists, UTF-8 conversion, block
copies and shader profile lookups. All 700 functions
at 82209C00..82227000 have a name now; 19 of them are only probable (C++ exception handling details,
debug monitor calls, two Direct3D draw functions and a few small helpers).
- `SF3_NATIVE_CRT=check` also runs a self-test at the first sprintf: 163 of the 230 functions on
  about 686,000 random inputs, comparing result, memory, errno and the other per-thread data. Seeds:
  default, 1 and 77777 (`SF3_CRT_TEST_SEED`), no differences (2026-12-17). A NaN result matches any
  NaN: its sign depends on how the host compiler orders operands. Nine deliberate mistakes in the
  functions of the last batch (scanf onward) made it report 12,527 differences.
- The other 67 (heap, locks, per-thread data, start-up and exit lists, thin wrappers) have outside
  effects and are not in the self-test. 15 of them ran in a play-test to a battle; the rest were
  only read against the original.
- scanf is native for strings in the "C" locale; on a file it runs the original. The play-tests have
  not reached it.
- The original's `%a` is wrong on the Xbox: it takes the double apart with a little-endian bit-field.
  The native version prints the same wrong text.
- Still recompiled: register save/restore helpers, setjmp/longjmp, the stack probe, C++ exception
  handling and unwind funclets, the file functions, math error reports, exit and abort, and in the
  library part from 82222FF0 on the debug, timer, thread and Direct3D functions.

Data tables (src/hooks/sf3_tables.cpp, retail only, addresses in src/sites/retail/table_sites.h): 78
functions that load and search the game's text tables: characters (CHAR.CP1 to CP7), abilities,
skills, things, items, equipment, legions, domains, level ups, mission texts, random items, battle
dialogue, state traits (.AST) and the .DSP descriptions. The files on the disc are plain tab separated
text with a line of column captions (Big5 Chinese and English), so the meaning of nearly every field
of the records is known: the row functions in the source list the captions with the field offsets.
- `SF3_NATIVE_TABLES=check` keeps the originals and compares: random input for the functions without
  outside effects (50,212 cases, seeds default, 1 and 77777 through `SF3_TABLE_TEST_SEED`), every row
  the game reads (4,765 in the first 55 s) and every file it loads (100). No differences
  (2026-12-17). Nine deliberate mistakes were all reported.
- A native play-test reached a battle and ran 74 of the 78. `TableDirect_FreeSlots` was neither run
  nor tested, only read; `TableRecords_Free` ran but is not in the check.
- `SF3_NATIVE_TABLES=off` runs only the originals.
- Not native: the constructors and destructors (named only).
- The game object 825E16E0 (GlobalManager) holds the tables: +74 characters, +78 abilities, +7C
  skills, +80 things, +84 items, +88 equipment, +8C legions, +90 domains, +94 mission texts, +98
  motions, +9C states, +A0 state traits, +A4 level ups, +A8 battle dialogue; descriptions at +2C to +70.

Character stats and combat rules (src/hooks/sf3_rules.cpp, retail only, addresses in
src/sites/retail/rules_sites.h): all 102 functions of 820CFCF0..820D3030. They work out a character's
stats from the CHAR record, the points spent and the equipment, hit and critical chances, damage,
healing, conditions, experience, and how computer characters spend their points. The layout of the
status, its saved record and a unit in battle is at the top of the source file.
- Attributes: strength, stamina, wisdom, will, speed, luck. In short: max HP = table + 60 * stamina +
  40 to 55 per level; attack = 4 * strength + 2 * level; magic attack = 3 * wisdom + 1.5 * level;
  accuracy = 1.5 * speed + luck / 2; evasion = speed + luck; equipment is added to each stat. A level
  costs 500 exp and gives one point, an attribute goes up to 50.
- Hit chance = 90% * (1 - d / (d + 150)) with d = evasion - accuracy, times 1, 0.95 and 0.9 for light,
  middle and heavy attacks; criticals do 1.5 times the damage; each hit in a row adds 1% damage (25%
  at most) and 2 points of hit chance.
- `SF3_NATIVE_RULES=check` keeps the originals and compares: each function on random characters with
  real skills and equipment once the tables are loaded (148,500 cases; seeds default, 1 and 77777
  through `SF3_RULES_TEST_SEED`), the three that need a battle in the first one (30,000 cases, default
  seed), and every call the game makes (over 100,000 in a new game's first battle). No differences
  (2026-12-17). 14 deliberate mistakes were planted; every function that had one was reported.
- A native play-test of the same battle (new game, 7 turns, both sides attacking) called 65 of the
  102 from outside; the others run inside those, in menus, or were only seen by the self-test.
- `SF3_NATIVE_RULES=off` runs only the originals. Condition bits without a known meaning (unit +1B0)
  are numbers in the source.

Battle characters (src/hooks/sf3_units.cpp, retail only, addresses in src/sites/retail/units_sites.h):
148 of the 257 functions of 8211CC58..82122608, everything that is game logic: a unit's HP, SP and
gauge, its stats, timed attribute changes, ailments and condition bits, passive abilities, morale,
motion and action state tests, unit lists and arrays, and the getters that pass through to the
character's status. The rest (models, motions, effects, sounds) stays recompiled. The unit layout
(0x310 bytes) is at the top of the source file.
- A unit's stats are the status's (see above) plus its buffs: eight slots of 16 bytes at +1C0 with a
  start turn, a length and a change to each attribute; the largest change counts, and the result stays
  within 1 to 99. Enemies' equipment counts for at least half way to 1.7 * level + 5 in defence.
- Move = base + equipment, +1 above 25 speed, +3 with condition bit 2, -2 with ailment 4. Ailments
  (+2A4, 1 to 5) last 3 turns; ailment 3 halves the hit chance. Passive abilities apply always, at
  high or low morale, or below a quarter of the HP.
- `SF3_NATIVE_UNITS=check` keeps the originals and compares: in the first battle, every function on
  copies of real units with random contents (about 41,000 cases a run; seeds 1 and 77777, then the
  default seed again after more boundary cases were added; `SF3_UNITS_TEST_SEED`), and every call the
  game makes (400,000 and 200,000 in two new games' first battles). No differences (2026-12-17). Five
  deliberate mistakes were planted and all were reported, the one in the gauge test only after the
  random units were made to hit the boundaries (a full gauge, full HP or SP) more often.
- A native play-test (new game, first battle to turn 5) called 107 of the 148.
- `SF3_NATIVE_UNITS=off` runs only the originals. Names marked probable in labels/retail_labels.tsv
  (state groups, gauge, strain) say what the code does, not yet what the game calls it.

Skill playback (src/hooks/sf3_skillplay.cpp, retail only, addresses in src/sites/retail/skillplay_sites.h):
43 functions. Skills and attacks are played from XML scripts (SKILL\SKPnn, camera animations in
CAMANIM\) of states, transitions, sub-states and keys. Native are the engine's XML reader (nodes:
+0 name, +4 next, +8 children, +C attributes, +1C text) and the game's calls to it, the typed values
("TYPE(value)", types at 825C0700, used when 825C06FC is set; "EN_n" for enums), the attribute
readers, the state names (LV1A 0x31 ... DAZE 0x1B, the action state each plays), the slot and event
lists and the colour blend. Loading and playing the scripts (cameras, movies, sounds, effects; the
big players 82124A28 and 82126450) stays recompiled: it drives engine objects.
- `SF3_NATIVE_SKILLPLAY=check` keeps the originals and compares: the self-contained helpers on random
  input once (16,000 cases), and every call the game makes (300,000 in a new game's first battle). No
  differences (2026-12-17). Three deliberate mistakes were planted and all were reported.
- A native play-test (new game, first battle, with Special attacks) called 34 of the 43; the state
  names, the list removal and the colour blend ran once a skill script played.
- `SF3_NATIVE_SKILLPLAY=off` runs only the originals.

Battle maps and events (src/hooks/sf3_battlemap.cpp, retail only, addresses in
src/sites/retail/battlemap_sites.h): 23 of the 87 functions of 82128738..8212EE40. Native are the
lookups in the battle's lists (placed characters: 0x34-byte entries with +0 id, +2C kind, +30 shown;
a placed character's bearing W/E/N/S = 0..3; units on a listed tile; characters that change nation)
and the screen fades. A fade (0x180 bytes) has four steps of 0x3C bytes at +40 (+4 time, +8 length,
+C from, +1C to, +2C to - from; colours are four ints R, G, B, A, kept within 0..255) and two
sequences at +140 that play steps in turn: a pulse there and back, and a single flash. Reading
MapLayoutData, placed characters and the map events from XML, testing and running the events, and
the overlay images stay recompiled (probable names in labels/retail_labels.tsv).
- `SF3_NATIVE_BATTLEMAP=check` keeps the originals and compares: every function but the tile test on
  random fades and lists once (66,000 cases), and every call the game makes (about 600 in a new
  game's first battle, 10 of the 23 functions). No differences (2026-12-17). Three deliberate mistakes
  were planted and all were reported.
- A native play-test (new game, first battle with attacks and the status screen) called 9 of the 23,
  with no crash.
- `SF3_NATIVE_BATTLEMAP=off` runs only the originals.

Battle movement grid (src/hooks/sf3_movegrid.cpp, retail only, addresses in
src/sites/retail/movegrid_sites.h): 19 functions of 820F24E8..820F9AE8 and the move slots at 825E202C.
A grid has +4 rows, +8 columns, +C 8-byte cells (+0 cost, +1 tie-break, +3 flags 0x80/0x40/0x20/0x08),
+10 4-byte cells (+0 distance, +1 extra, +2 flags, 0x10 = in range), +14..+17 the area as signed bytes
(column, row, column, row), +18 a path of 200 row/column byte pairs (+1A8 last step, +1AC first),
+1B4/+1B8 the target column and row, +1BC the jump limit, +1C0 the distance limit and +1C4 whether
climbing costs extra. The terrain map is at Load32(Load32(825E1FC4) + 0x10). Native are the tile and
cell lookups, the clears, the range, reach and distance spreads (neighbours up, right, down, left), the
boss distance spread and the path search.
- `SF3_NATIVE_MOVEGRID=check` keeps the originals and compares: a self-test on a copy of the stage's
  real grid with random cells and areas (5,871 cases on the first battle's 20x20 grid), and every call
  the game makes (over 700,000 in a new game's first battle, 18 of the 19 functions; PathNext was not
  called). No differences (2026-12-17).
- The self-test's stack must stay inside its block: a stack pointer past the block's end let callees
  overwrite the next heap block's header, and the heap crashed later on the victory screen. With it
  inside, the first battle played through victory into the second with no crash.
- `SF3_NATIVE_MOVEGRID=off` runs only the originals.

Moving a unit in battle (src/hooks/sf3_battlemove.cpp, retail only, addresses in
src/sites/retail/battlemove_sites.h): 20 functions (12 first, 8 added below). Native are the tile and position conversions
(820F2530 tile to world; 820F2D40, 820F2DE8 and 820F26A0 world to tile, floor as ints or bytes and
toward zero as bytes), the grid setup for one unit (820F9BE0 enemies taken and zone-of-control cost;
820F9F28 tiles in range, costs, every other unit taken, reach; 820FA400 the AI's distances), the range
highlight 82101818 (side 1 green 7F00FF00, side 2 red 7FFF0000, others 7FFFFF00), the walk's step
test 820F3FC8, its slide along the range's edge 820F44B0 (the larger axis first) and its walls and
ledges 820F4CD8, and the stick 820C71C8. The states that drive a walk stay recompiled: the player's
move state (vtable 820034F0, update 821052B8), the cursor state (vtable 82003660, update 82102010),
the AI's walk (vtable 82003020, update 8210A848) and `AgentMove_Update` 820F5D58. docs/qol-ideas.md
describes how they fit together.
- The originals copy vectors with lvx/stvx, which round both addresses down to 16 bytes; the port does
  the same. 820F44B0's one-axis case keeps its sum on the stack and copies all 16 bytes, so the w it
  writes is whatever its frame held at +92.
- `SF3_NATIVE_BATTLEMOVE=check` keeps the originals and compares every call the game makes (the memory
  each writes; for 82101818 also the highlight call, recorded through a hook on 8217BFF0).
  Over 300,000 calls in POW Rescue's first battle (a new game, played through victory with
  tools/battle_driver.py and some walking by hand), 10 of the 12 functions: no differences
  (2026-12-21). 820F26A0 and 820F3FC8 were only called from inside other checked functions, so they
  were covered only through those.
- A native play-test (the same battle from a save, walking by hand, then the driver to victory)
  called 10 of the 12, with no crash.
- Added later (2026-12-21), with the same check: every unit's tile 82120890; the tiles an attack
  reaches (82114188 the setup, 82113078 the diamond, 82113AB0 the cross through 82113180), which the
  threat range and the target picker use; the pad object's reset 820C7018; and three of the save's
  progress block (820CB010 the id list, 8212FFF0 the events and 82131060 the missions written into
  the block). The generator also took up ten that this branch's files only call (Input_IsPressed
  820C70E0, Cursor_Position 820E3C30, CursorPanel_SetState 820E4FF8, Inventory_AddItem 820CA4F0,
  the four table lookups 820C94F8/820C9AB8/820C9B10/820C9C60, 820C8EC8, the morale 8211D8B0).
  Check run (all of SF3_NATIVE_LEAF, _BATTLEMOVE and _RULES on check, POW Rescue from a save, T held
  for the threat range, then tools/battle_driver.py until the battle was lost): leaf self-test
  470,916 cases, 0 differ; 2,600 functions called in play, 0 differences; battlemove 32,768 calls,
  0 differences, all eight new ones called (82113AB0 and 82120890 only from inside other checked
  functions); rules 200,000 calls, 0 differences; no crash.
  Native run (the same battle, T held, the driver for about 7 minutes): all eight called, no crash.
- Left recompiled on purpose: the states with many calls and vtables (the move, cursor, target,
  pickup and victory states, BattleFlow_*, AiMove_*, AiPlan_*, AgentMove_Update and its steps,
  BattleAttack_HitObject, ItemGet_*), MapObject_RollItems (the game's random numbers), Save_Update
  and Storage_ReadFile/WriteFile (file I/O through the kernel), the vector math of Shader_SetVsMatrix,
  Shader_SetVsMatrices4x3, Model_SetShaderCamera and Camera_StickToWorld (VMX, where the recompiler's
  rounding is the reference), operator_new and Engine_FrameStep (the engine), and TileHighlight_*.
- `SF3_NATIVE_BATTLEMOVE=off` runs only the originals.

Walk through allies and walk to the cursor (src/hooks/sf3_battleqol.cpp, retail only; settings
`sf3.walk_through_allies` and `sf3.cursor_walk`, both on by default, in the launcher's Game tab and
the in-game menu). Ideas A and B of docs/qol-ideas.md.
- Through allies: after `MoveGrid_SetupRange` for the unit in the player's move state (not far, not
  during the AI's planning 821116B8), the allies' tiles lose the taken flag and `SpreadReach`
  (820F8F08) runs again until nothing changes; an ally's tile still out of reach gets the flag back.
  The tiles opened this way are "pass only": standing on one, `BSMove_SetWheel` (82104EB0) and
  `BSMove_Update` (821052B8) find Confirm, Special, BF and the held command (13, 20, 21, 24) cleared
  from the move slots and greyed on the wheel, so the unit can't end there. Back and Cursor stay.
- Walk to the cursor: in the cursor state's update (82102010), A on a tile the unit can reach (after
  recomputing the grid from the move's start, since hovering a unit redraws the shared grid with that
  unit's range) closes the cursor the same way B does and sets a walk. A Dijkstra over the grid (10 a
  step, 1 more a turn, reachable and not taken, the climb limit at +1BC) gives the path; it may cross
  pass-only tiles but not end on one. While `BSMove_Update` calls `AgentMove_Update` (820F5D58), the
  walk feeds the world direction to the next tile's centre, as the AI's walk 8210A848 does, so the
  camera angle doesn't matter and the game's own turning and stepping run. Any stick or d-pad input
  stops it; so does 1.5 seconds without moving. A tile out of reach does nothing.
- Play-test (POW Rescue's first battle, from a save, 2026-12-21): Begina walked into an ally's tile
  (Confirm, Special and BF greyed, A did nothing), on through it to the tile beyond (Confirm back);
  A on a tile 3 steps away walked there and back to the wheel; a target behind an ally walked through
  it; a tile out of reach left the cursor open. Then 10 minutes of tools/battle_driver.py (90 actions
  and the enemies' turns) with no crash; the driver lost, back to the mission menu. Not tried yet: stopping a walk with the stick, guests,
  large units, tile events. A first version gave up after 30 frames still, which
- Click a tile to move (`sf3.click_to_move`, on by default): a left click on a tile the unit can
  reach starts the same walk, from the move wheel or from the free cursor (which it closes). The
  battle camera comes from the model draws: 821E4048 gives the vertex shader c0 the projection (a
  16:9 perspective, 1.125 and 2 on the diagonal), c4 view x projection and c8 the view, through
  821E3E40 (register, matrix; row vectors, transposed into the constants). The hook keeps c4 once c8
  shows a view that is no mirror. Every tile's top (height x terrain +10) is projected and the
  nearest one holding the pointer wins; the pointer comes from ReXGlue's input system
  (`GetPointer`, window pixels) fitted to a centred 16:9 picture. The loading screens draw with an
  orthographic camera through the same function, so the first battle frames may pick nothing. A
  click while the menu is open does nothing; the left button has no pad binding by default.
- Play-test (2026-12-21): from the wheel, clicks walked Begina 2 tiles ahead and 4 tiles sideways to
  the tiles under the pointer; from the free cursor, a click one tile down and right picked (6, 12) as
  drawn and walked there; the stone wall and an ally's tile were refused. A click in the cursor the
  turn starts with (before the move wheel) does nothing, as A doesn't there. Not tried: a window
  that is not 16:9, fullscreen, a click while walking (it starts again from where the unit is).
- Hover highlight (part of `sf3.click_to_move`): while the move wheel or the free cursor runs, the
  tile under the pointer gets a one-tile layer of the game's tile highlight (8217BFF0 adds a layer,
  8217C2E8 removes it): white where a click walks, red where it doesn't (an ally, a wall, out of
  range). Nothing while the cursor is on a unit, a window is open, or the pointer has rested 4 s.
  The highlight's per-frame update (8217C350) removes the layer once neither state has run for two
  frames, so it doesn't outlive the move. Play-test (2026-12-21): white on reachable tiles, red on
  Cassius's tile and on the grass past the wall, gone after 4 s and back on a nudge, none in the
  turn-start cursor; clicks still walk; 5 minutes of battle_driver to turn 6 with the pointer over
  the field, no crash. Alpha 0xC0: at 0x90 white barely showed on the teal range tiles.
- Path preview (2026-12-21): when the hovered tile is walkable, a second layer (amber, 0xA0FFE040)
  lights the tiles between the unit and it, from the same FindPath the walk follows (walking
  through allies included). Two of the highlight's five layers; if it is full, the path or the tile
  is simply not drawn. Play-test: a straight path ahead, a path through Cassius's tile (the click
  then walked exactly that way), Dragan's path on turn 5 beside an enemy; 5 more minutes of
  battle_driver, no crash.
- The speed button is RT: the input (825E16E0 +0) keeps a slot per button from +0x20, 8 bytes each,
  0 up, 1 pressed, 2 held, recomputed from the pad every frame by Input_Update (820C7428). Slots,
  from keys held on the window: 0 A, 6 LB, 7 RB, 8 LT, 9 RT. The move state walks at 3.0 or 2.0
  instead of 1.5 or 1.0 while RT is held (+64 remembers it), the free cursor moves faster, and the
  AI's turns fast-forward (the reader of that one wasn't found; forcing the slot works).
- Always walk fast (`sf3.fast_walk`, on by default): slot 9 reads 2 only while the player's move
  state updates, then goes back. A click walk of 4 tiles to (3, 13): 0.97 s before, 0.49 s after.
- Fast-forward the AI's turns (`sf3.fast_ai_turns`, on by default): after Input_Update, slot 9 is
  set to 2 from the AI's planning (821116B8) or walk (8210A7D8) until the player's cursor or move
  state runs, and only while battle frames still come (the tile highlight's update in the last
  250 ms). Holding RT yourself still works; IsPressed never sees a press from this (it wants 1).
  The log line "the AI's turn took" gives each stretch. 4 minutes of battle_driver from the first
  turn: off, 40 actions and AI stretches of 1.9-2.5 s and 19-22 s; on, 60 actions, 0.3-0.4 s and
  5-15 s. No crash in either.
- Damage forecast (`sf3.damage_forecast`, on by default): the target panel's pair is at 825E2020
  (+0 attacker, +4 target); TargetPanel_Refresh (820F3E40) gives it the L/M/H chances from
  Rules_AttackHitChance. While the wheel's A label reads "Light" (UI +1A74, slot +0x28, label at +8),
  each battle frame runs `sf3::rules::ForecastAttack` (sf3_rules.h: AttackDamage, no rolls) and an
  ImGui panel shows the damage under the game's panel (x 895, y 320 of the 1280x720 picture). 10 of
  10 attacks in a run of battle_driver matched; SF3_NATIVE_RULES=check still shows 0 differences
  after AttackResult was split.
- Enemy threat range (`sf3.threat_range`, key `sf3.threat_key` T, or Back on the pad, read from the host
  input: the game reads no Back in battle; slot 11 is the right stick press, which toggles the grid,
  slot 10 the left): while the move or cursor state runs and it is held, each
  enemy's reach is set up on a private grid (MarkEnemies and SetupRange take the grid as an
  argument; Sf3AfterSetupRange ignores units other than the player's). From every reachable tile,
  AttackRange_Tiles (82114188) gives what its attack range (6 bytes: shape 1 CROSS, 2 MELEE2,
  3 MELEE3, 4 RANGED, 5 RECT; reach; length; height rule 0 SAME, 1 DIFF1, 2 RAY, 3 NONE) hits,
  for AttackRange, Ex1Range and Ex2Range (a RANGED range with reach 0 takes its length, as the AI
  does). Two layers: purple for attacks, pale for specials only, and an ImGui caption. First
  battle: 13 enemies, 175 + 21 tiles.
- Items from broken boxes (`sf3.auto_collect_items`, on by default). Map objects are the array
  at battle +0x30 (0x130 bytes each): tile +4C/+4D, +30 bit 0x10000000 broken, +74 0 a chest or 1 a
  box, +78 bit 31 its white orb is out, +110 three items (random-table ids until
  MapObject_RollItems, 82121A58, rolls them). An attack reaching one runs BattleAttack_HitObject
  (82116DB8, r3 the attack): a chest's items go straight into the attack's list (+8 count, +C up to
  32 ids), which the game announces ("Obtained ...") and adds as the attack goes on; a box breaks
  (MapObject_SetBroken 82121D80: roll, MapObject_PlayBreak, MapObject_SetOrb 1) and the orb waits
  for a unit to walk onto it (BSPickup_Update 820FEAD0, through the ItemGet queue at battle +0x64).
  The hook keeps the attack while 82116DB8 runs and, on MapObject_SetOrb 1 during a side-1
  attacker's attack, appends the box's items to the attack's list the chest's way and puts out no
  orb. Tested in Hunt in the Forest 1 (the next missions after POW Rescue have boxes; POW Rescue's
  three objects are chests): melee attacks on boxes gave "Obtained Burning Fluid" and others at
  once, no orb, and three item counts in the progress block went up. A first version fed the
  ItemGet queue from the per-frame update instead; its message got no input during the attack.
  Faking a box from a chest (+74 = 1) crashes in MapObject_Update (no break motion on its model).
- Not it: 821078F8 is a flow state machine whose states 5 and 8 run the turn at dt x 3, but it
  never runs in POW Rescue (a hook on it never fired), and the frame time the battle gets does
  not change with RT held.
  the turn before a step's first move could reach.

Battle AI helpers (src/hooks/sf3_battleai.cpp, retail only, addresses in
src/sites/retail/battleai_sites.h): 20 of the 42 functions of 8210A020..821116B8. Native are the
position test (x and z within 0.0001), setting up a planned move, step or attack, the action codes,
the target list (0x28-byte entries: +0/+4/+8 what it hits, +14 score, +18 tie-break, +21 top bit
unusable; the best is a real target first, then the higher score, then the lower tie-break), the
distance sum of a plan's units, and the path steps the AI picks on the movement grid. The path search
there takes a fourth argument, whether it may pass through tiles other units hold; the original
passes it on from its caller's r6 or r7. The action state machines and the 20 KB decision routine
8210C5D0 came later (see "Battle combat").
- `SF3_NATIVE_BATTLEAI=check` keeps the originals and compares: 9 functions on random inputs once
  (27,000 cases), and every call the game makes (over 1,000 in a new game's first battle, 10 of the 20
  functions). No differences (2026-12-17). Three deliberate mistakes were planted and all were reported.
- A native play-test (new game, first battle to victory) called 10 of the 20, with no crash.
- `SF3_NATIVE_BATTLEAI=off` runs only the originals.

Roster, stage objects and motions (src/hooks/sf3_stageobj.cpp, retail only, addresses in
src/sites/retail/stageobj_sites.h): 21 of the 61 functions of 820D3030..820D4E10. Native are the roster
queries (GlobalManager +AC: +10 the number of characters, 0xB8-byte entries through its virtual base,
entry +0 the character's status, its +1 & 0x7F the nation; listing a nation's characters or their ids
into a buffer that returns 0 once full), the nation tier table (1..10: 3 3 2 3 2 1 1 1 2 2), the stage
object manager's constructor, loaders (INGAME\%07d.XXM models, INGAME\%07d.anm animations) and fields
(the one instance at 825E1808; +28 the stage, +2C the camera, +88 & 0xF still loading), the screen
rectangles scaled by the display and 0.6222, and the motion table accessors and thunks. Loading the
ObjectSection XML, drawing, the motion XML reader and the roster updates stay recompiled.
- `SF3_NATIVE_STAGEOBJ=check` keeps the originals and compares: 16 functions on random inputs once
  (32,000 cases, `SF3_STAGEOBJ_TEST_SEED`), and every call the game makes (16,384 in a new game's first
  battle, 13 of the 21 functions). No differences (2026-12-17). Of three planted mistakes the two in
  the tier table and the list bound were reported; the third, a missing NaN check when converting to an
  integer, cannot show on x86, where the conversion already gives INT_MIN.
- A native play-test won the first battle with tools/battle_driver.py (108 actions), 13 of the 21
  called, no crash.
- `SF3_NATIVE_STAGEOBJ=off` runs only the originals.

Short functions, generated (src/hooks/sf3_leaf.cpp, bodies in generated/retail/sf3_leaf_gen.inc written by
tools/leafgen after the code generator, never in git; retail only): 6,419 functions of up to 256 bytes with no loops: 1,512 touch only
memory, 987 end in a jump to another function or through a pointer, 3,920 call others (with a stack
frame; the register save and restore helpers are written out as plain stores and loads). Code after
a branch is written out once per path, so a function with calls whose C++ would pass 200 lines is
left out (`--max-lines`; 327 functions, which would have added 4 MB). leafgen
reads the instructions from analysis/retail.pe and writes each as C++: register values become
expressions (folded when used once, named when used more), compares become plain conditions, loads
are taken before later stores and calls, and every access uses the recompiler's physical address
offset. A function with calls, a frame or saved registers sets every register it changed before each
call and at its end, so ctx is exactly as the original leaves it; after a call the scratch registers
are read back from ctx. It leaves out functions already native or named anywhere in src/ (a hook source with the line
`leafgen: calls only` keeps out only the functions it defines, hooks or wraps, so the ones it only
calls can still be generated: sf3_battleqol.cpp, sf3_battlemove.cpp and sf3_rules.cpp), those in
the recompiler's MMIO list, those with loops, vector or 64-bit rotate instructions, calls to OS
imports or other helpers, and those whose calls or jumps differ from the recompiled code (17, switch
tables). The build regenerates it (cmake/sf3_leaf.cmake, needs analysis/retail.pe); a player's build
does the same on the player's PC. By hand: `out/build/<preset>/sf3_leafgen --root . --pe analysis/retail.pe
--out <file> [--stats]`; `--stats` lists why the rest were left out. tools/leafgen is a C++ port of the
former tools/leafgen.py, byte-identical in its output (checked 2026-12-20, `--plant` and `--stats` too).
- `SF3_NATIVE_LEAF=check` keeps the originals and compares. Self-test (2-3 minutes, before the title):
  each function on 150 random inputs in a 16 KB block (`SF3_LEAF_TEST_SEED`), every register random;
  the native version runs first with every access checked to stay in the block (a case that would
  leave it is skipped), then the original from the same start. Calls and jumps to other functions are
  answered by a stub in both runs: it logs the target, r1, lr, r3-r10 and f1-f8 and returns the same
  made-up values in every scratch register; an indirect call may only reach one generated function
  (the case is skipped otherwise). Generated functions stub through their own hook; any other target
  gets a wrapper hook (`SF3_LEAF_STUB`, 1,452 of them) that stubs only while the self-test runs.
  Compared: the calls, every register (for leaf functions r3, f1, r1 and the saved ones), lr, and the
  whole block. 5,155 functions, 472,234 cases, no differences (2026-12-18); 600 never stay in the
  block and 1,264 call a hand-written function (not stubbable), so those are checked only against the
  recompiled code and by playing. Any NaN matches any NaN in a float result: which NaN comes out
  depends on the compiler's operand order and on quieting, in the recompiled code too. Game calls:
  every call to a function that touches only memory is compared as well (1,600 different functions
  called in a new game's first battle); the differences seen were reads of fields another thread
  changes between the two runs (82421DC0, 82421DC8, 824009E8). `SF3_LEAF_ONLY=<address>` self-tests one
  function and logs each case; `SF3_LEAF_TRACE=<address>` logs one function's cases in a full run.
- The self-test found two mistakes of its own and one of the translator: an access at 0xFFFFFFFD
  wrapped to 1 in the 32-bit bounds check (now 64-bit), and `K(-0x80000000)` is +0x80000000 in C++
  (0x80000000 is unsigned; now `-0x80000000ll`). The earlier batch had no such constant.
- A native play-test won a new game's first battle (tools/battle_driver.py, 159 actions, 2026-12-18),
  no crash. A check-mode battle called 2,600 different functions; the only differences were the three
  races above.
- `sf3_leafgen --plant` builds three wrong translations (a byte mask, a sign extension, a
  multiply); on the 2,310 functions of the first batch the self-test reported 1,009 cases in 21.
- `SF3_NATIVE_LEAF=off` runs only the originals.

## Areas of the game's own code

labels/retail_systems.tsv splits the game's code (820C0000..82181000, 3,521 functions) into 29 areas.
The linker kept the order of the source files, so the assert file names, the strings and the callers
give the borders. They are right to within a few functions; the battle AI and battle actions areas
have no strings and are placed by what they call, so those two names are the least certain.

XMP (src/hooks/sf3_xmp.cpp, retail only, addresses in src/sites/retail/xmp_sites.h): all 23
functions at 824F5CB0..824F6688. The ones at 824F5CC0..824F63D4 take the XMP client as their first
argument; 824F6420..824F6490 are the public wrappers that pass the title client (2), and
824F6498/824F6570 take over and give back the music (XMPOverrideBackgroundMusic and
XMPRestoreBackgroundMusic). The internal names are confirmed by message id: the ReXGlue SDK's XMP
app (src/xam/app/xmp_app.cpp) handles each message as the matching API with the same argument
layout. 824F6678 is never called or referenced. Each builds the same message on the same stack frame as the
original and sends it to the XMP app (0xFA). The music hooks in sf3_bgm.cpp sit at the start of the
recompiled functions, so the native versions call them directly. `SF3_NATIVE_XMP=off` runs the
originals; there is no check mode because each call sends a message. Devkit's XMP library is older
and stays recompiled. First check (2026-12-13): boot to the title makes the same calls with native
and original (controller, playlist create, behavior, play). In a played session the music changed
through 4000200, 4000300, 4002800, 4000500, 4002700 and 4001500, each with a stop and delete, as
with the originals; pause and volume were not reached. The second batch (2026-12-13) made the same
calls as the originals from boot to the title; each native function logs its first call. In a played
session the music changed through the same six songs, and 18 of the 23 ran (not pause, the
simple-command helper, the destructor, the list free, or the unreferenced 824F6678).

D3DX pixel codecs (src/hooks/sf3_d3dx_codec.cpp, retail only, addresses in
src/sites/retail/d3dx_codec_sites.h). The range 821B6000..821C0000, once labelled as the developer's
engine, is D3DX's texture format conversion: the factory 821BFF28 makes one codec object per format,
whose decoder turns a row of pixels into float4s and whose encoder turns float4s back into pixels
with a 4x4 ordered dither and optional Floyd-Steinberg error diffusion (odd rows right to left).
All 79 functions are native: the decoder and encoder of the 32 standard formats, the diffusion
step 821B61E0, their destructor 821BFED8, the factory, and the YUV 4:2:2 (vtable 82010448) and DXT
(82010438) block codecs with their constructors and destructors. The float math follows the
recompiled code exactly (each single-precision op in double then rounded, fmadds as a double fma,
fctiwz's NaN and overflow results, flush-to-zero off) and reads its constants from the game's data,
so the output is bit for bit the same. The DXT encoder's quirk of decoding the right edge block
into the first block's buffer is kept. `SF3_NATIVE_D3DX=check` runs both versions of every standard
codec call, compares the pixels, floats, diffusion buffer and codec object, and keeps the original's
result. The factory runs the original, builds a second codec natively from the same description,
compares them, and deletes the native one. Fields no constructor writes are skipped (+0x7C, and
without a color key +0x24..+0x30 and the DXT alpha scale). The block codecs keep state between
calls, so check mode leaves them recompiled. Before the first codec call, a self-test checks every
standard decoder and encoder on generated rows. It covers random and edge values, even and odd
rows, and two slices, with and without the conversion, color key and diffusion flags. It also
builds each YUV and DXT codec on generated textures, once with the original functions and once with
the native ones. Each side decodes and encodes with three boxes (full, partial blocks, interior),
with and without a color key, then destroys the codec; the decoded floats and final texture bytes
must match. `=off` runs the originals. First check (2026-12-13): pixel codec self-test 0 of 64
differ, block codec self-test 0 of 42 runs differ, and over 2048 factory calls and every pixel codec
call in about 60 s matched. The game created A8R8G8B8, X8R8G8B8 and DXT4/5 codecs. In native mode
the game played through the same six songs, with menus and characters drawn normally, and ran the
DXT decode and encode natively.
Names (2026-12-14): 77 of the 79 are confirmed. The factory maps each codec vtable to an Xbox 360
D3DFMT code whose low six bits are the GPU texture format in ReXGlue's xenos/format.h (k_8_8_8_8,
k_5_6_5, k_DXT1 and so on), matching the name; R16G16B16 (36315220) is no GPU format but its pixels
are three 16-bit channels. A16L16 (vtable 82010418) stays probable: the factory never creates it.

XAPI (src/hooks/sf3_xapi.cpp, retail only, addresses in src/sites/retail/xapi_sites.h): 118 of the
132 functions at 82181000..82187000 are native. Most are thin layers over the kernel (CreateFileA,
ReadFile, WriteFile, waits, events, threads, XContent, XUser, physical memory): each builds the
kernel's structures at the same stack frame offsets as the original, calls the same import (or the
file system table at 825C0BB8), and maps the NTSTATUS with RtlNtStatusToDosError into the thread's
error (PCR+0x100 -> thread +0x160). Also native: the entry point xstart (process heap, thread
notifications, the PAL50 check, CRT init, argv, main, exit), XMemSet, XapiCompareStringA, the heap's
exception filters and __finally blocks, HeapSize/HeapDestroy, a little of the game's own code at the
start of the range (RichPresenceManager, audio modes, a 384x128 tile texture) and D3D device state
setters plus the predicated-tiling scissor writer at the end. Renamed from earlier guesses:
82182578 XGetLanguage (XCONFIG language with a region fallback), 82182FE0 XSetThreadProcessor,
821834A0 XapiThreadStartup (the start routine of every thread), 82183440 XapiInitProcess,
82182D40 XapiCreateThread, 82182DB0 BaseFormatObjectAttributes, 82181B10 XContentCreateEx.
The heap allocator itself is in sf3_heap.cpp (below); 82183C68, once labelled XapiFreeThreadStack,
is RtlpDestroyHeapSegment, and 82181530, once labelled XGetVideoMode_Wrapper, is game code
(Sf3VideoSettings_Update). Names (2026-12-14): documented XDK, Win32 and CRT functions are confirmed
when the body calls the matching import or does what the documentation says; the XGI senders match
the message ids in the ReXGlue SDK's XGI app; internal names (Xapi*, Base*, Rtlp*, exception filters)
are confirmed for their role and follow Windows naming. Still probable: the game code at the start,
XapiTileDescFromTexture, the wrappers of XAM imports Refresh (0x1D7) and XamGetExecutionId, and the
D3D device state setters at the end. `SF3_NATIVE_XAPI=check` runs the originals and, on the
first ReadFile, a self-test of the functions that only compute or write memory, both ways on
generated inputs; `=off` runs the originals. First check (2026-12-14): self-test 0 of 2973 runs
differ. In native mode the game booted through the intro to the title screen in the same time as
the originals (2 min 49 s to the title song), with 83 native functions called.

Heap allocator (src/hooks/sf3_heap.cpp, retail only, addresses in src/sites/retail/heap_sites.h):
the last 14 functions of the XAPI range, so all 132 are native now. It is the NT 5 RtlHeap cut down
for the Xbox 360: 16-byte block headers, 64 KB pages, 128 free lists (exact lists for sizes under
0x80 blocks with a bitmap at heap+0x160, list 0 sorted by size), segments that commit and
decommit 64 KB pages, a pool of uncommitted range records, and blocks above the virtual memory
threshold allocated from the kernel on their own. RtlCreateHeap, RtlDestroyHeap, HeapAlloc,
HeapFree and HeapReAlloc, plus RtlpCreateUnCommittedRange, RtlpInsertUnCommittedPages,
RtlpFindAndCommitPages, RtlpCoalesceFreeBlocks, RtlpInsertFreeBlock, RtlpGrowBlockInPlace,
RtlpInitializeHeapSegment, RtlpExtendHeap and RtlpDeCommitFreeBlock follow the recompiled code
line for line, quirks included: a free block whose neighbours do not point back at it stays
linked, RtlpGrowBlockInPlace adds freshly committed pages to the free total twice when it cannot use
them, and HeapReAlloc returns a block that is not busy unchanged. The native functions call each
other directly. `SF3_NATIVE_HEAP=check` runs the originals and, on the first HeapFree, a self-test
in memory of its own. Part one creates a heap in committed memory that never grows or decommits,
then runs random HeapAlloc, HeapFree and HeapReAlloc calls with the zero and in-place flags, twice
in both lock modes. Every call runs as the original and then as the native version from the same
bytes, and the whole 1.25 MB must match exactly. Part two runs two growable heaps, one per side,
with the same 2000 calls and small segment, decommit and big-block thresholds, so segments are
added, pages committed and decommitted, and big blocks allocated, shrunk and freed. After every
call the two heaps are compared word by word, with addresses rebased to (region, offset). Before
that, the test fills each block's whole capacity, because a stale pointer left in a block's tail
cannot be rebased. `=off` runs the originals. The test found one bug before it passed: the
remainder in RtlpGrowBlockInPlace's commit path is the block's own size plus the committed pages
(the original keeps it in a register), not the committed pages alone. First check (2026-12-14):
0 of about 7200 runs differ, with four seeds (SF3_HEAP_TEST_SEED); every native function ran in the
test. In native mode the game booted to the title and into a battle as with the originals.

Engine sound range (src/hooks/sf3_sound.cpp, retail only, addresses in
src/sites/retail/sound_sites.h): 84 of the 97 functions in 82206000..82209C00 are native. Despite
the name, the range also holds the animation tracks loaded from XML (time, transform, segment and
event keys; the transform track's interpolation is a vector lerp plus the quaternion slerp at
821C0C30), the XMV movie player wrappers, XAudio/X3DAudio start-up, the background music through
the XMP title playlist calls, WAV loading with a RIFF chunk finder, one-shot sound voices, and a
two-voice wave bank streamer ('WBND' files, a 0x2B800-byte ring per voice at 825E8B40, a reader
thread and a voice thread fed by XAudio packet callbacks). Two quirks of the original are kept:
NextPacketOrSilence and PacketDone return without leaving the bank's lock when the voice holds a
whole entry (no caller reaches them then). The 13 left recompiled are vector growth, exception
throwing and its unwind funclets, CRT error reporting and a static initializer: they only run on
errors or once at start-up. `SF3_NATIVE_SOUND=off` runs the originals; `=check` runs them with a
self-test on the first Sf3Audio_Initialize: 22 functions without outside effects (RIFF and WAV
parsing, the wave bank getters and packet bookkeeping, vector erase and push_back, the
constructors, segment evaluation and the transform interpolation with its VMX lerp and slerp) run
as the original and natively on the same random bytes in a 256 KB region, which must match along
with r3 (seed SF3_SOUND_TEST_SEED). The test found one bug: NextPacketOrSilence handed off to
NextPacket with the registers that leaving the lock had overwritten. Check (2026-12-14): 0 of 5900
cases differ with each of three seeds. In native mode 53 of the 84 natives ran in a session that
booted to the title, played and changed songs, and reached a battle in about 70 s; the shutdown
SIGABRT is the usual one. The XAudio, XMP, XMV, file and thread functions are not in the test;
their names rest on the imports they call.

Native sound effect and voice output (src/hooks/sf3_sfx.cpp, 2026-12-18). The engine plays every sound effect
and voice line as a whole 16-bit PCM WAV on its own XAudio source voice: Sf3Wave_CreateVoice
submits the whole wave once, without loops, with an output map that sends channel 0 (only) to all
six speakers at 1.0; Sf3Voice_Play/Stop/Update/SetVolume/Release drive it. These functions now hand
the samples to a native mixer that plays them through SDL3 beside the music and give the engine a
handle (0x00F5xxxx, where no guest object is) in place of the voice; each function sends real
XAudio voices on as before. Formats other than 16-bit PCM keep XAudio. Levels: ReXGlue reports a
5.1 device here (XAudioGetSpeakerConfig) and hands PipeWire six channels, which folds them to stereo
without normalising (front + 0.707 centre + 0.707 rear), so an effect is heard at about 2.414 times
its speaker level; the mixer keeps that, with apu.gain and apu.mute (not apu.mute_unfocused).
`SF3_SFX_OUTPUT=xaudio` keeps the XAudio voices. Since the movie audio (below), no sound of the game goes
through XAudio, and XAudio is not connected to the audio driver at all (below). `SF3_SFX_PROBE=1` logs every 2 s the
peak of each kind of voice (effects, voice lines, movie) before the gain and the fold.
- Wave bank voices (voice lines from MEDIA\Voice\VoiceBank.xwb, PCM 8- or 16-bit, 22,050 or
  48,000 Hz) are native too. Sf3WaveBankVoice_Setup makes a native streaming voice from the entry's
  format; Start, Finish (flush, stop), the bank's destructor and Sf3SourceVoice_Release route on the
  handle. The packets (2 KB from the ring, or a whole entry) are copied on submit; the XAudio packet
  callback (822077A0) is not used. Instead the voice thread waits at most 5 ms (not forever) and,
  for each packet the mixer has played, does the callback's work itself: a packet without context
  marks the whole entry as played, and while the voice plays (state 1) the slot is serviced as a
  wake of its event would be. So all guest code stays on the game's own thread. XAudio sends a
  voice without an output map to the front pair only (mono on both at 1.0, as measured: a voice
  line peaked at 0.600 through XAudio and natively), so the fold does not raise voice lines; the
  mixer keeps a front bus and an effects-only bus for centre and rears and folds them as PipeWire
  does.
- Check (2026-12-18): boot, title, a new game's opening and first battle to victory (147 actions).
  Voice lines after New Game and the victory voice played natively at 0.586 to 0.600, the levels
  XAudio gave the same lines; the XAudio mix carried only the intro movie. No crash.
- Check (2026-12-18), with an SDL tap preloaded: at the title the cursor sounds (a 22,050 Hz one-shot)
  reach SDL through the new stereo stream and no longer through the XAudio mix; a new game's first
  battle had effects in 39 of 120 two-second windows and none in the XAudio mix, and was won in
  96 actions with no crash.
- Missing effects, traced the same day: with XAudio output the effects were in the game's mix with
  no NaN frames, and reached SDL on all six channels at the expected level (0.497 for the cursor).
  Nothing lost them in this build. The likely cause of the losses heard on 2026-12-17: those were
  check-mode runs of the movement grid, whose self-test then overwrote heap block headers (fixed in
  1950cf3). Not confirmed by ear yet.
- Movie audio (src/hooks/sf3_xaudio.cpp). The XMV player's audio renderer (82416598..824169C0) is the
  last user of XAudio; its functions are generated or recompiled, so the hooks sit on XAudio's
  source voice API (823F0C48..823F11B8): a voice whose packet callback is the renderer's (824164E8)
  is made native, every call on a native handle goes to the mixer, and other voices go to XAudio.
  The renderer creates each voice as 16-bit 44.1 kHz stereo and then calls 823F0D70, which is
  SetFormat (type 0 float, 1 16-bit, 2 8-bit; channels; rate): the first intro movie is float at
  48 kHz. Its packets are filled by the decoder after they are submitted, so streaming voices read
  their packets from guest memory as they play (a copy on submit got silence). GetPosition (samples
  played, the movie's clock), Discontinuity (stop once drained), Flush, AddRef/Release (counted)
  and GetState are native. The packet callback runs game code (it frees the slot and may call the
  player back), so it runs on XAudio's thread as before: the hook on 823F9188, XAudio's wrapper
  that hands each frame to the kernel (~187 a second), first calls the callbacks of the packets
  played since. (8235A5D0, tried first, runs only 64 times at start-up.) The generator now
  declares 823F0C48 and 823F0D70 instead of stubbing them, so 82416778 and 82416808 are no longer
  in its self-test.
- XAudio disconnected (2026-12-18). 823F8FA0 registers XAudio's render client with the kernel
  (XAudioRegisterRenderDriverClient, unregister when the callback is 0); in native mode the hook
  skips the registration and leaves the client word (+24) 0, so the unregister skips it too. The
  driver never asks for frames and XAudio's mixing threads (82353DC8, 82353E90) stay asleep; its
  objects are still made and counted. A voice that still goes to XAudio logs a warning once ("will
  be silent"); none was seen. ReXGlue's own output is closed as well: Sf3App::GetRequirements
  clears needs.audio, so the APU module selects no driver and opens no device (apu.driver=none is
  refused in 0.14: "no audio driver is available" while needs.audio is set), and OnTitleLaunch
  initialises SDL's audio, which ReXGlue's SDL3 driver used to do. Only the native stereo stream
  and the music stream remain.
- The packet callbacks then needed a thread: the player cannot run them itself, since its submit
  (82416850) returns "pending" without calling XAudio while 16 packets are queued, and running
  them from the voice calls stalled the first movie after two seconds. They run on "sf3 movie
  audio callbacks", a ReXGlue host worker KernelThread (like ReXGlue's own audio worker, so it has
  a guest stack, PCR and thread state) started with the first movie voice, woken by the mixer
  through a condition variable when a packet with a callback has finished. A flush drops the
  callbacks not yet run for that voice: the renderer's stop path flushes, waits for GetState to
  say stopped, and then zeroes its own queued count, which a late callback would take below 0.
- Check (2026-12-18): the intro movies peaked natively at exactly XAudio's levels (1.000/1.000
  twice, 0.713/0.528, 0.750/0.805, then 0.944, ...), and the XAudio mix was silent.

Native movie video and audio (src/hooks/sf3_movie.cpp, 2026-12-18). The movies are ASF files
(360Resource/MOVIE/*.wmv: WMV3 Main 1280x720 29.97 fps with WMA Pro 48 kHz stereo; one logo, the
title animation, is WMV2 with WMA v2 44.1 kHz), and FFmpeg now decodes their video and audio. FFmpeg is bundled
(cmake/sf3_ffmpeg.cmake, THIRD_PARTY.md): the build downloads the 8.0.1 release (SHA-256 pinned,
GPG signature checked when it was pinned), configures it with only the ASF demuxer and the WMV1/2/3,
VC-1, WMA Pro and WMA v2 decoders (LGPL, no programs, devices, filters or scalers; without nasm
the x86 assembly is off) and links it statically, about two minutes on the first build. Nothing
needs installing; SF3_SYSTEM_FFMPEG=ON uses the system's libraries through pkg-config instead,
SF3_FFMPEG_TARBALL=path builds from a local tarball (offline), and Windows needs the system
option for now (FFmpeg's configure wants a POSIX shell). With the C-only decoders the story
movie 2004900 kept pace with its timestamps (frame 451 at 18.95 s of movie, 18.8 s of wall time). The XDK's XMV player is kept: its worker thread demuxes,
runs the codec's frame-header parsing and hands frames to the renderers, so timing, drawing and
the movie audio (sf3_xaudio.cpp) are unchanged.
- Player: created by 82414E28(device, params, out) (82415500 from a file: params +0 = 1, +0x20
  path; 82415550 from memory: +0 = 3, +0x20 data, +0x24 size; the four logos are in memory),
  vtable 8205FDE8, RenderNextFrame 82422640 -> vtable+76 824249A0, release 824146C8.
- Video renderer: 824170D8 copies the current decoded frame (the sample at +44; a pool of five
  tight I420 buffers of 0x151808 bytes) row by row into one of three texture sets (+368 queued,
  +372 ring index) and draws it: SetTexture 82197708 on stages 0..2 (linear k_8 planes, Y
  1280x720 pitch 1280, U and V 640x360 pitch 768), shaders from +60/+68/+72/+76, draw 82188768.
- Decoder thread: 82423618 > 82423EA8 > 82417910 > 8241F360 > 8241C738 (loop) > 82426830 >
  82428378 > 824281B0 > 82456638 (the codec wrapper's DecodeData: 82466FE8 > 82466BC8 > 824633C8
  frame decode > 82499898 macroblock decode, which spreads its passes over the codec's threads,
  then loop filter) and 82456698 (GetOutput: 82466DB0 copies the picture into the I420 buffer
  with the codec's memcpy 824CF798; the output time it reports is always 0).
- The hooks: 82414E28 opens the same movie in FFmpeg (through the title's file system, so the
  disc image works, or from guest memory) and decodes ahead on FFmpeg's threads, six pictures at
  most. 82456698 runs as before and then the next FFmpeg picture overwrites the buffer: the codec
  puts out every frame once in display order, as FFmpeg does, so they are matched by order.
  82499898 returns at once while a native movie plays (a test with it skipped and no FFmpeg
  showed the player times and ends every movie as before, with garbage pictures). The release
  stops the decoder. A movie FFmpeg cannot open keeps the guest decoder; SF3_MOVIE_DECODE=guest
  keeps it for all, SF3_MOVIE_PROBE=1 logs the matching every 150 frames.
- Check (2026-12-18): the four intro movies and the opening (as the title's attract loop, 1201
  frames at 40.04 s, real time) decoded natively with a picture for every output; screenshots
  of the logos, the title animation and the opening are clean. (Correction: the opening
  2004800 ending about 3 s in at boot was a Start press from the test script start.sh, which
  presses Return 2 s after the movie opens. Without input it plays all 48.9 s and the attract
  movie OP.wmv follows. The skip check is 8217E238: any of the four pads with A or Start
  (wButtons & 0x1010) closes the movie, from the title's state machine 82159620.)
  A New Game then played the story movies 2004900 and 2005000 natively (skipped with A) and
  reached the first battle's briefing without a crash. CPU during the logos: 83% of a core
  natively, 92% with the guest decoder.
- Audio: the guest WMA Pro/WMA v2 decoder runs on the player's audio worker (8243E1B8 ... >
  82430C38 > 82454B08 > 824439C0 get-PCM > 8245C688), whose PCM goes through an intermediate
  buffer, so its samples are replaced where they reach the movie voice: SubmitPacket 823F0DC8
  (sf3_xaudio.cpp, which tracks each movie voice's format) calls sf3::movie::ReplaceAudio, which
  overwrites the packet with the next FFmpeg samples (a second reader of the movie decodes the
  audio ahead, two seconds at most), as big-endian float or 16-bit, clipped to [-1, 1] as the
  game's decoder clips (FFmpeg's WMA Pro overshoots to 1.06 at times). With SF3_MOVIE_PROBE=1
  each packet is compared with the guest's samples first: identical (largest difference 0) on the
  four logos, the opening and the story movies 2004900 and 2005000, and in step to the end. The
  guest decoder still runs (its packet and timing bookkeeping), a small cost next to the video.
- How it was found: an in-process ITIMER_PROF sampler with backtrace() (symbolise with nm, adding
  0x1000 to the offset in the r-xp mapping), a chained SIGSEGV handler catching the first write
  to pages ReXGlue write-watches (texture planes) or that the probe write-protects itself (the
  decoded buffers), and guest LR logging in the memcpy hooks.

Battle profile and the GPU wait (src/hooks/sf3_present.cpp, 2026-12-18).
- Profile: 120 s of the first battle on a RelWithDebInfo build (the Debug build's -O0 code and
  debug ReXGlue libraries would skew it), with the ITIMER_PROF sampler started and stopped by
  trigger files (sampler kept in the scratchpad, not in the tree). About 1.2 cores busy: the game
  thread 88% of all samples, the GPU command thread 5%, everything else 6%. On the game thread
  about 84% is the per-frame wait for the GPU: the present 821A3720 (which ends in VdSwap) blocks
  on a fence, Direct3D's BlockOnFence 82193520 -> 821920C0 (start) and 821921D0 (one check: 32
  db16cyc, then the device's read pointer at +10896 against the fence, a 5 s hang timeout via
  821A2230) in a loop, with GetCurrentThreadId 82181678 and the gpr save/restore helpers. The
  game's own work (battle logic, AI, building the frame) is about 5%, and no other game function
  reaches 2%: converting game code would not make battles faster.
- Frame rate (SF3_FRAME_STATS=1, timed at 821AA610, which only the present calls; 821A3720 itself
  is a leaf-test stub): menus and the battle briefing run at the game's 30 fps target (33.3 ms
  frames), the first battle at about 23 fps, frames alternating between 33 and 50 ms (two and
  three 60 Hz refreshes), the same with the spin and the sleep.
- Why battles are below 30 fps (2026-12-18): the host GPU is saturated. The game waits about
  31 ms of each 38 ms battle frame on the fence (SF3_FRAME_STATS now logs the time from 821920C0
  to 821920F0), and the Intel HD Graphics 630 (Kaby Lake GT2, i915) is 100% busy at its top clock
  (1100 MHz) the whole time, measured from i915's RC6 idle counter (/sys/class/drm/card1/power/
  rc6_residency_ms; 17% busy at 350 MHz on the idle desktop). Even the title screen and the
  story movies keep it 100% busy, with about 23-25 ms of GPU wait a frame, so most of the cost is
  per frame, not per scene: the Xenos emulation's own passes (EDRAM render targets, resolves,
  format conversion) or the game's full-screen effects. Ruled out: the render target path
  (gpu.vulkan.render_target_path=fbo is the default and measures the same), the present mode
  (FIFO via gpu.vulkan.allow_present_mode_mailbox=false and allow_present_mode_immediate=false
  changes nothing), the draw resolution scale (already 1), the CPU, and ReXGlue's GPU command
  thread (5% busy). The 33/50 ms alternation is the guest's 60 Hz vblank: a frame that misses
  its slot waits a whole extra refresh. Next step would be a frame capture (RenderDoc) to see
  which passes cost the most. Mesa's VK_LAYER_MESA_overlay crashes inside the layer with ReXGlue,
  so it cannot log per-frame GPU times.
- RenderDoc capture of a battle frame (2026-12-18; RenderDoc 1.47 from renderdoc.org, signature
  checked, run from the scratchpad with its layer registered only for the game's process through
  VK_ADD_IMPLICIT_LAYER_PATH and ENABLE_VULKAN_RENDERDOC_CAPTURE=1; a temporary probe called
  RENDERDOC_API TriggerMultiFrameCapture when a trigger file appeared; analysed with
  qrenderdoc --python and EventGPUDuration, which overstates small draws, so as proportions):
  850 actions, about 537 draws. Roughly half the GPU time is the scene geometry, and the scene is
  drawn four times: the game renders it with 4x MSAA, which at 1280x720 does not fit the 10 MB
  EDRAM, so it uses predicated tiling in four 320-pixel-wide strips (host render target 320x2048
  4x MSAA with D24S8; viewport 1280x720 offset by -320 per strip, scissor 320x720), and every scene
  draw repeats per strip, with a resolve per strip. A full-screen post effect (pipeline 493, 26
  texture reads per pixel at 1280x720, from a 1280x720 copy of the scene) takes about 8.8 ms by
  itself (10-12%), followed by a 320x180 pass with 32 reads and a 1280x720 combine with a 160x90
  input (likely blur or glow). ReXGlue's own work is about a quarter: about 170 draws with an
  8192x8192 viewport and a 1280x720 scissor (pipeline 500; host render target copies), the
  "Resolve Copy Fast/Full" compute passes, and buffer copies.
- Rendering battles without MSAA (sf3_render.cpp, setting sf3.battle_msaa, off by default; on
  restores the game's 4x MSAA): the game takes its render-target mode from a table at 8201AF48 (5 entries of 80 bytes: width,
  height, tile count, D3DMULTISAMPLE type, 4 tile rectangles); 821E36C0(object, mode) builds the
  EDRAM surfaces from it and 821E39E8 calls BeginTiling (8218A3B8) with its tiles each frame.
  Battles use mode 3 (4 strips, 4x). With the setting off the hook rewrites a 1280x720 entry to
  one full-screen tile without multisampling before the game sets it (the table is in .rdata, so
  it is made writable for the write with GuestMemory::Protect, then read-only again). Same still
  battle view (the conditions screen over the 3D scene), one copy of the game at a time: 21.8 fps
  (GPU wait 39 ms a frame) with MSAA, 26.5 fps (32 ms) without; the GPU is still 100% busy. The
  picture showed no missing strips or seams; a whole battle was won with it off, no crash.
  Measuring note: battle_go.sh leaves its game running, and a second copy shares the GPU (an
  earlier "no gain" reading came from two copies), so check pgrep -x sf3_retail before each run.
- So the remaining levers are: render the scene without MSAA (one strip instead of four, no tile resolves;
  needs the game's present parameters or tiling setup found and patched, and FXAA could be added
  back with gpu.xenos.swap_post_effect), a cheaper or optional post effect, or a faster GPU.
- The change: after 64 back-to-back checks a wait sleeps 100 us before each further check (the
  game's check runs unchanged, so the hang timeout stays). CPU in battle went from 113-131% of a
  core to 31-65%, with the same frame times, and the first battle was won (95 actions, battle
  driver) without a crash. SF3_GPU_WAIT=spin restores the spin.

## Battle stage and battle UI (2026-12-22)

820E0010..820F2F88: the stage object that owns a battle (loading, per-frame update, drawing, the cursor)
and everything drawn over the field. All 463 functions are named in `labels/retail_labels.tsv` and native:
the short ones by leafgen, the other 174 by hand in `src/hooks/sf3_battleui_*.cpp` (`stage`: 820E0010..,
`boards`: 820E5610.., `menus`: 820E9F00.., `numbers`: 820EE600..). Offsets below are hex.

### Checking against the originals

- `SF3_NATIVE_BATTLEUI=off` runs only the originals; `=check` compares every call. These functions call
  other code and draw, so an original can't simply be run a second time. Instead the native version runs for
  real while its `Env` records every load, store and call; then a **traced copy** of the original runs with the
  calls answered from that record (their results and the memory they changed) and must make the same calls in
  the same order with the same arguments, the same stores between them, and the same result.
- The traced copies are made at build time from the recompiled code by `tools/refgen.py`
  (`generated/retail/sf3_battleui_ref.inc`, never committed). Without that file check mode is not available
  and everything else works as usual.
- `SF3_BATTLEUI_NOTES=1` also logs argument registers that the original set and the native call did not
  pass. Most are leftovers; one that the callee really reads is a missing argument.
- Rules for writing one: `Frame` with the original's stack size (buffers then have the same addresses);
  arguments through `g.Call(fn::Name, ...)`, where a float takes the next f register and also uses up an r
  one; `fmadds` is `float(std::fma(...))` on doubles.
- `src/sites/retail/battleui_*_sites.h` lists the native functions, `battleui_calls.h` the ones they call.

### BattleStage ([825E1FC4], 0xA0 bytes, vtable 82002044)

- Made by BattleStage_CreateInstance 820E1778; the vtable has dtor, Load, Update, Draw, Draw2D, DestroyInstance.
- Members: +0C battle state (units +9FC, count +9F4), +10 the terrain in use (+14 the map's, +18
  ICON\ETC\IMPULSE.MAP), +1C scene (.SCN), +20 tile highlight, +24 move grid, +28 target marker, +2C cursor,
  +30 map objects, +3C unit list, +44 map layout (.MLF), +50 map events, +58 unit table, +5C item drops
  (RANDITEM\%d.RIT), +78 boost points, +80 camera, +84 battle UI, +8C which units have bars over them, +98 a
  time-scale track.
- Loading, in LoadAll 820E3570: LoadCpn (actors, events), LoadMlf (layout, boost points), LoadMap, InitView,
  LoadUnits, LoadUiAndSounds, PreloadEffects, PlaceUnits (a random tile in each actor's area),
  ClearObjectTileFlags, StartBattle.
- Each frame: dt is doubled while RT is held and scaled by the time-scale track; then the camera, objects,
  effects, BSBattleFlow_Update, boost points and the UI.
- Cursor (+2C): +0 position, +2C the tile, +50/+60/+70 the slide to the middle of a tile. Cursor_MoveBy tries
  the whole step, then each axis alone, so it slides along walls.
- Terrain: +0 rows, +4 columns, +8/+C/+10 tile size x, z and height step, +14/+18 corner, +24 two bytes a tile
  (kind, height), 40 to a row. Terrain_ParseMap reads the text file.

### BattleUI ([battle+84], 0x289C bytes, vtable 82002428)

- +4 is the mode that Tick and Draw switch on: 0 HUD and overlay, 1 wheel and menus, 2 cursor panel, 3 the
  running battle state's own drawing and the notice, 4 fight banner, 5 rank board, 6 overlay and notice.
- +18 notice window, +48 "fight" banner, +7C the panels, +1FBC cursor panel (Cursor.uia), +23D0 the overlay,
  +275C rank board, +288C the cut-in textures.
- Panels, by offset in the UI: +94 action order (UHBoard), +26C turn bar, +304 status panel, +624 target panel
  with the three chances, +76C two rolling counters, +8FC dragon gauge and pips, +1A74 command wheel, +1B5C
  skill menu, +1F48 skill name banner, +1F58 ability menu.
- UHBoard_SetOrder compares the new order with the one shown and plays a slot's animation only where the unit
  changed: next turn, one unit gone, several gone, or units added are four separate cases.
- Command wheel: six slots of 0x1C from +28 (A, B, Y, X, LB, RB): +0 kind bits (1 text, 2 icon, 4 count, 8
  face), +4 enabled, +8 text. `sf3_battleqol.cpp` and `tools/battle_driver.py` read these.
- Skill menu: +0 row (8..10 the unit's own skills, 11..13 those of its equipment), +68 state (0 shut, 1 opening,
  2 open, 3 closing), +6C the description, which four other screens also use.
- Rank board: state 0 the "stage clear" animation, 1 the statistics counting up, 2 the rewards; A skips the
  count. The rank letter is ICON\RANK\rank_<d c b a s>.

### Over the units

- 64 billboards (0x1B0 bytes) are handed out by BillboardManager_Get: +40 unit, +48 HP bar, hit counter and
  floating numbers. One layout serves them all (825E1FD8..825E2004). A billboard follows its unit's attach node
  by ten times dt of the way each frame, five units above it.
- Floating numbers: {type, value, flag}: 1 damage (below zero drawn as a gain), 2..5 gains, 6 experience, 7..13
  words. They start one after another with a set gap, swell for a tenth of their time, rise for half of it and
  fade in the second half.
- UiDrawList_Draw sorts billboards and numbers by layer and depth with qsort and scales each one by its
  distance from the camera.

### Tests (2026-12-23)

- Check mode, one whole battle to victory and out to the map (322 actions): 11.5 million calls, no
  differences. A second battle without an end: 13.8 million, no differences. The test script wrote the
  enemies' HP to 1 and healed the party to get there. The dragon gauge only shows with six units and the unit
  E9, so a third run forced it: no differences.
- Differences found on the way and fixed: a tiny number in an unused fourth component (the vector
  instructions round it to zero), and an argument that the original saves in its caller's frame.
- 165 of the 174 ran under the check. These 9 never did, so only reading vouches for them:
  AbilityMenu_DrawList, AbilityMenu_SelectFirstUsable, AbilityMenu_UpdateTransition (the target picker's
  ability list), BillboardManager_SnapAll, TargetInfo_DrawUnit, ProjNumber_Update, ProjSprite_Update,
  ProjCounter_Update and ProjCounter_Draw (none of these three kinds of object was made in the tests).
- Native, without the check: four battles of 25 to 40 minutes, no crash; one was won, through the rank
  board, and stopped in the dialogue after it. Leaving the battle (the stage's and UI's teardown) ran only
  in check mode, where the native code also runs for real.
- None were left as recompiled code.

## Saves (2026-12-18)

- ReXGlue keeps saves under app.user_root, by default {app.root}/user, the executable's folder,
  so each build (Debug, RelWithDebInfo, Release) had its own saves and a new build seemed to have
  lost them. main.cpp now sets app.user_root at the title layer to $XDG_DATA_HOME/sf3-recomp/user
  (~/.local/share/sf3-recomp/user); the launcher's "Saves folder", the config file and
  --app.user_root still override it. The shader cache follows it (app.cache_root).
- sf3_saves.cpp: on the first start with that folder and no save of title 415407D3 in it, the
  newest saves found in the executable's own user folder or a sibling build's are copied in
  (through a .partial folder renamed into place; copied-from.txt says from where). The old folder
  is not changed. Tested: a byte-identical copy, the game offers Continue and lists the save.
- Before each XContentCreate of a saved game (content type 1) with a disposition that can write
  (not 3, open existing), the saves are copied to <user>/backups/<time>, unless the newest backup
  matches; the 5 newest are kept. The game writes savegame.txt in place, so this is what protects
  against a damaged save. Tested with a New Game in a test folder: first save (nothing to back up),
  second save over it, backup holds the first version.
- The file (2026-12-21): Save_Update (82167280) copies the progress block, [GlobalManager+0xC4]+4
  (GlobalManager is 825E16E0), 14232 bytes, sets its play time and writes it through
  Storage_WriteFile (82180960) as save:\savegame.txt; the file is 14336 bytes, the rest stack
  leftovers, with no checksum, so an edited file loads. The block is 27520 bytes (Progress_Ctor
  820CA848); +0..+3 are not saved, +4..+379F are the file, the rest is runtime (Progress_ClearRuntime
  820CA920). The live block can be dumped through the state folder's peek and compared before and
  after an event to find a field. The full layout is in "Save file format" below.
- The game's first save prompt is after the second battle (the first battle leads straight into
  the second). Test runs pass --app.user_root=<scratch folder> so they never use the shared one.

## Save file format (2026-12-21)

savegame.txt is the progress block from +4: file offset = block offset - 4. Big-endian. Read from
the block's accessors (labels Progress_*, 820CA848-820CB1D0, and the Game_* wrappers before them
that fetch [GlobalManager+C4]) and checked against saves before and after a won mission (POW
Rescue) and three item pickups (Hunt in the Forest 1).

| File | Block | What |
|---|---|---|
| 0x0, 0x1 | +4, +5 | two s8 scales, each kept in 1..50 (Progress_AddScaleA/B); a new game sets 25 and 1. Scale_Cell turns the pair into a cell 1..25 of a 5x5 grid |
| 0x2, 0x4 | +6, +8 | u16s; both went up by 1 when a mission was won |
| 0x8 | +C | s32 kept in 0..99999 (Progress_AddCounterC) |
| 0xC | +10 | u32 play time (Save_Update stamps it; Progress_Reset keeps it) |
| 0x10..0x2F | +14..+33 | stats the battle code writes (82116738: u16 +14/+16/+18, u32 +1C/+20/+24); 0x29 is the month |
| 0x30 | +34 | ten 6-byte army entries: u16 flag (Progress_ArmyFlag), u16 1..100 (ArmyValueA), u16 0..100 (ArmyValueB) |
| 0x6C | +70 | ten bytes 1..10, one per army (1..10 in every save seen) |
| 0x76 | +7A | 360 bytes, all zero in every save seen |
| 0x1E0 | +1E4 | the mission list's saved part (Missions_StoreToProgress / Missions_LoadFromProgress): 0x273 the mission count, 0x274 the jobs count, 0x278 the missions, 8 bytes each: u32 mission id (1500020, 1500030, ... 1540320; 178 of them), u8 0xFF, u8 state (0 → 2 once done), u8, u8 |
| 0x8B8 | +8BC | the jobs on offer: {u32 mission id, u32 3}, as many as 0x274 (6 after POW Rescue: 1511050, 1511040, 1511720, ...) |
| 0xEF8 | +EFC | three bytes (Progress_SetEFC: +EFC 0..3, +EFD, +EFE) |
| 0xEFC | +F00 | up to 100 {u32 id, u32 value} entries, ids 1800010, 1800020, ... (Progress_FindEntry/AddEntry; count from [[GlobalManager+F4]+C]); value bit 31 is a flag |
| 0x121C | +1220 | u32 event count (283), then the events (Events_StoreToProgress): a u16 each, first byte id%1000, second byte (id/1000)<<4 plus the event's state in the low nibble (0x10 → 0x11 when it has happened) |
| 0x1478 | +147C | u16 (Game wrappers 820C8B78/820C8BA0); Progress_ApplyLoaded checks it for 2 |
| 0x147A | +147E | u16; 0 after Progress_Reset without records |
| 0x147C | +1480 | u32 money, at most 999999 (Progress_AddMoney). Correction: the earlier "u16 money at 0x147E" is the low half of this |
| 0x1480 | +1484 | u32 bitmask, bits 1..25: the grid cells the two scales have reached (Progress_MarkScaleCell) |
| 0x1484..0x14A3 | +1488..+14A7 | best records of the stats at +14..+30 (Progress_UpdateRecords) |
| 0x14A4 | +14A8 | 840 item slots, 2 bytes each (Progress_ItemSlotAt), indexed by the item's place in the item table ([GlobalManager+84]): first byte the count 0..99, second byte flags; ItemCounts_Add sets 0x40 when an item is added, so a picked-up item reads 01 40 |
| 0x1B58 | +1B5C | eight u32s (Progress_WordAt) |
| 0x1B78 | +1B7C | 120 character records of 0x3C bytes (Progress_CharRecordAt), the "record" in sf3_rules.cpp: +0 level, +1 nation (bit 7: left the player's army), +2 points to spend, +3 weapon element, +4 exp, +8 points spent on each attribute, +10 equipment ids (13xxxxx), +38 character id. The file ends at 0x3798 |

Runtime, not saved: +6B60 a count and +6B62 up to four u16s (Progress_PushPending), cleared by
Progress_ClearPending.

## Native renderer inventory (2026-12-18)

- Shaders: the game draws through 7 compiled D3DX effects on the disc (360ResourceEN/):
  Basic (24 shaders), BasicEffect (19), BasicOccluder (11), BasicWorld (12), Particle (3),
  PostProcess (32: blur, bright pass, haze), Shadow (7). 108 in all (correction in step 3: these
  count the effects' shader references; the files hold 45 distinct shaders), every one Xenos microcode
  (0x102A1100/0x102A1101 containers), none D3D9 bytecode; constant tables say vs_3_0/ps_3_0,
  compiler 2.0.6995.0. The executable also links the whole XGraphics HLSL compiler and assembler
  (8219xxxx-8226xxxx, "Microsoft (R) Xbox 360 Shader Assembler"), plus D3DX's effect compiler
  (82555148 ID3DXEffectCompiler), but the shipped effects are already compiled.
- D3D calls: 99 functions of the D3D library (82186B60-821B0000) are called from outside it, by
  145 functions. Most callers are the D3DX effect framework (82530000-82550000, 66 functions,
  ID3DXEffect: applying passes, states and constants) and the XGraphics shader-state system
  (822E0000-822F0000, 23); the game's own code (820C0000-82170000 and 82410000-82420000) calls
  D3D directly from about 45 functions. Few are named yet (D3DResource_Release 82194B68,
  BeginTiling 8218A3B8, WriteTiledScissor 82186B70, the 2948/293C/2E4C/2E48 register setters).
- A battle frame is about 850 GPU actions and 537 draws (RenderDoc, above).
- Reference: UnleashedRecomp (on this machine, ~/xbox-recomp/UnleashedRecomp) replaces the Xenos
  emulation with about 42 hooked D3D functions (gpu/video.cpp); its XenosRecomp and plume
  submodules are not fetched here. UnleashedRecomp is GPL-3.0.

## Native renderer step 2: the D3D API (2026-12-18)

- Counting: SF3_D3D_COUNT=1 (sf3_d3dcount.cpp) counts every call into 82186B60-82270000: the leaf
  hooks count themselves (one check of a constant bool when off), and every other function there
  without a hook gets a counting hook (sf3_d3dcount_all.inc, generated: the functions of the range
  with no REX_HOOK_RAW, leaf or other hook). Every 10 s the log lists calls per frame and the
  arguments of the first 3 calls. The draw functions are at 82225xxx, past the device functions,
  so the range runs to the end of XGraphics.
- The device is at 40001A00 and is every function's first argument. Its layout as far as read:
  +0/+8/+16/+24/+32 dirty masks, +1920 the 256 VS float constants, +6016 the 256 PS ones,
  +2528*4 the bool constants, +(48+n)*24 the 32 texture/vertex fetch constants (6 dwords each),
  +11820 vertex declaration, +12436 index buffer, +12648 viewport, +12676 scissor, +12692 pixel
  shader, +12696 vertex shader, +12756 tile rects, +(3115+n)*4 stream buffers.
- Named (labels/retail_labels.tsv, "claude", with the evidence), calls per frame on the title
  menu, the Headquarters screen (from a test save) and the first battle's conditions screen over
  the 3D scene, battle MSAA off:

| Function | Address | Title menu | Headquarters | Battle |
|---|---|---:|---:|---:|
| D3DDevice_SetVertexShaderConstantF | 8218CD40 | 13 | 107 | 397 |
| D3DDevice_ReserveCommandSpace | 82192EC8 | 42 | 207 | 166 |
| D3DDevice_SetTexture | 82197708 | 22 | 138 | 127 |
| D3DDevice_SetPixelShader | 8218D3C0 | 18 | 111 | 120 |
| D3DDevice_SetVertexDeclaration | 8218D5D8 | 18 | 111 | 120 |
| D3DDevice_SetVertexShader | 8218D0C0 | 17 | 110 | 119 |
| D3DDevice_SetShaderConstantB | 8218CF00 | 7 | 77 | 66 |
| D3DDevice_SetPixelShaderConstantF | 8218CE20 | 15 | 84 | 27 |
| D3DDevice_SetSamplerFilterA | 82188768 | 15 | 38 | 43 |
| D3DDevice_SetSamplerFilterB | 82188910 | 10 | 33 | 38 |
| D3DDevice_BeginIndexedVertices | 82225928 | 0 | ? | 65 |
| D3DDevice_DrawIndexedVerticesUP | 82225E48 | 0 | ? | 65 |
| D3DDevice_SetStreamSource | 821892D8 | 9 | 9 | 48 |
| D3DDevice_DrawIndexedVertices | 822262D8 | 0 | ? | 53 |
| D3DDevice_SetScissorRect | 82189190 | 26 | 26 | 26 |
| D3DDevice_SetViewportF | 82189870 | 24 | 24 | 24 |
| D3DDevice_SetViewport | 82189AD8 | 23 | 23 | 23 |
| D3DVertexBuffer_Lock | 82194D00 | 0 | 38 | 1 |
| D3DVertexBuffer_Unlock | 82194D50 | 0 | 38 | 1 |
| D3DDevice_SetIndices | 82189480 | 0 | 0 | 38 |
| D3DDevice_Resolve | 821A0BE8 | 12 | 12 | 12 |
| D3DDevice_DrawVertices | 82225EE8 | 10 | ? | 10 |
| D3DDevice_BeginVertices | 82225438 | 1 | ? | 5 |
| D3DDevice_SetRenderTarget_Impl | 82189C08 | 2 | 2 | 2 |
| D3DDevice_SetDepthStencilSurface | 82189F68 | 2 | 2 | 2 |
| D3DDevice_SetRenderTarget | 8218A240 | 2 | 2 | 2 |
| D3DDevice_ClearF | 8219FC08 | 2 | 2 | 2 |
| D3DDevice_EndVertices | 822258D0 | 1 | ? | 4 |
| D3DDevice_BlockOnFence | 82193520 | 1 | 1 | 2 |
| D3DDevice_BeginTiling | 8218A3B8 | 1 | 1 | 1 |
| D3DDevice_EndTiling | 8219CB48 | 1 | 1 | 1 |
| D3DDevice_Present | 821A3720 | 1 | 1 | 1 |
| D3DDevice_InsertCallback | 82193F10 | 0 | 0 | 1 |
| D3DDevice_DrawVerticesUP | 822258E0 | 1 | ? | 1 |

- About 133 draws a battle frame: 65 DrawIndexedVerticesUP (inline vertices and indices: sprites,
  effects), 53 DrawIndexedVertices (meshes), 10 DrawVertices, 5 BeginVertices/EndVertices.
- Draw counts on the title menu come from a second run (2026-12-19); the first menu and
  Headquarters runs predate widening the counted range to 82270000, so their draw columns read 0
  for that reason only ("?" = not re-measured). There is no separate 2D path: the menus draw with
  the same functions as battles (title menu: 10 DrawVertices + 1 DrawVerticesUP a frame).
  D3DDevice_FlushFetchConstants (821A4B50) runs once per draw and is called only by the four draw
  functions: 11 a frame on the title menu, 109 on Headquarters, 133 in battle.
- What a draw does (82225438 / 82225928 / 82225EE8 / 822262D8): writes the state that changed
  since the last draw, each kind through its own flush function, then the draw packet:
  FlushDirtyRegisters (821A4910, type-0 register packets for the set bits of a dirty mask),
  FlushFetchConstants (821A4B50, 6 dwords per texture/vertex fetch slot to register 0x4800+6n),
  FlushAluConstants (821A4CA8, four vec4 per set bit, once for VS and once for PS constants) and
  FlushShaders (821A5A38, IM_LOAD packets for the bound shaders' microcode). A native renderer
  can take over at this point: the device shadow holds the whole state at each draw.
- Render states named: SrcBlend 82187018 and DestBlend 821870A8 (blend word device+11848,
  copied to the four RB_BLENDCONTROL shadows +10552, +10584..10592), ZEnable 82187588,
  ZWriteEnable 821875C8, ZFunc 821875F8 (depth control +10548; ZEnable only applies while a
  depth buffer is bound), ColorWriteEnable 82187B20 (+10460, low 4 bits), plus the two getters.
- The device keeps its copies of the GPU registers in order from device+10548 (RB_DEPTHCONTROL,
  0x2200): +10548 + 4*(register - 0x2200), at least to 0x220B. That decodes 82188088 as
  ViewportEnable: PA_CL_VTE_CNTL (0x2206) 0x43F with the viewport transform or 0x400 without, and
  the clip-disable bit of PA_CL_CLIP_CNTL (0x2204). The menus turn it off (vertices already in
  pixels): 178 calls a frame on Headquarters.
- Not named: 82188440 sets bit 0 of device+10688 (getter 82188468). Clear/resolve (8219AC40) and
  the tiling setup (821E3A60) switch it on around their full-screen passes and restore it after,
  which fits a half-pixel-offset setting, but that is unconfirmed.
- Texture queries: D3DResource_GetType 821943A8, D3DTexture_GetBaseSize 821956B0,
  XGGetBlockDimension 821957E8, XGTexture_GetLevelBytes 82195908, D3DTexture_GetLevelLayout
  82195EF0 and D3DTexture_GetLevelDesc 821972C8 (-> 821962B8; 19 calls a frame, on the texture
  that Resolve writes).
- Resource creation, found through the D3D functions that call XMemAlloc (822233C8) and the
  type each writes to the header's low 4 bits (1 vertex buffer, 2 index buffer, 5 vertex
  declaration, 7 pixel shader): CreateVertexBuffer 82194C38, CreateIndexBuffer 82194D60,
  CreateVertexDeclaration 8218D6E0 (D3DVertexDeclaration_Init 8218D5F0), CreatePixelShader
  8218EBE0, CreateVertexShader 8218ECF0, CreateTexture 82197388, CreateRenderTarget 821974A8.
  They run while loading, so the per-frame counts rarely show them.
- Step 2 ends here: 60 D3D functions named. Not yet named (not needed to start steps 3-4): the
  other XMemAlloc callers in the library (8218CC00, 8218EA30-8218EB50 pools, 82190BB8,
  821922A0, 82192610, 82193F68, 82197138, 8219EEF8, 821A2A68) and the texture lock internals
  (82196A58).

## Native renderer step 3: shaders (2026-12-19)

- XenosRecomp (github.com/hedge-dev/XenosRecomp, MIT, commit 70a084c) is cloned to
  ~/xbox-recomp/XenosRecomp. Its own build links DXC from its dxc-bin submodule: prebuilt
  binaries from a third-party repository, not run here. Ubuntu 26.04 has no DXC package.
- tools/xenos builds only its translator (shader_recompiler.cpp, with our pch.h in place of its
  Windows/DXC one) as xenos_hlsl: `list` finds the containers the way XenosRecomp does,
  `one` translates one. tools/xenos/translate.sh runs it per shader. Build:
  `cmake -S tools/xenos -B <dir> -G Ninja -DCMAKE_BUILD_TYPE=Debug && cmake --build <dir>`
  (Debug keeps its asserts on). Output is derived from game data: keep it out of git.
- The 7 effect files hold 45 distinct shaders (23 vertex, 22 pixel; PostProcess has 16 pixel
  shaders). All 45 translate with no assert and no failure. The game's constant names come
  through from the reflection data (ViewProject, BoneMatrices, ProjTexture, g_Lights,
  g_vFogValue, g_avSampleOffsets, g_afSampleWeights...). None needs the while/switch
  control-flow fallback. BasicWorld's vertex shader reads as expected: world transform,
  view-projection, fog distance, projected-texture coordinates, material ambient colour.
- The output follows UnleashedRecomp's conventions, which the native renderer will have to
  match or change: constants read from guest-layout buffers (VS 256 float4, PS 224) through
  push-constant addresses, bindless texture and sampler heaps (2D, 3D, cube), booleans packed
  in a shared constant buffer, fixed Vulkan vertex locations (POSITION 0, TEXCOORD 4, COLOR 8),
  16-bit texcoords re-swizzled through g_SwappedTexcoords, alpha test as a specialization
  constant. Not checked yet: whether SF3 uses vertex formats or semantics outside those.
- SPIR-V (2026-12-19): Microsoft's DXC v1.10.2611 Linux release
  (linux_dxc_2026_11_25.x86_x64.tar.gz, sha256 71ee0508...f005, the same as GitHub's digest) is
  in ~/xbox-recomp/dxc/v1.10.2611, outside the repo. tools/xenos/compile_spirv.sh compiles with
  XenosRecomp's SPIR-V flags (-T vs_6_0/ps_6_0 -HV 2021 -all-resources-bound -spirv
  -fvk-use-dx-layout, -fvk-invert-y for vertex shaders, -Qstrip_debug; no UNLEASHED_RECOMP). DXC
  runs the SPIR-V validator on its output.
- First try: 42 of 45 compiled. Two BasicEffect vertex shaders read POSITION2, which has no
  entry in XenosRecomp's vertex-location table (written for Sonic Unleashed); one PostProcess
  pixel shader samples a 1D texture (a lookup table after a 2D fetch), which XenosRecomp does not
  implement. tools/xenos/sf3.patch, applied by the tools/xenos build to its own copy of
  shader_recompiler.cpp, gives POSITION2 location 14 (TexCoord6's, unused by SF3) and samples 1D
  textures as 2D ones one texel high. With it all 45 compile and validate (432 KB of SPIR-V); one
  harmless warning (a float4 written to .xyz).
- What the host renderer must do to match: bind 1D textures as 2D textures of height 1; feed the
  vertex inputs at the locations the table gives (SF3 uses POSITION0-2, NORMAL0 as uint4,
  TEXCOORD0, COLOR0, BLENDINDICES0, BLENDWEIGHT0); fill the constant buffers in the guest's
  register layout.
- Not done: comparing against ReXGlue's translation shader by shader. ReXGlue translates at run
  time to its own SPIR-V with a different interface, so a direct diff says little; the real
  check is drawing each screen in step 5 and comparing it with the emulated picture.

## Native renderer step 4: the skeleton (2026-12-19)

- ReXGlue supports a project that presents with its own renderer: IUISystem::GetNativeWindow()
  gives the window's X11 or Wayland handles (and the SDL window), IGraphicsSystem::ReportFrame()
  keeps the frame counters, IUISystem::DrawOverlays(IOverlayRenderer&) draws its ImGui overlays
  through a renderer that implements RenderOverlays(ImDrawData&). Its null Xenos driver
  (gpu.driver = null) runs the command stream (fences, register writes, interrupts) and skips
  draws, copies and swaps; its SetSurface does nothing, so the window's surface is free.
- SF3_NATIVE_GPU=1 (retail build only; the frame hook is retail-only): OnConfigure sets
  gpu.driver = null at the title layer, the launcher is skipped (its overlays would not show),
  and src/native/sf3_native_gpu.cpp loads libvulkan.so.1 at run time (no link dependency;
  headers from the SDK source tree's Vulkan-Headers, or the system's), makes its own instance,
  surface (xlib or wayland), device and FIFO swap chain, and presents a cleared frame whose colour
  follows the game's frame count. The 821AA610 hook only counts the frame and wakes the present
  thread. Detach (after app.Run) stops the thread before the window closes.
- Tested (title screen, test save folder, one copy): Intel HD Graphics 630, Vulkan 1.4, swap chain
  1280x720, 3 images. Presenting first ran on the game's thread: the game held 32 fps, then fell
  to exactly 1 fps once the window was hidden, because XWayland lets a hidden window present only
  once a second. With the present thread the game keeps its own pace (34 fps, then 60), the
  picture changes colour every capture, and closing the window stops the renderer cleanly
  ("stopped after 690 presents of 2583 game frames").
- Closing the window crashed the exit in every build; fixed (2026-12-19), two bugs one behind
  the other, both in static objects destroyed after main returns:
  1. "terminate called without an active exception": the music player (sf3_bgm.cpp, a
     function-local static) kept its finished decode thread joinable until the next song, and
     destroying a joinable std::thread calls std::terminate. BgmPlayer now has a destructor that
     stops and joins it (and leaves the SDL stream alone: SDL may be shut down by then).
  2. Then a segfault: a movie still open (the title movie, say) was released by static teardown,
     and its Stream deleted its rex::filesystem::IFile after the title's file system was gone.
     Sf3App::OnStop (after TitleApp::OnStop has stopped the game, before the drivers and the
     title go) now calls sf3::movie::Shutdown(), which closes it, and sf3::native::Detach().
  Found with a std::set_terminate backtrace (backtrace_symbols offsets resolve with addr2line as
  they are) and gdb stopping on SIGSEGV only after exit() (the game raises SIGSEGV on purpose
  while it runs). Window close now exits with status 0: during the title movie, on the title
  menu, and in native mode. The "Main XThread still running after 2000 ms" warning seen once is
  ReXGlue waiting for the game's thread and was not part of the crash.
- Overlays (2026-12-19): the native renderer now starts right after app.Init, before the
  launcher, and presents continuously at the display's pace (FIFO), not once per game frame. Each
  frame is one render pass (clear, then UISystem::DrawOverlays into an IOverlayRenderer that calls
  ImGui_ImplVulkan_RenderDrawData), so the launcher, the Escape menu and the FPS counter all show
  in this mode, and the launcher is no longer skipped. ImGui's Vulkan backend (1.92.5, the SDK's
  version) is in third_party/imgui_vulkan with one change, marked SF3: it keeps its state in a
  static pointer instead of the current context's io.BackendRendererUserData and touches no ImGui
  context. The first try, the backend unchanged, crashed in ImGui_ImplVulkan_Init on
  ImGui::GetIO(): ReXGlue's ImGui context is current only inside its own UI thread's calls, and
  the current context is a process-wide global the present thread must not switch. Everything a
  frame needs (the draw lists, draw_data->Textures for the font atlas) comes with the ImDrawData.
  Functions load through ImGui_ImplVulkan_LoadFunctions (IMGUI_IMPL_VULKAN_NO_PROTOTYPES).
- The FPS counter first showed double: the null driver still counts every swap
  (XenosGraphicsDriverBase::WaitForFrame in ReXGlue's present loop), so OnFrame must not call
  IGraphicsSystem::ReportFrame as well. It now reads 33 fps in game, about the game's own count.
- Tested in native mode (test save folder, one copy at a time): the launcher draws in full (fonts,
  buttons, checkboxes); SF3_AUTOPLAY=1 reaches the game; Escape opens the menu; the FPS counter
  shows. Not tested by hand: clicking Play with the mouse (a sent Return does not press it; the
  launcher has no keyboard focus on a button), and Back to launcher. When XWayland counts the
  window as hidden, presents drop to one a second (the overlays then update once a second); the
  game does not wait for them.
- Another exit crash, found by these tests (2 of 3 closes in native mode, and possible in the
  emulated mode too): a segfault in the effect mixer's audio thread (sf3_sfx.cpp, Mixer::Feed)
  reading a voice's samples in guest memory while the title was terminating. Sf3App::OnStop now
  calls sf3::sfx::Shutdown() first, before TitleApp::OnStop: under the mixer's lock it stops all
  mixing for good, so from then on Feed outputs silence. Safe because Back to launcher restarts
  the whole process. After the fix, 4 of 4 closes in native mode and one in the emulated mode
  exited with status 0.
- Shaders in the main build (2026-12-19), cmake/sf3_shaders.cmake: tools/xenos builds as an
  external project (Ninja, Debug, against SF3_XENOS_ROOT), its translate.sh and compile_spirv.sh
  run on SF3_FX_DIR (default assets/retail/fx) into <build>/sf3_shaders/{hlsl,spv}, with DXC's
  messages in spv.log/, and the SPIR-V is copied next to sf3_retail as shaders/. Both scripts now
  fail the build when any shader fails. It reruns only when an effect file, a script or the
  translator changes (about 7 s); the first build of each build type relinks the translator
  once. Missing effect files, XenosRecomp or DXC skip the shaders with one configure message.
- At start the renderer loads shaders/*.spv into VkShaderModules, named as translate.sh names
  them (<effect file>_<offset>_<vs|ps>), so the driver checks each one. Tested in native mode,
  RelWithDebInfo and Debug: "45 shaders loaded (23 vertex, 22 pixel), 0 failed" on Intel HD
  Graphics 630, and window close exits 0. Nothing draws with them yet: matching the game's
  CreateVertexShader/CreatePixelShader calls to these names comes with step 6.

## Native renderer step 5: textures (2026-12-19)

- Capture (src/native/sf3_native_textures.cpp): a hook on D3DDevice_FlushFetchConstants
  (821A4B50, once per draw) reads the device's 32 fetch constants (device +(48+n)*24, big-endian)
  and records each texture fetch constant whose texture it has not seen. A texture is its layout
  and memory (rex::xenos::TextureInfo::Hash) plus its swizzle; sampler state is not part of it.
  821A4B50 left the counting tool's generated list (sf3_d3dcount_all.inc): the new hook counts it.
- Conversion, on the present thread: the SDK's static library rex::xenos (Xenia's texture code,
  linked from the binary SDK) gives the layout (TextureInfo::FromFetchConstant), each level's
  address and packed-mip offset (GetMipLocation, GetMipExtent), Untile for tiled textures and
  CopySwapBlock for the endian swap. Physical memory is read through the guest view at
  0xA0000000. Formats: 8_8_8_8 (R8G8B8A8), 8 (R8), 5_6_5, 4_4_4_4, 1_5_5_5 (packed 16-bit
  formats with the components remapped, Xenos X being the low bits), DXT1/DXT2_3/DXT4_5/DXN (BC1,
  BC2, BC3, BC5, passed through). The fetch constant's swizzle becomes the image view's component
  mapping. 3D, cube and stacked textures are not handled yet (logged).
- Upload: new textures each frame go in one staging buffer and one submission, waited on.
- SF3_NATIVE_TEXTURES=1 (with SF3_NATIVE_GPU=1) adds an ImGui window with a thumbnail of every
  uploaded texture (ImGui_ImplVulkan_AddTexture on the renderer's own sampler), which checks the
  whole path on the GPU, swizzle included.
- Census, from the title movie through the title menu into a new game (test save folder): 30
  textures, all 2D with one level. 8_8_8_8 linear (64x64 to 1024x512: logo, menu text, UI and
  font atlases, portraits, the magic circle); 8 linear (movie Y/U/V planes, 1280x720 and 640x360;
  256x256 font masks, swizzle 0444 = alpha only); one DXT4_5 linear 1280x720 (title background);
  8_8_8_8 tiled 1280x720/320x180/322x182/160x90 and one 5_6_5 tiled 1280x720 (render-target copies:
  resolves and post-process steps). Every game image in the viewer looks right (colours, alpha);
  the render-target copies are empty because the null driver renders nothing, and the movie planes
  hold the frame they had when first seen.
- Not done: textures whose contents change. The movie planes are rewritten every frame by the
  native movie decoder, and render-target copies will be the native renderer's own output (step 6),
  so both need refreshing rather than a one-time upload. Also left in step 5: vertex and index
  buffers, vertex declarations, render targets and resolves.
- Exit crash found along the way (1 of 2 closes once the menu music played): the music player
  (sf3_bgm.cpp, a function-local static) left its SDL stream open at static teardown, and SDL's
  audio thread could call its Feed on the destroyed player, after ReXGlue's crash handler was
  gone (no crash report). Sf3App::OnStop now calls sf3::bgm::Shutdown(), which joins the decode
  thread and closes the stream while SDL runs, and the player refuses new songs after that.
  OnStop also stops the native renderer first, before TitleApp::OnStop: its present thread reads
  guest memory to convert textures. After the fix: 3 of 3 native closes with music playing and
  one emulated close exited with status 0.

## Native renderer step 5: vertex and index data (2026-12-19)

- Every draw goes through one of four functions, and each is reached only through its leaf stub
  (sf3_leaf.cpp, SF3_LEAF_STUB), which now calls SF3_NATIVE_DRAW_HIT before the function and
  SF3_NATIVE_DRAW_DONE after it (src/native/sf3_native_draws.h; compiled away for every other
  stub, one bool test when the native renderer is off). Arguments, read from a probe
  (SF3_DRAW_PROBE=1 was removed again once decoded):
  - DrawVertices 82225EE8 (device, primitive, start vertex, vertex count)
  - DrawIndexedVertices 822262D8 (device, primitive, base vertex, start index, index count)
  - BeginVertices 82225438 (device, primitive, vertex count, stride); returns the vertex pointer
    in r3. DrawVerticesUP (822258E0, generated code) calls it and copies into that pointer.
  - BeginIndexedVertices 82225928 (device, primitive, base vertex, vertex count, index count,
    index format: 1 = 16-bit, stride, &indices in r10, &vertices as the 9th argument at r1+0x54).
  EndVertices (822258D0) is generated code and cannot be hooked; the game fills the inline space
  before its next draw call, so an inline draw's data is copied at the next draw or at the
  frame's end. Primitive types: 4 triangle list, 5 fan, 6 strip, 8 rect list, 13 quad list.
- Device state (device 40001A00): +11820 the vertex declaration, a D3D resource (24-byte header)
  with the element count at +0x18 and 12-byte D3DVERTEXELEMENT9 entries from +0x34 (stream:16
  offset:16, type:32 (a D3DDECLTYPE whose low 6 bits are the Xenos vertex format, e.g. 2C23A5
  FLOAT2, 2A23B9 FLOAT3, 182886 D3DCOLOR), method:8 usage:8 usage index:8, one internal byte);
  +12436 the index buffer, a resource with the data's virtual address at +0x18 and its size in
  bytes at +0x1C; stream n's vertex fetch constant is fetch constant 95 - n (address, size in
  words, swap mode); PA_CL_VTE_CNTL (+10548 + 4*6) has its low 6 bits clear when the viewport
  transform is off (screen-space vertices). Strides come from SetStreamSource (821892D8), now
  hooked by sf3_native_draws.cpp (out of the counting tool's list, it still counts).
- Each draw becomes a Draw (primitive, declaration, streams, indices rebased to the first vertex
  used, all in host byte order: vertex data swapped per its fetch constant, 32-bit words for the
  inline data, indices 16-bit). Vertex-buffer data is only referenced on the game thread and read
  by the present thread before the upload; inline and index data are copied right away. At each
  frame's end (the present hook) the frame goes to the present thread, which writes its vertex
  and index data into that frame-in-flight's host-visible buffer (256-byte aligned pieces, offsets
  kept for drawing in step 6).
- Census (title movie, title menu, a new game's first screens; test save folder): no draw
  skipped. Layouts: POSITION FLOAT2 + TEXCOORD0 FLOAT2 (stride 16; full-screen passes, viewport
  transform on), POSITION FLOAT3 + COLOR0 D3DCOLOR + TEXCOORD0 FLOAT2 (stride 24, screen space:
  the inline sprite and text draws), POSITION FLOAT3 + TEXCOORD0 FLOAT2 (stride 20, screen space).
  Title menu: 9.9 DrawVertices + 1 BeginVertices a frame; the new game's menus: about 158
  BeginIndexedVertices (one per sprite or glyph quad), 12 BeginVertices, 9 DrawVertices, about
  23 KB of inline and index data and 48-93 KiB uploaded a frame. DrawIndexedVertices (meshes)
  needs the world map or a battle: not seen yet.
- SF3_NATIVE_WIREFRAME=1 draws the edges of every screen-space draw over the window (render-target
  pixels scaled to the window): the title menu and the new game's name screen come out as clean,
  axis-aligned UI layouts (panels, a character grid, list rows, buttons), so positions, strides,
  indices and primitive types decode right.
- Not done: caching vertex buffers that do not change (every draw's data is uploaded every frame,
  fine for the menus; battles with meshes will need it), and checking the 3D layouts.

## Native renderer step 5: render targets, resolves, changing textures (2026-12-19)

- Hooked: SetRenderTarget_Impl 82189C08, SetDepthStencilSurface 82189F68, Resolve 821A0BE8 and
  BeginTiling 8218A3B8 through their leaf stubs (SF3_NATIVE_DRAW_HIT), ClearF 8219FC08 with its
  own hook (out of the counting tool's list, still counted). Arguments, from a probe:
  - SetRenderTarget_Impl (device, index, surface); SetDepthStencilSurface (device, surface).
    A surface object is a D3D resource of type 4: word 6 is RB_SURFACE_INFO (pitch in the low
    14 bits, MSAA in bits 16-17), word 7 RB_COLOR_INFO or RB_DEPTH_INFO (EDRAM base tile in the
    low 12 bits, format from bit 16). SF3: colour 8888 at tile 0 and depth D24S8 at tile 720,
    pitch 1280, no MSAA, for every pass.
  - ClearF (device, flags: 0xF targets, 0x10 depth, 0x20 stencil; rect x1 y1 x2 y2; colour
    float4; depth in f1; stencil).
  - Resolve (device, flags: low 3 bits the source (0-3 colour, 4 depth), 0x100 clear the colour
    after, 0x200 the depth and stencil; source rect or null (the destination's size); texture;
    destination point; level; slice; clear colour; clear depth in f1; clear stencil at r1+0x54).
    The texture is a D3D resource of type 3 with its fetch constant at +0x1C.
- A frame (title and menus): clear 0x1F, a full-screen capture to 1DD4F000, the main pass
  (clear 0x3F, the draws, resolve 0x300 to 1F35A000), then the post chain on the same surface:
  320x180 and 322x182 copies, 160x90 copies five times (blur passes), a 1280x720 565 copy
  (1E0E7000) and the final 1280x720 resolve 0x100 to 1F6F2000 (the front buffer). Each frame
  structure is logged once ("[sf3 native] frame N passes: ..."). About 7 clears and 12 resolves a
  frame; the first resolves of a frame use the surface bound by the previous frame (bound
  surfaces carry over, as on the device).
- Native side: one host image per EDRAM surface (base, pitch, format), as wide as the pitch and
  as tall as the EDRAM from its base holds (2048 rows at most), kept in GENERAL layout with a
  one-attachment render pass for clears (vkCmdClearAttachments, so cleared rects are exact).
  Resolves are blits into a GPU-owned image per destination address and format; the texture
  upload skips those addresses. All of it runs at the start of the present command buffer for
  each new game frame, with full memory barriers between operations (a few dozen a frame).
  Resolve targets show in the texture viewer (black until step 6 draws).
- Textures that change in place: every texture in use is hashed (XXH3 of its guest memory) at
  most once a frame; a change re-uploads it into the same image (a barrier waits for frames in
  flight). The intro movies' planes change every frame (about 1500 updates per 600 frames), the
  glyph caches a few times on the menus. The glyph caches (three 256x256 k_8 linear textures,
  1F328000/1F338000/1F348000) are filled in first-use order, so they read like scrambled text;
  the third one also holds rows that look like glyphs at another pitch. Dumped, they match guest
  memory byte for byte (linear, no untiling), so they are not a decoding fault; whether those
  rows are ever sampled shows in step 6.
- Not done: depth resolves, resolves into mip levels, MSAA surfaces, a resolve target changing
  size (logged), and checking any of it with real content (step 6). No Vulkan validation layer
  on this machine yet (vulkan-validationlayers).


## Native renderer step 6: drawing the title and menus (2026-12-19)

- Correction: in the device, +12692 is the bound pixel shader and +12696 the vertex shader (the
  step-2 notes had them the other way round; fixed above).
- Shaders are named by an FNV-1a 64 hash of their container (header words 1 and 2 give the size).
  The build translates the effect files and also the containers in the xex (`SF3_SHADER_PE`,
  default analysis/retail.pe: 19 translate, 64 are D3D's own and fail in XenosRecomp), writes
  `shaders/index.tsv` (name, hash), and the CreateVertexShader/CreatePixelShader hooks map each
  shader object to its hash.
- Three shaders are compiled by the game at start-up from HLSL in the xex (the sprite pair used by
  most 2D): VS 524 bytes 3cbb884bc482bcce (b2DRender in b0: pass the position, else World c126
  float4x3 then ViewProject c4), PS 228 bytes 6cee1d383b04c75d (tex2D times colour) and PS 160
  bytes 4331ac92ae2c1d6c (colour). Their containers are the same every run; the renderer has its
  own HLSL for them in src/native/shaders, compiled with the rest.
- Each draw records its two shader hashes, the VS and PS float constants (de-duplicated between
  draws), the 8 boolean words, its 16 texture fetch constants, and the render states (depth,
  blend, mode, VTE, colour mask, viewport as six floats, scissor).
- Drawing: one bindless layout (2D texture heap, samplers, XenosRecomp's push constants: three
  buffer addresses for VS constants, PS constants and the 288-byte shared block, which we extend
  with g_PositionScale at +280 for screen-space draws), a pipeline per shader pair, vertex layout,
  blend, depth and primitive, each draw into the current colour target (and depth when the depth
  test or write is on). Quad lists become triangle lists. Vertex formats: the float ones,
  D3DCOLOR, UBYTE4(N), SHORT2/4(N), USHORT2/4N, FLOAT16_2/4; XenosRecomp's integer inputs
  (NORMAL, TANGENT, BINORMAL, BLENDINDICES) take the same data as integers.
- The window shows the resolve that fills the front buffer (1280x720, from surface 0) with alpha
  read as one.
- Result (Intel HD 630): the intro logos, the title, file select (text and portraits), the
  Captain's Room and the mission dialog, and the battle's 2D layer match ReXGlue's picture. All
  draws of those frames are drawn (none skipped), 43 pipelines.
- Resolve destinations: the texture object holds a virtual address; in the 0xE0000000 view the
  GPU address is (address & 0x1FFFFFFF) + 0x1000, which is what the sampling fetch constants hold.
  Without the 4 KB the battle's scene copy (1F35B000) was never written and the 3D showed black.
  With it the battle (ground, rocks, units, chests, the move grid) draws.
- Display gamma: the Xbox 360 scanout applies a 256-entry gamma ramp to the front buffer (ReXGlue's
  presenter too). The game writes it through D3D at 82198080 (device, table: 3x256 big-endian
  16-bit values, red, green, blue; 10-bit in the high bits), an S-curve (16->24, 64->193,
  128->462, 192->741 of 1023). Native mode captures it at that call and applies it in a pass
  (native_gamma_vs/ps) from the front-buffer resolve into the image the window shows. Without
  it the native picture was lighter and flatter (darks +15 to +20 levels); with it a still battle
  screen is within a few levels of ReXGlue's.
- The battle's bloom chain (bright pass, blurs, 160x90) and the projected shadow map were checked
  from dumps: both draw (`SF3_DUMP_FRAME=<frame>` writes every 8888 resolve target of that frame
  as PPM to `SF3_DUMP_DIR`; `SF3_SKIP_PS=<name>` leaves out one pixel shader's draws).
- World map: all draws drawn (about 14 a frame), and the picture matches ReXGlue's: grouped by
  brightness, the median difference is under one level at every level, bright snow included, so
  the bloom matches too (a single snow pixel that differed was animation).
- Movies: the intro movie frames that line up in time match ReXGlue's to 0.3 levels on average
  (compression noise); frames apart in time account for the larger differences. `SF3_DRAW_LOG=<frame>` logs every draw of that frame and five more 300 frames
  apart (shaders, primitive, count, blend, texture, first vertex, depth and mode).

## Native renderer step 7: the switch-over (2026-12-19)

- The retail build now draws with the native renderer by default: main.cpp sets gpu.driver to null
  at the title layer, and sf3::native::Enabled() is true when the null driver was chosen (read after
  Init, so the config file, the launcher and --gpu.driver all count). SF3_NATIVE_GPU=0 starts the
  emulated renderer for one run (gpu.driver any); SF3_NATIVE_GPU=1 is no longer needed. The draw
  capture (draws::g_on) is switched on when the renderer attaches. The devkit build is unchanged
  (emulated only).
- Launcher: Home and Graphics offer Renderer: Native (faster) / Emulated (ReXGlue), applied at the
  next start. With native, Graphics shows only what it honours (display mode, window size, keep
  aspect ratio, show FPS); VSync, frame limit, resolution scale, FXAA, texture filtering and
  battle MSAA are listed as the emulated renderer's. The native view letterboxes to 16:9 with
  gpu.xenos.present_letterbox, as ReXGlue's presenter does.
- Speed, the still battle view (planning grid over the 3D scene), one copy at a time, with
  SF3_FRAME_STATS=1: emulated 31-33 fps (GPU wait 22-25 ms a frame), native 60 fps (the display's
  pace; GPU wait 7 ms, so there is headroom). The game's frame pacing is unchanged; battles run at
  the 60 fps the menus already reached.
- Sound is unchanged by the renderer (effects, voices, movie audio and music all play through SDL
  in both). The music now also follows the master volume and Mute (apu.gain, apu.mute), as the
  effects mixer already did; before, only sf3.music_volume reached it. Test runs pass
  --apu.mute=true: recording the speaker output during a muted run's intro movie and title gave
  peak 0.
- Not done: VSync off and frame limits in native mode (it always presents FIFO), battle MSAA in
  native mode (sf3_render.cpp keeps battles without MSAA there whatever the setting says), and
  resolution scaling.

## Native renderer: video settings (2026-12-19)

The native renderer now follows the emulated renderer's video settings (ReadVideoSettings in
sf3_native_gpu.cpp; the launcher shows them for both renderers):
- VSync (gpu.vsync, live): FIFO, else immediate, else mailbox, as ReXGlue's presenter picks. The
  game's own pace already followed it: the null driver's vblank interrupt comes at 60 Hz with VSync
  and every millisecond without. Battle with VSync off: about 118 fps.
- Frame rate target (gpu.frame_limit, live; launcher: Off, 30, 60, 120, 240): the game's render
  thread sleeps in OnFrame (821AA610, before its swap). Emulated limits its presents instead.
  Battle: 30 exactly; 60 exactly with VSync off; 120 gives 90-110 on the HD 630 (its limit).
  Above 60 needs VSync off. The game's animations run on time, not frames: the battle grid's
  pulse has the same 1.67 s period at 60 and 118 fps (brightness of one tile recorded at 30 Hz).
- Resolution scale (gpu.resolution_scale_x/_y, 1-4, at start): render targets and resolve
  targets are made that many times larger; viewports, screen-space positions, clear rects and
  resolve rects are scaled. 2x battle: 60 fps, scene resolved at 2560x1440, no draws lost.
- MSAA (sf3.battle_msaa, at start): the game keeps drawing one pass without its own MSAA
  (sf3_render.cpp), and surfaces as wide as the screen (the scene, its depth, the UI) are made
  4x multisampled, capped at 1024 rows; resolves average them into a single-sampled copy
  (vkCmdResolveImage) and blit from it. Shadow map and bloom targets stay single-sampled.
  Battle: 60 fps, edges visibly smoother.
- Anisotropic filtering (gpu.anisotropic_override, at start): as ReXGlue's texture cache picks
  it (the fetch constant's AnisoFilter, bits 25-27 of dword 3, or the setting's for mipmapped,
  linearly filtered textures), with samplerAnisotropy enabled. The setting is Xenos' AnisoFilter:
  1 is 1x, 2 is 2x, 3 (the default) 4x, 5 16x; the launcher's labels were one step off (3 was
  called 8x) and are fixed.
- FXAA (gpu.xenos.swap_post_effect, live: Off, FXAA, FXAA (extreme)): a full-screen pass after
  the display gamma (ApplyFxaa, src/native/shaders/native_fxaa_ps.hlsl, our own implementation
  of the luma-edge method: contrast test against the 4 neighbours, edge direction from the 3x3
  luma, a search along the edge of up to 12 steps, the sample moved across the edge by how near
  its end the pixel is, and a sub-pixel blend). Presets: sub-pixel 0.75, thresholds 0.166 /
  0.0833; extreme 1.0, 0.063 / 0.0312. The window shows its image. Battle: 60 fps with either;
  a diagonal grid edge zoomed showed the steps smoothed, more with extreme, UI text intact. It
  combines with MSAA.
- GPU choice (gpu.vulkan.device): the native renderer takes the GPU at that index in Vulkan's
  list (the emulated renderer's meaning), else picks automatically (dedicated, then integrated);
  a missing or unusable choice falls back to automatic with a warning. The setting belongs to
  ReXGlue's Vulkan driver, which is not loaded in native mode, so Attach registers the same name
  itself when it is absent. Registered that late, a kInitOnly setting refuses its value ("can no
  longer change"), so ours is kRequiresRestart. Checked with REX_GPU_VULKAN_DEVICE: 0 the HD 630
  (chosen), 1 llvmpipe (chosen; the logos drew), 5 missing (automatic). The launcher lists the
  cards by name (sf3::native::GpuNames) when the native renderer has started.

## Profiling the game thread (2026-12-19)

perf (needs kernel.perf_event_paranoid <= 2; this machine has 4, set to 1 for the measurement)
on the native renderer, 12 s at 997 Hz with call graphs, attached once a screen was reached;
scratchpad split.py groups the game thread's ("Main XThread") samples by code: guest functions
in the D3D library (82186B60-821B0000), other guest code, our capture, hashing, ReXGlue.
- Party menu / load screen (the autoplay could not reach a battle that day: it picked Continue
  and stayed on the load screen, ignoring Return, with or without the GPU choice code; not
  understood). Of the game thread's busy samples: our texture change check (XXH3 over every
  texture in use, once a frame, in Record on the game thread) 24% / 32%; the game's D3D library
  with its callees 11% / 18%, of which waiting on fences (821921D0) 4% / 6%; our draw capture
  21% / 7%. ReXGlue's GPU Commands thread: 4.4% of a core.
- So replacing D3D (Unleashed Recompiled's way: hook its ~42 device functions, stub the Vd*
  calls) would save the D3D share plus the command thread, about 10% of a core, for a large job.
  Xerenge (Burnout Revenge on a forked ReXGlue) instead wrote its own PM4 walker on the guest
  thread that kicks; its notes list the hangs: every fence-writing packet (EVENT_WRITE as well as
  _SHD, COND_WRITE), progress published on the vblank too, interrupts dispatched outside its
  lock, tiling bin masks. Both GPL-3.0; read for the approach only.
- Fixed: the game thread now only notes which textures a frame draws with; the present thread
  hashes them (textures::TakeNew). Load screen: XXH3 went from 15% of all the process's samples
  (on the game thread) to 0.35% (present thread); all samples in 12 s 10194 -> 7554 (-26%).
  Intro movies still update (140 in-place changes in 600 frames, frames differ every 2 s).
- Battle (the user drove into one; same 12 s profile), with the hashing moved: the game thread's
  biggest cost was our draw capture, 33%, nearly all of it OnDraw's index handling for
  DrawIndexedVertices (swap, find the range, rebase: per index through variable-width memcpy).
  CopyIndices now does it in two typed passes; the layout census formats a line only for a layout
  not seen before. Draw capture 23% -> 5% (self) of the game thread; game thread CPU 68-80% ->
  64% of a core, 60 fps, models and effects drawn as before. The D3D library was 12-17%.
- What is left there runs on our present thread, beside the game: copying ~5 MB of geometry a
  frame (draws::Resolve, CopySwap), the texture change hashing, recording Vulkan commands; about
  half a core in a busy battle.

## Naming and native functions from a battle (2026-12-19)

The user played a battle (load, move, light/medium/hard attacks, a special, level-ups, results)
while perf sampled the process at 2500 Hz for 128 s (95,668 samples on the game thread). perf
cannot unwind through the recompiled code (no usable CFI: DWARF unwinding stops after one frame),
so callers come from a static call graph of the binary's bl/b instructions instead (scratchpad
cg.py). Of the guest functions that ran: 578 had no name and no native version and held 64% of
the game's own time; by area the engine's UI and scenes (821E0000..82206000) 30%, Direct3D
internals 9%, D3DX (821C0000..821E0000) 7%. No single game function is above 3% of the thread.
- 821C0000..821E0000 holds libpng's read path (used by D3DX's image loader 821AF860) on zlib
  1.1.4 (infblock/infcodes/inftrees/inffast): 40 functions named from their error strings.
- Direct3D: the GPU wait loop (begin, poll, end: the three functions sf3_present.cpp sleeps
  around), the command-space and ring-position waits and the interrupt callback.
- Engine: the UI image drawer and its indexed draw, UI colour inheritance, the intrusive lists,
  the scene graph (nodes of 0xA0: +10 world matrix, 1e10 in its first element when out of date,
  +50 local, +90 parent, +94 next sibling, +98 first child) and animation sampling (curves: +0
  keys of a time and +4 values each, +8 key count; FindKey tries the hint and three keys, then a
  binary search on the float bits).
- Native (src/hooks/sf3_engine.cpp, sites in src/sites/retail/engine_sites.h): List_InsertAfter,
  List_Remove, UIRect_Intersect, SceneNode_InvalidateWorld/UpdateWorld/SetParent,
  AnimCurve_FindKey. `SF3_NATIVE_ENGINE=check` runs the native version then the original on the
  same memory for every call and compares r3 and the memory they wrote (lists: every node's
  links; scene nodes: the subtree, the ancestors and both parents' children). Autoplay to the
  load screen: over 5 million calls, all 7 functions, no differences. Four planted mistakes: the
  three in functions the run reached were reported (and SetParent, which calls one); the one in
  List_InsertAfter only acts on an insert in the middle of a list, which the menus never do.
  A battle played by the user with the check on (98 battle-unit functions ran, 60 fps even
  with every call run twice): over 10 million calls, no differences.
- The matrix multiply 821F0840 stays recompiled: its VMX128 dot products would have to be
  reproduced with the recompiler's exact rounding for no gain.

## Native renderer: Direct3D direct (2026-12-19)

Plan in ROADMAP.md. In native mode the commands Direct3D writes are never executed: the null
driver walks the ring for fences and interrupts only. `SF3_D3D_DIRECT=1` (src/native/
sf3_native_d3d.cpp; needs the native renderer) moves parts of Direct3D off them.
- Step 1, inline draws. BeginVertices (82225438) flushes the changed state through
  FlushAluConstants/FlushShaders/FlushDirtyRegisters/FlushFetchConstants, reserves the vertex
  space in the command buffer (ReserveCommandSpace, 16-byte aligned, (count x stride) / 4
  dwords), writes the draw packet and returns the space; it sets device +3484 (the write pointer
  after the packet), +3488 (the data), +3490 (its dwords), and +18 bit 0 (the vertex fetch
  constant changed). BeginIndexedVertices (82225928) does the same for vertices and indices
  (index dwords: the count with bit 2 of the format set, else (count + 1) / 2), also +348C and
  +3494, writes both pointers and returns S_OK. EndVertices (822258D0) and the UP wrappers
  (822258E0, 82225E48, which memcpy the data in) set the write pointer (+30) from +3484.
- Direct: both hand out space in a 4 MiB ring taken once from the engine's heap (the draw capture
  copies a draw's data before the next one), set +3484 to the write pointer as it was, +3488 to
  +3494 and the +18/+10 bits as the originals leave them, and write no commands; the state they do
  not flush stays marked changed and goes out with the next ordinary draw. The skipped fetch
  constant flush is where the texture capture hooks in (821A4B50), so they record the device's
  textures themselves (textures::RecordDevice). These hooks replace the leaf stubs that ran the
  draw capture for the two functions.
- Autoplay to a battle, off and on: the same screens (a battle frame compared side by side at
  full size), 60 fps, no draws not done.
- Step 2, ordinary draws. DrawVertices (82225EE8) and DrawIndexedVertices (822262D8) flush the
  five changed masks (+0/+8 FlushAluConstants, +10 FlushShaders when & 0x1E0000 then the
  register flushes 821A4578 and FlushDirtyRegisters, +18 FlushFetchConstants and more registers,
  +20 FlushDirtyRegisters and 821A49D0), store 0 in each mask, then write the draw packet (split
  above 65535 vertices; while tiling the packet's address also goes to a list at +33C0 through
  82193800). Of the flush functions only FlushShaders writes device fields besides the write
  pointer (+2920..+2928, +2954, +2884, +2940 via 821A4378, +2E38/+2E40 via 821A56E8/821A58F8,
  +2ABD/+2ABE, +319C), so direct mode still runs it (its few commands go to the command buffer as
  before), records the textures, clears the five masks and writes no packet. The inline draws
  now flush the same way (they set their +18 bit after it).
- Autoplay to a battle with steps 1 and 2: the same screens (title, menus, battle, level-up
  screen), 60 fps, no draws not done. A 10 s profile of the battle, off then on (different
  moments, autoplay is not repeatable): game thread 3137 then 2547 samples, ReXGlue's command
  thread 589 then 351. A played battle is the real comparison (step 5).
- Before step 3: what is left after steps 1 and 2 (the 10 s battle profiles, game thread only).
  Direct3D's own time fell from about 9.6% to 7%. Most of the rest is not command writing:
  FlushShaders and the shader loading under it (821A4E00, called from 821A56E8/821A58F8, which
  memcpys shader microcode into the commands) about 2%, SetTexture 0.3%, and waiting for the GPU
  (GpuWaitPoll on the stack 6-9%, which is the frame pacing: idle time, not work). The
  command-space getter (82193C18) and ReserveCommandSpace are under 0.1%. Step 3 as planned
  (every other command into scratch) would save little on the game thread, and it cannot go
  before step 4: fences and InsertCallback callbacks are packets the null driver must still see
  in the ring, or BlockOnFence (82193520) waits forever.
- Steps 3 and 4 (done together, 2026-12-19). Direct3D has a mode for a console whose GPU did not
  come up: at start-up (821A2AD0) it sets the global 825E2858 when VdIsHSIOTrainingSucceeded
  fails, and then the command space getter (82193C18) waits once for what is queued and sets
  device +2ABD bit 1. With that bit: InsertFence (82193358) writes the fence's value and ring
  position itself where the GPU would (*(+2A90), +4), the submit (82192FB0) returns without
  touching the ring, GpuWaitPoll (821921D0) returns 0 at once, and the present (821A3720) skips
  its wait. (The GPU hang handler 821A2230 sets bits 0 and 1 the same way after a hang.) Another
  scratch mode (82192CA0, +2ABD bit 5: all commands into +4158) makes ReserveCommandSpace fail,
  so it is not used. Direct mode sets the global at the first draw.
- That mode does not deliver callbacks: 821935F0 writes the packets for a GPU interrupt with a
  callback and its argument (records at +2A94, run by D3D_GraphicsInterruptCallback 82192B00
  with interrupt 1). Its callers: InsertCallback (82193F10), the present (8219D8A8: 8219B6E8,
  PIX timing; the swap: 821A30A0, counts finished frames at +40B4) and 8219ED18, which ends a
  command buffer the movie player fills, with 8219EB20 (stores the argument in a per-CPU ring at
  +2C3C and sets an event at +2C5C; a worker, 8219E568, hands the buffer back). Found by tracing
  KeSetEvent under gdb: 8219EB20 from the interrupt about 26 times a second during the intro,
  and the movie player (824249A0, via Native_Sf3Movie_RenderFrame) waiting in a loop for its
  buffer. Without them the game stops on the first logo. Direct mode hooks 821935F0: each
  callback is queued, and a thread of our own raises interrupt 1 for it as the GPU would (the
  callback and argument into the record, the CPU's bit in its mask, then ReXGlue's
  IGuestInterrupts::RaiseGraphicsInterrupt for the CPU in the packet's flags). ReXGlue gives that
  interface (StartHostThread, threads that may call the title) only to graphics drivers, so
  direct mode registers a driver module of ours serving the name "null" that wraps ReXGlue's
  null driver (sf3_native_driver.cpp; main.cpp then loads rexgpu-xenos-null itself). A fence
  written while callbacks are queued is held behind them (InsertFence hook) and BlockOnFence
  waits for the queue (up to 200 ms).
- 8219EB20 is the exception: it is not run. It hands a list to Direct3D's worker thread
  (8219E9A8, one per CPU, ring at +2C3C + cpu*0x50), which walks it and takes it off +2B00
  (8219E568). Its callers are 8219ED18 (command buffers: the movie player's) and the tiling end
  (8218A848, 8218B048, through InsertCallback). With no GPU, 8219ED18 does not count its list
  (it skips 82193448 with r7=1 unless +541C, a PIX recorder, is set) and tiling counts nothing,
  because the interrupt never comes. Run anyway, the worker took lists nobody had counted:
  +2B00 went below 0 and the idle wait 82193E98 (device reset and shutdown paths) spun for ever
  (End Game, a skipped movie: black screen with the music playing), and it walked lists that
  had been reused and called address 0 through a 0x8C entry (8219E86C; battle start, specials).
  Earlier attempts ran callbacks inside the submit, at BlockOnFence or at vblank; the first
  seemed to work only because 8219EB20 picks its worker by the processor number (r13+0x10C) and
  ran on CPU 0, which has none, so most lists were dropped. Nothing on the CPU reads those lists
  but the worker, and their commands go nowhere in this mode.
- The pace: the present waited (fences) for the GPU, which waited for the guest's vblank. In
  direct mode the native renderer's OnFrame waits for the next vblank, counted at 82192B00
  (interrupt 0), up to 100 ms; ReXGlue's FPS counter gets IGraphicsSystem::ReportFrame, as the
  null driver no longer sees swaps.
- Autoplay to a battle with steps 1-4: the same screens and frame rates as without (intro and
  menus at the game's 30 fps, battle 60), GPU wait 0 ms, FPS overlay 60, clean exit. 10 s battle
  profile (before the final callback design): ReXGlue's GPU command thread 589 samples (off) ->
  351 (steps 1-2) -> 114; Direct3D's own time on the game thread 9.6% -> 7.0% -> 6.5%
  (different moments of the battle each time).
- Played (2026-12-19), with 8219EB20 not run (callbacks then also run at submit, since
  simplified to the interrupt thread only): about 4 minutes, no crash, 60 fps, +2B00 always 0,
  clean exit. Autoplay from the intro to a battle with the final version: same screens as
  without, 60 fps, clean exit.
- Step 5 (2026-12-19). The autoplay route to a battle (scratchpad cap4.sh with battle keys:
  Load, HQ, Mission, the mission accept, Sortie, then the battle map), a 10 s perf profile at
  999 Hz on the battle map, off then on, both at 60 fps: the game thread (Main XThread) 2108 ->
  1834 samples (-13%), ReXGlue's GPU command thread 502 -> 115 (-77%), GPU VSync 58 -> 113 (the
  vblank count and wake-up for the pace), the whole process 8438 -> 8013 (-5%). Most of the
  process is the native renderer's own threads (texture hashing, draw resolving), the same in
  both. Screenshots: the same screens; pixel differences are animation and camera timing. Now on
  by default with the native renderer (SF3_D3D_DIRECT=0 for Direct3D's commands). Our driver
  module is registered in every retail run, since modules load before the settings apply; it is
  picked only for gpu.driver = "null" (ReXGlue maps "any" to Vulkan). Checked: default, =0, and
  the emulated renderer each start and run, exit 0.

## Achievements (2026-12-20)

- The retail default.xex's XDBF declares 40 achievements, ids 1-40, 25G each (1000G), in English,
  Japanese and language 8; docs/ACHIEVEMENTS.md lists them. 1-5 are battle records, 6-40 recruits
  (6 and 17 are secret characters, "Unknown" in Japanese).
- The game awards them through XUserWriteAchievements 82181C28 (native, sf3_xapi.cpp: XGI app
  0xFB, message 0x000B0008, {count, achievements}). Its only caller is the achievement queue
  8217F878 (this, user, id, ...), fed by the mission results 82167280: ids 1-5 when totals reach
  50 / 500 / 100 / 10000 / 1, and 6-40 for each army member whose character id is in a 35-entry
  table at 82006300. It runs after every mission, so a save made before this unlocks its recruits
  at the next mission end.
- ReXGlue 0.14.0 does the rest, unpatched: TitleState::LoadAchievements reads the XDBF at launch;
  the XGI app unlocks each id (once) with a notification; AchievementManager writes
  <app.user_root>/achievements/415407D3.toml at once (so RecompLauncher's {data}/user, main.cpp)
  and loads it at the next start; UISystem shows its ImGui toast; F7 opens its list. It has one
  profile (XUID B13EBABEBABEBABE), so the unlocks are that profile's.
- src/sf3_achievements.cpp logs the count at launch and each unlock by name, counts them for the
  in-game menu's Achievements button (which opens the SDK list with the menu's Back bar), and has a
  test flag: SF3_ACHIEVEMENT_TEST=<id>[,<id>...]@<seconds> awards ids after that many seconds
  through the same UnlockAchievement(id, kShow) as the XGI message. SF3_MENU_TEST=achievements
  opens the list from the menu at start.
## Where the game is, from memory (2026-12-21)

For test scripts: `Game.scene()` in tools/battle_driver.py reads it in two requests (about 40 ms),
`Game.wait_for(name)` waits for it, and tools/nav_to_battle.py drives boot to the first POW Rescue
battle with it (3 of 3 cold starts reached the move wheel, 77-81 s; screenshots and fixed sleeps
no longer decide anything).
- The scenes are a tree of state nodes. StateNode_Update (821752D0) first applies a pending child
  (821751F0: the current one at +0x10 gets Exit, vtable +0xC; the one at +0x14 becomes current and
  gets Enter, +8), then runs the current child's update (vtable +0x10). Each node class has one
  instance, kept in a global from 825E1FC0 to 825E2350, so the global ("slot") names the class.
  Node vtables: [0] destructor, [2] Enter, [3] Exit, [4] Update, [5] Draw.
- [825E2340] (vtable 82006728, main.cpp) is the app's flow: +4 the running stage, +0x10 its number
  (3 logo and the opening movies, 4 title, 2 world map, 5 party select, 1 battle). The stage's own
  vtable says when it has been made (LogoStage 82005974, TitleStage 82005A58, WorldMapStage
  82004E78, MarshalingStage 82005B60, BattleStage 82002044); until then scene() says `loading`.
- Roots per stage, followed through +0x10: title [825E21A4] (TSTitle; child [825E21A0] TSMainMenu,
  then [825E2210] SLCheckDevice, [825E2200] LoadFileList); world map [825E2194] (WSWorldMapFlow;
  children [825E2168] the HQ menu WSMenu, [825E216C] the mission list WSMission, [825E2204]
  MissionDetail, [825E2164] the map, [825E2174..2188] events); party select [825E21B8] (MSTopMenu,
  child [825E21B0] MSOrganize, the party list); battle [825E2074] (BSBattleFlow).
- A node's +0x10 is not cleared when it goes back to its own screen: TSMainMenu runs the device
  check as its child as soon as it opens, and MSTopMenu keeps its last child. Their phase says which
  is up: TSTitle +0x48 (1 Press START, 2 the menu), TSMainMenu +0x5C (1 the menu, 2 a child),
  WSMenu and MSTopMenu +0x3C (1 the menu, 3 a child). Cursors: TSMainMenu +0x40 (0 New Game, 1 Continue, 2 Option), WSMenu and MSTopMenu +0x30
  (count at +0x34).
- Dialogue and popups do not show in the tree; the input focus does: [[825E16E0]+0x120] is the
  dialogue manager [825E17D0] (vtable 82001844) during a dialogue scene, a message box (vtable
  82001A08) during a popup (Load?, Accept the mission?, Ready?, "... has joined the party."), else
  something else or 0. A message box's choices are UTF-16 strings of 0x10 bytes from +0x444 (index
  0 is drawn on the right: No, Back), +0x464 their count, +0x468 the selected one.
- Battle: under [825E2074] the player's turn is [825E20B0]; its child [825E201C] is the move wheel
  (whose child [825E2020] is the movement grid), [825E20C8] the free cursor, [825E20B4] the action
  wheel (an attack wheel when Light/Med/Hard is offered). An AI unit's turn is [825E2054] (children
  2058, 2060, 206C, 2070). Between units [825E2094]. Before the first turn [825E208C], with
  [825E20BC] the victory and defeat conditions (A), [825E20C4] the map overview (B starts the battle),
  [825E20C0]. [825E20B8] is entered from both wheels for wheel command 0x14 (from the code; taken
  to be the target picker, not seen yet, 2026-12-21: five battles never entered it); Special (0x15)
  goes to [825E1FD0]. Attacking does not leave the action wheel: the attack wheel aims at the
  highlighted enemy itself (its name and hit chances top right), each Light/Med/Hard queues a hit of
  a combo while AP lasts, and Back carries the combo out ("Combo 2, Damage 283"); the tree and the
  wheel labels stay the same throughout, so a script that presses A until something changes waits
  forever. The result: the battle
  event script (MapEvents_Run 8212B208) makes the flow's pending node [825E2090] or [825E1FD4] in two
  neighbouring commands; a lost battle went through 1FD4 (the DEFEAT banner with Retry / End
  Game; seen in the first battle and in "Hunt in the Forest 1", 2026-12-21), and a won one through 2090
  (current while the Stage Clear rank screen is up; "Hunt in the Forest 1", 2026-12-21). A unit's level-up screen mid-battle is not a node: the
  action wheel stays current with its +0x10 at 0xA (1 normally; seen once), and BSLevelUp [825E20A8]
  keeps its phase (2 up, 3 after) when it closes. The command wheel at
  [[825E1FC4]+84]+1A74 keeps its last labels after it closes, so use the tree, not the labels, to
  tell which wheel is up.
- The state folder serves one request at a time: two scripts on one folder overwrote each other's
  `req` (an answer never came). Game.peek now waits for an earlier request to be taken and asks
  twice, which makes a watcher and battle_driver.py on one folder workable, not safe; give each
  game one client where it matters.
- Not read yet: HQ's Find Work (the army list and its mission list, the job's details and the
  "Accept the mission?" popup) all show as world_map (path world_map/hq/world_map); only the popup
  is told apart. The load list's cursor is not in the first 0x100 bytes of LoadFileList [825E2200].
- Labels: the node classes' functions (Update confirmed where the node was seen running) and the
  globals (g_*, data rows) are in labels/retail_labels.tsv.
- Native (2026-12-21): most of the node functions found here were already native as short
  generated functions. tools/leafgen.py now also takes three longer ones it can translate
  (LARGER: MSOrganize_Draw 8215D0E8, MissionDetail_Update 82162BC8, AGApp_Frame 82177870, up to
  1000 lines each). They call GlobalManager_Get, which sf3_teststate.cpp hooks, so the leaf
  self-test cannot stub their calls: like the 1,264 others in that case they are checked against
  the recompiled code's calls and by playing. Two with loops are written by hand in
  src/hooks/sf3_scenes.cpp (src/sites/retail/scenes_sites.h): MSOrganize_Enter 8215BD08 and
  BSImpulse_Setup 82106430. `SF3_NATIVE_SCENES=check` runs the native body (without
  MSOrganize_Enter's closing sound call) and then the original on the same memory and compares
  what they wrote; `=off` runs only the originals. The rest stay recompiled: the Update functions
  are state machines with loops, vector copies (lvx128/stvx128) or too many paths for the
  generator.
- Checked 2026-12-21: `SF3_NATIVE_LEAF=check SF3_NATIVE_SCENES=check`, cold start to the first
  battle and 7 minutes of it: self-test 470,747 cases, 0 differ; game calls only the known race at
  82421DC8. `SF3_NATIVE_SCENES=check` with the party list opened: MSOrganize_Enter checked 3 times
  (two runs), 0 differences. Native play-tests: four battles (first battle three times, "Hunt in the
  Forest 1" from a later save, won by tools/battle_driver.py), no crash. BSImpulse_Setup was never
  called (which wheel command 0x18 is, is not known).

## Dialogue, message boxes and the shared screens (2026-12-22)

820D4E10..820E0010 and 8215FA28..82173218: 392 functions, all named, all but 11 native.

How they work:
- Dialogue scenes: DialogScenarioManager (825E17D0, 0x10F8 bytes), a state machine: load
  DIALOG\<id>.txt, load the background and the two speakers' pictures, show a line, wait. A shows
  the whole line, then the next one; Start skips to the end. +D10 the table of lines (0x28 bytes a
  row), +D38 the text player (its typewriter is DialogText_Update). The labels 820D4C58 and
  820D4CC8 "MotionPlayer_*" are that text player.
- Message boxes: MsgBoxManager ([GlobalManager+F8]) has a pool of five (0x4E8 bytes each: +444 the
  choices, +464 their count, +468 the selected one, +4DC the callback). MsgBoxManager_OpenV takes
  the text, _OpenMessage an id of TEXT\MsgBox.txt. Every screen has its own X_OnMessageBox callback.
- Drawing: nearly every 2D screen draws through Sprite_Draw (820DBB68: one scratch sprite at
  825E1B14 takes the position, size, colour and image each time), IconManager_ApplyIcon (820DCF08,
  12 kinds of icon) and the text drawer 821788B8. Alignment is one byte: low half left / centre /
  right, high half top / middle / bottom.
- UITransitionManager ([825E1FB8]) cuts the last frame into 40x20 tiles for the screen changes;
  UIHelpBar ([825E1FBC]) is the row of button hints; CTargetCurve ([825E1FC0]) the targeting arcs.
- Files: SLCheckDevice (825E2210) checks the storage device, then opens LoadFileList (825E2200) or
  SaveFileList (825E220C). Those two are the same code compiled twice, with the fields 0x10 apart:
  the native versions share one body and an offset table. Both work from the storage manager's
  fields at [825E2838] +F44..+F7F and +113C..+1143 (+1140 busy). Sf3Audio_GetManager (8217E160)
  returns that storage manager, not the sound one.
- Character detail: WSCharDetail (825E2214, 0x193B0 bytes), and the same functions for a unit in
  battle (BSCharDetail 825E20A0). +58 the page (1 status, with the turning 3D model at +18F70),
  +18EA4 the character, +18F74 the unit in battle. FormatStatusTexts and CollectStats fill the
  texts and numbers, the Draw*Page functions only lay them out.

Native versions: src/hooks/sf3_screens.cpp and its parts in src/hooks/screens/, sites in
src/sites/retail/screens*_sites.h. `SF3_NATIVE_SCREENS=off` runs the originals.

`SF3_NATIVE_SCREENS=check` compares every call (src/hooks/sf3_journal.h). These functions draw, load
files and play sounds, so they cannot simply run twice. The original runs for real while a journal
records each call it makes: target, arguments, the stack bytes behind pointer arguments, the result
and what it changed in the watched memory. Then the memory goes back and the native version runs
with its calls answered from the journal; it stops at the first call that differs. Compared: the
calls in order, the result, and the memory the function owns (its watch).
- Only a hooked function can be recorded. Generated and hand-written hooks do it themselves;
  screens_journal_sites.h adds pass-through hooks for the rest. A virtual call to a function
  without a hook shows up as "call N is to X, native Y", where X is something Y calls: add Y there.
- "The original made N calls, native 0" has mostly meant that the function reads something its own
  calls change and the watch leaves out, so the native version saw the new value.
- Not compared: writes to UI nodes the function finds during the call, and to memory it allocates.
- C runtime calls run again in the replay. One that writes to memory outside the watch must not:
  the message table's memcpy did, undid the original's work, and crashed the game later on.

Still recompiled (11):
- 820D8D38 MsgBoxManager_OpenV, 820D8EB0 MsgBoxManager_OpenMessage: variable arguments, passed on
  as the caller's saved registers.
- 820DD7F8 UITransition_UpdateDissolve: draws from rand(), so the check cannot run it twice.
- 820DE850 TargetCurve_Build, 820DF2D8 Matrix_FromBasis, 820DF500 UINode_SetBasisTransform,
  820DF8A0 UIGhost_Draw, 820DFE68 UIFollow_UpdateTransform, 8216E7C0 WSCharDetail_BuildModelMatrix,
  82170048 WSCharDetail_UpdateModelPose: VMX128 vector maths, which would have to match the
  recompiler's rounding exactly.
- 82170440 WSCharDetail_Init: the same (a vector length from vrsqrtefp's estimate).

Check runs of 2026-12-22 (`SF3_NATIVE_SCREENS=check`): options, load and save lists, HQ, equipment
room, all character detail pages, Converse, briefing and battles. The last run of each route had no
differences and no crash. Converse found one mistake in the check itself (the playing music's name
was not watched); fixed and run again.

Native but never reached by those runs, so only compared by reading: ColorFadeList_HasType and
_IndexOf, CutIn_Draw and _LoadAnimation, DialogRenditionStage_* (3, a debug screen),
DialogScenarioManager_Destructor, GameClearStage_Init, MissionTextTable_Destructor,
MsgBoxFrame_Draw9Slice, SceneLight_ApplyLights, _DetachLights, _Release and _SetLightParams,
SelectMenu_DrawItems, _GetFrameRect, _Layout and _MoveCursor, TargetCurve_ShowWhole,
UIAnimGroup_DrawTrail, _Release and _Update. Cut-ins, scene lights and unit animations belong to
Impulse and special attacks; a battle where those are used would cover most of them.

## Application, resources and saves (2026-12-22)

How eight areas of the game's own code work: the application and main loop, drawing and resource
files, movies and sound calls, save data and profile, global data, scene settings files, data tables
and stage objects. Every function in them has a name. "What is native, and how it was checked" is at
the end.

### The application and the main loop (82173858..82178B10)

main() (82179550) builds the platform object [825E7EB8] (vtable 82006918: screen 1280x720 in
[825C0A08]/[825C0A0C], 60 fps, time, D3D device creation) and the application AGApp [825E2484]
(vtable 820067FC; ctor 82176AA8, [1] AGApp_Init, [2] AGApp_Shutdown, [4] AGApp_Update, [5] AGApp_Frame).
AGApp fields: +0x130 the active world, +0x134 the camera, +0x138..+0x144 four fonts
(Font\HGRSMP360.ttf), +0x148 the input block (825E2444, filled by AGApp_ReadPad from the active pad).
AGApp_Init also makes the globals: MainScene [825E2344] (0x180 bytes, main.cpp), sound manager
[825E2834], movie [825E2830], profile [825E2838], video settings [825E2840], AppResMgr [825E89E0]
(files and textures; File_ReadAll), the worker singleton [825E2114], shaders [825E2468..247C].

MainScene [825E2344]: +0 the world drawn (MainScene_SetWorld), +8 the light (ambient floats +0x20..+0x2C),
+0xC/+0x10 screen size, +0x14 root path, +0x114 the AppFlow, +0x120..+0x14F camera vectors (copied each
frame), +0x160 fog on, +0x164 fog color, +0x168 fog distance, +0x170 world ambient. SceneSettings_Load
fills fog/ambient/post-process from a scene XML.

AppFlow [825E2340] (vt_AppFlow 82006728, base 82006710): +4 the running stage, +8 drawable, +0xC the next
stage number, +0x10 the current number, +0x14 a timer that reseeds the random generator (825E2360,
Knuth subtractive, Random_Seed/Random_Below). Each frame: AGApp_Update -> fade, sound, movie, profile
(sign-out returns to the title), pad -> MainScene_Update -> AppFlow_Update -> input update and
AppFlowBase_UpdateStage: create the stage (AppFlow_CreateStage by number), run stage vtable +8 until the
stage sets its +4, fade out (UITransitionManager [825E1FB8]), destroy it (+0x14) and make the next.
AGApp_Frame draws: MainScene_Draw (3D, fog) through the post-process callback, then AGApp_DrawOverlay
(2D: AppFlow vtable +0xC -> stage vtable +0x10). Scenes inside a stage are State/StateMachine nodes
(vtables 8200676C, 82006784). 2D UI uses Task (820066F4) -> Widget (8200679C: anchored position and
inherited color, dirty bits in +0x10) -> WidgetGroup (820067C8, child AGList at +0x38). Text_Draw
(704 callers) draws with font [AGApp+0x138+4*idx], aligned, offset by the video settings' safe area.
Also here: battle map grid meshes (GridMesh_*), actor placement/turning helpers, tile direction helpers.

### Drawing and resource files (82178B10..8217C9B8)

Singletons, each with a one-slot base vtable whose slot 0 is a static DestroyInstance that frees through
GameObject_Delete (8217C6F0: virtual dtor then the game allocator [825C8DB0+4]).
**Draw2D** ([825E17FC], vtable 8200697C): a pool list of 0x18-byte texture nodes {next, prev, id, tex, w, h}
(+0x3C pool, +0x48 used), +0x20/+0x24 1/texture size, +0x38 font; two static 4-vertex quads (stride 0x18,
colour at +0xC) at 825E2768 (always white, sprites) and 825E2708 (gradient fills, tinted sprites), drawn with
UIRenderer_DrawIndexedUP and indices 825C0A14. **LoadingScreen** ([825E1800], vtable 82006984): its own
thread (8217A110) that takes D3D device ownership while +8 (go) is set and draws the icon ICON\ETC\0607902
pulsing (alpha +0xA80, speed +0xA84) until +0xC (stop); [825E27C8] signals the device was handed back.
**XafManager** ([825E17F8], vtable 820069EC): six archive slots (names at 825C0A30, 32 bytes each:
PACK\BG, WORLD, ACTOR, FX, ICON.XAF, slot 5 an extra PACK\<name>); a start-up thread loads ACTOR, FX, BG, ICON
whole into 2 KB-rounded buffers (+0x44[i]), wraps them in memory streams (+0x5C[i], vtable 820069D4) and
parses archives (+0x74[i], 0x58 bytes, parser 821E13C8). **PostEffect** ([825E27D8]): bloom RGBA floats +0x50,
saturate +0x60, haze flag +0x70, haze phase/amplitude/speed +0x80/+0x84/+0x88, mode +0x90; colour fades use
globals 825E27DC..825E282C; the renderer is [825E27D4] with PostProcess.obj [825E27D0]; debug pages print
Bloom/Saturate/Haze and Fog/Light/Scene Ambient values. **TileHighlight** (battle+0x20, 0x120B8 bytes): five
0x20-byte layers, 512 tiles of 6 vertices. **JobQueue** ([825E2114], vtable 82006CB8): 16 event slots and a
worker thread running job vtable[0]. Also: main (82179550), LensFlare_Draw, ModelTint_* (save/restore material
colours through model/mesh visitor virtuals +0x4C/+0x38), and Sf3Media_Create/OpenMemory ([825E2830]).

### Movies and sound calls (8217C9B8..8217E720)

**Sf3Media** ([825E2830]): +0 the movie player (Sf3Movie_*), +4 a subtitle object (SUBTITLE\<name>.sub,
drawn for the player's position in ms), +8..+0x14 the display rectangle copied from [825E2840]+0x44.
**Sf3Audio** ([825E2834]; 8217CDD8, Sf3Audio_Constructor, is its constructor): +0 the BGM
player (XMP playlist of MEDIA\BGM\<name>.wma), +4 16 voices, +0x44 the wave bank MEDIA\VOICE\VoiceBank.xwb with
two bank voices +0x48, +0x50 100 wave slots (+4 name, +0x150 size, +0x1B0 temporary flag, +0x1B4 used), a 16 MB
physical buffer +0x1E0 with use +0x1E4 and mark +0x1E8 (permanent sounds below the mark, temporary ones above),
volumes +0x1F0 (BGM, permille/1000) +0x1F4 +0x1F8, BGM fade +0x1FC/+0x200/+0x204, queued song +0x208/+0x209,
playing flag +0x219 and name +0x21A. The tail of the range (8217E170..) belongs to the platform object of the
save area: pads, device selector, save enumeration; plus Camera_WorldToScreen and a model colour visitor.
8217E160 (Platform_Get) returns [825E2838], the platform object. RichPresence_ClearOtherUsers and RichPresence_SetMode0..2
(82181290..821813F8) call XUserSetContext on it, so they set rich presence contexts.

### Save data and profile (8217E720..82181000)

All functions are methods of one platform object at [825E2838] (created in 82177230, Platform_Init 82180688,
pumped every frame by Platform_Update 82180CD0, which reads XNotify and advances every async step by its
pending flag). Saves: one content item of type 1 (saved game) with the root name "save" (825C0B08) and the file
save:\savegame.txt (format in NOTES "Save file format"). Storage_WriteFile (82180960) creates the content
(XContentCreate, disposition 2), writes the block rounded up to 512 bytes, then sets the thumbnail and re-lists
the saves; its async path runs Storage_WriteFileOpen -> WriteFileFinish -> WriteFileClosed -> SetThumbnail*.
Storage_ReadFile (8217E720) mirrors it (ReadFileOpen -> Finish -> Closed). Fields: +0x14 user, +0x1C pads,
+0x38/+0x3C/+0x4C sign-in count/states/names, +0x250..+0x270 message box, +0x278..+0x2C8 achievement queue
(0x38-byte entries at +0x288; an award is dropped unless the loaded save +0x113C was created by that user),
+0x2CC/+0x2E8 profile read/write overlapped, +0x310 26 XUSER_PROFILE_SETTING copies (ids at 82006D88, the last
three TITLE_SPECIFIC1..3 hold the options), +0x720 read buffer, +0xF44 device id, +0xF70..+0xF78 save list
(XCONTENT_DATA 0x134 bytes), +0xF84.. write state, +0x1010 save file name, +0x1039 thumbnail path,
+0x1140..+0x1194 read state, +0x1198..+0x131C marketplace (DLC) enumeration and file read.

### Global data and resources (820C0000..820C7C50)

**GlobalManager (825E16E0)** owns every global object. GlobalManager_CreateAll (820C47F0) builds them and
GlobalManager_DestroyAll (820C5578) deletes them, each through a small `X_Destroy` helper
(destructor, then free through the allocator at 825C8DB0). Fields: +0 input (Input_*), +4 the 825E17FC
singleton (0x60, ctor 82179440), +8/+C 0x1400/0xA00 work blocks, +10 ease curves (EaseCurveSet), +14
camera view (0x130, CameraView_*), +18 sky box, +1C lens flare, +20 two overlays, +24 fade, +28 camera
shake, +2C..+70 description tables (CDescriptionManager: CHAR, SKILL, ABILITY, CLASS, TITLE, ITEM,
LEGION, DOMAIN00.., UISTRING .DSP), +74..+90 the data tables, +94 mission texts, +98 motions (50 direct
tables), +9C states (4 direct tables), +A0 state traits, +A4 level ups, +A8 battle dialogue, +AC roster,
+B0 a byte, +B4 battle map data, +B8 EventManager, +BC MissionManager, +C0 0x3834 block, +C4 progress,
+C8/+CC/+D0 model, animation and weapon-curve caches, +D4 FXManager, +D8 stage objects, +DC/+E0 plain
objects, +E4 scene lights, +E8/+EC UI modules ('Global' in +EC), +F0 dialogue box, +F4 DIALOG\Global.txt,
+F8 message boxes, +FC loader thread object (825E1800), +100 0x34 block, +104 0x124 object, +108 BGM,
+10C arrow system, +110 rich presence, +114 icons. GlobalManager_LoadAll (820C1368) runs once: UI init,
INIT.xaf, PARAM.XML, tables, missions, actor files. GlobalManager_ResetSceneState (820C01A8) clears the
per-stage parts.

**Tables** are classes with a virtual base (record size, count, records, min/max id at V+8..V+18) and an
id accessor object at V+4 whose vtable is {GetId, FindById, SetId}. The many small functions here are
the per-level constructors of each class chain, `X_Destroy` helpers, and this-adjusting thunks
(`*_Thunk<n>` subtract n; `*_VThunk` go through the virtual base offset at this-4).

**Resource caches** (+C8 models, +CC animations, +D0 weapon curves) are tables of {id, handle}:
ResourceCache_Acquire loads by number on first use through vtable slot 1 (paths `ACTOR|THING\MODEL\%07d.XXM`,
`\ANIM\%07d.XXA`, `ACTOR\WPNCURVE\%07d`; THING when id/100000 == 3), ReleaseAll gives them back.

**AppResMgr** (instance pointer at 825E89E0, ctor 820C6950, vtable 82000D58, 25 slots) is the game's file
and resource front end on top of the engine: root path (+4), path buffer (+104), default texture
extension (+204), file object (+208), read buffer (+210/+214, result {data,size} at +218), defer flag
+220, owner lock +224/+228 (callers take it before loading so the archive selection sticks), current
XAF archive +22C, XML parser +230. Slots: 1/2 root path, 6/7 light, 8/9 open/close archive, 10/11 model
node, 12/13 model, 14/15 animation, 16/17 texture, 18/19 extension, 20/21 XML, 23 call-if-not-deferred,
24 read whole file. Each loader tries the current archive first, then the disc.

**XML parameter loader**: GlobalManager_LoadParams (820C0358) reads MISC\PARAM.XML
through AppResMgr slot 20/21; the readers for its sections (sky box, lens flare ...) are in the next
area (820C7C50..).

### Scene settings files (820C7C50..820CB220)

The range has three parts. (1) Scene-setting XML readers: a sky box list ({count, 12-byte entries:
model, angle, RotationSpeed}) read from L"SkyBox" elements (Model number → S.XXM), updated (angle +=
speed·dt, wrapped at 360) and drawn with Z off; and the lens flare: textures ICON\FLARE\%07d.PNG from
L"Texture" L"ID", each with L"Spot" children (Pos, Size, Color) kept as 16-byte spots {texture, pos,
size, ARGB} in a spot set at flare+0x10 (+24 count, +28 capacity, +2C array), plus Pos,
IntensityMax/Min and BorderSize. The XML walker is the SkillXml_* API (Name, ReadInt/ReadFloat,
CountChildren, a child-callback walker 821239F0 that passes (node, context)). Params_ReadGameSettings
reads MISC\PARAM.XML (via GlobalManager_LoadParams): music numbers (TitleBGM, MarshalingBGM,
BattleWin/LoseBGM, ChapBGM1-5), BattleDialogueRange, AudioVolume entries (Type, V1..V5, 0x14 bytes
each at +0x38), BattleCursor (Speed, JumpMax, JumpThreshold, CamMoveThr, CamStopThr) and FloatUI/BattleUI
timings. (2) LevelUp_FormatGains builds the "learnt ..." text after a level-up from UI strings
9000/9001/9002. (3) A block of ~100 one-line accessors over GlobalManager (825E16E0): Game_* wrap the
progress block [GM+C4] (see NOTES "Save file format"), the roster [GM+AC] and the item-slot flags
(slot byte +1: 0x80 set by Game_SetItemSlotFlag80, 0x40 new, 0x20); Tables_* wrap the tables
(GM+2C CHAR.DSP, +30 SKILL.DSP, +34 ABILITY.DSP, +38 CLASS.DSP, +3C TITLE.DSP, +40 ITEM.DSP,
+44 LEGION.DSP, +70 UISTRING.DSP; +74 char, +78 ability, +7C skill, +80 thing, +84 item, +88 equip,
+8C legion, +90 domain, +98 motion, +9C state, +A0 state traits, +A4 level-up set) through each table's
virtual base V (V+4 id object: slot 1 FindById; V+C count, V+10 records); a .DSP record is {id,
text, text2}. The item table's +14..+40 are first/last record indices of the six id categories.
Finally Progress_* clear/copy helpers and two searches over 32 0x3C-byte records at +38E0.

### Data tables (820CB220..820CFCF0)

Besides the native table loaders/parsers (src/hooks/sf3_tables.cpp: text tables "Count n MinID a
MaxID b", a caption line, tab-separated rows; Aet = ANSI, Uet = UTF-16 .DSP texts), the range holds
generic id-index objects used outside the tables (map events, map layout, roster, motions): an index
has a vtable (slot 0 GetId or range size, slot 1 slot-of-id, slot 2 id-of-record), a TableRecords list
at +4 ({size, count, data}), min/max id at +10/+14 and at +18 either sorted {id, record} pairs
(SortedIdIndex_Build, qsort) or one pointer per id (IdSlotIndex_Build/Find). The second half is the
effects manager (.\Module\FXManager.cpp, singleton 825E1804, 0x3C4E0 bytes): 650 slots of 0x17C bytes
(engine effect object, vtable 8200134C), slot +160 state (0 free, 1 requested, 2 loaded/ready,
3 playing), +164, +168 play mode (1 normal, 2 fading), +16C effect id, +170 temporary, +174 loop,
+178 attached object; +3C4D8 slot count, +3C4DC temporary count. Requests (FxManager_AddRequest) are
sorted and loaded from %s%s%07d\ with .XXM model, .XXA animation, .XUV uv animation and .CSE files,
duplicates copying an already loaded slot; FxManager_Play starts a ready slot by id, Update advances,
Draw renders with colour writes on. Stage loading adds temporary requests, freed on unload.

### Stage objects and motions (820D3030..820D4E10)

Three systems. (1) The roster (GlobalManager+AC, 0xB8-byte CharStatus entries behind a virtual base,
+10 generals, 32 reserve slots): Roster_Build attaches each character with a nation to its saved
record; the campaign updates move characters of defeated nations (army flag) to nation 13/14 and
redistribute wanderers (14) to nations with room (legion byte 1 = capacity), Nation_Conquer hands
the loser's domains (progress +70, owner per domain) to the winner and recomputes the neighbour lists
from the domain table's five neighbour bytes; level-up tables from the set at GM+A4 are applied by id.
(2) The stage object manager (instance 825E1808, vtable 820016F0): StageObjects_Load opens
InGame\%08d.gwd (XML) and a state machine loads L"world"/L"ObjectSection" (the stage object, +1C)
and L"ClipSection" (clips, +20) in two passes, with loaders as function pointers (INGAME\%07d.XXM
models, INGAME\%07d.anm animations, effects through the FX manager); unload restores the camera and
frees temporary effects. ScreenRect draws the transition rectangles. (3) Motions: the motion table
(GM+98) holds up to 50 motion sets (0x3C bytes, id +20), each read from XML: L"Motion" Start/End
(frames × k) and L"Key" ID/Frame, indexed by id; MotionPlayer (vtable 82001798) plays sequences of
0x28-byte steps.

### What is native, and how it was checked

The native code is in src/hooks/sf3_appdata.cpp (sites in src/sites/retail/appdata_sites.h), with
additions in sf3_tables.cpp and sf3_stageobj.cpp; short functions are generated by tools/leafgen.
SF3_NATIVE_APPDATA=off runs the originals, =check runs both and logs every difference
("[sf3 appdata] ... differs"). A function that only touches memory is run twice and its writes compared.
A function that allocates, draws, plays or does file work is checked with the call journal
(src/hooks/sf3_journal.h): the original runs once with its calls recorded, and the native version is
replayed against that record. For a replay to be right, the OUT list of the function must name every
word that a callee changes and the function reads again; nearly all the differences found while
writing this were missing entries there. The hooks that only record are in appdata_journal_sites.h.

The check also puts back the first 4 KB of each block the original allocated: the replay gets the same
addresses, and a store that comes before a call fills the block would undo that call.

SortedIdIndex_Build and IdSlotIndex_Build fill the block they allocate themselves, so for them the replay
starts with that block zeroed and the whole block is compared too (FillsItsBlock). The replay runs qsort
for real as well as checking the call (CallAgain), because its result is part of that block.

Functions listed in src/sites/retail/appdata_unreached.h (and SF3_STAGE_UNREACHED in
stageobj_sites.h) have native code that no test session has
reached, so the original runs; check mode still compares them. Delete a line once a session has
reached the function with no difference.

Left as recompiled code:

- 82179550 main, 8217A110 (loading screen) and 8217C658 (job queue): the entry point and thread
  procedures; they never return to a caller that could compare them.
- 8217ACF8 XafManager_Constructor, 8217A1B0 LoadingScreen_Constructor, 8217C748 JobQueue_Constructor: each
  starts a thread that uses the object at once, so a check cannot put the object back and replay.
- 82180CD0 Platform_Update: takes notifications off the system queue, so it cannot run twice, and its
  import calls are not recorded.
- 82173E20 Camera_StickToWorld, 821764A0 Actor_RotateAboutSelf, 821765B0 Matrix_OrientTowards, 82177C28
  Camera_ProjectToScreen, 8217DE40 Camera_WorldToScreen, 820C5DC0 CameraView_Apply: vector unit (VMX)
  matrix math, whose rounding has to match exactly.
- 82179C40 LoadingScreen_AnimateIcon, 8217A518 ModelTint_Set, 8217B3D8 PostEffect_Init, 8217B768
  PostEffect_StartFade, 8217BB40 and 8217BB80 PostEffect_Get*ARGB, 8217BBC0 PostEffect_SaveState: VMX128
  colour packing with saturation.
- 820CC5F0 CDescriptionManager_Destructor and 820CD108 FxManager_Destruct: run only when the globals are
  deleted at shutdown, which no test session reaches.
- 820C0038 GlobalManager_Get, 820C7428 Input_Update and 8217BFF0 TileHighlight_Add: hooked for other work
  (sf3_teststate.cpp, sf3_battleqol.cpp, sf3_battlemove.cpp).


## World map, title and party select (2026-12-22)

Everything outside battle that is not a shared screen: 8212EE40..8215FA28 (world map events,
missions, stage and screens, logo and title, party select) and 82173218..82173858 (game clear). All
501 functions have a name (made up from what the code does unless marked confirmed). How the parts
work, read from the code; "seen" marks what a running game showed.

**Stages and nodes.** The app's flow [825E2340] runs one stage at a time. A stage's table: [0]
destructor, [1] Load, [2] Update(f1 seconds), [3] Render (3D), [4] Draw (2D), [5] Destroy. A stage
ends by writing the next stage's number with 82174418 (1 battle, 2 world map, 4 title, 5 party
select) and setting its own +4. A scene node's table: [0] destructor, [1] Destroy (frees the one
instance), [2] Enter, [3] Exit, [4] Update, [5] Draw. Each class has an `X_Create` that makes the
instance on first use and returns it, so it is also the getter; a parent's constructor calls it for
each child. Most screens keep a phase and a requested phase: other code sets the request, the next
Update takes it. Many screens never use the child slot and run their sub-screen from their own
Update and Draw.

**Events** (EventManager [825E211C]; EVENT\GAMEFLOW, STORY, SHOP, UITALK and UNIQUE.XML). An
`<Event>` has `<Condition Type Para1 Para2>` and `<Action Type Para1 Para2>` lists, kept as 8-byte
entries in two pools (+4, up to 1500 conditions; +2EEC, actions); the events are at +5DD4 (count
+5DD0, 24 bytes each, at most 300). Conditions form an expression: type 1 negates the next one, 2
and 3 open an OR and an AND group, 9 closes it; the others test the story stage, counters, armies,
characters and missions. EventManager_RunAll tries every event that has not happened yet, once a
month and from the event nodes, and runs the actions of those that hold (a character joins, missions
unlock, war mode, money, flags). The state is saved in the progress block (+1224).

**Missions** (MissionManager [825E2120]; MISSION\MISSION.XML). Records of 0x8C bytes: id, group, how
it is offered (random, army, story), target army, money, the battles in order (`<Campaign>`),
rounds, client. Its saved part is progress block +1E4 (accepted count, current job, battle index,
cleared counters, mission states, offers). Each month MissionManager_GenerateJobs builds the offers
from the enabled groups and the armies still alive. After a battle MissionManager_AdvanceStage goes
to the mission's next battle; after the last one MissionManager_CompleteMission pays the reward.

**The war between the nations** (NationWar [825E2124]). WorldMap_AdvanceMonth moves the calendar,
then the events, then NationWar_SimulateMonth: in war mode random attacks, weak armies more often,
each taking the loser's land and sometimes ending the nation; later also skirmishes that only change
army strength. The world map then plays the month's battles one by one (announcement, arrows on the
2D map, the 3D map moves there, the ruin screen for a fallen nation). WS2DMap_* is the coloured 2D
map (Map2D.uia: 40 regions, 11 nations), WorldSceneManager_* the 3D one, CameraCtrl_* its camera.

**The world map's screens** (nodes under WSWorldMapFlow [825E2194]). The month opens with
WSPerformance1, WSRoundOpen (the war's battles), WSPerformance2 (the month's event), then WSMenu,
the HQ menu (seen):
- Find Work: WSMainMap, the armies' locations. A lists the location's jobs (WSMission, then
  MissionDetail); two more buttons open the 2D map and WSCountryStatus (the nation's date, leader
  and description, then WSCharList, its characters).
- Mission: WSMission with the jobs already accepted. Accepting one plays the briefing
  (WSPerformance3) and goes on to party select.
- Eq. Room: WSArrange, the party's list; A opens WSChangeEquip (slots, items, a before and after
  comparison) or, in its other mode, WSEquipCustomize (attribute points and level-ups; the battle's
  BSLevelUp is the same screen). WSEquipList lists everything owned.
- Smithy: WSForge (0x77000 bytes): buy, sell and forge from up to three materials.
- Converse: WSCharTalk, conversations not heard yet first. Data: options, save and quit.

**Logo and title.** LogoStage loads the four logo movies into memory while a thread loads the game's
data, plays them, then the opening movie. TSTitle shows Press START; TSMainMenu's list cursor is at
+0x40 (+0x40 the previous row, +0x44 the current one), it plays the opening movie after a while
without input. New Game resets the progress and plays the opening event (WSPerformance4), which
starts the first battle.

**Party select** (MarshalingStage [825E21A8]). MSTopMenu is the menu, MSOrganize the list: a doubly
linked list of 0x18-byte nodes with the mission's fixed members first, then the chosen ones, then
everyone else in roster order; at most six in all. MSSceneManager shows the chosen characters in 3D
behind it. Backing out (MSRetreat) costs a tenth of the mission's money.

**Game clear.** GSFlow plays the staff roll movie, then offers to save; saying yes counts the clear
and resets the progress but keeps the records.

**The native code.** `src/hooks/sf3_worldmap.cpp` with the parts in `src/hooks/worldmap/*.inc`: 188
functions by hand, one line each in `src/sites/retail/worldmap_*_sites.h`. 23 longer functions
without loops come from tools/leafgen (`kLarger`), like the short ones. `SF3_NATIVE_WORLDMAP=off`
runs the originals, `check` compares. How the check works: the original runs and every call it makes
to a hooked function is written down (`src/hooks/sf3_journal.*`); then the memory the function may
write (its watch, `W_...`) is put back and the native version runs, but its calls are only compared
with the list and get the recorded results. So nothing happens twice. When adding to it:
- The watch must also hold what the function READS and a callee changes (cursors, "next phase", a
  node an animation moves), else the native run sees the later value. Nearly every difference was
  this.
- A callee without any hook is not in the list and its own calls show up instead: give it an
  `SF3_JOURNALED` line in `worldmap_journal_sites.h`. Comparators called by qsort are not recorded.
- Bytes behind the end of a string or table on the stack are compared too: leave that pointer out of
  the call's mask (Font_DrawText, one help bar call).

Tested 2026-12-22/23: an offline random test of all 188 against the recompiled code with stubbed
callees (250 runs each and 1200 for the 39 with the most branches), then check mode in the game:
load, title, all HQ items, the maps, country status, party select, sortie, and month changes with a
conquest, a fallen nation and random attacks. The last runs compared 233,000, 166,000 and 64,000
calls without a difference; 174 of the 188 were reached. Only offline: AreaIndicator_ReadAreas and
RefreshMarkers, CameraCtrl_SetTargetAngle, MSOrganize_DeselectNode, NextChar and PrevChar, six
MissionManager functions (offers of special missions), WSArrangeSelect_DrawMenu and
WSForge_DrawStatPanelForge. Then native runs without a crash through the same screens, three month
changes and a battle. One known harmless difference offline: WSChangeEquip_Update reads the arrow's
target before two calls that never change it.

To see a month change without winning a battle: back out of party select and keep
[[825E16E0+C0]+37A0] (came back without a result) at 0 while the world map loads. [825E2120]+773C
must then point at a mission record; the game reads it without a test.

Left recompiled:
- CameraCtrl_ApplyToCamera (8212FCB0), CameraCtrl_Update (8212FE98), MSSceneManager_Constructor
  (8215DEC0): long vector unit matrix code, no gain in readability and easy to get slightly wrong.

## Battle combat: the AI, attacks and effects (2026-12-22)

All 296 functions of 8210A020..8211CC58 (three areas: battle AI, battle actions, battle effects) have a
name, and all are native: 131 of them as readable C++ here, the rest from before. The code is in
src/hooks/sf3_battlecombat*.cpp (lists in
src/sites/retail/battlecombat_*_sites.h): `_ai` (the AI's states, targets, boost points, attack areas),
`_plan` (the AI's decision, AiPlan_Actions), `_actions` (attacks, results, turn order, rewards), `_effects`
(units flying and
being pulled, effect tasks). `SF3_NATIVE_BATTLECOMBAT=off` runs only the originals.

### Checking native code call by call (src/hooks/sf3_trace.h)
The older checks run both versions on the same memory, so they leave out functions that play sounds, draw
random numbers or allocate. This one runs the original once, for real, from a copy of its recompiled code
that records its own loads, stores and calls (tools/tracegen.py writes
generated/retail/sf3_trace_orig.inc from generated/retail; game code, never committed). The native version then runs
on the record: loads give what the original saw, stores stay in the record, each call must be the
original's next call with the same arguments and is answered with what that one returned. Stores must match
between every two calls, and so must locals whose address a call gets. The game's state always comes from the
original.
- In the game: `python3 tools/tracegen.py`, build, `SF3_NATIVE_BATTLECOMBAT=check`. A build without the file runs the
  originals and says so in the log. Every function the game calls is checked on every call.
- Without the game: `tools/tracecheck/run.sh ai|plan|actions|effects|all [--cases N] [--seed S] [--uncovered]
  [name ...]`
  runs both on made-up memory, arguments and call results (10,000 cases per function by default) and counts the
  original's branch targets reached; `--case K` repeats one. It takes about a minute for a group and needs no
  build of the game.
- `plan` is one 20 KB function that random memory hardly gets into, so tools/tracecheck/planning.cpp makes up a small
  battle for it (units, cells, tiles, shapes, skills) and answers its calls within their limits; one case in
  eight stays random. Small locals side by side in its frame are listed with their sizes (trace::Locals).
- A native version must not read a local again where the original kept it in a register: on the record it may
  get a later value.
- To use it for another area: write the code with sf3::traced's Load, Store, Call and Frame, list it in a sites
  file, and give tools/tracegen.py that list.
- What it cannot tell: the made-up memory is random, so objects may overlap or be null. Differences only at addresses
  near 0, or where two pointers are the same object, are not mistakes; tracecheck counts those with an unaligned
  object apart. A native version run on its own is not timed or run on other threads by the check.
- Planted mistakes (a wrong constant, unit, flag, or value in a local vector) are all found within 10,000 cases.
- Results: offline, all 131 agree, apart from a few made-up cases with null or overlapping objects. In the
  game (POW Rescue, 25 minutes) 9.9 million calls of 100 of them gave no difference, and the same battle ran as
  long with the native versions and no crash. The test
  driver did not win it.
- AiPlan_Actions came after that: over 10,000 made-up cases (six seeds) without a difference, at most 1,205 of its
  1,230 branch targets reached in one run. In the game the same battle ran to its end once checked (6 minutes, 5.2
  million calls of 96 functions, no difference) and twice native, no crash in the battle.
- Open: the first of those native runs left a crash report about when it was stopped with SIGTERM, back at the battle
  preparation menu (none in the log a minute before). The log was deleted before anyone read the stack, so the
  cause is not known. A second native run and six stops at that menu ended cleanly. If it comes back, keep the log.
- Not yet seen in the game, only offline: AttackArea_AddTiles, AttackArea_Line, AttackArea_LineTile, AttackLine_FirstUnit,
  AttackRange_LineTile, AttackRange_LineTiles, AttackShape_UnitAt, BSAIWarp_Update,
  BattleAttack_CollisionDamage, BattleAttack_CureAilment, BattleAttack_DelayedHit, BattleAttack_Heal,
  BattleAttack_ObjectBlast, BattleAttack_RestoreSp, BattleFx_CollisionHit, BattleSkill_AttributeBuff,
  BattleSkill_Buff, BattleUnit_EnvDamageScale, Battle_PlaceMarker, Battle_Rank, Battle_RankTurnScore,
  Battle_RecordStats, Battle_StartBonusTurn, BoostPoints_SetEffectsFlag, EffectPull_Begin, EffectPull_Move,
  EffectPull_Settle, EffectPull_Update, FxGroup_DrawChildren, Skill_UnusableReasons.
- One of 14 starts of this build (4 with `off`) hung on the way to the battle ("... has joined the party", the
  game thread waiting
  for a lock), with only two matrix functions of this section called until then. 8 repeats, half of them with `off`,
  did not. Not explained; if it comes back, take the stacks (gdb needs the game to call PR_SET_PTRACER).

### The AI's turn
BSAIThink [825E1FCC] (update 821116B8) sets the movement grid up and calls AiPlan_Actions (8210C5D0), which picks
the tile, the target and the attack, boost point or ability; BSAIAct [825E2058] then carries the plan out in
phases (+10: 5 use an ability, 4 attack, 3 move, 2 skill, 1 done), each through a state of its own: BSAIMove
[825E2060] walks the grid's path, BSAIWarp [825E2064] moves a large unit out of sight, BSAIStep [825E2068] moves
a large unit with the battle's mover (+68), BSAITarget [825E206C] shows the forecast and attacks, BSAIWait
[825E2070] uses an ability (its name is misleading). A grid cell during planning: +3 bit 0x80 reachable, +4 its cost,
+5 danger or bonus, +6 the threat score (AiGrid_ThreatScores: how near the other side's units are), +7 the
distance to the plan's units.

Boost points (table at battle objects +78, up to 16 entries of 12 bytes: +0 row, +1 column, +3 active, +4 type,
+8 effect) come from the map's XML. At the start of a turn BSBoostPoints [825E2088] gives a unit standing on one
HP +50, HP +20 for all allies, SP +100, SP +50 for all allies, gauge +3 or morale +100 (types 0 to 5). The AI adds
their worth to the tiles.

The tiles of an attack: the range (where it can be aimed) has shapes cross, short cross, diamond and line;
the area (what it hits, AttackArea_Tiles) is 1 the target, 2 two tiles in line, 3 a sweep of three, 4 a
diamond round the target, 5 a band in one direction. Height rule: 0 the same, 1 up to 2 apart, else any.

### An attack
The battle ([825E1FC4] +C) starts with the current attack, 0x8E0 bytes cleared for each: +4 the experience it earned,
+8 and +C up to 32 items, +8C the attacker, +90 the action's type (6 a delayed hit), +94 mode (1 the actor keeps
its turn),
+A0 the push direction, +B0 the number of targets, +C0 their results (0x50 bytes: +0 bit 31 it hits, +4 damage,
+10 push,
+20 reaction, +40 the target). BattleAttack_Start rolls each target's result (Rules_ActionResult),
BattleAttack_PlayDodges plays the misses, BattleAttack_Finish applies the rest (BattleAttack_ApplyHit,
BattleAttack_DealDamage, BattleAttack_CheckDefeat), gives SP and leader points and rebuilds the turn order. Healing,
SP, cures and buffs earn the player's units experience by level difference (Rules_LevelDiffScale) and luck (+274).
Units and map objects share +4 HP, +30 flags (0x10000000 defeated or broken) and +40 kind (1 unit, 2 object).

After the attack: +8E0 the battle's record in the save (+92 turn, +94 morale, +96 leader points, +98 hero gauge,
+9A and
+9C kills, +9E allies lost, +A8 to +B4 streaks and combos; Battle_Rank turns them into 0 to 4), +8E4 the acting
unit, +8EC its place in the order, +8F0 how many, +8F4 the order with the next round's right after it. The order goes
by speed; condition 1 goes first, ailment 5 last.

### Effects
Everything is a task: +4 kind, +8 state (0 ready, 1 running, 2 done), +C the state asked for; slots 2 update, 4 ask,
5 apply, 6 start. Task_Run is 820F4988. EffectFloat throws a unit, EffectPull drags one (0xA0 bytes, phases at +90,
colliding units and objects take damage), FxCallback is a timer that calls a function, FxDelayedHit hits again after
0.45 s, FxGroup holds other tasks. BattleFx (battle objects +34) has pools of ten each (+E4), the group running now
(+11C) and the next (+118); the battle waits while FxTasks_IsBusy. A batch of hits (BattleFx_BeginHitBatch,
_ApplyHit, _EndHitBatch) is sorted along the push, the farthest first, so pushed units do not run into each other.

### Left recompiled
AiPlan_Actions (8210C5D0, 20 KB in one function, two thirds of the AI area): the AI's whole decision. It can be done
the same way, but is a piece of work of its own.

Open: one start froze (2026-12-22). On the way to the first battle, at "Cassius has joined the party", the
game thread waited on a lock; no stacks were taken. It has not come back: 8 repeats, then 20 starts with
SF3_NATIVE_BATTLECOMBAT=native and 20 with =off, all reached the battle. Whether it is this code or an older
bug is unknown. If it happens again, take the stacks of every thread (gdb, thread apply all bt) first.

## All five areas together: the test after the merge (2026-12-23)

One battle per area in check mode (200 s each) on the merged build, 0 differences: battle UI 2.73 million calls,
battle AI 2.8 million, screens 2.28 million, app data 1.3 million, world map 24,000. A tour of the HQ screens:
world map 86,000 calls and screens 351,000, 0 differences, and once with everything native, no crash. A native
battle of 45 minutes: 137 turns, all finished.
A native battle won: victory, level-ups, the rank board, the dialogue after it and back to the HQ, no crash (the
test script heals the party and sets the enemies to 1 HP).

With AiPlan_Actions merged as well: 5 minutes of battle checked (4 million calls, 0 differences), 5 minutes native, and
eight stops with SIGTERM during a battle, no crash report. The one left by a stop at the preparation menu (see
"Battle combat") did not come back, but these stops were not at that menu.

A stuck enemy turn that is not a bug: a test script that writes a unit's position while that unit walks its path
leaves BSAITurn waiting for ever (the game still draws). The recompiled original does the same
(SF3_NATIVE_BATTLECOMBAT=off, on the third try). A script must not move the acting unit, [[825E1FC4]+C]+8E4.

### The AI's decision (AiPlan_Actions, 8210C5D0)
In this order, for each decision (attacking and then walking away are two):
1. The tiles in reach get a value (1 to 127, over bit 0: the unit is there). Each enemy whose attack reaches a tile
   takes 1 to 10 off, by the damage it would do; boost points add. +5 danger starts at 40: +2 for each lower tile
   beside it, more for closed or steep sides, less for allies beside it.
2. After its attack a unit that may move again goes to a tile with a better value, but not if it fights at close range
   and was hit. With standby ability 39 and under a quarter of its HP it uses that or keeps the gauge for it.
3. It heals or cures itself if that is worth it: heals over 60% only at 40% HP or less, over 40% at 60%, others at 80%.
4. Actions: the attack, the anti-air attack (4), the attack on the unit it launched (5), own skills (8 to 10) and
   skills from equipment (11 to 13). An attack's score is its damage per gauge, up to 30% more for the target with the
   least HP left, more for an ailment the target does not have. A defeat also counts by the harm that unit could do.
5. Every tile an action can be done from is offered to AiPlan_Offer. Factors: 0.5 for a close attack from another
   height, 1.05 for a launch or push the next attack can follow, 0.2 if it cannot or if the gauge does not come
   out even, 1.2 to 1.4 for pushing a unit off a ledge, into an object or into another unit, 0.5 into an ally.
6. The best action is taken, after a buff of its own if one helps. Else a support ability, else a walk: to the best
   boost point, to the safest tile, or toward the nearest enemy.
