// sf3 - which game build a game folder or disc image holds, and the executable that runs it.
//
// The devkit and retail discs carry different default.xex builds, each recompiled into its own
// executable (sf3 and sf3_retail, see CMakeLists.txt). The XEX's image size tells them apart.
#pragma once

#include <filesystem>
#include <string>

enum class Sf3Build { kUnknown, kDevkit, kRetail };

/** The build this executable was recompiled from. */
Sf3Build Sf3ThisBuild();

/** Reads default.xex from a game folder or an .iso / .xiso image. kUnknown when it cannot. */
Sf3Build Sf3DetectBuild(const std::string& game_root);

/** "Retail disc (June 2008)" and the like. */
const char* Sf3BuildLabel(Sf3Build build);

/** The executable for a build, next to this one. Empty for kUnknown. */
std::filesystem::path Sf3BuildExecutable(Sf3Build build);
