// sf3 - the battle AI's states, targets and the tiles an attack covers (see battlecombat_sites.h). The code is in
// src/hooks/sf3_battlecombat_ai.cpp, which describes what it works on.

// Hooked by sf3_battleqol.cpp, which calls these.
#ifndef SF3_COMBAT_HOOKED
SF3_COMBAT(BSAIMove_Enter, sub_8210A7D8, Void)
SF3_COMBAT(BSAIThink_Update, sub_821116B8, Void)
#endif  // SF3_COMBAT_HOOKED

#ifndef SF3_COMBAT_WRAPPED

// The states of a unit the AI moves.
SF3_COMBAT(BSAIAct_Update, sub_8210A020, Void)
SF3_COMBAT(BSAITarget_Enter, sub_8210A348, Void)
SF3_COMBAT(BSAITarget_Update, sub_8210A528, Void)
SF3_COMBAT(BSAIMove_Update, sub_8210A848, Void)
SF3_COMBAT(BSAIWait_Update, sub_8210AA58, Void)
SF3_COMBAT(BSAIWait_ShowRange, sub_8210AD08, Void)
SF3_COMBAT(BSAIWarp_Update, sub_82111A10, Void)

// What the AI weighs up.
SF3_COMBAT(AiGrid_ThreatScores, sub_8210B0E0, Void)
SF3_COMBAT(AiTargets_AddBuffActives, sub_8210B790, Void)
SF3_COMBAT(AiTargets_ScoreActives, sub_8210B8D8, Void)
SF3_COMBAT(AiTargets_ScoreSupport, sub_8210BB40, Void)
SF3_COMBAT(AiTargets_ListVisible, sub_8210BF48, Void)
SF3_COMBAT(AiPlan_Offer, sub_8210C168, Void)

// The battle's start and the boost points on its map.
SF3_COMBAT(BSBoostPoints_Update, sub_82111C28, Void)
SF3_COMBAT(BSBattleStart_Update, sub_82111F58, Void)
SF3_COMBAT(BSConditions_Enter, sub_821121A0, Void)
SF3_COMBAT(BSConditions_Update, sub_821123B8, Void)
SF3_COMBAT(BoostPoint_IsActive, sub_82112440, Int)
SF3_COMBAT(BoostPoints_Load, sub_82112470, Int)
SF3_COMBAT(BoostPoint_At, sub_82112620, Int)
SF3_COMBAT(BoostPoints_Preload, sub_82112678, Void)
SF3_COMBAT(BoostPoints_CreateEffects, sub_82112738, Void)
SF3_COMBAT(BoostPoints_SetEffectsFlag, sub_82112828, Void)
SF3_COMBAT(BoostPoints_UpdateEffects, sub_821128C8, Void)

// The tiles an attack reaches, and those it hits.
SF3_COMBAT(AttackLine_FirstUnit, sub_82112A70, Int)
SF3_COMBAT(AttackShape_UnitAt, sub_82112BF0, Int)
SF3_COMBAT(AttackArea_LineTile, sub_82112D60, Int)
SF3_COMBAT(AttackRange_LineTile, sub_82112E60, Int)
SF3_COMBAT(AttackArea_SameHeightTile, sub_82112F60, Int)
SF3_COMBAT(AttackArea_AddTiles, sub_82113010, Void)
SF3_COMBAT(AttackRange_CrossStep, sub_82113180, Int)
SF3_COMBAT(AttackRange_GridCrossStep, sub_821132F8, Int)
SF3_COMBAT(AttackArea_Pierce2, sub_82113488, Void)
SF3_COMBAT(AttackArea_Line, sub_821136C0, Void)
SF3_COMBAT(AttackRange_LineTiles, sub_82113898, Void)
SF3_COMBAT(AttackRange_DirectionTiles, sub_82113D10, Void)
SF3_COMBAT(AttackArea_Tiles, sub_82113FD8, Void)

#endif  // SF3_COMBAT_WRAPPED
