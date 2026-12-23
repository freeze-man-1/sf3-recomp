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

// A vector register holds the sixteen bytes of guest memory in reverse order.
void SetVectorRegister(PPCVRegister& v, const Vec& m) {
  for (int i = 0; i < 16; ++i) v.u8[i] = m.b[15 - i];
}
Vec VectorRegister(const PPCVRegister& v) {
  Vec m;
  for (int i = 0; i < 16; ++i) m.b[i] = v.u8[15 - i];
  return m;
}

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

}  // namespace sf3::battleui

#endif  // SF3_RETAIL
