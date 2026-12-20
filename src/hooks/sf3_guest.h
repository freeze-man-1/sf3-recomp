// Helpers for native code that works on guest memory and calls guest functions.
#pragma once

#include <bit>
#include <cstdint>
#include <cstring>

#include <rex/ppc/hook.h>

namespace sf3 {

using GuestFn = void (*)(PPCContext&, u8*);

// Big-endian guest memory.
inline uint8_t Load8(const u8* base, uint32_t a) { return base[a]; }
inline uint16_t Load16(const u8* base, uint32_t a) {
  uint16_t v;
  std::memcpy(&v, base + a, 2);
  return __builtin_bswap16(v);
}
inline uint32_t Load32(const u8* base, uint32_t a) {
  uint32_t v;
  std::memcpy(&v, base + a, 4);
  return __builtin_bswap32(v);
}
inline uint64_t Load64(const u8* base, uint32_t a) {
  uint64_t v;
  std::memcpy(&v, base + a, 8);
  return __builtin_bswap64(v);
}
inline float LoadF32(const u8* base, uint32_t a) { return std::bit_cast<float>(Load32(base, a)); }
inline void Store8(u8* base, uint32_t a, uint8_t v) { base[a] = v; }
inline void Store16(u8* base, uint32_t a, uint16_t v) {
  v = __builtin_bswap16(v);
  std::memcpy(base + a, &v, 2);
}
inline void Store32(u8* base, uint32_t a, uint32_t v) {
  v = __builtin_bswap32(v);
  std::memcpy(base + a, &v, 4);
}
inline void Store64(u8* base, uint32_t a, uint64_t v) {
  v = __builtin_bswap64(v);
  std::memcpy(base + a, &v, 8);
}
inline void StoreF32(u8* base, uint32_t a, float v) { Store32(base, a, std::bit_cast<uint32_t>(v)); }

// A stack frame on the guest stack, like the original's stwu; popped when it goes out of scope.
// Native code allocates one before calling guest functions, so they get the stack space the
// original would have left them.
class Frame {
 public:
  Frame(PPCContext& ctx, u8* base, uint32_t size)
      : ctx_(ctx), base_(base), saved_(ctx.r1.u64), sp_(ctx.r1.u32 - size) {
    Store32(base, sp_, ctx.r1.u32);  // back chain
    ctx.r1.u64 = sp_;
  }
  ~Frame() { ctx_.r1.u64 = saved_; }
  Frame(const Frame&) = delete;
  Frame& operator=(const Frame&) = delete;

  uint32_t At(uint32_t offset) const { return sp_ + offset; }

 private:
  PPCContext& ctx_;
  u8* base_;
  uint64_t saved_;
  uint32_t sp_;
};

// Calls a guest function with up to six integer arguments; returns r3.
inline uint64_t Call(GuestFn fn, PPCContext& ctx, u8* base, uint64_t r3, uint64_t r4 = 0,
                     uint64_t r5 = 0, uint64_t r6 = 0, uint64_t r7 = 0, uint64_t r8 = 0) {
  ctx.r3.u64 = r3;
  ctx.r4.u64 = r4;
  ctx.r5.u64 = r5;
  ctx.r6.u64 = r6;
  ctx.r7.u64 = r7;
  ctx.r8.u64 = r8;
  fn(ctx, base);
  return ctx.r3.u64;
}

}  // namespace sf3
