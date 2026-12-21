# SF3 port roadmap: launcher and features

Modelled on [SpartanPort](https://github.com/FelipePrado0/SpartanPort) (a PC port of God of War III
from PS4, with a Rust/iced launcher). Its runtime is different from ours, so this list keeps the
features that make sense for an Xbox 360 recompilation on ReXGlue 0.14.

**Cost** says where the work comes from:
- **S (setting):** ReXGlue already has it as a setting. It only needs a place in the launcher.
- **C (code):** new host code in `src/`, without reverse engineering the game.
- **R (RE):** needs reverse engineering of the game first: find the code or data, then hook or patch it.

Status: `[ ]` todo, `[~]` partial, `[x]` done.

---

## 0. Foundations (done)

- [x] Boots, renders, keyboard input, sound effects (setjmp/longjmp fix, audio barrier fix)
- [x] Battle and background music (XMP playlist player, `src/sf3_bgm.cpp`)
- [x] Runs with no arguments (default game folder and keyboard mode, `src/main.cpp`)
- [x] Private git repo

## 1. Launcher

**Decided: in-process ImGui launcher (option A), built in `src/sf3_launcher.cpp`.**

| Option | Pros | Cons |
|---|---|---|
| **A. In-process ImGui launcher (recommended)** | One binary. Reuses ReXGlue's SDL3 window, ImGui and settings registry, so every setting below is the real setting with the real type and range. Writes `sf3.toml`, which the game reads anyway. | Has to run before the title loads, so we must confirm the app can show a UI first and then load the game (`title.entry` / `TitleRuntime::Load`). |
| B. Separate Rust + iced app (like SpartanPort) | Pretty, fully separate, can update the game binary. | Second toolchain (Rust). Duplicates every setting name, type and range by hand. |
| C. Python/Qt or web launcher | Fast to make. | Extra runtime to ship. Same duplication as B. |

Launcher items:

- [~] **Home**: cover art (from the disc's icons), title and version, **Play**, quick settings
      (resolution, fullscreen, frame limit, volume). Cost: C. Done except cover art.
- [x] **Game folder** picker with validation: the folder must hold `default.xex` and
      `360Resource/`. Remember it in `sf3.toml` (`title.game_root`). Accept a mounted disc, a copied
      folder or an ISO (`title.game_root` takes GDFX images). Cost: S + C
- [ ] **First run**: detect the disc automatically (`/run/media/*/SF3`, common folders); explain
      what's missing if it's not found. Cost: C
- [x] **Settings pages** that mirror the sections below (Graphics, Audio, Controls, Game, Advanced),
      with "applies on restart" marks for init-only settings. Cost: S + C
- [x] **Play directly** (`--sf3.skip_launcher=true`, or the Advanced page toggle). Cost: C
- [x] **Log** button (opens the newest `logs/sf3_NNN.log`). Cost: C
- [ ] **Launcher scale** (Auto, 1x, 1.5x). Cost: C
- [ ] **Launcher language** (English first; strings in one file so translations can be added). Cost: C
- [ ] **Check for updates** from the GitHub releases (only once we publish releases). Cost: C

## 2. Graphics

| Feature | How | Cost |
|---|---|---|
| [ ] Window / borderless / exclusive fullscreen | `ui.fullscreen`, `ui.fullscreen_exclusive` | S |
| [ ] Monitor choice | `ui.monitor` | S |
| [ ] Window size | `ui.window_width/height` or `ui.resolution` | S |
| [ ] Internal resolution (1x to 8x) | `gpu.resolution_scale_x/y` | S |
| [ ] Reported video mode (720p, 1080p) | `ui.video_mode_width/height`; check how SF3 reacts | S + test |
| [ ] VSync | `gpu.vsync` | S |
| [ ] Frame rate limit | `gpu.frame_limit` | S |
| [ ] Anti-aliasing (FXAA, FXAA extreme) | `gpu.xenos.swap_post_effect` | S |
| [ ] Anisotropic filtering | `gpu.anisotropic_override` | S |
| [ ] Letterbox / stretch / aspect | `gpu.xenos.present_letterbox`, `present_aspect` | S |
| [ ] GPU choice (multi-GPU laptops) | `gpu.vulkan.device` | S |
| [ ] Background shader compiling, shader cache | `gpu.xenos.async_shader_compilation`, `store_shaders` | S |
| [ ] Performance overlay (FPS, frame time) | ReXGlue debug overlay (F3); maybe a slimmer custom one | S / C |
| [ ] Higher frame rate (60 fps unlock) | Find the game's frame pacing and timing; strategy games often tie logic to frames | R |
| [ ] Ultrawide (21:9, 32:9) | Patch the game's projection and UI layout | R |
| [ ] Upscaling (FSR) / sharpening | Not in ReXGlue; would be a post-process pass in the presenter | C (large) |

## 3. Audio

| Feature | How | Cost |
|---|---|---|
| [ ] Master volume | `apu.gain` | S |
| [ ] Music volume | `SF3_BGM_GAIN` today; make it a real setting (`sf3.music_volume`) | C |
| [ ] Effects/voice volume | Scale the game's mix in the render callback, or find the game's own volume variables | C / R |
| [ ] Mute when unfocused | `apu.mute_unfocused` | S |
| [ ] Stereo downmix | `apu.force_stereo` | S |
| [x] Music from the .wma files (not the .wav twins) | Bundled FFmpeg (`src/hooks/sf3_bgm.cpp`); the .wav is the fallback | done |
| [x] Battle music | `src/sf3_bgm.cpp` | done |

## 4. Controls

| Feature | How | Cost |
|---|---|---|
| [~] Keyboard as gamepad | `hid.mnk_mode` (on by default) | S |
| [ ] Keyboard remapping screen (press a key to bind) | 24 `hid.keybind_*` settings, alternatives with `,` | S + C |
| [ ] Reset keys to defaults | Reset each `hid.keybind_*` | S |
| [ ] Mouse as right stick, sensitivity | `hid.mnk_mouse`, `hid.mnk_sensitivity` | S |
| [ ] Controller support and mapping file | SDL3 + `hid.sdl.mappings_file` (ship `gamecontrollerdb.txt`; the log says it's missing) | S |
| [ ] Stick dead zones | `hid.left/right_stick_deadzone` | S |
| [ ] Vibration | `hid.vibration` | S |
| [ ] Input in background | `hid.background_input` | S |
| [ ] Mouse support in menus (click to select units/tiles) | Map clicks to the game's cursor | R (large) |
| [ ] Button icons (Xbox / PlayStation / keyboard) | Swap the game's button textures; a mod pack could do it | R / mod |

## 5. Game options and quality of life

| Feature | How | Cost |
|---|---|---|
| [~] Game language | Both the devkit and the retail disc are English-only (`360RESOURCEEN\` hard-coded, no other text set). Japanese needs the Japanese disc (a separate release) recompiled as a third build | R (new disc) |
| [x] Devkit and retail discs | Two executables (sf3, sf3_retail); the launcher detects the disc and starts the right one | C |
| [ ] Skip intro logos and movies | Hook the movie player or patch the boot sequence | R |
| [ ] Faster battle animations / speed toggle | Find the battle timing; a hotkey for 2x/4x | R |
| [ ] Cheats menu (gold, items, unit stats) | Find the save/state structures; an ImGui overlay tab | R |
| [ ] Debug menus left in the build | The XEX is a `ReleaseXBOXNDTool` build with debug strings; look for a hidden debug menu | R |
| [ ] Pause when unfocused | Host side; stop the guest clock or mute | C |

## 6. Saves

| Feature | How | Cost |
|---|---|---|
| [x] Saving works | ReXGlue `app.user_root` (`user/` next to the binary) | done |
| [ ] Custom saves folder | `app.user_root` | S |
| [ ] Save backups before each start (keep the 10 newest) | Copy `user/` content in the launcher | C |
| [ ] Import/export saves (Xenia, real console) | Convert between formats; Xenia uses a similar layout | C |

## 7. Mods and patches

| Feature | How | Cost |
|---|---|---|
| [ ] Loose-file mods folder | `title.game_vfs_overlay`: a folder whose files replace the disc's (textures, sounds, text) | S |
| [ ] Several mods with an order and on/off switches | Launcher merges `mods/<name>/` into one overlay | C |
| [ ] Patch list (frame rate, skips, fixes) with on/off | A `patches.toml` of named hooks/byte patches, read at start | C + R per patch |
| [ ] Title update | `title.update_root`, if SF3 had one | S |

## 8. Achievements and presence

| Feature | How | Cost |
|---|---|---|
| [x] Achievements overlay | ReXGlue's (F7, and Achievements in the in-game menu); SF3's 40 are read from the XEX's XDBF (docs/ACHIEVEMENTS.md) | S + test |
| [x] Achievement pop-ups | ReXGlue's toast, drawn by the native renderer too; unlocks saved in <user>/achievements | S + test |
| [ ] Discord Rich Presence ("In battle: chapter 2") | Discord SDK; needs game state from RE for detail | C (+R) |

## 9. Linux desktop integration and packaging

| Feature | How | Cost |
|---|---|---|
| [ ] Release build (not Debug) | `linux-amd64-release` preset; faster | S |
| [ ] Menu entry (`~/.local/share/applications/sf3.desktop`) with icon | Launcher toggle | C |
| [ ] GameMode / MangoHud toggles | Start through `gamemoderun` / `mangohud` when installed | C |
| [ ] Wayland / X11 choice | `ui.sdl.video_driver` | S |
| [ ] Add to Steam (non-Steam shortcut) | Write `shortcuts.vdf`; Steam must be closed | C |
| [ ] AppImage / tarball release with the shared libraries | Bundle `lib*.so` and the binary with an rpath | C |
| [ ] Windows build | ReXGlue supports Windows (D3D12/Vulkan); needs a Windows toolchain | C |

## 10. Stability (keep going in parallel)

- [~] GPU assert on exit (`command_processor.cpp:638`): only when killed by a signal; the in-game Quit exits cleanly
- [ ] `__imp__Refresh` stub: find what the game expects
- [ ] Missing loose files (`fx\*.xmo`, `.XUV`, `.XXA`, `SUBTITLE\*.sub`): confirm they're optional
- [ ] Full playthrough testing: note every crash, glitch and missing sound in `NOTES.md`

---

## Suggested order

1. **Graphics, audio and controls settings** in a config file and the F4 overlay: most are S items,
   so the game becomes configurable quickly even before a launcher exists.
2. **Launcher decision** (option A, B or C), then the launcher shell: Home, game folder, Play.
3. **Settings pages** in the launcher, reusing step 1.
4. **Saves**: backups and custom folder.
5. **Mods folder** (`title.game_vfs_overlay`), which also makes later fixes easy to ship as files.
6. **Release build and Linux integration** (menu entry, AppImage, Steam).
7. **RE features** one at a time: skip intros, 60 fps, battle speed, cheats, ultrawide.

## Native renderer (replacing ReXGlue's Xenos GPU emulation)

Goal: draw the game with host Vulkan calls made from its D3D calls, instead of ReXGlue replaying
the PM4 command stream and emulating EDRAM. The model is UnleashedRecomp (`gpu/video.cpp`: about
42 hooked D3D functions, shaders translated ahead of time by XenosRecomp, the plume RHI).
ReXGlue's renderer stays as the fallback until the native one draws everything.

- [x] **1. Inventory (R).** What the game draws with (NOTES.md, "Native renderer inventory").
- [x] **2. Name the D3D API (R).** Counting tool (`SF3_D3D_COUNT=1`), 60 functions named with
  calls per frame on a menu, the hub and a battle: draws (menus and battles share the same four,
  which flush the changed state then write the draw packet), shaders, constants, textures,
  declarations, streams, render targets, resolve, clear, tiling, present, blend, depth and
  viewport states, locks, and the creation functions (NOTES.md, "Native renderer step 2").
  Left for later: one state bit (82188440) and some internal allocators.
- [x] **3. Translate the 45 shaders (C).** XenosRecomp (MIT) fetched; its translator builds without
  DXC in tools/xenos, with tools/xenos/sf3.patch for SF3's POSITION2 input and 1D lookup texture.
  All 45 distinct shaders in the 7 effect files translate to HLSL and compile to validated SPIR-V
  with Microsoft's DXC (NOTES.md, "Native renderer step 3"). Shader-by-shader checking moves to
  step 5, where each screen is compared with the emulated picture.
- [x] **4. Host renderer skeleton (C).** Done: `SF3_NATIVE_GPU=1` (retail build) runs ReXGlue's
  null Xenos driver and our own plain-Vulkan renderer (src/native/sf3_native_gpu.cpp): its own
  instance, device and FIFO swap chain on the window's X11 or Wayland handles, presenting a
  cleared frame from its own present thread, with ReXGlue's ImGui overlays (the launcher, the
  in-game menu, the FPS counter) drawn on top through ImGui's Vulkan backend (NOTES.md, "Native
  renderer step 4"). The main build translates and compiles the shaders from the extracted
  effect files (cmake/sf3_shaders.cmake) and the renderer loads all 45 at start.
- [~] **5. Resources (R+C).** Textures (Xenos tiling and formats to host, BC passthrough), vertex and
  index buffers (byte swap), vertex declarations, render targets without EDRAM, resolves as copies,
  no predicated tiling (one pass, as `sf3.battle_msaa` off already does).
  Done: textures. Every texture a draw uses is captured at FlushFetchConstants, converted with the
  SDK's Xenos texture code (untile, endian swap, packed mips) and uploaded to a Vulkan image whose
  view carries the fetch swizzle; `SF3_NATIVE_TEXTURES=1` shows them all (NOTES.md, "Native
  renderer step 5"). Done: vertex and index data and vertex declarations. Every draw (the four
  draw functions, inline ones included) is captured with its declaration, streams and indices in
  host byte order, and each game frame's data is uploaded to a GPU buffer;
  `SF3_NATIVE_WIREFRAME=1` outlines the screen-space draws. Done: render targets and resolves
  (one host image per EDRAM surface; clears; resolves as blits into GPU-owned textures, which the
  texture upload then skips) and textures that change in place (glyph caches, movie planes:
  re-hashed once a frame while in use, re-uploaded into the same image). Left: caching static
  vertex buffers (with the 3D draws), depth resolves and MSAA surfaces (not seen yet). The passes
  can only be checked for content once step 6 draws into them.
- [x] **6. Draw screen by screen (R+C).** Title and menus (2D), then movies (already native video),
  the world map, battles, then the post effects (PostProcess.obj: blur, glow, haze) and shadows
  (Shadow.obj). Compare each screen with ReXGlue's frame.
  Done: title and menus. Every draw carries its shaders (by container hash, including the three
  the game compiles at start-up, which have our own HLSL), constants, fetch constants and states;
  a pipeline per shader pair and state draws it bindlessly into the render targets, and the window
  shows the front-buffer resolve. The intro logos, title, file select, Captain's Room and the
  battle's 2D layer match ReXGlue (NOTES.md, "Native renderer step 6"). The battle's 3D scene
  draws too (resolve addresses fixed), with the game's display gamma ramp applied as the 360's
  scanout does; a still battle matches ReXGlue within a few levels, bloom and shadows draw.
  The world map, the bloom and the intro movies match too. Step 6 is done for every screen
  reached so far; anything found later is fixed as it comes.
- [x] **7. Switch over (C).** Setting to pick the renderer, native by default once complete;
  measure a battle against today's 26.5 fps. Done: the retail build draws natively by default
  (gpu.driver null); the launcher's Renderer picks Native or Emulated (ReXGlue), and
  SF3_NATIVE_GPU=0 starts the emulated one for a run. A still battle view: 60 fps native (the
  display's pace, with headroom) against 31-33 emulated (NOTES.md, "Native renderer step 7").
  VSync, frame rate targets, resolution scale, MSAA, FXAA and anisotropic filtering followed
  (NOTES.md, "Native renderer: video settings").

### Native renderer: Direct3D direct

Direct3D keeps the device's state (cheap, much of it native already) and turns it into GPU
commands that nothing executes in native mode: 12-18% of the game thread plus ReXGlue's command
thread (4.4% of a core). Keep the state, drop the commands, behind `SF3_D3D_DIRECT=1` (native
renderer only) until a played battle matches; then make it the default (NOTES.md, "Native
renderer: Direct3D direct").
- [x] **1. Inline draws.** BeginVertices and BeginIndexedVertices hand out space in our own buffer
  and write no commands; the state they skip stays marked changed for the next draw.
- [x] **2. Draws without commands.** DrawVertices and DrawIndexedVertices: capture, record the
  textures, run FlushShaders (it also works out device state), clear the changed marks, no packet.
- [x] **3 and 4. Nothing submitted; fences, callbacks and the pace.** Direct3D's own mode for a
  console whose GPU did not come up (global 825E2858): fences done on the CPU, nothing submitted,
  no GPU waits. The GPU interrupts' callbacks are raised from an interrupt thread of our own (a
  graphics driver that wraps ReXGlue's null driver); the frame waits for the guest's next vblank;
  the native renderer reports frames to ReXGlue's statistics. The
  remaining commands are still written (into ring segments nothing reads): about 2% of the game
  thread, mostly shader loading.
- [x] **5. Measure and switch over.** On the battle map (10 s profiles, 60 fps both): the game
  thread 13% less CPU, ReXGlue's GPU command thread 77% less, the process 5% less; the same
  screens. On by default with the native renderer; SF3_D3D_DIRECT=0 turns it off.
