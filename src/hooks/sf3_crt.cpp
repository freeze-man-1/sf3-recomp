// Native C++ versions of the game's C runtime string and memory functions.
//
// Each function here replaces a recompiled one (see src/sites/<build>/crt_sites.h) by defining its
// symbol, which takes precedence over the weak one in the generated code. They follow the
// original PowerPC code exactly, including where it differs from the C standard: return values
// are what the original leaves in r3 (64-bit, sign-extended), and wide strings are big-endian
// 16-bit units in guest memory.
//
// SF3_NATIVE_CRT selects what runs:
//   (unset)  native versions
//   off      the recompiled originals only
//   check    both: the original runs first, then the native version on the same input; any
//            difference in r3 or in the bytes written is logged, and the original's result is
//            kept, so a mistake here cannot change the game in check mode.

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

namespace {

using GuestFn = void (*)(PPCContext&, u8*);

// --- Guest memory -------------------------------------------------------------------------------

uint8_t Byte(const u8* base, uint32_t address) { return base[address]; }

uint16_t Half(const u8* base, uint32_t address) {
  uint16_t value;
  std::memcpy(&value, base + address, 2);
  return __builtin_bswap16(value);  // guest memory is big-endian
}

// Copies one 16-bit unit as stored; no byte swap needed.
void CopyHalf(u8* base, uint32_t to, uint32_t from) { std::memmove(base + to, base + from, 2); }

uint32_t WideLength(const u8* base, uint32_t s) {
  uint32_t n = 0;
  while (Half(base, s + 2 * n)) ++n;
  return n;
}

// A pointer result: the original returns its argument register advanced, so keep its upper bits.
void ReturnPointer(PPCContext& ctx, uint64_t from, uint32_t offset) { ctx.r3.u64 = from + offset; }
void ReturnInt(PPCContext& ctx, int64_t value) { ctx.r3.s64 = value; }

// --- Memory -------------------------------------------------------------------------------------

// void* memset(void* dst, int c, size_t n)
void Native_memset(PPCContext& ctx, u8* base) {
  std::memset(base + ctx.r3.u32, ctx.r4.u8, ctx.r5.u32);
}

// void* memcpy(void* dst, const void* src, size_t n). memmove, so overlapping calls stay defined
// on the host; check mode reports them if the original would have produced something else.
void Native_memcpy(PPCContext& ctx, u8* base) {
  std::memmove(base + ctx.r3.u32, base + ctx.r4.u32, ctx.r5.u32);
}

// void* memmove(void* dst, const void* src, size_t n)
void Native_memmove(PPCContext& ctx, u8* base) {
  if (ctx.r3.u32 == ctx.r4.u32) return;
  std::memmove(base + ctx.r3.u32, base + ctx.r4.u32, ctx.r5.u32);
}

// --- Wide strings (16-bit units) ----------------------------------------------------------------

// int wcscmp(const wchar_t* a, const wchar_t* b): -1, 0 or 1.
void Native_wcscmp(PPCContext& ctx, u8* base) {
  uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  int diff;
  for (;; a += 2, b += 2) {
    uint16_t x = Half(base, a), y = Half(base, b);
    diff = int(x) - int(y);
    if (diff != 0 || y == 0) break;
  }
  ReturnInt(ctx, diff < 0 ? -1 : diff > 0 ? 1 : 0);
}

// size_t wcslen(const wchar_t* s)
void Native_wcslen(PPCContext& ctx, u8* base) { ctx.r3.u64 = WideLength(base, ctx.r3.u32); }

// int wcsncmp(const wchar_t* a, const wchar_t* b, size_t n): difference of the units where it
// stopped.
void Native_wcsncmp(PPCContext& ctx, u8* base) {
  uint32_t n = ctx.r5.u32;
  if (n == 0) return ReturnInt(ctx, 0);
  uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  for (uint32_t left = n - 1; left && Half(base, a) && Half(base, a) == Half(base, b); --left) {
    a += 2;
    b += 2;
  }
  ReturnInt(ctx, int(Half(base, a)) - int(Half(base, b)));
}

// wchar_t* wcscpy(wchar_t* dst, const wchar_t* src)
void Native_wcscpy(PPCContext& ctx, u8* base) {
  uint32_t to = ctx.r3.u32, from = ctx.r4.u32;
  for (;; to += 2, from += 2) {
    bool end = Half(base, from) == 0;
    CopyHalf(base, to, from);
    if (end) break;
  }
}

// wchar_t* wcscat(wchar_t* dst, const wchar_t* src)
void Native_wcscat(PPCContext& ctx, u8* base) {
  uint32_t to = ctx.r3.u32 + 2 * WideLength(base, ctx.r3.u32), from = ctx.r4.u32;
  for (;; to += 2, from += 2) {
    bool end = Half(base, from) == 0;
    CopyHalf(base, to, from);
    if (end) break;
  }
}

// wchar_t* wcsncpy(wchar_t* dst, const wchar_t* src, size_t n): pads with zeros to n units.
void Native_wcsncpy(PPCContext& ctx, u8* base) {
  uint32_t to = ctx.r3.u32, from = ctx.r4.u32, n = ctx.r5.u32;
  while (n) {
    bool end = Half(base, from) == 0;
    CopyHalf(base, to, from);
    to += 2;
    from += 2;
    if (end) break;
    --n;
  }
  if (n > 1) std::memset(base + to, 0, 2 * size_t(n - 1));
}

// wchar_t* wcschr(const wchar_t* s, wchar_t c): c == 0 finds the terminator.
void Native_wcschr(PPCContext& ctx, u8* base) {
  uint16_t c = ctx.r4.u16;
  uint32_t i = 0;
  while (Half(base, ctx.r3.u32 + i) && Half(base, ctx.r3.u32 + i) != c) i += 2;
  if (Half(base, ctx.r3.u32 + i) == c) return ReturnPointer(ctx, ctx.r3.u64, i);
  ctx.r3.u64 = 0;
}

// wchar_t* wcsrchr(const wchar_t* s, wchar_t c): searches back from the terminator.
void Native_wcsrchr(PPCContext& ctx, u8* base) {
  uint16_t c = ctx.r4.u16;
  uint32_t i = 2 * WideLength(base, ctx.r3.u32);
  while (i != 0 && Half(base, ctx.r3.u32 + i) != c) i -= 2;
  if (Half(base, ctx.r3.u32 + i) == c) return ReturnPointer(ctx, ctx.r3.u64, i);
  ctx.r3.u64 = 0;
}

// --- Byte strings -------------------------------------------------------------------------------

// int strncmp(const char* a, const char* b, size_t n): difference of the bytes where it stopped.
// The original tests n as a signed 64-bit value.
void Native_strncmp(PPCContext& ctx, u8* base) {
  if (ctx.r5.s64 <= 0) return ReturnInt(ctx, 0);
  uint64_t n = ctx.r5.u64;
  for (uint32_t i = 0;; ++i) {
    uint8_t x = Byte(base, ctx.r3.u32 + i), y = Byte(base, ctx.r4.u32 + i);
    int diff = int(x) - int(y);
    if (--n == 0 || x == 0 || diff != 0) return ReturnInt(ctx, diff);
  }
}

// int stricmp(const char* a, const char* b). Folds only A-Z, and when b ends returns the plain
// difference (the unfolded byte of a), as the original does.
void Native_stricmp(PPCContext& ctx, u8* base) {
  auto fold = [](int c) { return c >= 'A' && c <= 'Z' ? c | 0x20 : c; };
  for (uint32_t i = 0;; ++i) {
    int x = Byte(base, ctx.r3.u32 + i), y = Byte(base, ctx.r4.u32 + i);
    int diff = x - y;
    if (y == 0) return ReturnInt(ctx, diff);
    if (diff == 0) continue;
    diff = fold(x) - fold(y);
    if (diff != 0) return ReturnInt(ctx, diff);
  }
}

// char* strncpy(char* dst, const char* src, size_t n): pads with zeros to n bytes.
void Native_strncpy(PPCContext& ctx, u8* base) {
  uint32_t to = ctx.r3.u32, from = ctx.r4.u32, n = ctx.r5.u32;
  while (n) {
    uint8_t c = Byte(base, from++);
    base[to++] = c;
    if (c == 0) break;
    --n;
  }
  if (n > 1) std::memset(base + to, 0, n - 1);
}

// char* strchr(const char* s, int c). Compares each byte with the whole int, so a c outside
// 0..255 is never found; c == 0 finds the terminator.
void Native_strchr(PPCContext& ctx, u8* base) {
  int32_t c = ctx.r4.s32;
  for (uint32_t i = 0;; ++i) {
    uint8_t b = Byte(base, ctx.r3.u32 + i);
    if (b == c) return ReturnPointer(ctx, ctx.r3.u64, i);
    if (b == 0) break;
  }
  ctx.r3.u64 = 0;
}

// char* strrchr(const char* s, int c). Same comparison as strchr.
void Native_strrchr(PPCContext& ctx, u8* base) {
  int32_t c = ctx.r4.s32;
  uint64_t found = 0;
  for (uint32_t i = 0;; ++i) {
    uint8_t b = Byte(base, ctx.r3.u32 + i);
    if (b == c) {
      found = ctx.r3.u64 + i;
      if (c == 0) break;
    }
    if (b == 0) break;
  }
  ctx.r3.u64 = found;
}

// char* strstr(const char* haystack, const char* needle): an empty needle matches at the start.
void Native_strstr(PPCContext& ctx, u8* base) {
  uint32_t h = ctx.r3.u32, n = ctx.r4.u32;
  if (Byte(base, n) == 0) return;
  for (uint32_t i = 0; Byte(base, h + i); ++i) {
    uint32_t j = 0;
    while (Byte(base, n + j) && Byte(base, h + i + j) == Byte(base, n + j)) ++j;
    if (Byte(base, n + j) == 0) return ReturnPointer(ctx, ctx.r3.u64, i);
  }
  ctx.r3.u64 = 0;
}

// --- What each function may write, for check mode -----------------------------------------------

struct Span {
  uint32_t address = 0;
  uint32_t length = 0;
};

Span Writes_none(const PPCContext&, const u8*) { return {}; }
Span Writes_bytes(const PPCContext& ctx, const u8*) { return {ctx.r3.u32, ctx.r5.u32}; }
Span Writes_units(const PPCContext& ctx, const u8*) { return {ctx.r3.u32, 2 * ctx.r5.u32}; }
Span Writes_wcscpy(const PPCContext& ctx, const u8* base) {
  return {ctx.r3.u32, 2 * (WideLength(base, ctx.r4.u32) + 1)};
}
Span Writes_wcscat(const PPCContext& ctx, const u8* base) {
  return {ctx.r3.u32, 2 * (WideLength(base, ctx.r3.u32) + WideLength(base, ctx.r4.u32) + 1)};
}

constexpr auto Writes_memset = Writes_bytes, Writes_memcpy = Writes_bytes,
               Writes_memmove = Writes_bytes, Writes_strncpy = Writes_bytes,
               Writes_wcsncpy = Writes_units, Writes_wcscmp = Writes_none,
               Writes_wcslen = Writes_none, Writes_wcsncmp = Writes_none,
               Writes_wcschr = Writes_none, Writes_wcsrchr = Writes_none,
               Writes_strncmp = Writes_none, Writes_stricmp = Writes_none,
               Writes_strchr = Writes_none, Writes_strrchr = Writes_none,
               Writes_strstr = Writes_none;

// --- Dispatch -----------------------------------------------------------------------------------

struct Entry {
  const char* name;
  GuestFn native;
  GuestFn original;
  Span (*writes)(const PPCContext&, const u8*);
  std::atomic<uint64_t> calls{0};
  std::atomic<uint64_t> differences{0};
};

enum class Mode { kNative, kOff, kCheck };

Mode ReadMode() {
  const char* value = std::getenv("SF3_NATIVE_CRT");
  std::string_view v = value ? value : "";
  Mode mode = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
  REXLOG_INFO("[sf3 crt] C runtime functions: {}",
              mode == Mode::kOff     ? "recompiled originals (SF3_NATIVE_CRT=off)"
              : mode == Mode::kCheck ? "checking native against original (SF3_NATIVE_CRT=check)"
                                     : "native");
  return mode;
}

constexpr uint32_t kMaxChecked = 64u << 20;  // larger writes run native without a check

void Check(Entry& e, PPCContext& ctx, u8* base) {
  Span span = e.writes(ctx, base);
  if (span.length > kMaxChecked) return e.native(ctx, base);

  thread_local std::vector<u8> before, after_original;
  u8* dest = base + span.address;
  before.assign(dest, dest + span.length);

  const uint64_t r3 = ctx.r3.u64, r4 = ctx.r4.u64, r5 = ctx.r5.u64;
  PPCContext original = ctx;
  e.original(original, base);
  after_original.assign(dest, dest + span.length);

  std::copy(before.begin(), before.end(), dest);
  e.native(ctx, base);

  uint64_t calls = e.calls.fetch_add(1) + 1;
  bool same_result = ctx.r3.u64 == original.r3.u64;
  auto mismatch = std::mismatch(after_original.begin(), after_original.end(), dest);
  if (!same_result || mismatch.first != after_original.end()) {
    uint64_t n = e.differences.fetch_add(1) + 1;
    if (n <= 10) {
      REXLOG_WARN(
          "[sf3 crt] {} differs (r3={:#x} r4={:#x} r5={:#x}): result {:#x}, original {:#x}; "
          "{}",
          e.name, r3, r4, r5, ctx.r3.u64, original.r3.u64,
          mismatch.first == after_original.end()
              ? std::string("memory same")
              : "memory differs at byte " +
                            std::to_string(mismatch.first - after_original.begin()));
    }
    // Keep the original's result.
    std::copy(after_original.begin(), after_original.end(), dest);
    ctx = original;
  }
  if (calls == 1 || ((calls & (calls - 1)) == 0 && calls >= 1024)) {
    REXLOG_INFO("[sf3 crt] {}: {} calls checked, {} differ", e.name, calls,
                e.differences.load());
  }
}

void Dispatch(Entry& e, PPCContext& ctx, u8* base) {
  static const Mode mode = ReadMode();
  switch (mode) {
    case Mode::kNative: return e.native(ctx, base);
    case Mode::kOff: return e.original(ctx, base);
    case Mode::kCheck: return Check(e, ctx, base);
  }
}

}  // namespace

#define SF3_CRT(fn, symbol)                                                         \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*);                     \
  namespace {                                                                       \
  Entry g_##symbol{#fn, &Native_##fn, &__imp__##symbol, Writes_##fn};               \
  }                                                                                 \
  REX_HOOK_RAW(symbol) { Dispatch(g_##symbol, ctx, base); }

#ifdef SF3_RETAIL
#include "sites/retail/crt_sites.h"
#else
#include "sites/devkit/crt_sites.h"
#endif
