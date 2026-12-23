// sf3 - attacks, their hits and results, turn order and rewards (see battlecombat_sites.h). The code is in
// src/hooks/sf3_battlecombat_actions.cpp, which describes what it works on.

// Hooked by sf3_battleqol.cpp.
#ifndef SF3_COMBAT_HOOKED
SF3_COMBAT(BattleAttack_ApplyHit, sub_82116DB8, Void)
#endif  // SF3_COMBAT_HOOKED

#ifndef SF3_COMBAT_WRAPPED

// The turn order and turns.
SF3_COMBAT(TurnOrder_Remove, sub_82114648, Void)
SF3_COMBAT(TurnOrder_Refresh, sub_82114750, Void)
SF3_COMBAT(TurnOrder_IndexOf, sub_82114890, Int)
SF3_COMBAT(TurnOrder_NextRoundIndexOf, sub_821148C8, Int)
SF3_COMBAT(TurnOrder_Collect, sub_82115EA8, Void)
SF3_COMBAT(Battle_StartBonusTurn, sub_82116898, Void)
SF3_COMBAT(Battle_BeginActorTurn, sub_821169E0, Void)
SF3_COMBAT(Battle_EndBonusTurn, sub_82116AC8, Void)
SF3_COMBAT(Battle_ResetCombo, sub_82116B80, Void)
SF3_COMBAT(Battle_NextActor, sub_821180C0, Void)

// Morale, party and score.
SF3_COMBAT(Battle_MoraleLevel, sub_82114DD8, Int)
SF3_COMBAT(Battle_CountActiveParty, sub_82114EA0, Int)
SF3_COMBAT(Battle_RankTurnScore, sub_82115B10, Int)
SF3_COMBAT(Battle_Rank, sub_82115BD0, Int)
SF3_COMBAT(Battle_RecordStats, sub_82116738, Void)
SF3_COMBAT(Battle_ReapplyPassives, sub_82116C00, Void)
SF3_COMBAT(Battle_AddMorale, sub_82117FE8, Void)

// Before the battle.
SF3_COMBAT(Battle_ApplyDeployHpSp, sub_82115DC8, Void)
SF3_COMBAT(Battle_Setup, sub_82118408, Void)

// What can be used, and on whom.
SF3_COMBAT(TargetCandidate_Compare, sub_82114910, Int)
SF3_COMBAT(Skill_UnusableReasons, sub_82114B90, Int)
SF3_COMBAT(Battle_TargetCandidates, sub_821161C8, Void)
SF3_COMBAT(Battle_PlaceMarker, sub_82116438, Int)
SF3_COMBAT(Special_UnusableReasons, sub_821165A8, Int)

// Carrying out an attack.
SF3_COMBAT(BattleAttack_AddTarget, sub_82114F40, Void)
SF3_COMBAT(BattleAttack_PlayDodges, sub_821150B0, Void)
SF3_COMBAT(BattleAttack_Start, sub_82116C60, Void)
SF3_COMBAT(BattleAttack_DelayedHit, sub_82117238, Void)
SF3_COMBAT(EffectPattern_Restart, sub_82117F98, Void)
SF3_COMBAT(BattleAttack_Finish, sub_821181D0, Void)

// Damage, healing and defeat.
SF3_COMBAT(BattleUnit_EnvDamageScale, sub_821142F0, Float)
SF3_COMBAT(Rules_LevelDiffScale, sub_821151C0, Float)
SF3_COMBAT(BattleAttack_DealDamage, sub_82115238, Void)
SF3_COMBAT(BattleAttack_CureAilment, sub_82115428, Void)
SF3_COMBAT(BattleAttack_RestoreSp, sub_821154E8, Void)
SF3_COMBAT(BattleAttack_Heal, sub_82115590, Void)
SF3_COMBAT(BattleAttack_CheckDefeat, sub_821156C8, Int)
SF3_COMBAT(BattleAttack_CollisionDamage, sub_821172E8, Void)
SF3_COMBAT(BattleAttack_ObjectBlast, sub_82117610, Void)
SF3_COMBAT(Battle_CheckAllDefeated, sub_82117F00, Void)

// Skills.
SF3_COMBAT(BattleSkill_ApplyHit, sub_82117978, Void)
SF3_COMBAT(BattleSkill_AttributeBuff, sub_82117BC0, Void)
SF3_COMBAT(BattleSkill_Buff, sub_82117D38, Void)

// A unit pushed away.
SF3_COMBAT(Knockback_Start, sub_82118C10, Int)
SF3_COMBAT(Knockback_Launch, sub_82118C70, Void)

#endif  // SF3_COMBAT_WRAPPED
