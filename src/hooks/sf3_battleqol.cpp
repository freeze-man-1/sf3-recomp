// sf3 - battle movement options (retail build): walking through allies, and picking a tile to walk to.
//
// sf3.walk_through_allies: the player's moving unit may pass the tiles its allies stand on. The range
// setup (MoveGrid_SetupRange, sf3_battlemove.cpp) marks every other unit's tile as taken before it
// spreads the reachable flag, so allies block like walls, though the costs already go through them.
// After it, for the player's unit, the allies' tiles are freed and the reach spread again; they are
// kept in a list, and while the unit stands on one the commands that act from the tile (Confirm,
// Special, BF and the held-button command) are taken off the wheel, so it can pass but not stop.
//
// sf3.cursor_walk: in the free cursor (B on the move wheel), A on a tile the unit can reach leaves the
// cursor as B does and the unit walks there by the shortest way, as the AI's walk does it: each frame
// the move state's call to AgentMove_Update gets the world-space difference to the next tile's centre
// instead of the stick's direction. The stick or d-pad stops it. A does nothing there otherwise.
//
// Who is the player's unit: the move state's enter (82105760) records it; the AI's walk enter
// (8210A7D8) clears it, and the AI's planning (821116B8) never gets either change.
//
// The move state (vtable 820034F0): +10 the unit, +20 where it started. The cursor state (vtable
// 82003660): +14 the next step (2: back to +40), +18 the cursor, +40 the state to go back to. The UI
// (Load32(battle + 0x84)): +1A74 the command wheel (six 0x1C-byte buttons from +0x28, +4 the
// command, 0 greyed), +1FBC the cursor's panel, +1FCC non-zero while a window is open over it.

#ifdef SF3_RETAIL

#include <algorithm>
#include <array>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <queue>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_settings.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get: +0 the input
SF3_GUEST(sub_820C70E0)  // Input_IsPressed(input, button, 0)
SF3_GUEST(sub_820E3C30)  // the cursor's position
SF3_GUEST(sub_820E4FF8)  // the cursor panel (as B leaves the cursor)
SF3_GUEST(sub_820F8F08)  // MoveGrid_SpreadReach
SF3_GUEST(sub_820F9BE0)  // MoveGrid_MarkEnemies
SF3_GUEST(sub_820F9F28)  // MoveGrid_SetupRange
SF3_GUEST(sub_8211CCC8)  // BattleUnit_IsAlly
#undef SF3_GUEST
#define SF3_HOOKED(symbol)                                       \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_HOOKED(sub_82105760)  // BSMove_Enter
SF3_HOOKED(sub_821052B8)  // BSMove_Update
SF3_HOOKED(sub_82104EB0)  // BSMove_SetWheel
SF3_HOOKED(sub_8210A7D8)  // AiMove_Enter
SF3_HOOKED(sub_821116B8)  // AiPlan_Moves
SF3_HOOKED(sub_820F5D58)  // AgentMove_Update
SF3_HOOKED(sub_82102010)  // BSCursor_Update
#undef SF3_HOOKED

namespace {

using namespace sf3;

constexpr uint32_t kBattle = 0x825E1FC4, kSlots = 0x825E202C;
constexpr int kButtonA = 0;

int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
uint32_t Battle(const u8* base) { return Load32(base, kBattle); }
uint32_t Terrain(const u8* base) { return Load32(base, Battle(base) + 0x10); }
uint32_t Grid(const u8* base) { return Load32(base, Battle(base) + 0x24); }
uint32_t Ui(const u8* base) { return Load32(base, Battle(base) + 0x84); }

struct Tile {
  int32_t row, col;
  bool operator==(const Tile&) const = default;
};

uint32_t Cell8(const u8* base, uint32_t grid, Tile t) {
  const int32_t cols = LoadS32(base, grid + 8);
  if (t.col < 0 || t.col >= cols || t.row < 0 || t.row >= LoadS32(base, grid + 4)) return 0;
  return Load32(base, grid + 0xC) + (uint32_t(cols) * uint32_t(t.row) + uint32_t(t.col)) * 8;
}
uint32_t TerrainTile(const u8* base, uint32_t map, Tile t) {
  if (t.row < 0 || t.col < 0 || t.row >= LoadS32(base, map) || t.col >= LoadS32(base, map + 4)) return 0;
  return map + (uint32_t(t.row) * 0x28 + uint32_t(t.col) + 0x12) * 2;
}
// The tile under a world position (row from x, column from z), as Terrain_WorldToTile.
Tile TileAt(const u8* base, uint32_t pos) {
  const uint32_t map = Terrain(base);
  const auto axis = [&](uint32_t p, uint32_t corner, uint32_t size) {
    return int32_t(std::floor(float(LoadF32(base, pos + p) - LoadF32(base, map + corner)) / LoadF32(base, map + size)));
  };
  return {axis(0, 0x14, 8), axis(8, 0x18, 0xC)};
}
// A tile's centre (x, z).
std::array<float, 2> Centre(const u8* base, Tile t) {
  const uint32_t map = Terrain(base);
  return {float((t.row + 0.5) * LoadF32(base, map + 8) + LoadF32(base, map + 0x14)),
          float((t.col + 0.5) * LoadF32(base, map + 0xC) + LoadF32(base, map + 0x18))};
}

bool Pressed(PPCContext& ctx, u8* base, int button) {
  const uint32_t input = Load32(base, uint32_t(Call(sub_820C0038, ctx, base, 0)));
  return Call(sub_820C70E0, ctx, base, input, uint32_t(button), 0) != 0;
}

// ------------------------------------------------------------------------------------------------
// Who moves
// ------------------------------------------------------------------------------------------------

uint32_t g_unit = 0;        // the unit in the player's move state, 0 on the AI's turn
uint32_t g_move_state = 0;  // that move state
thread_local bool t_ai_planning = false;
thread_local uint32_t t_move_state = 0;  // the move state while its enter or update runs

// ------------------------------------------------------------------------------------------------
// Walking through allies
// ------------------------------------------------------------------------------------------------

std::vector<Tile> g_pass;  // the allies' tiles opened for g_unit

bool OnPassTile(const u8* base, uint32_t unit) {
  if (!Sf3Config().walk_through_allies.Get() || unit != g_unit || g_pass.empty()) return false;
  const Tile here = TileAt(base, unit + 0x10);
  return std::find(g_pass.begin(), g_pass.end(), here) != g_pass.end();
}

// Takes the commands that act from the tile off the move wheel: Confirm 13, Special 20, BF 21 and
// the held-button command 24. Back 17 and Cursor 19 stay.
void GreyTileCommands(u8* base) {
  const uint32_t wheel = Ui(base) + 0x1A74;
  for (uint32_t i = 0; i < 10; ++i) {
    const uint32_t command = Load32(base, kSlots + i * 4);
    if (command != 13 && command != 20 && command != 21 && command != 24) continue;
    Store32(base, kSlots + i * 4, 0);
    if (i < 6 && Load32(base, wheel + 0x28 + i * 0x1C + 4) == command) Store32(base, wheel + 0x28 + i * 0x1C + 4, 0);
  }
}

// ------------------------------------------------------------------------------------------------
// Walking to a picked tile
// ------------------------------------------------------------------------------------------------

struct Walk {
  bool pending = false;  // picked in the cursor; the path is found on the move state's next update
  Tile target{};
  uint32_t unit = 0;
  std::vector<Tile> path;  // from the tile the unit stands on
  size_t next = 0;
  float last_x = 0, last_z = 0;
  std::chrono::steady_clock::time_point moved;  // the last time the unit moved
};
Walk g_walk;

void StopWalk(const char* why) {
  if (g_walk.pending || !g_walk.path.empty()) REXLOG_INFO("[sf3 battleqol] cursor walk: {}", why);
  g_walk = {};
}

// Can the walk go from one tile to the next: both reachable and free, and the height step climbable.
bool Passable(const u8* base, uint32_t grid, Tile t) {
  const uint32_t cell = Cell8(base, grid, t);
  return cell != 0 && (Load8(base, cell + 3) & 0x80) && !(Load8(base, cell + 3) & 0x20);
}
bool Step(const u8* base, uint32_t grid, Tile from, Tile to) {
  const uint32_t map = Terrain(base), a = TerrainTile(base, map, from), b = TerrainTile(base, map, to);
  if (a == 0 || b == 0 || !Passable(base, grid, to)) return false;
  const int32_t step = LoadS8(base, a + 1) - LoadS8(base, b + 1), limit = LoadS32(base, grid + 0x1BC);
  return step < limit && step > -limit;
}

// The fewest steps, then the fewest turns, over the reachable tiles.
std::vector<Tile> FindPath(const u8* base, Tile from, Tile to) {
  const uint32_t grid = Grid(base);
  const int32_t rows = LoadS32(base, grid + 4), cols = LoadS32(base, grid + 8);
  if (rows <= 0 || cols <= 0 || rows > 256 || cols > 256 || Cell8(base, grid, from) == 0 || !Passable(base, grid, to)) return {};
  constexpr Tile kDir[4] = {{-1, 0}, {0, 1}, {1, 0}, {0, -1}};
  const auto index = [&](Tile t, int d) { return (size_t(t.row) * cols + t.col) * 5 + d; };
  std::vector<int32_t> cost(size_t(rows) * cols * 5, INT32_MAX);
  std::vector<int32_t> came(cost.size(), -1);
  using Item = std::pair<int32_t, size_t>;
  std::priority_queue<Item, std::vector<Item>, std::greater<>> open;
  cost[index(from, 4)] = 0;  // direction 4: none yet
  open.push({0, index(from, 4)});
  size_t found = SIZE_MAX;
  while (!open.empty()) {
    const auto [c, at] = open.top();
    open.pop();
    if (c != cost[at]) continue;
    const Tile t{int32_t(at / 5 / cols), int32_t(at / 5 % cols)};
    const int d = int(at % 5);
    if (t == to) {
      found = at;
      break;
    }
    for (int nd = 0; nd < 4; ++nd) {
      const Tile n{t.row + kDir[nd].row, t.col + kDir[nd].col};
      if (n.row < 0 || n.col < 0 || n.row >= rows || n.col >= cols || !Step(base, grid, t, n)) continue;
      const int32_t nc = c + 10 + (d != 4 && d != nd ? 1 : 0);
      const size_t ni = index(n, nd);
      if (nc >= cost[ni]) continue;
      cost[ni] = nc;
      came[ni] = int32_t(at);
      open.push({nc, ni});
    }
  }
  if (found == SIZE_MAX) return {};
  std::vector<Tile> path;
  for (int64_t at = int64_t(found); at >= 0; at = came[size_t(at)])
    path.push_back({int32_t(size_t(at) / 5 / cols), int32_t(size_t(at) / 5 % cols)});
  std::reverse(path.begin(), path.end());
  return path;
}

// Can the unit walk to the tile: reachable, free, not an ally's (it may not stop there), not where
// it stands, and a way there.
bool CanWalkTo(const u8* base, uint32_t unit, Tile target) {
  if (std::find(g_pass.begin(), g_pass.end(), target) != g_pass.end()) return false;
  const Tile here = TileAt(base, unit + 0x10);
  return !(here == target) && !FindPath(base, here, target).empty();
}

}  // namespace

// Called by sf3_battlemove.cpp after every MoveGrid_SetupRange(grid, unit, position, far, any tile).
void Sf3AfterSetupRange(PPCContext& ctx, u8* base, uint32_t grid, uint32_t unit, int32_t far) {
  if (unit != g_unit || far != 0 || t_ai_planning || g_unit == 0) return;
  g_pass.clear();
  if (!Sf3Config().walk_through_allies.Get()) return;
  Frame frame(ctx, base, 128);
  const uint32_t list = Load32(base, Battle(base) + 0x3C), end = list + 0x1C + Load32(base, list + 8) * 4;
  bool opened = false;
  for (uint32_t p = list + 0x1C; p < end; p += 4) {
    const uint32_t other = Load32(base, p);
    if (other == unit || Load32(base, other + 0x30) != 0) continue;
    if (Call(sub_8211CCC8, ctx, base, unit, other) == 0) continue;
    const Tile t{LoadS8(base, other + 0x4C), LoadS8(base, other + 0x4D)};
    const uint32_t cell = Cell8(base, grid, t);
    if (cell == 0 || !(Load8(base, cell + 3) & 0x20)) continue;
    Store8(base, cell + 3, uint8_t(Load8(base, cell + 3) & ~0x20));
    g_pass.push_back(t);
    opened = true;
  }
  if (!opened) return;
  while (Call(sub_820F8F08, ctx, base, grid) != 0) {
  }
  // An ally's tile that is still out of reach is no help; it keeps the taken flag.
  std::erase_if(g_pass, [&](const Tile& t) {
    const uint32_t cell = Cell8(base, grid, t);
    if (Load8(base, cell + 3) & 0x80) return false;
    Store8(base, cell + 3, uint8_t(Load8(base, cell + 3) | 0x20));
    return true;
  });
}

// The player's move state starts (also when it comes back from the cursor).
REX_HOOK_RAW(sub_82105760) {
  const uint32_t state = ctx.r3.u32, unit = Load32(base, state + 0x10);
  if (unit != g_unit) {
    g_pass.clear();
    StopWalk("another unit moves");
  }
  g_unit = unit;
  g_move_state = state;
  t_move_state = state;
  __imp__sub_82105760(ctx, base);
  t_move_state = 0;
}

// The AI walks a unit: none of this applies.
REX_HOOK_RAW(sub_8210A7D8) {
  g_unit = 0;
  g_move_state = 0;
  g_pass.clear();
  StopWalk("the AI moves");
  __imp__sub_8210A7D8(ctx, base);
}

REX_HOOK_RAW(sub_821116B8) {
  const bool was = t_ai_planning;
  t_ai_planning = true;
  __imp__sub_821116B8(ctx, base);
  t_ai_planning = was;
}

// The move wheel is set up: on an ally's tile, only Back and Cursor.
REX_HOOK_RAW(sub_82104EB0) {
  const uint32_t state = ctx.r3.u32;
  __imp__sub_82104EB0(ctx, base);
  if (OnPassTile(base, Load32(base, state + 0x10))) GreyTileCommands(base);
}

REX_HOOK_RAW(sub_821052B8) {
  const uint32_t state = ctx.r3.u32, unit = Load32(base, state + 0x10);
  if (unit == g_unit && OnPassTile(base, unit)) GreyTileCommands(base);
  t_move_state = state;
  __imp__sub_821052B8(ctx, base);
  t_move_state = 0;
}

// The walk, from the player's move state: (agent, dt in f1, direction in world space).
REX_HOOK_RAW(sub_820F5D58) {
  const uint32_t state = t_move_state;
  if (state == 0 || state != g_move_state || (!g_walk.pending && g_walk.path.empty()))
    return __imp__sub_820F5D58(ctx, base);
  const uint32_t unit = Load32(base, state + 0x10), dir = ctx.r5.u32;
  if (unit != g_walk.unit || !Sf3Config().cursor_walk.Get()) {
    StopWalk("stopped");
    return __imp__sub_820F5D58(ctx, base);
  }
  // The player's own stick or d-pad takes over.
  if (LoadF32(base, dir) != 0.0f || LoadF32(base, dir + 4) != 0.0f || LoadF32(base, dir + 8) != 0.0f) {
    StopWalk("the player steers");
    return __imp__sub_820F5D58(ctx, base);
  }
  const uint32_t pos = unit + 0x10;
  if (g_walk.pending) {
    g_walk.pending = false;
    g_walk.path = FindPath(base, TileAt(base, pos), g_walk.target);
    g_walk.next = 0;
    g_walk.moved = std::chrono::steady_clock::now();
    g_walk.last_x = LoadF32(base, pos);
    g_walk.last_z = LoadF32(base, pos + 8);
    REXLOG_INFO("[sf3 battleqol] cursor walk to ({}, {}): {} tiles", g_walk.target.row, g_walk.target.col, g_walk.path.size());
    if (g_walk.path.empty()) return __imp__sub_820F5D58(ctx, base);
  }
  const float x = LoadF32(base, pos), z = LoadF32(base, pos + 8);
  float dx = 0, dz = 0;
  while (g_walk.next < g_walk.path.size()) {
    const auto c = Centre(base, g_walk.path[g_walk.next]);
    dx = c[0] - x;
    dz = c[1] - z;
    if (std::fabs(dx) >= 0.0001f || std::fabs(dz) >= 0.0001f) break;
    ++g_walk.next;
    dx = dz = 0;
  }
  if (g_walk.next >= g_walk.path.size()) {
    StopWalk("arrived");
    return __imp__sub_820F5D58(ctx, base);
  }
  // Stuck (a step the walk refuses) for 1.5 seconds: give up rather than push forever. Turning
  // before a step also keeps it still for a moment.
  const auto now = std::chrono::steady_clock::now();
  if (x != g_walk.last_x || z != g_walk.last_z) {
    g_walk.moved = now;
  } else if (now - g_walk.moved > std::chrono::milliseconds(1500)) {
    StopWalk("stuck");
    return __imp__sub_820F5D58(ctx, base);
  }
  g_walk.last_x = x;
  g_walk.last_z = z;
  StoreF32(base, dir, dx);
  StoreF32(base, dir + 4, 0.0f);
  StoreF32(base, dir + 8, dz);
  StoreF32(base, dir + 12, 0.0f);
  __imp__sub_820F5D58(ctx, base);
}

// The free cursor: A on a tile the unit can reach walks it there.
REX_HOOK_RAW(sub_82102010) {
  const uint32_t state = ctx.r3.u32;
  __imp__sub_82102010(ctx, base);
  if (!Sf3Config().cursor_walk.Get() || g_move_state == 0 || Load32(base, state + 0x40) != g_move_state) return;
  if (Load32(base, state + 0x10) == 2 || Load32(base, state + 0x14) == 2) return;  // leaving already
  const uint32_t ui = Ui(base);
  if (Load32(base, ui + 0x1FCC) != 0) return;  // a window over the cursor
  Frame frame(ctx, base, 128);
  if (!Pressed(ctx, base, kButtonA)) return;
  const uint32_t unit = Load32(base, g_move_state + 0x10);
  if (unit != g_unit) return;
  const Tile target = TileAt(base, uint32_t(Call(sub_820E3C30, ctx, base, Load32(base, state + 0x18))));
  // The cursor may have shown another unit's range on the shared grid: set it up for this unit
  // again, from where its move started, as the move state does when it comes back.
  const uint32_t grid = Grid(base), start = g_move_state + 0x20;
  Call(sub_820F9BE0, ctx, base, grid, unit, start);
  Call(sub_820F9F28, ctx, base, grid, unit, start, 0, 1);
  if (!CanWalkTo(base, unit, target)) {
    REXLOG_INFO("[sf3 battleqol] cursor walk: ({}, {}) is out of reach", target.row, target.col);
    return;
  }
  g_walk = {};
  g_walk.pending = true;
  g_walk.target = target;
  g_walk.unit = unit;
  // Leave the cursor as B does.
  Call(sub_820E4FF8, ctx, base, ui + 0x1FBC, 1, 1);
  Store32(base, state + 0x14, 2);
}

#endif  // SF3_RETAIL
