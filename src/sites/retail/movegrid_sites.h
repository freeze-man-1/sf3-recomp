// sf3 - the battle's movement grid (in 820F2F88..820FC558, battle map and movement) as native C++
// in the retail build. Bodies are in src/hooks/sf3_movegrid.cpp, which includes this with its own
// definition of
//   SF3_GRID(name, symbol, result, output)
//     result: what the function returns (Int in r3, or Void)
//     output: the memory it writes, for the check (see Output in sf3_movegrid.cpp)
// The functions that set a search up for a unit (820F9BE0, 820F9F28, 820FA400) stay recompiled and
// call these.

// The battle stage's terrain: 2-byte tiles (+0 flags, +1 height), 0x28 to a row.
SF3_GRID(Terrain_TileAt, sub_820F24E8, Int, None)

// Cells: 8 bytes (+0 cost, +1 tie-break, +3 flags) and 4 bytes (+0 distance, +1 extra, +2 flags).
SF3_GRID(MoveGrid_Cell8, sub_820F8A10, Int, None)
SF3_GRID(MoveGrid_Cell4, sub_820F8A58, Int, None)
SF3_GRID(MoveGrid_Cell8At, sub_820F9A90, Int, None)
SF3_GRID(MoveGrid_Cell4At, sub_820F9AE8, Int, None)
SF3_GRID(MoveGrid_Clear8, sub_820F8AA0, Void, Cells8)
SF3_GRID(MoveGrid_Clear4, sub_820F8AD0, Void, Cells4)
SF3_GRID(MoveGrid_MarkTiles, sub_820F8B38, Void, Cells8)
SF3_GRID(MoveGrid_PathNext, sub_820F8B00, Int, None)
SF3_GRID(MoveGrid_PathPrev, sub_820F8B20, Int, None)

// Searches: each pass goes over the search area once and returns whether it changed a cell; the
// callers repeat a pass until nothing changes.
SF3_GRID(MoveGrid_SpreadRange, sub_820F8BB8, Int, Cells4)
SF3_GRID(MoveGrid_SpreadReach, sub_820F8F08, Int, Cells8)
SF3_GRID(MoveGrid_SpreadDistance, sub_820F9268, Int, Cells8)
SF3_GRID(MoveGrid_SpreadBossDistance, sub_820F9538, Int, Cells8)
SF3_GRID(MoveGrid_FindPath, sub_820F9790, Int, Path)

// Small pieces of the movement code.
SF3_GRID(TilePos_Copy, sub_820F6D90, Void, Pos)
SF3_GRID(MoveSlots_Clear, sub_820F6088, Void, Slots)
SF3_GRID(MoveSlots_Get, sub_820F60A0, Int, None)
SF3_GRID(MoveSlots_Set, sub_820F60B8, Void, Slots)
