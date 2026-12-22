// sf3 - scene state nodes (title, world map, party select, battle) as native C++ in the retail
// build: the ones the game-state reader found (NOTES.md "Where the game is, from memory") that the
// leaf generator could not take (a loop or a counted loop). Bodies are in src/hooks/sf3_scenes.cpp,
// which includes this with its own definition of
//   SF3_SCENE(name, symbol, output)
//     output: the memory it writes, for the check (see Output in sf3_scenes.cpp)

// Party select's character list (MSOrganize, the one instance at 825E21B0): on Enter, the characters (count at
// +40, the first at +44, linked by +14) into the slots from +58, counting at +54, then the open sound.
SF3_SCENE(MSOrganize_Enter, sub_8215BD08, Organize)

// The battle's impulse node (BSImpulse, 825E20CC, entered for wheel command 0x18): clears its
// state and sets the command at +3C.
SF3_SCENE(BSImpulse_Setup, sub_82106430, Impulse)
