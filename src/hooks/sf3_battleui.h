// sf3 - shared by the native battle stage and battle UI sources (src/hooks/sf3_battleui*.cpp): the
// functions they define, the ones they call, and the helpers.
#pragma once

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <limits>

#include "sf3_battleui_check.h"

#define SF3_CALLEE(address, name) extern "C" void sub_##address(PPCContext& __restrict, u8*);
#include "sites/retail/battleui_calls.h"
#undef SF3_CALLEE

namespace sf3::battleui {

using check::Env;
using check::Guest;
using check::Vec;

namespace fn {
#define SF3_CALLEE(address, name) inline constexpr Guest name{0x##address##u, sub_##address};
#include "sites/retail/battleui_calls.h"
#undef SF3_CALLEE
}  // namespace fn

#define SF3_BATTLEUI(name, symbol, result) void Native_##name(Env g);
#include "sites/retail/battleui_sites.h"
#undef SF3_BATTLEUI

// The function's stack frame, as its stwu makes it (the same size, so buffers in it have the
// original's addresses); closed at the end of the scope. Every call needs one open, except a call
// the original makes as a jump after closing its own.
class Frame : public sf3::Frame {
 public:
  Frame(const Env& g, uint32_t size) : sf3::Frame(g.ctx, g.base, size) {}
};

// fctiwz: toward zero, held to an int's range; not a number gives INT_MIN.
inline int32_t ToInt(double v) {
  if (std::isnan(v)) return std::numeric_limits<int32_t>::min();
  if (v >= 2147483647.0) return std::numeric_limits<int32_t>::max();
  if (v <= -2147483648.0) return std::numeric_limits<int32_t>::min();
  return int32_t(v);
}

// A vector register holds the sixteen bytes of guest memory in reverse order.
inline void SetVectorRegister(PPCVRegister& v, const Vec& m) {
  for (int i = 0; i < 16; ++i) v.u8[i] = m.b[15 - i];
}
inline Vec VectorRegister(const PPCVRegister& v) {
  Vec m;
  for (int i = 0; i < 16; ++i) m.b[i] = v.u8[15 - i];
  return m;
}

// A string of the game's text table by id.
inline uint32_t Text(Env g, uint32_t id) {
  return g.Call(fn::f_820C9770, g.L32(g.Call(fn::GlobalManager_Get) + 0xC0), id);
}

inline uint32_t TextDevice(Env g) { return g.L32(g.Call(fn::GlobalManager_Get) + 4); }

// One line of text at (x, y): align 0 from x on, 1 centred, 2 up to x. Scale 1, in a 5000 x 5000 box.
inline void DrawLine(Env g, uint32_t device, float x, float y, uint32_t text, uint32_t align, uint32_t colour) {
  g.Call(fn::f_821788B8, device, x, y, text, align, colour, 1.0f, 1.0f, 5000.0f, 5000.0f, 0.0f, 0.0f);
}

// Objects of the game.
inline constexpr uint32_t kBattle = 0x825E1FC4u;      // the battle object (BattleStage); +84 the battle UI
inline constexpr uint32_t kDevice = 0x825E86D8u;       // the D3D device
inline constexpr uint32_t kUiDrawer = 0x825E89E4u;     // the UI drawer (clipping, textured quads)
inline constexpr uint32_t kSounds = 0x825E2834u;

// Layout nodes, by page, layout and name.
inline constexpr uint32_t kNodeVisible = 0x25C;       // a layout node's visibility word
inline constexpr uint32_t kStrBattle = 0x8200215Cu;      // "Battle"
inline constexpr uint32_t kStrLayout2 = 0x8200248Cu;   // "0000002"
// The layout 'layout' of the page 'page' (a root node).
inline uint32_t FindLayout(Env g, uint32_t page, uint32_t layout) {
  const uint32_t pages = g.L32(g.Call(fn::GlobalManager_Get) + 0xE8);
  return g.Call(fn::f_821F64F0, g.Call(fn::f_821F5B20, pages, page), layout);
}

// A node's child by name (node vtable +14).
inline uint32_t FindChild(Env g, uint32_t node, uint32_t name) { return g.Virtual(node, 0x14, name); }

inline uint32_t Child(Env g, uint32_t node, uint32_t index) { return g.Call(fn::f_821FFCB0, node, index); }
inline void Show(Env g, uint32_t node, bool shown) { g.S32(node + kNodeVisible, shown); }

// A group of the page "Battle", layout "0000002" (the battle HUD).
inline uint32_t FindHudGroup(Env g, uint32_t name) {
  const uint32_t pages = g.L32(g.Call(fn::GlobalManager_Get) + 0xE8);
  return g.Call(fn::f_821F5A70, pages, kStrBattle, kStrLayout2, name);
}

// Numbers on a layout node.
inline constexpr uint32_t kNumberVtable = 0x82001F98u, kNumberBaseVtable = 0x82001F80u;
inline constexpr uint32_t kNumberSize = 0x1C, kNone = 0xFFFFFFFFu;
// A number node (UINumber) with nothing attached.
inline void ClearNumber(Env g, uint32_t number) {
  g.S32(number, kNumberVtable);
  for (uint32_t offset = 4; offset <= 0x10; offset += 4) g.S32(number + offset, 0);
  g.S32(number + 0x14, kNone);
  g.S32(number + 0x18, kNone);
}

// A vector of four floats in memory.
inline void PutVector(Env g, uint32_t at, float x, float y, float z, float w) {
  g.SF(at, x);
  g.SF(at + 4, y);
  g.SF(at + 8, z);
  g.SF(at + 12, w);
}

// The vector instructions take and give zero for a number too small for a normal float; the ordinary
// float instructions keep it.
inline float Flushed(float v) { return std::fpclassify(v) == FP_SUBNORMAL ? std::copysign(0.0f, v) : v; }

// a / b as the original computes it, in single precision.
inline float Ratio(int32_t a, int32_t b) { return float(double(float(double(a))) / double(float(double(b)))); }

}  // namespace sf3::battleui
