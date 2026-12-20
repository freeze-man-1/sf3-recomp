// sf3 - one save folder for every build, the copy of older saves into it, and backups.
//
// ReXGlue keeps saves, profile data and the shader cache under app.user_root, by default
// "{app.root}/user", the executable's folder: every build (Debug, RelWithDebInfo, Release, an
// installed copy) had saves of its own, and a new build started with none. The port sets the
// default to one folder in the user's data directory instead (main.cpp, at the title layer, so the
// launcher's "Saves folder", the config file and --app.user_root still override it).
//
// The game's saves are XContent saved-game packages (content type 00000001) of title 415407D3,
// one folder per save (SAVE01: savegame.txt and __thumbnail.png) under <user>/<xuid>/415407D3/,
// with a header file under Headers/. On the first start with the shared folder, the newest saves
// found in a per-build folder are copied in, through a temporary folder renamed into place, and
// the old folder is left as it was.
//
// The game writes a save in place through ReXGlue's content device, so a crash while it writes
// could leave a damaged file. Before every open that can write, the saves are copied to
// <user>/backups/<time>/ (skipped when the newest backup already matches), keeping the 5 newest.

#include "sf3_saves.h"

#include <algorithm>
#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <ctime>
#include <fstream>
#include <iterator>
#include <optional>
#include <string>
#include <system_error>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/path_settings.h>

namespace fs = std::filesystem;

namespace sf3::saves {
namespace {

constexpr const char* kTitle = "415407D3";
constexpr size_t kBackups = 5;

// <root>/<xuid>/415407D3 folders that hold at least one file.
std::vector<fs::path> TitleFolders(const fs::path& root) {
  std::vector<fs::path> out;
  std::error_code ec;
  for (const auto& user : fs::directory_iterator(root, ec)) {
    if (!user.is_directory() || user.path().filename() == "cache" ||
        user.path().filename() == "backups")
      continue;
    const fs::path title = user.path() / kTitle;
    for (const auto& f : fs::recursive_directory_iterator(title, ec))
      if (f.is_regular_file()) {
        out.push_back(title);
        break;
      }
  }
  return out;
}

// The newest write time of the files below a folder, if any.
std::optional<fs::file_time_type> Newest(const fs::path& dir) {
  std::optional<fs::file_time_type> newest;
  std::error_code ec;
  for (const auto& f : fs::recursive_directory_iterator(dir, ec))
    if (f.is_regular_file()) {
      const auto t = f.last_write_time(ec);
      if (!ec && (!newest || t > *newest)) newest = t;
    }
  return newest;
}

bool SameFiles(const fs::path& a, const fs::path& b) {
  std::error_code ec;
  std::vector<fs::path> fa, fb;
  for (const auto& f : fs::recursive_directory_iterator(a, ec))
    if (f.is_regular_file()) fa.push_back(fs::relative(f.path(), a));
  for (const auto& f : fs::recursive_directory_iterator(b, ec))
    if (f.is_regular_file()) fb.push_back(fs::relative(f.path(), b));
  std::sort(fa.begin(), fa.end());
  std::sort(fb.begin(), fb.end());
  if (fa != fb) return false;
  for (const auto& rel : fa) {
    std::ifstream x(a / rel, std::ios::binary), y(b / rel, std::ios::binary);
    if (!std::equal(std::istreambuf_iterator<char>(x), {}, std::istreambuf_iterator<char>(y), {}))
      return false;
  }
  return true;
}

// Copies the title folders of src_root (keeping <xuid>/415407D3) below dst through a temporary
// folder next to it, renamed into place. False, and nothing at dst, on any error.
bool CopyTitles(const fs::path& src_root, const std::vector<fs::path>& titles, const fs::path& dst) {
  std::error_code ec;
  const fs::path tmp = dst.parent_path() / (dst.filename().string() + ".partial");
  fs::remove_all(tmp, ec);
  for (const auto& title : titles) {
    const fs::path to = tmp / fs::relative(title, src_root);
    fs::create_directories(to, ec);
    if (!ec) fs::copy(title, to, fs::copy_options::recursive, ec);
    if (ec) {
      REXLOG_ERROR("[sf3 saves] copying {} failed: {}", title.string(), ec.message());
      fs::remove_all(tmp, ec);
      return false;
    }
  }
  fs::create_directories(dst.parent_path(), ec);
  fs::rename(tmp, dst, ec);
  if (ec) {
    REXLOG_ERROR("[sf3 saves] moving {} into place failed: {}", tmp.string(), ec.message());
    fs::remove_all(tmp, ec);
    return false;
  }
  return true;
}

// Copies the folder src to dst (which must not exist) through dst.partial, renamed into place.
bool CopyTree(const fs::path& src, const fs::path& dst) {
  std::error_code ec;
  const fs::path tmp = dst.parent_path() / (dst.filename().string() + ".partial");
  fs::remove_all(tmp, ec);
  fs::create_directories(tmp, ec);
  if (!ec) fs::copy(src, tmp, fs::copy_options::recursive, ec);
  if (!ec) fs::rename(tmp, dst, ec);
  if (ec) {
    REXLOG_ERROR("[sf3 saves] copying {} to {} failed: {}", src.string(), dst.string(), ec.message());
    fs::remove_all(tmp, ec);
    return false;
  }
  return true;
}

std::string Stamp() {
  const std::time_t now = std::time(nullptr);
  std::tm tm{};
#ifdef _WIN32
  localtime_s(&tm, &now);
#else
  localtime_r(&now, &tm);
#endif
  char text[32];
  std::strftime(text, sizeof(text), "%Y%m%d-%H%M%S", &tm);
  return text;
}

}  // namespace

fs::path SharedUserRoot() {
#ifdef _WIN32
  // %APPDATA%\sf3-recomp\user, where Windows games keep saves that roam with the account.
  if (const char* appdata = std::getenv("APPDATA"); appdata && *appdata)
    return fs::path(appdata) / "sf3-recomp" / "user";
#endif
  if (const char* xdg = std::getenv("XDG_DATA_HOME"); xdg && *xdg)
    return fs::path(xdg) / "sf3-recomp" / "user";
  const char* home = std::getenv("HOME");
  return fs::path(home && *home ? home : ".") / ".local" / "share" / "sf3-recomp" / "user";
}

void MigrateOldSaves(const fs::path& user_root, const fs::path& exe_dir) {
  std::error_code ec;
  if (fs::weakly_canonical(user_root, ec) != fs::weakly_canonical(SharedUserRoot(), ec)) return;
  if (!TitleFolders(user_root).empty()) return;
  // The executable's own user folder, then those of the builds next to it.
  std::vector<fs::path> candidates{exe_dir / "user"};
  for (const auto& sibling : fs::directory_iterator(exe_dir.parent_path(), ec))
    if (sibling.is_directory() && sibling.path() != exe_dir)
      candidates.push_back(sibling.path() / "user");
  fs::path best_root;
  std::vector<fs::path> best;
  std::optional<fs::file_time_type> best_time;
  for (const auto& root : candidates) {
    auto titles = TitleFolders(root);
    for (const auto& t : titles)
      if (auto when = Newest(t); when && (!best_time || *when > *best_time)) {
        best_time = when;
        best_root = root;
        best = titles;
      }
  }
  if (best.empty()) {
    REXLOG_INFO("[sf3 saves] saves go to {}; no older saves to copy", user_root.string());
    return;
  }
  // Each <xuid>/415407D3 is copied on its own: the user root may hold other things already (the
  // shader cache, an empty profile folder from an earlier start).
  for (const auto& title : best) {
    const fs::path dst = user_root / fs::relative(title, best_root);
    if (fs::exists(dst, ec)) {
      if (!fs::is_empty(dst, ec)) continue;
      fs::remove(dst, ec);
    }
    fs::create_directories(dst.parent_path(), ec);
    if (CopyTree(title, dst))
      REXLOG_INFO("[sf3 saves] copied the saves in {} to {}; the old folder is unchanged",
                  title.string(), dst.string());
  }
  std::ofstream(user_root / "copied-from.txt") << best_root.string() << "\n";
}

void BackupBeforeWrite(uint32_t content_flags) {
  if ((content_flags & 0xF) == 3) return;  // open existing: reads
  std::error_code ec;
  const fs::path root = REX_PATHS().user_root.Get();
  const auto titles = TitleFolders(root);
  if (titles.empty()) return;
  const fs::path backups = root / "backups";
  std::vector<fs::path> old;
  for (const auto& b : fs::directory_iterator(backups, ec))
    if (b.is_directory() && b.path().extension() != ".partial") old.push_back(b.path());
  std::sort(old.begin(), old.end());
  // A backup holds <xuid>/415407D3 for each title folder; compare with the newest.
  if (!old.empty()) {
    bool same = true;
    for (const auto& t : titles)
      same = same && SameFiles(t, old.back() / fs::relative(t, root));
    if (same) return;
  }
  const fs::path dst = backups / Stamp();
  if (fs::exists(dst, ec)) return;  // one a second is plenty
  if (!CopyTitles(root, titles, dst)) return;
  REXLOG_INFO("[sf3 saves] backed up the saves to {}", dst.string());
  old.push_back(dst);
  while (old.size() > kBackups) {
    fs::remove_all(old.front(), ec);
    old.erase(old.begin());
  }
}

}  // namespace sf3::saves
