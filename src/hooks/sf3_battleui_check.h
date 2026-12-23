// sf3 - native rewrites of functions that call other game functions: what the native code uses to
// reach guest memory and other functions (Env), and the check against a traced copy of the original
// (tools/refgen.py). Used by src/hooks/sf3_battleui*.cpp; any hook source can use it the same way.
//
// How a check runs, for one call the game makes:
//   1. The native version runs for real. Its calls, loads and stores go through Env, which
//      records them.
//   2. The traced copy of the original runs from the same registers. Its stores go to a private
//      overlay, not to memory; each call it makes is answered from the record of the native run,
//      after checking that it calls the same function with the same arguments and stack pointer.
//      Its loads see the memory the native version saw at the same point (between the same calls).
//   3. Compared: every call in order, the bytes stored between each two calls (outside the stack
//      frame), the stack buffers the native version filled, and the result.
// The native version's effects are the ones that stay, so the callees run once.
//
// An argument the native version leaves out shows only as a note (the original set an argument
// register native did not pass; it may have been a scratch value). What the check cannot see: a
// stack buffer the native version leaves out altogether, and memory a callee changed that only the original looks at (that shows as a difference to look
// into, not as a silent pass).
#pragma once

#include <bit>
#include <cstddef>
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <type_traits>
#include <unordered_map>
#include <vector>

#include <rex/ppc/hook.h>

#include "sf3_guest.h"

namespace sf3::check {

// A game function to call: its address (for the record) and its symbol.
struct Guest {
  uint32_t address;
  GuestFn fn;
};

// Sixteen bytes as they lie in guest memory (a vector register's load or store).
struct Vec {
  uint8_t b[16];
  float F(int i) const {
    uint32_t v;
    std::memcpy(&v, b + i * 4, 4);
    return std::bit_cast<float>(__builtin_bswap32(v));
  }
  void SetF(int i, float f) {
    const uint32_t v = __builtin_bswap32(std::bit_cast<uint32_t>(f));
    std::memcpy(b + i * 4, &v, 4);
  }
};

using Bytes = std::unordered_map<uint32_t, uint8_t>;

struct CallRecord {
  uint32_t target, sp;
  uint8_t gprs, fprs;  // masks of the registers the native version passed: bit i is r(3+i), f(1+i)
  uint32_t r[8];
  uint64_t f[13];
  // The registers the call left: r0, r3..r12, f0..f13, v0, v1, ctr. The original's compiler knew
  // which ones each callee keeps, so the callers may count on more than the usual set.
  uint64_t out_r[11], out_f[14], out_ctr;
  PPCVRegister out_v[2];
};

// The memory of one stretch between two calls: what the native version found (the first load or
// the byte its first store replaced) and what it stored last.
struct Epoch {
  Bytes found, stored;
};

// One function being checked (they nest when a checked function calls another).
struct Recording {
  uint32_t entry_sp = 0;
  uint64_t entry_r[8], entry_f[8];  // r3..r10 and f1..f8 on entry
  std::vector<CallRecord> calls;
  std::vector<Epoch> epochs{1};  // epochs[i] is before calls[i]
  // The traced original's side.
  size_t next = 0;
  struct Own {
    uint8_t value;
    uint32_t epoch;
  };
  std::unordered_map<uint32_t, Own> overlay;
  Bytes stored;         // its stores since the last call
  std::string failure;  // the first difference
  struct Note {
    uint32_t target;
    uint8_t reg;  // 3..10 for r3..r10, 101..108 for f1..f8
  };
  std::vector<Note> notes;

  bool Dead(uint32_t a) const { return a < entry_sp && a >= entry_sp - 0x10000; }
};

inline thread_local Recording* g_rec = nullptr;

inline uint32_t Host(uint32_t a) {
#if REX_PHYSICAL_OFFSET_IN_CODE
  return a + (a >= 0xE0000000u ? 0x1000u : 0u);
#else
  return a;
#endif
}
// r3 to r12 by number: the context keeps r3 apart, before r0.
inline PPCRegister& Gpr(PPCContext& ctx, int i) { return i == 3 ? ctx.r3 : (&ctx.r4)[i - 4]; }
inline PPCRegister& Fpr(PPCContext& ctx, int i) { return (&ctx.f0)[i]; }

static_assert(offsetof(PPCContext, r12) - offsetof(PPCContext, r4) == 8 * sizeof(PPCRegister));
static_assert(offsetof(PPCContext, f13) - offsetof(PPCContext, f0) == 13 * sizeof(PPCRegister));

// --- The native side ------------------------------------------------------------------------

struct Env {
  PPCContext& ctx;
  u8* base;

  // Loads: L is zero-extended, LS sign-extended, LF a float.
  uint8_t L8(uint32_t a) const { return uint8_t(Load(a, 1)); }
  uint16_t L16(uint32_t a) const { return uint16_t(Load(a, 2)); }
  uint32_t L32(uint32_t a) const { return uint32_t(Load(a, 4)); }
  uint64_t L64(uint32_t a) const { return Load(a, 8); }
  int32_t LS8(uint32_t a) const { return int8_t(L8(a)); }
  int32_t LS16(uint32_t a) const { return int16_t(L16(a)); }
  int32_t LS32(uint32_t a) const { return int32_t(L32(a)); }
  float LF(uint32_t a) const { return std::bit_cast<float>(L32(a)); }
  Vec LV(uint32_t a) const {  // lvx: the address is rounded down to 16 bytes
    a &= ~15u;
    NoteLoad(a, 16);
    Vec v;
    std::memcpy(v.b, base + Host(a), 16);
    return v;
  }

  void S8(uint32_t a, uint32_t v) const { Store(a, v, 1); }
  void S16(uint32_t a, uint32_t v) const { Store(a, v, 2); }
  void S32(uint32_t a, uint32_t v) const { Store(a, v, 4); }
  void S64(uint32_t a, uint64_t v) const { Store(a, v, 8); }
  void SF(uint32_t a, float v) const { Store(a, std::bit_cast<uint32_t>(v), 4); }
  void SV(uint32_t a, const Vec& v) const {  // stvx, rounded down too
    a &= ~15u;
    NoteStore(a, v.b, 16);
    std::memcpy(base + Host(a), v.b, 16);
  }

  // Calls a function. Arguments take their places as in the original's C++: each one takes the
  // next register from r3, and a float takes the next one from f1 and leaves its place among the
  // r registers unused. Returns r3 (Call) or f1 (CallF).
  template <typename... T>
  uint32_t Call(const Guest& g, T... args) const {
    Invoke(g.address, g.fn, args...);
    return ctx.r3.u32;
  }
  template <typename... T>
  double CallF(const Guest& g, T... args) const {
    Invoke(g.address, g.fn, args...);
    return ctx.f1.f64;
  }
  // A virtual call: the function at [[object] + slot], the object as the first argument.
  template <typename... T>
  uint32_t Virtual(uint32_t object, uint32_t slot, T... args) const {
    return Pointer(L32(L32(object) + slot), object, args...);
  }
  // A call through a function pointer.
  template <typename... T>
  uint32_t Pointer(uint32_t target, T... args) const {
    Invoke(target, rex::ppc::ResolveFunction(target), args...);
    return ctx.r3.u32;
  }

  void Ret(uint32_t v) const { ctx.r3.u64 = v; }
  void Ret(int32_t v) const { ctx.r3.s64 = v; }
  void Ret(bool v) const { ctx.r3.u64 = v; }
  void RetF(double v) const { ctx.f1.f64 = v; }

 private:
  uint64_t Load(uint32_t a, uint32_t n) const {
    NoteLoad(a, n);
    uint64_t v = 0;
    for (uint32_t i = 0; i < n; ++i) v = (v << 8) | base[Host(a) + i];
    return v;
  }
  void Store(uint32_t a, uint64_t v, uint32_t n) const {
    uint8_t b[8];
    for (uint32_t i = n; i-- > 0; v >>= 8) b[i] = uint8_t(v);
    NoteStore(a, b, n);
    std::memcpy(base + Host(a), b, n);
  }
  void NoteLoad(uint32_t a, uint32_t n) const {
    Recording* rec = g_rec;
    if (!rec) [[likely]]
      return;
    Epoch& e = rec->epochs.back();
    for (uint32_t i = 0; i < n; ++i)
      if (!e.stored.contains(a + i)) e.found.try_emplace(a + i, base[Host(a) + i]);
  }
  void NoteStore(uint32_t a, const uint8_t* b, uint32_t n) const {
    Recording* rec = g_rec;
    if (!rec) [[likely]]
      return;
    NoteLoad(a, n);
    for (uint32_t i = 0; i < n; ++i) rec->epochs.back().stored[a + i] = b[i];
  }

  template <typename T>
  static void Pass(PPCContext& ctx, CallRecord& c, int& slot, int& fslot, T v) {
    if constexpr (std::is_floating_point_v<T>) {
      Fpr(ctx, 1 + fslot).f64 = double(v);
      c.f[fslot] = std::bit_cast<uint64_t>(double(v));
      ++fslot;
    } else {
      if constexpr (std::is_signed_v<T>)
        Gpr(ctx, 3 + slot).s64 = int64_t(v);
      else
        Gpr(ctx, 3 + slot).u64 = uint64_t(v);
      c.r[slot] = Gpr(ctx, 3 + slot).u32;
      c.gprs |= uint8_t(1u << slot);
    }
    ++slot;
  }
  template <typename... T>
  void Invoke(uint32_t target, GuestFn fn, T... args) const {
    CallRecord c;
    c.gprs = 0;
    int slot = 0, fslot = 0;
    (Pass(ctx, c, slot, fslot, args), ...);
    c.fprs = uint8_t(fslot);
    Recording* rec = g_rec;
    if (!rec) [[likely]]
      return fn(ctx, base);
    c.target = target;
    c.sp = ctx.r1.u32;
    g_rec = nullptr;  // the callee is not part of this recording
    fn(ctx, base);
    g_rec = rec;
    c.out_r[0] = ctx.r0.u64;
    for (int i = 3; i <= 12; ++i) c.out_r[i - 2] = Gpr(ctx, i).u64;
    for (int i = 0; i <= 13; ++i) c.out_f[i] = Fpr(ctx, i).u64;
    c.out_v[0] = ctx.v0;
    c.out_v[1] = ctx.v1;
    c.out_ctr = ctx.ctr.u64;
    rec->calls.push_back(c);
    rec->epochs.emplace_back();
  }
};

// --- The traced original's side -------------------------------------------------------------

template <typename... T>
void RefFail(const char* format, T... args) {
  if (!g_rec->failure.empty()) return;
  char m[192];
  std::snprintf(m, sizeof m, format, args...);
  g_rec->failure = m;
}

inline uint8_t RefByte(const u8* base, uint32_t a) {
  const Recording& rec = *g_rec;
  const auto own = rec.overlay.find(a);
  if (own != rec.overlay.end() && own->second.epoch == rec.next) return own->second.value;
  if (rec.next < rec.epochs.size()) {
    const Bytes& found = rec.epochs[rec.next].found;
    if (const auto it = found.find(a); it != found.end()) return it->second;
  }
  if (own != rec.overlay.end()) return own->second.value;
  for (size_t e = rec.next + 1; e < rec.epochs.size(); ++e)
    if (const auto it = rec.epochs[e].found.find(a); it != rec.epochs[e].found.end()) return it->second;
  return base[Host(a)];
}
inline uint64_t RefLoad(const u8* base, uint32_t a, uint32_t n) {
  uint64_t v = 0;
  for (uint32_t i = 0; i < n; ++i) v = (v << 8) | RefByte(base, a + i);
  return v;
}
inline void RefStoreByte(uint32_t a, uint8_t v) {
  Recording& rec = *g_rec;
  rec.overlay[a] = {v, uint32_t(rec.next)};
  if (!rec.Dead(a)) rec.stored[a] = v;
}
inline void RefStore(uint32_t a, uint64_t v, uint32_t n) {
  for (uint32_t i = n; i-- > 0; v >>= 8) RefStoreByte(a + i, uint8_t(v));
}
// A vector load's source: a copy of the sixteen bytes, good until eight more are asked for.
inline uint8_t* RefVector(const u8* base, uint32_t a) {
  alignas(16) thread_local uint8_t slots[8][16];
  thread_local unsigned at = 0;
  uint8_t* p = slots[at++ % 8];
  for (uint32_t i = 0; i < 16; ++i) p[i] = RefByte(base, a + i);
  return p;
}
template <typename V>
void RefStoreVector(uint32_t a, const V& v) {
  uint8_t b[16];
  std::memcpy(b, &v, 16);
  for (uint32_t i = 0; i < 16; ++i) RefStoreByte(a + i, b[i]);
}

// The end of a stretch (at a call, or at the return): its stores against the native version's.
inline void RefCompareStores(const char* where) {
  Recording& rec = *g_rec;
  static const Epoch kNone;
  const Epoch& native = rec.next < rec.epochs.size() ? rec.epochs[rec.next] : kNone;
  const unsigned at = unsigned(rec.next);
  for (const auto& [a, v] : rec.stored) {
    const auto it = native.stored.find(a);
    if (it == native.stored.end())
      RefFail("before %s %u: the original stores %02X at %08X, native does not", where, at, v, a);
    else if (it->second != v)
      RefFail("before %s %u: %08X gets %02X, native %02X", where, at, a, v, it->second);
  }
  for (const auto& [a, v] : native.stored) {
    if (rec.Dead(a)) {
      const auto it = rec.overlay.find(a);
      if (it == rec.overlay.end() || it->second.value != v)
        RefFail("before %s %u: native stores %02X in its frame at entry r1 - %X, the original does not", where,
                at, v, rec.entry_sp - a);
    } else if (!rec.stored.contains(a)) {
      RefFail("before %s %u: native stores %02X at %08X, the original does not", where, at, v, a);
    }
  }
  rec.stored.clear();
}

// Thrown out of the traced copy once its calls no longer line up with the record.
struct RefStop {};

inline void RefCall(uint32_t target, PPCContext& ctx) {
  Recording& rec = *g_rec;
  const unsigned n = unsigned(rec.next);
  RefCompareStores("call");
  if (n >= rec.calls.size()) {
    RefFail("the original goes on to call %08X, native stops after %u calls", target, n);
    throw RefStop{};
  }
  const CallRecord& c = rec.calls[rec.next++];
  if (c.target != target) {
    RefFail("call %u goes to %08X, native %08X", n, target, c.target);
    throw RefStop{};
  }
  if (c.sp != ctx.r1.u32) RefFail("call %u to %08X: r1 is %08X, native %08X", n, target, ctx.r1.u32, c.sp);
  for (int i = 0; i < 8; ++i)
    if ((c.gprs >> i & 1) && Gpr(ctx, 3 + i).u32 != c.r[i])
      RefFail("call %u to %08X: r%d is %08X, native %08X", n, target, 3 + i, Gpr(ctx, 3 + i).u32, c.r[i]);
  for (int i = 0; i < c.fprs; ++i) {
    const double a = Fpr(ctx, 1 + i).f64, b = std::bit_cast<double>(c.f[i]);
    if (std::bit_cast<uint64_t>(a) != c.f[i] && !(a != a && b != b))
      RefFail("call %u to %08X: f%d is %.9g, native %.9g", n, target, 1 + i, a, b);
  }
  // Argument registers the original has set since the last call and the native version did not
  // pass: scratch values, or a missing argument (a note, not a difference).
  const CallRecord* before = n ? &rec.calls[n - 1] : nullptr;
  for (int i = 0; i < 8; ++i)
    if (!(c.gprs >> i & 1) && Gpr(ctx, 3 + i).u64 != (before ? before->out_r[1 + i] : rec.entry_r[i]))
      rec.notes.push_back({target, uint8_t(3 + i)});
  for (int i = c.fprs; i < 8; ++i)
    if (Fpr(ctx, 1 + i).u64 != (before ? before->out_f[1 + i] : rec.entry_f[i]))
      rec.notes.push_back({target, uint8_t(101 + i)});
  ctx.r0.u64 = c.out_r[0];
  for (int i = 3; i <= 12; ++i) Gpr(ctx, i).u64 = c.out_r[i - 2];
  for (int i = 0; i <= 13; ++i) Fpr(ctx, i).u64 = c.out_f[i];
  ctx.v0 = c.out_v[0];
  ctx.v1 = c.out_v[1];
  ctx.ctr.u64 = c.out_ctr;
}

enum class Result { None, R3, R3Byte, F1 };

// Runs one checked call (see the top of this file); returns the first difference, or "".
inline std::string Run(void (*native)(Env), GuestFn ref, Result result, PPCContext& ctx, u8* base,
                       std::vector<Recording::Note>& notes) {
  Recording rec;
  rec.entry_sp = ctx.r1.u32;
  for (int i = 0; i < 8; ++i) {
    rec.entry_r[i] = Gpr(ctx, 3 + i).u64;
    rec.entry_f[i] = Fpr(ctx, 1 + i).u64;
  }
  Recording* const outer = g_rec;
  PPCContext copy = ctx;
  g_rec = &rec;
  native(Env{ctx, base});
  try {
    ref(copy, base);
    RefCompareStores("the return, after call");
  } catch (const RefStop&) {
  }
  if (rec.next != rec.calls.size())
    RefFail("the original makes %u calls, native %u", unsigned(rec.next), unsigned(rec.calls.size()));
  if (ctx.r1.u32 != rec.entry_sp) RefFail("native leaves r1 at %08X, not %08X", ctx.r1.u32, rec.entry_sp);
  if (result == Result::R3 && copy.r3.u32 != ctx.r3.u32)
    RefFail("the result is %08X, native %08X", copy.r3.u32, ctx.r3.u32);
  if (result == Result::R3Byte && copy.r3.u8 != ctx.r3.u8)
    RefFail("the result is %02X, native %02X", copy.r3.u8, ctx.r3.u8);
  if (result == Result::F1 && copy.f1.u64 != ctx.f1.u64 &&
      !(copy.f1.f64 != copy.f1.f64 && ctx.f1.f64 != ctx.f1.f64))
    RefFail("the result is %.9g, native %.9g", copy.f1.f64, ctx.f1.f64);
  g_rec = outer;
  notes = std::move(rec.notes);
  return rec.failure;
}

}  // namespace sf3::check
