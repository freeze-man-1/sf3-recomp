// sf3 - moving a unit in battle: tiles and positions, the move search for one unit, the range
// highlight, and the walk's step test (in 820F2F88..820FC558 and the battle turn flow) as native C++
// in the retail build. Bodies are in src/hooks/sf3_battlemove.cpp, which includes this with its own
// definition of
//   SF3_MOVE(name, symbol, result, output)
//     result: what the function returns (Int in r3, or Void)
//     output: the memory it writes, for the check (see Output in sf3_battlemove.cpp)
// The states that drive a walk stay recompiled: the player's move state (vtable 820034F0: enter
// 82105760, update 821052B8), the cursor state (vtable 82003660: enter 82101B98, update 82101C40)
// and the AI's walk (vtable 82003020: enter 8210A7D8, update 8210A848), and the walk itself
// (AgentMove_Update 820F5D58 and its steps).

// The stage's terrain (+0 rows, +4 columns, +8/+C tile size on x/z, +10 height scale, +14/+18 the
// map's corner on x/z, 2-byte tiles from +24, 0x28 to a row) and world positions (x, y, z, w).
SF3_MOVE(Terrain_TileToWorld, sub_820F2530, Void, Vec12)
SF3_MOVE(Terrain_WorldToTile, sub_820F2D40, Int, TileInts)
SF3_MOVE(Terrain_WorldToTileFloor, sub_820F2DE8, Int, TileBytes)
SF3_MOVE(Terrain_WorldToTileTrunc, sub_820F26A0, Int, TileBytes)

// Setting the movement grid up for one unit (the grid is Load32(Load32(825E1FC4) + 0x24)).
SF3_MOVE(MoveGrid_MarkEnemies, sub_820F9BE0, Void, Grid)
SF3_MOVE(MoveGrid_SetupRange, sub_820F9F28, Void, Grid)
SF3_MOVE(MoveGrid_SetupDistance, sub_820FA400, Void, Grid)
SF3_MOVE(MoveRange_Show, sub_82101818, Void, Highlight)

// The walk (BBAgentMove): the step test, a move that slides along the range's edge, and the walls.
SF3_MOVE(AgentMove_IsReachableAt, sub_820F3FC8, Int, None)
SF3_MOVE(AgentMove_TryMove, sub_820F44B0, Int, Vec16)
SF3_MOVE(AgentMove_CollectBlocks, sub_820F4CD8, Int, Lists)

// The pad as the move state reads it.
SF3_MOVE(Input_StickDirection, sub_820C71C8, Void, Stick)
