// sf3 - carrying out attacks, skills and abilities in battle, native (retail build). The list is
// src/sites/retail/battlecombat_actions_sites.h; hooks and check are in sf3_battlecombat.cpp.
//
// leafgen: calls only.

#ifdef SF3_RETAIL

#include <cstdint>

#include "sf3_trace.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820E87C8)  // the HUD's SP number (target, amount)
SF3_GUEST(sub_820E89C0)  // the HUD's "no effect" number (target, 0)
SF3_GUEST(sub_8211D7F0)  // BattleUnit_ChangeSp
SF3_GUEST(sub_8211EE08)  // BattleUnit_HasCondition
SF3_GUEST(sub_8211F520)  // BattleUnit_AvoidVoice
SF3_GUEST(sub_82120EF0)  // Motion_Reset
SF3_GUEST(sub_82176170)  // Random_Below
SF3_GUEST(sub_821761F8)  // plays a voice
#undef SF3_GUEST

namespace sf3::combat {

using namespace sf3::traced;

namespace {
// The battle (Battle_*, TurnOrder_*).
constexpr uint32_t kActor = 0x8E4, kOrderIndex = 0x8EC, kOrderCount = 0x8F0, kOrder = 0x8F4;
}  // namespace

// (battle, unit): takes every entry of the unit out of this round's order and keeps the index on
// the unit whose turn it is.
void Native_TurnOrder_Remove(PPCContext& ctx, u8* base) {
  const uint32_t battle = ctx.r3.u32, unit = ctx.r4.u32;
  int32_t count = LoadS32(base, battle + kOrderCount);
  // The round's last unit is taken out after an action that keeps its turn: the round starts over.
  const bool last = Load32(base, battle + kOrder - 4 + uint32_t(count) * 4) == unit && Load32(base, battle + 0x94) == 1;
  if (count <= 0) return;
  int32_t removed = 0;
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t slot = battle + kOrder + uint32_t(i) * 4;
    if (Load32(base, slot) == unit) {
      ++removed;
      --count;
      const int32_t index = LoadS32(base, battle + kOrderIndex);
      if (index > i) Store32(base, battle + kOrderIndex, uint32_t(index - 1));
    }
    if (removed > 0) Store32(base, slot, Load32(base, slot + uint32_t(removed) * 4));
  }
  if (removed == 0) return;
  const int32_t left = LoadS32(base, battle + kOrderCount) - removed;
  Store32(base, battle + kOrderCount, uint32_t(left));
  if (LoadS32(base, battle + kOrderIndex) >= left) Store32(base, battle + kOrderIndex, last ? 0 : uint32_t(left - 1));
  if (LoadS32(base, battle + kOrderIndex) < 0) Store32(base, battle + kOrderIndex, 0);
  if (Load32(base, battle + kActor) == unit)
    Store32(base, battle + kActor, Load32(base, battle + kOrder + Load32(base, battle + kOrderIndex) * 4));
}

void Native_BattleAttack_PlayDodges(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  for (int32_t i = 0; i < LoadS32(base, attack + 0xB0); ++i) {
    const uint32_t entry = attack + 0xC0 + uint32_t(i) * 0x50;
    if (Load32(base, entry) & 0x80000000) continue;  // it hits
    const uint32_t target = Load32(base, entry + 0x40);
    if (target == 0 || Load32(base, target + 0x40) != 1) continue;
    Call(sub_82120EF0, ctx, base, target + 0x70, 0xB);
    Call(sub_821761F8, ctx, base, Call(sub_8211F520, ctx, base, target));
    if (Call(sub_8211EE08, ctx, base, target, 6) != 0) Call(sub_820E89C0, ctx, base, target, 0);
  }
}

// (rate in f1, level a, level b): how much b's level over a's is worth: 1 + rate per level above,
// less and less below.
void Native_Rules_LevelDiffScale(PPCContext& ctx, u8* base) {
  const int32_t above = int32_t(ctx.r4.u32 - ctx.r3.u32);
  const float one = LoadF32(base, 0x82000CEC);
  if (above == 0) return RetF(ctx, one);
  if (above < 0) {
    const float below = float(int32_t(0u - uint32_t(above)));
    return RetF(ctx, one - below / (below + LoadF32(base, 0x820039B8)));
  }
  RetF(ctx, MulAdd(float(above), float(ctx.f1.f64), one));
}

// (attack, actor, target, amount, show the number): a side-1 actor earns 5 points and a random part
// of its luck.
void Native_BattleAttack_RestoreSp(PPCContext& ctx, u8* base) {
  const uint32_t attack = ctx.r3.u32, actor = ctx.r4.u32, target = ctx.r5.u32;
  const int32_t amount = ctx.r6.s32;
  const bool show = ctx.r7.u32 != 0;
  Frame f(ctx, base, 0x80);
  if (actor != 0 && Load32(base, actor + 0x44) == 1) {
    const uint32_t luck = Load32(base, actor + 0x274);
    const uint32_t roll = Call(sub_82176170, ctx, base, -1);
    Store32(base, attack + 4, Load32(base, attack + 4) + (luck ? roll % luck : roll) + 5);
  }
  Call(sub_8211D7F0, ctx, base, target, amount);
  if (show) Call(sub_820E87C8, ctx, base, target, amount);
}

}  // namespace sf3::combat

#endif  // SF3_RETAIL
