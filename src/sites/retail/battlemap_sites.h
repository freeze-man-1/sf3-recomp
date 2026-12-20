// sf3 - battle maps and events (82128738..8212EE40) as native C++ in the retail build. Bodies are
// in src/hooks/sf3_battlemap.cpp, which includes this with its own definition of
//   SF3_MAP(name, symbol, result, output)
//     result: what the function returns (Int in r3, or Void)
//     output: the memory it writes, for the check (see Output in sf3_battlemap.cpp)
// The rest of the area (reading MapLayoutData, placed characters, map events and conditions from
// XML, running the events, random item and dialogue tables, the overlay images) stays recompiled.

// Map layout, placed characters and the battle's lists.
SF3_MAP(Bearing_FromLetter, sub_82128738, Int, None)
SF3_MAP(Unit_OnListedTile, sub_82128B98, Int, None)
SF3_MAP(Actors_FindById, sub_82128E58, Int, None)
SF3_MAP(Actors_At, sub_82128E98, Int, None)
SF3_MAP(Actors_CountRecruits, sub_82128EC8, Int, None)
SF3_MAP(Actors_CollectShown, sub_82128F28, Int, Collect)
SF3_MAP(MapEvents_AddNation, sub_82129710, Void, NationList)
SF3_MAP(MapEvents_FindValue, sub_821297F8, Int, None)
SF3_MAP(Pairs_AnyPositive, sub_8212E7D8, Int, None)

// Screen fades: a colour (four ints 0..255) going from one value to another over a time, in steps
// played one after another.
SF3_MAP(Color4_Scale, sub_8212CF30, Void, Color)
SF3_MAP(Color4_AddClamped, sub_8212CFC8, Void, Color)
SF3_MAP(FadeStep_Color, sub_8212D0D8, Void, ColorR5)
SF3_MAP(FadeStep_Set, sub_8212D180, Void, Step)
SF3_MAP(FadeSequence_Color, sub_8212D230, Void, ColorR4)
SF3_MAP(FadeSequence_Restart, sub_8212D2B0, Void, Sequence)
SF3_MAP(FadeSequence_Advance, sub_8212D300, Void, Sequence)
SF3_MAP(Fade_IsPlaying, sub_8212D080, Int, None)
SF3_MAP(Fade_Stop, sub_8212D0B8, Void, Fade)
SF3_MAP(Fade_Init, sub_8212D368, Void, Fade)
SF3_MAP(Fade_StartFlash, sub_8212D3D8, Void, Fade)
SF3_MAP(Fade_StartPulse, sub_8212D488, Void, Fade)
SF3_MAP(Overlay_Reset, sub_8212D6F0, Void, Overlay)
SF3_MAP(Overlays_FindFree, sub_8212E6B8, Int, None)
