// sf3 - small functions of the developer's engine, native (retail build). See
// src/sites/retail/engine_sites.h for the list and the layouts they work on.
//
// Picked from a battle profile (2026-12-19, NOTES.md "Naming and native functions from a battle"):
// each runs hundreds to thousands of times a frame. They follow the originals exactly, including
// what they do with odd input (a node missing from its parent's list, a list walk that never finds
// its node).
//
// SF3_NATIVE_ENGINE=off runs the recompiled originals. =check runs, for every call the game makes,
// the native version and then the original on the same memory, and compares r3 and what they wrote.

#ifdef SF3_RETAIL

#include <atomic>
#include <bit>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

#define SF3_ENGINE(name, symbol, result, output)                \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/engine_sites.h"
#undef SF3_ENGINE

extern "C" void sub_821F0840(PPCContext& __restrict, u8*);  // Matrix_Multiply(out, a, b), VMX

namespace {

using namespace sf3;

void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }

// --- Lists ------------------------------------------------------------------------------------------

// (list, node, after): links node in after `after` if `after` is in the list, else at the end.
void Native_List_InsertAfter(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, node = ctx.r4.u32;
  uint32_t after = ctx.r5.u32;
  bool found = false;
  if (after != 0) {
    for (uint32_t n = Load32(base, list); n != 0; n = Load32(base, n)) {
      if (n == after) {
        found = true;
        break;
      }
    }
  }
  if (!found) after = Load32(base, list + 4);
  const uint32_t next = after != 0 ? Load32(base, after) : 0;
  Store32(base, after != 0 ? after : list, node);
  Store32(base, node + 4, after);
  Store32(base, node, next);
  Store32(base, next != 0 ? next + 4 : list + 4, node);
}

// (list, node): unlinks node if it is in the list (its own links stay); 1 if it was.
void Native_List_Remove(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, node = ctx.r4.u32;
  if (node == 0) return Ret(ctx, 0);
  uint32_t n = Load32(base, list);
  while (n != 0 && n != node) n = Load32(base, n);
  if (n == 0) return Ret(ctx, 0);
  const uint32_t prev = Load32(base, node + 4), next = Load32(base, node);
  Store32(base, prev != 0 ? prev : list, next);
  Store32(base, next != 0 ? next + 4 : list + 4, prev);
  Ret(ctx, 1);
}

// --- UI rectangles ----------------------------------------------------------------------------------

// (a, out, b): out = a ∩ b, as x, y, width, height at +14 and +4; width and height 0 (at +1C/+20
// only) when either is empty or they do not overlap. Returns out. Single precision, like fadds;
// comparisons with NaN fail like fcmpu's branches.
void Native_UIRect_Intersect(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, out = ctx.r4.u32, b = ctx.r5.u32;
  const float zero = LoadF32(base, 0x82000CDC);
  const float aw = LoadF32(base, a + 0x1C), ah = LoadF32(base, a + 0x20);
  const float bw = LoadF32(base, b + 0x1C), bh = LoadF32(base, b + 0x20);
  auto empty = [&] {
    StoreF32(base, out + 0x1C, zero);
    StoreF32(base, out + 0x20, zero);
    Ret(ctx, out);
  };
  if (aw == zero || ah == zero || bw == zero || bh == zero) return empty();
  const float bx = LoadF32(base, b + 0x14), by = LoadF32(base, b + 0x18);
  const float ax = LoadF32(base, a + 0x14), ay = LoadF32(base, a + 0x18);
  const float right = bx + bw, bottom = by + bh;
  if (!(ax < right) || !(ax + aw > bx)) return empty();
  if (!(ay < bottom) || !(ay + ah > by)) return empty();
  const float left = ax > bx ? ax : bx;
  const float top = ay > by ? ay : by;
  float r = aw + ax;
  if (!(r < right)) r = right;
  float t = ah + ay;
  if (!(t < bottom)) t = bottom;
  const float w = r - left, h = t - top;
  for (const uint32_t at : {out + 0x14, out + 4}) {
    StoreF32(base, at, left);
    StoreF32(base, at + 4, top);
    StoreF32(base, at + 8, w);
    StoreF32(base, at + 12, h);
  }
  Ret(ctx, out);
}

// --- Scene graph ------------------------------------------------------------------------------------

constexpr uint32_t kOutOfDate = 0x8201B460;  // 1e10, written to world[0][0]
constexpr uint32_t kParent = 0x90, kNext = 0x94, kChild = 0x98;

void InvalidateWorld(u8* base, uint32_t node) {
  uint32_t child = Load32(base, node + kChild);  // read before the marker is written, as the original
  Store32(base, node + 0x10, Load32(base, kOutOfDate));
  for (; child != 0; child = Load32(base, child + kNext)) InvalidateWorld(base, child);
}
void Native_SceneNode_InvalidateWorld(PPCContext& ctx, u8* base) { InvalidateWorld(base, ctx.r3.u32); }

// world = local x parent's world, the parent's first; a root's world is its local matrix (copied
// with 16-byte aligned vector loads and stores, as the original does).
void UpdateWorld(PPCContext& ctx, u8* base, uint32_t node) {
  if (!(LoadF32(base, node + 0x10) == LoadF32(base, kOutOfDate))) return;
  const uint32_t parent = Load32(base, node + kParent);
  if (parent != 0) {
    UpdateWorld(ctx, base, parent);
    Call(sub_821F0840, ctx, base, node + 0x10, node + 0x50, Load32(base, node + kParent) + 0x10);
  } else {
    std::memmove(base + ((node + 0x10) & ~0xFu), base + ((node + 0x50) & ~0xFu), 0x40);
  }
}
void Native_SceneNode_UpdateWorld(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  UpdateWorld(ctx, base, saved.r3.u32);
  ctx.r1 = saved.r1;
}

// (node, parent or 0): brings the world matrix up to date, unlinks the node from its parent's
// children, appends it to the new parent's, and marks its subtree out of date. Returns 1.
void Native_SceneNode_SetParent(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32, parent = ctx.r4.u32;
  {
    const PPCContext saved = ctx;
    Call(sub_821F0A98, ctx, base, node);
    ctx = saved;
  }
  const uint32_t old = Load32(base, node + kParent);
  if (old != 0) {
    uint32_t prev = 0;
    for (uint32_t c = Load32(base, old + kChild); c != 0 && c != node; c = Load32(base, c + kNext)) prev = c;
    // Not found: prev is the last child, which then gets the node's next (as the original does).
    Store32(base, prev != 0 ? prev + kNext : old + kChild, Load32(base, node + kNext));
    Store32(base, node + kNext, 0);
    Store32(base, node + kParent, 0);
  }
  if (parent != 0) {
    Store32(base, node + kParent, parent);
    Store32(base, node + kNext, 0);
    uint32_t last = 0;
    for (uint32_t c = Load32(base, parent + kChild); c != 0; c = Load32(base, c + kNext)) last = c;
    Store32(base, last != 0 ? last + kNext : parent + kChild, node);
  }
  {
    const PPCContext saved = ctx;
    Call(sub_821F07F0, ctx, base, node);
    ctx = saved;
  }
  Ret(ctx, 1);
}

// --- Animation curves -------------------------------------------------------------------------------

// (curve, time f1, hint, direction): the key at or before the time, compared as the float's bits
// (times are not negative). Tries the hint and the next three keys in the direction (bit 0 of r6:
// forward), then a binary search. 0 when the time is before the first key.
void Native_AnimCurve_FindKey(PPCContext& ctx, u8* base) {
  const uint32_t curve = ctx.r3.u32;
  const uint32_t time = std::bit_cast<uint32_t>(float(ctx.f1.f64));
  const uint32_t keys = Load32(base, curve);
  if (time < Load32(base, keys)) return Ret(ctx, 0);
  const uint32_t n = Load32(base, curve + 8);
  if (n == 0) return __imp__sub_821E90B0(ctx, base);  // a division by zero in the original
  const uint32_t stride = Load32(base, curve + 4) + 1;  // words per key
  const uint32_t step = ((ctx.r6.u32 << 1) & 2) - 1;    // +1 or -1
  uint32_t probe = n + ctx.r5.u32;
  auto key = [&](uint32_t i) { return Load32(base, keys + stride * i * 4); };
  for (int tries = 0; tries < 4; ++tries, probe += step) {
    const uint32_t i = probe % n;
    const uint32_t k = key(i);
    if (i == n - 1) {
      if (time >= k) return Ret(ctx, i);
    } else if (time >= k && time < key(i + 1)) {
      return Ret(ctx, i);
    }
  }
  uint32_t lo = 0, hi = n - 1;
  while (hi > lo) {
    const uint32_t mid = (hi + lo + 1) >> 1;
    const uint32_t k = key(mid);
    if (k < time) {
      lo = mid;
    } else if (k == time) {
      return Ret(ctx, mid);
    } else {
      hi = mid - 1;
    }
  }
  Ret(ctx, lo);
}

// --- Check ------------------------------------------------------------------------------------------

enum class Result { Int, Void };
enum class Output { None, List, Rect, Subtree, Ancestors, Family };
using NativeFn = void (*)(PPCContext&, u8*);
using OriginalFn = void (*)(PPCContext& __restrict, u8*);
struct Function {
  const char* name;
  OriginalFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_ENGINE(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/engine_sites.h"
};
#undef SF3_ENGINE
#define SF3_ENGINE(name, symbol, result, output) kEngine_##name,
enum FunctionIndex {
#include "sites/retail/engine_sites.h"
};
#undef SF3_ENGINE

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_ENGINE");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 engine] lists, UI rectangles, scene nodes, animation keys: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "native, then the originals, compared (SF3_NATIVE_ENGINE=check)"
                                    : "recompiled originals (SF3_NATIVE_ENGINE=off)");
    return m;
  }();
  return mode;
}
enum class Side { kNone, kOriginal, kNative };
thread_local Side t_side = Side::kNone;

struct Range {
  uint32_t at, size;
};
std::atomic<uint32_t> g_calls[std::size(kFunctions)];
std::atomic<int> g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 engine] {} differs: {}", name, what);
}

bool Plausible(uint32_t a) { return a >= 0x10000 && a < 0xF0000000u; }

// Every node of a list (at most 4096), each node's two links.
void AddList(const u8* base, uint32_t list, std::vector<Range>& out) {
  if (!Plausible(list)) return;
  out.push_back({list, 8});
  uint32_t n = Load32(base, list);
  for (int i = 0; i < 4096 && Plausible(n); ++i, n = Load32(base, n)) out.push_back({n, 8});
}
// A node's world matrix and links, and the same for every node below it (at most 4096).
void AddSubtree(const u8* base, uint32_t node, std::vector<Range>& out, int& budget) {
  if (!Plausible(node) || --budget < 0) return;
  out.push_back({node + 0x10, 0x90});
  for (uint32_t c = Load32(base, node + kChild); Plausible(c) && budget > 0; c = Load32(base, c + kNext))
    AddSubtree(base, c, out, budget);
}
void AddAncestors(const u8* base, uint32_t node, std::vector<Range>& out) {
  for (int i = 0; i < 256 && Plausible(node); ++i, node = Load32(base, node + kParent)) out.push_back({node + 0x10, 0x90});
}

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  std::vector<Range> out;
  switch (f.output) {
    case Output::None: break;
    case Output::List:
      AddList(base, ctx.r3.u32, out);
      if (Plausible(ctx.r4.u32)) out.push_back({ctx.r4.u32, 8});
      break;
    case Output::Rect: out.push_back({ctx.r4.u32 + 4, 0x20}); break;
    case Output::Subtree: {
      int budget = 4096;
      AddSubtree(base, ctx.r3.u32, out, budget);
      break;
    }
    case Output::Ancestors: AddAncestors(base, ctx.r3.u32, out); break;
    case Output::Family: {
      int budget = 4096;
      AddSubtree(base, ctx.r3.u32, out, budget);
      AddAncestors(base, ctx.r3.u32, out);
      for (const uint32_t p : {Load32(base, ctx.r3.u32 + kParent), ctx.r4.u32}) {
        if (!Plausible(p)) continue;
        AddAncestors(base, p, out);
        for (uint32_t c = Load32(base, p + kChild); Plausible(c) && --budget > 0; c = Load32(base, c + kNext))
          out.push_back({c + 0x10, 0x90});
      }
      break;
    }
  }
  std::erase_if(out, [](const Range& r) { return !Plausible(r.at) || r.size == 0; });
  return out;
}

void Compare(const Function& f, PPCContext& ctx, u8* base) {
  const std::vector<Range> ranges = OutputsOf(f, ctx, base);
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  f.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const uint32_t sp = ctx.r1.u32;
  for (const Range& r : ranges) native.insert(native.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data() + before.size();
  for (auto r = ranges.rbegin(); r != ranges.rend(); ++r) {
    from -= r->size;
    std::memcpy(base + r->at, from, r->size);
  }
  ctx = args;
  t_side = Side::kOriginal;
  f.original(ctx, base);
  t_side = Side::kNone;
  if (f.result == Result::Int && ctx.r3.u32 != n3)
    Fail(f.name, std::format("r3 is {:08X}, native {:08X} (args {:08X} {:08X} {:08X} {:08X} f1 {})", ctx.r3.u32, n3,
                             args.r3.u32, args.r4.u32, args.r5.u32, args.r6.u32, args.f1.f64));
  if (sp != args.r1.u32) Fail(f.name, "the stack pointer moved");
  const u8* expected = native.data();
  for (const Range& r : ranges) {
    for (uint32_t i = 0; i < r.size; ++i) {
      if (base[r.at + i] == expected[i]) continue;
      Fail(f.name, std::format("memory at {:08X}+{:X} is {:02X}, native {:02X}", r.at, i, base[r.at + i], expected[i]));
      return;
    }
    expected += r.size;
  }
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  Compare(f, ctx, base);
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 engine] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 1000000 == 0)
    REXLOG_INFO("[sf3 engine] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_ENGINE(name, symbol, result, output)                              \
  REX_HOOK_RAW(symbol) {                                                      \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                              \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                \
    if (mode == Mode::kCheck) return Checked(kEngine_##name, ctx, base);      \
    static std::atomic_flag called;                                           \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 engine] first call: " #name); \
    Native_##name(ctx, base);                                                 \
  }
#include "sites/retail/engine_sites.h"

#endif  // SF3_RETAIL
