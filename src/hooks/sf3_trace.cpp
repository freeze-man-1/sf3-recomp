// sf3 - the record of a traced original and the native version's run on it (see sf3_trace.h).
//
// leafgen: calls only.
//
// The record is a list of segments, one between each two calls the function makes. A segment holds,
// per byte, the value memory had when the original first touched it there, and the last value the
// original stored. Built with SF3_TRACE_OFFLINE this is part of tools/tracecheck: memory is then a
// map filled with made-up values, and calls only make up a result.

#ifdef SF3_RETAIL

#include "sf3_trace.h"

#include <algorithm>
#include <bit>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <deque>
#include <format>
#include <iterator>
#include <string>
#include <unordered_map>
#include <vector>

#include <rex/ppc/hook.h>

#if __has_include("sf3_trace_orig.inc") && __has_include("sf3_retail_pch.h")
#include "sf3_retail_pch.h"
#define SF3_TRACED_ORIGINALS 1
#endif

#ifdef SF3_TRACE_OFFLINE
#include "../../tools/tracecheck/tracecheck.h"
#endif

extern "C" void sub_82209D60(PPCContext& __restrict, u8*);  // memset
extern "C" void sub_8220A910(PPCContext& __restrict, u8*);  // memcpy

namespace sf3::trace {

bool g_on = false;
thread_local Replay* t_replay = nullptr;

namespace {

struct Stop {  // the comparison ends here
  std::string why;
};

struct Regs {
  uint64_t r1 = 0, r[8] = {}, f[8] = {};
};
Regs Read(const PPCContext& ctx) {
  return {ctx.r1.u64,
          {ctx.r3.u64, ctx.r4.u64, ctx.r5.u64, ctx.r6.u64, ctx.r7.u64, ctx.r8.u64, ctx.r9.u64, ctx.r10.u64},
          {ctx.f1.u64, ctx.f2.u64, ctx.f3.u64, ctx.f4.u64, ctx.f5.u64, ctx.f6.u64, ctx.f7.u64, ctx.f8.u64}};
}

struct Segment {
  ByteMap first, stored;
};
struct CallRecord {
  Fn fn = nullptr;
  uint32_t target = 0;  // of a call through a pointer
  uint32_t lr = 0;
  Regs args;
  Regs left;  // what the call left in the argument registers
};

}  // namespace

// What the original did.
class Record {
 public:
  explicit Record(u8* base, uint32_t sp) : base_(base), sp_(sp) { segments_.emplace_back(); }

  uint8_t Real(uint32_t a) const {
#ifdef SF3_TRACE_OFFLINE
    return offline::Memory(a);
#else
    return base_[a];
#endif
  }
  uint64_t Load(uint32_t a, uint32_t size) {
    Count();
    uint64_t v = 0;
    Segment& s = segments_.back();
    for (uint32_t i = 0; i < size; ++i) {
      const uint8_t b = Real(a + i);
      s.first.try_emplace(a + i, b);
      v = v << 8 | b;
    }
    return v;
  }
  void Store(uint32_t a, uint32_t size, uint64_t v) {
    Count();
    Segment& s = segments_.back();
    for (uint32_t i = 0; i < size; ++i) {
      const uint8_t b = uint8_t(v >> (8 * (size - 1 - i)));
      s.first.try_emplace(a + i, Real(a + i));
      s.stored[a + i] = b;
#ifdef SF3_TRACE_OFFLINE
      offline::SetMemory(a + i, b);
#else
      base_[a + i] = b;
#endif
    }
  }
  void Before(PPCContext& ctx, Fn fn, uint32_t target) {
    Count();  // a loop of calls that never loads or stores would fill memory with records
    calls_.push_back({fn, target, uint32_t(ctx.lr), Read(ctx)});
  }
  void After(const PPCContext& ctx) {
    calls_.back().left = Read(ctx);
    segments_.emplace_back();
  }
  bool InFrame(uint32_t a) const { return a < sp_ && a >= sp_ - 0x10000; }

  u8* base_;
  uint32_t sp_;
  std::deque<Segment> segments_;
  std::deque<CallRecord> calls_;

 private:
  void Count() {
#ifdef SF3_TRACE_OFFLINE
    if (++steps_ > offline::g_step_limit) throw offline::Discard{};
#endif
  }
  uint32_t steps_ = 0;
};

namespace {
thread_local Record* t_record = nullptr;

struct Callee {
  const char* name;
  Fn fn;
  uint32_t ints, floats;  // the argument registers it reads
  bool stack;             // and whether it reads arguments from the stack
  uint32_t changes;       // the scratch registers it may change: r0-r12 in bits 0-12, f0-f13 from bit 16
};
struct Original {
  uint32_t address;
  Fn fn;
  const uint32_t* constants;
  int constant_count;
  const uint32_t* points;
  int point_count;
};
}  // namespace

namespace {
const Callee* FindCallee(Fn fn);
}  // namespace

#ifdef SF3_TRACED_ORIGINALS

// The traced copies' loads, stores and calls.
#undef REX_LOAD_U8
#undef REX_LOAD_U16
#undef REX_LOAD_U32
#undef REX_LOAD_U64
#undef REX_STORE_U8
#undef REX_STORE_U16
#undef REX_STORE_U32
#undef REX_STORE_U64
#undef REX_STACK_LOAD_U8
#undef REX_STACK_LOAD_U16
#undef REX_STACK_LOAD_U32
#undef REX_STACK_LOAD_U64
#undef REX_STACK_STORE_U8
#undef REX_STACK_STORE_U16
#undef REX_STACK_STORE_U32
#undef REX_STACK_STORE_U64
#undef REX_RAW_ADDR
#undef ppc_trap
#define REX_LOAD_U8(x) u8(t_record->Load(static_cast<u32>(x), 1))
#define REX_LOAD_U16(x) u16(t_record->Load(static_cast<u32>(x), 2))
#define REX_LOAD_U32(x) u32(t_record->Load(static_cast<u32>(x), 4))
#define REX_LOAD_U64(x) u64(t_record->Load(static_cast<u32>(x), 8))
#define REX_STORE_U8(x, y) t_record->Store(static_cast<u32>(x), 1, static_cast<u8>(y))
#define REX_STORE_U16(x, y) t_record->Store(static_cast<u32>(x), 2, static_cast<u16>(y))
#define REX_STORE_U32(x, y) t_record->Store(static_cast<u32>(x), 4, static_cast<u32>(y))
#define REX_STORE_U64(x, y) t_record->Store(static_cast<u32>(x), 8, static_cast<u64>(y))
#define REX_STACK_LOAD_U8 REX_LOAD_U8
#define REX_STACK_LOAD_U16 REX_LOAD_U16
#define REX_STACK_LOAD_U32 REX_LOAD_U32
#define REX_STACK_LOAD_U64 REX_LOAD_U64
#define REX_STACK_STORE_U8 REX_STORE_U8
#define REX_STACK_STORE_U16 REX_STORE_U16
#define REX_STACK_STORE_U32 REX_STORE_U32
#define REX_STACK_STORE_U64 REX_STORE_U64
#define REX_RAW_ADDR(x) VectorLoad(static_cast<u32>(x)).b
#define TRACE_VSTORE(a, v) VectorStore(static_cast<u32>(a), v)
#define TRACE_CALL(f) TraceCall(ctx, base, f, 0)
#define TRACE_CALL_INDIRECT(x) TraceCall(ctx, base, nullptr, static_cast<u32>(x))

namespace {

struct alignas(16) Bytes16 {
  u8 b[16];
};
Bytes16& VectorLoad(uint32_t a) {
#ifdef SF3_TRACE_OFFLINE
  offline::g_vectors = true;
#endif
  thread_local Bytes16 buffers[4];
  thread_local uint32_t next = 0;
  Bytes16& v = buffers[next++ & 3];
  for (uint32_t i = 0; i < 16; ++i) v.b[i] = u8(t_record->Load(a + i, 1));
  return v;
}
void VectorStore(uint32_t a, simde__m128i value) {
#ifdef SF3_TRACE_OFFLINE
  offline::g_vectors = true;
#endif
  Bytes16 v;
  simde_mm_store_si128(reinterpret_cast<simde__m128i*>(v.b), value);
  for (uint32_t i = 0; i < 16; ++i) t_record->Store(a + i, 1, v.b[i]);
}
void TraceCall(PPCContext& ctx, u8* base, Fn fn, uint32_t target) {
  Record* const record = t_record;
  record->Before(ctx, fn, target);
#ifdef SF3_TRACE_OFFLINE
  offline::Answer(ctx, fn, fn ? FindCallee(fn)->ints : 0xFF, fn ? FindCallee(fn)->changes : ~0u, record->sp_, record->segments_.back().first);
#else
  t_record = nullptr;
  if (fn != nullptr) {
    fn(ctx, base);
  } else {
    traced::CallAddress(ctx, base, target);
  }
  t_record = record;
#endif
  record->After(ctx);
}
#ifdef SF3_TRACE_OFFLINE
#define TRACE_POINT(a) offline::Point(a)
#define ppc_trap(ctx, base, type) throw offline::Discard{}
#else
#define TRACE_POINT(a) ((void)0)
#define ppc_trap(ctx, base, type) ::rex::ppc::Trap((ctx), (base), (type))
#endif

}  // namespace
#include "sf3_trace_orig.inc"

#else   // not SF3_TRACED_ORIGINALS
namespace {
const Original kOriginals[] = {{}};
const Callee kCallees[] = {{}};
}  // namespace
#endif  // SF3_TRACED_ORIGINALS

namespace {
const Callee* FindCallee(Fn fn) {
  static const auto map = [] {
    std::unordered_map<Fn, const Callee*> m;
    for (const Callee& c : kCallees) m[c.fn] = &c;
    return m;
  }();
  const auto it = map.find(fn);
  return it == map.end() ? nullptr : it->second;
}
const Original* FindOriginal(uint32_t address) {
  for (const Original& o : kOriginals)
    if (o.address == address && address != 0) return &o;
  return nullptr;
}
std::string CallName(Fn fn, uint32_t target) {
  if (fn == nullptr) return std::format("pointer {:08X}", target);
  const Callee* c = FindCallee(fn);
  return c ? c->name : "a function the original never calls";
}
bool IsNan(uint32_t bits) { return (bits & 0x7F800000) == 0x7F800000 && (bits & 0x007FFFFF) != 0; }
}  // namespace

// The native version's run.
class Replay {
 public:
  explicit Replay(const Record& r) : r_(r) {}

  uint64_t Load(uint32_t a, uint32_t size) {
    Count();
    uint64_t v = 0;
    for (uint32_t i = 0; i < size; ++i) v = v << 8 | Byte(a + i);
    return v;
  }
  void Store(uint32_t a, uint32_t size, uint64_t v) {
    Count();
    for (uint32_t i = 0; i < size; ++i) stored_[a + i] = uint8_t(v >> (8 * (size - 1 - i)));
  }
  void Call(PPCContext& ctx, Fn fn, uint32_t target, uint32_t ints, uint32_t floats) {
    const Regs mine = Read(ctx);
    if (at_ >= r_.calls_.size())
      throw Stop{std::format("a call the original does not make here: {} ({:X}, {:X}, {:X}), after {} calls",
                             CallName(fn, target), uint32_t(mine.r[0]), uint32_t(mine.r[1]), uint32_t(mine.r[2]), at_)};
    const CallRecord& c = r_.calls_[at_];
    const std::string where = std::format("call {} ({}, returning to {:08X})", at_, CallName(c.fn, c.target), c.lr);
    if (fn != c.fn || target != c.target)
      throw Stop{std::format("{}: the native version calls {} instead", where, CallName(fn, target))};
    const Callee* const callee = fn ? FindCallee(fn) : nullptr;
    for (const auto& [at, v, used] : r_.segments_[at_].stored)
      if (r_.InFrame(at)) frame_[at] = v;
    for (const auto& [at, v, used] : stored_)
      if (r_.InFrame(at)) native_frame_[at] = v;
    CompareStores(where, &c, callee != nullptr && callee->stack, ints);
    for (int i = 0; i < 8; ++i) {
      if ((ints >> i & 1) && uint32_t(mine.r[i]) != uint32_t(c.args.r[i]))
        throw Stop{std::format("{}: r{} is {:08X}, native {:08X}", where, i + 3, uint32_t(c.args.r[i]), uint32_t(mine.r[i]))};
      const double o = std::bit_cast<double>(c.args.f[i]), n = std::bit_cast<double>(mine.f[i]);
      if ((floats >> i & 1) && std::bit_cast<uint64_t>(o) != std::bit_cast<uint64_t>(n) &&
          !(std::isnan(o) && std::isnan(n)))
        throw Stop{std::format("{}: f{} is {}, native {}", where, i + 1, o, n)};
    }
    if (callee != nullptr) {
      // A register neither of them sets keeps what the last call left there, which is the same.
      uint32_t missing = 0, missing_f = 0;
#ifdef SF3_TRACE_OFFLINE
      for (int i = 0; i < 8; ++i) {
        if ((callee->ints & ~ints) >> i & 1 && uint32_t(mine.r[i]) != uint32_t(c.args.r[i])) missing |= 1u << i;
        if ((callee->floats & ~floats) >> i & 1 && mine.f[i] != c.args.f[i]) missing_f |= 1u << i;
      }
#endif
      if (missing) throw Stop{std::format("{}: it reads r{}, which the native version does not pass", where, 3 + std::countr_zero(missing))};
      if (missing_f) {
        const int i = std::countr_zero(missing_f);
        throw Stop{std::format("{}: it reads f{}, which the native version does not pass or sets by hand: {}, native {}", where, i + 1,
                               std::bit_cast<double>(c.args.f[i]), std::bit_cast<double>(mine.f[i]))};
      }
    }
    if (uint32_t(mine.r1) != uint32_t(c.args.r1))
      throw Stop{std::format("{}: the frame is {:X} bytes, native {:X}", where, r_.sp_ - uint32_t(c.args.r1), r_.sp_ - uint32_t(mine.r1))};
    PPCRegister* const r[8] = {&ctx.r3, &ctx.r4, &ctx.r5, &ctx.r6, &ctx.r7, &ctx.r8, &ctx.r9, &ctx.r10};
    PPCRegister* const f[8] = {&ctx.f1, &ctx.f2, &ctx.f3, &ctx.f4, &ctx.f5, &ctx.f6, &ctx.f7, &ctx.f8};
    for (int i = 0; i < 8; ++i) {
      r[i]->u64 = c.left.r[i];
      f[i]->u64 = c.left.f[i];
    }
    if (fn == sub_82209D60 || fn == sub_8220A910) {  // both now hold the same there
      for (uint32_t a = uint32_t(c.args.r[0]), end = a + uint32_t(c.args.r[2]); a != end; ++a)
        if (frame_.contains(a) || native_frame_.contains(a)) frame_[a] = native_frame_[a] = 0;
    }
    ++at_;
    stored_.clear();
  }
  void SetLocals(const Local* locals, size_t count) {
    locals_ = locals;
    local_count_ = count;
  }
  void End() {
    if (at_ != r_.calls_.size())
      throw Stop{std::format("the native version returned before call {} ({}, returning to {:08X})", at_,
                             CallName(r_.calls_[at_].fn, r_.calls_[at_].target), r_.calls_[at_].lr)};
    CompareStores("the end", nullptr, false, 0);
  }

 private:
  // The original came to its end within its own limit on the same data: a native version that goes
  // far past that is wrong, and is stopped before what it stores fills the PC's memory.
  void Count() {
#ifdef SF3_TRACE_OFFLINE
    const uint32_t limit = offline::g_step_limit * 10;
#else
    const uint32_t limit = 4000000;
#endif
    if (++steps_ > limit) throw Stop{std::format("the native version ran past {} steps", limit)};
  }
  uint8_t Byte(uint32_t a) const {
    if (const auto it = stored_.find(a); it != stored_.end()) return it->second;
    // What memory held when the original first touched it from this segment on.
    for (size_t s = at_; s < r_.segments_.size(); ++s)
      if (const auto it = r_.segments_[s].first.find(a); it != r_.segments_[s].first.end()) return it->second;
    return r_.Real(a);
  }
  // Locals whose address a call gets, as far as the original ever stored them: the callee may read them.
  void ComparePassed(const std::string& where, const CallRecord& call, uint32_t ints) const {
    const Callee* const callee = call.fn ? FindCallee(call.fn) : nullptr;
    const uint32_t sp = uint32_t(call.args.r1);
    for (int i = 0; i < 8; ++i) {
      const uint32_t p = uint32_t(call.args.r[i]);
      if (!((callee == nullptr ? ints : callee->ints) >> i & 1) || !r_.InFrame(p)) continue;
      // What a memset or memcpy overwrites does not matter.
      if (i == 0 && (call.fn == sub_82209D60 || call.fn == sub_8220A910)) continue;
      const uint32_t known = LocalSize(p - sp);
      for (uint32_t a = p; a < p + (known != 0 ? known : kPassedBytes); ++a) {
        const auto o = frame_.find(a), n = native_frame_.find(a);
        if (o == frame_.end() || (n != native_frame_.end() && n->second == o->second)) continue;
        // Past a vector it may be something else, which the native version need not store.
        if (a >= p + 0x10 && n == native_frame_.end()) continue;
        const auto word = [&](const ByteMap& m) {
          uint32_t v = 0;
          for (uint32_t k = a & ~3u; k < (a & ~3u) + 4; ++k) {
            const auto it = m.find(k);
            v = v << 8 | (it == m.end() ? 0 : it->second);
          }
          return v;
        };
        const uint32_t ow = word(frame_), nw = word(native_frame_);
        if (IsNan(ow) && IsNan(nw)) continue;
        throw Stop{std::format("before {}: the local at frame +{:X}, passed in r{}, is {:08X}, native {:08X}{}", where,
                               (a & ~3u) - sp, i + 3, ow, nw, n == native_frame_.end() ? " (not stored)" : "")};
      }
    }
  }
  void CompareStores(const std::string& where, const CallRecord* call, bool stack_args, uint32_t ints) const {
    const Segment& s = r_.segments_[at_];
    const auto word = [](uint32_t a, auto&& byte) {
      uint32_t v = 0;
      for (uint32_t i = 0; i < 4; ++i) v = v << 8 | byte((a & ~3u) + i);
      return v;
    };
    const auto original = [&](uint32_t a) {
      if (const auto it = s.stored.find(a); it != s.stored.end()) return it->second;
      if (const auto it = s.first.find(a); it != s.first.end()) return it->second;
      return Byte0(a);
    };
    const auto native = [&](uint32_t a) {
      if (const auto it = stored_.find(a); it != stored_.end()) return it->second;
      if (const auto it = s.first.find(a); it != s.first.end()) return it->second;
      return Byte0(a);
    };
    const auto check = [&](uint32_t a) {
      if (original(a) == native(a)) return;
      const uint32_t o = word(a, original), n = word(a, native);
      if (IsNan(o) && IsNan(n)) return;
      throw Stop{std::format("before {}: memory at {} is {:08X}, native {:08X}{}", where,
                             r_.InFrame(a) ? std::format("frame +{:X}", (a & ~3u) - (call ? uint32_t(call->args.r1) : 0))
                                           : std::format("{:08X}", a & ~3u),
                             o, n, stored_.contains(a) ? "" : " (not stored)")};
    };
    for (const auto& [a, v, used] : s.stored) {
      if (!r_.InFrame(a)) {
        check(a);
        continue;
      }
      if (call == nullptr) continue;
      const uint32_t sp = uint32_t(call->args.r1);
      if (stack_args && a >= sp + 0x54 && a < sp + 0x74) check(a);
    }
    if (call != nullptr) ComparePassed(where, *call, ints);
    for (const auto& [a, v, used] : stored_)
      if (!r_.InFrame(a)) check(a);
  }
  uint8_t Byte0(uint32_t a) const {
    for (size_t s = at_; s < r_.segments_.size(); ++s)
      if (const auto it = r_.segments_[s].first.find(a); it != r_.segments_[s].first.end()) return it->second;
    return r_.Real(a);
  }

  const Record& r_;
  size_t at_ = 0;  // the call to come, and the segment before it
  ByteMap stored_;
  uint32_t LocalSize(uint32_t offset) const {  // 0: not known
    for (size_t i = 0; i < local_count_; ++i)
      if (locals_[i].offset == offset) return locals_[i].size;
    return 0;
  }
  const Local* locals_ = nullptr;
  size_t local_count_ = 0;
  static constexpr uint32_t kPassedBytes = 0x40;  // a matrix or a hit record
  ByteMap frame_, native_frame_;  // what the original and the native version stored on the stack so far
  uint32_t steps_ = 0;
};

uint64_t ReplayLoad(uint32_t a, uint32_t size) { return t_replay->Load(a, size); }
void ReplayStore(uint32_t a, uint32_t size, uint64_t v) { t_replay->Store(a, size, v); }
void ReplayCall(PPCContext& ctx, Fn fn, uint32_t target, uint32_t ints, uint32_t floats) {
  t_replay->Call(ctx, fn, target, ints, floats);
}

Locals::Locals(const Local* locals, size_t count) {
  if (Replaying()) t_replay->SetLocals(locals, count);
}
Locals::~Locals() {
  if (Replaying()) t_replay->SetLocals(nullptr, 0);
}

bool Available(uint32_t address) { return FindOriginal(address) != nullptr; }

const char* Check(const Function& f, PPCContext& ctx, u8* base) {
  thread_local std::string why;
  why.clear();
  const Original* const original = FindOriginal(f.address);
  if (original == nullptr) {
#ifndef SF3_TRACE_OFFLINE
    f.original(ctx, base);
#endif
    return "";
  }
  Record record(base, ctx.r1.u32);
  const PPCContext before = ctx;
  Record* const outer = t_record;
  t_record = &record;
  original->fn(ctx, base);
  t_record = outer;
  // The copy leaves out the original's saving and restoring of these registers.
  ctx.r1 = before.r1;
  ctx.lr = before.lr;
  for (auto r : {&PPCContext::r14, &PPCContext::r15, &PPCContext::r16, &PPCContext::r17, &PPCContext::r18,
                 &PPCContext::r19, &PPCContext::r20, &PPCContext::r21, &PPCContext::r22, &PPCContext::r23,
                 &PPCContext::r24, &PPCContext::r25, &PPCContext::r26, &PPCContext::r27, &PPCContext::r28,
                 &PPCContext::r29, &PPCContext::r30, &PPCContext::r31, &PPCContext::f14, &PPCContext::f15,
                 &PPCContext::f16, &PPCContext::f17, &PPCContext::f18, &PPCContext::f19, &PPCContext::f20,
                 &PPCContext::f21, &PPCContext::f22, &PPCContext::f23, &PPCContext::f24, &PPCContext::f25,
                 &PPCContext::f26, &PPCContext::f27, &PPCContext::f28, &PPCContext::f29, &PPCContext::f30,
                 &PPCContext::f31})
    ctx.*r = before.*r;

  PPCContext native = before;
  Replay replay(record);
  Replay* const outer_replay = t_replay;
  t_replay = &replay;
  try {
    f.native(native, base);
    replay.End();
    if (native.r1.u32 != before.r1.u32) throw Stop{"the stack pointer moved"};
    if (f.result == Result::Int && native.r3.u32 != ctx.r3.u32)
      throw Stop{std::format("returns {:08X}, native {:08X}", ctx.r3.u32, native.r3.u32)};
    if (f.result == Result::Float && native.f1.u64 != ctx.f1.u64 && !(std::isnan(native.f1.f64) && std::isnan(ctx.f1.f64)))
      throw Stop{std::format("returns {}, native {}", ctx.f1.f64, native.f1.f64)};
  } catch (const Stop& stop) {
    why = std::format("{} [r3 {:08X} r4 {:08X} r5 {:08X} r6 {:08X} r7 {:08X} f1 {}]", stop.why, before.r3.u32,
                      before.r4.u32, before.r5.u32, before.r6.u32, before.r7.u32, before.f1.f64);
  }
  t_replay = outer_replay;
  return why.c_str();
}

#ifdef SF3_TRACE_OFFLINE
offline::Info offline::InfoOf(uint32_t address) {
  const Original* const o = FindOriginal(address);
  if (o == nullptr) return {};
  return {o->constants, o->constant_count, o->points, o->point_count};
}
#endif

}  // namespace sf3::trace

#ifndef SF3_TRACE_OFFLINE
namespace sf3::traced {
void CallAddress(PPCContext& ctx, u8* base, uint32_t target) {
  rex::ppc::ResolveFunction(target)(ctx, base);
}
}  // namespace sf3::traced
#endif

#endif  // SF3_RETAIL
