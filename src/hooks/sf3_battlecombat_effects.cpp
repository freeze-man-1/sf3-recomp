// sf3 - battle effects: units in flight, effect tasks and their lists, native (retail build). The list is
// src/sites/retail/battlecombat_effects_sites.h; hooks and check are in sf3_battlecombat.cpp.
//
// leafgen: calls only.

#ifdef SF3_RETAIL

#include <cstdint>

#include "sf3_trace.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
#undef SF3_GUEST

namespace sf3::combat {

using namespace sf3::traced;

}  // namespace sf3::combat

#endif  // SF3_RETAIL
