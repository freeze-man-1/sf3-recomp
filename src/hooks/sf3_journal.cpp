// sf3 - the call journal for checking native code that calls other guest functions. See
// sf3_journal.h.

#ifdef SF3_RETAIL

#include "sf3_journal.h"

#include <bit>
#include <cmath>
#include <cstring>
#include <algorithm>
#include <format>

#include <rex/ppc/hook.h>

namespace sf3 {

bool g_journal_used = false;
thread_local CallJournal* t_journal = nullptr;

namespace {

constexpr uint32_t kStackHashBytes = 0x40;

// The caller's frame: from the call's r1 up to the checked function's entry r1.
Range FrameOf(const CallJournal& j, uint64_t r1) {
  const uint32_t lo = uint32_t(r1);
  if (j.frame_top <= lo || j.frame_top - lo > 0x8000) return {lo, 0};
  return {lo, j.frame_top - lo};
}

uint64_t HashBytes(const u8* p, uint32_t n) {
  uint64_t h = 0xCBF29CE484222325ull;
  for (uint32_t i = 0; i < n; ++i) h = (h ^ p[i]) * 0x100000001B3ull;
  return h | 1;
}

// A hash of the bytes a pointer argument points at, when it points into the caller's frame. The top
// 0x100 bytes of the frame are left out: the original saves registers there, the native code not.
constexpr uint32_t kSaveArea = 0x100;
uint64_t StackHash(const CallJournal& j, const u8* base, uint64_t r1, uint64_t arg) {
  const Range f = FrameOf(j, r1);
  const uint32_t a = uint32_t(arg);
  if (f.size <= kSaveArea || a < f.at || a >= f.at + f.size - kSaveArea) return 0;
  const uint32_t n = std::min(kStackHashBytes, f.at + f.size - kSaveArea - a);
  return HashBytes(base + a, n);
}

const uint64_t* Ints(const PPCContext& c, int i) {
  switch (i) {
    case 0: return &c.r3.u64;
    case 1: return &c.r4.u64;
    case 2: return &c.r5.u64;
    case 3: return &c.r6.u64;
    case 4: return &c.r7.u64;
    case 5: return &c.r8.u64;
    case 6: return &c.r9.u64;
    default: return &c.r10.u64;
  }
}
const uint64_t* Floats(const PPCContext& c, int i) {
  switch (i) {
    case 0: return &c.f1.u64;
    case 1: return &c.f2.u64;
    case 2: return &c.f3.u64;
    case 3: return &c.f4.u64;
    case 4: return &c.f5.u64;
    case 5: return &c.f6.u64;
    case 6: return &c.f7.u64;
    default: return &c.f8.u64;
  }
}

// The watch plus the caller's frame at this call.
std::vector<Range> Watched(const CallJournal& j, uint64_t r1) {
  std::vector<Range> w = j.watch;
  const Range f = FrameOf(j, r1);
  if (f.size) w.push_back(f);
  return w;
}

}  // namespace

std::vector<uint8_t> Snapshot(const u8* base, const std::vector<Range>& ranges) {
  std::vector<uint8_t> out;
  for (const Range& r : ranges) out.insert(out.end(), base + r.at, base + r.at + r.size);
  return out;
}

void Restore(u8* base, const std::vector<Range>& ranges, const std::vector<uint8_t>& bytes) {
  const uint8_t* from = bytes.data();
  for (const Range& r : ranges) {
    std::memcpy(base + r.at, from, r.size);
    from += r.size;
  }
}

void JournalCall(uint32_t address, GuestFn hook, PPCContext& ctx, u8* base) {
  CallJournal* j = t_journal;
  JournalEntry e{};
  e.target = address;
  e.r1 = ctx.r1.u64;
  for (int i = 0; i < 8; ++i) {
    e.r[i] = *Ints(ctx, i);
    e.f[i] = *Floats(ctx, i);
    e.stack_hash[i] = StackHash(*j, base, ctx.r1.u64, e.r[i]);
  }
  const std::vector<Range> watched = Watched(*j, ctx.r1.u64);
  const std::vector<uint8_t> before = Snapshot(base, watched);
  t_journal = nullptr;
  hook(ctx, base);
  t_journal = j;
  e.r3_out = ctx.r3.u64;
  e.r4_out = ctx.r4.u64;
  e.f1_out = ctx.f1.u64;
  // What it changed in the watch, as runs of changed bytes.
  const uint8_t* old = before.data();
  for (const Range& r : watched) {
    for (uint32_t i = 0; i < r.size;) {
      if (base[r.at + i] == old[i]) {
        ++i;
        continue;
      }
      uint32_t k = i;
      while (k < r.size && base[r.at + k] != old[k]) ++k;
      e.changes.push_back({r.at + i, std::vector<uint8_t>(base + r.at + i, base + r.at + k)});
      i = k;
    }
    old += r.size;
  }
  j->entries.push_back(std::move(e));
}

uint64_t ReplayCall(uint32_t address, PPCContext& ctx, u8* base, uint32_t ints, uint32_t floats, bool pure,
                    GuestFn fn) {
  CallJournal& j = *t_journal;
  const bool have = j.next < j.entries.size() && j.entries[j.next].target == address;
  if (!have && pure) {
    // Runs for real, as it did when the original ran (it has no journal hook).
    CallJournal* saved = t_journal;
    t_journal = nullptr;
    fn(ctx, base);
    t_journal = saved;
    return ctx.r3.u64;
  }
  // The first difference ends the native run: what it would do next with a result it was not
  // given could be anything.
  auto fail = [&](std::string why) -> uint64_t {
    if (j.mismatch.empty()) j.mismatch = std::move(why);
    throw ReplayStopped{};
  };
  if (j.next >= j.entries.size())
    return fail(std::format("native call {} to {:08X}: the original made only {} calls", j.next, address,
                            j.entries.size()));
  const JournalEntry& e = j.entries[j.next];
  if (e.target != address)
    return fail(std::format("call {} is to {:08X}, native {:08X}", j.next, e.target, address));
  if (e.r1 != ctx.r1.u64)
    return fail(std::format("call {} to {:08X}: r1 {:X}, native {:X}", j.next, address, e.r1, ctx.r1.u64));
  for (int i = 0; i < 8; ++i) {
    if (!(ints >> i & 1)) continue;
    const uint64_t v = *Ints(ctx, i);
    if (uint32_t(v) != uint32_t(e.r[i]))
      return fail(std::format("call {} to {:08X}: r{} {:X}, native {:X}", j.next, address, i + 3, e.r[i], v));
    const uint64_t h = StackHash(j, base, ctx.r1.u64, v);
    if (h != e.stack_hash[i])
      return fail(std::format("call {} to {:08X}: the stack bytes r{} points at differ", j.next, address, i + 3));
  }
  for (int i = 0; i < 8; ++i) {
    if (!(floats >> i & 1)) continue;
    const double a = std::bit_cast<double>(e.f[i]), b = std::bit_cast<double>(*Floats(ctx, i));
    if (!(a == b || (std::isnan(a) && std::isnan(b)) || e.f[i] == *Floats(ctx, i)))
      return fail(std::format("call {} to {:08X}: f{} {}, native {}", j.next, address, i + 1, a, b));
  }
  for (const auto& [at, bytes] : e.changes) std::memcpy(base + at, bytes.data(), bytes.size());
  ctx.r3.u64 = e.r3_out;
  ctx.r4.u64 = e.r4_out;
  ctx.f1.u64 = e.f1_out;
  ++j.next;
  return e.r3_out;
}

}  // namespace sf3

#endif  // SF3_RETAIL
