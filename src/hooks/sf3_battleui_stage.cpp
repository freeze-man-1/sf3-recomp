// sf3 - the battle UI, native (retail build): the battle stage (820E0010..820E5610).
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

// The game's heap: [+0] allocates (size, 0, source file, line), [+4] frees.
constexpr uint32_t kHeap = 0x825C8DB0;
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

namespace {

constexpr uint32_t kFiles = 0x825E17F8;     // the archive manager
constexpr uint32_t kTextures = 0x825E89E0;  // the texture manager: +50 scene by path, +54 scene done
constexpr uint32_t kHelpBar = 0x825E1FBC;
constexpr uint32_t kNodeCallback = 0x264;   // a node's own draw function, and its context at +268
constexpr uint32_t kNodeContext = 0x268;
constexpr uint32_t kSceneFind = 0x50, kSceneRelease = 0x54;  // texture manager slots

// Points the texture manager at the archive manager's memory of one kind (2, 3 or 4).
void UseArchiveMemory(Env g, uint32_t kind) {
  const uint32_t files = g.L32(kFiles);
  const uint32_t textures = g.L32(kTextures);
  g.Call(fn::f_820C6300, textures, g.Call(fn::f_8217A7B8, files, kind));
}

uint32_t OpenArchive(Env g, uint32_t name) { return g.Call(fn::f_8217AC00, g.L32(kFiles), name); }
void CloseArchive(Env g, uint32_t archive) { g.Call(fn::f_8217A6B0, g.L32(kFiles), archive); }
void UseArchive(Env g, uint32_t archive) { g.Call(fn::f_820C6300, g.L32(kTextures), archive); }

// The scene file of a map id ("<id>.SCN").
uint32_t FindScene(Env g, uint32_t id) {
  const uint32_t textures = g.L32(kTextures);
  const uint32_t path = g.Call(fn::f_82173CF8, id, 0x82001E90u);  // ".SCN"
  return g.Virtual(textures, kSceneFind, path);
}

// Array_AddUnique: value into an array of 'size'-byte records with the count at 'count'; its index or -1.
int32_t AddUnique(Env g, uint32_t value, uint32_t max, uint32_t count, uint32_t size, uint32_t array) {
  return int32_t(g.Call(fn::Array_AddUnique, value, max, count, size, array));
}

// The record of a table (+8 the count) with this id, from its whole range.
uint32_t FindById(Env g, uint32_t table, uint32_t id) {
  return g.Call(fn::IdValueList_Find, table, id, 0u, g.L32(table + 8) - 1);
}

}  // namespace

// BattleStage_LoadMap: the drop tables the map's records name (RANDITEM\<id>.RIT; ids of kind 22 in the
// millions list +20 and the objects +18), the cursor's effects, then from the map's archive the terrain
// (.MAP, .XXM), its scene (.SCN) for the light, the camera and the +40 object, and the impulse map's
// terrain and scene (427800).
void Native_BattleStage_LoadMap(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x240);
  constexpr int32_t kKindUnit = 100000, kDropTable = 22;
  constexpr uint32_t kMaxTables = 32, kImpulseMap = 427800;
  constexpr uint32_t kStrArchive = 0x820020BC;  // "%05d.xaf"
  const uint32_t count = frame.At(0x50), name = frame.At(0x60), tables = frame.At(0x160);

  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  g.Call(fn::EmptyFunction, g.L32(self + 0x50));
  g.Call(fn::f_82112678, g.L32(self + 0x78));
  g.S32(count, 0);
  const auto add = [&](uint32_t id) {
    if (int32_t(id) / kKindUnit == kDropTable) AddUnique(g, id, kMaxTables, count, 4, tables);
  };
  uint32_t mission = g.L32(gm + 0xB4);
  const uint32_t ids = g.L32(mission + 0x20), ids_end = ids + g.L32(mission + 0x1C) * 4;
  for (uint32_t p = ids; p != ids_end; p += 4) add(g.L32(p));
  mission = g.L32(gm + 0xB4);
  const uint32_t objects = g.L32(mission + 0x18), objects_end = objects + g.L32(mission + 0x14) * 20;
  for (uint32_t p = objects; p != objects_end; p += 20)
    for (uint32_t i = 0; i < 3; ++i) add(g.L32(p + 8 + i * 4));
  g.Call(fn::f_82174908, g.L32(count), 4u, tables);  // sort
  for (uint32_t i = 0; i != g.L32(count); ++i) {
    g.Call(fn::sprintf_, name, 0x820020C8u, g.L32(tables + i * 4));  // "RANDITEM\%d.RIT"
    g.Call(fn::RandomItemTableSet_Add, g.L32(self + 0x5C), name, g.L32(tables + i * 4));
  }

  g.Call(fn::Cursor_PreloadEffects, g.L32(self + kStageCursor));
  constexpr uint32_t kLayoutMap = 0x1C;  // the layout table's map id
  g.Call(fn::sprintf_, name, kStrArchive, uint32_t(g.LS32(g.L32(self + kStageLayout) + kLayoutMap) / 100));
  const uint32_t map_archive = OpenArchive(g, name);
  UseArchive(g, map_archive);
  const uint32_t map_path =
      g.Call(fn::f_82173CF8, g.L32(g.L32(self + kStageLayout) + kLayoutMap), 0x820020B4u);  // ".MAP"
  for (uint32_t i = 0;; ++i) {
    const uint8_t c = g.L8(map_path + i);
    g.S8(name + i, c);
    if (c == 0) break;
  }
  const uint32_t xxm =
      g.Call(fn::f_82173CF8, g.L32(g.L32(self + kStageLayout) + kLayoutMap), 0x820020ACu);  // ".XXM"
  g.Call(fn::f_820F3078, g.L32(self + kStageMapTerrain), name, xxm);
  g.Call(fn::Terrain_SetDrawObject, g.L32(self + kStageTerrain));
  g.S32(g.L32(0x825E2344) + 0x16C, 0);

  if (const uint32_t scene = FindScene(g, g.L32(g.L32(gm + 0xB4) + 8))) {
    g.Call(fn::f_82173C48, scene);
    g.Call(fn::f_820FC2F8, g.L32(self + kStage40), scene);
    g.Call(fn::f_820C7D68, g.L32(gm + 0x18), scene);
    UseArchiveMemory(g, 4);
    g.Call(fn::f_820C8708, g.L32(gm + 0x1C), scene);
    g.Virtual(g.L32(kTextures), kSceneRelease, scene);
  } else {
    UseArchiveMemory(g, 4);
  }

  g.Call(fn::sprintf_, name, 0x8200209Cu, 0x820020A0u);  // "%s", "ICON\ETC\"
  g.Call(fn::f_820F2F88, g.L32(self + kStageImpulseTerrain), name);
  CloseArchive(g, map_archive);
  g.Call(fn::sprintf_, name, kStrArchive, kImpulseMap / 100);
  const uint32_t impulse_archive = OpenArchive(g, name);
  UseArchive(g, impulse_archive);
  if (const uint32_t scene = FindScene(g, kImpulseMap)) {
    g.Call(fn::f_820C7D68, g.L32(self + kStageScene), scene);
    g.S32(g.L32(self + kStageScene) + 8, 1);
    g.Virtual(g.L32(kTextures), kSceneRelease, scene);
  }
  UseArchiveMemory(g, 4);
  CloseArchive(g, impulse_archive);
}

// BattleStage_LoadUnits: the units placed on the map (+54) and their records (+58), each put in the unit
// list; the characters among them, sorted, go to the UI's face loader.
void Native_BattleStage_LoadUnits(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x4B0);
  constexpr uint32_t kMaxIds = 262;
  const uint32_t count = frame.At(0x50), ids = frame.At(0x60);
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  UseArchiveMemory(g, 2);
  const uint32_t mission = g.L32(gm + 0xB4);
  g.Call(fn::f_821204E8, g.L32(self + 0x54), g.L32(mission + 0x6C), g.L32(mission + 0xC), g.L32(mission + 0x10));
  g.Call(fn::f_82120290, g.L32(self + 0x54));
  g.Call(fn::f_821209D0, g.L32(self + kStageUnits), 1u, 1u);
  g.S32(count, 0);
  g.Call(fn::memset_, ids, 0u, kMaxIds * 4);
  const int32_t units = g.LS32(g.L32(self + kStageUnits) + 8);
  for (int32_t i = 0; i < units; ++i) {
    const uint32_t unit = g.Call(fn::TableRecords_At, g.L32(self + kStageUnits) + 4, i);
    if (unit == 0) continue;
    g.Call(fn::UnitList_Add, g.L32(self + kStageUnitList), unit);
    AddUnique(g, g.Call(fn::BattleUnit_CharId, unit), kMaxIds, count, 4, ids);
  }
  g.Call(fn::f_82174908, g.L32(count), 4u, ids);  // sort
  g.Call(fn::UIRes_SetIdList, ids, g.L32(count));
}

// BattleStage_LoadUiAndSounds: the "Battle" UI pages, the battle UI, every sound the units' weapons
// (+88..+E4 of their data) and the skills (+10) name plus a fixed list, then the map objects from
// THING.xaf, each put in the unit list.
void Native_BattleStage_LoadUiAndSounds(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x4D0);
  constexpr uint32_t kMaxSounds = 256;
  static constexpr uint32_t kFixedSounds[] = {5010023, 5010024, 5010047, 5010009,
                                              5010015, 5030050, 5010085, 5010062};
  static constexpr uint32_t kNamedSounds[] = {
      0x8200214C,  // "1714740", and on to
      0x82002144, 0x8200213C, 0x82002134, 0x8200212C, 0x82002124, 0x8200211C,
      0x82002114,  // "1714810"
      0x8200210C,  // "5020012"
      0x82001AB4,  // "5020003"
      0x82002104,  // "5030058"
      0x820020FC,  // "5030043"
      0x820020F4,  // "5020007"
      0x820020EC,  // "5010083"
      0x820020E4,  // "5020010"
  };
  const uint32_t count = frame.At(0x50), name = frame.At(0x60), sounds = frame.At(0x80);

  g.Call(fn::GetProcessHeap);
  g.Call(fn::f_821F5E80, g.L32(g.Call(fn::GlobalManager_Get) + 0xE8), 0x8200215Cu);  // "Battle"
  g.Call(fn::GetProcessHeap);
  UseArchiveMemory(g, 4);
  g.Call(fn::IconManager_LoadAll, g.L32(g.Call(fn::GlobalManager_Get) + 0x114));
  g.Call(fn::BattleUI_Load, g.L32(self + kStageUi));
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  g.Call(fn::EmptyFunction, g.L32(gm + 0xA8));
  UseArchiveMemory(g, 2);

  g.S32(count, 0);
  g.Call(fn::memset_, sounds, 0u, kMaxSounds * 4);
  const auto add = [&](uint32_t id) { AddUnique(g, id, kMaxSounds, count, 4, sounds); };
  const int32_t units = g.LS32(g.L32(self + kStageUnits) + 8);
  for (int32_t i = 0; i < units; ++i) {
    const uint32_t unit = g.Call(fn::TableRecords_At, g.L32(self + kStageUnits) + 4, i);
    if (unit == 0) continue;
    const uint32_t data = g.L32(g.L32(unit + 0x2A0) + 4);
    if (data == 0) continue;
    for (uint32_t k = 0; k < 24; ++k) {
      const uint32_t id = g.L32(data + 0x88 + k * 4);
      if (int32_t(id) > 0) add(id);
    }
  }
  const uint32_t skills = g.Call(fn::f_820C9A80, g.L32(gm + 0xC0));
  const uint32_t skills_end = g.Call(fn::f_820C9810, g.L32(gm + 0xC0)) * 24 + skills;
  for (uint32_t skill = skills; skill < skills_end; skill += 24) {
    const uint32_t id = g.L32(skill + 0x10);
    if (int32_t(id) > 0) add(id);
  }
  for (const uint32_t id : kFixedSounds) add(id);
  for (uint32_t i = 0; i < 4; ++i) g.S64(name + i * 8, 0);
  for (int32_t i = 0; i < g.LS32(count); ++i) {
    g.Call(fn::sprintf_, name, 0x82002154u, g.L32(sounds + uint32_t(i) * 4));  // "%07d"
    g.Call(fn::f_8217CF60, g.L32(kSounds), name);
  }
  for (const uint32_t sound : kNamedSounds) g.Call(fn::f_8217CF60, g.L32(kSounds), sound);

  const uint32_t things = OpenArchive(g, 0x820020D8u);  // "THING.xaf"
  UseArchive(g, things);
  const uint32_t mission = g.L32(gm + 0xB4);
  g.Call(fn::f_82122558, g.L32(self + kStageObjects), g.L32(mission + 0x14), g.L32(mission + 0x18));
  g.Call(fn::f_82122328, g.L32(self + kStageObjects));
  const int32_t objects = g.LS32(g.L32(self + kStageObjects) + 8);
  for (int32_t i = 0; i < objects; ++i) {
    const uint32_t object = g.Call(fn::TableRecords_At, g.L32(self + kStageObjects) + 4, i);
    if (object) g.Call(fn::UnitList_Add, g.L32(self + kStageUnitList), object);
  }
  g.Call(fn::f_8211A720, g.L32(self + 0x34));
  CloseArchive(g, things);
  if (const uint32_t indicators = g.L32(self + 0x48)) g.Call(fn::f_8212EF88, indicators);
}

// BattleStage_PreloadEffects: makes copies of every effect the battle can need ahead of time: a fixed
// table, the effects of items 301..303 (one copy, then twenty), six more (three copies at least), and
// the units': their +4 bone's effect once each, their attack's (+64..+6C two copies, six for the ranged
// kinds 2 and 3; +70, +74 two) and the skills' (+C, one).
void Native_BattleStage_PreloadEffects(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x5B0);
  struct Preload {
    uint32_t effect;
    int32_t copies;
  };
  static constexpr Preload kFixed[] = {
      {667900, 1},  {361300, 20}, {620000, 24}, {606600, 24}, {606700, 24}, {620100, 24}, {621300, 24},
      {638000, 1},  {606800, 24}, {361400, 1},  {665000, 24}, {665100, 24}, {665200, 24}, {669400, 2},
      {669500, 2},  {669600, 2},  {600700, 3},  {601500, 3},  {600600, 3},  {608000, 24}, {608100, 24},
      {608200, 24}, {608300, 24}, {608400, 24}, {607900, 1},  {361500, 4},
  };
  constexpr Preload kItems[] = {{301, 1}, {302, 20}, {303, 20}};
  constexpr uint32_t kExtraIds = 0x8200205C;  // six effect ids
  constexpr uint32_t kMaxEffects = 128;
  const uint32_t count = frame.At(0x50), list = frame.At(0x130);  // {effect, copies} pairs

  g.Call(fn::f_820CB298, g.L32(self + kStageUnitList));
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  UseArchiveMemory(g, 3);
  const uint32_t effects = g.L32(kEffects);
  const auto preload = [&](uint32_t effect) { g.Call(fn::f_820CD160, effects, effect, 0u); };
  const auto clear = [&] {
    g.S32(count, 0);
    g.Call(fn::memset_, list, 0u, kMaxEffects * 8);
  };
  const auto preload_list = [&] {
    for (int32_t i = 0; i < g.LS32(count); ++i) {
      const uint32_t pair = list + uint32_t(i) * 8;
      if (g.LS32(pair) <= 0) continue;
      for (int32_t k = 0; k < g.LS32(pair + 4); ++k) preload(g.L32(pair));
    }
  };
  for (const Preload& p : kFixed)
    for (int32_t k = 0; k < p.copies; ++k) preload(p.effect);

  clear();
  for (const Preload& item : kItems) {
    const uint32_t record = g.Call(fn::f_820C9B68, g.L32(gm + 0xC0), item.effect);
    if (record == 0) continue;
    for (const uint32_t offset : {0x10u, 0x14u}) {
      const uint32_t effect = g.L32(record + offset);
      if (int32_t(effect) <= 0) continue;
      const uint32_t n = g.L32(count);
      g.S32(count, n + 1);
      g.S32(list + n * 8, effect);
      g.S32(list + n * 8 + 4, uint32_t(item.copies));
    }
  }
  preload_list();

  clear();
  // The effect in the list; its copies' address, or 0 when the list is full.
  const auto add = [&](uint32_t effect) {
    const int32_t i = AddUnique(g, effect, kMaxEffects, count, 8, list);
    return i < 0 ? 0u : list + uint32_t(i) * 8 + 4;
  };
  const auto at_least = [&](uint32_t effect, int32_t copies) {
    const uint32_t p = add(effect);
    if (p != 0 && g.LS32(p) < copies) g.S32(p, uint32_t(copies));
  };
  for (uint32_t i = 0; i < 6; ++i) {
    const uint32_t effect = g.L32(kExtraIds + i * 4);
    if (int32_t(effect) > 0) at_least(effect, 3);
  }
  const uint32_t units = g.L32(self + kStageUnits);
  const uint32_t first = g.L32(units + 0xC), end = g.L32(units + 8) * kUnitSize + first;
  for (uint32_t unit = first; unit != end; unit += kUnitSize) {
    const uint32_t bone_effect = g.Call(fn::BattleUnit_Bone4, unit);
    if (int32_t(bone_effect) > 0)
      if (const uint32_t p = add(bone_effect)) g.S32(p, g.L32(p) + 1);
    const uint32_t data = g.L32(g.L32(unit + 0x2A0) + 4);
    if (data == 0) continue;
    const int32_t range = g.LS8(g.Call(fn::BattleUnit_AttackRange, unit));
    const int32_t copies = range == 2 || range == 3 ? 6 : 2;
    for (const uint32_t offset : {0x64u, 0x68u, 0x6Cu}) at_least(g.L32(data + offset), copies);
    for (const uint32_t offset : {0x70u, 0x74u}) at_least(g.L32(data + offset), 2);
  }
  const uint32_t skills = g.Call(fn::f_820C9A80, g.L32(gm + 0xC0));
  const uint32_t skills_end = g.Call(fn::f_820C9810, g.L32(gm + 0xC0)) * 24 + skills;
  for (uint32_t skill = skills; skill < skills_end; skill += 24) {
    const uint32_t effect = g.L32(skill + 0xC);
    if (int32_t(effect) > 0) at_least(effect, 1);
  }
  preload_list();
}

// BattleStage_PlaceUnits: every unit the mission places (0x34-byte records, area at +2D) and every map
// object (0x14 bytes, area at +4) goes to a random tile of its area, turned as the tile says, or to
// (20, 40, 20) without one; records with the top flag of +30 stay where they are.
void Native_BattleStage_PlaceUnits(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xC0);
  constexpr uint32_t kFlags = 0x30, kNotPlaced = 0x80000000u;
  const uint32_t nowhere = frame.At(0x50), position = frame.At(0x60), facing = frame.At(0x70);
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  g.Call(fn::f_821289C8, 0u);
  g.SF(nowhere, 20.0f);
  g.SF(nowhere + 4, 40.0f);
  g.SF(nowhere + 8, 20.0f);
  g.S32(nowhere + 12, 0);
  const auto place = [&](uint32_t record, uint32_t area_id) {
    if (const uint32_t area = FindById(g, g.L32(self + kStageLayout), area_id)) {
      const int32_t tile = int32_t(g.Call(fn::Map_PickRandomTile, area));
      if (tile >= 0) {
        const uint32_t at = g.L32(area + 4) + uint32_t(tile) * 4;
        g.Call(fn::Terrain_TileToWorld, g.L32(self + kStageTerrain), g.LS8(at), g.LS8(at + 1), position);
        g.Call(fn::f_8211CD68, record, position);
        const uint32_t turn = g.Call(fn::f_821286F0, facing, g.L32(area + 4) + uint32_t(tile) * 4);
        g.Call(fn::f_8211CFA8, record, turn);
        return;
      }
    }
    g.Call(fn::f_8211CD68, record, nowhere);
  };
  uint32_t mission = g.L32(gm + 0xB4);
  uint32_t entry = g.L32(mission + 0x10);
  uint32_t end = g.L32(mission + 0xC) * 0x34 + entry;
  for (; entry != end; entry += 0x34) {
    const uint32_t unit = FindById(g, g.L32(self + kStageUnits), g.L32(entry));
    if (unit == 0 || (g.L32(unit + kFlags) & kNotPlaced)) continue;
    place(unit, uint32_t(g.LS8(entry + 0x2D)));
  }
  mission = g.L32(gm + 0xB4);
  entry = g.L32(mission + 0x18);
  end = g.L32(mission + 0x14) * 0x14 + entry;
  for (; entry != end; entry += 0x14) {
    const uint32_t object = FindById(g, g.L32(self + kStageObjects), g.L32(entry) & 0xFFFFF);
    if (object == 0 || (g.L32(object + kFlags) & kNotPlaced)) continue;
    place(object, g.L32(entry + 4));
  }
  g.Call(fn::AiPlan_MarkDone, g.L32(0x825E1FCC));
}

// BattleStage_ClearObjectTileFlags: the unit list marks the tiles taken; the ones under map objects that
// do not block (+74 == 0) are freed again (tile flag 40).
void Native_BattleStage_ClearObjectTileFlags(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  constexpr uint32_t kTileTaken = 0x40;
  g.Call(fn::f_8211D398, g.L32(self + kStageUnitList));
  const int32_t count = g.LS32(g.L32(self + kStageObjects) + 8);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t object = g.Call(fn::TableRecords_At, g.L32(self + kStageObjects) + 4, i);
    if (object == 0 || g.L32(object + 0x74) != 0) continue;
    const uint32_t tile = g.Call(fn::Terrain_TileAtWorld, g.L32(self + kStageMapTerrain), object + 0x10);
    if (tile == 0) continue;
    const uint32_t flags = g.L8(tile);
    if (flags & kTileTaken) g.S8(tile, flags & ~kTileTaken);
  }
}

// BattleStage_LoadAll: the whole of a battle's loading, in order, on the loading thread. The texture
// manager's +228/+224 name the stage as the one loading meanwhile.
void Native_BattleStage_LoadAll(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  constexpr uint32_t kLoading = 0x224, kLoadingOwner = 0x228;
  g.S32(self + 0x90, 1);
  while (g.Call(fn::f_8217A780, g.L32(kFiles)) == 0) {
  }
  uint32_t textures = g.L32(kTextures);
  const uint32_t owner = g.L32(textures + kLoadingOwner);
  if (owner != 0 && owner != self) {
    g.S32(textures + kLoading, 0);
  } else {
    g.S32(textures + kLoadingOwner, self);
    g.S32(textures + kLoading, 1);
  }
  const auto step_done = [&] {  // the heap checks between the steps, empty in this build
    g.Call(fn::GetProcessHeap);
    g.Call(fn::GetProcessHeap);
  };
  g.Call(fn::GetProcessHeap);
  g.Call(fn::Progress_ClearRuntime, g.L32(g.Call(fn::GlobalManager_Get) + 0xC4));
  step_done();
  for (const Guest* step : {&fn::BattleStage_LoadCpn, &fn::BattleStage_LoadMlf, &fn::BattleStage_LoadMap,
                            &fn::BattleStage_InitView, &fn::BattleStage_LoadUnits,
                            &fn::BattleStage_LoadUiAndSounds, &fn::BattleStage_PreloadEffects}) {
    g.Call(*step, self);
    step_done();
  }
  g.Call(fn::GlobalManager_Get);
  g.Call(fn::f_820CD1C8, g.L32(kEffects));
  g.Call(fn::f_82173D78);
  g.Call(fn::Sf3Audio_LoadSfxWav, g.L32(kSounds));
  step_done();
  g.Call(fn::f_82118408, g.L32(self + 0xC));
  step_done();
  for (const Guest* step :
       {&fn::BattleStage_PlaceUnits, &fn::BattleStage_ClearObjectTileFlags, &fn::BattleStage_StartBattle}) {
    g.Call(*step, self);
    step_done();
  }
  textures = g.L32(kTextures);
  if (g.L32(textures + kLoadingOwner) != self) return;
  g.S32(textures + kLoadingOwner, 0);
  g.S32(textures + kLoading, 0);
}

// BattleStage_DrawMap: the terrain, the units (blended over the map, added on the impulse map), the
// second effect object while its gate is set, and the map objects.
void Native_BattleStage_DrawMap(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  constexpr uint32_t kBlendSrcAlpha = 6, kBlendInvSrcAlpha = 7, kBlendZero = 0;
  if (const uint32_t terrain = g.L32(self + kStageTerrain)) g.Call(fn::f_820F31D0, terrain);
  if (g.L32(self + kStageUnits) != 0) {
    const bool map = g.L32(self + kStageTerrain) == g.L32(self + kStageMapTerrain);
    g.Call(fn::D3DDevice_SetRenderState_SrcBlend, g.L32(kDevice), kBlendSrcAlpha);
    g.Call(fn::D3DDevice_SetRenderState_DestBlend, g.L32(kDevice), map ? kBlendInvSrcAlpha : kBlendZero);
    g.Call(fn::f_82120AD8, g.L32(self + kStageUnits));
  }
  if (g.L32(g.L32(kEffects2Gate) + 0xBEC) != 0) g.Call(fn::f_820D3E10, g.L32(kEffects2));
  if (const uint32_t objects = g.L32(self + kStageObjects)) g.Call(fn::MapObject_Update, objects);
}

// BattleStage_Draw: unless +9C is set, the sky, the ground decals (+40), the tile highlight and the map;
// then on the normal map the +40 object's top layer and the overlays, on the impulse map GM+20 and the
// effects.
void Native_BattleStage_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  g.Call(fn::GlobalManager_Get);
  g.Call(fn::D3DDevice_SetRenderState_ZEnable, g.L32(kDevice), 1u);
  g.Call(fn::D3DDevice_SetRenderState_ZWriteEnable, g.L32(kDevice), 1u);
  g.Call(fn::D3DDevice_SetRenderState_SrcBlend, g.L32(kDevice), 6u);
  g.Call(fn::D3DDevice_SetRenderState_DestBlend, g.L32(kDevice), 7u);
  if (g.L32(self + kStageNoDraw) != 0) return;
  const auto draw_ground = [&] {
    const uint32_t decals = g.L32(self + kStage40);
    const uint32_t battle = Battle(g);
    g.Call(fn::f_820FAA30, decals);
    if (const uint32_t highlight = g.L32(battle + kStageHighlight)) g.Call(fn::f_8217C3D0, highlight);
  };
  if (g.L32(self + kStageTerrain) == g.L32(self + kStageMapTerrain)) {
    g.Call(fn::f_8218AD00, g.L32(kDevice), 0u);
    g.Call(fn::BattleStage_DrawSkybox, self);
    g.Call(fn::f_82174F10, g.L32(0x825E2344));
    draw_ground();
    g.Call(fn::f_8218B048, g.L32(kDevice));
    g.Call(fn::BattleStage_DrawMap, self);
    g.Call(fn::f_820FB498, g.L32(self + kStage40));
    g.Call(fn::BattleStage_DrawOverlays, self);
  } else {
    g.Call(fn::BattleStage_DrawSkybox, self);
    draw_ground();
    g.Call(fn::BattleStage_DrawMap, self);
    if (const uint32_t p = g.L32(g.Call(fn::GlobalManager_Get) + 0x20)) g.Call(fn::f_8212E740, p);
    g.Call(fn::f_820CD668, g.L32(kEffects));
  }
}

// BattleStage_Update (dt): dt doubled while RT is held and the stage is loaded (+90), LB cycling the
// billboards, dt scaled by the time track (+98); then the camera, the lights, the stage's own parts, the
// battle flow, the boost points and the UI.
void Native_BattleStage_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0x90);
  constexpr uint32_t kButtonFast = 9, kButtonBillboards = 3;
  const uint32_t scale = frame.At(0x50), look = frame.At(0x60);
  const uint32_t gm = g.Call(fn::GlobalManager_Get);
  if (g.L32(self + 0x90) != 0 &&
      g.Call(fn::Input_IsHeld, g.L32(g.Call(fn::GlobalManager_Get)), kButtonFast, 0u) != 0)
    dt *= 2.0f;
  if (g.Call(fn::Input_IsPressed, g.L32(g.Call(fn::GlobalManager_Get)), kButtonBillboards, 0u) != 0)
    g.Call(fn::BattleStage_CycleBillboardMode, self);
  if (const uint32_t track = g.L32(self + 0x98)) {
    g.Call(fn::TimeScaleTrack_Advance, track, dt);
    g.Call(fn::TimeScaleTrack_Value, g.L32(self + 0x98), scale);
    dt = g.LF(scale) * dt;
  }
  if (const uint32_t p = g.L32(g.Call(fn::GlobalManager_Get) + 0x28)) g.Call(fn::f_820C7730, p, dt);
  if (g.L32(gm + 0x14) != 0) {
    g.Call(fn::f_820C7298, look, g.L32(gm), 0u);
    g.Call(fn::f_820C5D50, g.L32(gm + 0x14), g.LF(look));
    g.Call(fn::f_820C5F18, g.L32(gm + 0x14), dt);
  }
  if (const uint32_t scene = g.L32(gm + 0x18)) g.Call(fn::f_820C7F28, scene, dt);
  if (const uint32_t scene = g.L32(self + kStageScene)) g.Call(fn::f_820C7F28, scene, dt);
  g.Call(fn::BattleStage_UpdateCamera, self, dt);
  g.Call(fn::BattleStage_UpdateObjects, self, dt);
  g.Call(fn::BattleStage_UpdateEffects, self, dt);
  if (const uint32_t p = g.L32(g.Call(fn::GlobalManager_Get) + 8)) g.Call(fn::f_821233C0, p, dt);
  g.Call(fn::BattleStage_UpdateFlow, self, dt);
  g.Call(fn::BattleStage_UpdateBoostPoints, self, dt);
  g.Call(fn::BattleStage_UpdateLate, self, dt);
  g.Call(fn::TargetCurve_Update, g.L32(0x825E1FC0), dt);
}

// --- The battle cursor (battle+2C) ----------------------------------------------------------------
// +0 its position, +10 shown, +20/+24 its two effects, +28 its tile highlight, +2C/+2D its tile, +30 the
// tile's centre, and while it slides to the centre (+44 set): +40 started, +50 from, +60 to, +70 the time.
// +74 is the argument of the tile-change callback.

namespace {

constexpr uint32_t kCursorShown = 0x10, kCursorEffect = 0x20, kCursorEffect2 = 0x24, kCursorHighlight = 0x28;
constexpr uint32_t kCursorTile = 0x2C, kCursorCentre = 0x30, kCursorSnapStarted = 0x40, kCursorSnap = 0x44;
constexpr uint32_t kCursorFrom = 0x50, kCursorTo = 0x60, kCursorSnapTime = 0x70, kCursorArg = 0x74;

}  // namespace

// (cursor, drop the old, new tile or 0): the green or, on a tile without flag 80, red highlight.
void Native_Cursor_UpdateHighlight(Env g) {
  const uint32_t self = g.ctx.r3.u32, drop = g.ctx.r4.u32, tile = g.ctx.r5.u32;
  Frame frame(g, 0x80);
  constexpr uint32_t kGreen = 0x7F00FF00, kRed = 0x7FFF0000;
  const uint32_t highlights = g.L32(Battle(g) + kStageHighlight);
  const uint32_t terrain = g.L32(Battle(g) + kStageTerrain);
  if (drop != 0) {
    if (const uint32_t old = g.L32(self + kCursorHighlight)) {
      g.Call(fn::TileHighlight_Remove, highlights, old);
      g.S32(self + kCursorHighlight, 0);
    }
  }
  if (tile == 0) return;
  const uint32_t at = g.Call(fn::Terrain_TileAt, terrain, g.LS8(tile), g.LS8(tile + 1));
  const uint32_t colour = g.L8(at) & 0x80 ? kGreen : kRed;
  g.S32(self + kCursorHighlight, g.Call(fn::TileHighlight_Add, highlights, 1u, 0u, colour, tile));
}

void Native_Cursor_Init(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  g.Call(fn::Cursor_Clear, self);
  g.S32(self + kCursorHighlight, 0);
  g.S32(self + kCursorSnapStarted, 0);
  g.S32(self + kCursorSnap, 0);
  g.SF(self + kCursorSnapTime, 0.0f);
  g.S16(self + kCursorTile, 0);
  for (const uint32_t offset : {kCursorCentre, kCursorFrom, kCursorTo}) g.SV(self + offset, Vec{});
  g.Ret(self);
}

// (cursor, shown, callback, its argument): on a change, makes or removes the two effects and the tile
// highlight, then callback(tile left or 0, tile entered or 0, argument).
void Native_Cursor_SetVisible(Env g) {
  const uint32_t self = g.ctx.r3.u32, shown = g.ctx.r4.u32, callback = g.ctx.r5.u32, arg = g.ctx.r6.u32;
  Frame frame(g, 0x90);
  constexpr uint32_t kEffectStart = 0x28, kEffectStop = 0x2C, kEffectKeep = 0x148;
  if (g.L32(self + kCursorShown) == shown) return;
  g.Call(fn::Cursor_SetVisibleFlag, self, shown);
  uint32_t left = 0, entered = 0;
  if (g.L32(self + kCursorShown) != 0) {
    entered = self + kCursorTile;
    g.S32(self + kCursorEffect, g.Call(fn::f_820CCFA8, g.L32(kEffects), 667800u));
    g.S32(self + kCursorEffect2, g.Call(fn::f_820CCFA8, g.L32(kEffects), 667900u));
    for (const uint32_t field : {kCursorEffect, kCursorEffect2}) {
      const uint32_t effect = g.L32(self + field);
      if (effect == 0) continue;
      g.Virtual(effect, kEffectStart, 1u, 1u);
      g.S32(g.L32(self + field) + kEffectKeep, 1);
    }
    g.Call(fn::Cursor_UpdateEffects, self);
  } else {
    left = self + kCursorTile;
    for (const uint32_t field : {kCursorEffect, kCursorEffect2}) {
      const uint32_t effect = g.L32(self + field);
      if (effect == 0) continue;
      g.Virtual(effect, kEffectStop);
      g.S32(self + field, 0);
    }
  }
  g.Call(fn::Cursor_UpdateHighlight, self, left, entered);
  if (callback != 0) g.Pointer(callback, left, entered, arg);
}

// (cursor, position, tile centre, tile): there, and about to slide to the centre.
void Native_Cursor_SetPosition(Env g) {
  const uint32_t self = g.ctx.r3.u32, position = g.ctx.r4.u32, centre = g.ctx.r5.u32, tile = g.ctx.r6.u32;
  Frame frame(g, 0x80);
  g.Call(fn::GlobalManager_Get);
  g.SV(self, g.LV(position));
  g.Call(fn::Cursor_UpdateEffects, self);
  g.SV(self + kCursorCentre, g.LV(centre));
  g.S8(self + kCursorTile, g.L8(tile));
  g.S8(self + kCursorTile + 1, g.L8(tile + 1));
  g.S32(self + kCursorSnap, 1);
  g.S32(self + kCursorSnapStarted, 0);
}

// (cursor, position, validate, on change, argument): validate(position, &height, &centre, &tile) decides;
// if it accepts, the cursor goes there at that height, and when shown and on another tile the highlight
// follows and on change(old tile, new tile, argument) runs. Returns validate's answer.
void Native_Cursor_TryMove(Env g) {
  const uint32_t self = g.ctx.r3.u32, position = g.ctx.r4.u32, validate = g.ctx.r5.u32;
  const uint32_t on_change = g.ctx.r6.u32, arg = g.ctx.r7.u32;
  Frame frame(g, 0xB0);
  const uint32_t tile = frame.At(0x50), old_tile = frame.At(0x52), height = frame.At(0x54);
  const uint32_t target = frame.At(0x60), centre = frame.At(0x70);
  g.S32(self + kCursorArg, arg);
  const uint32_t accepted = g.Pointer(validate, position, height, centre, tile);
  if (accepted != 0) {
    g.S16(old_tile, g.L16(self + kCursorTile));
    g.SV(target, g.LV(position));
    g.SF(target + 4, g.LF(height));
    g.Call(fn::Cursor_SetPosition, self, target, centre, tile);
    if (g.L32(self + kCursorShown) != 0 && g.Call(fn::f_82173858, old_tile, tile) == 0) {
      g.Call(fn::Cursor_UpdateHighlight, self, old_tile, tile);
      if (on_change != 0) g.Pointer(on_change, old_tile, tile, arg);
    }
  }
  g.Call(fn::Cursor_UpdateEffects, self);
  g.Ret(accepted);
}

// (cursor, delta, validate, on change, stick, argument): tries position + delta. If that is refused and
// lies on another tile, it steps on from the edge of the present one, tile by tile, in the stick's main
// direction (over the text table's +3824 dead zone, at most its +3828 steps); then the delta's x and z
// parts alone.
void Native_Cursor_MoveBy(Env g) {
  const uint32_t self = g.ctx.r3.u32, delta = g.ctx.r4.u32, validate = g.ctx.r5.u32;
  const uint32_t on_change = g.ctx.r6.u32, stick = g.ctx.r7.u32, arg = g.ctx.r8.u32;
  Frame frame(g, 0x170);
  constexpr float kEdge = 0.1f;
  const float dead_zone = g.LF(g.L32(g.Call(fn::GlobalManager_Get) + 0xC0) + 0x3824);
  const int32_t max_steps = g.LS32(g.L32(g.Call(fn::GlobalManager_Get) + 0xC0) + 0x3828);
  const uint32_t terrain = g.L32(Battle(g) + kStageTerrain);
  const uint32_t from_z = frame.At(0x5C), from_x = frame.At(0x60), step = frame.At(0x70), probe = frame.At(0x80);
  const uint32_t to_x = frame.At(0x90), to_z = frame.At(0x98), whole = frame.At(0xB0), parts = frame.At(0xC0);
  const uint32_t low = frame.At(0xE0), high = frame.At(0xF0);

  const float x = g.LF(self), y = g.LF(self + 4), z = g.LF(self + 8);
  const float dx = g.LF(delta), dy = g.LF(delta + 4), dz = g.LF(delta + 8);
  const auto put = [&](uint32_t to, float px, float py, float pz) {
    g.SF(to, px);
    g.SF(to + 4, py);
    g.SF(to + 8, pz);
  };
  put(whole, x + dx, y + dy, z + dz);
  put(parts, x + dx, y + 0.0f, z + 0.0f);
  put(parts + 0x10, x + 0.0f, y + 0.0f, z + dz);
  const auto try_move = [&](uint32_t to) {
    return g.Call(fn::Cursor_TryMove, self, to, validate, on_change, arg) != 0;
  };
  if (try_move(whole)) return;

  const float tile_x = g.LF(terrain + 8), tile_z = g.LF(terrain + 0xC);
  g.SV(probe, g.LV(self));
  g.SV(step, Vec{});
  g.Call(fn::Terrain_WorldToTile, terrain, probe, from_x, from_z);
  g.Call(fn::Terrain_WorldToTile, terrain, whole, to_x, to_z);
  g.Call(fn::Terrain_TileBounds, terrain, g.L32(from_x), g.L32(from_z), low, high);
  // One axis (byte offset in the vectors): the step and the first probe past the tile's edge.
  const auto aim = [&](uint32_t axis, int32_t from, int32_t to, float size) {
    const float push = g.LF(stick + axis);
    if (to > from && push > dead_zone) {
      g.SF(step + axis, size);
      g.SF(probe + axis, g.LF(high + axis) + kEdge);
      return true;
    }
    if (to < from && push < -dead_zone) {
      g.SF(step + axis, -size);
      g.SF(probe + axis, g.LF(low + axis) - kEdge);
      return true;
    }
    return false;
  };
  if (aim(0, g.LS32(from_x), g.LS32(to_x), tile_x) || aim(8, g.LS32(from_z), g.LS32(to_z), tile_z)) {
    for (int32_t i = 0; i < max_steps; ++i) {
      if (try_move(probe)) return;
      for (uint32_t k = 0; k < 16; k += 4) g.SF(probe + k, Flushed(Flushed(g.LF(probe + k)) + Flushed(g.LF(step + k))));
    }
  }
  for (uint32_t i = 0; i < 2; ++i)
    if (try_move(parts + i * 0x10)) return;
}

// (cursor, dt) while a slide is due: from where the cursor is to its tile's centre in a tenth of a
// second, straight. Returns Cursor_TryMove's answer, 0 when nothing is due.
void Native_Cursor_UpdateSnap(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0x80);
  constexpr float kDuration = 0.1f, kRate = 10.0f;
  constexpr uint32_t kSnapToTile = 0x820E0400;  // Battle_SnapToTile
  if (g.L32(self + kCursorSnap) == 0) return g.Ret(0u);
  if (g.L32(self + kCursorSnapStarted) == 0) {
    g.SV(self + kCursorFrom, g.LV(self));
    const uint32_t to = g.Call(fn::Cursor_Position, self);
    g.SV(self + kCursorTo, g.LV(to));
    g.S32(self + kCursorSnapStarted, 1);
    g.SF(self + kCursorSnapTime, 0.0f);
  }
  const uint32_t position = frame.At(0x50);
  const float time = dt + g.LF(self + kCursorSnapTime);
  g.SF(self + kCursorSnapTime, time);
  if (time < kDuration) {
    const float part = time * kRate;
    for (uint32_t k = 0; k < 12; k += 4) {
      const float from = g.LF(self + kCursorFrom + k);
      const float way = g.LF(self + kCursorTo + k) - from;
      const float done = way * part;
      g.SF(position + k, from + done);
    }
  } else {
    g.S32(self + kCursorSnap, 0);
    g.SV(position, g.LV(self + kCursorTo));
  }
  g.Call(fn::Cursor_TryMove, self, position, kSnapToTile, 0u, 0u);
}

void Native_Cursor_Clear(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  g.S32(self + kCursorShown, 0);
  g.SV(self, Vec{});
}

// --- Texts of a skill and a unit ------------------------------------------------------------------

// (x, y, entry, -, colour, affordable): the skill's name (id at +1), its cost +8 with its label (text
// 0x27CD for the kind with flag 10000000, else 0x2728) when it has one, in red when not affordable, and
// its description below.
void Native_SkillMenu_DrawEntry(Env g) {
  const float x = float(g.ctx.f1.f64), y = float(g.ctx.f2.f64);
  const uint32_t entry = g.ctx.r5.u32, colour = g.ctx.r7.u32, affordable = g.ctx.r8.u32;
  Frame frame(g, 0x110);
  constexpr uint32_t kLeft = 0, kRight = 2, kOtherCost = 0x10000000, kCostRed = 0xC8E6000A;
  const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
  const uint32_t device = g.L32(g.Call(fn::GlobalManager_Get) + 4);
  DrawLine(g, device, x, y, g.Call(fn::f_820C9488, texts, g.LS8(entry + 1)), kLeft, colour);
  const bool other = (g.L32(entry + 0x14) & kOtherCost) != 0;
  const uint32_t label = Text(g, other ? 0x27CD : 0x2728);
  if (const int32_t cost = g.LS16(entry + 8)) {
    const float label_right = other ? x + 295.0f : float(x + 295.0f) - 20.0f;
    DrawLine(g, TextDevice(g), label_right, y, label, kRight, colour);
    const uint32_t cost_colour = affordable ? colour : kCostRed;
    const uint32_t number = frame.At(0x70);
    g.Call(fn::swprintf_, number, kFormatInt, cost);
    DrawLine(g, TextDevice(g), x + 320.0f, y, number, kRight, (cost_colour & 0xFFFFFF) | (colour & 0xFF000000));
  }
  const uint32_t about = g.Call(fn::f_820C94C0, g.L32(g.Call(fn::GlobalManager_Get) + 0xC0), g.LS8(entry + 1));
  DrawLine(g, TextDevice(g), x, y + 36.0f, about, kLeft, colour);
}

// (x, y, unit): its name, its element's icon, and level, HP and SP with their labels.
void Native_TargetInfo_DrawUnit(Env g) {
  const float x = float(g.ctx.f1.f64), y = float(g.ctx.f2.f64);
  const uint32_t unit = g.ctx.r5.u32;
  Frame frame(g, 0xBC0);
  constexpr uint32_t kWhite = 0xFFFFFFFF, kIconElement = 1;
  constexpr uint32_t kLabels = 0x820021AC, kNumbers = 0x82002188;  // three lines each
  const uint32_t rect = frame.At(0x70), text = frame.At(0x80), node = frame.At(0x280), image = frame.At(0x730);
  const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
  const uint32_t name = g.Call(fn::f_820C9368, texts, g.Call(fn::BattleUnit_CharId, unit));
  DrawLine(g, TextDevice(g), x, y, name, 0, kWhite);

  g.Call(fn::f_821FE3F8, node);
  g.Call(fn::f_821FDF08, image);
  g.SF(node + 0x1C, x + 156.0f);
  g.SF(node + 0x20, y - 3.0f);
  g.SF(node + 0x44, 20.0f);
  g.SF(node + 0x48, 20.0f);
  const uint32_t icons = g.L32(g.Call(fn::GlobalManager_Get) + 0x114);
  const uint32_t element = g.Call(fn::BattleUnit_Element, unit);
  g.Call(fn::f_821FE270, node, g.Call(fn::IconManager_ApplyIcon, icons, kIconElement, element, image, 0u));
  g.Call(fn::UINode_GetRootAndDispatch, node);

  const float line = y + 25.0f;
  uint32_t tables[3];
  for (uint32_t& t : tables) t = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
  const uint32_t sp = g.Call(fn::f_820C9770, tables[0], 0x2728u);
  const uint32_t hp = g.Call(fn::f_820C9770, tables[1], 0x2727u);
  const uint32_t level = g.Call(fn::f_820C9770, tables[2], 0x2726u);
  g.Call(fn::swprintf_, text, kLabels, level, hp, sp);
  g.Call(fn::Text_DrawMultiline, x, line, text, kWhite, 0u, 0u, 0.0f);
  const uint32_t max_sp = g.L32(unit + 0x27C), now_sp = g.L32(unit + 0x194);
  const uint32_t max_hp = g.L32(unit + 0x278), now_hp = g.L32(unit + 4);
  g.Call(fn::swprintf_, text, kNumbers, g.Call(fn::BattleUnit_Level, unit), now_hp, max_hp, now_sp, max_sp);
  g.SF(rect, x + 30.0f);
  g.SF(rect + 4, line);
  g.SF(rect + 8, 145.0f);
  g.SF(rect + 12, 0.0f);
  g.Call(fn::Text_DrawMultilineInRect, rect, text, kWhite, 1u, 1u, 0.0f);
  g.Call(fn::f_821FDB18, image);
  g.Call(fn::f_821FE148, node);
}

// --- The cursor panel (battle UI +1FBC): the unit list of the cursor mode -------------------------
// +18 its layout, +1C the info window, +20 the target info node, +44 two lists of 30 rows of 0x10 bytes
// {node, unit, selected, first list}, +40C the selected row of each list (-1 none).

namespace {

constexpr uint32_t kPanelLayout = 0x18, kPanelInfo = 0x1C, kPanelRows = 0x44, kPanelSelected = 0x40C;
constexpr uint32_t kRowsPerList = 30, kRowSize = 0x10;

uint32_t PanelRow(uint32_t panel, uint32_t list, uint32_t row) {
  return panel + kPanelRows + (list * kRowsPerList + row) * kRowSize;
}

}  // namespace

// (node, row): a row's draw: nothing without a unit; the selected one half again as large about its centre.
void Native_CursorPanelRow_Draw(Env g) {
  const uint32_t node = g.ctx.r3.u32, row = g.ctx.r4.u32;
  Frame frame(g, 0x90);
  constexpr uint32_t kDraw = 0x3C, kX = 0x1C, kY = 0x20, kWidth = 0x44, kHeight = 0x48;
  if (g.L32(row + 4) == 0) return;
  if (g.L32(row + 8) == 0) {
    g.Virtual(node, kDraw);
    return;
  }
  const uint8_t flags = g.L8(node + 0x40);
  const float x = g.LF(node + kX), y = g.LF(node + kY), w = g.LF(node + kWidth), h = g.LF(node + kHeight);
  const float big_w = float(double(w) * 1.5), big_h = float(double(h) * 1.5);
  const float off_x = w - big_w, off_y = h - big_h;
  g.S8(node + 0x40, flags);
  g.SF(node + kWidth, big_w);
  g.SF(node + kHeight, big_h);
  g.SF(node + kX, float(std::fma(double(off_x), 0.5, double(x))));
  g.SF(node + kY, float(std::fma(double(off_y), 0.5, double(y))));
  g.Virtual(node, kDraw);
  g.SF(node + kX, x);
  g.S8(node + 0x40, flags);
  g.SF(node + kY, y);
  g.SF(node + kWidth, w);
  g.SF(node + kHeight, h);
}

void Native_CursorPanel_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  constexpr uint32_t kVtable = 0x820021D8;
  g.Call(fn::f_821DDD10, self, 0u);
  g.S32(self, kVtable);
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t entry = self + 0x24 + i * 0x10;
    for (uint32_t k = 0; k < 12; k += 4) g.S32(entry + k, 0);
    g.S32(entry + 12, kNone);
  }
  for (uint32_t i = 0; i < 2 * kRowsPerList; ++i) {
    g.S32(PanelRow(self, 0, i), 0);
    g.S32(PanelRow(self, 0, i) + 4, 0);
  }
  g.S32(self + 0x408, 0);
  g.S32(self + 0x404, 1);
  g.S32(self + kPanelSelected, kNone);
  g.S32(self + kPanelSelected + 4, kNone);
  g.Ret(self);
}

// The target panel, the two lists (not in mode +4 == 1) with their selected rows marked, and the help bar
// (texts 0x3F0, 0x27C8, 0x2748).
void Native_CursorPanel_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  g.Call(fn::TargetPanel_Draw, g.L32(Battle(g) + kStageUi) + 0x624);
  g.S32(g.L32(self + kPanelInfo) + kNodeVisible, 0);
  for (uint32_t list = 0; list < 2; ++list) {
    for (uint32_t i = 0; i < kRowsPerList; ++i) {
      const uint32_t row = PanelRow(self, list, i);
      g.S32(row + 8, i == g.L32(self + kPanelSelected + list * 4));
      g.S32(g.L32(row) + kNodeVisible, 1);
    }
  }
  const bool show = g.L32(self + 4) != 1;
  for (uint32_t list = 1; list <= 2; ++list)
    g.S32(Child(g, g.L32(self + kPanelLayout), list) + kNodeVisible, show);
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(self + kPanelLayout));
  const uint32_t help = frame.At(0x50);  // {button, text} pairs
  static constexpr uint32_t kHints[3][2] = {{1, 0x3F0}, {5, 0x27C8}, {4, 0x2748}};
  for (uint32_t i = 0; i < 3; ++i) {
    g.S32(help + i * 8, kHints[i][0]);
    g.S32(help + i * 8 + 4, Text(g, kHints[i][1]));
  }
  g.Call(fn::UIHelpBar_Draw, g.L32(kHelpBar), help, 3u);
}

// (panel, list, units, count): the list's rows show these units, the rows after them none.
void Native_CursorPanel_FillList(Env g) {
  const uint32_t self = g.ctx.r3.u32, list = g.ctx.r4.u32, units = g.ctx.r5.u32;
  const int32_t count = g.ctx.r6.s32;
  Frame frame(g, 0x4C0);
  const uint32_t image = frame.At(0x50);
  g.Call(fn::f_821FDF08, image);
  for (uint32_t i = 0; i < kRowsPerList; ++i) {
    const uint32_t unit = int32_t(i) < count ? g.L32(units + i * 4) : 0;
    g.Call(fn::CursorPanelRow_SetUnit, PanelRow(self, list, i), unit);
  }
  g.Call(fn::f_821FDB18, image);
}

// Page "Battle", layout "0000001" with Cursor.uia: the info window (hidden), the target info node and the
// rows, which draw through the callbacks above; mode +8 = 0, hidden (+14).
void Native_CursorPanel_Load(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  constexpr uint32_t kDrawInfo = 0x820E4BF8, kDrawRow = 0x820E4B08;
  const uint32_t page = g.Call(fn::f_821F5B20, g.L32(g.Call(fn::GlobalManager_Get) + 0xE8), 0x8200215Cu);  // "Battle"
  const uint32_t layout = g.Call(fn::f_821F64F0, page, 0x82002218u);  // "0000001"
  g.S32(self + kPanelLayout, layout);
  g.Virtual(layout, 0x24, 0x8200220Cu);  // "Cursor.uia"
  g.S32(Child(g, Child(g, g.L32(self + kPanelLayout), 2), 1) + kNodeVisible, 0);
  g.S32(self + kPanelInfo, Child(g, g.L32(self + kPanelLayout), 0));
  const uint32_t info = g.Virtual(g.L32(self + kPanelLayout), 0x14, 0x820021F8u);  // "0_DUMMY_TargetInfo"
  g.S32(self + 0x20, info);
  g.S32(info + kNodeContext, self);
  g.S32(info + kNodeCallback, kDrawInfo);
  for (uint32_t list = 0; list < 2; ++list) {
    for (uint32_t i = 0; i < kRowsPerList; ++i) {
      const uint32_t node = Child(g, Child(g, Child(g, g.L32(self + kPanelLayout), list + 1), 0), i);
      const uint32_t row = PanelRow(self, list, i);
      g.S32(node + kNodeContext, row);
      g.S32(node + kNodeCallback, kDrawRow);
      g.S32(row, node);
      g.S32(row + 0xC, list == 0);
    }
  }
  g.S32(self + 8, 0);
  g.S32(self + 0x14, 1);
  g.Call(fn::CursorPanel_SeekAnim, self, 0u);
}

// (panel, n): the first n of the 30 row slots shown.
void Native_CursorPanel_SetRowCount(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t count = g.ctx.r4.s32;
  Frame frame(g, 0x70);
  for (uint32_t i = 0; i < kRowsPerList; ++i) {
    const uint32_t slot = Child(g, Child(g, Child(g, g.L32(self + kPanelLayout), 1), 1), i);
    g.S32(slot + kNodeVisible, int32_t(i) < count);
  }
}

// The billboards of the array destroyed (0x70 bytes each, back to their base vtable) and freed.
void Native_BillboardArray_Free(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  constexpr uint32_t kBaseVtable = 0x82002220, kBillboardSize = 0x70;
  if (g.L32(self + 8) == 0) return;
  for (int32_t i = 0; i < g.LS32(self + 0x10); ++i)
    g.S32(g.L32(self + 8) + uint32_t(i) * kBillboardSize, kBaseVtable);
  Free(g, g.L32(self + 8));
  g.S32(self + 8, 0);
  g.S32(self + 0x10, 0);
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
