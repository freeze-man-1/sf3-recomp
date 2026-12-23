// sf3 - the battle's AI, actions and effects (8210A020..8211CC58) as native C++ in the retail build.
// The code is in src/hooks/sf3_battlecombat*.cpp; sf3_battlecombat.cpp includes this list with its
// own definition of
//   SF3_COMBAT(name, symbol, result)      result: Int (in r3), Float (in f1) or Void
// Functions of these areas that are native elsewhere: battleai_sites.h (the AI's helpers),
// battlemove_sites.h (AttackRange_Tiles and its shapes) and the generated short ones.
// SF3_COMBAT_WRAPPED includes only the functions another file hooks (it calls sf3_combat_sub_X);
// SF3_COMBAT_HOOKED only the others.
#include "sites/retail/battlecombat_ai_sites.h"
#include "sites/retail/battlecombat_plan_sites.h"
#include "sites/retail/battlecombat_actions_sites.h"
#include "sites/retail/battlecombat_effects_sites.h"
