# Battle controls and movement: quality-of-life ideas

A list of ideas to choose from, for Spectral Force 3 [North America] (AT-2003, 415407D3), retail build.
Nothing here is implemented. Addresses are retail. Function names marked "probable" were added to
`labels/retail_labels.tsv` while researching this (2026-12-21).

Sizes: **small** = one or two hooks, about a day with testing. **Medium** = several hooks plus native
code and a play-test. **Large** = a new subsystem (picking, drawing, saving state) or code the
project has not touched yet.

## 1. How SF3 moves a unit today

Seen in a real battle (POW Rescue, the first mission of a loaded game, `--apu.mute=true`) and read in
the generated code.

**What the player does.** On a unit's turn the move wheel shows A Confirm, B Cursor, Y Back, LB Special,
RB BF, and the move range is highlighted. You steer the unit yourself with the stick or d-pad, one
tile per press: a press in a new direction only turns the unit, and the next press steps. A step is
refused if the tile is out of range or is held by another unit. Allies block like walls: walking
into one just turns you to face it. The AP bar goes down as you walk away and fills again when you
walk back, so it follows the tile, not the steps walked. Y Back returns the unit to where it started.
A Confirm opens the action wheel (End, Back, Alert, Special, Teamwork, attacks), which shows the
attack range and each skill's AP cost. Its B Back undoes the move. B Cursor opens a free cursor that
can roam the whole map. It shows the turn order (this turn and the next) and a unit's status, but
A does nothing there: you cannot pick a destination with it.

**The movement grid** (`src/hooks/sf3_movegrid.cpp`, the grid at `[[825E1FC4]+24]`; 8-byte cells
have flags 0x80 reachable and 0x20 taken; 4-byte cells have +0 cost and +1 extra cost). For the
moving unit, `AgentMove_Start` (820F4888) calls:

1. `MoveGrid_MarkEnemies` (820F9BE0). Clears the grid and marks every unit **not allied** with the
   mover as taken. Then it adds **zone-of-control** cost to the free, level, walkable tiles next to
   each enemy: +2 for a slow melee enemy (base move 4 or less, attack range 1), else +1, and one less
   if the enemy is down. A second enemy next to the same tile adds 1 more.
2. `MoveGrid_SetupRange` (820F9F28):
   - Marks the tiles in range: Manhattan distance up to the move, walkable, not taken. So enemies
     are excluded, but **allies are not**.
   - Spreads path costs with `MoveGrid_SpreadRange` (820F8BB8): 1 a step, plus the height climbed,
     plus the zone-of-control cost, kept below move + 2.
   - Then marks **every other unit's tile as taken, allies included** (the loop at 820FA248..820FA2B4).
   - Spreads the reachable flag from the start with `MoveGrid_SpreadReach` (820F8F08). It goes only
     through free tiles, and never into or past a taken one.

The live grid in that battle showed exactly this. The three allies around Begina had a cost of 2
but no reachable flag. The enemies had no cost at all. The +1 to +4 zone-of-control costs sat
next to enemies.

**The quirk that matters for idea A.** The cost map already goes through allies, but the reachable
flag does not, and `SpreadReach` does not check cost. So a tile behind an ally can be shown in range
with its through-the-ally cost (3 in the live grid) even though walking round takes more steps (6,
with a move of 5). The AP bar follows the cost. In effect the game already prices moves as if you
could pass through allies, and only the physical step stops you.

**Stepping.** `BSMove_Update` (821052B8) is the player's move state. Each frame it turns the stick
(`Input_StickDirection` 820C71C8) or d-pad (`Input_IsHeld`, indices 12 to 15) into a direction and
calls `AgentMove_Update` (820F5D58). When the unit is still, a pressed button picks a wheel slot through
`MoveSlots_Get`: 13 Confirm, 17 Back, 19 Cursor, 20, 21 and 24 for the other wheel commands.
`AgentMove_TryMove` (820F44B0) moves only if `AgentMove_IsReachableAt` (820F3FC8) finds the reachable
flag on the new tile. `AgentMove_CollectBlocks` (820F4CD8) also treats taken and too-steep tiles as
walls. **Holding button 9 makes the unit walk faster**: speed 3.0 (or 2.0) instead of 1.5 (or 1.0),
through `AgentMove_SetSpeed` (820F42B8). Which pad button index 9 is was not checked.

**The AI already walks paths.** `AiMove_WalkPath` (8210A848) takes the grid's path (`MoveGrid_FindPath`
820F9790), turns this step and the next into world positions (`Terrain_TileToWorld` 820F2530), and feeds
their difference into the same `AgentMove_Update`. Auto-pathing for the player can do the same.

`MoveRange_Show` (82101818) highlights the reachable cells (up to 500, within 14 tiles) in a colour
that depends on the unit's side. That suggests the game can already show an enemy's range, probably
when the cursor is over it (not checked).

**Native now.** The grid setup for one unit (`MoveGrid_MarkEnemies`, `MoveGrid_SetupRange`,
`MoveGrid_SetupDistance`), the range highlight (`MoveRange_Show`), the step test, slide and walls
(`AgentMove_IsReachableAt`, `AgentMove_TryMove`, `AgentMove_CollectBlocks`), the tile and position
conversions and `Input_StickDirection` are readable C++ in `src/hooks/sf3_battlemove.cpp`. With
`SF3_NATIVE_BATTLEMOVE=check` every call the game makes is compared with the original. The grid
spreads and path search were already native (`sf3_movegrid.cpp`). So ideas A, B, F and G change
our own C++, not hooks around recompiled code. The states that drive a walk stay recompiled:
`BSMove_Update` 821052B8 (vtable 820034F0), the cursor state (vtable 82003660, update 82101C40),
`AgentMove_Update` 820F5D58 and the AI's walk 8210A848.

**Already in SF3, so not proposed:** the turn order (portraits at the top left during a turn, and
the Action order screen); undoing a move before Confirm (Y Back) and after it (Back on the action
wheel); a free cursor with unit status; the attack range on the action wheel; HP bars over units.

## 2. What well-liked tactics remasters added

- **Final Fantasy Tactics: The Ivalice Chronicles (2025).**
  - A battle speed-up you **hold** (R1), which also speeds up conversations. Reviewers asked for a
    toggle and a cutscene skip [RPG Site, MP1st, Corsair]. The Classic mode lacks it [MP1st].
  - A permanent turn-order bar on the left with every upcoming turn [Inverse, MP1st, RPG Site].
  - A top-down **Tactical View** to see positions and elevation. You can't give orders from it
    [Vice, Xbox Wire, RPG Site].
  - The cursor moves in 8 directions [MP1st].
  - Reachable tiles in blue, and a move can be taken back, though not a whole turn [MP1st, Inverse].
  - An attack forecast with damage, dodge and defence [Inverse].
  - Skill effects shown on hover, tile markers for measuring enemy ranges, retreat from battle,
    autosave, dialogue autoplay, and new difficulty levels [MP1st, Corsair, Xbox Wire].
  - On PC, mouse and keyboard were a "top priority" [PC Gamer]. Steam store pages disagree on
    whether mouse control is supported, and no source describes clicking a tile to move.
- **Tactics Ogre: Reborn (2022).**
  - Chariot Tarot rewinds up to 10 turns at first, more later.
  - Battle speed can be doubled with one button.
  - Faster cursor, message speed and auto-advance, and a toggle to skip skill animations
    [search summaries of Square Enix's feature page and reviews; Square Enix's own page could not
    be read].
- **Triangle Strategy (2022).**
  - Turn order on an AT bar, and an enemy's turn order when the cursor is over it.
  - An option to put the cursor on the acting unit, auto-play and skip, more camera options, and a
    faster cursor [Nintendo's demo-feedback list, Game8].
- **Fire Emblem (Engage and earlier).**
  - A button shows every tile enemies can reach (the "danger zone").
  - The Draconic Time Crystal rewinds actions: no limit on Normal, 10 a map on Hard [Prima, Fire
    Emblem Wiki, Ginx].

## 3. Ranked ideas

| # | Idea | Size | Launcher option |
|---|------|------|-----------------|
| A | Walk through allies (never stop on one) | small to medium | yes, on by default |
| B | Pick a tile with the cursor and the unit walks there | medium (pad), large (mouse) | yes |
| C | Always walk fast | small | yes |
| D | Step on the first press (no separate turn press) | **not needed**: the game already steps on the first press | no |
| E | Battle fast-forward (hold or toggle) | medium | yes |
| F | Enemy threat overlay ("danger zone") | **built** (2026-12-21) | `sf3.threat_range`, key `sf3.threat_key` (T) |
| G | Path and AP preview under the cursor | **built** (path, with B); AP needs no preview: a move costs a flat 1 | follows B |
| H | Skip or shorten skill animations | large | yes |
| I | Rewind turns / save in battle | large | not recommended now |

### A. Walk through allies (the user's idea)

**Built** (2026-12-21) in `src/hooks/sf3_battleqol.cpp`, setting `sf3.walk_through_allies`, on by
default. It follows the plan below, with two changes: the commands are greyed from `BSMove_SetWheel`
and `BSMove_Update` rather than `MoveSlots_Get`, and the highlight is left as it is (allies' tiles
show as passable). NOTES.md has the details and the play-test.


**For the player.** Your unit can walk through a tile an ally stands on, as long as it doesn't stop
there. You no longer walk round your own line. Range and AP already count paths through allies (see
the quirk above), so this makes the game do what its own numbers say.

**How.**
1. In the native `MoveGrid_SetupRange` (`sf3_battlemove.cpp`), for a player-controlled mover. Its
   loop that marks every other unit's tile as taken is where allies become walls; the steps below
   can go there, or run after it:
   - Find the allies' tiles: units with +30 = 0 that are not the mover, where `BattleUnit_IsAlly`
     (8211CCC8) is true.
   - Clear their taken flag (0x20) and keep them in a "pass only" set.
   - Run the native `SpreadReach` until nothing changes. The tiles beyond the allies, and the allies'
     own tiles, then become reachable. The step test 820F3FC8 and the walls from 820F4CD8 then let
     the unit through. Enemies stay taken and solid.
2. Stop the unit ending on an ally. Wrap `MoveSlots_Get` (820F60A0, native already). When
   `BSMove_Update` calls it (return address 821055F8) and the unit's tile is in the pass-only set,
   return no command for Confirm (13) and the other commands that act from the tile (20, 21, 24).
   Keep Back (17) and Cursor (19). Better still, also grey A on the wheel (slot +4 at
   `[[825E1FC4]+84]+1A74`) while standing on an ally, so the player sees why.
3. The highlight (`MoveRange_Show`) would include the allies' tiles. Either leave them, since they
   are passable, or filter the pass-only set out of the list it draws.

**Risks.**
- The AI uses the same grid functions: `821116B8` calls 820F9BE0 and 820F9F28 for its plans, and
  `AgentMove_Start` is also reached from AI states. Give the change only to the player's units in the
  player's move state. One way is to set a flag in a wrapper around `BSMove_Update` and
  `MoveRange_Show`, and to check the mover's side (+44). If the AI saw allies as free, it could choose
  to end on one, and two units on one tile is the worst failure here.
- Zone of control is unchanged: it comes from enemies only, and allies exert none. A tile next to an
  enemy still costs more whether you pass an ally or not.
- Animation: the unit's model passes through the ally's model. There is no step-aside, so it clips for
  a moment.
- Large units (`CharStatus_IsLarge`) were not checked. If they cover more than one tile, the
  pass-only set must cover all of them.
- Tile events (`battlemap`: "units on a listed tile") are most likely checked on Confirm, not while
  walking. This needs a test on a map with tile events.
- Not tested: whether the AP bar, which follows the tile's cost, behaves on an ally's tile (its cost is
  known, 2 in the live grid).

**Option:** "Walk through allies" in a Battle group (Game tab, or Controls), **on by default**.

### B. Pick a tile and the unit walks there (the user's idea)

**Built with the pad** (2026-12-21), setting `sf3.cursor_walk`, on by default: B for the cursor, A on
a tile. The cursor state's update is 82102010. The path costs 10 a step and 1 a turn over the
reachable tiles; it doesn't add the zone-of-control cost, which only matters for which of two paths
is taken, since the tile is already known to be in range.

**Mouse clicks built** (2026-12-21), setting `sf3.click_to_move`, on by default: a left click on a tile
in range walks there, from the move wheel or the free cursor. The camera is read from the vertex
shader matrices the model draws set (NOTES.md), not from the camera object.

**Hover highlight built** (2026-12-21), part of the same setting: the tile under the pointer is lit
white where a click would walk and red where it wouldn't, using the game's own tile highlight
layers. It goes while the cursor is on a unit, while a window is open, and after the pointer rests
4 seconds.

**Path preview built** (2026-12-21): the tiles the walk would cross are lit amber between the unit
and the hovered tile. The AP left on arrival (the rest of idea G) isn't shown yet.


**For the player.** Open the cursor (B on the move wheel, or move the mouse). Put it on a tile in
range and press A (or click). The unit walks there by the shortest path and the move wheel comes
back, with Confirm and Back as before. Any stick input or B while walking stops it where it is.

**The model: The Ivalice Chronicles on PC** (from a 15-minute review video the user supplied; frames
checked at 4:15–5:00 and 13:25–13:45):
- Move opens the blue tiles and the prompt "Select a tile and press F to move".
- A floating crystal marks the chosen tile and the hovered tile is outlined in white. The tile's height
  is shown at the top right.
- The footer lists "F/Enter Move Here", "Esc Cancel", "Z Zoom", "Height Toggle" and "Change Display".
  Shift is Tactical View and C the Combat Timeline.
- A small gold arrow is the mouse pointer, and the tile cursor follows it.
- No path line is drawn. After confirming, the unit walks its own path to the tile.
- The command menu (Move, Abilities, Wait, Status, Auto-battle) gains "Reset Move" once the unit has
  moved.
- Targeting works the same way: yellow tiles, "Select a target and press F to confirm", then a
  forecast panel with hit chance and damage.

So for SF3 the closest match is: a tile cursor that follows the mouse (or the stick), Enter or click
to walk there, and Esc or right-click to cancel. That gives F's "Move Here" in SF3's own direct-control
move state.

**How.**
1. **Choosing.** The cursor state (`[825E20C8]`, set up by 82101B30) already roams the map, and A
   does nothing there. Hook its update (a virtual function, not yet found) so that A on a reachable,
   non-pass-only tile returns to the move state with a target. Something else could also start it,
   such as the empty X slot on the move wheel.
2. **Path.** Use native Dijkstra on the live grid with the game's own costs: 1 a step, plus the height
   climbed when +1C4 is set, plus the cell's extra (zone-of-control) cost, a climb limit of +1BC, and
   only reachable tiles. With idea A on, pass-only tiles may be crossed but not ended on. Among equal
   costs, prefer fewer turns, so the walk looks like a player's and wastes no turn presses.
   `MoveGrid_FindPath` can't be reused as it is: it follows the AI's distance map from
   `MoveGrid_SetupDistance`, which is not built for the player.
3. **Walking.** Do what `AiMove_WalkPath` does. Wrap `AgentMove_Update` (820F5D58) when
   `BSMove_Update` calls it (return address 82105428). While a walk is active, replace its direction
   with the world direction from the unit's tile to the next path tile (`Terrain_TileToWorld`
   820F2530), and move on when the unit's tile changes. Because it goes in in world space, below the
   camera-relative stick code, the camera angle doesn't matter. The turn-then-step behaviour and the
   stepping stay the game's own.
4. **Mouse (large).** Clicking a tile needs a ray from the mouse through the battle camera onto the
   terrain's heights. The camera is the stage object's +2C. The native renderer also sees the view and
   projection matrices. Hover could reuse the cursor state's highlight. ReXGlue passes mouse events
   (the "mouse as right stick" setting already reads them).

**Risks.**
- It isn't confirmed that the cursor state's A press can be hooked cleanly. The cursor state's update
  needs finding first.
- Over ledges and steep steps `AgentMove_TryMove` slides along edges. Paths must use only steps the
  game's climb rule allows, or the walk stalls. Add a timeout: no tile change in about a second stops
  the walk.
- Interaction with idea A: the path may cross allies but must end on a free tile.
- The AI is not affected: only the player's move state is changed.

**Option:** "Cursor picks a destination" (on by default once tested), and "Click a tile to move" for
the mouse.

### C. Always walk fast

**Built** (2026-12-21), setting `sf3.fast_walk`, on by default: the speed button is RT (input slot
9), read as held while the player's move state runs. Walks take half the time.

**For the player.** Units walk at the fast speed without holding a button, so moving takes half the
time.

**How.** In `BSMove_Update`, make `Input_IsHeld` (820C7170) report button 9 as held, or wrap
`AgentMove_SetSpeed` (820F42B8) when the move state calls it. First, find which pad button index 9 is.

**Risks:** very low. It is the game's own speed. Walking sounds may sound quicker.

**Option:** "Fast walking", on by default.

### D. Step on the first press

**Not needed** (checked 2026-12-21). From idle, `AgentMove_Update` (820F5D58) turns any
direction into walking phase 1 on the next frame, and phase 1 (`AgentMove_Walking`, 820F5C38)
steps at once (`AgentMove_Step`). In the first battle, an 80 ms tap in a new direction turned
Begina and moved her a few pixels; a hold walks on. There is no turn-only press to remove.

**For the player.** Pressing a new direction turns **and** steps, instead of needing two presses.

**How.** In the walk's state machine (`AgentMove_Update`, states at +68), when the request comes from
the player's move state, go straight from the turn to the step. Finding the exact branch is part of
the work (820F5C38 and 820F5A98 are the stepping states).

**Risks:** unit models turning mid-step could look abrupt. Nothing changes for the AI. If idea B is
done, this matters less for long moves but still helps short ones.

**Option:** "Step on first press", on by default.

### E. Battle fast-forward

**Built for the AI's turns** (2026-12-21), setting `sf3.fast_ai_turns`, on by default. The game
already fast-forwards the AI's turns while RT is held (the user pointed this out); the setting
holds it for you on the AI's turns. Not done: fast-forwarding your own units' attack animations, or
a speed choice.

**For the player.** Hold a key (or toggle it) for 2x or 3x speed in battle, as in The Ivalice
Chronicles (hold) and Tactics Ogre: Reborn (toggle). This is mostly for enemy turns and long skill
animations.

**How.** The game's animations run on time, not frames (NOTES, frame limits), so scaling the frame
time it advances by speeds everything up together. `Engine_FrameStep` (821DE030) times each frame with
`QueryPerformanceCounter` and keeps the frame time. The next step is to find where that time reaches the
game's update (the move state gets it as f29) and multiply it there, in battle only.

**Risks:**
- Anything paced by wall-clock time rather than that frame time stays at normal speed (voice clips,
  BGM, movies). Voice lines could overlap or be cut.
- Larger time steps could make the walk overshoot a tile or skip a trigger. Test 3x carefully.
- Allow it only in battle, not in menus or movies.

**Option:** speed (1x, 2x, 3x), how (hold or toggle), and "enemy turns only".

### F. Enemy threat overlay ("danger zone")

**Built** (2026-12-21), settings `sf3.threat_range` (on) and `sf3.threat_key` (T); on a pad, Back
(keyboard Z or Tab). The stick presses are taken: the right one toggles the game's grid. On your turn (the move wheel or the free cursor), holding it
lights every tile an enemy could attack on its next turn, with a caption that says so:
- purple: a normal attack reaches it;
- pale purple: only a special attack (Ex1, Ex2) reaches it. The AI uses those only when its gauge
  allows, so they are shown apart.

For each enemy of your unit, `MoveGrid_MarkEnemies` and `MoveGrid_SetupRange` run on a private grid
(allocated with 821DD698, freed after). From each tile it can reach, the game's own range routine
(AttackRange_Tiles, 82114188, as the AI plans with it) gives the tiles each attack hits, with the
range's shape, reach and height rule. The colours are the port's own (the game uses red for an
enemy's move range and green or cyan for yours). Not counted: skills from the skill table (magic),
and units that cannot act. The first battle: 13 enemies, 175 tiles by attacks and 21 more by
specials.

**For the player.** A key shows every tile any enemy could attack next turn, like Fire Emblem's danger
zone and the tile markers in The Ivalice Chronicles.

**How.**
- For each enemy, run `MoveGrid_MarkEnemies` and `MoveGrid_SetupRange` (from the enemy's side) on a
  **private** grid. Allocate it as the movegrid self-test does, never the live one. Add the attack
  range (`BattleUnit_AttackRange`) to the reachable tiles, and merge the result.
- Draw it with the game's tile highlight (8217BFF0, the call `MoveRange_Show` uses) in red.
- Bind it to a key or the empty X slot.

**Risks:**
- Running the grid functions for another unit while the player's grid is live: keep everything on the
  private grid, and only call functions that take the grid as an argument.
- Skills with longer ranges (Ex1/Ex2 ranges) make "can attack" larger than the normal attack. Show
  normal attacks first.
- The highlight's draw list may be one at a time. If it is, the overlay replaces the move range while
  the key is held.

**Option:** the key, in Controls. The overlay itself is shown only while the key is held.

### G. Path and AP preview under the cursor

**Built in effect** (2026-12-21): the path to the hovered tile is drawn (see B, `sf3.click_to_move`).
The AP part needs no preview: a move costs a flat 1 AP however far the unit walks, and a unit can
only move before it attacks (the user, 2026-12-21), so the AP left on arrival is always the AP now
minus 1.

**For the player.** In cursor mode, hovering a tile in range draws the path the unit would take and
the AP left on arrival.

**How:** the path from idea B, drawn with the tile highlight. The AP left could be shown with
ImGui, or by finding how the game draws its AP bar.

**Risks:** small once idea B exists. Drawing text in the game's style is the harder part.

### H. Skip or shorten skill animations

**For the player.** A toggle like Tactics Ogre: Reborn's: specials and skills show only the hit.

**How.** Skill scripts (`SKILL\SKPnn`, `CAMANIM\`) are played by 82124A28 and 82126450 (still
recompiled). Skipping would mean jumping to the last state of each script, so damage, effects and
results still happen. Idea E (fast-forward) gets most of the benefit with much less risk.

**Risks:** high. Results may be applied by events inside the scripts, so a skip could lose damage or
leave a unit frozen.

### I. Rewind turns or save in battle

**For the player.** Tactics Ogre: Reborn's Chariot Tarot and Fire Emblem's crystal rewind turns.

**Why not now.** It needs the whole battle's state saved and restored (units, grid, AI, effects,
models, GPU resources). The game already lets you undo a move before acting, which covers the common
case. Revisit only if the battle state becomes well enough understood.

### More ideas seen in The Ivalice Chronicles on PC (from the user's video)

These come from frames of the review video. None has been researched in SF3's code yet, so the sizes
are guesses. "ImGui overlay" means drawn by our menu layer over the game. Where it has to sit on a
unit or tile, it needs the battle camera's matrices to place it (the native renderer sees them).

| # | Idea | What the video shows | SF3 today | Rough size |
|---|------|----------------------|-----------|------------|
| J | Turn number over each unit | A small number beside every unit's HP bar, matching its slot in the "Combat Timeline" down the left side | Portraits in turn order at the top left, but you must match faces to units | medium (overlay placed in 3D) |
| K | Hit and damage forecast | Before confirming an attack, a panel with each side's hit chance and the damage (e.g. "100% / 173 Damage") | The game's target panel gives the L/M/H hit chances, not the damage | **built** (2026-12-21), `sf3.damage_forecast`: see below |
| L | Tile info under the cursor | "Height" and its value at the top right for the hovered tile | Not seen | small to medium (terrain height is in the tile, `Terrain_TileAt` +1). Could also show the move cost and the AP left |
| M | Show units only ("Change Display") | One key darkens the terrain so only units, HP bars and numbers show, for crowded or hidden spots | Not seen | medium to large (needs the draw order of terrain vs units). The native renderer may make it easier |
| N | Top-down "Tactical View" | Shift switches to a bird's-eye camera to read positions and heights. Orders aren't given from it | Camera is fixed per stage as far as seen | large (camera override) |
| O | Zoom on a key | "Z Zoom" on every screen | Not checked | small to medium if the battle camera has a distance field |
| P | Charging skills in the timeline | A pending skill's name ("Cross Slash", "Thundara") appears beside the unit's slot | Not checked whether SF3 has charge-time skills | only if SF3 has delayed skills |
| Q | Tags on special units | "Objective", "Quest" and "Special" over units and in the timeline | Mission objectives are in the briefing | small to medium (overlay, from the mission's conditions in `battlemap`) |
| R | Countdown over downed units | Hearts over a fallen unit until it is lost | Not checked how SF3 handles downed units (there is a "down" state, `BattleUnit_IsDown`) | depends on the rule |
| S | Reset Move in the command menu | "Reset Move" replaces "Move" once moved | Already there: Back on the action wheel | none |
| T | Auto-battle for one unit | "Auto-battle" in each unit's menu hands it to the AI | AI exists for every side | medium to large: run the AI's decision (`8210C5D0`) for a player unit, then stop |
| U | Keyboard prompts that match the keys | The footer shows the actual keys ("F/Enter Move Here", "Esc Cancel") | The wheel shows pad buttons | small to medium: swap the button glyphs for key names when the keyboard was last used (the launcher already has controller glyphs) |
| V | View Battlefield | One key frees the camera to look round the whole map | B Cursor already roams the map | none |

### K. Damage forecast (built)

**Built** (2026-12-21), setting `sf3.damage_forecast`, on by default. While the attack wheel is up
on an enemy, a panel under the game's target panel (which already shows the L/M/H hit chances)
gives the damage of each attack, a heavy attack's critical damage and chance, a middle attack's
element extra and chance, the target's dodge chance, and "KO" when the damage reaches its HP.

**How.** The panel's pair of units is at 825E2020 (+0 attacker, +4 target), the same pair the
game's own chances come from (TargetPanel_Refresh, 820F3E40). Each battle frame (after the tile
highlight's update), if the wheel's A reads "Light", `sf3::rules::ForecastAttack` works the numbers
out from the native rules (`AttackDamage`, shared with `AttackResult`, which rolls nothing), and an
ImGui overlay draws them in the game's picture. Not shown: an ally's damage (assists), specials,
and the counter-attack.

**Checked.** In POW Rescue with battle_driver attacking at random: 10 of 10 attacks (light, middle,
heavy) dealt exactly the forecast. In an earlier run the target's hits-in-a-row count (+2B0, which
raises the damage) changed between the forecast and the hit, and the forecast follows it each frame.

## 4. Settings

Put the options in one "Battle" group (in the Game tab, or a new tab between Controls and
Achievements), saved in `sf3.toml`:

- `sf3.walk_through_allies` (built)
- `sf3.cursor_walk` (built)
- `sf3.click_to_move` (built)
- `sf3.fast_walk` (built)
- `sf3.fast_ai_turns` (built)
- `sf3.damage_forecast` (built)
- `sf3.step_on_first_press`
- `sf3.battle_speed` and `sf3.battle_speed_mode`
- `sf3.threat_range` and `sf3.threat_key` (built, idea F)
- `sf3.auto_collect_items` (built): a box broken by the player's attack gives its items as a chest
  does, instead of leaving a white orb to walk onto

All except the speed-up can change while playing: they are read when a unit's move starts.

## 5. Open questions before building

- Which pad button the game's index 9 (fast walk) is. Find it by holding each button and reading the
  walk's speed (+130).
- ~~The cursor state's update function~~: 82102010; the tile comes from the cursor object's position
  (820E3C30).
- Whether any player-side unit is AI-controlled (guests), and the flag that says so. Ideas A and B must
  leave those units alone.
- How tile events and large units behave when an ally's tile is passed through.

## Sources

- Xbox Wire, *Final Fantasy Tactics – The Ivalice Chronicles: Tips for New and Returning Players*:
  https://news.xbox.com/en-us/2025/09/29/final-fantasy-tactics-the-ivalice-chronicles-tips-for-new-and-returning-players/
- Corsair, *What's new vs the original*:
  https://www.corsair.com/explorer/gamer/gaming-pcs/final-fantasy-tactics-the-ivalice-chronicles-whats-new-vs-original/
- RPG Site review: https://www.rpgsite.net/review/18508-final-fantasy-tactics-the-ivalice-chronicles-review
- MP1st review: https://mp1st.com/reviews/final-fantasy-tactics-the-ivalice-chronicles-review-revisiting-a-classic
- Inverse preview: https://www.inverse.com/gaming/final-fantasy-tactics-preview-inverse-rpg
- Vice: https://www.vice.com/en/article/final-fantasy-tactics-remaster-adds-major-game-changing-feature-that-will-change-the-way-you-play
- PC Gamer (director interview):
  https://www.pcgamer.com/games/strategy/final-fantasy-tactics-the-ivalice-chronicles-director-is-a-big-pc-gamer-and-says-he-was-very-particular-about-making-sure-they-got-the-new-ui-just-right
- Square Enix, *What's new in Tactics Ogre: Reborn* (could not be read; facts come from search
  summaries): https://www.square-enix-games.com/news/tactics-ogre-reborn-new-features
- Nintendo, Triangle Strategy demo survey results:
  https://www.nintendo.com/en-ca/whatsnew/triangle-strategy-debut-demo-survey-results-nintendo-switch/
- Game8, Triangle Strategy settings: https://game8.co/games/Triangle-Strategy/archives/368826
- Prima Games, enemy targeting in Fire Emblem Engage:
  https://primagames.com/tips/how-to-see-enemy-targeting-in-fire-emblem-engage
- Fire Emblem Wiki, Turn rewind: https://fireemblemwiki.org/wiki/Turn_rewind
