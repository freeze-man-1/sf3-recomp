// sf3 - game build detection. See sf3_disc.h.

#include "sf3_disc.h"

#include <rex/platform/file.h>

#include <algorithm>
#include <array>
#include <cctype>
#include <cstdint>
#include <cstring>
#include <fstream>
#include <vector>

namespace fs = std::filesystem;

namespace {

// Loaded image size in the XEX security info (offset +4). Both builds load at 0x82000000.
constexpr uint32_t kDevkitImageSize = 0x00610000;  // default.xex 2008-04-08, devkit key
constexpr uint32_t kRetailImageSize = 0x006D0000;  // default.xex 2008-06-22, XP007EN_XBOX.exe

uint32_t Be32(const uint8_t* p) {
  return (uint32_t{p[0]} << 24) | (uint32_t{p[1]} << 16) | (uint32_t{p[2]} << 8) | p[3];
}
uint32_t Le32(const uint8_t* p) {
  return uint32_t{p[0]} | (uint32_t{p[1]} << 8) | (uint32_t{p[2]} << 16) | (uint32_t{p[3]} << 24);
}
uint16_t Le16(const uint8_t* p) { return uint16_t(p[0] | (p[1] << 8)); }

Sf3Build FromHeader(const std::vector<uint8_t>& xex) {
  if (xex.size() < 0x18 || std::memcmp(xex.data(), "XEX2", 4) != 0) return Sf3Build::kUnknown;
  const uint32_t security = Be32(xex.data() + 0x10);
  if (security + 8 > xex.size()) return Sf3Build::kUnknown;
  switch (Be32(xex.data() + security + 4)) {
    case kDevkitImageSize:
      return Sf3Build::kDevkit;
    case kRetailImageSize:
      return Sf3Build::kRetail;
    default:
      return Sf3Build::kUnknown;
  }
}

bool ReadAt(std::ifstream& f, uint64_t offset, void* out, size_t size) {
  f.seekg(static_cast<std::streamoff>(offset));
  f.read(static_cast<char*>(out), static_cast<std::streamsize>(size));
  return static_cast<size_t>(f.gcount()) == size;
}

// The start of default.xex in an XDVDFS image (XGD1/2/3 or a plain xiso). The XEX header and
// security info sit in its first 64 KiB.
std::vector<uint8_t> ReadXexFromImage(const fs::path& image) {
  constexpr uint64_t kSector = 2048;
  constexpr std::array<uint64_t, 5> kPartitions = {0, 0xFD90000, 0x89D80000, 0x2080000, 0x18300000};
  std::ifstream f(image, std::ios::binary);
  if (!f) return {};
  for (uint64_t base : kPartitions) {
    uint8_t header[28];
    if (!ReadAt(f, base + 32 * kSector, header, sizeof(header)) ||
        std::memcmp(header, "MICROSOFT*XBOX*MEDIA", 20) != 0) {
      continue;
    }
    const uint32_t root_sector = Le32(header + 20);
    const uint32_t root_size = Le32(header + 24);
    if (root_size == 0 || root_size > (1u << 20)) return {};
    std::vector<uint8_t> dir(root_size);
    if (!ReadAt(f, base + root_sector * kSector, dir.data(), dir.size())) return {};
    // The root directory is a binary tree of entries; walk every node from offset 0.
    std::vector<uint32_t> stack = {0};
    std::vector<bool> seen(dir.size() / 4 + 1);
    while (!stack.empty()) {
      const uint32_t off = stack.back();
      stack.pop_back();
      if (off + 14 > dir.size() || seen[off / 4]) continue;
      seen[off / 4] = true;
      const uint8_t* e = dir.data() + off;
      const uint16_t left = Le16(e), right = Le16(e + 2);
      if (left == 0xFFFF) continue;
      const uint32_t start = Le32(e + 4), length = Le32(e + 8);
      const uint8_t name_len = e[13];
      if (off + 14 + name_len <= dir.size()) {
        std::string name(reinterpret_cast<const char*>(e + 14), name_len);
        std::transform(name.begin(), name.end(), name.begin(), ::tolower);
        if (name == "default.xex") {
          std::vector<uint8_t> xex(std::min<uint32_t>(length, 0x10000));
          if (!ReadAt(f, base + start * kSector, xex.data(), xex.size())) return {};
          return xex;
        }
      }
      if (left) stack.push_back(left * 4u);
      if (right) stack.push_back(right * 4u);
    }
    return {};
  }
  return {};
}

std::vector<uint8_t> ReadXexFromFolder(const fs::path& folder) {
  std::error_code ec;
  for (const auto& entry : fs::directory_iterator(folder, ec)) {
    std::string name = entry.path().filename().string();
    std::transform(name.begin(), name.end(), name.begin(), ::tolower);
    if (name != "default.xex") continue;
    std::ifstream f(entry.path(), std::ios::binary);
    std::vector<uint8_t> xex(0x10000);
    f.read(reinterpret_cast<char*>(xex.data()), static_cast<std::streamsize>(xex.size()));
    xex.resize(static_cast<size_t>(f.gcount()));
    return xex;
  }
  return {};
}

}  // namespace

Sf3Build Sf3ThisBuild() {
#ifdef SF3_RETAIL
  return Sf3Build::kRetail;
#else
  return Sf3Build::kDevkit;
#endif
}

Sf3Build Sf3DetectBuild(const std::string& game_root) {
  if (game_root.empty()) return Sf3Build::kUnknown;
  const fs::path path(game_root);
  std::error_code ec;
  if (fs::is_directory(path, ec)) return FromHeader(ReadXexFromFolder(path));
  if (fs::is_regular_file(path, ec)) return FromHeader(ReadXexFromImage(path));
  return Sf3Build::kUnknown;
}

const char* Sf3BuildLabel(Sf3Build build) {
  switch (build) {
    case Sf3Build::kDevkit:
      return "Devkit disc (April 2008 build)";
    case Sf3Build::kRetail:
      return "Retail disc (June 2008 build)";
    default:
      return "Unknown game build";
  }
}

fs::path Sf3BuildExecutable(Sf3Build build) {
  const char* name = build == Sf3Build::kDevkit   ? "sf3"
                     : build == Sf3Build::kRetail ? "sf3_retail"
                                                  : nullptr;
  if (!name) return {};
  fs::path exe = rex::platform::GetExecutablePath().parent_path() / name;
#ifdef _WIN32
  exe += ".exe";
#endif
  return exe;
}
