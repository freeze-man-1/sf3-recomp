// sf3 - the battle UI, native (retail build): the battle stage (820E0010..820E5610).
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

// The game's heap: [+0] allocates (size, 0, source file, line), [+4] frees.
constexpr uint32_t kHeap = 0x825C8DB0;
constexpr uint32_t kBattle = 0x825E1FC4;           // g_Battle, the BattleStage
constexpr uint32_t kBattleFlow = 0x825E2074;       // g_BSBattleFlow
constexpr uint32_t kEffects = 0x825E1804;          // the effect manager
constexpr uint32_t kEffects2 = 0x825E1808;         // a second effect object, run while [825E2110]+BEC
constexpr uint32_t kEffects2Gate = 0x825E2110;
constexpr uint32_t kBattleStageCpp = 0x82002024;   // ".\Stage\Battle\BattleStage.cpp"
constexpr uint32_t kFormatInt = 0x82001838;        // L"%d"

// BattleStage fields.
constexpr uint32_t kStageTerrain = 0x10;     // the terrain in use (+14 or +18)
constexpr uint32_t kStageMapTerrain = 0x14;
constexpr uint32_t kStageImpulseTerrain = 0x18;
constexpr uint32_t kStageScene = 0x1C;
constexpr uint32_t kStageHighlight = 0x20;
constexpr uint32_t kStageCursor = 0x2C;
constexpr uint32_t kStageObjects = 0x30;
constexpr uint32_t kStageUnitList = 0x3C;
constexpr uint32_t kStage40 = 0x40;
constexpr uint32_t kStageLayout = 0x44;
constexpr uint32_t kStageUnits = 0x58;
constexpr uint32_t kStageUi = 0x84;
constexpr uint32_t kStageBillboardMode = 0x8C;
constexpr uint32_t kStageBillboardsHidden = 0x94;
constexpr uint32_t kStageNoDraw = 0x9C;

constexpr uint32_t kUnitSize = 0x310;  // a unit record

uint32_t Alloc(const Env& g, uint32_t size, uint32_t line) {
  return g.Pointer(g.L32(kHeap), size, 0u, kBattleStageCpp, line);
}
void Free(const Env& g, uint32_t p) { g.Pointer(g.L32(kHeap + 4), p); }

uint32_t Battle(const Env& g) { return g.L32(kBattle); }

}  // namespace

// UINumber_Draw (vtable 82001F98 [1]): the value +C, drawn with digit images when the node's
// image (+8, its vtable +5C, +48) has them, each digit +18th of the image width (+44) wide and
// +48 high, else as "%d" text. +10 and +14 are passed on to the draw.
void Native_UINumber_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x130);
  g.Call(fn::DrawQuad_Constructor, frame.At(0xA0));
  constexpr float kZero = 0.0f;
  float width = -1.0f;
  float height = width;
  for (uint32_t i = 0; i < 4; ++i) g.SF(frame.At(0x60 + i * 4), kZero);
  const uint32_t node = g.L32(self + 8);
  const uint32_t image = g.Virtual(node, 0x5C, frame.At(0xA0));
  if (g.L32(image + 0x48) != 0) {
    const int32_t digits = g.LS32(self + 0x18);
    if (digits > 0) {
      const float full = g.LF(node + 0x44);
      height = g.LF(node + 0x48);
      width = full / float(digits);
    }
    const uint32_t arg14 = g.L32(self + 0x14);
    const uint32_t arg10 = g.L32(self + 0x10);
    const uint32_t font = g.L32(node + 0x4A0);
    const uint32_t value = g.L32(self + 0xC);
    const uint32_t rect = g.Call(fn::f_821FFC88, node, frame.At(0x60));
    g.S32(frame.At(0x54), arg14);
    g.Call(fn::SpriteFont_DrawNumberInRect, g.L64(rect), g.L64(rect + 8), value, font, width, height, kZero,
           arg10);
    return;
  }
  g.Call(fn::swprintf_, frame.At(0x80), kFormatInt, g.L32(self + 0xC));
  const uint32_t arg10 = g.L32(self + 0x10);
  const uint32_t arg14 = g.L32(self + 0x14);
  const uint32_t rect = g.Call(fn::f_821FFC88, node, frame.At(0x60));
  g.Call(fn::Text_DrawMultilineInRect, rect, frame.At(0x80), arg14, 0u, arg10, kZero);
}

// Whether a unit's billboard shows, by the stage's mode +8C: 0 every unit still in the battle
// (no flag 80000000 or 20000000 at +30, +44 not 0), 1 only those with +44 == 2, else none.
static bool BillboardShown(const Env& g, uint32_t stage, uint32_t unit) {
  if (g.L32(stage + kStageBillboardsHidden) != 0) return false;
  const uint32_t mode = g.L32(stage + kStageBillboardMode);
  if (mode > 1) return false;
  const uint32_t flags = g.L32(unit + 0x30);
  if (flags & 0x20000000u) return false;
  if (flags & 0x80000000u) return false;
  const int32_t state = g.LS32(unit + 0x44);
  if (state == 0) return false;
  return mode == 0 || state == 2;
}

// BattleStage_RefreshBillboards: shows or hides each unit's billboard (battle UI, 820E85E0).
void Native_BattleStage_RefreshBillboards(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  const uint32_t units = g.L32(Battle(g) + kStageUnits);
  const uint32_t first = g.L32(units + 0xC);
  const uint32_t end = g.L32(units + 8) * kUnitSize + first;
  for (uint32_t unit = first; unit != end; unit += kUnitSize) {
    if (unit == 0) continue;
    g.Call(fn::BattleUI_SetBillboardField60, unit, uint32_t(BillboardShown(g, self, unit)));
  }
}

// RandomItemTableSet_FreeTables: the 32 tables of 0x28 bytes before +500 (each a TableRecords
// at +4 of its slot), last first: virtual base back to 82001B00, then freed.
void Native_RandomItemTableSet_FreeTables(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  constexpr uint32_t kTableBase = 0x82001B00;
  uint32_t slot = self + 0x500;
  for (int i = 0; i < 32; ++i) {
    slot -= 0x28;
    const uint32_t table = slot != 0 ? slot + 4 : 0;
    g.S32(table + g.L32(g.L32(table) + 4), kTableBase);
    g.Call(fn::TableRecords_Free, table);
  }
}

// BattleStage_Init: makes every member (asserts in BattleStage.cpp, the line numbers below).
void Native_BattleStage_Init(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  auto zeroed = [&](uint32_t size, uint32_t line) {
    const uint32_t p = Alloc(g, size, line);
    if (p == 0) return 0u;
    g.Call(fn::memset_, p, 0u, size);
    return p;
  };
  auto words = [&](uint32_t size, uint32_t count, uint32_t line) {
    const uint32_t p = Alloc(g, size, line);
    if (p != 0)
      for (uint32_t i = 0; i < count; ++i) g.S32(p + i * 4, 0);
    return p;
  };
  // A record table: its vtable and the size of a record.
  auto table = [&](uint32_t line, uint32_t vtable, uint32_t record) {
    const uint32_t p = Alloc(g, 0x20, line);
    if (p != 0) {
      g.S32(p + 4, record);
      g.S32(p, vtable);
    }
    return p;
  };
  // Allocated, then made by a constructor that returns the object.
  auto made = [&](uint32_t size, uint32_t line, const Guest& ctor) {
    const uint32_t p = Alloc(g, size, line);
    return p != 0 ? g.Call(ctor, p) : 0u;
  };

  g.S32(self + 8, words(0xC, 3, 0xDD));
  uint32_t p = Alloc(g, 0xA50, 0xDE);
  if (p != 0) g.S32(p + 0x8E8, 0);
  g.S32(self + 0xC, p);
  g.S32(self + kStageMapTerrain, zeroed(0xCC0, 0xDF));
  g.S32(self + kStageImpulseTerrain, zeroed(0xCC0, 0xE0));
  p = Alloc(g, 0xC, 0xE1);
  const uint32_t terrain = g.L32(self + kStageMapTerrain);
  g.S32(self + kStageScene, p);
  g.S32(self + kStageTerrain, terrain);
  g.S32(self + kStageHighlight, made(0x120B8, 0xE4, fn::f_8217BF70));
  p = Alloc(g, 0x1C8, 0xE5);
  if (p != 0) g.S32(p, 0x82001FEC);  // the move grid
  g.S32(self + 0x24, p);
  g.S32(self + 0x28, g.Call(fn::BattleSingleton1FC8_Get));
  g.S32(self + kStageCursor, made(0x80, 0xE9, fn::Cursor_Init));
  g.S32(self + kStageObjects, table(0xEA, 0x8200200C, 0x130));
  g.S32(self + kStageUnitList, made(0x11C, 0xEC, fn::UnitList_Init));
  g.S32(self + 0x34, made(0xA40, 0xED, fn::f_82119F48));
  g.S32(self + 0x38, made(1, 0xEE, fn::EmptyFunction));
  g.S32(self + kStage40, made(0x1430, 0xF0, fn::f_820FC360));
  g.S32(self + kStageLayout, table(0xF1, 0x82002010, 8));
  g.S32(self + 0x48, Alloc(g, 0x14, 0xF2));
  g.S32(self + 0x4C, zeroed(0x4C, 0xF4));
  p = Alloc(g, 0x90, 0xF5);  // the map events, with an id-range table at +70
  if (p != 0) {
    g.S32(p, 0x82002000);
    g.S32(p + 4, 0x20);
    g.S32(p + 0x70, 0x82002018);
    g.S32(p + 0x74, 0xC);
  }
  g.S32(self + 0x50, p);
  g.S32(self + 0x54, Alloc(g, 8, 0xF6));
  g.S32(self + kStageUnits, table(0xF7, 0x82002014, kUnitSize));
  p = Alloc(g, 0x528, 0xF8);
  g.S32(self + 0x5C, p != 0 ? g.Call(fn::RandomItemTableSet_Constructor, p, 1u) : 0u);
  g.S32(self + 0x60, Alloc(g, 0x51C, 0xF9));
  g.S32(self + 0x64, zeroed(0x90, 0xFA));
  g.S32(self + 0x6C, zeroed(0xC0, 0xFB));
  g.S32(self + 0x70, zeroed(0xC0, 0xFC));
  g.S32(self + 0x74, words(0x10, 4, 0xFD));
  p = Alloc(g, 0x24, 0xFE);
  g.S32(self + 0x78, p != 0 ? g.Call(fn::BoostPointTable_ctor, p, 1u) : 0u);
  g.S32(self + 0x7C, words(0x10, 4, 0xFF));
  p = Alloc(g, 0x4C, 0x100);  // the menu table (vtables 82001BAC, base 82001BA8)
  if (p != 0) {
    g.S32(p + 0xC, 0);
    g.S32(p + 0x10, 0);
    g.S32(p + 4, 0x82001BA8);
    g.S32(p + 0x14, 0);
    g.S32(p + 0x18, 0);
    g.S32(p, 0x82001BAC);
    g.S32(p + 0x1C, 0xFFFFFFFFu);
    for (uint32_t i = 0; i < 4; ++i) g.SF(p + 0x28 + i * 4, 0.0f);
  }
  g.S32(self + 0x80, p);
  g.Call(fn::MenuTable_Init, p, 1u);
  const uint32_t def = g.Call(fn::MenuTable_GetDef, g.L32(self + 0x80), 0u);
  g.Call(fn::MenuDef_Init, def, 0u, 0u, 0xAu);
  g.S32(self + kStageUi, made(0x289C, 0x104, fn::BattleUI_ctor));
  p = Alloc(g, 0x30, 0x108);
  if (p != 0)
    for (uint32_t i = 0; i < 6; ++i) g.S64(p + i * 8, 0);
  g.S32(self + 0x68, p);
  g.Call(fn::f_82124910);
}

// BattleStage_Release: frees the members BattleStage_Init made.
void Native_BattleStage_Release(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  g.Call(fn::f_820C6C70, g.L32(gm + 0xC8));
  g.Call(fn::f_820CCE90, g.L32(kEffects));
  g.Call(fn::f_823D4C30, g.L32(0x825E2118));
  // A member released by a function, or by the heap when none is given; cleared if asked.
  auto release = [&](uint32_t offset, const Guest* how, bool clear) {
    const uint32_t p = g.L32(self + offset);
    if (p == 0) return;
    if (how)
      g.Call(*how, p);
    else
      Free(g, p);
    if (clear) g.S32(self + offset, 0);
  };
  release(kStageUi, &fn::BattleUI_Delete, true);
  release(0x38, &fn::f_820C1C60, true);
  release(0x34, &fn::Battle34Obj_Delete, true);
  release(kStageObjects, &fn::FileTable_Delete, false);
  release(kStageUnitList, &fn::UnitList_Delete, false);
  release(kStageCursor, &fn::Cursor_Delete, false);
  release(0x64, nullptr, true);
  release(0x60, &fn::Battle60Obj_Delete, true);
  release(0x68, nullptr, true);
  release(0x6C, nullptr, true);
  release(0x70, nullptr, true);
  release(0x78, nullptr, true);
  release(0x7C, nullptr, true);
  release(0x80, &fn::BattleCamera_Delete, true);
  release(0x74, nullptr, true);
  g.Virtual(g.L32(0x825E1FC8), 0);  // the singleton's destructor
  g.Call(fn::f_82126330);
  if (const uint32_t grid = g.L32(self + 0x24)) g.Call(fn::Sf3_ReleaseAndFree, grid);
  release(kStageHighlight, nullptr, false);
  release(kStage40, &fn::Battle40Obj_Delete, false);
  release(0x48, &fn::IndicatorTable_Delete, true);
  release(kStageLayout, &fn::FileTable_Delete, true);
  release(0x4C, nullptr, true);
  release(kStageUnits, &fn::FileTable_Delete, true);
  release(0x5C, &fn::RandomItemTableSet_Delete, true);
  release(0x50, &fn::MapEvents_Delete, true);
  release(0x54, &fn::UnitArray_Delete, true);
  release(0xC, nullptr, true);
  release(8, nullptr, true);
  g.Call(fn::f_820C01A8);
  g.Call(fn::f_82174C40, g.L32(0x825E2344), 0u);
  for (const uint32_t offset : {kStageMapTerrain, kStageImpulseTerrain}) {
    if (g.L32(self + offset) == 0) continue;
    g.Call(fn::f_820F3148, g.L32(self + offset));
    Free(g, g.L32(self + offset));
    g.S32(self + offset, 0);
  }
  release(kStageScene, &fn::f_820C1AA8, true);
}

// BattleStage_UpdateObjects (dt): the units, the map objects, and the second effect object while
// its gate [825E2110]+BEC is set (cleared once it reports done).
void Native_BattleStage_UpdateObjects(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x70);
  if (const uint32_t units = g.L32(self + kStageUnits)) g.Call(fn::f_82120A70, units, dt);
  if (const uint32_t objects = g.L32(self + kStageObjects)) g.Call(fn::f_82122170, objects, dt);
  if (g.L32(g.L32(kEffects2Gate) + 0xBEC) == 0) return;
  if (int32_t(g.Call(fn::f_820D41D8, g.L32(kEffects2), dt)) != 0) return;
  g.S32(g.L32(kEffects2Gate) + 0xBEC, 0);
}

// BattleStage_UpdateEffects (dt): the tile highlight (+20), the singleton (+28), +34 and +40.
void Native_BattleStage_UpdateEffects(Env g) {
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x80);
  const uint32_t battle = Battle(g);
  const uint32_t highlight = g.L32(battle + kStageHighlight);
  const uint32_t marker = g.L32(battle + 0x28);
  const uint32_t obj34 = g.L32(battle + 0x34);
  const uint32_t obj40 = g.L32(battle + kStage40);
  if (highlight) g.Call(fn::TileHighlight_Update, highlight, dt);
  if (marker) g.Call(fn::TargetMarker_Update, marker, dt);
  if (obj34) g.Call(fn::f_8211A6D8, obj34, dt);
  if (obj40) g.Call(fn::f_820FB6D8, obj40, dt);
}

// BattleStage_UpdateLate (dt): the unit list, GM+20, the effect manager, the fade (GM+24), and
// the battle UI (its vtable +1C).
void Native_BattleStage_UpdateLate(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x70);
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  if (const uint32_t list = g.L32(self + kStageUnitList)) g.Call(fn::f_8211D450, list);
  if (const uint32_t p = g.L32(gm + 0x20)) g.Call(fn::f_8212E670, p);
  if (const uint32_t effects = g.L32(kEffects))
    g.Call(fn::f_820CCDD8, effects, dt, g.L32(g.L32(0x825E2484) + 0x134));
  if (const uint32_t fade = g.L32(gm + 0x24)) g.Call(fn::Fade_Update, fade, dt);
  g.Call(fn::EmptyFunction, dt);
  g.Virtual(g.L32(self + kStageUi), 0x1C, dt);
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
