// sf3 - checking a native function against the recompiled original call by call, whatever it calls.
//
// Comparing the two by running both on the same memory works only for functions without effects
// elsewhere: a sound would play twice, a random number would be drawn twice. This runs the original
// once, for real, from a traced copy of its recompiled code (generated/retail/sf3_trace_orig.inc,
// written by tools/tracegen.py): every load, store and call it makes itself is recorded. The native
// version then runs on that record only. Its loads get the values the original saw, its stores stay
// in the record, and its calls are not made: each must be the original's next call with the same
// arguments, and is answered with what that call returned. Between two calls both must have stored
// the same bytes. So the game sees each effect once, and a difference cannot spoil its state.
//
// tools/tracecheck runs the same comparison without the game: memory, arguments and what the calls
// return are made up from a seed, many thousand times per function (NOTES.md, "Battle combat").
//
// Native code for this uses sf3::traced's Load, Store, Call and Frame. Outside a check they cost one
// test of a flag. Its rules:
//   - the same guest calls in the same order; memory that is not on the stack stored between the
//     same calls as in the original, and read again after a call where the original does,
//   - a Frame of the original's size, with the locals whose address goes to a call at their offsets,
//   - every argument the callee reads is passed.
#pragma once

#include <bit>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <type_traits>
#include <vector>

#include <rex/ppc/hook.h>

namespace sf3::trace {

using Fn = void (*)(PPCContext&, u8*);

extern bool g_on;  // a check is possible at all (SF3_NATIVE_...=check, or the offline tool)
class Replay;
extern thread_local Replay* t_replay;  // the native version running on a record

// Bytes by address: an open hash table (a check fills several per call it follows).
class ByteMap {
 public:
  struct Entry {
    uint32_t first;
    uint8_t second;
    bool used;
  };
  template <typename E>
  struct Iterator {
    E *at, *end;
    void Skip() {
      while (at != end && !at->used) ++at;
    }
    E& operator*() const { return *at; }
    E* operator->() const { return at; }
    Iterator& operator++() {
      ++at;
      Skip();
      return *this;
    }
    bool operator==(const Iterator& o) const { return at == o.at; }
  };
  auto begin() const {
    Iterator<const Entry> i{slots_.data(), slots_.data() + slots_.size()};
    i.Skip();
    return i;
  }
  auto end() const { return Iterator<const Entry>{slots_.data() + slots_.size(), slots_.data() + slots_.size()}; }
  Iterator<const Entry> find(uint32_t a) const {
    if (count_ == 0) return end();
    const Entry& e = slots_[Slot(a)];
    return e.used ? Iterator<const Entry>{&e, slots_.data() + slots_.size()} : end();
  }
  bool contains(uint32_t a) const { return count_ != 0 && slots_[Slot(a)].used; }
  bool empty() const { return count_ == 0; }
  void try_emplace(uint32_t a, uint8_t v) {
    Entry& e = Room(a);
    if (!e.used) Take(e, a, v);
  }
  uint8_t& operator[](uint32_t a) {
    Entry& e = Room(a);
    if (!e.used) Take(e, a, 0);
    return e.second;
  }
  void clear() {
    if (count_ != 0) slots_.clear();
    count_ = 0;
  }

 private:
  size_t Slot(uint32_t a) const {
    size_t i = (a * 0x9E3779B1u >> 7) & (slots_.size() - 1);
    while (slots_[i].used && slots_[i].first != a) i = (i + 1) & (slots_.size() - 1);
    return i;
  }
  Entry& Room(uint32_t a) {
    if ((count_ + 1) * 2 > slots_.size()) {
      std::vector<Entry> old(slots_.empty() ? 64 : slots_.size() * 2);
      old.swap(slots_);
      for (const Entry& e : old)
        if (e.used) slots_[Slot(e.first)] = e;
    }
    return slots_[Slot(a)];
  }
  void Take(Entry& e, uint32_t a, uint8_t v) {
    e = {a, v, true};
    ++count_;
  }
  std::vector<Entry> slots_;
  size_t count_ = 0;
};

uint64_t ReplayLoad(uint32_t a, uint32_t size);
void ReplayStore(uint32_t a, uint32_t size, uint64_t v);
// ints, floats: which of r3-r10 (bits 0-7) and f1-f8 the native code set.
void ReplayCall(PPCContext& ctx, Fn fn, uint32_t target, uint32_t ints, uint32_t floats);

inline bool Replaying() { return g_on && t_replay != nullptr; }

// An argument register the original leaves alone since the callee does not read it.
struct Unused {};

// How many bytes from a frame offset on belong to one local whose address goes to calls. The check
// compares exactly those (without this: 16, since a callee may read a whole vector). For functions
// with small locals side by side that have nothing to do with each other.
struct Local {
  uint32_t offset, size;
};
class Locals {
 public:
  template <size_t N>
  explicit Locals(const Local (&locals)[N]) : Locals(locals, N) {}
  ~Locals();
  Locals(const Locals&) = delete;
  Locals& operator=(const Locals&) = delete;

 private:
  Locals(const Local* locals, size_t count);
};

enum class Result { Void, Int, Float };
struct Function {
  const char* name;
  uint32_t address;
  Fn original;  // the recompiled one, __imp__sub_X (null in the offline tool)
  Fn native;
  Result result;
};

// Whether the traced copies were built in (tools/tracegen.py ran before the build).
bool Available(uint32_t address);
// Runs the original for real and the native version on its record; returns "" or the difference.
// On return ctx is as the original left it.
const char* Check(const Function& f, PPCContext& ctx, u8* base);

}  // namespace sf3::trace

namespace sf3::traced {

inline uint8_t Load8(const u8* base, uint32_t a) {
  if (trace::Replaying()) [[unlikely]] return uint8_t(trace::ReplayLoad(a, 1));
  return base[a];
}
inline uint16_t Load16(const u8* base, uint32_t a) {
  if (trace::Replaying()) [[unlikely]] return uint16_t(trace::ReplayLoad(a, 2));
  uint16_t v;
  std::memcpy(&v, base + a, 2);
  return __builtin_bswap16(v);
}
inline uint32_t Load32(const u8* base, uint32_t a) {
  if (trace::Replaying()) [[unlikely]] return uint32_t(trace::ReplayLoad(a, 4));
  uint32_t v;
  std::memcpy(&v, base + a, 4);
  return __builtin_bswap32(v);
}
inline uint64_t Load64(const u8* base, uint32_t a) {
  if (trace::Replaying()) [[unlikely]] return trace::ReplayLoad(a, 8);
  uint64_t v;
  std::memcpy(&v, base + a, 8);
  return __builtin_bswap64(v);
}
inline int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
inline int32_t LoadS16(const u8* base, uint32_t a) { return int16_t(Load16(base, a)); }
inline int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
inline float LoadF32(const u8* base, uint32_t a) { return std::bit_cast<float>(Load32(base, a)); }

inline void Store8(u8* base, uint32_t a, uint8_t v) {
  if (trace::Replaying()) [[unlikely]] return trace::ReplayStore(a, 1, v);
  base[a] = v;
}
inline void Store16(u8* base, uint32_t a, uint16_t v) {
  if (trace::Replaying()) [[unlikely]] return trace::ReplayStore(a, 2, v);
  v = __builtin_bswap16(v);
  std::memcpy(base + a, &v, 2);
}
inline void Store32(u8* base, uint32_t a, uint32_t v) {
  if (trace::Replaying()) [[unlikely]] return trace::ReplayStore(a, 4, v);
  v = __builtin_bswap32(v);
  std::memcpy(base + a, &v, 4);
}
inline void Store64(u8* base, uint32_t a, uint64_t v) {
  if (trace::Replaying()) [[unlikely]] return trace::ReplayStore(a, 8, v);
  v = __builtin_bswap64(v);
  std::memcpy(base + a, &v, 8);
}
inline void StoreF32(u8* base, uint32_t a, float v) { Store32(base, a, std::bit_cast<uint32_t>(v)); }
// 16 bytes, as the original copies a vector (one or two loads and stores, never overlapping).
inline void Copy16(u8* base, uint32_t to, uint32_t from) {
  const uint64_t a = Load64(base, from), b = Load64(base, from + 8);
  Store64(base, to, a);
  Store64(base, to + 8, b);
}

// The vector unit's loads and stores ignore the last four bits of an address.
inline uint32_t Aligned(uint32_t a) { return a & ~15u; }
inline void CopyVector(u8* base, uint32_t to, uint32_t from) { Copy16(base, Aligned(to), Aligned(from)); }

// A stack frame, like the original's stwu; popped when it goes out of scope (see sf3_guest.h).
class Frame {
 public:
  Frame(PPCContext& ctx, u8* base, uint32_t size)
      : ctx_(ctx), saved_(ctx.r1.u64), sp_(ctx.r1.u32 - size) {
    Store32(base, sp_, ctx.r1.u32);  // back chain
    ctx.r1.u64 = sp_;
  }
  ~Frame() { ctx_.r1.u64 = saved_; }
  Frame(const Frame&) = delete;
  Frame& operator=(const Frame&) = delete;
  uint32_t At(uint32_t offset) const { return sp_ + offset; }

 private:
  PPCContext& ctx_;
  uint64_t saved_;
  uint32_t sp_;
};

namespace detail {
struct ArgMask {
  uint32_t ints = 0, floats = 0;
};
// The Xbox 360 calling convention: integers in r3-r10, floats in f1 on; a float also uses up the
// integer register of its place.
template <typename... A>
inline ArgMask SetArgs(PPCContext& ctx, A... args) {
  static_assert(sizeof...(A) <= 8, "a ninth argument goes on the stack: store it at the frame's +0x54");
  PPCRegister* const r[8] = {&ctx.r3, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7, &ctx.r8, &ctx.r9, &ctx.r10};
  PPCRegister* const f[8] = {&ctx.f1, &ctx.f2, &ctx.f3, &ctx.f4, &ctx.f5, &ctx.f6, &ctx.f7, &ctx.f8};
  ArgMask m;
  int at = 0, real = 0;
  (
      [&] {
        if constexpr (std::is_same_v<A, trace::Unused>) {
        } else if constexpr (std::is_floating_point_v<A>) {
          m.floats |= 1u << real;
          f[real++]->f64 = double(args);
        } else {
          m.ints |= 1u << at;
          if constexpr (std::is_signed_v<A>) {
            r[at]->s64 = int64_t(args);
          } else {
            r[at]->u64 = uint64_t(args);
          }
        }
        ++at;
      }(),
      ...);
  return m;
}
}  // namespace detail

// Calls a guest function; Call returns r3, CallF returns f1.
template <typename... A>
inline uint32_t Call(trace::Fn fn, PPCContext& ctx, u8* base, A... args) {
  const detail::ArgMask m = detail::SetArgs(ctx, args...);
  if (trace::Replaying()) [[unlikely]] {
    trace::ReplayCall(ctx, fn, 0, m.ints, m.floats);
  } else {
    fn(ctx, base);
  }
  return ctx.r3.u32;
}
template <typename... A>
inline float CallF(trace::Fn fn, PPCContext& ctx, u8* base, A... args) {
  Call(fn, ctx, base, args...);
  return float(ctx.f1.f64);
}
// Calls through a guest function pointer (a virtual function).
void CallAddress(PPCContext& ctx, u8* base, uint32_t target);
template <typename... A>
inline uint32_t CallPtr(uint32_t target, PPCContext& ctx, u8* base, A... args) {
  const detail::ArgMask m = detail::SetArgs(ctx, args...);
  if (trace::Replaying()) [[unlikely]] {
    trace::ReplayCall(ctx, nullptr, target, m.ints, m.floats);
  } else {
    CallAddress(ctx, base, target);
  }
  return ctx.r3.u32;
}
// Calls a virtual function: slot n of the table the object starts with.
template <typename... A>
inline uint32_t CallVirtual(uint32_t object, uint32_t slot, PPCContext& ctx, u8* base, A... args) {
  return CallPtr(Load32(base, Load32(base, object) + slot * 4), ctx, base, object, args...);
}

// The processor's conversions: fctiwz (float to integer, toward zero, clamped; NaN gives INT_MIN)
// and fmadds (one rounding).
inline int32_t ToInt(double v) {
  if (std::isnan(v)) return INT32_MIN;
  if (v >= double(INT32_MAX)) return INT32_MAX;
  if (v <= double(INT32_MIN)) return INT32_MIN;
  return int32_t(v);
}
inline float MulAdd(float a, float b, float c) { return float(std::fma(double(a), double(b), double(c))); }

inline void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
inline void RetS(PPCContext& ctx, int32_t v) { ctx.r3.s64 = v; }
inline void RetF(PPCContext& ctx, float v) { ctx.f1.f64 = double(v); }

}  // namespace sf3::traced
