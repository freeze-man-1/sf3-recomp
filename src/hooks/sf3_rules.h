// sf3 - combat rules for the port's own use (retail build): the native formulas of sf3_rules.cpp.
#pragma once

#include <cstdint>

#include <rex/ppc/hook.h>

namespace sf3::rules {

// What a plain attack (1 light, 2 middle, 3 heavy, as AttackHitChance numbers them) would do to a
// target now. Nothing is rolled: the game's random numbers are left as they are.
struct AttackForecast {
  int32_t chance = 0;          // to hit, percent (100 if the attacker never misses)
  bool guarded = false;        // the target guards: the attack does nothing
  int32_t damage = 0;          // on a hit, without a critical
  int32_t critical = 0;        // chance of a critical (heavy attacks), percent
  int32_t critical_damage = 0; // on a critical
  int32_t element_chance = 0;  // middle attacks: chance of the weapon's element striking as well
  int32_t element_damage = 0;  // what that adds
  int32_t dodge = 0;           // chance the target dodges what hit, percent
};
AttackForecast ForecastAttack(PPCContext& ctx, uint8_t* base, uint32_t attacker, uint32_t target, int32_t attack);

}  // namespace sf3::rules
