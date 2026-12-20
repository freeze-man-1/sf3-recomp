// sf3 - a test aid: lets a script read the game's memory while it runs (retail build).
//
// Off unless SF3_STATE_DIR names a folder. Then a host thread watches for <dir>/req, a text file of
// one request, answers it, and deletes it:
//   dump <label>                    writes <label>.bin: the globals (825E0000..825F0000), the battle
//                                   object at [825E1FC4] (0x400 bytes) and 0x1000 bytes at each heap
//                                   pointer in its first 0x200 bytes; records of (address, size,
//                                   bytes), big-endian header words.
//   peek <label> <expr> <size> ...  writes <label>.txt: one line of hex per (expr, size). An expr is
//                                   a hex address, [expr] (the word there), or expr+hex / expr-hex.
// The answer appears complete: it is written to a temporary name and renamed.
//
// The guest memory base comes from GlobalManager_Get (820C0038), which the game calls constantly.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"

extern "C" void __imp__sub_820C0038(PPCContext& __restrict, u8*);

namespace {

using namespace sf3;

std::atomic<u8*> g_base{nullptr};

// Guest addresses this reads: the image and data (82000000..83000000) and the heaps
// (40000000..60000000); anything else reads as zero.
bool Readable(uint32_t a, uint32_t size) {
  const uint64_t end = uint64_t(a) + size;
  return (a >= 0x40000000 && end <= 0x60000000) || (a >= 0x82000000 && end <= 0x83000000) ||
         (a >= 0x70000000 && end <= 0x80000000);
}
uint32_t Word(const u8* base, uint32_t a) { return Readable(a, 4) ? Load32(base, a) : 0; }

// expr := term (('+' | '-') hex)* ; term := hex | '[' expr ']'
uint32_t Eval(const u8* base, const std::string& s, size_t& i) {
  uint32_t v = 0;
  if (i < s.size() && s[i] == '[') {
    ++i;
    v = Word(base, Eval(base, s, i));
    if (i < s.size() && s[i] == ']') ++i;
  } else {
    size_t used = 0;
    v = uint32_t(std::stoul(s.substr(i), &used, 16));
    i += used;
  }
  while (i < s.size() && (s[i] == '+' || s[i] == '-')) {
    const char op = s[i++];
    size_t used = 0;
    const uint32_t n = uint32_t(std::stoul(s.substr(i), &used, 16));
    i += used;
    v = op == '+' ? v + n : v - n;
  }
  return v;
}

void Put32(std::string& out, uint32_t v) {
  for (int s = 24; s >= 0; s -= 8) out.push_back(char(v >> s));
}
void Record(std::string& out, const u8* base, uint32_t a, uint32_t size) {
  if (!Readable(a, size)) return;
  Put32(out, a);
  Put32(out, size);
  out.append(reinterpret_cast<const char*>(base + a), size);
}

void Answer(const std::filesystem::path& dir, const std::string& name, const std::string& data) {
  const auto tmp = dir / (name + ".tmp");
  {
    std::ofstream f(tmp, std::ios::binary);
    f.write(data.data(), std::streamsize(data.size()));
  }
  std::filesystem::rename(tmp, dir / name);
}

void Serve(const std::filesystem::path& dir) {
  const auto req = dir / "req";
  for (;;) {
    std::this_thread::sleep_for(std::chrono::milliseconds(20));
    if (!std::filesystem::exists(req)) continue;
    std::string line;
    {
      std::ifstream f(req);
      std::getline(f, line);
    }
    std::filesystem::remove(req);
    const u8* base = g_base.load();
    std::istringstream words(line);
    std::string verb, label;
    words >> verb >> label;
    if (label.empty()) continue;
    try {
      if (verb == "dump") {
        std::string out;
        Record(out, base, 0x825E0000, 0x10000);
        const uint32_t battle = Word(base, 0x825E1FC4);
        if (battle != 0) {
          Record(out, base, battle, 0x400);
          for (uint32_t i = 0; i < 0x200; i += 4) {
            const uint32_t p = Word(base, battle + i);
            if (p >= 0x40000000 && p < 0x5FFFF000) Record(out, base, p & ~3u, 0x1000);
          }
        }
        Answer(dir, label + ".bin", out);
      } else if (verb == "peek") {
        std::string out, expr, size;
        while (words >> expr >> size) {
          size_t i = 0;
          const uint32_t a = Eval(base, expr, i);
          const uint32_t n = std::min<uint32_t>(uint32_t(std::stoul(size, nullptr, 16)), 0x1000);
          char hex[4];
          if (Readable(a, n)) {
            for (uint32_t k = 0; k < n; ++k) {
              std::snprintf(hex, sizeof(hex), "%02X", base[a + k]);
              out += hex;
            }
          } else {
            out += "unreadable";
          }
          out += '\n';
        }
        Answer(dir, label + ".txt", out);
      }
    } catch (const std::exception& e) {
      Answer(dir, label + ".txt", std::string("error ") + e.what() + "\n");
    }
  }
}

}  // namespace

REX_HOOK_RAW(sub_820C0038) {
  if (g_base.load(std::memory_order_relaxed) == nullptr) {
    u8* expected = nullptr;
    if (g_base.compare_exchange_strong(expected, base)) {
      if (const char* dir = std::getenv("SF3_STATE_DIR")) {
        REXLOG_INFO("[sf3 state] answering memory requests in {}", dir);
        std::thread(Serve, std::filesystem::path(dir)).detach();
      }
    }
  }
  __imp__sub_820C0038(ctx, base);
}

#endif  // SF3_RETAIL
