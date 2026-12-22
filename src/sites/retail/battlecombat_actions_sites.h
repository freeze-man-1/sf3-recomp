// sf3 - attacks, their hits and results, turn order and rewards (see battlecombat_sites.h). The code is in
// src/hooks/sf3_battlecombat_actions.cpp, which describes what it works on.
#ifndef SF3_COMBAT_WRAPPED

// The turn order.
SF3_COMBAT(TurnOrder_Remove, sub_82114648, Void)

// What an attack does to its targets.
SF3_COMBAT(BattleAttack_PlayDodges, sub_821150B0, Void)
SF3_COMBAT(Rules_LevelDiffScale, sub_821151C0, Float)
SF3_COMBAT(BattleAttack_RestoreSp, sub_821154E8, Void)

#endif  // SF3_COMBAT_WRAPPED
