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

}  // namespace sf3::battleui
