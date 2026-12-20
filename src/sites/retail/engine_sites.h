// sf3 - small functions of the developer's engine (AG, 821E0000..82206000) as native C++ in the
// retail build: the intrusive lists, UI rectangles, scene graph nodes and animation key search
// that a battle runs thousands of times a frame. Bodies are in src/hooks/sf3_engine.cpp, which
// includes this with its own definition of
//   SF3_ENGINE(name, symbol, result, output)
//     result: what the function returns (Int in r3, or Void)
//     output: the memory it writes, for the check (see Output in sf3_engine.cpp)

// An intrusive doubly linked list: the list {+0 head, +4 tail}, each node {+0 next, +4 prev}.
SF3_ENGINE(List_InsertAfter, sub_82200538, Void, List)
SF3_ENGINE(List_Remove, sub_822004C0, Int, List)

// UI rectangles: x, y, width, height at +14 (and a copy at +4 in the result).
SF3_ENGINE(UIRect_Intersect, sub_82200320, Int, Rect)

// Scene graph nodes (0xA0 bytes): +10 the world matrix (+10 = 1e10 when out of date), +50 the
// local matrix, +90 the parent, +94 the next sibling, +98 the first child.
SF3_ENGINE(SceneNode_InvalidateWorld, sub_821F07F0, Void, Subtree)
SF3_ENGINE(SceneNode_UpdateWorld, sub_821F0A98, Void, Ancestors)
SF3_ENGINE(SceneNode_SetParent, sub_821F0B38, Int, Family)

// Animation curves: +0 the keys (each a time, then +4 values), +4 the values per key, +8 the keys.
SF3_ENGINE(AnimCurve_FindKey, sub_821E90B0, Int, None)
