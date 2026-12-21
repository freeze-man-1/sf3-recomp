// sf3 - ReXGlue Recompiled Project

#include <rex/app/title_app.h>
#include <rex/platform/file.h>
#include <rex/platform/process.h>
#include <rex/path_settings.h>
#include <rex/settings_registry.h>

#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <span>
#include <string>
#include <vector>

#include <SDL3/SDL.h>

#include "sf3_generated.h"
#include "sf3_achievements.h"
#include "sf3_disc.h"
#include "sf3_launcher.h"
#include "sf3_menu.h"
#include "sf3_pad.h"
#include "sf3_saves.h"
#include "sf3_settings.h"
#include "sf3_ui.h"
#include "native/sf3_native_driver.h"
#include "native/sf3_native_gpu.h"
#include "hooks/sf3_battleqol.h"
#include "hooks/sf3_bgm.h"
#ifdef SF3_RETAIL
#include "hooks/sf3_movie.h"
#include "hooks/sf3_sfx.h"
#endif

// Where the disc is mounted when SF3_DISC is not set. On Windows it is a "game" folder next to the
// executable; the launcher's Game page picks another.
#ifndef SF3_DEFAULT_DISC
#ifdef _WIN32
#define SF3_DEFAULT_DISC ""
#else
#define SF3_DEFAULT_DISC "/run/media/local-admin/SF3"
#endif
#endif

namespace {
void SetEnv(const char* name, const std::string& value) {
  rex::platform::SetEnvironmentValue(name, value);
}
void UnsetEnv(const char* name) { rex::platform::UnsetEnvironmentValue(name); }
}  // namespace

namespace {
Sf3Settings g_sf3_settings;
}  // namespace

Sf3Settings& Sf3Config() { return g_sf3_settings; }

class Sf3App : public rex::app::TitleApp {
 public:
  Sf3App() : TitleApp("sf3", kPPCImageConfig) {}

 protected:
#ifdef SF3_RETAIL
  // Every sound of the game plays through SDL3 natively (sf3_sfx.cpp, sf3_bgm.cpp), and XAudio is
  // not connected to the audio driver (sf3_xaudio.cpp), so ReXGlue's own output would only play
  // silence: without the need it opens no device. SF3_SFX_OUTPUT=xaudio keeps it.
  rex::AppSysRequirements GetRequirements() const override {
    rex::AppSysRequirements needs = TitleApp::GetRequirements();
    if (sf3::sfx::Enabled()) needs.audio = false;
    return needs;
  }
#endif
  // Defaults so the binary runs on its own. They sit at the title layer, so the config file,
  // REX_* environment variables and --title.game_root / --hid.mnk_mode still override them.
  rex::Result<void> OnConfigure(rex::SettingsRegistry& settings) override {
    REX_TRY_VOID(TitleApp::OnConfigure(settings));
    REX_TRY_VOID(settings.Register(g_sf3_settings));
    const char* env = std::getenv("SF3_DISC");
    std::string disc = env && *env ? env : SF3_DEFAULT_DISC;
    if (disc.empty()) disc = (rex::platform::GetExecutableFolder() / "game").string();
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "title.game_root", disc));
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "hid.mnk_mode", "true"));
    // One save folder for every build instead of one next to each executable (sf3_saves.cpp).
    // Started by RecompLauncher, everything the game writes goes to its data folder instead
    // (RECOMPLAUNCHER_DATA, the game's recompdata), which the launcher backs up and keeps
    // through updates: saves under user/, the shader cache under cache/ and the logs under logs/.
    if (const char* data = std::getenv("RECOMPLAUNCHER_DATA"); data && *data) {
      const std::filesystem::path root(data);
      REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "app.user_root",
                                    (root / "user").string()));
      REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "app.cache_root",
                                    (root / "cache").string()));
      REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "app.log_root",
                                    (root / "logs").string()));
    } else {
      REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "app.user_root",
                                    sf3::saves::SharedUserRoot().string()));
    }
#ifdef SF3_RETAIL
    // The native renderer draws instead of ReXGlue's Xenos emulation, which then only runs the
    // command stream (fences, interrupts) on its null driver (src/native/sf3_native_gpu.h). It is
    // the default; gpu.driver in the config file or the launcher's Renderer (or any other driver,
    // or SF3_NATIVE_GPU=0 for one run) picks ReXGlue's emulated renderer.
    const char* native = std::getenv("SF3_NATIVE_GPU");
    const bool emulated = native && *native == '0';
    REX_TRY_VOID(settings.SetText(rex::SettingLayer::kTitle, "gpu.driver", emulated ? "any" : "null"));
#endif
    return {};
  }

  // The app is stopping; the window, drivers and the title's file system are still there. Close
  // what would otherwise be left to static teardown after they are gone: first what reads guest
  // memory or outlives the game in SDL, then the game (TitleApp::OnStop), then what belongs to its
  // file system.
  // The controller mapping (src/sf3_pad.cpp) is an input driver named "sdl3" that wraps
  // ReXGlue's SDL3 driver, so hid.drivers = "sdl3" picks it; ReXGlue then does not load the one it
  // wraps by itself, so it is loaded here.
  //
  // The native renderer's graphics driver (src/native/sf3_native_driver.cpp, retail) wraps
  // ReXGlue's null driver and adds the GPU interrupts of Direct3D direct mode. It serves the name
  // "null", so it is what gpu.driver = "null" (the native renderer) picks; "any" means Vulkan. The
  // modules load before the settings apply, so both are always registered.
  void OnModules(std::vector<std::string>& modules) override {
    TitleApp::OnModules(modules);
    modules.push_back("rexhid-sdl3");
#ifdef SF3_RETAIL
    // Ours serves the driver name "null", so the app would not load ReXGlue's: load it here.
    modules.push_back("rexgpu-xenos-null");
#endif
  }
  void OnRegisterModules(std::vector<rex::IModule*>& modules) override {
    TitleApp::OnRegisterModules(modules);
    modules.push_back(&sf3::pad::GetModule());
#ifdef SF3_RETAIL
    modules.push_back(&sf3::native::driver::GetModule());
#endif
  }

  void OnStop() override {
    // Its present thread draws to the window and converts textures from guest memory, which goes
    // with the title below.
    sf3::native::Detach();
#ifdef SF3_RETAIL
    sf3::sfx::Shutdown();  // its audio thread reads samples in guest memory
#endif
    sf3::bgm::Shutdown();  // its SDL stream's callback points at the player, a static
    sf3::achievements::Detach();  // its listener and test thread hold the title's manager
    TitleApp::OnStop();
#ifdef SF3_RETAIL
    sf3::movie::Shutdown();  // a movie's open file belongs to the file system
#endif
  }

  rex::Result<void> OnTitleLaunch(rex::kernel::TitleRuntime& title) override {
    sf3::saves::MigrateOldSaves(REX_PATHS().user_root.Get(), rex::platform::GetExecutableFolder());
    REX_TRY_VOID(TitleApp::OnTitleLaunch(title));
    // ReXGlue loaded the game's achievements and their unlocks (sf3_achievements.cpp).
    sf3::achievements::Attach(title);
    // ReXGlue's audio driver initialises SDL's audio when it opens; without it (see OnConfigure)
    // the native mixer and the music need it initialised here.
    if (!SDL_WasInit(SDL_INIT_AUDIO) && !SDL_InitSubSystem(SDL_INIT_AUDIO))
      std::fprintf(stderr, "[sf3] SDL audio did not start: %s\n", SDL_GetError());
    // The BGM player (sf3_bgm.cpp) reads the .wav files from the game folder.
    auto root = REX_SETTINGS().Find("title.game_root");
    if (root) SetEnv("SF3_DISC", (*root)->GetText());
    return {};
  }
};

// The game folder may hold the other build's default.xex. Then start the executable recompiled
// from it (sf3 <-> sf3_retail) straight into the game, with the same arguments, and quit.
// Returns true when this executable should play.
// cli is the command line this process started with.
static bool RunsThisDisc(Sf3App& app, const rex::CLIArgList& cli) {
  auto root = REX_SETTINGS().Find("title.game_root");
  if (!root) return true;
  const Sf3Build disc = Sf3DetectBuild((*root)->GetText());
  if (disc == Sf3Build::kUnknown || disc == Sf3ThisBuild()) return true;
  const auto exe = Sf3BuildExecutable(disc);
  std::fprintf(stderr, "[sf3] game folder holds the %s; starting %s\n", Sf3BuildLabel(disc),
               exe.string().c_str());
  SetEnv("SF3_AUTOPLAY", "1");
  // Same arguments, but the game folder is the one detected here: a --title.game_root on the
  // command line (run.sh, a shortcut) may name another disc than the launcher picked.
  std::vector<std::string> args;
  const std::span<const std::string> own = cli.GetAll();
  for (size_t i = 0; i < own.size(); ++i) {
    const std::string& a = own[i];
    if (a == "--title.game_root" || a == "--game_root") {
      ++i;  // and its value
      continue;
    }
    if (a.rfind("--title.game_root=", 0) == 0 || a.rfind("--game_root=", 0) == 0) continue;
    args.push_back(a);
  }
  args.push_back("--title.game_root=" + (*root)->GetText());
  if (auto started = rex::platform::Relaunch(exe, args, {}); !started) {
    UnsetEnv("SF3_AUTOPLAY");
    app.GetUI().ShowMessage(rex::MessageType::kError, "Cannot start the game",
                            std::string("This game folder holds the ") + Sf3BuildLabel(disc) +
                                ", which runs in " + exe.filename().string() +
                                ", and that could not be started: " + started.error().message);
    rex::app::RequestShutdown(1);
    return false;
  }
  rex::app::RequestShutdown(0);
  return false;
}

// Shows the launcher unless it is turned off or this process is the restart that Play asked for.
static int Sf3Main(Sf3App& app, const rex::CLIArgList& args) {
  if (app.Init(args)) {
    // The native renderer draws the window from here on, the launcher included.
    if (sf3::native::Enabled()) sf3::native::Attach(app.GetUI(), app.GetGraphics());
    // The fonts of the launcher and the in-game menu.
    sf3::ui::LoadFonts(app.GetUI());
    bool play = Sf3Config().skip_launcher.Get();
    if (const char* autoplay = std::getenv("SF3_AUTOPLAY"); autoplay && *autoplay == '1') {
      UnsetEnv("SF3_AUTOPLAY");
      play = true;
    }
    if (const char* show = std::getenv("SF3_SHOW_LAUNCHER"); show && *show == '1') {
      UnsetEnv("SF3_SHOW_LAUNCHER");  // "Back to launcher" from the in-game menu
      play = false;
    }
    if (!play) {
      Sf3Launcher launcher(app.GetUI(), app.GetInput(), REX_SETTINGS());
      auto guard = app.GetUI().AddDialog(launcher);
      while (launcher.GetResult() == Sf3Launcher::Result::kNone && app.RunFrame()) {
        launcher.Tick();
      }
      switch (launcher.GetResult()) {
        case Sf3Launcher::Result::kPlay:
          play = true;
          break;
        case Sf3Launcher::Result::kRestartAndPlay:
          SetEnv("SF3_AUTOPLAY", "1");
          rex::app::RequestRestart();
          break;
        case Sf3Launcher::Result::kQuit:
          rex::app::RequestShutdown(0);
          break;
        case Sf3Launcher::Result::kNone:
          break;  // the window was closed
      }
    }
    if (play && !RunsThisDisc(app, args)) {
      play = false;
    }
    if (play) {
      // The in-game menu (Escape) is added only now, so Escape stays free in the launcher.
      if (auto menu = AddSf3Menu(app.GetUI(), app.GetInput(), app.GetGraphics()); !menu) {
        std::fprintf(stderr, "[sf3] in-game menu unavailable\n");
      }
      sf3::battleqol::Attach(app.GetUI(), app.GetInput());
      if (app.LaunchTitle()) app.Run();
    }
  }
  return app.Shutdown();
}
REX_TITLE_APP_MAIN(Sf3App, Sf3Main)
