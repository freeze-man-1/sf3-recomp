// sf3 - achievements.
//
// The retail default.xex declares 40 achievements of 25 gamerscore each in its XDBF resource
// (docs/ACHIEVEMENTS.md lists them). The game awards them through XUserWriteAchievements
// (0x82181C28, native in src/hooks/sf3_xapi.cpp): an XMsgStartIORequest to the XGI app (0xFB) with
// message 0x000B0008 and {count, achievements}. Its achievement queue (0x8217F878) is fed by the
// mission results (0x82167280), which award 1 to 5 from the battle's totals and 6 to 40 for each
// member of the army found in a table of 35 characters, after every mission.
//
// ReXGlue 0.14.0 already does the rest, and the port leaves it to it:
//   - at title launch it reads the achievements from the XEX's XDBF, in the profile's language;
//   - its XGI app unlocks each id of message 0x000B0008, once, and asks for a notification;
//   - each unlock is written at once to <app.user_root>/achievements/415407D3.toml, the folder
//     that holds the saves too: the user data folder, or RecompLauncher's {data}/user
//     (main.cpp), and loaded at the next start;
//   - the notification is its toast in the bottom right corner (the native renderer draws ImGui);
//   - F7 (ui.bind.achievements), or Achievements in the in-game menu, shows the list.
// ReXGlue 0.14.0 has one profile, so the unlocks belong to that profile.
//
// The port adds a log line for each unlock, the count for the menu, and a test flag:
// SF3_ACHIEVEMENT_TEST=<id>[,<id>...]@<seconds> awards those ids that many seconds after launch,
// through the same unlock and notification as the game's own award.

#include "sf3_achievements.h"

#include <rex/kernel/title_runtime.h>
#include <rex/logging/log_category.h>
#include <rex/path_settings.h>
#include <rex/xam/achievement_manager.h>

#include <algorithm>
#include <atomic>
#include <filesystem>
#include <fstream>
#include <chrono>
#include <cstdlib>
#include <mutex>
#include <optional>
#include <stop_token>
#include <string>
#include <thread>
#include <vector>

namespace sf3::achievements {
namespace {

std::mutex g_mutex;
rex::xam::IAchievementManager* g_manager = nullptr;  // under g_mutex
rex::ScopeGuard g_listener;                          // under g_mutex
std::jthread g_test;

// "3,5@20" -> ids {3, 5}, 20 seconds. nullopt when it does not parse.
struct Test {
  std::vector<uint32_t> ids;
  int seconds = 0;
};
std::optional<Test> ParseTest(const std::string& text) {
  const size_t at = text.find('@');
  Test test;
  test.seconds = at == std::string::npos ? 0 : std::atoi(text.c_str() + at + 1);
  const std::string ids = text.substr(0, at);
  size_t start = 0;
  while (start < ids.size()) {
    size_t end = ids.find(',', start);
    if (end == std::string::npos) end = ids.size();
    const unsigned long id = std::strtoul(ids.substr(start, end - start).c_str(), nullptr, 10);
    if (id != 0) test.ids.push_back(static_cast<uint32_t>(id));
    start = end + 1;
  }
  if (test.ids.empty()) return std::nullopt;
  return test;
}

void RunTest(std::stop_token stop, Test test) {
  const auto due = std::chrono::steady_clock::now() + std::chrono::seconds(test.seconds);
  while (std::chrono::steady_clock::now() < due) {
    if (stop.stop_requested()) return;
    std::this_thread::sleep_for(std::chrono::milliseconds(100));
  }
  std::lock_guard lock(g_mutex);
  if (!g_manager) return;
  for (uint32_t id : test.ids) {
    const auto result = g_manager->UnlockAchievement(id, rex::xam::AchievementNotification::kShow);
    REXLOG_INFO("[sf3 achievements] test award {}: {}", id,
                result == rex::xam::AchievementUnlockResult::kUnlocked          ? "unlocked"
                : result == rex::xam::AchievementUnlockResult::kAlreadyUnlocked ? "already unlocked"
                                                                                : "unknown id");
  }
}

}  // namespace

void Attach(rex::kernel::TitleRuntime& title) {
  rex::xam::IAchievementManager& manager = title.GetAchievementManager();
  {
    std::lock_guard lock(g_mutex);
    g_manager = &manager;
    // The callback runs on the game thread that awarded it, inside the manager: it must not take
    // g_mutex, which the test thread holds while it unlocks.
    g_listener = manager.RegisterNotificationCallback([](const rex::xam::AchievementEvent& event) {
      const rex::Achievement& a = event.achievement;
      REXLOG_INFO("[sf3 achievements] unlocked {}: {} ({}G) - {}", a.id, a.label, a.gamerscore,
                  a.description);
    });
  }
  const Count count = Counted();
  REXLOG_INFO("[sf3 achievements] {} achievements ({}G), {} unlocked ({}G); saved in {}",
              count.total, count.gamerscore_max, count.unlocked, count.gamerscore,
              (REX_PATHS().user_root.Get() / "achievements").string());
  if (count.total == 0) {
    REXLOG_WARN("[sf3 achievements] the game's XDBF declared none: awards will be ignored");
  }

  if (const char* text = std::getenv("SF3_ACHIEVEMENT_TEST"); text && *text) {
    if (auto test = ParseTest(text)) {
      g_test = std::jthread(RunTest, std::move(*test));
    } else {
      REXLOG_WARN("[sf3 achievements] SF3_ACHIEVEMENT_TEST={} is not <id>[,<id>...]@<seconds>",
                  text);
    }
  }
}

void Detach() {
  if (g_test.joinable()) {
    g_test.request_stop();
    g_test.join();
  }
  std::lock_guard lock(g_mutex);
  g_listener = {};
  g_manager = nullptr;
}

Count Counted() {
  std::lock_guard lock(g_mutex);
  if (!g_manager) return {};
  Count count;
  for (const auto& a : g_manager->ListAchievements()) {
    ++count.total;
    count.gamerscore_max += a.gamerscore;
    if (g_manager->IsUnlocked(a.id)) {
      ++count.unlocked;
      count.gamerscore += a.gamerscore;
    }
  }
  return count;
}

std::vector<Entry> List() {
  std::lock_guard lock(g_mutex);
  if (!g_manager) return {};
  std::vector<Entry> out;
  for (const auto& a : g_manager->ListAchievements()) {
    Entry e;
    e.id = a.id;
    e.name = a.label;
    e.unlocked = g_manager->IsUnlocked(a.id);
    e.description = e.unlocked || a.unachieved_description.empty() ? a.description
                                                                    : a.unachieved_description;
    e.gamerscore = a.gamerscore;
    out.push_back(std::move(e));
  }
  std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) { return a.id < b.id; });
  return out;
}

size_t CountSaved(const std::string& user_root) {
  // ReXGlue writes one "[unlocked.<id>]" table an unlock.
  std::ifstream in(std::filesystem::path(user_root) / "achievements" / "415407D3.toml");
  size_t count = 0;
  for (std::string line; std::getline(in, line);) {
    if (line.rfind("[unlocked.", 0) == 0) ++count;
  }
  return count;
}

}  // namespace sf3::achievements
