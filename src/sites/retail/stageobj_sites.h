// sf3 - the roster queries, stage object manager and motion helpers (in 820D3030..820D4E10, stage
// objects and motions) as native C++ in the retail build. Bodies are in src/hooks/sf3_stageobj.cpp,
// which includes this with its own definition of
//   SF3_STAGE(name, symbol, result, output)
//     result: what the function returns (Int in r3, or Void)
//     output: the memory it writes, for the check (see Output in sf3_stageobj.cpp)
//   SF3_STAGE_UNREACHED(...)
//     the same for a function no test session has reached: the original runs, check mode compares
// Loading the stage's objects from ObjectSection XML (allocates), the INGAME\ models and
// animations, drawing, building the roster and the motion table (allocate) stay recompiled.

#ifndef SF3_STAGE_UNREACHED
#define SF3_STAGE_UNREACHED SF3_STAGE
#endif

// The roster (GlobalManager +AC): +10 the number of characters, entries of 0xB8 bytes at
// [this + vbase +10] (entry +0: the character's status; its +1 & 0x7F the nation).
SF3_STAGE(Roster_SetReserve, sub_820D31D8, Int, Roster)
SF3_STAGE(Roster_ListNation, sub_820D3210, Int, List)
SF3_STAGE(Roster_ListNationIds, sub_820D32A8, Int, List)
SF3_STAGE(CharStatus_IsNation11To14, sub_820D3698, Int, None)
SF3_STAGE(Nation_TierOf, sub_820D38C0, Int, None)

// Campaign updates: characters of defeated nations, wanderers joining nations with room, level-up
// tables, the nations' neighbours (from the domains they own) and conquest. Each may change any
// character status, so the check compares the whole progress block, the roster and the inventory.
SF3_STAGE(Roster_ResetAll, sub_820D3168, Void, Campaign)
SF3_STAGE(Roster_ReleaseDefeatedNations, sub_820D3378, Void, Campaign)
SF3_STAGE(Roster_AssignWanderers, sub_820D3408, Void, Campaign)
SF3_STAGE(Roster_ApplyLevelUps, sub_820D35E0, Void, Campaign)
SF3_STAGE_UNREACHED(Nations_ListNeighbours, sub_820D36C0, Void, Neighbours)
SF3_STAGE_UNREACHED(Nation_Conquer, sub_820D3840, Void, Conquest)
SF3_STAGE(Nation_ScaleByArmyValues, sub_820D3908, Int, None)

// The stage object manager (one, at 825E1808): its loaders and state.
SF3_STAGE(StageObjects_SetLoaders, sub_820D3B20, Void, Manager)
SF3_STAGE(StageObjects_Instance, sub_820D3B78, Int, None)
SF3_STAGE(StageObjects_IsLoading, sub_820D3B88, Int, None)
SF3_STAGE(StageObjects_Construct, sub_820D3F40, Void, ManagerAndInstance)
SF3_STAGE(StageObjects_Stage, sub_820D3F78, Int, None)
SF3_STAGE(StageObjects_Camera, sub_820D3F80, Int, None)

// Screen rectangles scaled by the display (825E89E4 +4) and 0.6222.
SF3_STAGE(ScreenRect_SetFrom, sub_820D4298, Void, Rect)
SF3_STAGE(ScreenRect_SetTo, sub_820D42E0, Void, Rect)

// Motion tables (8-byte entries) and table thunks.
SF3_STAGE(Motions_At, sub_820D45A8, Int, None)
SF3_STAGE(MotionSetXml_ReadEntry, sub_820D45D8, Int, MotionCursors)
SF3_STAGE(MotionTable_RecordId, sub_820D4B08, Int, None)
SF3_STAGE(MotionTable_FindById, sub_820D4B18, Int, None)
SF3_STAGE(MotionTable_Count, sub_820D4C38, Int, None)
SF3_STAGE(MotionTable_FindByIndex, sub_820D4C40, Int, None)
SF3_STAGE(MotionTable_CountThunk, sub_820D4C48, Int, None)
SF3_STAGE(MotionPlayer_SetVtable, sub_820D4C58, Void, Word0)
SF3_STAGE(MotionPlayer_Stop, sub_820D4CC8, Void, Player)

#undef SF3_STAGE_UNREACHED
