// sf3 - battle effects: units in flight, effect tasks and their lists (see battlecombat_sites.h). The code is in
// src/hooks/sf3_battlecombat_effects.cpp, which describes what it works on.
#ifndef SF3_COMBAT_WRAPPED

// Units thrown into the air (EffectFloat) and pulled along the ground (EffectPull).
SF3_COMBAT(EffectFloat_Construct, sub_82119300, Int)
SF3_COMBAT(EffectPull_Construct, sub_8211C440, Int)
SF3_COMBAT(EffectPull_Begin, sub_8211BE58, Void)
SF3_COMBAT(EffectFloat_Fly, sub_82118E48, Void)
SF3_COMBAT(EffectPull_Move, sub_8211BF88, Void)
SF3_COMBAT(EffectFloat_Land, sub_821190E8, Void)
SF3_COMBAT(EffectPull_Settle, sub_8211C228, Void)
SF3_COMBAT(EffectFloat_Update, sub_821191C8, Void)
SF3_COMBAT(EffectPull_Update, sub_8211C308, Void)

// The timer that calls a function.
SF3_COMBAT(FxCallback_Tick, sub_8211C5B0, Int)

// A task made of tasks.
SF3_COMBAT(FxGroup_ChildrenState, sub_8211B8F8, Int)
SF3_COMBAT(FxGroup_UpdateChildren, sub_8211B960, Void)
SF3_COMBAT(FxGroup_DrawChildren, sub_8211B9C8, Void)
SF3_COMBAT(FxGroup_RequestChildren, sub_8211BA20, Int)
SF3_COMBAT(FxGroup_ApplyChildren, sub_8211BA88, Int)

// Arrays of tasks, and pools of them with a list of the free ones.
SF3_COMBAT(EffectArray_Clear, sub_8211AAA8, Void)
SF3_COMBAT(FxCallbackArray_Clear, sub_8211AB38, Void)
SF3_COMBAT(FxDelayedHitArray_Clear, sub_8211ABC8, Void)
SF3_COMBAT(FxGroupArray_Clear, sub_8211AC58, Void)
SF3_COMBAT(EffectFloatArray_Resize, sub_8211ACE8, Void)
SF3_COMBAT(EffectPullArray_Resize, sub_8211AD68, Void)
SF3_COMBAT(FxCallbackArray_Resize, sub_8211ADE8, Void)
SF3_COMBAT(FxDelayedHitArray_Resize, sub_8211AE68, Void)
SF3_COMBAT(FxGroupArray_Resize, sub_8211BB28, Void)
SF3_COMBAT(EffectFloatPool_Init, sub_8211B3B8, Void)
SF3_COMBAT(EffectPullPool_Init, sub_8211B428, Void)
SF3_COMBAT(FxCallbackPool_Init, sub_8211B498, Void)
SF3_COMBAT(FxDelayedHitPool_Init, sub_8211B508, Void)
SF3_COMBAT(FxGroupPool_Init, sub_8211BC10, Void)

// The running and the waiting group of effects.
SF3_COMBAT(FxTasks_ConstructPools, sub_8211BD00, Int)
SF3_COMBAT(FxTasks_IsMoving, sub_82119530, Int)
SF3_COMBAT(FxTasks_Add, sub_82119730, Void)
SF3_COMBAT(FxTasks_Update, sub_821195E0, Void)

// What a hit looks like.
SF3_COMBAT(BattleFx_LoadCamera, sub_82119F90, Int)
SF3_COMBAT(BattleFx_AttackCamera, sub_8211A118, Int)
SF3_COMBAT(BattleFx_ApplyHit, sub_8211A7C0, Void)
SF3_COMBAT(BattleFx_ApplyHits, sub_8211A8F0, Void)
SF3_COMBAT(BattleFx_CollisionHit, sub_8211A990, Void)
SF3_COMBAT(BattleFx_Launch, sub_8211A400, Void)
SF3_COMBAT(BattleFx_HitReaction, sub_8211A540, Void)

// Units and map objects.
SF3_COMBAT(BattleObject_StartColorFx, sub_8211C7D0, Int)
SF3_COMBAT(BattleObject_BonePosition, sub_8211CB60, Int)

// Matrices for the camera (and the renderer).
SF3_COMBAT(Matrix_InverseByValue, sub_82119B70, Int)
SF3_COMBAT(Matrix_Inverse, sub_82119D90, Void)
SF3_COMBAT(Matrix_Combine, sub_82119E10, Void)

#endif  // SF3_COMBAT_WRAPPED
