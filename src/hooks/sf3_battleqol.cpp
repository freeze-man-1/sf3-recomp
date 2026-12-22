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
// sf3.click_to_move: a left click on a tile the unit can reach starts the same walk, from the move
// wheel or from the free cursor. The tile under the mouse comes from the battle camera: a model's
// draw (821E4048) passes the vertex shader its view (c8) and view x projection (c4), and every
// tile's top is projected with the last of those; the nearest tile whose top holds the pointer wins.
// The tile under the pointer gets a layer of the game's tile highlight (battle +20: up to five
// layers, added by 8217BFF0 and taken away by 8217C2E8, as the cursor marks its own tile): white
// where a click walks, red where it doesn't; a second layer lights, in amber, the tiles the walk
// would cross on the way (the same FindPath the walk follows). It goes once the move wheel and the cursor stop running
// (checked from the highlight's per-frame update, 8217C350), or the pointer rests for 4 seconds.
//
// sf3.fast_walk and sf3.fast_ai_turns: the game walks at its fast speed and fast-forwards the AI's
// turns while RT (input slot 9) is held. The first reads RT as held while the player's move state
// updates; the second sets it after the input's update (820C7428) on the AI's turns.
//
// sf3.threat_range: on the player's turn, holding sf3.threat_key (T) or Back on the pad lights
// every tile an enemy could attack next turn: each enemy's reach on a private grid, and from there
// what its attacks hit (the game's AttackRange_Tiles); purple for normal attacks, pale purple for
// specials only, with a caption.
//
// sf3.auto_collect_items: a box broken by the player's attack gives its items as a chest does (the
// game's own list of items got by the attack) instead of leaving a white orb to walk onto. A box an
// enemy breaks still leaves its orb, as the game has it.
//
// sf3.damage_forecast: while the attack wheel is up on an enemy, a panel under the game's target panel
// (whose pair of units is at 825E2020) gives the damage of a light, middle and heavy attack (the game's panel gives
// their chances), from the native rules without rolling anything (sf3::rules::ForecastAttack).
//
// Who is the player's unit: the move state's enter (82105760) records it; the AI's walk enter
// (8210A7D8) clears it, and the AI's planning (821116B8) never gets either change.
//
// The move state (vtable 820034F0): +10 the unit, +20 where it started. The cursor state (vtable
// 82003660): +14 the next step (2: back to +40), +18 the cursor, +40 the state to go back to. The UI
// (Load32(battle + 0x84)): +1A74 the command wheel (six 0x1C-byte buttons from +0x28, +4 the
// command, 0 greyed), +1FBC the cursor's panel, +1FCC non-zero while a window is open over it.

#include "sf3_battleqol.h"

#ifdef SF3_RETAIL

#include <algorithm>
#include <array>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <memory>
#include <mutex>
#include <queue>
#include <vector>

#include <rex/hid/input_system.h>
#include <rex/hid/pad.h>
#include <rex/input_keys.h>
#include <rex/logging/log_category.h>
#include <rex/ui/ui_system.h>
#include <rex/ppc/hook.h>

#include <imgui.h>

#include "sf3_guest.h"
#include "sf3_rules.h"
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
SF3_GUEST(sub_8211CD10)  // BattleUnit_IsEnemy(unit, other)
SF3_GUEST(sub_8211F460)  // BattleUnit_AttackRange(unit): shape, reach, length, height rule (6 bytes)
SF3_GUEST(sub_8211F468)  // BattleUnit_Ex1Range
SF3_GUEST(sub_8211F470)  // BattleUnit_Ex2Range
SF3_GUEST(sub_82114188)  // AttackRange_Tiles(object, tile, range, count in/out, tiles, 0, 0)
SF3_GUEST(sub_821DD698)  // the engine's malloc
SF3_GUEST(sub_821E88B8)  // and free
SF3_GUEST(sub_821208E8)  // UnitArray_ActiveAt(units, x, y)
SF3_GUEST(sub_8217BFF0)  // TileHighlight_Add(highlight, count, 0, colour, tiles): the layer
SF3_GUEST(sub_8217C2E8)  // TileHighlight_Remove(highlight, layer)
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
SF3_HOOKED(sub_821E3E40)  // Shader_SetVsMatrix(register, matrix)
SF3_HOOKED(sub_8217C350)  // TileHighlight_Update(highlight, dt in f1)
SF3_HOOKED(sub_820C7428)  // Input_Update(input, dt in f1, ...): each button's state
SF3_HOOKED(sub_82116DB8)  // BattleAttack_HitObject(attack, hit): an attack reaching a map object
SF3_HOOKED(sub_82121D18)  // MapObject_SetOrb(object, on): the white item orb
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
// The speed button (RT, input slot 9): the game walks fast and fast-forwards while it is held
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kInput = 0x825E16E0;  // GlobalManager (820C0038) +0: the input
constexpr int kButtonSpeed = 9;          // RT; a slot is 8 bytes from +0x20: 0 up, 1 pressed, 2 held

uint32_t SpeedSlot(const u8* base) {
  const uint32_t input = Load32(base, kInput);
  return input == 0 ? 0 : input + 0x20 + kButtonSpeed * 8;
}

// The AI's turn: from its planning (821116B8) or walk (8210A7D8) until the player's cursor or move
// state runs again.
bool g_ai_turn = false;
// The last battle frame (the tile highlight's update, 8217C350, runs every battle frame and only then):
// nothing is forced once the battle is gone, even if it ended on the AI's turn.
std::chrono::steady_clock::time_point g_battle_frame;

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

// ------------------------------------------------------------------------------------------------
// The tile under the mouse
// ------------------------------------------------------------------------------------------------

rex::ui::IUISystem* g_ui = nullptr;
rex::hid::IInputSystem* g_input = nullptr;

// The battle camera's view x projection (row vectors: clip = (x, y, z, 1) M), from the last model
// drawn. The draw sets c0, c4 and c8 in that order; c4 is kept once c8, the view, shows it is no
// mirror (a reflection's view has a negative determinant).
std::mutex g_camera_mutex;
std::array<float, 16> g_vp{}, g_vp_next{};
bool g_vp_valid = false;
std::chrono::steady_clock::time_point g_vp_time;

bool Camera(std::array<float, 16>& vp) {
  std::lock_guard lock(g_camera_mutex);
  if (!g_vp_valid || std::chrono::steady_clock::now() - g_vp_time > std::chrono::milliseconds(500)) return false;
  vp = g_vp;
  return true;
}

// The pointer in normalised device coordinates of the game's 16:9 picture, fitted to the window.
bool PointerNdc(float& nx, float& ny) {
  if (g_input == nullptr) return false;
  const rex::PointerState p = g_input->GetPointer();
  if (!p.has_position || p.window_width == 0 || p.window_height == 0) return false;
  const float ww = float(p.window_width), wh = float(p.window_height);
  float w = ww, h = ww * 9.0f / 16.0f;
  if (h > wh) {
    h = wh;
    w = wh * 16.0f / 9.0f;
  }
  const float x0 = (ww - w) / 2, y0 = (wh - h) / 2;
  nx = (p.x - x0) / w * 2.0f - 1.0f;
  ny = 1.0f - (p.y - y0) / h * 2.0f;
  return nx >= -1 && nx <= 1 && ny >= -1 && ny <= 1;
}

// The tile whose top is under the pointer, nearest the camera.
bool TileUnderPointer(const u8* base, Tile& out) {
  std::array<float, 16> m;
  float px, py;
  if (!Camera(m) || !PointerNdc(px, py)) return false;
  const uint32_t map = Terrain(base);
  const int32_t rows = LoadS32(base, map), cols = LoadS32(base, map + 4);
  if (rows <= 0 || cols <= 0 || rows > 40 || cols > 40) return false;  // 40: the map's row stride
  const float sx = LoadF32(base, map + 8), sz = LoadF32(base, map + 0xC), sy = LoadF32(base, map + 0x10);
  const float cx = LoadF32(base, map + 0x14), cz = LoadF32(base, map + 0x18);
  struct P {
    float x, y, w;
  };
  const auto project = [&](float x, float y, float z) {
    const float w = x * m[3] + y * m[7] + z * m[11] + m[15];
    return P{(x * m[0] + y * m[4] + z * m[8] + m[12]) / w, (x * m[1] + y * m[5] + z * m[9] + m[13]) / w, w};
  };
  float best = INFINITY;
  bool found = false;
  for (int32_t r = 0; r < rows; ++r) {
    for (int32_t c = 0; c < cols; ++c) {
      const float y = float(LoadS8(base, TerrainTile(base, map, {r, c}) + 1)) * sy;
      const float x0 = r * sx + cx, z0 = c * sz + cz;
      const P q[4] = {project(x0, y, z0), project(x0 + sx, y, z0), project(x0 + sx, y, z0 + sz), project(x0, y, z0 + sz)};
      if (q[0].w <= 0 || q[1].w <= 0 || q[2].w <= 0 || q[3].w <= 0) continue;
      // Inside the convex quad: the pointer is on the same side of all four edges.
      int sign = 0;
      bool inside = true;
      for (int e = 0; e < 4 && inside; ++e) {
        const P& a = q[e];
        const P& b = q[(e + 1) % 4];
        const float cross = (b.x - a.x) * (py - a.y) - (b.y - a.y) * (px - a.x);
        const int s = cross > 0 ? 1 : cross < 0 ? -1 : 0;
        if (s != 0 && sign != 0 && s != sign) inside = false;
        if (s != 0) sign = s;
      }
      const float depth = (q[0].w + q[1].w + q[2].w + q[3].w) / 4;
      if (inside && depth < best) {
        best = depth;
        out = {r, c};
        found = true;
      }
    }
  }
  return found;
}

// A new left click (down this frame, up the last time it was asked), outside the menu.
bool g_mouse_down = false;
bool Clicked() {
  if (g_input == nullptr) return false;
  const bool down = g_input->IsButtonDown(rex::MouseButton::kLeft);
  const bool click = down && !g_mouse_down;
  g_mouse_down = down;
  return click && !(g_ui != nullptr && g_ui->IsAnyOverlayVisible());
}

// ------------------------------------------------------------------------------------------------
// The highlight under the pointer
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kHoverWalk = 0xC0FFFFFFu, kHoverNo = 0xC0FF2020u;  // ARGB, as the game's
constexpr uint32_t kHoverPath = 0xA0FFE040u;                           // the steps on the way
constexpr size_t kPathMax = 64;                                        // tiles in the path layer

// A layer of the battle's tile highlight this added.
struct Layer {
  uint32_t addr = 0, colour = 0, count = 0, highlight = 0;
};

struct Hover {
  uint32_t highlight = 0;
  Layer target, path;     // the hovered tile; the tiles between the unit and it
  Tile tile{}, from{};    // the hovered tile, and where the unit stood
  bool seen = false;      // a move or cursor update asked for it
  int missed = 0;         // highlight updates without that
  float px = -1, py = -1; // the pointer, to see it rest
  std::chrono::steady_clock::time_point moved;
  bool Shown() const { return target.addr != 0 || path.addr != 0; }
};
Hover g_hover;

// Is the layer still the one this added: in use, as many tiles, this colour (the battle may have
// ended and its highlight been freed or rebuilt).
bool LayerValid(const u8* base, const Layer& layer) {
  const uint32_t h = layer.highlight, l = layer.addr;
  if (h == 0 || l == 0 || Battle(base) == 0 || Load32(base, Battle(base) + 0x20) != h) return false;
  if (l < h + 16 || l >= h + 16 + 5 * 32 || (l - h - 16) % 32 != 0) return false;
  return Load32(base, l) == 1 && Load32(base, l + 12) == layer.colour && Load32(base, l + 20) == layer.count;
}

void RemoveLayer(PPCContext& ctx, u8* base, Layer& layer) {
  if (layer.addr != 0 && LayerValid(base, layer)) {
    Frame frame(ctx, base, 64);
    Call(sub_8217C2E8, ctx, base, layer.highlight, layer.addr);
  }
  layer = {};
}

void HideHover(PPCContext& ctx, u8* base) {
  RemoveLayer(ctx, base, g_hover.path);
  RemoveLayer(ctx, base, g_hover.target);
  g_hover.highlight = 0;
}

// Adds a layer of these tiles; an empty layer if the highlight is full (five layers, 512 tiles).
Layer AddLayer(PPCContext& ctx, u8* base, uint32_t highlight, const std::vector<Tile>& tiles, uint32_t colour,
               size_t max = kPathMax) {
  if (tiles.empty() || tiles.size() > max) return {};
  Frame frame(ctx, base, uint32_t(64 + 2 * ((max + 7) & ~size_t(7))));
  const uint32_t buf = frame.At(48);
  for (size_t i = 0; i < tiles.size(); ++i) {
    Store8(base, buf + uint32_t(2 * i), uint8_t(tiles[i].row));
    Store8(base, buf + uint32_t(2 * i + 1), uint8_t(tiles[i].col));
  }
  const uint32_t addr = uint32_t(Call(sub_8217BFF0, ctx, base, highlight, uint32_t(tiles.size()), 0, colour, buf));
  if (addr == 0) return {};
  return {addr, colour, uint32_t(tiles.size()), highlight};
}

// Shows the tile under the pointer and the way there, or nothing. Called each frame by the move
// wheel and the cursor with whether the grid is the player's unit's (so a click would mean something).
void UpdateHover(PPCContext& ctx, u8* base, uint32_t unit, bool allowed) {
  g_hover.seen = true;
  float px = 0, py = 0;
  const bool pointer = PointerNdc(px, py);
  const auto now = std::chrono::steady_clock::now();
  if (px != g_hover.px || py != g_hover.py || g_mouse_down) {
    g_hover.px = px;
    g_hover.py = py;
    g_hover.moved = now;
  }
  Tile tile;
  if (!allowed || !pointer || !Sf3Config().click_to_move.Get() || now - g_hover.moved > std::chrono::seconds(4) ||
      (g_ui != nullptr && g_ui->IsAnyOverlayVisible()) || !TileUnderPointer(base, tile)) {
    HideHover(ctx, base);
    return;
  }
  const Tile from = TileAt(base, unit + 0x10);
  // Gone with the battle, or taken by the game: forget it, and draw both again.
  if ((g_hover.target.addr != 0 && !LayerValid(base, g_hover.target)) ||
      (g_hover.path.addr != 0 && !LayerValid(base, g_hover.path))) {
    g_hover.target = g_hover.path = {};
  }
  if (g_hover.target.addr != 0 && g_hover.tile == tile && g_hover.from == from) return;
  HideHover(ctx, base);
  const uint32_t highlight = Load32(base, Battle(base) + 0x20);
  if (highlight == 0) return;
  const bool walk = CanWalkTo(base, unit, tile);
  g_hover.highlight = highlight;
  g_hover.tile = tile;
  g_hover.from = from;
  if (walk) {
    // The walk takes this path (FindPath); light the steps between, not the unit's tile or the end.
    std::vector<Tile> path = FindPath(base, from, tile);
    if (path.size() > 2) {
      std::vector<Tile> steps(path.begin() + 1, path.end() - 1);
      g_hover.path = AddLayer(ctx, base, highlight, steps, kHoverPath);
    }
  }
  g_hover.target = AddLayer(ctx, base, highlight, {tile}, walk ? kHoverWalk : kHoverNo);
  if (!g_hover.Shown()) g_hover.highlight = 0;
}

// ------------------------------------------------------------------------------------------------
// The enemies' threat range
// ------------------------------------------------------------------------------------------------

constexpr uint32_t kThreatAttack = 0xA0B030FFu;   // ARGB: a normal attack reaches (purple)
constexpr uint32_t kThreatSpecial = 0x60B030FFu;  // only a special attack (Ex1, Ex2) reaches (pale)
constexpr size_t kThreatMax = 400;                // tiles in both layers; the highlight holds 512

struct Threat {
  Layer attack, special;
  bool seen = false;  // the cursor or move state ran since the last highlight update
  int missed = 0;
  bool Shown() const { return attack.addr != 0 || special.addr != 0; }
};
Threat g_threat;
// For the caption, drawn by the overlay: what is lit now.
std::atomic<bool> g_threat_caption{false};
std::atomic<int> g_threat_enemies{0};

// The key, or Back on the pad (keyboard Z or Tab by default): the game reads no Back in battle (no
// input slot changes with it), while the stick presses are taken (the right one toggles the grid).
bool ThreatKeyDown() {
  if (g_input == nullptr || (g_ui != nullptr && g_ui->IsAnyOverlayVisible())) return false;
  if (const auto pad = g_input->GetState(0); pad && (pad->state.buttons & rex::hid::kPadBack)) return true;
  static std::string text;
  static rex::VirtualKey key = rex::VirtualKey::kNone;
  const std::string now = Sf3Config().threat_key.Get();
  if (now != text) {
    text = now;
    key = rex::ParseVirtualKey(text);
  }
  return key != rex::VirtualKey::kNone && g_input->IsKeyDown(key);
}

// The tiles an enemy of the unit could attack on its next turn: for each enemy, the tiles it can
// reach (its own move setup, MoveGrid_MarkEnemies and MoveGrid_SetupRange, on a grid of this
// function's), and from each of them the tiles its attack hits, from the game's own range routine
// (AttackRange_Tiles, 82114188: shape, reach and the height rule, as the AI plans with it). Tier 0:
// its normal attack; tier 1: only its special attacks (Ex1, Ex2), which need the gauge.
struct ThreatMap {
  std::vector<Tile> attack, special;
  int enemies = 0;
};
ThreatMap ThreatTiles(PPCContext& ctx, u8* base, uint32_t unit) {
  ThreatMap out;
  const uint32_t battle = Battle(base), live = Grid(base), map = Terrain(base), units = Load32(base, battle + 0x58);
  if (live == 0 || map == 0 || units == 0) return out;
  const int32_t rows = LoadS32(base, live + 4), cols = LoadS32(base, live + 8);
  if (rows <= 0 || cols <= 0 || rows > 128 || cols > 128) return out;
  const uint32_t cells = uint32_t(rows * cols);
  // One block: the range routine's object (+0, 0x100), a tile (+100), a range (+108), a count
  // (+110), its tiles (+200, 128 of them), and the grid (+400, its cells after).
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, 0x600 + cells * 12 + 0x100));
  if (raw == 0) return out;
  const uint32_t block = (raw + 0xFF) & ~0xFFu;
  std::memset(base + block, 0, 0x400);
  const uint32_t calc = block, from = block + 0x100, range = block + 0x108, count = block + 0x110,
                 hits = block + 0x200, grid = block + 0x400;
  std::memcpy(base + grid, base + live, 0x1D0);
  Store32(base, grid + 0xC, grid + 0x200);
  Store32(base, grid + 0x10, grid + 0x200 + cells * 8);
  std::vector<uint8_t> tier(cells, 0xFF);
  const uint32_t first = Load32(base, units + 0xC), last = first + Load32(base, units + 8) * 0x310;
  for (uint32_t enemy = first; enemy < last; enemy += 0x310) {
    if (Load32(base, enemy + 0x30) != 0 || enemy == unit) continue;
    if (Call(sub_8211CD10, ctx, base, unit, enemy) == 0) continue;
    ++out.enemies;
    Call(sub_820F9BE0, ctx, base, grid, enemy, enemy + 0x10);
    Call(sub_820F9F28, ctx, base, grid, enemy, enemy + 0x10, 0, 1);
    std::vector<Tile> reach;
    for (int32_t r = LoadS8(base, grid + 0x15); r <= LoadS8(base, grid + 0x17); ++r)
      for (int32_t c = LoadS8(base, grid + 0x14); c <= LoadS8(base, grid + 0x16); ++c)
        if (const uint32_t cell = Cell8(base, grid, {r, c}); cell != 0 && (Load8(base, cell + 3) & 0x80))
          reach.push_back({r, c});
    const auto ranges = {std::pair{sub_8211F460, uint8_t(0)}, std::pair{sub_8211F468, uint8_t(1)},
                         std::pair{sub_8211F470, uint8_t(1)}};
    for (const auto& [of, level] : ranges) {
      std::memcpy(base + range, base + uint32_t(Call(of, ctx, base, enemy)), 6);
      const uint8_t shape = Load8(base, range);
      if (shape < 1 || shape > 4) continue;
      // As the AI does: a ranged attack with no reach reaches its length.
      if (shape == 4 && Load8(base, range + 1) == 0) {
        Store8(base, range + 1, Load8(base, range + 2));
        Store8(base, range + 2, 0);
      }
      for (const Tile& t : reach) {
        Store8(base, from, uint8_t(t.row));
        Store8(base, from + 1, uint8_t(t.col));
        Store32(base, count, 128);
        ctx.r9.u64 = 0;  // the seventh argument; Call sets r3 to r8
        Call(sub_82114188, ctx, base, calc, from, range, count, hits, 0);
        const uint32_t n = std::min<uint32_t>(Load32(base, count), 128);
        for (uint32_t k = 0; k < n; ++k) {
          const int32_t hr = LoadS8(base, hits + 2 * k), hc = LoadS8(base, hits + 2 * k + 1);
          if (hr < 0 || hc < 0 || hr >= rows || hc >= cols) continue;
          uint8_t& at = tier[size_t(hr * cols + hc)];
          at = std::min(at, level);
        }
      }
    }
  }
  Call(sub_821E88B8, ctx, base, raw);
  for (int32_t r = 0; r < rows; ++r) {
    for (int32_t c = 0; c < cols; ++c) {
      const uint8_t t = tier[size_t(r * cols + c)];
      if (t == 0xFF) continue;
      const uint32_t tile = TerrainTile(base, map, {r, c});
      if (tile == 0 || !(Load8(base, tile) & 0x80)) continue;
      (t == 0 ? out.attack : out.special).push_back({r, c});
    }
  }
  REXLOG_INFO("[sf3 battleqol] threat range: {} enemies, {} tiles by attacks, {} more by specials", out.enemies,
              out.attack.size(), out.special.size());
  if (out.attack.size() > kThreatMax) out.attack.resize(kThreatMax);
  if (out.attack.size() + out.special.size() > kThreatMax) out.special.resize(kThreatMax - out.attack.size());
  return out;
}

void HideThreat(PPCContext& ctx, u8* base) {
  RemoveLayer(ctx, base, g_threat.special);
  RemoveLayer(ctx, base, g_threat.attack);
  g_threat_caption = false;
}

// Each frame of the player's cursor or move state: the threat range while the key is held.
void UpdateThreat(PPCContext& ctx, u8* base, uint32_t unit, bool allowed) {
  g_threat.seen = true;
  if (!allowed || unit == 0 || !Sf3Config().threat_range.Get() || !ThreatKeyDown()) {
    if (g_threat.Shown() || g_threat_caption) HideThreat(ctx, base);
    return;
  }
  if (g_threat_caption) {
    if ((g_threat.attack.addr == 0 || LayerValid(base, g_threat.attack)) &&
        (g_threat.special.addr == 0 || LayerValid(base, g_threat.special)))
      return;
    HideThreat(ctx, base);  // gone with the highlight: draw it again
  }
  const uint32_t highlight = Load32(base, Battle(base) + 0x20);
  if (highlight == 0) return;
  const ThreatMap threat = ThreatTiles(ctx, base, unit);
  g_threat.special = AddLayer(ctx, base, highlight, threat.special, kThreatSpecial, kThreatMax);
  g_threat.attack = AddLayer(ctx, base, highlight, threat.attack, kThreatAttack, kThreatMax);
  g_threat_enemies = threat.enemies;
  g_threat_caption = true;
}

// The grid for the player's unit again, from where its move started, as the move state sets it up
// when it comes back: the cursor may have shown another unit's range on the shared grid.
void ResetGrid(PPCContext& ctx, u8* base, uint32_t unit) {
  const uint32_t grid = Grid(base), start = g_move_state + 0x20;
  Call(sub_820F9BE0, ctx, base, grid, unit, start);
  Call(sub_820F9F28, ctx, base, grid, unit, start, 0, 1);
}

bool StartWalk(const u8* base, uint32_t unit, Tile target, const char* how) {
  if (!CanWalkTo(base, unit, target)) {
    REXLOG_INFO("[sf3 battleqol] {}: can't end a move on ({}, {})", how, target.row, target.col);
    return false;
  }
  g_walk = {};
  g_walk.pending = true;
  g_walk.target = target;
  g_walk.unit = unit;
  REXLOG_INFO("[sf3 battleqol] {}: to ({}, {})", how, target.row, target.col);
  return true;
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
  g_ai_turn = false;
  t_move_state = state;
  __imp__sub_82105760(ctx, base);
  t_move_state = 0;
}

// The AI walks a unit: none of this applies.
REX_HOOK_RAW(sub_8210A7D8) {
  g_ai_turn = true;
  g_unit = 0;
  g_move_state = 0;
  g_pass.clear();
  StopWalk("the AI moves");
  __imp__sub_8210A7D8(ctx, base);
}

REX_HOOK_RAW(sub_821116B8) {
  const bool was = t_ai_planning;
  t_ai_planning = true;
  g_ai_turn = true;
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
  // A click on a tile in range walks there (again from wherever the unit is, if it walks already).
  if (Clicked() && unit == g_unit && state == g_move_state && Sf3Config().click_to_move.Get()) {
    Tile target;
    if (TileUnderPointer(base, target)) StartWalk(base, unit, target, "click walk");
  }
  g_ai_turn = false;
  // Always walk fast: the update reads RT held (Input_IsHeld, slot 9) and picks the fast speed.
  const uint32_t slot = Sf3Config().fast_walk.Get() ? SpeedSlot(base) : 0;
  const uint32_t was = slot != 0 ? Load32(base, slot) : 0;
  if (slot != 0) Store32(base, slot, 2);
  t_move_state = state;
  __imp__sub_821052B8(ctx, base);
  t_move_state = 0;
  if (slot != 0) Store32(base, slot, was);
  UpdateHover(ctx, base, unit, unit == g_unit && state == g_move_state);
  UpdateThreat(ctx, base, unit, unit == g_unit && state == g_move_state);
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

// The free cursor: A on a tile the unit can reach, or a click on one, walks it there.
REX_HOOK_RAW(sub_82102010) {
  const uint32_t state = ctx.r3.u32;
  g_ai_turn = false;
  __imp__sub_82102010(ctx, base);
  const bool click = Clicked();
  const bool by_a = Sf3Config().cursor_walk.Get(), by_click = Sf3Config().click_to_move.Get();
  const uint32_t ui = Ui(base);
  const uint32_t unit = g_move_state != 0 ? Load32(base, g_move_state + 0x10) : 0;
  const bool ours = g_move_state != 0 && Load32(base, state + 0x40) == g_move_state && unit == g_unit &&
                    Load32(base, state + 0x10) != 2 && Load32(base, state + 0x14) != 2 &&  // not leaving
                    Load32(base, ui + 0x1FCC) == 0;  // no window over the cursor
  // Over a unit the cursor shows that unit's range on the shared grid: no hover then.
  UpdateHover(ctx, base, unit, ours && Load32(base, state + 0x44) == 0);
  UpdateThreat(ctx, base, unit, ours);
  if ((!by_a && !by_click) || !ours) return;
  Frame frame(ctx, base, 128);
  Tile target;
  const char* how;
  if (by_click && click && TileUnderPointer(base, target)) {
    how = "click walk";
  } else if (by_a && Pressed(ctx, base, kButtonA)) {
    target = TileAt(base, uint32_t(Call(sub_820E3C30, ctx, base, Load32(base, state + 0x18))));
    how = "cursor walk";
  } else {
    return;
  }
  ResetGrid(ctx, base, unit);
  if (!StartWalk(base, unit, target, how)) return;
  // Leave the cursor as B does.
  Call(sub_820E4FF8, ctx, base, ui + 0x1FBC, 1, 1);
  Store32(base, state + 0x14, 2);
}

// The highlight's per-frame update: the hover goes once neither the move wheel nor the cursor ran
// for two of them.
void UpdateForecast(PPCContext& ctx, u8* base);  // below, with the damage forecast

REX_HOOK_RAW(sub_8217C350) {
  if (Battle(base) != 0 && ctx.r3.u32 == Load32(base, Battle(base) + 0x20)) g_battle_frame = std::chrono::steady_clock::now();
  if (g_hover.Shown() && Battle(base) != 0 && ctx.r3.u32 == Load32(base, Battle(base) + 0x20)) {
    g_hover.missed = g_hover.seen ? 0 : g_hover.missed + 1;
    g_hover.seen = false;
    if (g_hover.missed >= 2) {
      const double dt = ctx.f1.f64;
      const uint32_t highlight = ctx.r3.u32;
      HideHover(ctx, base);
      ctx.r3.u32 = highlight;
      ctx.f1.f64 = dt;
    }
  }
  if ((g_threat.Shown() || g_threat_caption) && Battle(base) != 0 && ctx.r3.u32 == Load32(base, Battle(base) + 0x20)) {
    g_threat.missed = g_threat.seen ? 0 : g_threat.missed + 1;
    g_threat.seen = false;
    if (g_threat.missed >= 2) {
      const double dt = ctx.f1.f64;
      const uint32_t highlight = ctx.r3.u32;
      HideThreat(ctx, base);
      ctx.r3.u32 = highlight;
      ctx.f1.f64 = dt;
    }
  }
  const bool battle_frame = Battle(base) != 0 && ctx.r3.u32 == Load32(base, Battle(base) + 0x20);
  __imp__sub_8217C350(ctx, base);
  if (battle_frame) UpdateForecast(ctx, base);
}

// The input's per-frame update: on the AI's turn, RT reads held, so the game fast-forwards as it does
// while the player holds it. The update recomputes every slot from the pad each frame (a held slot
// with the button up goes back to 0), so this lasts one frame at a time.
REX_HOOK_RAW(sub_820C7428) {
  const uint32_t input = ctx.r3.u32;
  __imp__sub_820C7428(ctx, base);
  {  // How long the AI's turns take.
    static bool was = false;
    static std::chrono::steady_clock::time_point since;
    const auto now = std::chrono::steady_clock::now();
    if (g_ai_turn != was) {
      if (was)
        REXLOG_INFO("[sf3 battleqol] the AI's turn took {:.1f} s (fast-forward {})",
                    std::chrono::duration<double>(now - since).count(), Sf3Config().fast_ai_turns.Get() ? "on" : "off");
      was = g_ai_turn;
      since = now;
    }
  }
  if (!g_ai_turn || !Sf3Config().fast_ai_turns.Get() || input != Load32(base, kInput) || Battle(base) == 0) return;
  if (std::chrono::steady_clock::now() - g_battle_frame > std::chrono::milliseconds(250)) return;
  Store32(base, input + 0x20 + kButtonSpeed * 8, 2);
}

// ------------------------------------------------------------------------------------------------
// The damage forecast
// ------------------------------------------------------------------------------------------------

struct Forecast {
  std::array<sf3::rules::AttackForecast, 3> attack{};  // light, middle, heavy
  int32_t hp = 0;                                      // the target's HP now
  std::chrono::steady_clock::time_point when;          // shown while fresh
};
std::mutex g_forecast_mutex;
Forecast g_forecast;

// The target panel's pair (TargetPanel_Refresh, 820F3E40, shows the chances of these two): +0 the
// attacker, +4 the target.
constexpr uint32_t kPanelPair = 0x825E2020;

// Is the command wheel the attack wheel: A reads "Light" (slot +8, UTF-16; the North American text).
bool AttackWheelUp(const u8* base) {
  const uint32_t ui = Ui(base);
  if (ui == 0) return false;
  const uint32_t slot = ui + 0x1A74 + 0x28;
  const uint32_t label = Load32(base, slot + 8);
  if (Load32(base, slot) == 0 || label == 0) return false;
  static constexpr char16_t kLight[] = u"Light";
  for (uint32_t i = 0; i < 6; ++i)
    if (Load16(base, label + i * 2) != uint16_t(kLight[i])) return false;
  return true;
}

// Each battle frame: the forecast for the panel's pair while the attack wheel is up.
void UpdateForecast(PPCContext& ctx, u8* base) {
  if (!Sf3Config().damage_forecast.Get() || !AttackWheelUp(base)) return;
  const uint32_t attacker = Load32(base, kPanelPair), target = Load32(base, kPanelPair + 4);
  if (attacker == 0 || target == 0 || Call(sub_8211CD10, ctx, base, attacker, target) == 0) return;
  Forecast f;
  for (int32_t i = 0; i < 3; ++i) f.attack[size_t(i)] = sf3::rules::ForecastAttack(ctx, base, attacker, target, i + 1);
  f.hp = LoadS32(base, target + 4);
  f.when = std::chrono::steady_clock::now();
  std::lock_guard lock(g_forecast_mutex);
  g_forecast = f;
}

// Draws the forecast under the game's target panel (x 895 to 1210 and y 165 to 315 of its 1280x720
// picture), in the game's picture fitted to the window as the pointer is.
// While the threat range is lit: what the colours mean, at the top of the game's picture.
void DrawThreatCaption(ImGuiIO& io) {
  float w = io.DisplaySize.x, h = w * 9.0f / 16.0f;
  if (h > io.DisplaySize.y) {
    h = io.DisplaySize.y;
    w = h * 16.0f / 9.0f;
  }
  const float scale = w / 1280.0f, x0 = (io.DisplaySize.x - w) / 2, y0 = (io.DisplaySize.y - h) / 2;
  ImGui::SetNextWindowPos({x0 + 640 * scale, y0 + 175 * scale}, ImGuiCond_Always, {0.5f, 0});
  ImGui::SetNextWindowBgAlpha(0.8f);
  ImGui::Begin("##sf3_threat", nullptr,
               ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                   ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav | ImGuiWindowFlags_AlwaysAutoResize);
  ImGui::SetWindowFontScale(std::max(scale * 1.6f, 1.0f));
  ImGui::Text("Enemy threat: where %d enemies could attack next turn", g_threat_enemies.load());
  ImGui::TextColored({0.75f, 0.35f, 1.0f, 1}, "Purple");
  ImGui::SameLine();
  ImGui::Text("a normal attack reaches");
  ImGui::TextColored({0.85f, 0.7f, 1.0f, 1}, "Pale purple");
  ImGui::SameLine();
  ImGui::Text("only a special attack reaches");
  ImGui::End();
}

class ForecastPanel final : public rex::ui::DialogBase {
 public:
  bool Draw(ImGuiIO& io) override {
    if (g_threat_caption && (g_ui == nullptr || !g_ui->IsAnyOverlayVisible())) DrawThreatCaption(io);
    Forecast f;
    {
      std::lock_guard lock(g_forecast_mutex);
      f = g_forecast;
    }
    if (std::chrono::steady_clock::now() - f.when > std::chrono::milliseconds(200)) return true;
    if (g_ui != nullptr && g_ui->IsAnyOverlayVisible()) return true;
    float w = io.DisplaySize.x, h = w * 9.0f / 16.0f;
    if (h > io.DisplaySize.y) {
      h = io.DisplaySize.y;
      w = h * 16.0f / 9.0f;
    }
    const float scale = w / 1280.0f, x0 = (io.DisplaySize.x - w) / 2, y0 = (io.DisplaySize.y - h) / 2;
    ImGui::SetNextWindowPos({x0 + 895 * scale, y0 + 320 * scale}, ImGuiCond_Always);
    ImGui::SetNextWindowSizeConstraints({315 * scale, 0}, {1e6f, 1e6f});
    ImGui::SetNextWindowBgAlpha(0.8f);
    ImGui::Begin("##sf3_forecast", nullptr,
                 ImGuiWindowFlags_NoDecoration | ImGuiWindowFlags_NoInputs | ImGuiWindowFlags_NoSavedSettings |
                     ImGuiWindowFlags_NoFocusOnAppearing | ImGuiWindowFlags_NoNav |
                     ImGuiWindowFlags_AlwaysAutoResize);
    ImGui::SetWindowFontScale(std::max(scale * 1.9f, 1.0f));
    const ImVec4 dim{0.75f, 0.75f, 0.75f, 1}, ko{1.0f, 0.45f, 0.35f, 1}, gold{1.0f, 0.85f, 0.35f, 1};
    static const char* const kNames[3] = {"Light", "Med", "Hard"};
    for (size_t i = 0; i < 3; ++i) {
      const sf3::rules::AttackForecast& a = f.attack[i];
      ImGui::TextColored(dim, "%s", kNames[i]);
      ImGui::SameLine(80 * scale * 1.9f);
      if (a.guarded) {
        ImGui::TextColored(dim, "guarded");
        continue;
      }
      ImGui::TextColored(a.damage >= f.hp ? ko : ImVec4{1, 1, 1, 1}, "%d%s", a.damage, a.damage >= f.hp ? " KO" : "");
      if (a.critical > 0) {
        ImGui::SameLine();
        ImGui::TextColored(gold, " crit %d (%d%%)", a.critical_damage, a.critical);
      } else if (a.element_chance > 0) {
        ImGui::SameLine();
        ImGui::TextColored(gold, " +%d (%d%%)", a.element_damage, a.element_chance);
      }
    }
    if (f.attack[0].dodge > 0) ImGui::TextColored(dim, "Dodges %d%% of hits", f.attack[0].dodge);
    ImGui::End();
    return true;
  }
};

// ------------------------------------------------------------------------------------------------
// Items from broken boxes
// ------------------------------------------------------------------------------------------------

// A map object (0x130 bytes): +30 bit 0x10000000 broken, +74 1 for a box (0 a chest), +78 bit
// 0x80000000 its orb is out, +110 three items (random-table ids until MapObject_RollItems rolls them).
// An attack that hits a chest (BattleAttack_HitObject) puts the chest's items straight into the
// attack's own list (+8 count, +C up to 32 item ids), which the game hands out and announces once the
// attack is over; a box instead breaks (MapObject_SetBroken) and puts out an orb (MapObject_SetOrb).
// With the option on, a box broken by a player's attack goes the chest's way.
thread_local uint32_t t_attack = 0;  // the attack context while BattleAttack_HitObject runs

REX_HOOK_RAW(sub_82116DB8) {
  const uint32_t was = t_attack;
  t_attack = ctx.r3.u32;
  __imp__sub_82116DB8(ctx, base);
  t_attack = was;
}

REX_HOOK_RAW(sub_82121D18) {
  const uint32_t object = ctx.r3.u32, attack = t_attack;
  if (ctx.r4.u32 == 0 || attack == 0 || !Sf3Config().auto_collect_items.Get()) {
    return __imp__sub_82121D18(ctx, base);
  }
  // As the chest's branch does: only for an attacker on the player's side, at most 32 items.
  const uint32_t attacker = Load32(base, attack + 0x8C);
  if (attacker == 0 || LoadS32(base, attacker + 0x44) != 1) return __imp__sub_82121D18(ctx, base);
  int left = 0;
  for (uint32_t slot = object + 0x110; slot < object + 0x11C; slot += 4) {
    const int32_t item = LoadS32(base, slot);
    if (item <= 0) continue;
    const uint32_t count = Load32(base, attack + 8);
    if (count >= 32) {
      ++left;
      continue;
    }
    Store32(base, attack + 0xC + count * 4, uint32_t(item));
    Store32(base, attack + 8, count + 1);
    Store32(base, slot, 0);
    REXLOG_INFO("[sf3 battleqol] box broken: item {} goes to the attack's items", item);
  }
  if (left > 0) return __imp__sub_82121D18(ctx, base);  // the rest stays in an orb
}

// The camera, from a model's draw: c4 its view x projection, then c8 its view.
REX_HOOK_RAW(sub_821E3E40) {
  const uint32_t lr = uint32_t(ctx.lr), reg = ctx.r3.u32, m = ctx.r4.u32;
  if (lr >= 0x821E4048 && lr < 0x821E4220 && (reg == 4 || reg == 8)) {
    std::array<float, 16> v;
    for (int i = 0; i < 16; ++i) v[i] = LoadF32(base, m + i * 4);
    std::lock_guard lock(g_camera_mutex);
    if (reg == 4) {
      g_vp_next = v;
    } else {
      const float det = v[0] * (v[5] * v[10] - v[6] * v[9]) - v[1] * (v[4] * v[10] - v[6] * v[8]) +
                        v[2] * (v[4] * v[9] - v[5] * v[8]);
      if (det > 0) {
        g_vp = g_vp_next;
        g_vp_valid = true;
        g_vp_time = std::chrono::steady_clock::now();
      }
    }
  }
  __imp__sub_821E3E40(ctx, base);
}

#endif  // SF3_RETAIL

namespace sf3::battleqol {
void Attach(rex::ui::IUISystem& ui, rex::hid::IInputSystem& input) {
#ifdef SF3_RETAIL
  g_ui = &ui;
  g_input = &input;
  ui.AddDialog(std::make_unique<ForecastPanel>());
#else
  (void)ui;
  (void)input;
#endif
}
}  // namespace sf3::battleqol
