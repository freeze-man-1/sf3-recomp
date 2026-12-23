// sf3 - the battle AI's path and target helpers (in 8210A020..821116B8, battle AI) as native C++
// in the retail build. Bodies are in src/hooks/sf3_battleai.cpp, which includes this with its own
// definition of
//   SF3_AI(name, symbol, result, output)
//     result: what the function returns (Int in r3, or Void)
//     output: the memory it writes, for the check (see Output in sf3_battleai.cpp)
// The action state machines (8210A020, 8210A348, 8210A528, 8210A848, 8210AA58, 8210AD08, 8210B0E0,
// 8210B8D8, 8210BB40, 8210C168) and the decision routine 8210C5D0 call these;
// they are in battlecombat_ai_sites.h and battlecombat_plan_sites.h.

// Positions: two floats 8 bytes apart (x, z) the same within 0.0001.
SF3_AI(Vec_SameXZ, sub_8210A750, Int, None)
SF3_AI(AiTile_IsAtPos, sub_8210B488, Int, None)

// Setting up a planned move, step or attack.
SF3_AI(AiMove_Set, sub_8210A320, Void, Object)
SF3_AI(AiMove_SetActive, sub_8210AA28, Void, Object)
SF3_AI(AiStep_Set, sub_8210AF00, Void, Object)
SF3_AI(AiPlan_MarkDone, sub_8210BEB0, Void, Object)
SF3_AI(AiPlan_Init, sub_8210C020, Void, Plan)
SF3_AI(AiTargets_Init, sub_8210B710, Void, Targets)

// What a boost point (type +4) is worth to the AI, when it is active: for moving, and for its cell.
SF3_AI(BoostPoint_MoveValue, sub_8210AFC8, Int, None)
SF3_AI(BoostPoint_CellValue, sub_8210B050, Int, None)
SF3_AI(Battle_HasFlag147E, sub_8210B6D8, Int, None)

// Along the movement grid's path: the last reachable step, the best step under a cost, the
// cheapest starting cell, and a step to move toward a tile.
SF3_AI(AiPath_LastReachable, sub_8210B340, Int, None)
SF3_AI(AiPath_BestBelow, sub_8210B3B8, Int, None)
SF3_AI(AiPath_CheapestStart, sub_8210BD80, Int, None)
SF3_AI(AiMove_ChooseStep, sub_8210B528, Int, Path)
SF3_AI(AiMove_TryTile, sub_8210B5E0, Int, TryOut)
SF3_AI(AiMove_CanReach, sub_8210BE30, Int, ReachOut)

// Targets: the best of a list, whether one can be seen, and the distances to a plan's units.
SF3_AI(AiTargets_Best, sub_8210BCA0, Int, None)
SF3_AI(AiTarget_CanSee, sub_8210BEC0, Int, None)
SF3_AI(AiPlan_DistanceSum, sub_8210C0C0, Void, Byte7)
