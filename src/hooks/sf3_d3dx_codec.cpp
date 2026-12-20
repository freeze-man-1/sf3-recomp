// Native C++ versions of D3DX's pixel format codecs, retail build (821B6000..821C0000).
//
// D3DX converts texture data between formats through one small codec object per format (the
// factory is 821BFF28). Each codec has a decoder, which turns one row of pixels into floats
// (red, green, blue, alpha, 0..1), and an encoder, which turns floats back into pixels with
// dithering and optional error diffusion. The codec object (0x80 bytes, built by 821B55A0):
//
//   +0x10 nonzero: run the conversion pass 821B5F60 / 821B5C18 (decode / encode)
//   +0x18 nonzero: color key; the decoder runs 821B5B88 on its output
//   +0x20 pixel data        +0x34 dither matrix (4 rows of 8 floats)
//   +0x54 nonzero: encoder runs 821B4EF0 first          +0x5C error diffusion buffer or 0
//   +0x60 row pitch  +0x64 slice pitch  +0x68 width in pixels  +0x74 width in bytes
//
// The float arithmetic is written the way the recompiled code does it (each single-precision
// operation computed in double and rounded to float), and the constants are read from the
// game's data at the addresses the original reads, so the results are bit for bit the same.
// Addresses are in src/sites/retail/d3dx_codec_sites.h. Also native: the diffusion step 821B61E0,
// the codecs' destructor 821BFED8, the factory 821BFF28 and the YUV and DXT block codecs (below).
//
// SF3_NATIVE_D3DX=off runs the recompiled originals; =check runs both on every call, compares
// every byte they write and keeps the original's result, and first runs a self-test of every
// codec on generated pixels (see SelfTest below).

#ifdef SF3_RETAIL

#include <algorithm>
#include <array>
#include <mutex>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdlib>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/recompiled_code.h>

#include "sf3_guest.h"

using namespace sf3;

// Guest functions the codecs call.
extern "C" void sub_821B5B88(PPCContext& __restrict, u8*);  // decode pass: color key
extern "C" void sub_821B5F60(PPCContext& __restrict, u8*);  // decode pass: conversion
extern "C" void sub_821C12B0(PPCContext& __restrict, u8*);  // float16 to float32 (out, in, n)
extern "C" void sub_8220A910(PPCContext& __restrict, u8*);  // memcpy
extern "C" void sub_822233C8(PPCContext& __restrict, u8*);  // XMemAlloc
extern "C" void sub_82223460(PPCContext& __restrict, u8*);  // XMemFree

#define SF3_CODEC(fmt, vtable, bpp, decode, encode)                  \
  extern "C" void __imp__##decode(PPCContext& __restrict, u8*); \
  extern "C" void __imp__##encode(PPCContext& __restrict, u8*);
#include "sites/retail/d3dx_codec_sites.h"
#undef SF3_CODEC

namespace {

// --- Constants in the game's data -----------------------------------------------------------------

enum : uint32_t {
  kZero = 0x82000CDC,
  kOne = 0x82000CEC,
  kInv3 = 0x8200534C,
  kInv255 = 0x82006768,
  kInv1023 = 0x82007F28,
  kInv31 = 0x820101D4,
  kInv63 = 0x820101D8,
  kInv15 = 0x820101DC,
  kInv65535 = 0x820101EC,
  kInv127 = 0x820101F4,
  kInv32767 = 0x820101FC,
  kInv511 = 0x82010204,
};

float K(const u8* base, uint32_t address) { return LoadF32(base, address); }

// int to float (fcfid, frsp) and a single-precision multiply (fmuls), as the recompiled code.
float ToFloat(int64_t v) { return float(double(v)); }
float Mul(float a, float b) { return float(double(a) * double(b)); }
float Scaled(int64_t v, float k) { return Mul(ToFloat(v), k); }

// A float loaded and stored again (lfs, stfs). The compiled recompiled code keeps every bit,
// signaling NaNs included, so this is a plain copy.
float Reload(float v) { return v; }

// Signed normalized values: the most negative code is read as the one above it, so that -1.0
// has one code.
int SignedField(uint32_t bits, int width) {
  int shift = 32 - width;
  int v = int32_t(bits << shift) >> shift;
  return v == -(1 << (width - 1)) ? v + 1 : v;
}

// --- Codec object -------------------------------------------------------------------------------

struct Codec {
  const u8* base;
  uint32_t self;
  uint32_t Field(uint32_t offset) const { return Load32(base, self + offset); }
  uint32_t Width() const { return Field(0x68); }
  // Start of row y of slice z.
  uint32_t Row(uint32_t y, uint32_t z) const {
    return Field(0x60) * y + Field(0x64) * z + Field(0x20);
  }
};

// The decoders' last step: the color key and conversion passes on the row of floats.
void FinishDecode(PPCContext& ctx, u8* base, uint32_t self, uint32_t end) {
  Frame frame(ctx, base, 0x80);
  Codec c{base, self};
  if (int32_t(c.Field(0x18)) != 0) {
    self = uint32_t(Call(sub_821B5B88, ctx, base, self, end - c.Width() * 16));
    c.self = self;
  }
  if (int32_t(c.Field(0x10)) != 0) Call(sub_821B5F60, ctx, base, self, end - c.Width() * 16);
}

// Decodes one row: r3 codec, r4 row, r5 slice, r6 output (width float4s). `pixel` turns the
// pixel at a guest address into four floats.
template <typename Pixel>
void DecodeRow(PPCContext& ctx, u8* base, uint32_t bpp, Pixel pixel) {
  const Codec c{base, ctx.r3.u32};
  uint32_t out = ctx.r6.u32;
  const uint32_t start = c.Row(ctx.r4.u32, ctx.r5.u32);
  const uint32_t end = start + c.Width() * bpp;
  for (uint32_t p = start; p < end; p += bpp, out += 16) {
    std::array<float, 4> v = pixel(p);
    for (int i = 0; i < 4; ++i) StoreF32(base, out + 4 * i, v[i]);
  }
  FinishDecode(ctx, base, c.self, out);
}

// --- Decoders -----------------------------------------------------------------------------------

void Decode_A8R8G8B8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    return std::array{Scaled(Load8(base, p + 1), k), Scaled(Load8(base, p + 2), k),
                      Scaled(Load8(base, p + 3), k), Scaled(Load8(base, p), k)};
  });
}

void Decode_X8R8G8B8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255), one = K(base, kOne);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    return std::array{Scaled(Load8(base, p + 1), k), Scaled(Load8(base, p + 2), k),
                      Scaled(Load8(base, p + 3), k), one};
  });
}

void Decode_R5G6B5(PPCContext& ctx, u8* base) {
  const float k5 = K(base, kInv31), k6 = K(base, kInv63), one = K(base, kOne);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled(h >> 11, k5), Scaled((h >> 5) & 63, k6), Scaled(h & 31, k5), one};
  });
}

void Decode_X1R5G5B5(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv31), one = K(base, kOne);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled((h >> 10) & 31, k), Scaled((h >> 5) & 31, k), Scaled(h & 31, k),
                      one};
  });
}

void Decode_A1R5G5B5(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv31);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled((h >> 10) & 31, k), Scaled((h >> 5) & 31, k), Scaled(h & 31, k),
                      ToFloat(h >> 15)};
  });
}

void Decode_A4R4G4B4(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv15);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled((h >> 8) & 15, k), Scaled((h >> 4) & 15, k), Scaled(h & 15, k),
                      Scaled(h >> 12, k)};
  });
}

void Decode_A8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255), zero = K(base, kZero);
  DecodeRow(ctx, base, 1, [&](uint32_t p) {
    return std::array{zero, zero, zero, Scaled(Load8(base, p), k)};
  });
}

void Decode_X4R4G4B4(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv15), one = K(base, kOne);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled((h >> 8) & 15, k), Scaled((h >> 4) & 15, k), Scaled(h & 15, k),
                      one};
  });
}

void Decode_A2B10G10R10(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv1023), ka = K(base, kInv3);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    uint32_t w = Load32(base, p);
    return std::array{Scaled(w & 0x3FF, k), Scaled((w >> 10) & 0x3FF, k),
                      Scaled((w >> 20) & 0x3FF, k), Scaled(w >> 30, ka)};
  });
}

void Decode_A8B8G8R8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    return std::array{Scaled(Load8(base, p + 3), k), Scaled(Load8(base, p + 2), k),
                      Scaled(Load8(base, p + 1), k), Scaled(Load8(base, p), k)};
  });
}

void Decode_X8B8G8R8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255), one = K(base, kOne);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    return std::array{Scaled(Load8(base, p + 3), k), Scaled(Load8(base, p + 2), k),
                      Scaled(Load8(base, p + 1), k), one};
  });
}

void Decode_G16R16(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv65535), one = K(base, kOne);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    return std::array{Scaled(Load16(base, p + 2), k), Scaled(Load16(base, p), k), one, one};
  });
}

void Decode_A2R10G10B10(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv1023), ka = K(base, kInv3);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    uint32_t w = Load32(base, p);
    return std::array{Scaled((w >> 20) & 0x3FF, k), Scaled((w >> 10) & 0x3FF, k),
                      Scaled(w & 0x3FF, k), Scaled(w >> 30, ka)};
  });
}

void Decode_A16B16G16R16(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv65535);
  DecodeRow(ctx, base, 8, [&](uint32_t p) {
    uint64_t d = Load64(base, p);
    return std::array{Scaled(d >> 48, k), Scaled((d >> 32) & 0xFFFF, k),
                      Scaled((d >> 16) & 0xFFFF, k), Scaled(d & 0xFFFF, k)};
  });
}

void Decode_L8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255), one = K(base, kOne);
  DecodeRow(ctx, base, 1, [&](uint32_t p) {
    float l = Scaled(Load8(base, p), k);
    return std::array{l, l, l, one};
  });
}

void Decode_A8L8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv255);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    float l = Scaled(Load8(base, p + 1), k);
    return std::array{l, l, l, Scaled(Load8(base, p), k)};
  });
}

void Decode_V8U8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv127), one = K(base, kOne);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled(SignedField(h & 0xFF, 8), k), Scaled(SignedField(h >> 8, 8), k),
                      one, one};
  });
}

void Decode_L6V5U5(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv15), kl = K(base, kInv63), one = K(base, kOne);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    uint32_t h = Load16(base, p);
    return std::array{Scaled(SignedField(h & 31, 5), k), Scaled(SignedField((h >> 5) & 31, 5), k),
                      one, Scaled(h >> 10, kl)};
  });
}

void Decode_X8L8V8U8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv127), kl = K(base, kInv255), one = K(base, kOne);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    uint32_t w = Load32(base, p);
    return std::array{Scaled(SignedField(w & 0xFF, 8), k),
                      Scaled(SignedField((w >> 8) & 0xFF, 8), k), one,
                      Scaled(Load8(base, p + 1), kl)};
  });
}

void Decode_Q8W8V8U8(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv127);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    uint32_t w = Load32(base, p);
    return std::array{Scaled(SignedField(w & 0xFF, 8), k),
                      Scaled(SignedField((w >> 8) & 0xFF, 8), k),
                      Scaled(SignedField((w >> 16) & 0xFF, 8), k),
                      Scaled(SignedField(w >> 24, 8), k)};
  });
}

void Decode_V16U16(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv32767), one = K(base, kOne);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    uint32_t w = Load32(base, p);
    return std::array{Scaled(SignedField(w & 0xFFFF, 16), k), Scaled(SignedField(w >> 16, 16), k),
                      one, one};
  });
}

void Decode_A2W10V10U10(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv511), ka = K(base, kInv3);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    uint32_t w = Load32(base, p);
    return std::array{Scaled(SignedField(w & 0x3FF, 10), k),
                      Scaled(SignedField((w >> 10) & 0x3FF, 10), k),
                      Scaled(SignedField((w >> 20) & 0x3FF, 10), k), Scaled(w >> 30, ka)};
  });
}

void Decode_Q16W16V16U16(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv32767);
  DecodeRow(ctx, base, 8, [&](uint32_t p) {
    uint64_t d = Load64(base, p);
    return std::array{Scaled(SignedField(uint32_t(d) & 0xFFFF, 16), k),
                      Scaled(SignedField(uint32_t(d >> 16) & 0xFFFF, 16), k),
                      Scaled(SignedField(uint32_t(d >> 32) & 0xFFFF, 16), k),
                      Scaled(SignedField(uint32_t(d >> 48), 16), k)};
  });
}

void Decode_L16(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv65535), one = K(base, kOne);
  DecodeRow(ctx, base, 2, [&](uint32_t p) {
    float l = Scaled(Load16(base, p), k);
    return std::array{l, l, l, one};
  });
}

// The float16 formats convert with D3DX's float16 converter (821C12B0, outside this range):
// per pixel for one and two channels, the whole row at once for four.
template <int Channels, uint32_t Bpp>
void DecodeHalfPerPixel(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  uint32_t out = ctx.r6.u32;
  const uint32_t start = c.Row(ctx.r4.u32, ctx.r5.u32);
  const uint32_t end = start + c.Width() * Bpp;
  const float one = K(base, kOne);
  {
    Frame frame(ctx, base, 0x80);
    for (uint32_t p = start; p < end; p += Bpp, out += 16) {
      Call(sub_821C12B0, ctx, base, out, p, Channels);
      for (int i = 3; i >= Channels; --i) StoreF32(base, out + 4 * i, one);
    }
  }
  FinishDecode(ctx, base, c.self, out);
}

void Decode_R16F(PPCContext& ctx, u8* base) { DecodeHalfPerPixel<1, 2>(ctx, base); }
void Decode_G16R16F(PPCContext& ctx, u8* base) { DecodeHalfPerPixel<2, 4>(ctx, base); }

void Decode_A16B16G16R16F(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  const uint32_t out = ctx.r6.u32;
  {
    Frame frame(ctx, base, 0x70);
    Call(sub_821C12B0, ctx, base, out, c.Row(ctx.r4.u32, ctx.r5.u32), c.Width() * 4);
  }
  FinishDecode(ctx, base, c.self, out + c.Width() * 16);
}

void Decode_R32F(PPCContext& ctx, u8* base) {
  const float one = K(base, kOne);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    return std::array{Reload(LoadF32(base, p)), one, one, one};
  });
}

void Decode_G32R32F(PPCContext& ctx, u8* base) {
  const float one = K(base, kOne);
  DecodeRow(ctx, base, 8, [&](uint32_t p) {
    return std::array{Reload(LoadF32(base, p)), Reload(LoadF32(base, p + 4)), one, one};
  });
}

// Already float4: a straight copy (memcpy) of the row.
void Decode_A32B32G32R32F(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  const uint32_t out = ctx.r6.u32;
  {
    Frame frame(ctx, base, 0x70);
    Call(sub_8220A910, ctx, base, out, c.Row(ctx.r4.u32, ctx.r5.u32), c.Width() * 16);
  }
  FinishDecode(ctx, base, c.self, out + c.Width() * 16);
}

void Decode_A16L16(PPCContext& ctx, u8* base) {
  const float k = K(base, kInv65535);
  DecodeRow(ctx, base, 4, [&](uint32_t p) {
    float l = Scaled(Load16(base, p + 2), k);
    return std::array{l, l, l, Scaled(Load16(base, p), k)};
  });
}

// Six bytes per pixel; the row length comes from +0x74 (width in bytes).
void Decode_R16G16B16(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  const float k = K(base, kInv65535), one = K(base, kOne);
  uint32_t out = ctx.r6.u32;
  const uint32_t start = c.Row(ctx.r4.u32, ctx.r5.u32);
  const uint32_t end = start + c.Field(0x74);
  for (uint32_t p = start; p < end; p += 6, out += 16) {
    StoreF32(base, out, Scaled(Load16(base, p + 4), k));
    StoreF32(base, out + 4, Scaled(Load16(base, p + 2), k));
    StoreF32(base, out + 8, Scaled(Load16(base, p), k));
    StoreF32(base, out + 12, one);
  }
  FinishDecode(ctx, base, c.self, out);
}

// --- Encoders ------------------------------------------------------------------------------------
//
// An encoder turns one row of floats into pixels. Before the row it runs two optional guest passes
// on the floats (821B4EF0 if +0x54, the conversion 821B5C18 if +0x10), computes luminance for the
// L formats, and lets 821B61E0 fold the error diffusion buffer in if there is one. Then, for each
// pixel, every channel is
//
//   s = (input + carry) * scale          q = truncate(s + dither), clamped to the channel's range
//
// and with error diffusion the error (s - q) / scale is spread Floyd-Steinberg style: 7/16 carried
// to the next pixel, 3/16, 5/16 and 1/16 into the buffer for the row below. Odd rows run right to
// left (serpentine), so the error flows back and forth. The dither value comes from a 4x4 ordered
// matrix (+0x34), picked by row, slice and pixel.

extern "C" void sub_821B4EF0(PPCContext& __restrict, u8*);  // encode pre-pass (+0x54)
extern "C" void sub_821B5C18(PPCContext& __restrict, u8*);  // encode pass: conversion
extern "C" void sub_821B61E0(PPCContext& __restrict, u8*);  // encode pass: diffusion buffer
extern "C" void sub_821C1250(PPCContext& __restrict, u8*);  // float32 to float16 (out, in, n)

enum : uint32_t {
  k3 = 0x82001638,
  k15 = 0x82000CE4,
  k31 = 0x820101D0,
  k63 = 0x820025E8,
  k127 = 0x820101F0,
  k255 = 0x82001998,
  k511 = 0x82010200,
  k1023 = 0x820101E4,
  k32767 = 0x820101F8,
  k65535 = 0x820101E8,
  kDiffuse3 = 0x820101BC,  // 3/16
  kDiffuse5 = 0x820101C0,  // 5/16
  kDiffuse1 = 0x82007A0C,  // 1/16
  kDiffuse7 = 0x820101C8,  // 7/16, a double
  kLumR = 0x8200F758,      // 0.2125
  kLumB = 0x8200F75C,      // 0.0721
  kLumG = 0x8200F760,      // 0.7154
};

// The recompiler's single-precision operations: computed in double, rounded to float.
float Add(float a, float b) { return float(double(a) + double(b)); }
float Sub(float a, float b) { return float(double(a) - double(b)); }
float Madd(float a, float b, float c) { return float(std::fma(double(a), double(b), double(c))); }
// fctiwz as the recompiler does it.
int32_t TruncateToInt(float v) {
  double d = v;
  if (std::isnan(d)) return INT32_MIN;
  if (d >= double(INT32_MAX)) return INT32_MAX;
  if (d <= double(INT32_MIN)) return INT32_MIN;
  return int32_t(d);
}

struct Channel {
  int source;       // input float, 0..3 (red, green, blue, alpha; or luminance in 0)
  uint32_t scale;   // address of the float the channel is scaled by (its largest code)
  uint32_t inverse; // address of 1/scale
  int32_t low, high;
};

enum class Luminance { kNone, kRedFirst, kGreenFirst };

struct EncoderSpec {
  uint32_t bpp;
  Luminance luminance;
  std::array<Channel, 4> channels;
  int count;
  // Writes one pixel from the clamped values, indexed by source.
  void (*pack)(u8* base, uint32_t dest, const int32_t* q);
};

constexpr Channel Ch(int source, uint32_t scale, uint32_t inverse, int32_t low, int32_t high) {
  return {source, scale, inverse, low, high};
}
constexpr Channel U8(int s) { return Ch(s, k255, kInv255, 0, 255); }
constexpr Channel U16(int s) { return Ch(s, k65535, kInv65535, 0, 65535); }
constexpr Channel S8(int s) { return Ch(s, k127, kInv127, -127, 127); }
constexpr Channel S16(int s) { return Ch(s, k32767, kInv32767, -32767, 32767); }

uint32_t U(int32_t v) { return uint32_t(v); }

// Index of each format, in site order, for the tables.
enum CodecIndex : size_t {
#define SF3_CODEC(fmt, vtable, bpp, decode, encode) kIndex_##fmt,
#include "sites/retail/d3dx_codec_sites.h"
#undef SF3_CODEC
  kCodecCount
};

#define PACK [](u8 * base, uint32_t d, const int32_t* q)
const EncoderSpec kEncoders[kCodecCount] = {
    // A8R8G8B8
    {4, Luminance::kNone, {U8(0), U8(1), U8(2), U8(3)}, 4,
     PACK { Store32(base, d, U(q[3]) << 24 | U(q[0]) << 16 | U(q[1]) << 8 | U(q[2])); }},
    // X8R8G8B8
    {4, Luminance::kNone, {U8(0), U8(1), U8(2)}, 3,
     PACK { Store32(base, d, U(q[0]) << 16 | U(q[1]) << 8 | U(q[2])); }},
    // R5G6B5
    {2, Luminance::kNone, {Ch(0, k31, kInv31, 0, 31), Ch(1, k63, kInv63, 0, 63), Ch(2, k31, kInv31, 0, 31)}, 3,
     PACK { Store16(base, d, uint16_t(U(q[0]) << 11 | U(q[1]) << 5 | U(q[2]))); }},
    // X1R5G5B5
    {2, Luminance::kNone, {Ch(0, k31, kInv31, 0, 31), Ch(1, k31, kInv31, 0, 31), Ch(2, k31, kInv31, 0, 31)}, 3,
     PACK { Store16(base, d, uint16_t(U(q[0]) << 10 | U(q[1]) << 5 | U(q[2]))); }},
    // A1R5G5B5: alpha is not scaled
    {2, Luminance::kNone,
     {Ch(0, k31, kInv31, 0, 31), Ch(1, k31, kInv31, 0, 31), Ch(2, k31, kInv31, 0, 31), Ch(3, kOne, kOne, 0, 1)}, 4,
     PACK { Store16(base, d, uint16_t(U(q[3]) << 15 | U(q[0]) << 10 | U(q[1]) << 5 | U(q[2]))); }},
    // A4R4G4B4
    {2, Luminance::kNone,
     {Ch(0, k15, kInv15, 0, 15), Ch(1, k15, kInv15, 0, 15), Ch(2, k15, kInv15, 0, 15), Ch(3, k15, kInv15, 0, 15)}, 4,
     PACK { Store16(base, d, uint16_t(U(q[3]) << 12 | U(q[0]) << 8 | U(q[1]) << 4 | U(q[2]))); }},
    // A8
    {1, Luminance::kNone, {U8(3)}, 1, PACK { Store8(base, d, uint8_t(q[3])); }},
    // X4R4G4B4
    {2, Luminance::kNone, {Ch(0, k15, kInv15, 0, 15), Ch(1, k15, kInv15, 0, 15), Ch(2, k15, kInv15, 0, 15)}, 3,
     PACK { Store16(base, d, uint16_t(U(q[0]) << 8 | U(q[1]) << 4 | U(q[2]))); }},
    // A2B10G10R10
    {4, Luminance::kNone,
     {Ch(0, k1023, kInv1023, 0, 1023), Ch(1, k1023, kInv1023, 0, 1023), Ch(2, k1023, kInv1023, 0, 1023), Ch(3, k3, kInv3, 0, 3)}, 4,
     PACK { Store32(base, d, U(q[3]) << 30 | U(q[2]) << 20 | U(q[1]) << 10 | U(q[0])); }},
    // A8B8G8R8
    {4, Luminance::kNone, {U8(0), U8(1), U8(2), U8(3)}, 4,
     PACK { Store32(base, d, U(q[3]) << 24 | U(q[2]) << 16 | U(q[1]) << 8 | U(q[0])); }},
    // X8B8G8R8
    {4, Luminance::kNone, {U8(0), U8(1), U8(2)}, 3,
     PACK { Store32(base, d, U(q[2]) << 16 | U(q[1]) << 8 | U(q[0])); }},
    // G16R16
    {4, Luminance::kNone, {U16(0), U16(1)}, 2, PACK { Store32(base, d, U(q[1]) << 16 | U(q[0])); }},
    // A2R10G10B10
    {4, Luminance::kNone,
     {Ch(0, k1023, kInv1023, 0, 1023), Ch(1, k1023, kInv1023, 0, 1023), Ch(2, k1023, kInv1023, 0, 1023), Ch(3, k3, kInv3, 0, 3)}, 4,
     PACK { Store32(base, d, U(q[3]) << 30 | U(q[0]) << 20 | U(q[1]) << 10 | U(q[2])); }},
    // A16B16G16R16
    {8, Luminance::kNone, {U16(0), U16(1), U16(2), U16(3)}, 4,
     PACK { Store64(base, d, uint64_t(U(q[0])) << 48 | uint64_t(U(q[1])) << 32 | uint64_t(U(q[2])) << 16 | U(q[3])); }},
    // L8
    {1, Luminance::kRedFirst, {U8(0)}, 1, PACK { Store8(base, d, uint8_t(q[0])); }},
    // A8L8
    {2, Luminance::kGreenFirst, {U8(0), U8(3)}, 2, PACK { Store16(base, d, uint16_t(U(q[3]) << 8 | U(q[0]))); }},
    // V8U8
    {2, Luminance::kNone, {S8(0), S8(1)}, 2,
     PACK { Store16(base, d, uint16_t((U(q[1]) & 0xFF) << 8 | (U(q[0]) & 0xFF))); }},
    // L6V5U5
    {2, Luminance::kNone, {Ch(0, k15, kInv15, -15, 15), Ch(1, k15, kInv15, -15, 15), Ch(3, k63, kInv63, -63, 63)}, 3,
     PACK { Store16(base, d, uint16_t(U(q[3]) << 10 | (U(q[1]) & 31) << 5 | (U(q[0]) & 31))); }},
    // X8L8V8U8
    {4, Luminance::kNone, {S8(0), S8(1), Ch(3, k255, kInv255, -255, 255)}, 3,
     PACK { Store32(base, d, (U(q[3]) & 0xFF) << 16 | (U(q[1]) & 0xFF) << 8 | (U(q[0]) & 0xFF)); }},
    // Q8W8V8U8
    {4, Luminance::kNone, {S8(0), S8(1), S8(2), S8(3)}, 4,
     PACK { Store32(base, d, U(q[3]) << 24 | (U(q[2]) & 0xFF) << 16 | (U(q[1]) & 0xFF) << 8 | (U(q[0]) & 0xFF)); }},
    // V16U16
    {4, Luminance::kNone, {S16(0), S16(1)}, 2, PACK { Store32(base, d, U(q[1]) << 16 | (U(q[0]) & 0xFFFF)); }},
    // A2W10V10U10
    {4, Luminance::kNone,
     {Ch(0, k511, kInv511, -511, 511), Ch(1, k511, kInv511, -511, 511), Ch(2, k511, kInv511, -511, 511), Ch(3, k3, kInv3, -3, 3)}, 4,
     PACK { Store32(base, d, U(q[3]) << 30 | (U(q[2]) & 0x3FF) << 20 | (U(q[1]) & 0x3FF) << 10 | (U(q[0]) & 0x3FF)); }},
    // Q16W16V16U16
    {8, Luminance::kNone, {S16(0), S16(1), S16(2), S16(3)}, 4,
     PACK { Store64(base, d, uint64_t(int64_t(q[3])) << 48 | uint64_t(U(q[2]) & 0xFFFF) << 32 | uint64_t(U(q[1]) & 0xFFFF) << 16 | (U(q[0]) & 0xFFFF)); }},
    // L16
    {2, Luminance::kGreenFirst, {U16(0)}, 1, PACK { Store16(base, d, uint16_t(q[0])); }},
    // R16F, G16R16F, A16B16G16R16F, R32F, G32R32F, A32B32G32R32F: float formats, below
    {}, {}, {}, {}, {}, {},
    // A16L16
    {4, Luminance::kGreenFirst, {U16(0), U16(3)}, 2, PACK { Store32(base, d, U(q[3]) << 16 | U(q[0])); }},
    // R16G16B16
    {6, Luminance::kNone, {U16(0), U16(1), U16(2)}, 3,
     PACK {
       Store16(base, d + 4, uint16_t(q[0]));
       Store16(base, d + 2, uint16_t(q[1]));
       Store16(base, d, uint16_t(q[2]));
     }},
};
#undef PACK

// The passes every encoder runs on the floats first; returns where the floats now are.
uint32_t PrepareFloats(PPCContext& ctx, u8* base, uint32_t self, uint32_t floats, bool pre_pass) {
  Frame frame(ctx, base, 0x80);
  if (pre_pass && Load32(base, self + 0x54) != 0)
    floats = uint32_t(Call(sub_821B4EF0, ctx, base, self, floats));
  if (int32_t(Load32(base, self + 0x10)) != 0)
    floats = uint32_t(Call(sub_821B5C18, ctx, base, self, floats));
  return floats;
}

void EncodeRow(const EncoderSpec& spec, PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, y = ctx.r4.u32, z = ctx.r5.u32;
  const Codec c{base, self};
  uint32_t in = PrepareFloats(ctx, base, self, ctx.r6.u32, true);
  const uint32_t width = c.Width();

  if (spec.luminance != Luminance::kNone) {
    const float kr = K(base, kLumR), kg = K(base, kLumG), kb = K(base, kLumB);
    for (uint32_t i = 0; i < width; ++i) {
      const uint32_t p = in + i * 16;
      const float r = LoadF32(base, p), g = LoadF32(base, p + 4), b = LoadF32(base, p + 8);
      const float l = spec.luminance == Luminance::kRedFirst
                          ? Madd(g, kg, Madd(b, kb, Mul(r, kr)))
                          : Madd(r, kr, Madd(b, kb, Mul(g, kg)));
      StoreF32(base, p, l);
    }
  }

  const bool odd = y & 1;
  uint32_t dest = c.Row(y, z) + (odd ? (width - 1) * spec.bpp : 0);
  const uint32_t dither = c.Field(0x34) + ((y & 3) * 8 + (z & 3)) * 4;
  const int32_t dir = odd ? -1 : 1;
  int32_t x = odd ? int32_t(width) - 1 : 0;

  if (c.Field(0x5C) != 0) {
    Frame frame(ctx, base, 0x80);
    Call(sub_821B61E0, ctx, base, self, in);
  }

  float scale[4], inverse[4], carry[4];
  const float zero = K(base, kZero);
  for (int k = 0; k < spec.count; ++k) {
    scale[k] = K(base, spec.channels[k].scale);
    inverse[k] = K(base, spec.channels[k].inverse);
    carry[k] = zero;
  }
  const float d3 = K(base, kDiffuse3), d5 = K(base, kDiffuse5), d1 = K(base, kDiffuse1);
  double d7;
  {
    uint64_t bits = Load64(base, kDiffuse7);
    std::memcpy(&d7, &bits, 8);
  }

  for (uint32_t i = 0; i < width; ++i, x += dir, dest += dir * int32_t(spec.bpp)) {
    const float dv = LoadF32(base, dither + (i & 3) * 4);
    const uint32_t buffer = c.Field(0x5C);
    int32_t q[4] = {};
    for (int k = 0; k < spec.count; ++k) {
      const Channel& ch = spec.channels[k];
      const float s = Mul(Add(LoadF32(base, in + uint32_t(x) * 16 + ch.source * 4), carry[k]), scale[k]);
      int32_t v = TruncateToInt(Add(s, dv));
      if (buffer != 0) {
        const float err = Mul(Sub(s, ToFloat(v)), inverse[k]);
        auto spread = [&](int32_t pos, float weight) {
          const uint32_t a = buffer + 0x10 + uint32_t(pos) * 16 + ch.source * 4;
          StoreF32(base, a, Madd(err, weight, LoadF32(base, a)));
        };
        spread(x - dir, d3);
        spread(x, d5);
        spread(x + dir, d1);
        carry[k] = float(double(err) * d7);
      }
      q[ch.source] = v < ch.low ? ch.low : v > ch.high ? ch.high : v;
    }
    spec.pack(base, dest, q);
  }
}

// Float formats: 16-bit floats through D3DX's converter (821C1250), 32-bit floats copied.
template <int Channels, uint32_t Bpp>
void EncodeHalfPerPixel(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  uint32_t in = PrepareFloats(ctx, base, c.self, ctx.r6.u32, false);
  uint32_t dest = c.Row(ctx.r4.u32, ctx.r5.u32);
  Frame frame(ctx, base, 0x80);
  for (uint32_t i = 0; i < c.Width(); ++i, dest += Bpp, in += 16)
    Call(sub_821C1250, ctx, base, dest, in, Channels);
}

void EncodeA16B16G16R16F(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  const uint32_t in = PrepareFloats(ctx, base, c.self, ctx.r6.u32, false);
  Frame frame(ctx, base, 0x70);
  Call(sub_821C1250, ctx, base, c.Row(ctx.r4.u32, ctx.r5.u32), in, c.Width() * 4);
}

template <int Channels>
void EncodeFloat(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  uint32_t in = PrepareFloats(ctx, base, c.self, ctx.r6.u32, false);
  uint32_t dest = c.Row(ctx.r4.u32, ctx.r5.u32);
  for (uint32_t i = 0; i < c.Width(); ++i, in += 16)
    for (int k = 0; k < Channels; ++k, dest += 4) StoreF32(base, dest, Reload(LoadF32(base, in + 4 * k)));
}

void EncodeA32B32G32R32F(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  const uint32_t in = PrepareFloats(ctx, base, c.self, ctx.r6.u32, false);
  Frame frame(ctx, base, 0x70);
  Call(sub_8220A910, ctx, base, c.Row(ctx.r4.u32, ctx.r5.u32), in, c.Width() * 16);
}

template <size_t I>
void Encode(PPCContext& ctx, u8* base) {
  if constexpr (I == kIndex_R16F) EncodeHalfPerPixel<1, 2>(ctx, base);
  else if constexpr (I == kIndex_G16R16F) EncodeHalfPerPixel<2, 4>(ctx, base);
  else if constexpr (I == kIndex_A16B16G16R16F) EncodeA16B16G16R16F(ctx, base);
  else if constexpr (I == kIndex_R32F) EncodeFloat<1>(ctx, base);
  else if constexpr (I == kIndex_G32R32F) EncodeFloat<2>(ctx, base);
  else if constexpr (I == kIndex_A32B32G32R32F) EncodeA32B32G32R32F(ctx, base);
  else EncodeRow(kEncoders[I], ctx, base);
}


// --- Shared helpers -------------------------------------------------------------------------------

// 821B61E0: adds the error diffusion buffer's row (left there by the row above) into the encoder's
// floats, then clears the buffer for this row's errors. Returns the buffer, as memset does.
void AddDiffusion(PPCContext& ctx, u8* base) {
  const Codec c{base, ctx.r3.u32};
  const uint32_t in = ctx.r4.u32, width = c.Width();
  for (uint32_t i = 0; i < width; ++i) {
    const uint32_t p = in + i * 16, b = c.Field(0x5C) + 0x10 + i * 16;
    StoreF32(base, p, Add(LoadF32(base, p), LoadF32(base, b)));
    for (uint32_t k = 4; k < 16; k += 4)
      StoreF32(base, p + k, Add(LoadF32(base, b + k), LoadF32(base, p + k)));
  }
  const uint32_t buffer = c.Field(0x5C);
  std::memset(base + buffer, 0, (width + 2) * 16);
  ctx.r3.u64 = buffer;
}

// 821BFED8: the standard codecs' scalar deleting destructor: base destructor (821B5818), then
// XMemFree if bit 0 of r4 says so. Returns the object.
extern "C" void sub_821B5818(PPCContext& __restrict, u8*);
void DeleteCodec(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, flags = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  Call(sub_821B5818, ctx, base, self);
  if (flags & 1) Call(sub_82223460, ctx, base, self, 0x24810000);
  ctx.r3.u64 = self;
}

extern "C" void __imp__sub_821B61E0(PPCContext& __restrict, u8*);

// --- Table of codecs ------------------------------------------------------------------------------

using GuestFnPtr = void (*)(PPCContext&, u8*);

struct CodecEntry {
  const char* format;
  uint32_t vtable;
  uint32_t bpp;
  GuestFnPtr decode_native;
  GuestFnPtr decode_original;
  GuestFnPtr encode_native;
  GuestFnPtr encode_original;
};

#define SF3_CODEC(fmt, vtable, bpp, decode, encode) \
  {#fmt, vtable, bpp, &Decode_##fmt, &__imp__##decode, &Encode<kIndex_##fmt>, &__imp__##encode},
const CodecEntry kCodecs[] = {
#include "sites/retail/d3dx_codec_sites.h"
};
#undef SF3_CODEC

// --- Mode, checking and the self-test -------------------------------------------------------------

enum class Mode { kNative, kOff, kCheck };

Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_D3DX");
    std::string_view v = value ? value : "";
    Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 d3dx] pixel codecs: {}",
                m == Mode::kOff     ? "recompiled originals (SF3_NATIVE_D3DX=off)"
                : m == Mode::kCheck ? "checking native against original (SF3_NATIVE_D3DX=check)"
                                    : "native");
    return m;
  }();
  return mode;
}

thread_local bool tls_force_original = false;  // self-test: run every hook's original
thread_local bool tls_force_native = false;    // self-test: run every hook's native version

// The mode a hook runs in: the self-test forces one side.
Mode EffectiveMode() {
  if (tls_force_original) return Mode::kOff;
  if (tls_force_native) return Mode::kNative;
  return GetMode();
}

// Runs `original` then `native` on the same input and compares the bytes in `regions`
// (address, length) afterwards. Leaves the original's result in place. Returns true if equal.
struct Region {
  uint32_t address, length;
};

bool RunBoth(GuestFnPtr original, GuestFnPtr native, PPCContext& ctx, u8* base,
             const std::vector<Region>& regions, std::string* where) {
  std::vector<std::vector<u8>> before, after;
  for (const Region& r : regions) before.emplace_back(base + r.address, base + r.address + r.length);
  const PPCContext input = ctx;
  original(ctx, base);
  const PPCContext result = ctx;
  for (const Region& r : regions) after.emplace_back(base + r.address, base + r.address + r.length);
  for (size_t i = 0; i < regions.size(); ++i)
    std::copy(before[i].begin(), before[i].end(), base + regions[i].address);
  ctx = input;
  ctx.fpscr.DisableFlushMode();
  native(ctx, base);
  bool same = true;
  for (size_t i = 0; i < regions.size() && same; ++i) {
    const u8* now = base + regions[i].address;
    for (uint32_t j = 0; j < regions[i].length; ++j) {
      if (now[j] != after[i][j]) {
        if (where)
          *where = "region " + std::to_string(i) + " byte " + std::to_string(j) + ": native " +
                   std::to_string(now[j]) + ", original " + std::to_string(after[i][j]);
        same = false;
        break;
      }
    }
  }
  for (size_t i = 0; i < regions.size(); ++i)
    std::copy(after[i].begin(), after[i].end(), base + regions[i].address);
  ctx = result;
  return same;
}

uint32_t Alloc(PPCContext& ctx, u8* base, uint32_t size) {
  Frame frame(ctx, base, 0x80);
  return uint32_t(Call(sub_822233C8, ctx, base, size, 0x24810000));
}
void Free(PPCContext& ctx, u8* base, uint32_t address) {
  Frame frame(ctx, base, 0x80);
  Call(sub_82223460, ctx, base, address, 0x24810000);
}

// Builds a codec object for every format from a live one and runs each decoder and encoder,
// original and native, on generated rows: even and odd rows, two slices, with and without the live
// object's color key and conversion flags, and the encoders with and without error diffusion.
// Decoders get random bytes and the edge bytes 00, 80, 7F, FF; encoders get random floats in
// -0.25..1.25 and the edge values 0, 1, -1 and 0.5. Logs one line per format.
void SelfTest(PPCContext& ctx, u8* base, uint32_t live) {
  constexpr uint32_t kWidth = 37, kRows = 5, kSlices = 2;
  int failures = 0;
  uint32_t seed = 0x5F3D3D;
  auto next = [&] { return seed = seed * 1664525 + 1013904223; };
  const float edges[] = {0.0f, 1.0f, -1.0f, 0.5f};
  for (const CodecEntry& e : kCodecs) {
    const uint32_t row_pitch = kWidth * e.bpp + 8, slice_pitch = row_pitch * kRows;
    const uint32_t obj = Alloc(ctx, base, 0x80);
    const uint32_t pixels = Alloc(ctx, base, slice_pitch * kSlices);
    const uint32_t floats = Alloc(ctx, base, kWidth * 16);
    const uint32_t buffer = Alloc(ctx, base, (kWidth + 2) * 16);
    if (!obj || !pixels || !floats || !buffer) {
      REXLOG_WARN("[sf3 d3dx] self-test: out of memory");
      return;
    }
    std::memcpy(base + obj, base + live, 0x80);
    Store32(base, obj, e.vtable);
    Store32(base, obj + 0x20, pixels);
    Store32(base, obj + 0x54, 0);
    Store32(base, obj + 0x60, row_pitch);
    Store32(base, obj + 0x64, slice_pitch);
    Store32(base, obj + 0x68, kWidth);
    Store32(base, obj + 0x74, kWidth * e.bpp);
    Store32(base, obj + 0x78, e.bpp);
    const uint8_t edge_bytes[] = {0x00, 0x80, 0x7F, 0xFF};
    for (uint32_t i = 0; i < slice_pitch * kSlices; ++i)
      base[pixels + i] =
          (i / row_pitch) % kRows == 1 ? edge_bytes[(i / 3) % 4] : uint8_t(next() >> 24);
    std::memset(base + buffer, 0, (kWidth + 2) * 16);
    int checked[2] = {}, bad[2] = {};
    std::string where[2];
    for (int flags = 0; flags < 4; ++flags) {
      Store32(base, obj + 0x10, flags & 1 ? Load32(base, live + 0x10) : 0);
      Store32(base, obj + 0x18, flags & 1 ? Load32(base, live + 0x18) : 0);
      Store32(base, obj + 0x5C, flags & 2 ? buffer : 0);
      for (uint32_t z = 0; z < kSlices; ++z) {
        for (uint32_t y = 0; y < kRows; ++y) {
          auto set_args = [&] {
            ctx.r3.u64 = obj;
            ctx.r4.u64 = y;
            ctx.r5.u64 = z;
            ctx.r6.u64 = floats;
          };
          if (!(flags & 2)) {  // the decoders don't use the diffusion buffer
            set_args();
            std::memset(base + floats, 0xCD, kWidth * 16);
            ++checked[0];
            if (!RunBoth(e.decode_original, e.decode_native, ctx, base, {{floats, kWidth * 16}},
                         bad[0] ? nullptr : &where[0]))
              ++bad[0];
          }
          for (uint32_t i = 0; i < kWidth * 4; ++i) {
            const float v = y == 1 ? edges[i % 4] : float(next() >> 8) / float(1 << 24) * 1.5f - 0.25f;
            StoreF32(base, floats + i * 4, v);
          }
          set_args();
          ++checked[1];
          if (!RunBoth(e.encode_original, e.encode_native, ctx, base,
                       {{pixels, slice_pitch * kSlices}, {floats, kWidth * 16},
                        {buffer, (kWidth + 2) * 16}, {obj, 0x80}},
                       bad[1] ? nullptr : &where[1]))
            ++bad[1];
        }
      }
    }
    for (int k = 0; k < 2; ++k) {
      const char* what = k ? "encode" : "decode";
      if (bad[k]) {
        ++failures;
        REXLOG_WARN("[sf3 d3dx] self-test {} {}: {} of {} rows differ (first: {})", e.format, what,
                    bad[k], checked[k], where[k]);
      } else {
        REXLOG_INFO("[sf3 d3dx] self-test {} {}: {} rows match", e.format, what, checked[k]);
      }
    }
    Free(ctx, base, buffer);
    Free(ctx, base, floats);
    Free(ctx, base, pixels);
    Free(ctx, base, obj);
  }
  REXLOG_INFO("[sf3 d3dx] self-test done: {} of {} decoders and encoders differ", failures,
              2 * std::size(kCodecs));
}

// --- Block codecs and the factory -----------------------------------------------------------------
//
// Two codec classes work on blocks instead of single pixels, so they buffer a block row as floats:
//
//   YUV 4:2:2 (formats 1828004B/4C, 1A20004B/4C; vtable 82010448, 0xB0 bytes): two pixels share a
//   U and a V byte. +0x80 holds the current macro-pixel row as float4s, +0x84..+0x8C its pixel
//   range (left rounded down to even, right up), +0x88..+0x98 the row and slice it holds, +0xA0
//   "dirty", +0xA4 "buffer allocated", +0xA8/+0xAC the bit shifts of the Y and the U/V bytes. The
//   1A20 formats convert with BT.601 studio-range YUV; the 1828 ones store the bytes as they are.
//
//   DXT (formats 1A200012/13/14, i.e. DXT1, DXT2/3, DXT4/5; vtable 82010438, 0x100 bytes): rows of
//   4x4 blocks are decoded into float buffers of 16 pixels (0x100 bytes) per block. Block
//   compression and decompression are D3DX functions outside this range, stored at +0x90 and +0x8C.
//   The encoder collects rows per block row (a 4-bit mask per entry of the table at +0xF8) and
//   compresses a block row once all four rows are in.
//
// These keep state across calls and allocate memory, so they can't be run twice on one call: the
// check mode leaves them recompiled and the self-test compares them instead (BlockSelfTest).

extern "C" void sub_821B55A0(PPCContext& __restrict, u8*);  // base codec constructor
extern "C" void sub_821B5928(PPCContext& __restrict, u8*);  // factory: color key validation

constexpr uint32_t kTag = 0x24810000;
constexpr uint32_t kYuvVtable = 0x82010448, kDxtVtable = 0x82010438;

// slw and srw: the shift count is the low 6 bits; 32 or more gives 0.
uint32_t Slw(uint32_t v, uint32_t n) { n &= 63; return n >= 32 ? 0 : v << n; }
uint32_t Srw(uint32_t v, uint32_t n) { n &= 63; return n >= 32 ? 0 : v >> n; }
float Msub(float a, float b, float c) { return float(std::fma(double(a), double(b), -double(c))); }
float Nmsub(float a, float b, float c) { return float(-std::fma(double(a), double(b), -double(c))); }

// Calls the guest function at a guest address (what a bctrl does), through the runtime's table,
// so hooked functions run their hook.
uint64_t CallAt(uint32_t address, PPCContext& ctx, u8* base, uint64_t r3, uint64_t r4 = 0,
                uint64_t r5 = 0) {
  return Call(rex::ppc::ResolveFunction(address), ctx, base, r3, r4, r5);
}

struct Obj {
  u8* base;
  uint32_t self;
  uint32_t operator[](uint32_t offset) const { return Load32(base, self + offset); }
  void Set(uint32_t offset, uint32_t v) const { Store32(base, self + offset, v); }
};

// --- YUV 4:2:2 ---

enum : uint32_t {
  kYuvLumaScale = 0x82010228,  // 255/219
  kYuvVtoR = 0x82010224, kYuvUtoG = 0x8201022C, kYuvVtoG = 0x82010230, kYuvUtoB = 0x82010234,
  kYuvRtoY = 0x82010208, kYuvBtoY = 0x8201020C, kYuvGtoY = 0x82010210,
  kYuvGtoU = 0x82010214, kYuvRtoU = 0x82010218, kYuvBtoV = 0x8201021C, kYuvGtoV = 0x82010220,
  k16 = 0x82001F34, k128 = 0x82005D30, k112 = 0x820050D8, kHalf = 0x82000E0C,
};

bool YuvConverts(int32_t fmt) { return uint32_t(fmt - 0x1A20004B) <= 1; }

// 821BE9A0: writes the buffered macro-pixel row back to the texture if it changed. Returns 0.
uint32_t YuvFlush(PPCContext& ctx, u8* base, uint32_t self) {
  (void)ctx;
  const Obj o{base, self};
  if (o[0xA0] == 0 || o[0xA4] == 0) return 0;
  uint32_t dest = o[0x64] * o[0x94] + o[0x88] * o[0x60] + o[0x84] * 2 + o[0x20];
  uint32_t buf = o[0x80];
  uint32_t x = o[0x84];
  const int32_t fmt = int32_t(o[4] & ~0x100u);
  auto px = [&](int i) { return LoadF32(base, buf + 4 * i); };
  if (fmt < 0x1828004B) {
  } else if (fmt <= 0x1828004C) {
    const float k = K(base, k255), half = K(base, kHalf);
    for (; x < o[0x8C]; x += 2, buf += 0x20, dest += 4) {
      const uint32_t a = uint32_t(TruncateToInt(Madd(px(1), k, half)));
      const uint32_t b = uint32_t(TruncateToInt(Madd(px(0), k, half)));
      Store16(base, dest, uint16_t(Slw(a, o[0xA8]) | Slw(b, o[0xAC])));
      const uint32_t c = uint32_t(TruncateToInt(Madd(px(5), k, half)));
      const uint32_t d = uint32_t(TruncateToInt(Madd(px(2), k, half)));
      Store16(base, dest + 2, uint16_t(Slw(c, o[0xA8]) | Slw(d, o[0xAC])));
    }
  } else if (YuvConverts(fmt)) {
    const float ry = K(base, kYuvRtoY), by = K(base, kYuvBtoY), gy = K(base, kYuvGtoY),
                gu = K(base, kYuvGtoU), ru = K(base, kYuvRtoU), bv = K(base, kYuvBtoV),
                gv = K(base, kYuvGtoV), k112v = K(base, k112), half = K(base, kHalf);
    auto clamp = [](int32_t v) { return v < 0 ? 0 : v > 255 ? 255 : v; };
    for (; x < o[0x8C]; x += 2, buf += 0x20, dest += 4) {
      const float r0 = px(0), g0 = px(1), b0 = px(2), r1 = px(4), g1 = px(5), b1 = px(6);
      float y1 = Mul(g1, gy);
      float u = Mul(g0, gu);
      float v = Mul(g0, gv);
      float y0 = Mul(b0, by);
      y1 = Madd(b1, by, y1);
      u = Msub(b0, k112v, u);
      v = Madd(b0, bv, v);
      y0 = Madd(r0, ry, y0);
      y1 = Madd(r1, ry, y1);
      u = Nmsub(r0, ru, u);
      v = Msub(r0, k112v, v);
      y0 = Madd(g0, gy, y0);
      auto add = [](int32_t q, uint32_t n) { return int32_t(uint32_t(q) + n); };
      const int32_t Y1 = clamp(add(TruncateToInt(Add(y1, half)), 16));
      const int32_t U = clamp(add(TruncateToInt(Add(u, half)), 128));
      const int32_t V = clamp(add(TruncateToInt(Add(v, half)), 128));
      const int32_t Y0 = clamp(add(TruncateToInt(Add(y0, half)), 16));
      Store16(base, dest, uint16_t(Slw(Y0, o[0xA8]) | Slw(U, o[0xAC])));
      Store16(base, dest + 2, uint16_t(Slw(Y1, o[0xA8]) | Slw(V, o[0xAC])));
    }
  }
  o.Set(0xA0, 0);
  return 0;
}

// 821BECC0: makes (row, slice) the buffered macro-pixel row, flushing the old one; with `load`,
// reads it from the texture. Returns an HRESULT.
uint32_t YuvLoadBlock(PPCContext& ctx, u8* base, uint32_t self, uint32_t row, uint32_t slice,
                      uint32_t load) {
  const Obj o{base, self};
  if (o[0xA4] == 0) return 0x8007000E;  // E_OUTOFMEMORY
  if (row >= o[0x88] && row < o[0x90] && slice >= o[0x94] && slice < o[0x98]) return 0;
  const uint32_t hr = YuvFlush(ctx, base, self);
  if (int32_t(hr) < 0) return hr;
  o.Set(0x88, row);
  o.Set(0x94, slice);
  o.Set(0x90, row + 1);
  o.Set(0x98, slice + 1);
  if (load == 0) return 0;
  uint32_t src = o[0x60] * row + o[0x64] * slice + o[0x84] * 2 + o[0x20];
  uint32_t buf = o[0x80];
  uint32_t x = o[0x84];
  const int32_t fmt = int32_t(o[4] & ~0x100u);
  auto put = [&](int i, float v) { StoreF32(base, buf + 4 * i, v); };
  if (fmt < 0x1828004B) return 0;
  if (fmt <= 0x1828004C) {
    if (x >= o[0x8C]) return 0;
    const float k = K(base, kInv255), one = K(base, kOne);
    do {
      const uint32_t ys = o[0xA8] & 0xFFFF, cs = o[0xAC] & 0xFFFF;
      const uint32_t h0 = Load16(base, src), h1 = Load16(base, src + 2);
      x += 2;
      put(3, one);
      put(7, one);
      const float c0 = Scaled(Srw(h0, cs) & 0xFF, k), c1 = Scaled(Srw(h1, cs) & 0xFF, k);
      put(0, c0);
      put(4, c0);
      put(2, c1);
      put(6, c1);
      put(5, Scaled(Srw(h1, ys) & 0xFF, k));
      put(1, Scaled(Srw(h0, ys) & 0xFF, k));
      buf += 0x20;
      src += 4;
    } while (x < o[0x8C]);
    return 0;
  }
  if (!YuvConverts(fmt) || x >= o[0x8C]) return 0;
  const float zero = K(base, kZero), one = K(base, kOne), ub = K(base, kYuvUtoB),
              vg = K(base, kYuvVtoG), ug = K(base, kYuvUtoG), ys = K(base, kYuvLumaScale),
              vr = K(base, kYuvVtoR), c128 = K(base, k128), c16 = K(base, k16);
  auto clamp = [&](float v) { return v < zero ? zero : v > one ? one : v; };
  do {
    const uint32_t h0 = Load16(base, src), h1 = Load16(base, src + 2);
    const uint32_t s0 = __builtin_bswap16(uint16_t(h0)), s1 = __builtin_bswap16(uint16_t(h1));
    const uint32_t yshift = o[0xA8] & 0xFFFF, cshift = o[0xAC] & 0xFFFF;
    put(3, one);
    const float y0 = Sub(ToFloat(Srw(s0, yshift) & 0xFF), c16);
    const float u = Sub(ToFloat(Srw(s0, cshift) & 0xFF), c128);
    const float v = Sub(ToFloat(Srw(s1, cshift) & 0xFF), c128);
    const float y1 = Sub(ToFloat(Srw(s1, yshift) & 0xFF), c16);
    const float l0 = Mul(y0, ys), ugv = Mul(u, ug), vrv = Mul(v, vr), ubv = Mul(u, ub),
                vgv = Mul(v, vg);
    put(0, clamp(Add(l0, vrv)));
    put(1, clamp(Sub(Sub(l0, ugv), vgv)));
    put(2, clamp(Add(ubv, l0)));
    const float l1 = Mul(y1, ys);
    put(7, one);
    put(4, clamp(Add(l1, vrv)));
    put(5, clamp(Sub(Sub(l1, ugv), vgv)));
    put(6, clamp(Add(l1, ubv)));
    x += 2;
    buf += 0x20;
    src += 4;
  } while (x < o[0x8C]);
  return 0;
}

// 821BE8B8: YUV codec constructor (this, desc). Returns this.
void YuvConstruct(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, desc = ctx.r4.u32;
  const Obj o{base, self};
  Frame frame(ctx, base, 0x70);
  Call(sub_821B55A0, ctx, base, self, desc, 0, 1);
  o.Set(0x88, 0);
  o.Set(0, kYuvVtable);
  const uint32_t right = (o[0x44] + 1) & ~1u;
  o.Set(0x94, 0);
  o.Set(0x90, 0);
  o.Set(0x8C, right);
  o.Set(0x98, 0);
  o.Set(0xA0, 0);
  o.Set(0xA4, 1);
  const uint32_t left = o[0x3C] & ~1u;
  o.Set(0x84, left);
  o.Set(0x9C, right - left);
  const uint32_t buf = uint32_t(Call(sub_822233C8, ctx, base, (right - left) * 16, kTag));
  o.Set(0x80, buf);
  if (buf == 0) o.Set(0xA4, 0);
  const uint32_t fmt = Load32(base, desc + 4) & ~0x100u;
  if (fmt == 0x1828004B || fmt == 0x1A20004B) {
    o.Set(0xA8, 0);
    o.Set(0xAC, 8);
  } else if (fmt == 0x1828004C || fmt == 0x1A20004C) {
    o.Set(0xAC, 0);
    o.Set(0xA8, 8);
  }
  ctx.r3.u64 = self;
}

// 821BFE30: YUV codec destructor body: flush, free the row buffer, base destructor.
void YuvDestroy(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const Obj o{base, self};
  Frame frame(ctx, base, 0x60);
  o.Set(0, kYuvVtable);
  YuvFlush(ctx, base, self);
  if (o[0x80] != 0) Call(sub_82223460, ctx, base, o[0x80], kTag);
  Call(sub_821B5818, ctx, base, self);
}

// 821BF1C0: YUV decode (this, row, slice, out).
void YuvDecode(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, out = ctx.r6.u32;
  const Obj o{base, self};
  Frame frame(ctx, base, 0x70);
  const uint32_t hr = YuvLoadBlock(ctx, base, self, o[0x40] + ctx.r4.u32, o[0x4C] + ctx.r5.u32, 1);
  ctx.r3.u64 = int64_t(int32_t(hr));
  if (int32_t(hr) < 0) return;
  std::memmove(base + out, base + o[0x80] + (o[0x3C] - o[0x84]) * 16, o[0x68] * 16);
  ctx.r3.u64 = out;
  if (int32_t(o[0x18]) != 0) Call(sub_821B5B88, ctx, base, self, out);
  if (int32_t(o[0x10]) != 0) Call(sub_821B5F60, ctx, base, self, out);
}

// 821BF100: YUV encode (this, row, slice, floats).
void YuvEncode(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, row = ctx.r4.u32, slice = ctx.r5.u32;
  const Obj o{base, self};
  const uint32_t in = PrepareFloats(ctx, base, self, ctx.r6.u32, true);
  const uint32_t load = o[0x68] != o[0x9C] ? 1 : 0;
  const uint32_t hr = YuvLoadBlock(ctx, base, self, o[0x40] + row, o[0x4C] + slice, load);
  ctx.r3.u64 = int64_t(int32_t(hr));
  if (int32_t(hr) < 0) return;
  const uint32_t dest = o[0x80] + (o[0x3C] - o[0x84]) * 16;
  std::memmove(base + dest, base + in, o[0x68] * 16);
  ctx.r3.u64 = dest;
  o.Set(0xA0, 1);
}

// --- DXT ---

// 821BF270: DXT codec constructor (this, desc). Returns this.
void DxtConstruct(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, desc = ctx.r4.u32;
  const Obj o{base, self};
  {
    Frame frame(ctx, base, 0x70);
    Call(sub_821B55A0, ctx, base, self, desc, 0, 1);
  }
  o.Set(0, kDxtVtable);
  switch ((o[4] & ~0x1C0u) - 0x1A200012) {
    case 0: o.Set(0x88, 8); o.Set(0x90, 0x821C9AC0); o.Set(0x8C, 0x821C94D8); break;    // DXT1
    case 1: o.Set(0x88, 16); o.Set(0x90, 0x821CA518); o.Set(0x8C, 0x821CA4E8); break;   // DXT2/3
    case 2: o.Set(0x88, 16); o.Set(0x90, 0x821CA530); o.Set(0x8C, 0x821CA500); break;   // DXT4/5
    default: break;
  }
  std::memmove(base + self + 0x94, base + desc + 0x10, 0x18);
  const uint32_t left = o[0x3C] & ~3u, right = (o[0x44] + 3) & ~3u;
  const uint32_t top = o[0x40] & ~3u, bottom = (o[0x48] + 3) & ~3u;
  o.Set(0xE8, 0xFFFFFFFF);
  o.Set(0xEC, 0xFFFFFFFF);
  o.Set(0xC4, left);
  o.Set(0xF0, 0);
  o.Set(0xF4, 0);
  o.Set(0xF8, 0);
  o.Set(0xD0, bottom);
  o.Set(0xCC, right);
  o.Set(0xC8, top);
  o.Set(0xDC, (right - left) >> 2);
  o.Set(0xE0, (bottom - top) >> 2);
  o.Set(0xD4, o[0x4C]);
  o.Set(0xE4, o[0x50] - o[0x4C]);
  o.Set(0xD8, o[0x50]);
  o.Set(0xB4, (o[0x9C] + 3) & ~3u);
  o.Set(0xAC, o[0x94] & ~3u);
  o.Set(0xB0, o[0x98] & ~3u);
  o.Set(0xBC, o[0xA4]);
  o.Set(0xB8, (o[0xA0] + 3) & ~3u);
  o.Set(0xC0, o[0xA8]);
  o.Set(0xFC, Load32(base, desc + 0x40));
  ctx.r3.u64 = self;
}

// 821BF4B8 (vtable slot 3): rounds the color key to DXT's 5:6:5 and alpha precision, so that
// decoded pixels can be compared against it. +0x80 alpha scale, +0x84 its inverse.
void DxtRoundColorKey(PPCContext& ctx, u8* base) {
  const Obj o{base, ctx.r3.u32};
  const float ascale = K(base, (o[4] & ~0x1C0u) == 0x1A200013 ? k15 : k255);
  const float half = K(base, kHalf);
  StoreF32(base, o.self + 0x80, ascale);
  const int32_t a = TruncateToInt(Madd(LoadF32(base, o.self + 0x30), ascale, half));
  const int32_t g = TruncateToInt(Madd(LoadF32(base, o.self + 0x28), K(base, k63), half));
  const float inverse = float(double(K(base, kOne)) / double(ascale));
  const int32_t r = TruncateToInt(Madd(LoadF32(base, o.self + 0x24), K(base, k31), half));
  StoreF32(base, o.self + 0x84, inverse);
  const int32_t b = TruncateToInt(Madd(LoadF32(base, o.self + 0x2C), K(base, k31), half));
  StoreF32(base, o.self + 0x24, Mul(ToFloat(r), K(base, kInv31)));
  StoreF32(base, o.self + 0x28, Mul(ToFloat(g), K(base, kInv63)));
  StoreF32(base, o.self + 0x2C, Mul(ToFloat(b), K(base, kInv31)));
  StoreF32(base, o.self + 0x30, Mul(ToFloat(a), inverse));
}

// Float index of pixel x of block row `row` in a block row buffer (16 pixels per block).
uint32_t BlockPixel(uint32_t x, uint32_t row) { return ((((x & ~3u) | row) << 2) & ~3u) | (x & 3); }

// 821BFB60: DXT decode (this, row, slice, out).
void DxtDecode(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const Obj o{base, self};
  const uint32_t y = o[0x40] + ctx.r4.u32, z = o[0x4C] + ctx.r5.u32;
  uint32_t out = ctx.r6.u32;
  Frame frame(ctx, base, 0xC0);
  if (o[0xF0] == 0) {
    const uint32_t buf = uint32_t(Call(sub_822233C8, ctx, base, o[0xDC] << 8, kTag));
    o.Set(0xF0, buf);
    if (buf == 0) return;
  }
  const uint32_t block_y = y & ~3u;
  if (block_y != o[0xE8] || z != o[0xEC]) {
    uint32_t dst = o[0xF0];
    o.Set(0xE8, block_y);
    uint32_t src = (block_y >> 2) * o[0x60] + (o[0xC4] >> 2) * o[0x88];
    o.Set(0xEC, z);
    src += o[0x64] * z + o[0x20];
    for (uint32_t bx = o[0xC4]; bx < o[0xCC]; bx += 4, src += o[0x88], dst += 0x100)
      CallAt(o[0x8C], ctx, base, dst, src);
  }
  const uint32_t first = o[0x3C] - o[0xC4], end = o[0x68] + first, row = (y - o[0xC8]) & 3;
  for (uint32_t x = first; x < end; ++x, out += 16)
    std::memmove(base + out, base + o[0xF0] + BlockPixel(x, row) * 16, 16);
  ctx.r3.u64 = out;
  const uint32_t start = out - o[0x68] * 16;
  if (int32_t(o[0x18]) != 0) {
    const float zero = K(base, kZero), half = K(base, kHalf), c31 = K(base, k31),
                c63 = K(base, k63), i31 = K(base, kInv31), i63 = K(base, kInv63);
    for (uint32_t p = start; p < out; p += 16) {
      const int32_t r = TruncateToInt(Madd(LoadF32(base, p), c31, half));
      const int32_t b = TruncateToInt(Madd(LoadF32(base, p + 8), c31, half));
      const int32_t a = TruncateToInt(Madd(LoadF32(base, p + 12), LoadF32(base, self + 0x80), half));
      const int32_t g = TruncateToInt(Madd(LoadF32(base, p + 4), c63, half));
      const float af = Mul(ToFloat(a), LoadF32(base, self + 0x84));
      const float rf = Mul(ToFloat(r), i31), gf = Mul(ToFloat(g), i63), bf = Mul(ToFloat(b), i31);
      if (rf == LoadF32(base, self + 0x24) && gf == LoadF32(base, self + 0x28) &&
          bf == LoadF32(base, self + 0x2C) && af == LoadF32(base, self + 0x30))
        for (int k = 0; k < 4; ++k) StoreF32(base, p + 4 * k, zero);
    }
  }
  if (int32_t(o[0x10]) != 0) Call(sub_821B5F60, ctx, base, self, start);
}

// 821BF5D8: DXT encode (this, row, slice, floats).
void DxtEncode(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const Obj o{base, self};
  const uint32_t z = o[0x4C] + ctx.r5.u32, y = ctx.r4.u32 + o[0x40];
  uint32_t in = ctx.r6.u32;
  Frame frame(ctx, base, 0xC0);
  if (o[0xF8] == 0) {
    const uint32_t size = o[0xE0] * o[0xE4] * 8;
    const uint32_t table = uint32_t(Call(sub_822233C8, ctx, base, size, kTag));
    o.Set(0xF8, table);
    if (table == 0) return;
    std::memset(base + table, 0, size);
  }
  // One entry per block row: {mask of the rows already in, block row buffer}.
  const uint32_t entry = o[0xF8] + ((z - o[0xD4]) * o[0xE0] + ((y - o[0xC8]) >> 2)) * 8;
  if (Load32(base, entry + 4) == 0) {
    const uint32_t buf = uint32_t(Call(sub_822233C8, ctx, base, o[0xDC] << 8, kTag));
    Store32(base, entry + 4, buf);
    if (buf == 0) return;
    Store32(base, entry, 0);
    o.Set(0xF4, o[0xF4] + 1);
  }
  const uint32_t block_y = y & ~3u;
  auto block_src = [&](uint32_t bx) {
    return (bx >> 2) * o[0x88] + (y >> 2) * o[0x60] + o[0x64] * z + o[0x20];
  };
  if (Load32(base, entry) == 0) {
    // First row of this block row: the rows and columns outside the box keep the texture's
    // pixels, so decode them in. (The right edge block goes to the first block's buffer, as in
    // the original.)
    bool all = (block_y < o[0x40] && o[0x40] > o[0x98]) ||
               (block_y + 4 > o[0x48] && o[0x48] < o[0xA0]);
    if (all) {
      uint32_t dst = Load32(base, entry + 4);
      uint32_t src = (y >> 2) * o[0x60] + (o[0xC4] >> 2) * o[0x88] + o[0x64] * z + o[0x20];
      for (uint32_t bx = o[0xC4]; bx < o[0xCC]; bx += 4, src += o[0x88], dst += 0x100)
        CallAt(o[0x8C], ctx, base, dst, src);
    } else {
      if (o[0xC4] < o[0x3C] && o[0x3C] > o[0x94])
        CallAt(o[0x8C], ctx, base, Load32(base, entry + 4), block_src(o[0xC4]));
      if (o[0xCC] > o[0x44] && o[0x44] < o[0x9C])
        CallAt(o[0x8C], ctx, base, Load32(base, entry + 4), block_src(o[0xCC] - 4));
    }
    for (uint32_t k = 0; k < 4; ++k) {
      const uint32_t r = k + block_y;
      if (r < o[0x40] || r >= o[0x48]) Store32(base, entry, Load32(base, entry) | (1u << k));
    }
  }
  in = PrepareFloats(ctx, base, self, in, true);
  const uint32_t first = o[0x3C] - o[0xC4], end = o[0x68] + first, row = (y - o[0xC8]) & 3;
  for (uint32_t x = first; x < end; ++x, in += 16)
    std::memmove(base + Load32(base, entry + 4) + BlockPixel(x, row) * 16, base + in, 16);
  const uint32_t mask = Load32(base, entry) | (1u << (y & 3));
  Store32(base, entry, mask);
  if (mask != 0xF) return;

  // All four rows are in: pad the blocks past the surface's right and bottom edges by repeating
  // pixels (columns 1, 2 from 0, column 3 from 1; the same for rows), then compress.
  static constexpr uint32_t kRepeat[4] = {0, 0, 0, 1};
  uint32_t buf = Load32(base, entry + 4);
  uint32_t dst = (y >> 2) * o[0x60] + (o[0xC4] >> 2) * o[0x88] + o[0x64] * z + o[0x20];
  auto copy_pixel = [&](uint32_t to, uint32_t from) {
    std::memmove(base + buf + to * 16, base + buf + from * 16, 16);
  };
  for (uint32_t bx = o[0xC4]; bx < o[0xCC]; bx += 4, dst += o[0x88], buf += 0x100) {
    const uint32_t cols = o[0x9C] - bx, rows = o[0xA0] - block_y;
    if (cols < 4 && rows != 0)
      for (uint32_t r = 0; r < 4 && r < rows; ++r)
        for (uint32_t c = cols; c < 4; ++c) copy_pixel((r << 2) | c, (r << 2) | kRepeat[c]);
    if (rows < 4)
      for (uint32_t r = rows; r < 4; ++r)
        for (uint32_t c = 0; c < 4; ++c) copy_pixel((r << 2) | c, (kRepeat[r] << 2) | c);
    const uint32_t flag = (int32_t(o[0xFC]) != 0 || o[0x5C] != 0) ? 1 : 0;
    CallAt(o[0x90], ctx, base, dst, buf, flag);
  }
  // Hand the buffer to the next block row if that one has none, else free it.
  const uint32_t next = entry + 8, table_end = o[0xF8] + o[0xE4] * o[0xE0] * 8;
  if (next < table_end && Load32(base, next) == 0 && Load32(base, entry + 0xC) == 0) {
    Store32(base, entry + 0xC, Load32(base, entry + 4));
  } else {
    Call(sub_82223460, ctx, base, Load32(base, entry + 4), kTag);
    o.Set(0xF4, o[0xF4] - 1);
  }
  Store32(base, entry + 4, 0);
}

// 821BF418: DXT codec destructor body: frees the block row buffers, the decode buffer and the
// table, then the base destructor.
void DxtDestroyBody(PPCContext& ctx, u8* base, uint32_t self) {
  const Obj o{base, self};
  Frame frame(ctx, base, 0x80);
  o.Set(0, kDxtVtable);
  uint32_t p = o[0xF8];
  if (o[0xF4] != 0 && p != 0)
    for (uint32_t zz = o[0xD4]; zz < o[0xD8]; ++zz)
      for (uint32_t yy = o[0xC8]; yy < o[0xD0]; yy += 4, p += 8)
        Call(sub_82223460, ctx, base, Load32(base, p + 4), kTag);
  Call(sub_82223460, ctx, base, o[0xF0], kTag);
  Call(sub_82223460, ctx, base, o[0xF8], kTag);
  Call(sub_821B5818, ctx, base, self);
}
void DxtDestroy(PPCContext& ctx, u8* base) { DxtDestroyBody(ctx, base, ctx.r3.u32); }

// 821BFE88: DXT codec scalar deleting destructor.
void DxtDelete(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, flags = ctx.r4.u32;
  DxtDestroyBody(ctx, base, self);
  if (flags & 1) {
    Frame frame(ctx, base, 0x70);
    Call(sub_82223460, ctx, base, self, kTag);
  }
  ctx.r3.u64 = self;
}

// --- Factory ---

struct FactoryEntry {
  uint32_t format;  // format & ~0x1C0
  uint32_t vtable, bits, cls;
};
// From 821BFF28's compare tree. 82010418 (A16L16) is never created.
constexpr FactoryEntry kFactory[] = {
    {0x18280006, 0x82010238, 32, 1}, {0x28280006, 0x82010248, 32, 1},
    {0x28280004, 0x82010258, 16, 1}, {0x28280003, 0x82010268, 16, 1},
    {0x18280003, 0x82010278, 16, 1}, {0x1828000F, 0x82010288, 16, 1},
    {0x04900002, 0x82010298, 8, 1},  {0x2828000F, 0x820102A8, 16, 1},
    {0x1A200036, 0x820102B8, 32, 1}, {0x1A200006, 0x820102C8, 32, 1},
    {0x2A200006, 0x820102D8, 32, 1}, {0x2D200019, 0x820102E8, 32, 1},
    {0x18280036, 0x820102F8, 32, 1}, {0x1A20001A, 0x82010308, 64, 1},
    {0x28000002, 0x82010318, 8, 1},  {0x0800000A, 0x82010328, 16, 1},
    {0x2D20AA0A, 0x82010338, 16, 2}, {0x2A200A05, 0x82010348, 16, 2},
    {0x2A200A06, 0x82010358, 32, 2}, {0x1A20AA06, 0x82010368, 32, 3},
    {0x2D20AA19, 0x82010378, 32, 2}, {0x1A202A36, 0x82010388, 32, 2},
    {0x1A20AA1A, 0x82010398, 64, 3}, {0x1A220018, 0x820103A8, 16, 1},
    {0x28000018, 0x820103A8, 16, 1}, {0x2DA2AA1E, 0x820103B8, 16, 4},
    {0x2D22AA1F, 0x820103C8, 32, 4}, {0x1A22AA20, 0x820103D8, 64, 4},
    {0x2DA2AA24, 0x820103E8, 32, 4}, {0x2D22AA25, 0x820103F8, 64, 4},
    {0x1A22AA26, 0x82010408, 128, 4}, {0x36315220, 0x82010428, 48, 1},
    {0x1A200012, kDxtVtable, 0, 0},  {0x1A200013, kDxtVtable, 0, 0},
    {0x1A200014, kDxtVtable, 0, 0},  {0x1828000B, kYuvVtable, 0, 0},
    {0x1828000C, kYuvVtable, 0, 0},  {0x1A20000B, kYuvVtable, 0, 0},
    {0x1A20000C, kYuvVtable, 0, 0},
};

// 821BFF28: creates the codec for a surface description (r3); returns it, or 0 if the format has
// no codec or setup failed.
void CreateCodec(PPCContext& ctx, u8* base) {
  const uint32_t desc = ctx.r3.u32;
  const uint32_t fmt = Load32(base, desc + 4) & ~0x1C0u;
  const FactoryEntry* e = nullptr;
  for (const FactoryEntry& f : kFactory)
    if (f.format == fmt) e = &f;
  ctx.r3.u64 = 0;
  if (!e) return;
  Frame frame(ctx, base, 0x70);
  const uint32_t size = e->vtable == kDxtVtable ? 0x100 : e->vtable == kYuvVtable ? 0xB0 : 0x80;
  const uint32_t obj = uint32_t(Call(sub_822233C8, ctx, base, size, kTag));
  if (obj == 0) {
    ctx.r3.u64 = 0;
    return;
  }
  ctx.r3.u64 = obj;
  ctx.r4.u64 = desc;
  if (e->vtable == kYuvVtable) YuvConstruct(ctx, base);
  else if (e->vtable == kDxtVtable) DxtConstruct(ctx, base);
  else Call(sub_821B55A0, ctx, base, obj, desc, e->bits, e->cls);
  const Obj o{base, obj};
  o.Set(0, e->vtable);
  if (int32_t(o[0x1C]) != 0) {
    const uint32_t hr = uint32_t(Call(sub_821B5928, ctx, base, obj, desc));
    if (int32_t(hr) < 0) {
      CallAt(Load32(base, o[0]), ctx, base, obj, 1);  // scalar deleting destructor
      ctx.r3.u64 = 0;
      return;
    }
  }
  if (int32_t(o[0x18]) != 0) CallAt(Load32(base, o[0] + 0xC), ctx, base, obj);
  ctx.r3.u64 = obj;
}

extern "C" void __imp__sub_821BFF28(PPCContext& __restrict, u8*);

// Builds a YUV or DXT codec on a generated texture with the original functions and again with the
// native ones, runs the same decodes and encodes on both, destroys both, and compares the decoded
// floats and the final texture bytes.
void BlockSelfTest(PPCContext& ctx, u8* base) {
  constexpr uint32_t kW = 20, kH = 12;
  struct Case {
    uint32_t format, block_w, block_h, block_bytes;
  };
  const Case cases[] = {
      {0x1828004B, 2, 1, 4}, {0x1828004C, 2, 1, 4}, {0x1A20004B, 2, 1, 4}, {0x1A20004C, 2, 1, 4},
      {0x1A200052, 4, 4, 8}, {0x1A200053, 4, 4, 16}, {0x1A200054, 4, 4, 16},
  };
  struct Box {
    uint32_t left, top, right, bottom;
  };
  const Box boxes[] = {{0, 0, kW, kH}, {1, 2, kW - 3, kH - 1}, {4, 4, 8, 8}};
  const uint32_t keys[] = {0, 0xFF203040};
  int failures = 0, runs = 0;
  uint32_t seed = 0xD3D7;
  auto next = [&] { return seed = seed * 1664525 + 1013904223; };
  for (const Case& c : cases) {
    const uint32_t pitch = kW / c.block_w * c.block_bytes + 8;
    const uint32_t size = pitch * (kH / c.block_h);
    for (const Box& box : boxes) {
      for (uint32_t key : keys) {
        const uint32_t pix[2] = {Alloc(ctx, base, size), Alloc(ctx, base, size)};
        const uint32_t desc = Alloc(ctx, base, 0x50);
        const uint32_t floats = Alloc(ctx, base, kW * 16);
        const uint32_t height = box.bottom - box.top, width = box.right - box.left;
        std::vector<u8> decoded[2];
        for (uint32_t i = 0; i < size; ++i) base[pix[0] + i] = base[pix[1] + i] = uint8_t(next() >> 24);
        const uint32_t float_seed = next();
        for (int side = 0; side < 2; ++side) {
          tls_force_original = side == 0;
          tls_force_native = side == 1;
          std::memset(base + desc, 0, 0x50);
          Store32(base, desc, pix[side]);
          Store32(base, desc + 4, c.format);
          Store32(base, desc + 8, pitch);
          Store32(base, desc + 0xC, size);
          const uint32_t surface[6] = {0, 0, kW, kH, 0, 1};
          const uint32_t region[6] = {box.left, box.top, box.right, box.bottom, 0, 1};
          for (int k = 0; k < 6; ++k) {
            Store32(base, desc + 0x10 + 4 * k, surface[k]);
            Store32(base, desc + 0x28 + 4 * k, region[k]);
          }
          Store32(base, desc + 0x4C, key);
          ctx.r3.u64 = desc;
          if (side == 0) __imp__sub_821BFF28(ctx, base); else CreateCodec(ctx, base);
          const uint32_t obj = ctx.r3.u32;
          if (obj == 0) break;
          const uint32_t vt = Load32(base, obj);
          decoded[side].clear();
          for (uint32_t row = 0; row < height; ++row) {
            std::memset(base + floats, 0xCD, kW * 16);
            ctx.r6.u64 = floats;
            ctx.r3.u64 = obj; ctx.r4.u64 = row; ctx.r5.u64 = 0;
            rex::ppc::ResolveFunction(Load32(base, vt + 4))(ctx, base);
            decoded[side].insert(decoded[side].end(), base + floats, base + floats + width * 16);
          }
          uint32_t s = float_seed;
          for (uint32_t row = 0; row < height; ++row) {
            for (uint32_t i = 0; i < width * 4; ++i) {
              s = s * 1664525 + 1013904223;
              StoreF32(base, floats + i * 4, float(s >> 8) / float(1 << 24) * 1.2f - 0.1f);
            }
            ctx.r3.u64 = obj; ctx.r4.u64 = row; ctx.r5.u64 = 0; ctx.r6.u64 = floats;
            rex::ppc::ResolveFunction(Load32(base, vt + 8))(ctx, base);
          }
          CallAt(Load32(base, vt), ctx, base, obj, 1);
        }
        tls_force_original = tls_force_native = false;
        ++runs;
        std::string where;
        if (decoded[0] != decoded[1]) where = "decoded floats";
        else if (std::memcmp(base + pix[0], base + pix[1], size) != 0) where = "texture bytes";
        if (!where.empty()) {
          if (++failures <= 10)
            REXLOG_WARN("[sf3 d3dx] self-test format {:08X} box {},{}-{},{} key {:08X}: {} differ",
                        c.format, box.left, box.top, box.right, box.bottom, key, where);
        }
        Free(ctx, base, floats);
        Free(ctx, base, desc);
        Free(ctx, base, pix[1]);
        Free(ctx, base, pix[0]);
      }
    }
  }
  REXLOG_INFO("[sf3 d3dx] block codec self-test done: {} of {} runs differ", failures, runs);
}

void RunSelfTestOnce(PPCContext& ctx, u8* base, uint32_t live) {
  static std::atomic_flag tested;
  if (tested.test_and_set()) return;
  // Guest calls must run on the thread's own register file, so save and restore it around the
  // self-test rather than giving it a copy.
  const PPCContext saved = ctx;
  SelfTest(ctx, base, live);
  BlockSelfTest(ctx, base);
  ctx = saved;
}

// Check mode: run both, compare everything the call can write, keep the original's result.
template <bool kEncode>
void Check(const CodecEntry& e, PPCContext& ctx, u8* base) {
  RunSelfTestOnce(ctx, base, ctx.r3.u32);
  static std::atomic<uint64_t> calls{0}, differences{0};
  const Codec c{base, ctx.r3.u32};
  const uint32_t width = c.Width();
  std::vector<Region> regions = {{ctx.r6.u32, width * 16}, {c.self, 0x80}};
  if (kEncode) {
    regions.push_back({c.Row(ctx.r4.u32, ctx.r5.u32), width * e.bpp});
    if (c.Field(0x5C)) regions.push_back({c.Field(0x5C), (width + 2) * 16});
  }
  std::string where;
  const bool same = kEncode ? RunBoth(e.encode_original, e.encode_native, ctx, base, regions, &where)
                            : RunBoth(e.decode_original, e.decode_native, ctx, base, regions, &where);
  const char* what = kEncode ? "encode" : "decode";
  const uint64_t n = calls.fetch_add(1) + 1;
  if (!same && differences.fetch_add(1) < 10)
    REXLOG_WARN("[sf3 d3dx] {} {} differs (row {}, width {}): {}", e.format, what, ctx.r4.u32,
                width, where);
  if ((n & (n - 1)) == 0 && n >= 64)
    REXLOG_INFO("[sf3 d3dx] {}: {} calls checked, {} differ", what, n, differences.load());
}

template <size_t I, bool kEncode>
void Dispatch(PPCContext& ctx, u8* base) {
  const CodecEntry& e = kCodecs[I];
  const GuestFnPtr original = kEncode ? e.encode_original : e.decode_original;
  const GuestFnPtr native = kEncode ? e.encode_native : e.decode_native;
  switch (EffectiveMode()) {
    case Mode::kOff: return original(ctx, base);
    case Mode::kCheck: return Check<kEncode>(e, ctx, base);
    case Mode::kNative: break;
  }
  static std::atomic_flag called;
  if (!called.test_and_set())
    REXLOG_INFO("[sf3 d3dx] first call: {} {}", e.format, kEncode ? "encode" : "decode");
  // The recompiled code turns off flush-to-zero before its float math; so must the native.
  ctx.fpscr.DisableFlushMode();
  native(ctx, base);
}

}  // namespace

// 821B61E0 is checked like the codecs; the destructor frees memory, so it can't be run twice and
// has no check mode.
REX_HOOK_RAW(sub_821B61E0) {
  static std::atomic_flag called;
  switch (EffectiveMode()) {
    case Mode::kOff: return __imp__sub_821B61E0(ctx, base);
    case Mode::kCheck: {
      static std::atomic<uint64_t> differences{0};
      const Codec c{base, ctx.r3.u32};
      std::string where;
      if (!RunBoth(&__imp__sub_821B61E0, &AddDiffusion, ctx, base,
                   {{ctx.r4.u32, c.Width() * 16}, {c.Field(0x5C), (c.Width() + 2) * 16}}, &where) &&
          differences.fetch_add(1) < 10)
        REXLOG_WARN("[sf3 d3dx] diffusion step differs: {}", where);
      return;
    }
    case Mode::kNative: break;
  }
  if (!called.test_and_set()) REXLOG_INFO("[sf3 d3dx] first call: diffusion step");
  ctx.fpscr.DisableFlushMode();
  AddDiffusion(ctx, base);
}

extern "C" void __imp__sub_821BFED8(PPCContext& __restrict, u8*);
REX_HOOK_RAW(sub_821BFED8) {
  if (EffectiveMode() == Mode::kOff) return __imp__sub_821BFED8(ctx, base);
  static std::atomic_flag called;
  if (!called.test_and_set()) REXLOG_INFO("[sf3 d3dx] first call: codec destructor");
  DeleteCodec(ctx, base);
}

// The block codecs keep state between calls, so check mode runs their originals (the self-test
// compares them); otherwise they run native.
#define SF3_BLOCK_HOOK(sub, native, label)                                    \
  extern "C" void __imp__##sub(PPCContext& __restrict, u8*);                  \
  REX_HOOK_RAW(sub) {                                                         \
    const Mode mode = EffectiveMode();                                        \
    if (mode != Mode::kNative) return __imp__##sub(ctx, base);                \
    static std::atomic_flag called;                                           \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 d3dx] first call: " label); \
    ctx.fpscr.DisableFlushMode();                                             \
    native(ctx, base);                                                        \
  }

SF3_BLOCK_HOOK(sub_821BE8B8, YuvConstruct, "YUV constructor")
SF3_BLOCK_HOOK(sub_821BE9A0, [](PPCContext& c, u8* b) { c.r3.u64 = YuvFlush(c, b, c.r3.u32); },
               "YUV flush")
SF3_BLOCK_HOOK(sub_821BECC0, [](PPCContext& c, u8* b) {
  c.r3.u64 = int64_t(int32_t(YuvLoadBlock(c, b, c.r3.u32, c.r4.u32, c.r5.u32, c.r6.u32)));
}, "YUV load block")
SF3_BLOCK_HOOK(sub_821BF100, YuvEncode, "YUV encode")
SF3_BLOCK_HOOK(sub_821BF1C0, YuvDecode, "YUV decode")
SF3_BLOCK_HOOK(sub_821BFE30, YuvDestroy, "YUV destructor")
SF3_BLOCK_HOOK(sub_821BF270, DxtConstruct, "DXT constructor")
SF3_BLOCK_HOOK(sub_821BF418, DxtDestroy, "DXT destructor")
SF3_BLOCK_HOOK(sub_821BFE88, DxtDelete, "DXT deleting destructor")
SF3_BLOCK_HOOK(sub_821BF4B8, DxtRoundColorKey, "DXT color key")
SF3_BLOCK_HOOK(sub_821BFB60, DxtDecode, "DXT decode")
SF3_BLOCK_HOOK(sub_821BF5D8, DxtEncode, "DXT encode")
#undef SF3_BLOCK_HOOK

// The factory in check mode: the original makes the codec the game gets; the native one makes a
// second from the same description, which is compared (minus its allocated pointers) and deleted.
REX_HOOK_RAW(sub_821BFF28) {
  const Mode mode = EffectiveMode();
  if (mode == Mode::kOff) return __imp__sub_821BFF28(ctx, base);
  if (mode == Mode::kNative) {
    static std::atomic_flag called;
    if (!called.test_and_set()) REXLOG_INFO("[sf3 d3dx] first call: create codec");
    ctx.fpscr.DisableFlushMode();
    return CreateCodec(ctx, base);
  }
  const uint32_t desc = ctx.r3.u32;
  __imp__sub_821BFF28(ctx, base);
  const PPCContext result = ctx;
  const uint32_t original = ctx.r3.u32;
  if (original != 0) RunSelfTestOnce(ctx, base, original);
  ctx.r3.u64 = desc;
  ctx.fpscr.DisableFlushMode();
  tls_force_native = true;
  CreateCodec(ctx, base);
  tls_force_native = false;
  const uint32_t mine = ctx.r3.u32;
  static std::atomic<uint64_t> calls{0}, differences{0};
  std::string where;
  if ((original == 0) != (mine == 0)) {
    where = "one returned no codec";
  } else if (original != 0) {
    const uint32_t vt = Load32(base, original);
    const uint32_t size = vt == kDxtVtable ? 0x100 : vt == kYuvVtable ? 0xB0 : 0x80;
    for (uint32_t i = 0; i < size; i += 4) {
      if (i == 0x5C || (vt == kYuvVtable && i == 0x80)) continue;  // allocated buffers
      if (i == 0x7C) continue;  // never written by any constructor
      // Without a color key the base constructor leaves its floats (+0x24..+0x30) unset,
      // and the DXT codec's alpha scale (+0x80, +0x84) is set only along with a color key.
      if (Load32(base, original + 0x18) == 0 &&
          ((i >= 0x24 && i <= 0x30) || (vt == kDxtVtable && (i == 0x80 || i == 0x84))))
        continue;
      if (Load32(base, original + i) != Load32(base, mine + i))
        where += (where.empty() ? "fields +" : " +") + std::to_string(i);
    }
  }
  if (mine != 0) {
    tls_force_native = true;
    CallAt(Load32(base, Load32(base, mine)), ctx, base, mine, 1);
    tls_force_native = false;
  }
  if (original != 0) {
    static std::mutex seen_mutex;
    static std::vector<uint32_t> seen;
    std::lock_guard lock(seen_mutex);
    const uint32_t fmt = Load32(base, desc + 4);
    if (std::find(seen.begin(), seen.end(), fmt) == seen.end()) {
      seen.push_back(fmt);
      REXLOG_INFO("[sf3 d3dx] create codec: first codec for format {:08X} (vtable {:08X})", fmt,
                  Load32(base, original));
    }
  }
  const uint64_t n = calls.fetch_add(1) + 1;
  if (!where.empty() && differences.fetch_add(1) < 50)
    REXLOG_WARN("[sf3 d3dx] create codec differs for format {:08X}: {}", Load32(base, desc + 4),
                where);
  if ((n & (n - 1)) == 0)
    REXLOG_INFO("[sf3 d3dx] create codec: {} calls checked, {} differ", n, differences.load());
  ctx = result;
}

#define SF3_CODEC(fmt, vtable, bpp, decode, encode) \
  REX_HOOK_RAW(decode) { Dispatch<kIndex_##fmt, false>(ctx, base); } \
  REX_HOOK_RAW(encode) { Dispatch<kIndex_##fmt, true>(ctx, base); }
#include "sites/retail/d3dx_codec_sites.h"
#undef SF3_CODEC

#endif  // SF3_RETAIL
