// sf3 - one save folder for every build, the copy of older saves into it, and backups.
#pragma once

#include <cstdint>
#include <filesystem>

namespace sf3::saves {

/** The shared user folder: $XDG_DATA_HOME/sf3-recomp/user, else ~/.local/share/sf3-recomp/user;
 * on Windows %APPDATA%\\sf3-recomp\\user. */
std::filesystem::path SharedUserRoot();

/**
 * When the saves go to the shared folder and it holds no save of the game yet, copies the newest
 * saves from a per-build user folder (the executable's own, then its sibling builds') into it.
 * The old folder is left as it was. Call before the title runs.
 */
void MigrateOldSaves(const std::filesystem::path& user_root, const std::filesystem::path& exe_dir);

/**
 * Before the game opens its saves with a disposition that can write (anything but open-existing),
 * copies them to user_root/backups/<time>, unless the newest backup already matches. Keeps 5.
 */
void BackupBeforeWrite(uint32_t content_flags);

}  // namespace sf3::saves
