// sf3 - the battle UI, native (retail build): 820EE600..820F2F88.
// The hooks and the check are in sf3_battleui.cpp.

#ifdef SF3_RETAIL

#include "sf3_battleui.h"

namespace sf3::battleui {

namespace {

constexpr uint32_t kAllocator = 0x825C8DB0;  // the game's allocator: [+0] new(size, 0, file, line), [+4] free

// Guest lists (vtable 82002B08): +C the first node; a node has the next node at +0, the item at +8.
constexpr uint32_t kListHead = 0xC;
constexpr uint32_t kNodeNext = 0x0, kNodeItem = 0x8;

// Object pools (the float pool, the billboard manager): the items at +8, their count at +10, the free list at +14.
constexpr uint32_t kPoolItems = 0x8, kPoolCount = 0x10, kPoolFree = 0x14;

// The billboard manager (owner +100): active billboards in the list at +38, the shared draw list at [+5C].
constexpr uint32_t kMgrFree = kPoolFree, kMgrActive = 0x38, kMgrDrawList = 0x5C;

// A billboard over a unit (0x1B0 bytes): position +10, active +34, unit +40, attach node +44, hud +48 (its float
// manager at +11C), snap to the unit next update +1A0, visible +1A4.
constexpr uint32_t kBbPosition = 0x10, kBbActive = 0x34, kBbUnit = 0x40, kBbAttach = 0x44, kBbHud = 0x48,
                   kBbFloats = 0x11C, kBbSnap = 0x1A0, kBbVisible = 0x1A4;

// The float manager: free +14, active list +38 (its count at +54), clock +5C, last start +60, "the last one was
// damage" +64, the draw list at [+68]. A floating number (0x70 bytes, vtable 82002AB8): position +10, active +34,
// entry {type, value, flag} +40, start time +4C, manager +60.
constexpr uint32_t kFmFree = kPoolFree, kFmActive = 0x38, kFmCount = 0x54, kFmNow = 0x5C, kFmLastStart = 0x60,
                   kFmAfterDamage = 0x64, kFmDrawList = 0x68;
constexpr uint32_t kFloatItemSize = 0x70, kFloatItemVtable = 0x82002AB8;
constexpr uint32_t kFloatPosition = 0x10, kFloatActive = 0x34, kFloatEntry = 0x40, kFloatStart = 0x4C,
                   kFloatOwner = 0x60;
// Settings shared by all floating numbers (copied from the tables): lifetime, rise height, the gap between two
// numbers after damage and after anything else.
constexpr uint32_t kFloatDuration = 0x825E1FEC, kFloatRise = 0x825E1FF0, kFloatGapAfterDamage = 0x825E1FF4,
                   kFloatGap = 0x825E1FF8;

}  // namespace

// IconInfoBase_Copy(dst, src): two 0x100-byte names at +4 and +104 and five floats at +204..+214.
void Native_IconInfoBase_Copy(Env g) {
  const uint32_t dst = g.ctx.r3.u32, src = g.ctx.r4.u32;
  for (uint32_t i = 0; i < 0x200; i += 4) g.S32(dst + 4 + i, g.L32(src + 4 + i));
  for (uint32_t i = 0; i < 5; ++i) g.S32(dst + 0x204 + i * 4, g.L32(src + 0x204 + i * 4));
}

// Ten entries of 0x58 bytes from +8: +0, +4, +8 and +10 cleared, +C = -1, the half at +14 = 10.
void Native_SkillInfo_Clear(Env g) {
  for (uint32_t i = 0, e = g.ctx.r3.u32 + 8; i < 10; ++i, e += 0x58) {
    g.S32(e + 0x0, 0);
    g.S32(e + 0x4, 0);
    g.S32(e + 0x8, 0);
    g.S32(e + 0xC, 0xFFFFFFFFu);
    g.S32(e + 0x10, 0);
    g.S16(e + 0x14, 10);
  }
}

// IconInfo_Copy(dst, src): the base part, two more 0x100-byte names (+218, +318), six floats (+418..+42C) and three
// words (+430..+438). Returns dst.
void Native_IconInfo_Copy(Env g) {
  const uint32_t dst = g.ctx.r3.u32, src = g.ctx.r4.u32;
  {
    Frame frame(g, 0x70);
    g.Call(fn::IconInfoBase_Copy, dst, src);
  }
  for (uint32_t i = 0; i < 0x200; i += 4) g.S32(dst + 0x218 + i, g.L32(src + 0x218 + i));
  for (uint32_t i = 0; i < 9; ++i) g.S32(dst + 0x418 + i * 4, g.L32(src + 0x418 + i * 4));
  g.Ret(dst);
}

// Three sub-objects (0x1C apart, the last at +12C) get the vtable 82001F80, then 820ECC90.
void Native_TargetPanel_dtor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  for (int i = 2; i >= 0; --i) g.S32(self + 0xF4 + uint32_t(i) * 0x1C, 0x82001F80u);
  g.Call(fn::UnitInfoPanel_dtor, self);
}

// Billboard_AddFloat(billboard, entry): the floating number goes to the billboard's float manager (+11C), with
// the billboard's position (+10) in v1.
void Native_Billboard_AddFloat(Env g) {
  const uint32_t self = g.ctx.r3.u32, entry = g.ctx.r4.u32;
  SetVectorRegister(g.ctx.v1, g.LV(self + kBbPosition));
  g.Call(fn::FloatManager_Add, self + kBbFloats, entry);
}

// FloatPool_AllocItems(pool, n): frees the old items, then makes n floating-number items of 0x70 bytes at +8
// (vtable 82002AB8, +30 = 1.0, +34 = 0); +10 = n.
void Native_FloatPool_AllocItems(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t n = g.ctx.r4.s32;
  constexpr uint32_t kStrAgstl = 0x820019B8;  // ".\\Utility\\AGSTL.h"
  Frame frame(g, 0x70);
  g.Call(fn::BillboardArray_Free, self);
  if (n != 0) {
    g.S32(self + kPoolItems, g.Pointer(g.L32(kAllocator), uint32_t(n) * kFloatItemSize, 0u, kStrAgstl, 15u));
    for (int32_t i = 0; i < n; ++i) {
      const uint32_t item = g.L32(self + kPoolItems) + uint32_t(i) * kFloatItemSize;
      if (!item) continue;
      g.SF(item + 0x30, 1.0f);
      g.S32(item + 0, kFloatItemVtable);
      g.S32(item + kFloatActive, 0);
    }
  }
  g.S32(self + kPoolCount, uint32_t(n));
}

// FloatPool_Init(pool, n): makes the n items and puts them all on the free list (+14).
void Native_FloatPool_Init(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t n = g.ctx.r4.s32;
  const uint32_t free_list = self + kPoolFree;
  Frame frame(g, 0x80);
  g.Call(fn::FloatPool_AllocItems, self, n);
  g.S32(self + 0xC, g.L32(self + kPoolCount));
  g.Call(fn::f_82175A10, free_list, n);
  g.Call(fn::ObjectPool_Reset, free_list);
  for (int32_t i = 0; i < n; ++i) {
    g.S32(frame.At(0x50), g.L32(self + kPoolItems) + uint32_t(i) * kFloatItemSize);
    g.Call(fn::f_822005B8, free_list, frame.At(0x50));
  }
}

// The list at +44 (next at +0, the item at +8): each item's +1A0 = 1.
void Native_BillboardManager_SnapAll(Env g) {
  for (uint32_t node = g.L32(g.ctx.r3.u32 + 0x44); node; node = g.L32(node)) g.S32(g.L32(node + 8) + 0x1A0, 1);
}

// BillboardManager_Get(manager, unit): the active billboard of the unit, else a free one set up for it: its hud's
// unit, the unit (+40), the attach node (+44: the unit model's (+48) node 3 or 4, else its +8), active, floats
// cleared, snap to the unit; it goes on the active list (+38) and the draw list ([+5C]). 0 when none is free.
void Native_BillboardManager_Get(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x90);
  for (uint32_t node = g.L32(self + kMgrActive + kListHead); node; node = g.L32(node + kNodeNext)) {
    const uint32_t billboard = g.L32(node + kNodeItem);
    if (g.L32(billboard + kBbUnit) == unit) return g.Ret(billboard);
  }
  const uint32_t billboard = g.Call(fn::ObjectPool_Acquire, self);
  if (!billboard) return g.Ret(0u);
  uint32_t attach = g.Virtual(g.L32(unit + 0x48), 0x30, 3);
  if (!attach) attach = g.Virtual(g.L32(unit + 0x48), 0x30, 4);
  if (!attach) attach = g.L32(g.L32(unit + 0x48) + 8);
  g.Call(fn::BillboardHud_SetUnit, billboard + kBbHud, unit);
  g.S32(billboard + kBbUnit, unit);
  g.S32(billboard + kBbAttach, attach);
  g.S32(billboard + kBbActive, 1);
  g.Call(fn::FloatManager_Clear, billboard + kBbFloats);
  g.S32(billboard + kBbSnap, 1);
  g.S32(billboard + 0x184, g.L32(self + kMgrDrawList));
  g.S32(frame.At(0x50), billboard);
  g.Call(fn::f_822005B8, self + kMgrActive, frame.At(0x50));
  g.S32(frame.At(0x50), billboard);
  g.Call(fn::f_822005B8, g.L32(self + kMgrDrawList), frame.At(0x50));
  g.Ret(billboard);
}

// BillboardManager_Update(manager, dt): Billboard_Update on every active billboard; one that returns 0 leaves the
// active list and the draw list and goes back to the free list.
void Native_BillboardManager_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x80);
  for (uint32_t node = g.L32(self + kMgrActive + kListHead); node;) {
    const uint32_t next = g.L32(node + kNodeNext);
    const uint32_t billboard = g.L32(node + kNodeItem);
    g.S32(frame.At(0x50), node);
    if (g.Call(fn::Billboard_Update, billboard, dt) == 0) {
      g.Call(fn::f_82175B00, frame.At(0x54), self + kMgrActive, frame.At(0x50));
      g.S32(frame.At(0x50), billboard);
      g.Call(fn::ObjectPool_Release, self + kMgrFree, frame.At(0x50));
      g.S32(frame.At(0x50), billboard);
      g.Call(fn::f_82175D88, g.L32(self + kMgrDrawList), frame.At(0x50));
    }
    node = next;
  }
}

// FloatManager_Update(manager, dt): the clock (+5C) advances; numbers past their lifetime leave the draw list and the
// active list and go back to the free list. Returns whether any are still active.
void Native_FloatManager_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x90);
  g.SF(self + kFmNow, float(dt + g.LF(self + kFmNow)));
  for (uint32_t node = g.L32(self + kFmActive + kListHead); node;) {
    const uint32_t item = g.L32(node + kNodeItem);
    const float end = g.LF(item + kFloatStart) + g.LF(kFloatDuration);
    g.S32(frame.At(0x54), node);
    node = g.L32(node + kNodeNext);
    if (g.LF(self + kFmNow) <= end) continue;
    g.S32(frame.At(0x50), item);
    g.Call(fn::f_82175D88, g.L32(self + kFmDrawList), frame.At(0x50));
    g.Call(fn::f_82175B00, frame.At(0x58), self + kFmActive, frame.At(0x54));
    g.S32(frame.At(0x54), item);
    g.Call(fn::ObjectPool_Release, self + kFmFree, frame.At(0x54));
  }
  g.Ret(g.L32(self + kFmCount) != 0);
}

// FloatManager_Add(manager, entry, position in v1): a free item, or the oldest active one taken back. It starts when
// the last one started plus a gap (longer after damage), or now if that is past; it goes on the active and draw lists.
void Native_FloatManager_Add(Env g) {
  const uint32_t self = g.ctx.r3.u32, entry = g.ctx.r4.u32;
  const Vec position = VectorRegister(g.ctx.v1);
  Frame frame(g, 0xA0);
  uint32_t item = g.Call(fn::ObjectPool_Acquire, self);
  g.S32(frame.At(0x50), item);
  if (!item) {
    const uint32_t oldest = g.L32(self + kFmActive + kListHead);
    item = g.L32(oldest + kNodeItem);
    g.S32(frame.At(0x58), oldest);
    g.S32(frame.At(0x54), item);
    g.S32(frame.At(0x50), item);
    g.Call(fn::f_82175D88, g.L32(self + kFmDrawList), frame.At(0x54));
    g.Call(fn::f_82175B00, frame.At(0x54), self + kFmActive, frame.At(0x58));
  }
  const float gap = g.L32(self + kFmAfterDamage) ? g.LF(kFloatGapAfterDamage) : g.LF(kFloatGap);
  const float earliest = g.LF(self + kFmLastStart) + gap;
  float start = g.LF(self + kFmNow);
  if (!(start > earliest)) start = earliest;
  g.SF(item + kFloatStart, start);
  g.S32(item + kFloatActive, 1);
  g.SV(item + kFloatPosition, position);
  g.S32(item + kFloatOwner, self);
  for (uint32_t i = 0; i < 12; i += 4) g.S32(item + kFloatEntry + i, g.L32(entry + i));
  g.Call(fn::f_822005B8, self + kFmActive, frame.At(0x50));
  g.S32(frame.At(0x58), item);
  g.Call(fn::f_822005B8, g.L32(self + kFmDrawList), frame.At(0x58));
  g.SF(self + kFmLastStart, start);
  g.S32(self + kFmAfterDamage, g.L32(entry) < 2 ? 1u : 0u);
}

// FloatManager_Clear: when any are active, every active number leaves the draw list and the active list and goes
// back to the free list.
void Native_FloatManager_Clear(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  if (g.L32(self + kFmCount) == 0) return;
  for (uint32_t node = g.L32(self + kFmActive + kListHead); node;) {
    const uint32_t item = g.L32(node + kNodeItem);
    g.S32(frame.At(0x54), node);
    node = g.L32(node + kNodeNext);
    g.S32(frame.At(0x50), item);
    g.Call(fn::f_82175D88, g.L32(self + kFmDrawList), frame.At(0x50));
    g.Call(fn::f_82175B00, frame.At(0x58), self + kFmActive, frame.At(0x54));
    g.S32(frame.At(0x54), item);
    g.Call(fn::ObjectPool_Release, self + kFmFree, frame.At(0x54));
  }
}

// --- The skill window's text --------------------------------------------------------------------------------

// (window, skill record or 0): the ten parts of SkillInfo_Draw emptied, then filled from the skill: name,
// "SP:nn", element icon with its number, range icon (or its count, or a text when it has none), target and kind
// texts, "nn Hit", the two "name:value" lines (texts 10099 and 10100) and the description.
void Native_SkillInfo_Set(Env g) {
  const uint32_t self = g.ctx.r3.u32, skill = g.ctx.r4.u32;
  Frame frame(g, 0x520);
  constexpr uint32_t kElementIcons = 1, kNothing = 1000, kWholeMap = 10128;
  constexpr uint32_t kFirstValue = 10099, kSecondValue = 10100;
  constexpr uint32_t kFmtSp = 0x82002980u, kFmtElement = 0x82002978u, kFmtString = 0x82002350u;  // L"SP:%3d", L"%3d", L"%s"
  constexpr uint32_t kFmtHits = 0x82002968u;                                  // L"%3d Hit"
  constexpr uint32_t kFmtNumber = 0x82002950u, kFmtNoNumber = 0x82002944u;  // L"%s:%3d", L"%s:%s"
  constexpr uint32_t kSpaces = 0x82002960u;                                   // L"  "
  const uint32_t text = frame.At(0x50), image = frame.At(0x90);
  const auto part = [&](uint32_t i) { return self + 4 + i * 0x58; };
  for (uint32_t i = 0; i < 10; ++i) {
    for (const uint32_t offset : {0x4u, 0x8u, 0xCu, 0x14u}) g.S32(part(i) + offset, 0);
    g.S32(part(i) + 0x10, 0xFFFFFFFFu);
    g.S16(part(i) + 0x18, '\n');
  }
  if (skill == 0) return;

  const uint32_t texts = g.L32(g.Call(fn::GlobalManager_Get) + 0xC0);
  const uint32_t strings = g.Call(fn::Tables_FindSkillText, texts, g.L32(skill));  // +4 name, +8 description
  const uint32_t icons = g.L32(g.Call(fn::GlobalManager_Get) + 0x114);
  g.Call(fn::f_821FDF08, image);
  g.S32(part(0) + 0x14, g.L32(strings + 4));
  g.Call(fn::swprintf_, part(1) + 0x18, kFmtSp, g.LS16(skill + 0xE));

  const uint32_t element = g.Call(fn::IconManager_ApplyIcon, icons, kElementIcons, g.LS8(skill + 5), image, 0u);
  g.Call(fn::IconInfo_Copy, image, element);
  g.Call(fn::f_821FE270, g.L32(part(2)), image);
  g.S32(part(2) + 4, 1);
  g.Call(fn::swprintf_, part(2) + 0x18, kFmtElement, g.LS8(skill + 5));

  const uint32_t range_icon = g.Call(fn::SkillInfo_RangeIcon, self, g.L8(skill + 9), image);
  const uint32_t range = part(3);
  g.S32(range + 4, range_icon);
  const int32_t shape = g.LS8(skill + 9);
  const bool counted = shape >= 1 && shape <= 4;
  const uint32_t count = counted ? uint32_t(shape) : 0;
  const int32_t kind = counted ? g.LS8(skill + 0xA) : 0;
  g.S32(range + 8, count);
  g.S32(range + 0xC, uint32_t(kind));
  if (range_icon != 0) {
    g.S32(g.L32(range) + 0x25C, 1);
    g.Call(fn::f_821FE270, g.L32(range), image);
  } else if (count != 0) {
    if (kind < 1 || kind > 3) g.S32(range + 0xC, 1);
    g.S32(g.L32(range) + 0x25C, 0);
  } else {
    g.S32(g.L32(range) + 0x25C, 0);
    g.Call(fn::swprintf_, range + 0x18, kFmtString, g.Call(fn::f_820C9770, texts, kWholeMap));
  }

  g.S32(part(4) + 0x14, g.Call(fn::SkillInfo_TargetTextId, self, skill));
  g.S32(part(5) + 0x14, g.Call(fn::SkillInfo_KindText, self, g.L8(skill + 4)));
  if (const int32_t hits = g.LS8(skill + 8)) {
    g.Call(fn::swprintf_, part(6) + 0x18, kFmtHits, hits);
  } else {
    for (uint32_t i = 0; i < 6; i += 2) g.S16(text + i, g.L16(kSpaces + i));
    g.Call(fn::memset_, text + 6, 0u, 58u);
    g.Call(fn::wcscat_, text, g.Call(fn::f_820C9770, texts, kNothing));
    g.Call(fn::swprintf_, part(6) + 0x18, kFmtString, text);
  }
  const auto value_line = [&](uint32_t to, uint32_t label, int32_t value) {
    if (value != 0) {
      g.Call(fn::swprintf_, to + 0x18, kFmtNumber, g.Call(fn::f_820C9770, texts, label), value);
    } else {
      const uint32_t none = g.Call(fn::f_820C9770, texts, kNothing);
      g.Call(fn::swprintf_, to + 0x18, kFmtNoNumber, g.Call(fn::f_820C9770, texts, label), none);
    }
  };
  value_line(part(7), kFirstValue, g.LS16(skill + 0x10));
  value_line(part(8), kSecondValue, g.LS16(skill + 0xC));
  g.S32(part(9) + 0x14, g.L32(strings + 8));
  g.S32(self + 0x374, uint32_t(g.LS8(skill + 0x20)));
  g.S32(self + 0x378, uint32_t(g.LS8(skill + 7)));
  g.Call(fn::f_821FDB18, image);
}

// --- The skill menu -------------------------------------------------------------------------------------------
// +0 the row (8..10 the unit's own skills, 11..13 those of its equipment), +4 the unit, +8 the layout, +C its
// Group1, +20 six rows of 0xC bytes {the node, the node when chosen, chosen}, +68 state (0 shut, 1 opening, 2 open,
// 3 closing), +6C the skill's window, +3E8 "the stick has not come back since the last move".

namespace {

constexpr uint32_t kSkUnit = 0x4, kSkLayout = 0x8, kSkGroup = 0xC, kSkRows = 0x20, kSkRowSize = 0xC;
constexpr uint32_t kSkState = 0x68, kSkInfo = 0x6C, kSkLatch = 0x3E8;
constexpr int32_t kOwnFirst = 8, kEquipFirst = 11, kRowsEach = 3;

uint32_t SkillRow(uint32_t menu, int32_t row) { return menu + kSkRows + uint32_t(row) * kSkRowSize; }

// The skill of row 0..5: the unit's own three, then its equipment's three; 0 for an empty row.
uint32_t SkillOfRow(Env g, uint32_t unit, int32_t row) {
  if (row < kRowsEach)
    return row < int32_t(g.Call(fn::BattleUnit_OwnSkills, unit)) ? g.Call(fn::BattleUnit_OwnSkill, unit, row) : 0;
  row -= kRowsEach;
  return row < int32_t(g.Call(fn::BattleUnit_EquipSkills, unit)) ? g.Call(fn::BattleUnit_EquipSkill, unit, row) : 0;
}

// A row in its usual look, or greyed when the skill can't be used now.
void ShowRowUsable(Env g, uint32_t menu, int32_t row) {
  constexpr uint32_t kEnable = 0xC, kGreyOut = 0x10;
  const uint32_t slot = g.Call(fn::SkillMenu_RowUsable, menu, row) ? kEnable : kGreyOut;
  g.Virtual(g.L32(SkillRow(menu, row)), slot);
  g.Virtual(g.L32(SkillRow(menu, row) + 4), slot);
}

}  // namespace

// (menu, skill 0..): the unit's own skills first, then its equipment's.
void Native_SkillMenu_Select(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t skill = g.ctx.r4.s32;
  Frame frame(g, 0x70);
  if (skill < 0) return;
  if (skill > int32_t(g.Call(fn::BattleUnit_Skills, g.L32(self + kSkUnit)))) return;
  const int32_t own = int32_t(g.Call(fn::BattleUnit_OwnSkills, g.L32(self + kSkUnit)));
  const int32_t row = skill < own ? skill + kOwnFirst : skill - own + kEquipFirst;
  const uint32_t before = SkillRow(self, g.LS32(self) - kOwnFirst), now = SkillRow(self, row - kOwnFirst);
  if (g.L32(g.L32(before) + kNodeVisible) != 0) {
    g.S32(g.L32(before) + kNodeVisible, 0);
    g.S32(g.L32(before + 4) + kNodeVisible, 1);
  }
  g.S32(before + 8, 0);
  g.S32(g.L32(now) + kNodeVisible, 1);
  g.S32(g.L32(now + 4) + kNodeVisible, 0);
  g.S32(now + 8, 1);
  g.S32(self, uint32_t(row));
  if (g.Call(fn::BattleUnit_Skill, g.L32(self + kSkUnit), skill) == 0) return;
  const uint32_t entry = g.Call(fn::BattleUnit_Skill, g.L32(self + kSkUnit), skill);
  g.Call(fn::SkillInfo_Set, self + kSkInfo, g.L32(entry));
}

// (menu, row 0..5)
void Native_SkillMenu_RowUsable(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const int32_t row = g.ctx.r4.s32;
  Frame frame(g, 0x80);
  const uint32_t unit = g.L32(self + kSkUnit);
  if (unit == 0) return g.Ret(0u);
  const uint32_t battle = g.L32(kBattle);
  const uint32_t state = battle ? g.L32(battle + 0xC) : 0;
  const uint32_t skill = SkillOfRow(g, unit, row);
  if (skill == 0) return g.Ret(0u);
  if (state == 0) return g.Ret(1u);
  g.Ret(g.Call(fn::f_821165A8, state, skill, g.L32(self + kSkUnit), 0u) == 0);
}

void Native_SkillMenu_RefreshRows(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  for (int32_t row = 0; row < 2 * kRowsEach; ++row) ShowRowUsable(g, self, row);
}

// Returns whether it is still opening or closing.
void Native_SkillMenu_UpdateOpenClose(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  const uint32_t state = g.L32(self + kSkState);
  if (state != 1 && state != 3) return g.Ret(0u);
  const uint32_t layout = g.L32(self + kSkLayout);
  const uint32_t moving = state == 1 ? g.Call(fn::f_82201DF8, layout) : g.Call(fn::f_82201E18, layout);
  if (moving != 0) return g.Ret(1u);
  g.S32(self + kSkState, state == 1 ? 2 : 0);
  g.Ret(0u);
}

// Left and right move among the three skills of a row group and wrap round, up and down change group (the last
// skill of a shorter one). Returns whether the choice moved.
void Native_SkillMenu_HandleInput(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xC0);
  constexpr uint32_t kUp = 12, kDown = 13, kLeft = 14, kRight = 15;
  constexpr float kPushed = 500.0f, kRested = 150.0f;
  constexpr uint32_t kCueMove = 0x82001AACu, kCueRefused = 0x82002990u;  // "5020000", "5020004"
  if (g.L32(self + kSkState) != 2) return g.Ret(0u);
  const uint32_t input = g.L32(g.Call(fn::GlobalManager_Get));
  const uint32_t stick = frame.At(0x60);
  g.SV(stick, g.LV(g.Call(fn::Input_StickDirection, stick, input, frame.At(0x50))));
  const auto pressed = [&](uint32_t button) { return g.Call(fn::Input_IsPressed, input, button, 0u) != 0; };
  const auto fresh = [&] { return g.L32(self + kSkLatch) == 0; };
  const auto unit = [&] { return g.L32(self + kSkUnit); };
  const auto own_skills = [&] { return int32_t(g.Call(fn::BattleUnit_OwnSkills, unit())); };
  const auto equip_skills = [&] { return int32_t(g.Call(fn::BattleUnit_EquipSkills, unit())); };
  const auto in_own = [&] { return g.LS32(self) >= kOwnFirst && g.LS32(self) < kEquipFirst; };

  const bool down = pressed(kDown);
  const float x = g.LF(stick), y = g.LF(stick + 4);
  int32_t to = 0;
  bool moved = false, tried = true;
  if (down || pressed(kUp) || (y > kPushed && fresh()) || (y < -kPushed && fresh())) {
    const bool own = in_own();
    to = g.LS32(self) + (own ? kRowsEach : -kRowsEach);
    const int32_t first = own ? kEquipFirst : kOwnFirst;
    const int32_t count = own ? equip_skills() : own_skills();
    moved = to - first < count || count != 0;
    if (!(to - first < count)) to = first + count - 1;
  } else {
    int32_t step = 0;
    if (pressed(kLeft) || (x < -kPushed && fresh())) step = -1;
    else if (pressed(kRight) || (x > kPushed && fresh())) step = 1;
    if (step != 0) {
      const bool own = in_own();
      const int32_t first = own ? kOwnFirst : kEquipFirst;
      const int32_t count = own ? own_skills() : equip_skills();
      const int32_t place = g.LS32(self) - first + (step > 0 ? 1 : count - 1);
      to = first + (count ? place % count : place);
      moved = to != g.LS32(self);
    } else {
      g.Call(fn::SkillMenu_RefreshRows, self);
      tried = false;
    }
  }
  if (tried) {
    g.Call(fn::Sf3Audio_PlayCue, g.L32(kSounds), moved ? kCueMove : kCueRefused, 0u, 0u);
    g.S32(self + kSkLatch, 1);
    if (moved) {
      const int32_t own = own_skills();
      const int32_t skill = to - kOwnFirst;
      g.Call(fn::SkillMenu_Select, self, skill < own ? skill : own + to - kEquipFirst);
    }
  }
  if (x > -kRested && x < kRested && y > -kRested && y < kRested) g.S32(self + kSkLatch, 0);
  g.Ret(moved);
}

// (menu, unit)
void Native_SkillMenu_SetUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x90);
  g.S32(self + kSkUnit, unit);
  for (int32_t row = 0; row < 2 * kRowsEach; ++row) {
    const uint32_t entry = SkillRow(self, row);
    g.S32(entry + 8, 0);
    g.S32(g.L32(entry) + kNodeVisible, 0);
    const uint32_t skill = SkillOfRow(g, g.L32(self + kSkUnit), row);
    g.S32(g.L32(entry + 4) + kNodeVisible, skill != 0);
    ShowRowUsable(g, self, row);
  }
  g.Call(fn::SkillMenu_Select, self, 0u);
}

void Native_SkillMenu_Load(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x4F0);
  constexpr uint32_t kRowIcons = 7;
  static constexpr uint32_t kNames[12] = {
      0x82002A1Cu, 0x82002A10u,  // "0_DUMMY82", "0_DUMMY92"
      0x82002A04u, 0x820029F8u,  // "0_DUMMY812", "0_DUMMY921"
      0x820029ECu, 0x820029E0u,  // "0_DUMMY8111", "0_DUMMY9211"
      0x820029D4u, 0x820029C8u,  // "0_DUMMY8", "0_DUMMY93"
      0x820029BCu, 0x820029B0u,  // "0_DUMMY81", "0_DUMMY9"
      0x820029A4u, 0x82002998u,  // "0_DUMMY811", "0_DUMMY91"
  };
  g.S32(self + kSkLayout, FindLayout(g, kStrBattle, 0x8200293Cu));             // "0000004"
  g.Virtual(g.L32(self + kSkLayout), 0x24, 0x82002754u);                       // "Skill.uia"
  g.S32(self + kSkGroup, FindChild(g, g.L32(self + kSkLayout), 0x8200274Cu));  // "Group1"
  g.S32(self + 0x10, FindChild(g, g.L32(self + kSkGroup), 0x82002A34u));       // "0_DUMMY7"
  g.S32(self + 0x14, Text(g, 10101));
  g.S32(self + 0x18, FindChild(g, g.L32(self + kSkGroup), 0x82002A28u));  // "0_DUMMY71"
  g.S32(self + 0x1C, Text(g, 10102));
  const uint32_t icons = g.L32(g.Call(fn::GlobalManager_Get) + 0x114);
  const uint32_t image = frame.At(0x80);
  g.Call(fn::f_821FDF08, image);
  for (int32_t row = 0; row < 2 * kRowsEach; ++row) {
    const uint32_t entry = SkillRow(self, row);
    g.S32(entry, FindChild(g, g.L32(self + kSkGroup), kNames[row * 2]));
    g.S32(entry + 4, FindChild(g, g.L32(self + kSkGroup), kNames[row * 2 + 1]));
    const uint32_t icon = g.Call(fn::IconManager_ApplyIcon, icons, kRowIcons, row % kRowsEach, image, 0u);
    g.Call(fn::IconInfo_Copy, image, icon);
    g.Call(fn::f_821FE270, g.L32(entry), image);
    g.Call(fn::f_821FE270, g.L32(entry + 4), image);
  }
  g.Call(fn::SkillInfo_Load, self + kSkInfo, 0u);
  g.Call(fn::f_821FDB18, image);
}

// The name of the skill being used, over the field: the frame +4, the text +C centred on the node +8.
void Native_SkillBanner_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x90);
  constexpr uint32_t kFont = 0x38, kBigFont = 2, kUsualFont = 1, kCentred = 1;
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(self + 4));
  const uint32_t device = TextDevice(g);
  g.S32(device + kFont, kBigFont);
  const uint32_t node = g.L32(self + 8);
  const float x = float(std::fma(double(g.LF(node + 0x44)), 0.5, double(g.LF(node + 0x1C))));
  DrawLine(g, device, x, g.LF(node + 0x20), g.L32(self + 0xC), kCentred, 0xFFFFFFFFu);
  g.S32(device + kFont, kUsualFont);
}

// --- The target panel: the unit panel, its group at +F0 and three numbers at +F4 -------------------------------

void Native_TargetPanel_Load(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x70);
  const uint32_t group = FindHudGroup(g, 0x82002A50u);  // "Group4"
  g.S32(self + 0xF0, group);
  g.Call(fn::UnitInfoPanel_Build, self, group);
  const uint32_t chances = Child(g, Child(g, g.L32(self + 0xF0), 3), 0);
  for (uint32_t i = 0; i < 3; ++i)
    g.Call(fn::UINumber_Attach, self + 0xF4 + i * kNumberSize, Child(g, chances, i), 18u, 0xFFFFFFFFu);
}

void Native_TargetPanel_ctor(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  g.Call(fn::UnitInfoPanel_ctor, self);
  for (uint32_t i = 0; i < 3; ++i) ClearNumber(g, self + 0xF4 + i * kNumberSize);
  g.Ret(self);
}

// (panel, unit, three chances or 0)
void Native_TargetPanel_ShowChances(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32, chances = g.ctx.r5.u32;
  Frame frame(g, 0x70);
  g.Call(fn::UnitInfoPanel_SetUnit, self, unit);
  g.S32(Child(g, g.L32(self + 0xF0), 3) + kNodeVisible, chances != 0);
  if (chances == 0) return;
  for (uint32_t i = 0; i < 3; ++i)
    g.S32(self + 0xF4 + i * kNumberSize + 0xC, uint32_t(ToInt(double(g.LF(chances + i * 4)))));
}

// --- The HP bars over units ---------------------------------------------------------------------------------------

namespace {

constexpr uint32_t kUnitKind = 0x40, kKindUnit = 1, kUnitSide = 0x44, kEnemySide = 2;
constexpr uint32_t kHp = 0x4, kMaxHp = 0x278, kUnitCombo = 0x2B0;
constexpr uint32_t kHpBarLayout = 0x825E1FD8u, kHpBarFill = 0x825E1FDCu;  // shared by all the bars
constexpr uint32_t kTranslate = 0x20;                                     // transform vtable: (vector, mode)
constexpr uint32_t kSet = 0, kAppend = 2;

bool IsUnit(Env g, uint32_t object) { return object != 0 && g.L32(object + kUnitKind) == kKindUnit; }

}  // namespace

// (hud, unit)
void Native_BillboardHud_SetUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x60);
  if (g.L32(self) == unit) return;
  g.S32(self, unit);
  const float part = IsUnit(g, unit) ? Ratio(g.LS32(unit + kHp), g.LS32(unit + kMaxHp)) : 0.0f;
  g.Call(fn::FloatTween_SetTarget, self + 4, part, 1u);
}

// (billboard, dt, glide): it stays five units over its attach node, at once or by ten times dt of the way.
void Native_Billboard_FollowUnit(Env g) {
  const uint32_t self = g.ctx.r3.u32, glide = g.ctx.r5.u32;
  const float dt = float(g.ctx.f1.f64);
  Frame frame(g, 0x80);
  constexpr uint32_t kTarget = 0x190, kNodeMatrix = 8, kMatrixPosition = 0x30;
  g.SV(self + kTarget, g.LV(g.Virtual(g.L32(self + kBbAttach), kNodeMatrix) + kMatrixPosition));
  g.SF(self + kTarget + 4, g.LF(self + kTarget + 4) + 5.0f);
  if (glide == 0) return g.SV(self + kBbPosition, g.LV(self + kTarget));
  const float part = dt * 10.0f;
  float at[4];
  for (uint32_t i = 0; i < 4; ++i) {
    const float from = Flushed(g.LF(self + kBbPosition + i * 4));
    const float way = Flushed(Flushed(g.LF(self + kTarget + i * 4)) - from);
    at[i] = Flushed(Flushed(way * Flushed(part)) + from);
  }
  for (uint32_t i = 0; i < 4; ++i) g.SF(self + kBbPosition + i * 4, at[i]);
}

// (billboard, dt): returns 0 when its unit is gone and nothing holds it (+170), so that it can be freed.
void Native_Billboard_Update(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const double dt = g.ctx.f1.f64;
  Frame frame(g, 0x70);
  constexpr uint32_t kGone = 0x20000000u | 0x80000000u;
  const uint32_t unit = g.L32(self + kBbUnit);
  if ((unit == 0 || (g.L32(unit + 0x30) & kGone) != 0) && g.L32(self + 0x170) == 0) return g.Ret(0u);
  const uint32_t before = g.L32(self + kBbVisible);
  const uint32_t visible = g.Call(fn::Billboard_ShouldShow, self);
  g.S32(self + kBbVisible, visible);
  if (visible != before && visible != 0) {
    g.S32(self + kBbSnap, 1);
    g.Call(fn::FloatManager_Clear, self + kBbFloats);
  }
  if (g.L32(self + kBbVisible) != 0) {
    g.Call(fn::Billboard_FollowUnit, self, dt, g.L32(self + kBbSnap) == 0 ? 1u : 0u);
    g.S32(self + kBbSnap, 0);
  }
  g.Call(fn::BillboardHud_Update, self + kBbHud, dt);
  g.Ret(1u);
}

// (bar, unit): bar +4 and +8 are the two ends, the present HP and the one the bar is moving from; what lies
// between them is drawn after the bar in the trail's colours. +10 the border shows, +14 the bar shows.
void Native_HpBar_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32, unit = g.ctx.r4.u32;
  Frame frame(g, 0x120);
  constexpr uint32_t kDrawTrail = 0x820DF0E8u;
  const uint32_t name = frame.At(0x70), clip = frame.At(0x90);
  if (g.L32(self + 0x14) == 0) return;
  FindChild(g, g.L32(kHpBarLayout), 0x82002A58u);                         // "CLIP_hpbar"
  const uint32_t border = FindChild(g, g.L32(kHpBarLayout), 0x82002AF8u);  // "hpbar_border"
  const int32_t colour = g.L32(unit + kUnitSide) == kEnemySide ? 0 : 1;
  for (int32_t i = 0; i < 2; ++i) {
    g.Call(fn::sprintf_, name, 0x82002AE8u, i + 1);  // "hpbar_in_%02d"
    g.S32(FindChild(g, g.L32(kHpBarLayout), name) + kNodeVisible, i == colour);
  }
  g.S32(border + kNodeVisible, g.L32(self + 0x10));
  g.Call(fn::FloatTween_SetTarget, self, Ratio(g.LS32(unit + kHp), g.LS32(unit + kMaxHp)), 0u);
  const float a = g.LF(self + 4), b = g.LF(self + 8);
  const float low = a < b ? a : b, high = a > b ? a : b;
  g.Call(fn::UIFollow_UpdateTransform, g.L32(kHpBarFill), low, 1.0f);
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(kHpBarLayout));
  if (high == low) return;

  g.Call(fn::UIFollow_UpdateTransform, g.L32(kHpBarFill), high - low, 1.0f);
  g.S32(clip, 0x82001FC0u);
  for (uint32_t i = 4; i <= 0x20; i += 4) g.SF(clip + i, 0.0f);
  g.S32(clip + 0x24, 0);
  g.Call(fn::UIFollow_GetTargetRect, g.L32(kHpBarFill), clip);
  const uint32_t offset = frame.At(0x60);
  PutVector(g, offset, g.LF(clip + 0x1C) * low, 0.0f, 0.0f, 0.0f);
  g.Virtual(g.L32(g.L32(kHpBarFill) + 0x84), kTranslate, offset, kAppend);
  const uint32_t node = g.Virtual(g.L32(kHpBarFill), 8);
  g.S32(node + 0x264, kDrawTrail);
  g.S32(node + 0x268, clip + 0x14);
  g.Call(fn::UINode_GetRootAndDispatch, g.L32(kHpBarFill));
  g.S32(node + 0x264, 0);
  g.S32(node + 0x268, 0);
}

void Native_BillboardHud_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x60);
  if (!IsUnit(g, g.L32(self))) return;
  g.Call(fn::HpBar_Draw, self + 4, g.L32(self));
  const uint32_t unit = IsUnit(g, g.L32(self)) ? g.L32(self) : 0;
  g.Call(fn::HitCounter_Draw, self + 0x1C, g.L32(unit + kUnitCombo));
}

// --- The draw list of billboards and floating numbers ----------------------------------------------------------
// The list at +0 (first node +C, count +1C), a transform at +24 with its colour at +78. An item: vtable {rectangle,
// draw, sort key}, position +10, place on the screen +20, layer +28, size by distance +30, active +34.

namespace {
constexpr uint32_t kItemPosition = 0x10, kItemScreen = 0x20, kItemLayer = 0x28, kItemScale = 0x30, kItemActive = 0x34;
constexpr uint32_t kLinkTransform = 0x9C;  // the UI drawer's transform
}  // namespace

// The item's place on the screen (+20); returns its depth.
void Native_UiDrawList_ItemDepth(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xA0);
  const uint32_t depth = frame.At(0x50), position = frame.At(0x60), result = frame.At(0x80);
  for (uint32_t i = 0; i < 12; i += 4) g.SF(position + i, g.LF(self + kItemPosition + i));
  const uint32_t screen = g.Call(fn::f_8217DE40, result, position, depth);
  const float d = g.LF(depth);
  PutVector(g, self + kItemScreen, g.LF(screen), g.LF(screen + 4), g.LF(screen + 8), 0.0f);
  g.RetF(double(d));
}

// qsort's order, the greater first: layer, x, sort key, y, then the pointer. 1, 0 or -1.
void Native_UiDrawList_CompareItems(Env g) {
  const uint32_t pa = g.ctx.r3.u32, pb = g.ctx.r4.u32;
  Frame frame(g, 0x90);
  const uint32_t a = g.L32(pa), b = g.L32(pb);
  const auto greater_first = [&](bool less) { g.Ret(less ? 1 : -1); };
  const float layer_a = g.LF(a + kItemLayer), layer_b = g.LF(b + kItemLayer);
  if (layer_a != layer_b) return greater_first(layer_a < layer_b);
  const float x_a = g.LF(a + kItemScreen), x_b = g.LF(b + kItemScreen);
  if (x_a != x_b) return greater_first(x_a < x_b);
  g.Virtual(a, 8);
  const double key_a = g.ctx.f1.f64;
  g.Virtual(b, 8);
  const double key_b = g.ctx.f1.f64;
  if (key_a != key_b) return greater_first(key_a < key_b);
  const float y_a = g.LF(a + kItemScreen + 4), y_b = g.LF(b + kItemScreen + 4);
  if (y_a != y_b) return greater_first(y_a < y_b);
  const int32_t first = g.LS32(pa), second = g.LS32(pb);
  if (first == second) return g.Ret(0);
  greater_first(first < second);
}

void Native_UiDrawList_Sort(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x2D0);
  constexpr uint32_t kCompare = 0x820F11A8u;  // UiDrawList_CompareItems
  const uint32_t items = frame.At(0x50);
  uint32_t node = g.L32(self + kListHead);
  const int32_t count = g.LS32(self + 0x1C);
  for (uint32_t to = items; node; node = g.L32(node + kNodeNext), to += 4) g.S32(to, g.L32(node + kNodeItem));
  g.Call(fn::qsort, items, count, 4u, kCompare);
  g.Call(fn::ObjectPool_Reset, self);
  for (int32_t i = 0; i < count; ++i) g.Call(fn::f_822005B8, self, items + uint32_t(i) * 4);
}

// Every item's place on the screen, and its size: its depth against that of the point the camera looks at.
void Native_UiDrawList_UpdateDepths(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xE0);
  const uint32_t look_at = frame.At(0x60), item = frame.At(0x70);
  g.S32(item + kItemActive, 0);
  g.SF(item + kItemScale, 1.0f);
  g.S32(item, 0x82002220u);
  uint32_t node = g.L32(self + kListHead);
  g.Call(fn::f_820C5CE8, look_at, g.L32(g.Call(fn::GlobalManager_Get) + 0x14));
  PutVector(g, item + kItemPosition, g.LF(look_at), g.LF(look_at + 4), g.LF(look_at + 8), 0.0f);
  const float reference = float(g.CallF(fn::UiDrawList_ItemDepth, item));
  for (; node; node = g.L32(node + kNodeNext)) {
    const uint32_t shown = g.L32(node + kNodeItem);
    if (g.L32(shown + kItemActive) == 0) continue;
    g.SF(shown + kItemScale, float(g.CallF(fn::UiDrawList_ItemDepth, shown)) / reference);
  }
  g.Call(fn::UiDrawList_Sort, self);
}

// Each item drawn with its rectangle's centre at its place on the screen (x) and its foot half a height above it, in
// its size; one larger than usual fades as it nears the camera.
void Native_UiDrawList_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x120);
  const uint32_t link = self + 0x24, colour = self + 0x78;
  const uint32_t rect = frame.At(0x70), offset = frame.At(0x80), scale = frame.At(0x90);
  g.Call(fn::UiDrawList_UpdateDepths, self);
  const uint32_t before = g.L32(g.L32(kUiDrawer) + kLinkTransform);
  uint32_t node = g.L32(self + kListHead);
  g.Call(fn::f_82201520, link, before);
  g.S32(g.L32(kUiDrawer) + kLinkTransform, link);
  for (; node; node = g.L32(node + kNodeNext)) {
    const uint32_t item = g.L32(node + kNodeItem);
    if (g.L32(item + kItemActive) == 0 || !(g.LF(item + kItemLayer) > 0.0f)) continue;
    const float size = g.LF(item + kItemScale);
    PutVector(g, rect, 0.0f, 0.0f, 0.0f, 0.0f);
    g.Virtual(item, 0, rect);
    const auto centre = [&](uint32_t i) {
      return float(-std::fma(double(g.LF(rect + 8 + i)), 0.5, double(g.LF(rect + i))));
    };
    PutVector(g, offset, centre(0), centre(4), 0.0f, 0.0f);
    g.Virtual(g.L32(link), kTranslate, offset, kSet);
    PutVector(g, scale, size, size, 1.0f, 0.0f);
    g.Call(fn::UINode_SetBasisTransform, link, scale, kAppend);
    const float height = g.LF(rect + 0xC) * size;
    const float y = float(-std::fma(double(height), 0.5, -double(g.LF(item + kItemScreen + 4))));
    PutVector(g, offset, g.LF(item + kItemScreen), y, 0.0f, 0.0f);
    g.Virtual(g.L32(link), kTranslate, offset, kAppend);
    float alpha = 1.0f;
    if (size > 1.0f) {
      const float near_by = size - 3.0f;
      alpha = near_by * near_by * 0.25f;
    }
    PutVector(g, colour, 255.0f, 255.0f, 255.0f, float(double(ToInt(double(alpha * 255.0f)))));
    g.Virtual(item, 4);
  }
  g.S32(g.L32(kUiDrawer) + kLinkTransform, before);
}

// --- Floating numbers -----------------------------------------------------------------------------------------------
// Their time t goes 0..1. These three are (manager, result, t) and return the result.

// White, fading out in the second half.
void Native_FloatNumber_FadeColour(Env g) {
  const uint32_t out = g.ctx.r4.u32;
  const double t = g.ctx.f1.f64;
  const double alpha = t < 0.5 ? 1.0 : -std::fma(t - 0.5, 2.0, -1.0);
  PutVector(g, out, 255.0f, 255.0f, 255.0f, float(alpha) * 255.0f);
  g.Ret(out);
}

// Up by the rise height in the first half, slower and slower.
void Native_FloatNumber_RiseOffset(Env g) {
  const uint32_t out = g.ctx.r4.u32;
  const double t = g.ctx.f1.f64;
  float part = 1.0f;
  if (t < 0.5) {
    const float left = float(t * 2.0) - 1.0f;
    part = float(-std::fma(double(left), double(left), -1.0));
  }
  PutVector(g, out, 0.0f, -g.LF(kFloatRise) * part, 0.0f, 0.0f);
  g.Ret(out);
}

// In the first tenth it swells to one and a half times its size and back.
void Native_FloatNumber_PopScale(Env g) {
  const uint32_t out = g.ctx.r4.u32;
  const double t = g.ctx.f1.f64;
  float scale = 1.0f;
  if (t < 0.1) {
    const float off = float(t * 10.0) - 0.5f;
    scale = float(-std::fma(double(off * off), 2.0, -1.5));
  }
  PutVector(g, out, scale, scale, 1.0f, 0.0f);
  g.Ret(out);
}

namespace {
constexpr uint32_t kFloatLayout = 0x825E1FFCu, kFloatLink = 0x825E2000u;  // "group_float" and its transform
constexpr uint32_t kFloatNumber = 0x825C0568u;                            // the number node they share
}  // namespace

// (manager, entry {type, value, flag}): the type's picture, with the value for 1 (damage; below zero it is a gain,
// drawn as type 2), 2..5 (gains) and 6 (experience).
void Native_FloatNumber_DrawValue(Env g) {
  const uint32_t self = g.ctx.r3.u32, entry = g.ctx.r4.u32;
  Frame frame(g, 0x80);
  constexpr uint32_t kNames = 0x825C0530u;  // the node of each type
  enum : uint32_t { kNone, kDamage, kGain, kExp = 6, kTypes = 14 };
  const uint32_t named = FindChild(g, g.L32(kFloatLayout), g.L32(kNames + g.L32(entry) * 4));
  const uint32_t type = g.L32(entry);
  const auto draw = [&](uint32_t node) { g.Call(fn::UINode_GetRootAndDispatch, node); };
  if (type >= kTypes) return draw(g.L32(kFloatLayout));
  if (type == kNone || type > kExp) return draw(named);
  uint32_t name = 0;
  if (type == kDamage) {
    const int32_t value = g.LS32(entry + 4);
    if (value < 0) {
      const uint32_t gain = frame.At(0x50);
      g.S32(gain, kGain);
      g.S32(gain + 4, 0u - uint32_t(value));
      g.S32(gain + 8, 0);
      g.Call(fn::FloatNumber_DrawValue, self, gain);
      return;
    }
    if (g.L32(entry + 8) != 0) draw(named);
    name = 0x82002C08u;  // "num_damage"
  } else {
    draw(named);
    name = type == kExp ? 0x82002C24u : 0x82002C14u;  // "num_exp", "num_positive"
  }
  const uint32_t node = FindChild(g, g.L32(kFloatLayout), name);
  g.Call(fn::UINumber_Attach, kFloatNumber, node, 17u, 0xFFFFFFFFu);
  g.S32(kFloatNumber + 0xC, g.L32(entry + 4));
  draw(node);
}

// (manager, entry with its start time at +C)
void Native_FloatNumber_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32, entry = g.ctx.r4.u32;
  Frame frame(g, 0xD0);
  const uint32_t offset = frame.At(0x60), scale = frame.At(0x70), colour = frame.At(0x80);
  const auto link = [&] { return g.L32(kFloatLink); };
  const uint32_t before = g.L32(g.L32(kUiDrawer) + kLinkTransform);
  g.Call(fn::f_82201520, link(), before);
  g.S32(g.L32(kUiDrawer) + kLinkTransform, link());
  const float age = g.LF(self + kFmNow) - g.LF(entry + 0xC);
  const float rate = 1.0f / g.LF(kFloatDuration);
  float t = age * rate;
  if (t >= 1.0f) t = 1.0f;
  if (!(t < 0.0f)) {
    const uint32_t node = g.L32(kFloatLayout);
    const auto to_origin = [&](uint32_t size, uint32_t place) {
      return float(-std::fma(double(g.LF(node + size)), 0.5, double(g.LF(node + place))));
    };
    PutVector(g, offset, to_origin(0x44, 0x1C), to_origin(0x48, 0x20), 0.0f, 0.0f);
    g.Virtual(g.L32(link()), kTranslate, offset, kSet);
    g.Call(fn::FloatNumber_PopScale, self, scale, t);
    g.Call(fn::UINode_SetBasisTransform, link(), scale, kAppend);
    PutVector(g, offset, -g.LF(offset), -g.LF(offset + 4), 0.0f, 0.0f);
    g.Virtual(g.L32(link()), kTranslate, offset, kAppend);
    const uint32_t rise = g.Call(fn::FloatNumber_RiseOffset, self, offset, t);
    g.Virtual(g.L32(link()), kTranslate, rise, kAppend);
    const uint32_t tint = g.Call(fn::FloatNumber_FadeColour, self, colour, t);
    g.Call(fn::UINode_SetClipRect, link(), tint);
    g.Call(fn::FloatNumber_DrawValue, self, entry);
  }
  g.Call(fn::f_82201520, link(), 0u);
  g.S32(g.L32(kUiDrawer) + kLinkTransform, before);
}

// --- The HP and SP gauges of the unit panels ------------------------------------------------------------------------

namespace {
constexpr uint32_t kGlowNode = 0x825E2010u, kLightFill = 0x825E2014u;  // shared by all the gauges
}  // namespace

// In the first quarter of its period (+28) the light runs once along the bar.
void Native_LightBar_PlaceGlow(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0xA0);
  const uint32_t bar = Child(g, g.L32(self + 0x1C), 0);
  const uint32_t light = Child(g, bar, 1), whole = Child(g, bar, 2);
  g.Call(fn::UINode_LinkParentChild, g.L32(kGlowNode), light);
  const float phase = g.LF(self + 0x28);
  const float part = phase < 0.25f ? float(double(phase) * 4.0) : 0.0f;
  const float width = g.LF(light + 0x44);
  const float way = g.LF(whole + 0x44) + width;
  const uint32_t offset = frame.At(0x60);
  PutVector(g, offset, float(std::fma(double(way), double(part), -double(width))), 0.0f, 0.0f, 0.0f);
  g.Virtual(g.L32(g.L32(kGlowNode) + 0xC), kTranslate, offset, kSet);
}

// Child 3 + kind (+20: HP or SP) is its frame, child 1 shows while it is full (+14), child 0 the filled part (+10).
void Native_LightBar_Draw(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  Frame frame(g, 0x80);
  const auto child = [&](uint32_t i) { return Child(g, g.L32(self + 0x1C), i); };
  const uint32_t bar = child(0);
  for (uint32_t i = 0; i < 2; ++i) g.S32(child(i + 3) + kNodeVisible, 0);
  g.S32(child(g.L32(self + 0x20) + 3) + kNodeVisible, 1);
  const bool full = g.LF(self + 0x14) == 1.0f;
  g.S32(child(1) + kNodeVisible, full);
  g.Call(fn::UIFollow_Attach, g.L32(kLightFill), bar);
  g.Call(fn::UIFollow_UpdateTransform, g.L32(kLightFill), g.LF(self + 0x10), 1.0f);
  g.Call(fn::LightBar_PlaceGlow, self);
  g.Call(fn::f_821FE118, self);
}

// --- The terrain (IMPULSE.MAP) -----------------------------------------------------------------------------------------
// +0 rows, +4 columns (40 at most), +8, +C, +10 a tile's size in x, z and a height step, +14, +18 the corner's x, z,
// +24 the tiles, two bytes each {kind, height}, 40 to a row; +CA4 the lowest height, +CBC.. the bounds.

namespace {

constexpr int32_t kMaxTiles = 40;
constexpr uint32_t kSizeX = 0x8, kSizeZ = 0xC, kStepY = 0x10, kCornerX = 0x14, kCornerZ = 0x18, kTiles = 0x24;

uint32_t TileAddress(uint32_t terrain, int32_t row, int32_t col) {
  return terrain + kTiles + (uint32_t(row) * uint32_t(kMaxTiles) + uint32_t(col)) * 2;
}

// The tile under a point of the world, 0 off the map.
uint32_t TileUnder(Env g, uint32_t terrain, uint32_t point) {
  const float x = (g.LF(point) - g.LF(terrain + kCornerX)) / g.LF(terrain + kSizeX);
  const float z = (g.LF(point + 8) - g.LF(terrain + kCornerZ)) / g.LF(terrain + kSizeZ);
  const int32_t row = ToInt(double(x)), col = ToInt(double(z));
  if (x < 0.0f || row >= g.LS32(terrain) || z < 0.0f || col >= g.LS32(terrain + 4)) return 0;
  return TileAddress(terrain, row, col);
}

bool SameText(Env g, uint32_t a, uint32_t b) {
  for (;; ++a, ++b) {
    const uint32_t c = g.L8(a);
    if (c != g.L8(b)) return false;
    if (c == 0) return true;
  }
}

constexpr uint32_t kStrX = 0x82002C80u, kStrY = 0x82002C84u, kStrZ = 0x82002C7Cu;  // "X", "Y", "Z"

}  // namespace

// (terrain, row, column, least corner, greatest corner), both at the tile's height
void Native_Terrain_TileBounds(Env g) {
  const uint32_t self = g.ctx.r3.u32, least = g.ctx.r6.u32, greatest = g.ctx.r7.u32;
  const int32_t row = g.ctx.r4.s32, col = g.ctx.r5.s32;
  const auto edge = [&](int32_t i, uint32_t size, uint32_t corner) {
    return float(std::fma(double(float(double(i))), double(g.LF(self + size)), double(g.LF(self + corner))));
  };
  g.SF(least, edge(row, kSizeX, kCornerX));
  g.SF(least + 8, edge(col, kSizeZ, kCornerZ));
  g.SF(least + 4, float(g.LS8(TileAddress(self, row, col) + 1)) * g.LF(self + kStepY));
  g.SF(greatest, edge(int32_t(uint32_t(row) + 1), kSizeX, kCornerX));
  g.SF(greatest + 8, edge(int32_t(uint32_t(col) + 1), kSizeZ, kCornerZ));
  g.SF(greatest + 4, g.LF(least + 4));
}

void Native_Terrain_TileAtWorld(Env g) { g.Ret(TileUnder(g, g.ctx.r3.u32, g.ctx.r4.u32)); }

void Native_Terrain_HeightAtWorld(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  const uint32_t tile = TileUnder(g, self, g.ctx.r4.u32);
  g.RetF(tile ? double(float(g.LS8(tile + 1)) * g.LF(self + kStepY)) : -1.0);
}

// (text, out, most, out flags): the next word, up to a tab or the line's end. Returns the bytes used, 0 at the end of
// the file (0xFF). Flags: 2 a new line came before it, 1 the line ends after it, 10 so does the file.
void Native_MapText_NextToken(Env g) {
  uint32_t text = g.ctx.r3.u32, out = g.ctx.r4.u32;
  const int32_t most = g.ctx.r5.s32;
  const uint32_t flags = g.ctx.r6.u32;
  if (text == 0 || out == 0 || most <= 0) return g.Ret(-1);
  int32_t used = 0;
  g.S8(out, 0);
  g.S32(flags, 0);
  for (;; ++text, ++used) {
    const uint8_t c = g.L8(text);
    if (c == '\n') g.S32(flags, g.L32(flags) | 2);
    else if (c != '\t' && c != '\r') break;
  }
  if (g.L8(text) == 0xFF) return g.Ret(0);
  g.S8(out, 0);
  for (; used != most; ++text, ++used) {
    const uint8_t c = g.L8(text);
    if (c == '\t') break;
    if (c == '\n') {
      g.S32(flags, g.L32(flags) | 1);
      break;
    }
    if (c == 0xFF) {
      g.S32(flags, g.L32(flags) | 0x11);
      return g.Ret(used);
    }
    g.S8(out++, c);
    g.S8(out, 0);
  }
  g.Ret(used + 1);
}

// (terrain, the file's text): a grid of two-digit tiles {kind, height}, then the words X, Y and Z, each with its tile
// size after it.
void Native_Terrain_ParseMap(Env g) {
  const uint32_t self = g.ctx.r3.u32;
  uint32_t text = g.ctx.r4.u32;
  Frame frame(g, 0xD0);
  constexpr uint32_t kLowest = 0xCA4, kMinCol = 0xCBC, kMinRow = 0xCBD, kMaxCol = 0xCBE, kMaxRow = 0xCBF;
  const uint32_t flags = frame.At(0x54), word = frame.At(0x60);
  const auto next = [&] { return int32_t(g.Call(fn::MapText_NextToken, text, word, 16u, flags)); };
  g.S32(self + kLowest, 0x7FFFFFFFu);
  int32_t rows = 0, row = 0, col = 0;
  int32_t used = next();
  uint8_t kind = g.L8(frame.At(0x50));  // bits 0..4 are whatever was there: the original never sets them
  const auto end_line = [&] {
    rows = std::max(rows, row);
    row = 0;
    ++col;
  };
  while (used > 0) {
    const uint32_t line = g.L32(flags);
    if (line & 2) end_line();
    if (SameText(g, word, kStrX) || SameText(g, word, kStrY)) break;
    if (row < kMaxTiles && col < kMaxTiles) {
      const int32_t digit = g.LS8(word) - '0';
      const int32_t height = int8_t(uint8_t(g.LS8(word + 1) - '0'));
      kind = uint8_t((kind & 0x1F) | (digit != 3 ? 0x20 : 0) | (digit != 2 && digit != 3 ? 0xC0 : 0));
      g.S16(TileAddress(self, row, col), uint16_t(kind << 8 | uint8_t(height)));
      const int32_t full_height = int16_t(g.LS8(word + 1) - '0');
      if (g.LS32(self + kLowest) > full_height) g.S32(self + kLowest, uint32_t(full_height));
    }
    ++row;
    if (line & 1) end_line();
    text += uint32_t(used);
    used = next();
  }
  if (rows <= kMaxTiles) g.S32(self, uint32_t(rows));
  if (col < kMaxTiles) g.S32(self + 4, uint32_t(col));

  while (used > 0) {
    used = next();
    text += uint32_t(used);
    const bool x = SameText(g, word, kStrX), y = !x && SameText(g, word, kStrY);
    const bool z = !x && !y && SameText(g, word, kStrZ);
    if (!x && !y && !z) continue;
    used = next();
    text += uint32_t(used);
    const float size = float(g.CallF(fn::atof_, word));
    if (size > 0.0f) {
      g.SF(self + (x ? kSizeX : y ? kStepY : kSizeZ), size);
      if (z) g.SF(self + kCornerZ, 0.0f);
    }
    if (x) g.SF(self + kCornerX, 0.0f);
    if (z) break;
  }
  const uint32_t last_row = g.L32(self) - 1, last_col = g.L32(self + 4) - 1;
  g.S8(self + kMinRow, 0);
  g.S8(self + kMinCol, 0);
  g.S8(self + kMaxRow, uint8_t(last_row));
  g.S8(self + kMaxCol, uint8_t(last_col));
  g.Ret(1u);
}

// (terrain, point, out {row, column, height}): returns whether it is on the map; the height is 0 when it isn't.
void Native_Terrain_WorldToTileHeight(Env g) {
  const uint32_t self = g.ctx.r3.u32, point = g.ctx.r4.u32, out = g.ctx.r5.u32;
  Frame frame(g, 0x80);
  const auto tile_of = [&](uint32_t at, uint32_t corner, uint32_t size) {
    const float place = (g.LF(point + at) - g.LF(self + corner)) / g.LF(self + size);
    return uint8_t(ToInt(double(float(g.CallF(fn::floor_, double(place))))));
  };
  g.S8(out, tile_of(0, kCornerX, kSizeX));
  g.S8(out + 1, tile_of(8, kCornerZ, kSizeZ));
  const int32_t row = g.LS8(out), col = g.LS8(out + 1);
  const bool inside = row >= 0 && col >= 0 && row < g.LS32(self) && col < g.LS32(self + 4);
  g.S16(out + 2, inside ? uint16_t(g.LS8(TileAddress(self, row, col) + 1)) : uint16_t(0));
  g.Ret(inside);
}

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
