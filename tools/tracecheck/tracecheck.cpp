// tracecheck - runs native functions (src/hooks/sf3_battlecombat*.cpp) against the traced copies of
// the recompiled originals on made-up memory, arguments and call results, without the game.
//
//   tools/tracecheck/run.sh [--cases N] [--seed S] [--case K] [--uncovered] [--steps N] [--jobs N]
//                         [name or address ...]
//
// Every byte of memory has a value that follows from the seed and its address: small numbers,
// pointers into a few blocks, floats, and constants the function compares with; the game's
// read-only data comes from analysis/retail.pe. No function is really called: each call returns a
// made-up value (memset, memcpy and memmove do their work). In half of the cases a call also changes
// locals whose address it got, in a quarter it changes something the caller has read before.
// A failure prints its case number; --case K runs only that one. --uncovered lists the original's
// branch targets that no case reached.

#include <algorithm>
#include <bit>
#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <iterator>
#include <map>
#include <set>
#include <string>
#include <vector>

#include <sys/wait.h>
#include <unistd.h>

#include "../../src/hooks/sf3_trace.h"
#include "tracecheck.h"

extern "C" void sub_82209D60(PPCContext&, u8*);  // memset
extern "C" void sub_8220A910(PPCContext&, u8*);  // memcpy
extern "C" void sub_8220CD90(PPCContext&, u8*);  // memmove
extern "C" void sub_8220F618(PPCContext&, u8*);  // memcpy_s

namespace sf3::combat {
extern const trace::Function* const kFunctionTable;
extern const int kFunctionCount;
}  // namespace sf3::combat

namespace sf3::trace::offline {
uint32_t g_step_limit = 4000;
bool g_vectors = false;
namespace {

std::vector<uint8_t> g_image;
struct Range {
  uint32_t lo, hi;
};
std::vector<Range> g_constant;  // sections nothing writes

void ReadImage(const char* path) {
  std::ifstream f(path, std::ios::binary);
  g_image.assign(std::istreambuf_iterator<char>(f), {});
  if (g_image.size() < 0x1000) {
    std::fprintf(stderr, "cannot read %s\n", path);
    std::exit(2);
  }
  auto le32 = [](size_t at) {
    uint32_t v;
    std::memcpy(&v, &g_image[at], 4);
    return v;
  };
  const uint32_t pe = le32(0x3C);
  const uint32_t count = le32(pe + 6) & 0xFFFF, optional = le32(pe + 20) & 0xFFFF;
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t s = pe + 24 + optional + 40 * i;
    if (le32(s + 36) & 0x80000000u) continue;  // writable
    g_constant.push_back({0x82000000u + le32(s + 12), 0x82000000u + le32(s + 12) + le32(s + 8)});
  }
}

uint64_t Mix(uint64_t x) {
  x += 0x9E3779B97F4A7C15ull;
  x = (x ^ (x >> 30)) * 0xBF58476D1CE4E5B9ull;
  x = (x ^ (x >> 27)) * 0x94D049BB133111EBull;
  return x ^ (x >> 31);
}

uint64_t g_seed = 0;
uint64_t g_draws = 0;
bool g_battle = false;  // planning.cpp made this case
bool g_change_locals = false, g_change_memory = false;
const uint32_t* g_constants = nullptr;
int g_constant_count = 0;
ByteMap g_memory;
std::set<uint32_t> g_points;
int g_zero = 0, g_pointer = 0;  // this case's shares, percent

}  // namespace
float MadeFloat(uint64_t r) {
  static const float kSome[] = {0.0f, 1.0f, -1.0f, 0.5f, 2.0f, 100.0f, 0.01f, -0.5f};
  if (r % 4 == 0) return kSome[(r >> 8) % 8];
  if (r % 4 == 1) return float(int32_t((r >> 8) % 2001) - 1000) / 8.0f;
  return float(int32_t((r >> 8) % 2000001) - 1000000) / 7001.0f;
}
namespace {
uint32_t MadeWord(uint64_t r) {
  const int kind = int(r % 100);
  r = Mix(r);
  if (kind < g_zero) return 0;
  if (kind < g_zero + g_pointer) return 0x40010000u + uint32_t(r % 14) * 0x4000u + uint32_t((r >> 16) % 4 == 0 ? (r >> 20) % 64 * 0x10 : 0);
  switch ((r >> 8) % 10) {
    case 0: case 1: return uint32_t((r >> 16) % 8);
    case 2: return uint32_t((r >> 16) % 130);
    case 3: return uint32_t(-int32_t((r >> 16) % 5));
    case 4: case 5: return std::bit_cast<uint32_t>(MadeFloat(r >> 16));
    case 6: {  // four small bytes
      uint32_t v = 0;
      for (int i = 0; i < 4; ++i) v = v << 8 | uint8_t(int((r >> (16 + 8 * i)) % 13) - 1);
      return v;
    }
    case 7: return uint32_t(r >> 32);
    default: {
      uint32_t v = g_constants[(r >> 16) % uint32_t(g_constant_count)];
      if ((r >> 40) % 4 == 0) v += uint32_t((r >> 44) % 3) - 1;
      const int shape = int((r >> 48) % 4);  // whole, or as bytes or halves of the word
      return shape < 2 ? v : shape == 2 ? (v & 0xFF) * 0x01010101u : (v & 0xFFFF) * 0x10001u;
    }
  }
}
}  // namespace
uint64_t Draw() { return Mix(g_seed * 1000003 + ++g_draws); }

uint8_t Memory(uint32_t a) {
  if (const auto it = g_memory.find(a); it != g_memory.end()) return it->second;
  for (const Range& r : g_constant)
    if (a >= r.lo && a < r.hi) return a - 0x82000000u < g_image.size() ? g_image[a - 0x82000000u] : 0;
  const uint32_t w = MadeWord(Mix(g_seed ^ (uint64_t(a & ~3u) << 20)));
  return uint8_t(w >> (8 * (3 - (a & 3))));
}
void SetMemory(uint32_t a, uint8_t v) { g_memory[a] = v; }
void Point(uint32_t a) { g_points.insert(a); }

void Answer(PPCContext& ctx, void (*fn)(PPCContext&, u8*), uint32_t read, uint32_t changes, uint32_t top,
            const ByteMap& known) {
  PPCRegister* const args[8] = {&ctx.r3, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7, &ctx.r8, &ctx.r9, &ctx.r10};
  auto copy = [&](uint32_t to, uint32_t from, uint32_t n) {
    if (n > 0x10000) throw Discard{};
    std::vector<uint8_t> bytes(n);
    for (uint32_t i = 0; i < n; ++i) bytes[i] = Memory(from + i);
    for (uint32_t i = 0; i < n; ++i) SetMemory(to + i, bytes[i]);
  };
  uint32_t result = MadeWord(Draw());
  if (fn == sub_82209D60) {
    if (ctx.r5.u32 > 0x10000) throw Discard{};
    for (uint32_t i = 0; i < ctx.r5.u32; ++i) SetMemory(ctx.r3.u32 + i, ctx.r4.u8);
    result = ctx.r3.u32;
  } else if (fn == sub_8220A910 || fn == sub_8220CD90) {
    copy(ctx.r3.u32, ctx.r4.u32, ctx.r5.u32);
    result = ctx.r3.u32;
  } else if (fn == sub_8220F618) {
    copy(ctx.r3.u32, ctx.r5.u32, ctx.r6.u32);
    result = 0;
  } else if (!g_battle || !AnswerPlanning(ctx, fn, result)) {
    if (g_change_locals)
      for (int i = 0; i < 8; ++i) {
        const uint32_t p = args[i]->u32;
        if (!(read >> i & 1)) continue;
        if (p >= top || p < top - 0x10000 || (p & 3) || !g_memory.contains(p) || Draw() % 2) continue;
        const uint32_t w = MadeWord(Draw());
        for (uint32_t k = 0; k < 4; ++k) SetMemory(p + k, uint8_t(w >> (8 * (3 - k))));
      }
    if (g_change_memory && !known.empty()) {
      std::vector<uint32_t> words;
      for (const auto& [a, v, used] : known)
        if ((a & 3) == 0 && (a >= top || a < top - 0x10000) && (a < 0x82000000u || a >= 0x825D0000u)) words.push_back(a);
      std::sort(words.begin(), words.end());
      if (!words.empty()) {
        const uint32_t a = words[Draw() % words.size()], w = MadeWord(Draw());
        for (uint32_t k = 0; k < 4; ++k) SetMemory(a + k, uint8_t(w >> (8 * (3 - k))));
      }
    }
  }
  // The registers a call may change: nothing sensible is left in them.
  PPCRegister* const ints[13] = {&ctx.r0, nullptr, nullptr, nullptr, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7,
                                 &ctx.r8, &ctx.r9, &ctx.r10, &ctx.r11, &ctx.r12};
  PPCRegister* const reals[14] = {&ctx.f0, nullptr, &ctx.f2, &ctx.f3, &ctx.f4, &ctx.f5, &ctx.f6, &ctx.f7,
                                  &ctx.f8, &ctx.f9, &ctx.f10, &ctx.f11, &ctx.f12, &ctx.f13};
  for (int i = 0; i < 13; ++i)
    if (ints[i] && changes >> i & 1) ints[i]->u64 = uint32_t(Draw());
  for (int i = 0; i < 14; ++i)
    if (reals[i] && changes >> (16 + i) & 1) reals[i]->f64 = MadeFloat(Draw());
  ctx.r3.u64 = result;
  ctx.f1.f64 = MadeFloat(Draw());
}

namespace {

int RunFunction(const Function& f, uint64_t seed, int cases, int only, bool uncovered) {
  const Info info = InfoOf(f.address);
  if (info.constants == nullptr) {
    std::printf("%08X %-36s NO TRACED COPY (run tools/tracegen.py)\n", f.address, f.name);
    return 1;
  }
  std::map<std::string, std::pair<int, int>> failures;  // by the difference's first words: count, first case
  std::map<std::string, std::string> examples;
  std::set<uint32_t> reached;
  int ran = 0, failed = 0, odd = 0;
  for (int n = only >= 0 ? only : 0; n < (only >= 0 ? only + 1 : cases); ++n) {
    g_seed = Mix(Mix(seed) ^ (uint64_t(f.address) << 32) ^ uint64_t(n));
    g_draws = 0;
    g_memory.clear();
    g_points.clear();
    g_vectors = false;
    g_constants = info.constants;
    g_constant_count = info.constant_count;
    g_zero = int(Draw() % 45);
    g_pointer = int(10 + Draw() % 45);
    g_change_locals = Draw() % 2;
    g_change_memory = Draw() % 4 == 0;
    alignas(0x40) PPCContext ctx{};
    PPCRegister* const args[8] = {&ctx.r3, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7, &ctx.r8, &ctx.r9, &ctx.r10};
    PPCRegister* const reals[8] = {&ctx.f1, &ctx.f2, &ctx.f3, &ctx.f4, &ctx.f5, &ctx.f6, &ctx.f7, &ctx.f8};
    for (int i = 0; i < 8; ++i) {
      const uint32_t block = 0x40010000u + uint32_t(Draw() % 14) * 0x4000u;
      args[i]->u64 = Draw() % 100 < (i == 0 ? 95 : 55) ? block : MadeWord(Draw());
      reals[i]->f64 = MadeFloat(Draw());
    }
    g_battle = f.address == kPlanningFunction && Draw() % 8 != 0;
    if (g_battle) MakeBattle(ctx);
    ctx.r1.u64 = 0x700F0000u;
    ctx.r13.u64 = 0x7F000000u;
    ctx.lr = 0x82000000u;
    const uint32_t first = ctx.r3.u32;
    std::string why;
    try {
      why = Check(f, ctx, nullptr);
    } catch (const Discard&) {
      t_replay = nullptr;
      continue;
    }
    ++ran;
    reached.insert(g_points.begin(), g_points.end());
    if (why.empty()) continue;
    // An object at an odd address cannot happen in the game; the vector copies round it down.
    if (g_vectors && first % 16 != 0 && only < 0) {
      ++odd;
      continue;
    }
    ++failed;
    std::string key = why.substr(0, why.find(" is "));  // without the values
    key = key.substr(0, key.find(" ["));
    auto [it, fresh] = failures.try_emplace(key, 0, n);
    ++it->second.first;
    if (fresh) examples[key] = why;
  }
  int missed = 0;
  for (int i = 0; i < info.point_count; ++i) missed += !reached.contains(info.points[i]);
  std::printf("%08X %-36s %s %d cases, %d differ, %d of %d branch targets reached\n", f.address, f.name,
              failed ? "DIFFERS" : ran == 0 ? "NOT RUN" : "ok     ", ran, failed, info.point_count - missed, info.point_count);
  if (odd) std::printf("    and %d cases differ with an unaligned first argument\n", odd);
  std::vector<std::pair<std::string, std::pair<int, int>>> sorted(failures.begin(), failures.end());
  std::sort(sorted.begin(), sorted.end(), [](const auto& a, const auto& b) { return a.second.first > b.second.first; });
  for (size_t i = 0; i < sorted.size() && i < 4; ++i)
    std::printf("    %d times, first in --case %d: %s\n", sorted[i].second.first, sorted[i].second.second,
                examples[sorted[i].first].c_str());
  if (uncovered && missed) {
    std::printf("    never reached:");
    for (int i = 0; i < info.point_count; ++i)
      if (!reached.contains(info.points[i])) std::printf(" %08X", info.points[i]);
    std::printf("\n");
  }
  return failed != 0 || ran == 0;
}

}  // namespace
}  // namespace sf3::trace::offline

namespace sf3::traced {
void CallAddress(PPCContext&, u8*, uint32_t) { std::abort(); }  // every run here is on a record
}  // namespace sf3::traced

int main(int argc, char** argv) {
  using namespace sf3::trace;
  int cases = 10000, only = -1, jobs = 2;
  uint64_t seed = 1;
  bool uncovered = false;
  std::vector<std::string> names;
  const char* image = "analysis/retail.pe";
  for (int i = 1; i < argc; ++i) {
    const std::string a = argv[i];
    if (a == "--cases" && i + 1 < argc) cases = std::atoi(argv[++i]);
    else if (a == "--seed" && i + 1 < argc) seed = std::strtoull(argv[++i], nullptr, 0);
    else if (a == "--case" && i + 1 < argc) only = std::atoi(argv[++i]);
    else if (a == "--steps" && i + 1 < argc) offline::g_step_limit = uint32_t(std::atoi(argv[++i]));
    else if (a == "--jobs" && i + 1 < argc) jobs = std::clamp(std::atoi(argv[++i]), 1, 2);
    else if (a == "--uncovered") uncovered = true;
    else names.push_back(a);
  }
  offline::ReadImage(image);
  g_on = true;
  std::vector<const Function*> list;
  for (int i = 0; i < sf3::combat::kFunctionCount; ++i) {
    const Function& f = sf3::combat::kFunctionTable[i];
    char address[16];
    std::snprintf(address, sizeof(address), "%08X", f.address);
    if (names.empty() || std::any_of(names.begin(), names.end(), [&](const std::string& n) { return n == f.name || n == address; }))
      list.push_back(&f);
  }
  // One process per function, several at a time; each prints its lines at once at its end.
  int bad = 0, running = 0;
  std::map<pid_t, const Function*> children;
  auto wait_one = [&] {
    int status = 0;
    const pid_t child = wait(&status);
    if (child < 0) return;
    --running;
    bad += !(WIFEXITED(status) && WEXITSTATUS(status) == 0);
    if (WIFSIGNALED(status))
      std::printf("%08X %-36s DIFFERS its check was ended by signal %d\n", children[child]->address, children[child]->name,
                  WTERMSIG(status));
    std::fflush(stdout);
  };
  for (const Function* f : list) {
    if (running >= jobs) wait_one();
    const pid_t child = fork();
    if (child < 0) {
      std::perror("fork");
      return 2;
    }
    if (child == 0) {
      static char buffer[1 << 16];
      std::setvbuf(stdout, buffer, _IOFBF, sizeof(buffer));
      const int result = offline::RunFunction(*f, seed, cases, only, uncovered);
      std::fflush(stdout);
      _exit(result);
    }
    children[child] = f;
    ++running;
  }
  while (running > 0) wait_one();
  std::printf("%zu functions, %d with differences or not run\n", list.size(), bad);
  return bad != 0;
}
