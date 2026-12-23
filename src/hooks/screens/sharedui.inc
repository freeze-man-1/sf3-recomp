// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// sf3 - shared UI pieces (820DA628..820E0010), native: the alignment helpers, text measuring and
// multi-line text, the sprite font, the icon draws and the icon manager, the message box's 9-slice frame,
// the pop-up select menu and its AGSTL arrays, the cut-in (load and draw), the screen-change tiles
// (UITransitionManager), the scene lights, the help bar, the battle's targeting arcs (CTargetCurve),
// the float tween, UINode_SetClipRect and the ring buffer UIGhost keeps its history in.
// Helpers and watches here are prefixed Su / W_Su (the parts share one namespace).

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820DF280)  // Array_Free(array)
SF3_GUEST(sub_820DAF58)  // MenuDef_DeletingDestructor(def, flags)
SF3_GUEST(sub_820DAFB8)  // Array28_Clear(array) (native below)
SF3_GUEST(sub_820DF628)  // RingBuffer_PopFront(ring, n) (native below)
SF3_GUEST(sub_820DE438)  // TargetCurve_UpdateOne(arc, f1 seconds) (native below)
SF3_GUEST(sub_820DADF0)  // SelectMenu_MoveCursor(menu, forward) (native below)
SF3_GUEST(sub_820DC190)  // Text_DrawInRect(rect, text, align, colour)
SF3_GUEST(sub_821F4A20)  // (2D renderer, out rect): the viewport
SF3_GUEST(sub_821F5898)  // (2D renderer, f1 x, f2 y, f3 w, f4 h): sets the viewport
SF3_GUEST(sub_821F59E0)  // (UI manager, file, group): draws that group of nodes
SF3_GUEST(sub_82200678)  // (node list, name): the group of that name, or 0
SF3_GUEST(sub_82201080)  // (group, name): the atlas node of that name
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_82200A50)  // (list): empties a texture list
SF3_GUEST(sub_82174D48)  // (scene manager, scene)
SF3_GUEST(sub_82186EC0)  // D3DDevice_Set293CBit3(device, v)
SF3_GUEST(sub_820CD020)  // (render state, out): reads a saved render state
SF3_GUEST(sub_821875C8)  // D3DDevice_SetRenderState_ZWriteEnable(device, v)
SF3_GUEST(sub_82186E60)  // D3DDevice_Set2948Bits0to2(device, v)
SF3_GUEST(sub_82186EF8)  // D3DDevice_Set2E4CBit31(device, v)
SF3_GUEST(sub_82187018)  // D3DDevice_SetRenderState_SrcBlend(device, v)
SF3_GUEST(sub_821870A8)  // D3DDevice_SetRenderState_DestBlend(device, v)
SF3_GUEST(sub_820DE730)  // TargetCurve_DrawOne(arc, texture)
SF3_GUEST(sub_82200260)  // (text node): constructs a text node (on the stack here)
SF3_GUEST(sub_82200108)  // (text node, text): sets its text and measures it (+44 width, +48 height)
SF3_GUEST(sub_821FFF88)  // (text node): destroys it
SF3_GUEST(sub_821FFB18)  // (text node): the selected item's look
SF3_GUEST(sub_821FFB00)  // (text node): an unselected item's look
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node): draws it
SF3_GUEST(sub_8220B210)  // wcschr
SF3_GUEST(sub_8220A840)  // wcslen
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_820DC000)  // Text_Measure(text, f1 gap, out w, out h) (native below)
SF3_GUEST(sub_820DBA10)  // Align_ApplyToPoint(f1-f4, align, out x, out y) (native below)
SF3_GUEST(sub_820DBB10)  // Align_InRect(rect, f1 w, f2 h, align, out x, out y)
SF3_GUEST(sub_821788B8)  // (text renderer, r6 text, r7, r8 colour, f1 x, f2 y, f3-f4 scale, f5-f6, f7-f8): draws text
SF3_GUEST(sub_82178838)  // (text renderer, text, f1-f2 scale): the text's width in f1
SF3_GUEST(sub_8220A690)  // wcscmp
SF3_GUEST(sub_821FE3F8)  // (object 0x440 bytes on the stack): constructs it (destroyed with 821FE148)
SF3_GUEST(sub_821FE148)  // (object): destroys it
SF3_GUEST(sub_821FDF08)  // (sprite): constructs a temporary sprite (destroyed with 821FDB18)
SF3_GUEST(sub_821FDB18)  // (sprite): destroys it
SF3_GUEST(sub_820DCF08)  // IconManager_ApplyIcon(manager, type, index, sprite, sub)
SF3_GUEST(sub_820DBB68)  // Sprite_Draw(f1 x, f2 y, f3 w, f4 h, r5 sprite, r6 colour, r7 align)
SF3_GUEST(sub_820DBC20)  // Sprite_DrawInRect(rect, sprite, colour, align, f1 w, f2 h)
SF3_GUEST(sub_820DC128)  // DrawQuad_Constructor(quad)
SF3_GUEST(sub_821F5B20)  // (UI manager, file name): the file's node list
SF3_GUEST(sub_821F64F0)  // (node list, name): the node of that name
SF3_GUEST(sub_821FFCB0)  // (node, index): its child by index
SF3_GUEST(sub_821FFC88)  // (node, out rect): its rect {x, y, w, h}
SF3_GUEST(sub_821F5390)  // UIImage_DrawClipped(renderer, quad, image)
SF3_GUEST(sub_82173CF8)  // (id, extension): the resource name of that id
SF3_GUEST(sub_82123970)  // SkillXml_Name(xml)
SF3_GUEST(sub_821239A0)  // SkillXml_Children(node)
SF3_GUEST(sub_82123978)  // SkillXml_FirstChild(children)
SF3_GUEST(sub_82123980)  // SkillXml_NextChild(children)
SF3_GUEST(sub_82123B50)  // (node, attribute, out): reads a colour attribute
SF3_GUEST(sub_82123A88)  // SkillXml_ReadInt(node, attribute, out)
SF3_GUEST(sub_820DDD20)  // SceneLight_LoadScene(lights, id, set) (native below)
SF3_GUEST(sub_82200B98)  // (texture list, n): clears it for n entries
SF3_GUEST(sub_822009B0)  // (texture list, path, id): loads a texture into it
SF3_GUEST(sub_82200B00)  // (texture list, id): the texture of that id
SF3_GUEST(sub_820DCD58)  // IconManager_FormatSmallCharIcon(manager, id): the path
SF3_GUEST(sub_820DCC88)  // IconManager_LoadCharIcon(manager, kind, id) (native above)
SF3_GUEST(sub_821FE090)  // (atlas node, frame, sprite): puts an atlas frame into the sprite
SF3_GUEST(sub_821FDE20)  // (sprite, texture): sets the sprite's texture
SF3_GUEST(sub_821FDD08)  // (sprite, texture, f1-f4 UV rect): sets texture and UV rect
SF3_GUEST(sub_820CCC70)  // (array, element size, count, constructor): constructs an array
SF3_GUEST(sub_821FDEC0)  // (atlas node, out w, out h): the atlas cell size
SF3_GUEST(sub_821FFBC8)  // (sprite, r, g, b, a): sets its colour
SF3_GUEST(sub_821FE2C8)  // (sprite, frame): picks an atlas frame
SF3_GUEST(sub_820DBCB8)  // SpriteFont_DrawString (native below)
SF3_GUEST(sub_820DA100)  // UIAnimGroup_Release(group)
SF3_GUEST(sub_821FF648)  // (xml node): reads a cut-in object from it
SF3_GUEST(sub_821239A8)  // SkillXml_Attribute(node, name)
SF3_GUEST(sub_821235C8)  // TypedValue_Int(value)
SF3_GUEST(sub_821235A0)  // TypedValue_Float(value): in f1
SF3_GUEST(sub_821FE270)  // (node, sprite): copies the sprite's image into the node
SF3_GUEST(sub_821FE258)  // (node)
SF3_GUEST(sub_820DD1A8)  // UITransition_SetTile(tile, f1 x, f2 y, f3 u, f4 v, colour*) (native below)
#undef SF3_GUEST

// The game's allocator table: +0 alloc(size, flags, file, line), +4 free(p).
constexpr uint32_t kSuAllocator = 0x825C8DB0;
constexpr uint32_t kSuAgstlFile = 0x820019B8;  // ".\Utility\AGSTL.h", the allocation's file name

constexpr uint32_t kSuRenderer2D = 0x825E89E4;  // the 2D renderer: +0 screen width, +4 height, +98 font

// A call through a plain function pointer.
template <typename... A>
uint64_t SuCallPointer(PPCContext& ctx, u8* base, uint32_t target, A... args) {
  ctx.ctr.u64 = target;
  return CallG(ctx, base, target, rex::ppc::ResolveFunction(target), args...);
}

// fctiwz as the recompiled code does it: toward zero, NaN gives INT_MIN, too large INT_MAX, too
// small INT_MIN.
int32_t SuFctiwz(double v) {
  if (std::isnan(v)) return INT32_MIN;
  if (v >= double(INT32_MAX)) return INT32_MAX;
  if (v <= double(INT32_MIN)) return INT32_MIN;
  return int32_t(v);
}

// fmadds / fnmsubs: fused, rounded once to single.
double SuFmadds(double a, double b, double c) { return double(float(std::fma(a, b, c))); }
double SuFnmsubs(double a, double b, double c) { return double(float(-std::fma(a, b, -c))); }  // c - a*b

// Watches: nothing (the function itself writes no memory outside its frame), and pointer arguments.
void W_SuNothing(std::vector<Range>&, const PPCContext&, const u8*) {}
void W_SuOut4R8R9(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r8.u32, 4});
  w.push_back({c.r9.u32, 4});
}
void W_SuOut4R5R6(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r5.u32, 4});
  w.push_back({c.r6.u32, 4});
}
void W_SuOut16R4(std::vector<Range>& w, const PPCContext& c, const u8*) { w.push_back({c.r4.u32, 16}); }
// A ring buffer {+8 data (8-byte entries), +C count, +10 capacity, +14 head} and its entries.
void W_SuRingBuffer(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x18});
  w.push_back({Load32(base, c.r3.u32 + 8), Load32(base, c.r3.u32 + 0x10) * 8});
}

// ================================================================================================
// Alignment (align byte: low nibble 0 left, 1 centre, 2 right; high nibble 0x00 top, 0x10 middle,
// 0x20 bottom)
// ================================================================================================

// Align_ApplyToPoint(f1 x, f2 y, f3 w, f4 h, align, out x, out y): the top-left corner of a w x h box
// whose `align` point is at (x, y). A horizontal code of 3 or more is taken as left; a vertical
// code other than 0x10 / 0x20 as top.
void Native_Align_ApplyToPoint(PPCContext& ctx, u8* base) {
  const double x = ctx.f1.f64, y = ctx.f2.f64, w = ctx.f3.f64, h = ctx.f4.f64;
  const uint32_t horizontal = ctx.r7.u32 & 0xF, vertical = ctx.r7.u32 & 0xF0;
  const uint32_t out_x = ctx.r8.u32, out_y = ctx.r9.u32;
  if (horizontal == 1)
    StoreF32(base, out_x, float(SuFnmsubs(w, 0.5, x)));
  else if (horizontal == 2)
    StoreF32(base, out_x, float(x - w));
  else
    StoreF32(base, out_x, float(x));
  if (vertical == 0x10)
    StoreF32(base, out_y, float(SuFnmsubs(h, 0.5, y)));
  else if (vertical == 0x20)
    StoreF32(base, out_y, float(y - h));
  else
    StoreF32(base, out_y, float(y));
}

// Align_RectAnchor(rect {x, y, w, h}, align, out x, out y): the `align` point of the rect (as
// above: an unknown code gives the left / top edge).
void Native_Align_RectAnchor(PPCContext& ctx, u8* base) {
  const uint32_t rect = ctx.r3.u32;
  const uint32_t horizontal = ctx.r4.u32 & 0xF, vertical = ctx.r4.u32 & 0xF0;
  const double x = LoadF32(base, rect), y = LoadF32(base, rect + 4);
  double ax = x, ay = y;
  if (horizontal == 1)
    ax = SuFmadds(LoadF32(base, rect + 8), 0.5, x);
  else if (horizontal == 2)
    ax = double(float(double(LoadF32(base, rect + 8)) + x));
  if (vertical == 0x10)
    ay = SuFmadds(LoadF32(base, rect + 0xC), 0.5, y);
  else if (vertical == 0x20)
    ay = double(float(double(LoadF32(base, rect + 0xC)) + y));
  StoreF32(base, ctx.r5.u32, float(ax));
  StoreF32(base, ctx.r6.u32, float(ay));
}

// ================================================================================================
// Select menu (pop-up choice list) and its AGSTL arrays ({+8 data, +C count, +10 capacity, +14 head})
// ================================================================================================

// SelectMenu_MoveCursor(menu, forward): the cursor (+1C) to the next (forward) or previous item of
// the current def (+18, its item count at +14), wrapping round. One item: nothing moves. (The
// original traps on a zero count.)
void Native_SelectMenu_MoveCursor(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  const int32_t count = S32(Load32(base, Load32(base, menu + 0x18) + 0x14));
  if (count == 1) return;
  const int32_t sum = S32(Load32(base, menu + 0x1C)) + (ctx.r4.u32 != 0 ? 1 : -1) + count;
  Store32(base, menu + 0x1C, uint32_t(sum - DivW(sum, count) * count));
}

// MenuTable_FindById(table, id): the 0x1C-byte MenuDef in the table's array (+4) whose id (+0) is
// `id`, or 0.
void Native_MenuTable_FindById(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32 + 4;
  const int32_t id = S32(ctx.r4.u32);
  const uint32_t count = Load32(base, array + 0xC);
  for (uint32_t i = 0; i != count; ++i) {
    const uint32_t def = Load32(base, array + 8) + i * 0x1C;
    if (S32(Load32(base, def)) == id) return void(Ret(ctx, def));
  }
  Ret(ctx, 0);
}

// SelectMenu_GetFrameRect(menu, out): the box rect (+28..+34: x, y, w, h) grown to at least
// 150 x 50 around the same centre, into `out`; returns `out`.
void Native_SelectMenu_GetFrameRect(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32, out = ctx.r4.u32;
  for (uint32_t i = 0; i < 16; i += 4) Store32(base, out + i, Load32(base, menu + 0x28 + i));
  const double x = LoadF32(base, out), y = LoadF32(base, out + 4);
  double w = LoadF32(base, out + 8), h = LoadF32(base, out + 0xC);
  const double cx = SuFmadds(w, 0.5, x), cy = SuFmadds(h, 0.5, y);
  if (w < 150.0) w = 150.0;
  StoreF32(base, out + 8, float(w));
  if (h < 50.0) h = 50.0;
  StoreF32(base, out + 0xC, float(h));
  StoreF32(base, out, float(SuFnmsubs(w, 0.5, cx)));
  StoreF32(base, out + 4, float(SuFnmsubs(h, 0.5, cy)));
  Ret(ctx, out);
}

// Array12_Reserve(array, n): frees the array (Array_Free) and, for n != 0, allocates n zeroed
// 12-byte items (data +8); the capacity (+10) becomes n either way. (The check cannot watch the
// new block: it is not known before the call.)
void Native_Array12_Reserve(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32, n = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  CallG(ctx, base, 0x820DF280, sub_820DF280, array);
  if (n != 0) {
    Store32(base, array + 8, uint32_t(SuCallPointer(ctx, base, Load32(base, kSuAllocator), n * 12, 0, kSuAgstlFile, 0xF)));
    for (int32_t i = 0; i < S32(n); ++i) {
      const uint32_t item = Load32(base, array + 8) + uint32_t(i) * 12;
      if (item == 0) continue;
      Store32(base, item, 0);
      Store32(base, item + 4, 0);
      Store32(base, item + 8, 0);
    }
  }
  Store32(base, array + 0x10, n);
}

// Array28_Clear(array): destroys each 0x1C-byte MenuDef (MenuDef_DeletingDestructor(def, 0)) up to
// the capacity (+10), frees the data (+8) and clears data and capacity. Nothing without data.
void Native_Array28_Clear(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  if (Load32(base, array + 8) == 0) return;
  for (int32_t i = 0; i < S32(Load32(base, array + 0x10)); ++i)
    G(820DAF58, Load32(base, array + 8) + uint32_t(i) * 0x1C, 0);
  SuCallPointer(ctx, base, Load32(base, kSuAllocator + 4), Load32(base, array + 8));
  Store32(base, array + 8, 0);
  Store32(base, array + 0x10, 0);
}

// Array28_Reserve(array, n): clears the array (Array28_Clear) and, for n != 0, allocates n empty
// 0x1C-byte MenuDefs (id 0 and an empty item array: table 82001FB0 at +8, +10/+14/+18 zero); the
// capacity (+10) becomes n either way. (The new block is not watched, as for Array12_Reserve.)
void Native_Array28_Reserve(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32, n = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  G(820DAFB8, array);
  if (n != 0) {
    Store32(base, array + 8, uint32_t(SuCallPointer(ctx, base, Load32(base, kSuAllocator), n * 0x1C, 0, kSuAgstlFile, 0xF)));
    for (int32_t i = 0; i < S32(n); ++i) {
      const uint32_t def = Load32(base, array + 8) + uint32_t(i) * 0x1C;
      if (def == 0) continue;
      Store32(base, def, 0);
      Store32(base, def + 8, 0x82001FB0);
      Store32(base, def + 0x10, 0);
      Store32(base, def + 0x14, 0);
      Store32(base, def + 0x18, 0);
    }
  }
  Store32(base, array + 0x10, n);
}

// ================================================================================================
// Small helpers
// ================================================================================================

// FloatTween_Step(tween, f1 seconds): {+0 from, +4 current, +8 target, +C t}. While t < 0.5 it
// advances t by the step and moves current from `from` toward `target` by min(2t, 1).
void Native_FloatTween_Step(PPCContext& ctx, u8* base) {
  const uint32_t tween = ctx.r3.u32;
  const double t0 = LoadF32(base, tween + 0xC);
  if (!(t0 < 0.5)) return;
  const double t = double(float(t0 + ctx.f1.f64));
  StoreF32(base, tween + 0xC, float(t));
  double k = double(float(t * 2.0));
  if (!(k < 1.0)) k = 1.0;
  const double from = LoadF32(base, tween);
  const double span = double(float(from - double(LoadF32(base, tween + 8))));
  StoreF32(base, tween + 4, float(SuFnmsubs(span, k, from)));
}

// UINode_SetClipRect(node, rect {x, y, w, h}): the node's clip rect (+54..+60) set to the rect's
// values cut to whole numbers (toward zero).
void Native_UINode_SetClipRect(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32, rect = ctx.r4.u32;
  for (uint32_t i = 0; i < 16; i += 4)
    StoreF32(base, node + 0x54 + i, float(double(SuFctiwz(LoadF32(base, rect + i)))));
}

// RingBuffer_PopFront(ring, n): drops the oldest entry (head +14 one on, wrapping at the
// capacity +10; count +C one less) n times, through itself for n > 1. n <= 0 does nothing.
void Native_RingBuffer_PopFront(PPCContext& ctx, u8* base) {
  const uint32_t ring = ctx.r3.u32;
  const int32_t n = S32(ctx.r4.u32);
  Frame frame(ctx, base, 0x70);
  if (n == 1) {
    int32_t head = S32(Load32(base, ring + 0x14)) + 1;
    if (!(head < S32(Load32(base, ring + 0x10)))) head = 0;
    Store32(base, ring + 0x14, uint32_t(head));
    Store32(base, ring + 0xC, Load32(base, ring + 0xC) - 1);
  } else if (n > 0) {
    for (int32_t i = n; i != 0; --i) G(820DF628, ring, 1);
  }
}

// RingBuffer_PushBack(ring, entry): appends the 8-byte entry; a full buffer (count +C >= capacity
// +10) drops its oldest one first. (The original traps on a zero capacity.)
void Native_RingBuffer_PushBack(PPCContext& ctx, u8* base) {
  const uint32_t ring = ctx.r3.u32, entry = ctx.r4.u32;
  const int32_t capacity = S32(Load32(base, ring + 0x10));
  if (const int32_t count = S32(Load32(base, ring + 0xC)); !(count < capacity)) {
    int32_t head = S32(Load32(base, ring + 0x14)) + 1;
    if (!(head < capacity)) head = 0;
    Store32(base, ring + 0x14, uint32_t(head));
    Store32(base, ring + 0xC, uint32_t(count - 1));
  }
  const int32_t count = S32(Load32(base, ring + 0xC)) + 1;
  Store32(base, ring + 0xC, uint32_t(count));
  const int32_t last = S32(Load32(base, ring + 0x14)) + count - 1;
  const uint32_t at = Load32(base, ring + 8) + (uint32_t(last - DivW(last, capacity) * capacity) << 3);
  Store32(base, at, Load32(base, entry));
  Store32(base, at + 4, Load32(base, entry + 4));
}

// UIGhost_AgeHistory(ghost, f1 seconds): the ghost's history (a ring buffer at +1C of {?, age}
// entries) first drops as many entries as have an age of exactly 0.5 (the oldest ones), then every
// entry ages by `seconds`, capped at 0.5. (The original traps on a zero capacity.)
void Native_UIGhost_AgeHistory(PPCContext& ctx, u8* base) {
  const uint32_t ghost = ctx.r3.u32, ring = ghost + 0x1C;
  const double seconds = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  auto entry = [&](int32_t i) {
    const int32_t at = S32(Load32(base, ring + 0x14)) + i, capacity = S32(Load32(base, ring + 0x10));
    return Load32(base, ring + 8) + (uint32_t(at - DivW(at, capacity) * capacity) << 3);
  };
  uint32_t old = 0;
  for (int32_t i = 0; i < S32(Load32(base, ring + 0xC)); ++i)
    if (double(LoadF32(base, entry(i) + 4)) == 0.5) ++old;
  G(820DF628, ring, old);
  for (int32_t i = 0; i < S32(Load32(base, ring + 0xC)); ++i) {
    const uint32_t e = entry(i);
    StoreF32(base, e + 4, float(double(LoadF32(base, e + 4)) + seconds));
    const double age = LoadF32(base, entry(i) + 4);
    StoreF32(base, entry(i) + 4, float(age < 0.5 ? age : 0.5));
  }
}
void W_UIGhost_History(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t ring = c.r3.u32 + 0x1C;
  w.push_back({ring, 0x18});
  w.push_back({Load32(base, ring + 8), Load32(base, ring + 0x10) * 8});
}

// ================================================================================================
// CTargetCurve: 4 arcs of 0xC80 bytes. An arc has two strips of 64 vertices (0x18 bytes, the
// colour at +C, alpha in its top byte) at +40 and +670, +C70 speed, +C74 time, +C78 state (0 grow,
// 1 travel, 2 shrink, 3 idle). Each of the 32 steps covers two vertices of each strip.
// ================================================================================================

// The two vertices of each strip for `step`: alpha set to 0xFF.
void SuArcShow(u8* base, uint32_t arc, uint32_t step) {
  for (uint32_t strip : {0x40u, 0x670u})
    for (uint32_t v = 0; v < 2; ++v) {
      const uint32_t at = arc + strip + 0xC + (step * 2 + v) * 0x18;
      Store32(base, at, Load32(base, at) | 0xFF000000u);
    }
}
// ... alpha set to 0 (a byte store).
void SuArcHide(u8* base, uint32_t arc, uint32_t step) {
  for (uint32_t strip : {0x40u, 0x670u})
    for (uint32_t v = 0; v < 2; ++v) Store8(base, arc + strip + 0xC + (step * 2 + v) * 0x18, 0);
}

// TargetCurve_UpdateOne(arc, f1 seconds): the arc's visible part for its state. Growing (0), step i
// shows once speed * i/32 < time, and at time > speed the arc travels (state 1, time 0). Travelling
// (1), only the steps within 82001F44 of the time show (the others keep only bit 31 of their
// alpha); past 82001F40 the time starts again from 0. Shrinking (2) hides the steps as growing
// shows them, then goes idle (3, time 0). Then time += seconds; returns the state.
void Native_TargetCurve_UpdateOne(PPCContext& ctx, u8* base) {
  const uint32_t arc = ctx.r3.u32;
  const uint32_t state = Load32(base, arc + 0xC78);
  const double step = LoadF32(base, 0x82001F3C);
  double at = 0.0;
  if (state == 0 || state == 2) {
    for (uint32_t i = 0; i < 32; ++i) {
      const bool reached = double(float(double(LoadF32(base, arc + 0xC70)) * at)) < double(LoadF32(base, arc + 0xC74));
      if (reached == (state == 0))
        SuArcShow(base, arc, i);
      else
        SuArcHide(base, arc, i);
      at = double(float(at + step));
    }
    if (double(LoadF32(base, arc + 0xC74)) > double(LoadF32(base, arc + 0xC70))) {
      Store32(base, arc + 0xC78, state == 0 ? 1 : 3);
      StoreF32(base, arc + 0xC74, 0.0f);
    }
  } else if (state == 1) {
    const double width = LoadF32(base, 0x82001F44);
    for (uint32_t i = 0; i < 32; ++i) {
      const double time = LoadF32(base, arc + 0xC74);
      if (at < double(float(time - width)) || at > double(float(time + width))) {
        for (uint32_t strip : {0x40u, 0x670u})
          for (uint32_t v = 0; v < 2; ++v) {
            const uint32_t p = arc + strip + 0xC + (i * 2 + v) * 0x18;
            Store32(base, p, Load32(base, p) & 0x80FFFFFFu);
          }
      } else {
        SuArcShow(base, arc, i);
      }
      at = double(float(at + step));
    }
    if (double(LoadF32(base, arc + 0xC74)) > double(LoadF32(base, 0x82001F40))) StoreF32(base, arc + 0xC74, 0.0f);
  }
  const double time = double(float(double(LoadF32(base, arc + 0xC74)) + ctx.f1.f64));
  Ret(ctx, Load32(base, arc + 0xC78));
  StoreF32(base, arc + 0xC74, float(time));
}

// TargetCurve_ShowWhole(arc): shows every step and starts shrinking (state 2, time 0); nothing when
// idle.
void Native_TargetCurve_ShowWhole(PPCContext& ctx, u8* base) {
  const uint32_t arc = ctx.r3.u32;
  if (Load32(base, arc + 0xC78) == 3) return;
  for (uint32_t i = 0; i < 32; ++i) SuArcShow(base, arc, i);
  Store32(base, arc + 0xC78, 2);
  StoreF32(base, arc + 0xC74, 0.0f);
}

// TargetCurve_Update(curve, f1 seconds): updates the 4 arcs; 1 while any is not idle. (The original
// keeps r4 = the arc and r5 = the arcs left across the calls: TargetCurve_UpdateOne leaves them.)
void Native_TargetCurve_Update(PPCContext& ctx, u8* base) {
  const uint32_t curve = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  uint32_t busy = 0;
  for (uint32_t i = 0; i < 4; ++i) {
    const uint32_t arc = curve + i * 0xC80;
    ctx.r3.u64 = arc;
    ctx.r4.u64 = arc;
    ctx.r5.u64 = 4 - i;
    if (CallSet(ctx, base, 0x820DE438, sub_820DE438, kR3 | kR4 | kR5, kF1) != 3) busy = 1;
  }
  Ret(ctx, busy);
}

// TargetCurve_Constructor(curve): every arc idle (state 3) and the arc texture ICON\ETC\curve.png
// loaded into +3200; returns the curve.
void Native_TargetCurve_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t curve = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  for (uint32_t i = 0; i < 4; ++i) Store32(base, curve + 0xC78 + i * 0xC80, 3);
  Store32(base, curve + 0x3200, uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, 0x82001F50, 0)));
  Ret(ctx, curve);
}

// TargetCurve_Draw(curve): saves three render states (820CD020 0x38 / 0x3C / 0x30 into the frame
// at +50 / +54 / +58), draws the 4 arcs additively without depth writes (source blend 6, dest 1)
// with the curve texture (+3200), and puts the three states back.
void Native_TargetCurve_Draw(PPCContext& ctx, u8* base) {
  const uint32_t curve = ctx.r3.u32;
  constexpr uint32_t kDevice = 0x825E86D8;
  Frame frame(ctx, base, 0x90);
  G(82186EC0, Load32(base, kDevice), 0);
  G(820CD020, 0x38, frame.At(0x50));
  G(820CD020, 0x3C, frame.At(0x54));
  G(820CD020, 0x30, frame.At(0x58));
  G(821875C8, Load32(base, kDevice), 0);
  G(82186E60, Load32(base, kDevice), 0);
  G(82186EF8, Load32(base, kDevice), 1);
  G(82187018, Load32(base, kDevice), 6);
  G(821870A8, Load32(base, kDevice), 1);
  for (uint32_t i = 0; i < 4; ++i) G(820DE730, curve + i * 0xC80, Load32(base, curve + 0x3200));
  G(82186E60, Load32(base, kDevice), Load32(base, frame.At(0x50)));
  G(82186EF8, Load32(base, kDevice), Load32(base, frame.At(0x54)));
  G(821875C8, Load32(base, kDevice), Load32(base, frame.At(0x58)));
}

// SelectMenu_Update(menu): with a current def (+18), takes the input (gate = the menu), then:
// A confirms (the menu's slot 0, then [825E2074]+34 gets back the value saved at +48); button
// 0xD, or the stick pushed below -500 while not latched (+44), moves the cursor forward; button
// 0xC, or the stick above 500 while not latched, moves it back. A move sets the latch; the stick
// back within (-150, 150) clears it. The stick's second component (y) is the one read.
void Native_SelectMenu_Update(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  if (Load32(base, menu + 0x18) == 0) return;
  G(820C7088, Input(ctx, base), menu);
  const uint32_t stick = frame.At(0x60);
  const uint32_t input = Input(ctx, base);
  const uint32_t v = uint32_t(CallPure(ctx, base, 0x820C71C8, sub_820C71C8, stick, input, frame.At(0x50)));
  std::memmove(base + (stick & ~0xFu), base + (v & ~0xFu), 16);
  const bool confirm = G(820C70E0, Input(ctx, base), kButtonA, 0) != 0;
  const double y = LoadF32(base, stick + 4);
  if (confirm) {
    CallVirtual(ctx, base, menu, 0);
    Store32(base, Load32(base, 0x825E2074) + 0x34, Load32(base, menu + 0x48));
  } else {
    int move = -1;  // 1 forward, 0 back
    if (G(820C70E0, Input(ctx, base), 0xD, 0) != 0)
      move = 1;
    else if (y < -500.0 && Load32(base, menu + 0x44) == 0)
      move = 1;
    else if (G(820C70E0, Input(ctx, base), 0xC, 0) != 0)
      move = 0;
    else if (y > 500.0 && Load32(base, menu + 0x44) == 0)
      move = 0;
    if (move >= 0) {
      G(820DADF0, menu, uint32_t(move));
      Store32(base, menu + 0x44, 1);
    }
  }
  if (y > -150.0 && y < 150.0) Store32(base, menu + 0x44, 0);
  G(820C7090, Input(ctx, base));
}
void W_SelectMenu_Update(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x4C});
  w.push_back({Load32(base, 0x825E2074) + 0x34, 4});
}

// SelectMenu_Layout(menu): measures each item's text of the current def (+18: items +10, 12 bytes
// each with the text at +8, count +14) with a text node on the stack; the box (+28..+34) gets the
// widest width and the heights summed with 10 between lines, centred on the screen.
void Native_SelectMenu_Layout(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x300);
  const uint32_t node = frame.At(0x50);
  const int32_t n = S32(Load32(base, Load32(base, menu + 0x18) + 0x14));
  G(82200260, node);
  const double gap = LoadF32(base, 0x820017B8);  // 10
  StoreF32(base, menu + 0x30, 0.0f);
  StoreF32(base, menu + 0x34, 0.0f);
  for (int32_t i = 0; i < n; ++i) {
    G(82200108, node, Load32(base, Load32(base, Load32(base, menu + 0x18) + 0x10) + uint32_t(i) * 12 + 8));
    const double w = LoadF32(base, menu + 0x30), m = LoadF32(base, node + 0x44);
    const double line = double(float(double(LoadF32(base, node + 0x48)) + gap));
    StoreF32(base, menu + 0x30, float(w >= m ? w : m));
    StoreF32(base, menu + 0x34, float(line + double(LoadF32(base, menu + 0x34))));
  }
  const double h = double(float(double(LoadF32(base, menu + 0x34)) - gap));
  StoreF32(base, menu + 0x34, float(h));
  const uint32_t renderer = Load32(base, kSuRenderer2D);
  const double w = LoadF32(base, menu + 0x30);
  StoreF32(base, menu + 0x28, float(double(float(double(LoadF32(base, renderer)) - w)) * 0.5));
  StoreF32(base, menu + 0x2C, float(double(float(double(LoadF32(base, renderer + 4)) - h)) * 0.5));
  G(821FFF88, node);
}

// SelectMenu_DrawItems(menu): draws each item's text with a text node on the stack, one under the
// other from the box's corner (+28, +2C) moved by the text margin ([825E2840]+38 / +3C), 10 apart;
// the item under the cursor (+1C) gets the selected look.
void Native_SelectMenu_DrawItems(PPCContext& ctx, u8* base) {
  const uint32_t menu = ctx.r3.u32;
  Frame frame(ctx, base, 0x330);
  const uint32_t node = frame.At(0x60);
  const int32_t n = S32(Load32(base, Load32(base, menu + 0x18) + 0x14));
  G(82200260, node);
  const double x0 = LoadF32(base, menu + 0x28);
  double y = LoadF32(base, menu + 0x2C);
  if (n > 0) {
    const uint32_t margins = Load32(base, 0x825E2840);
    const double my = double(float(double(S32(Load32(base, margins + 0x3C)))));
    const double x = double(float(double(float(double(S32(Load32(base, margins + 0x38))))) + x0));
    const double gap = LoadF32(base, 0x820017B8);  // 10
    for (int32_t i = 0; i < n; ++i) {
      G(82200108, node, Load32(base, Load32(base, Load32(base, menu + 0x18) + 0x10) + uint32_t(i) * 12 + 8));
      StoreF32(base, node + 0x1C, float(x));
      StoreF32(base, node + 0x20, float(my + y));
      if (i == S32(Load32(base, menu + 0x1C)))
        G(821FFB18, node);
      else
        G(821FFB00, node);
      G(821FE0D8, node);
      y = double(float(double(float(double(LoadF32(base, node + 0x48)) + gap)) + y));
    }
  }
  G(821FFF88, node);
}

// ================================================================================================
// Text, icons, cut-ins
// ================================================================================================

constexpr uint32_t kSuLineBuffer = 0x825E1910;  // the one line being measured or drawn (UTF-16)

// Text_Measure(text, f1 line gap, out width, out height): the text's size in the 2D renderer's
// font ([825E89E4]+98, slot 8 measures): its lines are split at "\r\n" into 825E1910; the width is
// the widest line's, the height the lines' plus the gap between them. A '\r' not followed by '\n'
// makes the original search the same place again for ever; so does this.
void Native_Text_Measure(PPCContext& ctx, u8* base) {
  uint32_t line = ctx.r3.u32;
  const uint32_t out_w = ctx.r5.u32, out_h = ctx.r6.u32;
  const double gap = ctx.f1.f64;
  Frame frame(ctx, base, 0xA0);
  const uint32_t font = Load32(base, Load32(base, kSuRenderer2D) + 0x98);
  StoreF32(base, out_h, 0.0f);
  StoreF32(base, out_w, 0.0f);
  while (line != 0) {
    uint32_t from = line, cr;
    for (;;) {
      cr = uint32_t(CallPure(ctx, base, 0x8220B210, sub_8220B210, from, 0xD));
      if (cr == 0 || Load16(base, cr + 2) == 0xA) break;
      from = cr;
    }
    if (cr != 0) {
      const uint32_t bytes = uint32_t(S32(cr - line) >> 1) << 1;
      CallPure(ctx, base, 0x8220A910, sub_8220A910, kSuLineBuffer, line, bytes);
      Store16(base, kSuLineBuffer + bytes, 0);
      line = cr + 4;
    } else {
      CallPure(ctx, base, 0x8220A840, sub_8220A840, line);
      CallPure(ctx, base, 0x8220B288, sub_8220B288, kSuLineBuffer, line);
      line = 0;
    }
    CallVirtual(ctx, base, font, 8, kSuLineBuffer, frame.At(0x50), frame.At(0x54));
    const double w = LoadF32(base, out_w), m = LoadF32(base, frame.At(0x50));
    const double h = double(float(double(LoadF32(base, frame.At(0x54))) + gap));
    StoreF32(base, out_w, float(w >= m ? w : m));
    StoreF32(base, out_h, float(h + double(LoadF32(base, out_h))));
  }
  StoreF32(base, out_h, float(double(LoadF32(base, out_h)) - gap));
}
void W_Text_Measure(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r5.u32, 4});
  w.push_back({c.r6.u32, 4});
  w.push_back({kSuLineBuffer, 0x204});
}

// TextList_Draw(entries, n): draws n 16-byte entries {rect, text, align, colour} with
// Text_DrawInRect.
void Native_TextList_Draw(PPCContext& ctx, u8* base) {
  const uint32_t entries = ctx.r3.u32;
  const int32_t n = S32(ctx.r4.u32);
  Frame frame(ctx, base, 0x70);
  for (int32_t i = 0; i < n; ++i) {
    const uint32_t e = entries + uint32_t(i) * 0x10;
    G(820DC190, Load32(base, e), Load32(base, e + 4), Load32(base, e + 8), Load32(base, e + 0xC));
  }
}

// CutIn_Draw(cutin): while loaded (+10), draws the Global/CUTIN nodes clipped to the cut-in's
// window node (index +1C into the nodes from +20; none when negative): saves the viewport, sets it
// to the window's rect (+1C/+20 position, +44/+48 size), draws, sets the whole screen and puts the
// saved viewport back.
void Native_CutIn_Draw(PPCContext& ctx, u8* base) {
  const uint32_t cutin = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  if (Load32(base, cutin + 0x10) == 0) return;
  const uint32_t saved = frame.At(0x50);
  for (uint32_t i = 0; i < 16; i += 4) StoreF32(base, saved + i, 0.0f);
  G(821F4A20, Load32(base, kSuRenderer2D), saved);
  auto set_viewport = [&](double x, double y, double w, double h) {
    ctx.r3.u64 = Load32(base, kSuRenderer2D);
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = w;
    ctx.f4.f64 = h;
    CallSet(ctx, base, 0x821F5898, sub_821F5898, kR3, kF1 | kF2 | kF3 | kF4);
  };
  if (const int32_t window = S32(Load32(base, cutin + 0x1C)); window >= 0) {
    const uint32_t node = Load32(base, cutin + (uint32_t(window) + 8) * 4);
    set_viewport(LoadF32(base, node + 0x1C), LoadF32(base, node + 0x20), LoadF32(base, node + 0x44),
                 LoadF32(base, node + 0x48));
  }
  const uint32_t gm = uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038));
  G(821F59E0, Load32(base, gm + 0xEC), 0x82000B38, 0x82001B8C);  // "Global", "CUTIN"
  if (S32(Load32(base, cutin + 0x1C)) >= 0) {
    const uint32_t renderer = Load32(base, kSuRenderer2D);
    set_viewport(0.0, 0.0, LoadF32(base, renderer), LoadF32(base, renderer + 4));
  }
  set_viewport(LoadF32(base, saved), LoadF32(base, saved + 4), LoadF32(base, saved + 8), LoadF32(base, saved + 0xC));
}

// IconManager (GlobalManager+114, 0x304 bytes): +1A4 the small portraits' count, +1A8 / +1FC the
// small portrait and flag lists, +250 five loaded textures (one per kind), +264 the atlas nodes
// (two groups of 0x50 bytes).

// IconManager_BindAtlases(manager): for the two atlas groups (names at 825C0338, node counts and
// name tables at 82001D30 as {count, names}), finds the group under the 2D renderer's nodes
// (+16C) and each of its nodes into +264 + 0x50 * group.
void Native_IconManager_BindAtlases(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32;
  Frame frame(ctx, base, 0xA0);
  for (uint32_t g = 0; g < 2; ++g) {
    const int32_t count = S32(Load32(base, 0x82001D30 + g * 8));
    const uint32_t group = uint32_t(G(82200678, Load32(base, kSuRenderer2D) + 0x16C, Load32(base, 0x825C0338 + g * 4)));
    if (group == 0 || count <= 0) continue;
    for (int32_t i = 0; i < count; ++i)
      Store32(base, manager + 0x264 + g * 0x50 + uint32_t(i) * 4,
              uint32_t(G(82201080, group, Load32(base, Load32(base, 0x82001D34 + g * 8) + uint32_t(i) * 4))));
  }
}

// IconManager_LoadCharIcon(manager, kind, id): loads the icon texture of `id` for kind 0 (medium
// portrait %sUI360\ICON\CHAR\MEDIUM\US%03d), 1 (large portrait %sICON\CHAR\LARGE\UN%03d; %s is the
// data root, [825E2840]+40) or any other (flag ICON\FLAG\FL%03d of the id's entry at 82001D40)
// into the kind's slot (+250 + 4 * kind), giving back the texture there before; returns it.
void Native_IconManager_LoadCharIcon(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32, kind = ctx.r4.u32, id = ctx.r5.u32;
  Frame frame(ctx, base, 0x180);
  const uint32_t path = frame.At(0x50);
  if (kind >= 2) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82001D84, Load32(base, 0x82001D40 + id * 4), id);
  } else {
    const uint32_t root = Load32(base, Load32(base, 0x825E2840) + 0x40);
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, kind == 0 ? 0x82001D98 : 0x82001DB8, root, id);
  }
  const uint32_t slot = manager + (kind + 0x94) * 4;
  const uint32_t old = Load32(base, slot);
  const uint32_t texture = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
  if (old != 0) CallVirtual(ctx, base, Load32(base, kResources), 0x44, old);
  Store32(base, slot, texture);
  Ret(ctx, texture);
}
void W_IconManager_LoadCharIcon(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32 + (c.r4.u32 + 0x94) * 4, 4});
}

// IconManager_ReleaseAll(manager): gives back the five loaded textures (+250), clears the atlas
// nodes (+264, 0xA0 bytes), empties the flag and small portrait lists (+1FC, +1A8) and zeroes the
// portrait count (+1A4).
void Native_IconManager_ReleaseAll(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  for (uint32_t i = 0; i < 5; ++i) {
    const uint32_t slot = manager + 0x250 + i * 4;
    if (const uint32_t t = Load32(base, slot); t != 0) {
      CallVirtual(ctx, base, Load32(base, kResources), 0x44, t);
      Store32(base, slot, 0);
    }
  }
  CallPure(ctx, base, 0x82209D60, sub_82209D60, manager + 0x264, 0, 0xA0);
  G(82200A50, manager + 0x1FC);
  G(82200A50, manager + 0x1A8);
  Store32(base, manager + 0x1A4, 0);
}

// ================================================================================================
// UITransitionManager ([825E1FB8], 0x1CE94 bytes): 800 tiles of 0x90 bytes (6 vertices of 0x18:
// x, y, z, colour, u, v) from +0, their states from +1C200 (0 gone, 1 fading, 2 waiting), +1CE80
// the type, +1CE88 the tiles still showing, +1CE8C the sweep's progress.
// ================================================================================================

// UITransition_SetTile(tile, f1 x, f2 y, f3 u, f4 v, colour*): the tile's two triangles: a 32 x 36
// quad from (x - 0.5, y - 0.5) (82001E14 / 82001E1C), its texture a 0.025 x 0.05 rect from
// (u, v) (82001E18 / 82001654), z 0, every vertex the colour at `colour`.
void Native_UITransition_SetTile(PPCContext& ctx, u8* base) {
  const uint32_t tile = ctx.r3.u32, colour = ctx.r8.u32;
  const double u0 = double(float(ctx.f3.f64)), v0 = double(float(ctx.f4.f64));
  const double x0 = double(float(ctx.f1.f64 - 0.5)), y0 = double(float(ctx.f2.f64 - 0.5));
  const double v1 = double(float(ctx.f4.f64 + double(LoadF32(base, 0x82001654))));
  const double y1 = double(float(y0 + double(LoadF32(base, 0x82001E1C))));
  const double x1 = double(float(x0 + double(LoadF32(base, 0x82001E14))));
  const double u1 = double(float(ctx.f3.f64 + double(LoadF32(base, 0x82001E18))));
  const double corners[6][4] = {{x0, y0, u0, v0}, {x0, y1, u0, v1}, {x1, y0, u1, v0},
                                {x1, y0, u1, v0}, {x0, y1, u0, v1}, {x1, y1, u1, v1}};
  for (uint32_t i = 0; i < 6; ++i) {
    const uint32_t vertex = tile + i * 0x18;
    StoreF32(base, vertex, float(corners[i][0]));
    StoreF32(base, vertex + 4, float(corners[i][1]));
    StoreF32(base, vertex + 8, 0.0f);
    StoreF32(base, vertex + 0x10, float(corners[i][2]));
    StoreF32(base, vertex + 0x14, float(corners[i][3]));
    Store32(base, vertex + 0xC, Load32(base, colour));
  }
}

// UITransition_UpdateSweep(manager, f1 seconds): fades the tiles out in order (types 1, 3, 5 from
// the last tile back, the others from the first). Up to 40 waiting tiles (state 2) start fading
// per update; types 4 and 5 start only as many as their progress (+1CE8C, one more each update, at
// most 40). A fading tile's alpha (the top byte of its first vertex's colour) drops by
// seconds * 960 (82001E4C); below 0 the tile is gone (state 0, one fewer showing) at alpha 0. All
// six vertices get the colour alpha:FFFFFF.
void Native_UITransition_UpdateSweep(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32;
  const int32_t type = S32(Load32(base, manager + 0x1CE80));
  int32_t at = 0, starts = 40;
  if (type == 1 || type == 3) {
    at = 799;
  } else if (type == 4 || type == 5) {
    if (type == 5) at = 799;
    const uint32_t progress = manager + 0x1CE8C;
    Store32(base, progress, Load32(base, progress) + 1);
    if (S32(Load32(base, progress)) > 40) Store32(base, progress, 40);
    starts = S32(Load32(base, progress));
  }
  const double rate = LoadF32(base, 0x82001E4C);
  for (uint32_t n = 0; n < 800; ++n, --at) {
    const uint32_t index = uint32_t(at < 0 ? -at : at);
    const uint32_t tile = manager + index * 0x90, state = manager + 0x1C200 + index * 4;
    if (Load32(base, state) == 2 && starts > 0) {
      --starts;
      Store32(base, state, 1);
    }
    if (Load32(base, state) != 1) continue;
    const double alpha = double(float(double(Load8(base, tile + 0xC))));
    int32_t a = SuFctiwz(SuFnmsubs(ctx.f1.f64, rate, alpha));
    if (a < 0) {
      Store32(base, state, 0);
      a = 0;
      Store32(base, manager + 0x1CE88, Load32(base, manager + 0x1CE88) - 1);
    }
    const uint32_t c = (uint32_t(a) << 24) | 0x00FFFFFFu;
    for (uint32_t v = 0; v < 6; ++v) Store32(base, tile + v * 0x18 + 0xC, c);
  }
}

// UITransition_BuildTiles(manager): lays the 800 tiles out over the 40 x 20 grid (32 x 36 pixels,
// 0.025 x 0.05 of the texture each) in the order the type (+1CE80) sweeps them, each in state 2
// (waiting), all with the colour at 825C8E54. Types 2-3: column by column, top to bottom. Types 4-5:
// the diagonals, from the top row's columns 0..39 down to the left, then from the right column's
// rows 1..19 (start x / u at 82001E20 / 82001E24). Others: row by row. Positions are stepped by
// single-precision additions, as the original does.
void Native_UITransition_BuildTiles(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32;
  constexpr uint32_t kColour = 0x825C8E54;
  const double dv = LoadF32(base, 0x82001654), dy = LoadF32(base, 0x82001E1C);
  const double du = LoadF32(base, 0x82001E18), dx = LoadF32(base, 0x82001E14);
  Frame frame(ctx, base, 0xF0);
  uint32_t tile = manager, state = manager + 0x1C200;
  auto set = [&](double x, double y, double u, double v) {
    ctx.r3.u64 = tile;
    ctx.r8.u64 = kColour;
    ctx.f1.f64 = x;
    ctx.f2.f64 = y;
    ctx.f3.f64 = u;
    ctx.f4.f64 = v;
    CallSet(ctx, base, 0x820DD1A8, sub_820DD1A8, kR3 | kR8, kF1 | kF2 | kF3 | kF4);
    Store32(base, state, 2);
    tile += 0x90;
    state += 4;
  };
  auto add = [](double a, double b) { return double(float(a + b)); };
  auto sub = [](double a, double b) { return double(float(a - b)); };
  auto mul = [](double a, double b) { return double(float(a * b)); };
  const int32_t type = S32(Load32(base, manager + 0x1CE80));
  if (type >= 4 && type <= 5) {
    // A diagonal walks left (x, u down) and down (y, v up).
    auto diagonal = [&](double x, double y, double u, double v, int32_t n) {
      for (int32_t i = 0; i < n; ++i) {
        set(x, y, u, v);
        x = sub(x, dx);
        u = sub(u, du);
        y = add(y, dy);
        v = add(v, dv);
      }
    };
    for (int32_t column = 0; column < 40; ++column) {
      const double c = double(float(double(column)));
      diagonal(mul(c, dx), 0.0, mul(c, du), 0.0, std::min(column + 1, 20));
    }
    const double x = LoadF32(base, 0x82001E20), u = LoadF32(base, 0x82001E24);
    for (int32_t row = 1; row < 20; ++row) {
      const double r = double(float(double(row)));
      diagonal(x, mul(r, dy), u, mul(r, dv), 20 - row);
    }
  } else if (type >= 2 && type <= 3) {
    double x = 0.0, u = 0.0;
    for (int32_t column = 0; column < 40; ++column) {
      double y = 0.0, v = 0.0;
      for (int32_t row = 0; row < 20; ++row) {
        set(x, y, u, v);
        y = add(y, dy);
        v = add(v, dv);
      }
      x = add(x, dx);
      u = add(u, du);
    }
  } else {
    double y = 0.0, v = 0.0;
    for (int32_t row = 0; row < 20; ++row) {
      double x = 0.0, u = 0.0;
      for (int32_t column = 0; column < 40; ++column) {
        set(x, y, u, v);
        x = add(x, dx);
        u = add(u, du);
      }
      y = add(y, dy);
      v = add(v, dv);
    }
  }
}

// ================================================================================================
// SceneLight (GlobalManager+E4): light sets of {+0 ambient, +4 count, +8 lights[], +40 params
// (0x40 each)}, slot i at +350 + 0x340 * i.
// ================================================================================================

// SceneLight_LoadScene(lights, id, set): loads <id>.SCN (resource manager slot 0x50) and reads its
// children: "SceneData" gives the set's ambient colour (+0, attribute "Ambient", red and blue
// swapped), each "Light" loads light <ID>.LHT (slot 0x18) into the set's list (+8, count +4) and
// copies the light's 0x40 bytes of params (its +8 object's slot 4) to +40 * (index + 1).
void Native_SceneLight_LoadScene(PPCContext& ctx, u8* base) {
  const uint32_t id = ctx.r4.u32, set = ctx.r5.u32;
  Frame frame(ctx, base, 0xD0);
  const uint32_t resources = Load32(base, kResources);
  const uint32_t scn = uint32_t(G(82173CF8, id, 0x82001E90));  // ".SCN"
  const uint32_t doc = uint32_t(CallVirtual(ctx, base, resources, 0x50, scn));
  Store32(base, set + 4, 0);
  const uint32_t root = uint32_t(G(82123970, doc));
  G(821239A0, root);
  const uint32_t children = uint32_t(G(821239A0, root));
  for (uint32_t node = uint32_t(G(82123978, children)); node != 0; node = uint32_t(G(82123980, children))) {
    const uint32_t name = uint32_t(G(82123970, node));
    if (CallPure(ctx, base, 0x8220A690, sub_8220A690, name, 0x82001E58) == 0) {  // L"SceneData"
      G(82123B50, node, 0x82001E6C, frame.At(0x50));                                // L"Ambient"
      const uint32_t v = Load32(base, frame.At(0x50));
      Store32(base, set, ((v >> 16) & 0xFF) | ((v & 0xFF) << 16) | (v & 0xFF00FF00u));
      continue;
    }
    const uint32_t name2 = uint32_t(G(82123970, node));
    if (CallPure(ctx, base, 0x8220A690, sub_8220A690, name2, 0x82001E7C) != 0) continue;  // L"Light"
    G(82123A88, node, 0x82000F18, frame.At(0x54));                                       // L"ID"
    const uint32_t lht = uint32_t(G(82173CF8, Load32(base, frame.At(0x54)), 0x82001E88));
    const uint32_t light = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x18, lht));
    if (light == 0) continue;
    Store32(base, set + (Load32(base, set + 4) + 2) * 4, light);
    const uint32_t params = uint32_t(CallVirtual(ctx, base, Load32(base, light + 8), 4));
    const uint32_t to = set + ((Load32(base, set + 4) + 1) << 6);
    for (uint32_t i = 0; i < 0x40; i += 0x10) std::memmove(base + ((to + i) & ~0xFu), base + ((params + i) & ~0xFu), 16);
    Store32(base, set + 4, Load32(base, set + 4) + 1);
  }
}
void W_SceneLight_LoadScene(std::vector<Range>& w, const PPCContext& c, const u8*) { w.push_back({c.r5.u32, 0x340}); }

// SceneLight_LoadAll(lights): loads the scenes 0x686B4 and 0x68718 into the two slots (+350, +690),
// the ids through a two-word array in the frame (+50).
void Native_SceneLight_LoadAll(PPCContext& ctx, u8* base) {
  const uint32_t lights = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, frame.At(0x50), 0x686B4);
  Store32(base, frame.At(0x54), 0x68718);
  for (uint32_t i = 0; i < 2; ++i) G(820DDD20, lights, Load32(base, frame.At(0x50 + 4 * i)), lights + 0x350 + i * 0x340);
}
void W_SceneLight_LoadAll(std::vector<Range>& w, const PPCContext& c, const u8*) { w.push_back({c.r3.u32 + 0x350, 0x680}); }

// SceneLight_Release(lights): gives back (resource manager slot 0x1C) the resources listed at +698,
// [+694] of them.
void Native_SceneLight_Release(PPCContext& ctx, u8* base) {
  const uint32_t lights = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  for (int32_t i = 0; i < S32(Load32(base, lights + 0x694)); ++i)
    CallVirtual(ctx, base, Load32(base, kResources), 0x1C, Load32(base, lights + 0x698 + uint32_t(i) * 4));
}

// SceneLight_ApplyLights(lights, set): makes the set's ambient (+0) the scene's (82174D48 on the
// scene manager [825E2344]), resets the scene's lights (its scene +8, slot 0x28), then for each
// light of the set: its slot 0x20, then slot 0x14 with [825E2484]+130.
void Native_SceneLight_ApplyLights(PPCContext& ctx, u8* base) {
  const uint32_t set = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  G(82174D48, Load32(base, 0x825E2344), Load32(base, set));
  CallVirtual(ctx, base, Load32(base, Load32(base, 0x825E2344) + 8), 0x28);
  for (int32_t i = 0; i < S32(Load32(base, set + 4)); ++i) {
    const uint32_t light = Load32(base, set + 8 + uint32_t(i) * 4);
    CallVirtual(ctx, base, light, 0x20);
    CallVirtual(ctx, base, light, 0x14, Load32(base, Load32(base, 0x825E2484) + 0x130));
  }
}

// SceneLight_DetachLights(lights, set): each light of the set: slot 0x24, then slot 0x18.
void Native_SceneLight_DetachLights(PPCContext& ctx, u8* base) {
  const uint32_t set = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  for (int32_t i = 0; i < S32(Load32(base, set + 4)); ++i) {
    const uint32_t light = Load32(base, set + 8 + uint32_t(i) * 4);
    CallVirtual(ctx, base, light, 0x24);
    CallVirtual(ctx, base, light, 0x18);
  }
}

// SceneLight_SetLightParams(lights, slot, extra): for each light of slot `slot`, its object (+8)
// gets the light's params (+40 + 0x40 * i of the set) through slot 0x2C (kind 0), then `extra`
// (kind 2) when given.
void Native_SceneLight_SetLightParams(PPCContext& ctx, u8* base) {
  const uint32_t set = ctx.r3.u32 + ctx.r4.u32 * 0x340 + 0x350, extra = ctx.r5.u32;
  Frame frame(ctx, base, 0x90);
  for (int32_t i = 0; i < S32(Load32(base, set + 4)); ++i) {
    const uint32_t light = Load32(base, set + 8 + uint32_t(i) * 4);
    CallVirtual(ctx, base, Load32(base, light + 8), 0x2C, set + 0x40 + uint32_t(i) * 0x40, 0);
    if (extra != 0) CallVirtual(ctx, base, Load32(base, light + 8), 0x2C, extra, 2);
  }
}

// ================================================================================================
// UIHelpBar ([825E1FBC], 0x28 bytes): +0 the start x, +4 the "help" node, +8.. the button nodes.
// ================================================================================================

// UIHelpBar_Bind(bar, root): finds "Group" under the root (its +25C cleared: the check cannot watch
// it, the node is not known before the call), then in it "help" (+4) and the buttons circle, X,
// start, select, triangle, square, LB01, RB01 (+8..+24); the bar starts at help's x + 0.2 * its
// width - 5.
void Native_UIHelpBar_Bind(PPCContext& ctx, u8* base) {
  const uint32_t bar = ctx.r3.u32, root = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t group = FindChild(ctx, base, root, 0x82001F28);  // "Group"
  Store32(base, group + 0x25C, 0);
  Store32(base, bar + 4, FindChild(ctx, base, group, 0x82001F20));  // "help"
  static constexpr uint32_t kButtons[] = {0x82001F10, 0x82001F04, 0x82001EF4, 0x82001EE4,
                                          0x82001ED4, 0x82001EC4, 0x82001EBC, 0x82001EB4};
  for (uint32_t i = 0; i < 8; ++i) Store32(base, bar + 8 + i * 4, FindChild(ctx, base, group, kButtons[i]));
  const uint32_t help = Load32(base, bar + 4);
  const double x = SuFmadds(LoadF32(base, help + 0x48), double(LoadF32(base, 0x82000E88)), LoadF32(base, help + 0x20));
  StoreF32(base, bar, float(x - double(LoadF32(base, 0x82001EB0))));
}

// Text_DrawMultiline(f1 x, f2 y, f3 line gap, text, colour, line align, block align): measures the
// text (Text_Measure), places the block at (x, y) by `block align`, sets the font's colour (slot 0xC,
// with 825C8E50), then draws each "\r\n" line (copied into 825E1910) with the text renderer
// (GlobalManager+4), its x placed in the block's rect by `line align` (Align_InRect), its y the
// running y (the y Align_InRect gives is not used). Lines are their height + the gap apart. A lone
// '\r' loops for ever, as in Text_Measure.
void Native_Text_DrawMultiline(PPCContext& ctx, u8* base) {
  const double x = ctx.f1.f64, y0 = ctx.f2.f64, gap = ctx.f3.f64;
  uint32_t line = ctx.r5.u32;
  const uint32_t colour = ctx.r6.u32, line_align = ctx.r7.u32, block_align = ctx.r8.u32;
  Frame frame(ctx, base, 0x110);
  const uint32_t at_x = frame.At(0x78), at_y = frame.At(0x74), size_w = frame.At(0x80), size_h = frame.At(0x7C);
  const uint32_t rect = frame.At(0x90), rgba = frame.At(0x70);
  StoreF32(base, at_x, float(x));
  StoreF32(base, at_y, float(y0));
  ctx.r3.u64 = line;
  ctx.r5.u64 = size_w;
  ctx.r6.u64 = size_h;
  ctx.f1.f64 = gap;
  CallSet(ctx, base, 0x820DC000, sub_820DC000, kR3 | kR5 | kR6, kF1);
  const double w = LoadF32(base, size_w), h = LoadF32(base, size_h);
  ctx.r7.u64 = block_align;
  ctx.r8.u64 = at_x;
  ctx.r9.u64 = at_y;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y0;
  ctx.f3.f64 = w;
  ctx.f4.f64 = h;
  CallSet(ctx, base, 0x820DBA10, sub_820DBA10, kR7 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  StoreF32(base, rect + 8, float(w));
  StoreF32(base, rect + 0xC, float(h));
  StoreF32(base, rect, LoadF32(base, at_x));
  Store32(base, rgba, colour);
  const uint32_t font = Load32(base, Load32(base, kSuRenderer2D) + 0x98);
  double y = LoadF32(base, at_y);
  StoreF32(base, rect + 4, float(y));
  CallVirtual(ctx, base, font, 0xC, rgba, 0x825C8E50);
  const double big = LoadF32(base, 0x82001834);  // 5000
  while (line != 0) {
    uint32_t from = line, cr;
    for (;;) {
      cr = uint32_t(CallPure(ctx, base, 0x8220B210, sub_8220B210, from, 0xD));
      if (cr == 0 || Load16(base, cr + 2) == 0xA) break;
      from = cr;
    }
    if (cr != 0) {
      const uint32_t bytes = uint32_t(S32(cr - line) >> 1) << 1;
      CallPure(ctx, base, 0x8220A910, sub_8220A910, kSuLineBuffer, line, bytes);
      Store16(base, kSuLineBuffer + bytes, 0);
      line = cr + 4;
    } else {
      CallPure(ctx, base, 0x8220A840, sub_8220A840, line);
      CallPure(ctx, base, 0x8220B288, sub_8220B288, kSuLineBuffer, line);
      line = 0;
    }
    CallVirtual(ctx, base, font, 8, kSuLineBuffer, size_w, at_x);
    ctx.r3.u64 = rect;
    ctx.r6.u64 = line_align;
    ctx.r7.u64 = size_h;
    ctx.r8.u64 = at_y;
    ctx.f1.f64 = LoadF32(base, size_w);
    ctx.f2.f64 = LoadF32(base, at_x);
    CallSet(ctx, base, 0x820DBB10, sub_820DBB10, kR3 | kR6 | kR7 | kR8, kF1 | kF2);
    const uint32_t gm = uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038));
    ctx.r3.u64 = Load32(base, gm + 4);
    ctx.r6.u64 = kSuLineBuffer;
    ctx.r7.u64 = 0;
    ctx.r8.u64 = colour;
    ctx.f1.f64 = LoadF32(base, size_h);
    ctx.f2.f64 = y;
    ctx.f3.f64 = 1.0;
    ctx.f4.f64 = 1.0;
    ctx.f5.f64 = big;
    ctx.f6.f64 = big;
    ctx.f7.f64 = 0.0;
    ctx.f8.f64 = 0.0;
    CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
    y = double(float(double(float(double(LoadF32(base, at_x)) + gap)) + y));
  }
}
void W_SuLineBuffer(std::vector<Range>& w, const PPCContext&, const u8*) { w.push_back({kSuLineBuffer, 0x204}); }

// UIHelpBar_Draw(bar, entries, n): the bottom-of-screen button hints. Draws the "help" node (+4),
// then for each 8-byte entry {button, text}: puts the button's node (+8 + 4 * button) at the
// running x (from 82001F38) and draws it; x moves past it (its width +44, + 82001660); unless the
// text is empty (wcscmp with 82001F30), draws the text at (x, bar's y +0) and moves x past its width
// + 82001F34.
void Native_UIHelpBar_Draw(PPCContext& ctx, u8* base) {
  const uint32_t bar = ctx.r3.u32;
  uint32_t entry = ctx.r4.u32;
  const uint32_t n = ctx.r5.u32;
  Frame frame(ctx, base, 0xD0);
  double x = LoadF32(base, 0x82001F38);
  const uint32_t gm = uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038));
  const uint32_t drawer = Load32(base, gm + 4);
  G(821FE0D8, Load32(base, bar + 4));
  const double text_gap = LoadF32(base, 0x82001F34), big = LoadF32(base, 0x82001834);
  const double button_gap = LoadF32(base, 0x82001660);
  for (uint32_t i = 0; i < n; ++i, entry += 8) {
    auto node = [&] { return Load32(base, bar + (Load32(base, entry) + 2) * 4); };
    StoreF32(base, node() + 0x1C, float(x));
    G(821FE0D8, node());
    x = double(float(double(float(double(LoadF32(base, node() + 0x44)) + x)) + button_gap));
    if (CallPure(ctx, base, 0x8220A690, sub_8220A690, 0x82001F30, Load32(base, entry + 4)) == 0) continue;
    ctx.r3.u64 = drawer;
    ctx.r6.u64 = Load32(base, entry + 4);
    ctx.r7.u64 = 0;
    ctx.r8.u64 = 0xFFFFFFFFFFFFFFFFull;
    ctx.f1.f64 = x;
    ctx.f2.f64 = LoadF32(base, bar);
    ctx.f3.f64 = 1.0;
    ctx.f4.f64 = 1.0;
    ctx.f5.f64 = big;
    ctx.f6.f64 = big;
    ctx.f7.f64 = 0.0;
    ctx.f8.f64 = 0.0;
    CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, 0xFF);
    ctx.r3.u64 = drawer;
    ctx.r4.u64 = Load32(base, entry + 4);
    ctx.f1.f64 = 1.0;
    ctx.f2.f64 = 1.0;
    CallSet(ctx, base, 0x82178838, sub_82178838, kR3 | kR4, kF1 | kF2);
    x = double(float(double(float(ctx.f1.f64 + x)) + text_gap));
  }
}
void W_UIHelpBar_Draw(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  for (uint32_t i = 0; i < c.r5.u32 && i < 64; ++i)
    w.push_back({Load32(base, c.r3.u32 + (Load32(base, c.r4.u32 + i * 8) + 2) * 4) + 0x1C, 4});
}

// The icon manager (GlobalManager+114).
uint32_t SuIcons(PPCContext& ctx, u8* base) {
  return Load32(base, uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)) + 0x114);
}
void SuSpriteDraw(PPCContext& ctx, u8* base, double x, double y, double w, double h, uint32_t sprite, uint32_t colour) {
  ctx.r5.u64 = sprite;
  ctx.r6.u64 = colour;
  ctx.r7.u64 = 0;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = w;
  ctx.f4.f64 = h;
  CallSet(ctx, base, 0x820DBB68, sub_820DBB68, kR5 | kR6 | kR7, kF1 | kF2 | kF3 | kF4);
}
void SuSpriteDrawInRect(PPCContext& ctx, u8* base, uint32_t rect, uint32_t sprite, uint32_t colour, uint32_t align,
                        double w, double h) {
  ctx.r3.u64 = rect;
  ctx.r4.u64 = sprite;
  ctx.r5.u64 = colour;
  ctx.r6.u64 = align;
  ctx.f1.f64 = w;
  ctx.f2.f64 = h;
  CallSet(ctx, base, 0x820DBC20, sub_820DBC20, kR3 | kR4 | kR5 | kR6, kF1 | kF2);
}
// Align_ApplyToPoint into two words of the caller's frame (where both icon functions keep x and y).
void SuAlign(PPCContext& ctx, u8* base, double x, double y, double w, double h, uint32_t align, uint32_t out_x,
             uint32_t out_y) {
  ctx.r7.u64 = align;
  ctx.r8.u64 = out_x;
  ctx.r9.u64 = out_y;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = w;
  ctx.f4.f64 = h;
  CallSet(ctx, base, 0x820DBA10, sub_820DBA10, kR7 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
}
// Both keep x and y in the caller's frame (entry r1 + 14 / + 1C).
void W_SuIconXY(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r1.u32 + 0x14, 4});
  w.push_back({c.r1.u32 + 0x1C, 4});
}

// Icon_DrawType5WithOverlay(f1 x, f2 y, f3 scale, index, overlay, colour, align): with an index,
// draws icon type 5 `index` scaled by `scale` and placed at (x, y) by `align`; then, for an overlay
// > 0, icon type 6 `overlay` (sub = index) scaled alike, in the bottom-right (index 3) or
// bottom-left corner of the first. Uses two temporary sprites (frame +4A0, +60) and an object at
// +8E0.
void Native_Icon_DrawType5WithOverlay(PPCContext& ctx, u8* base) {
  const double x = ctx.f1.f64, y = ctx.f2.f64, scale = ctx.f3.f64;
  const uint32_t index = ctx.r5.u32, overlay = ctx.r6.u32, colour = ctx.r7.u32, align = ctx.r8.u32;
  const uint32_t at_x = ctx.r1.u32 + 0x14, at_y = ctx.r1.u32 + 0x1C;
  Frame frame(ctx, base, 0xDE0);
  const uint32_t holder = frame.At(0x8E0), icon = frame.At(0x4A0), mark = frame.At(0x60), rect = frame.At(0x50);
  StoreF32(base, at_x, float(x));
  StoreF32(base, at_y, float(y));
  G(821FE3F8, holder);
  G(821FDF08, icon);
  G(821FDF08, mark);
  if (index != 0) {
    const uint32_t icons = SuIcons(ctx, base);
    G(820DCF08, icons, 5, index, icon, 0);
    const double w = double(float(double(LoadF32(base, icon + 0x20C)) * scale));
    const double h = double(float(double(LoadF32(base, icon + 0x210)) * scale));
    SuAlign(ctx, base, x, y, w, h, align, at_x, at_y);
    const double ax = LoadF32(base, at_x), ay = LoadF32(base, at_y);
    SuSpriteDraw(ctx, base, ax, ay, w, h, icon, colour);
    StoreF32(base, rect, float(ax));
    StoreF32(base, rect + 4, float(ay));
    StoreF32(base, rect + 8, float(w));
    StoreF32(base, rect + 0xC, float(h));
    if (S32(overlay) > 0) {
      const uint32_t icons2 = SuIcons(ctx, base);
      G(820DCF08, icons2, 6, overlay, mark, index);
      const double mw = double(float(double(LoadF32(base, mark + 0x20C)) * scale));
      const double mh = double(float(double(LoadF32(base, mark + 0x210)) * scale));
      SuSpriteDrawInRect(ctx, base, rect, mark, colour, S32(index) == 3 ? 0x22 : 0x20, mw, mh);
    }
  }
  G(821FDB18, mark);
  G(821FDB18, icon);
  G(821FE148, holder);
}

// Icon_DrawType2WithMark(f1 x, f2 y, index, mark, empty, colour, align): draws icon type 2 `index`
// at its own size, placed at (x, y) by `align`; index 0 gets icon type 4 `empty` in its bottom-right
// corner, another index with `mark` set gets icon type 3 `index` at (+9, +7). Temporary sprites at
// frame +60 and +4A0, an object at +8E0.
void Native_Icon_DrawType2WithMark(PPCContext& ctx, u8* base) {
  const double x = ctx.f1.f64, y = ctx.f2.f64;
  const uint32_t index = ctx.r5.u32, mark = ctx.r6.u32, empty = ctx.r7.u32, colour = ctx.r8.u32, align = ctx.r9.u32;
  const uint32_t at_x = ctx.r1.u32 + 0x14, at_y = ctx.r1.u32 + 0x1C;
  Frame frame(ctx, base, 0xDD0);
  const uint32_t holder = frame.At(0x8E0), icon = frame.At(0x60), extra = frame.At(0x4A0), rect = frame.At(0x50);
  StoreF32(base, at_x, float(x));
  StoreF32(base, at_y, float(y));
  G(821FE3F8, holder);
  G(821FDF08, icon);
  G(820DCF08, SuIcons(ctx, base), 2, index, icon, 0);
  SuAlign(ctx, base, x, y, LoadF32(base, icon + 0x20C), LoadF32(base, icon + 0x210), align, at_x, at_y);
  const double own = LoadF32(base, 0x82000CE0);  // -1: the sprite's own size
  const double ax = LoadF32(base, at_x), ay = LoadF32(base, at_y);
  SuSpriteDraw(ctx, base, ax, ay, own, own, icon, colour);
  StoreF32(base, rect, float(ax));
  StoreF32(base, rect + 4, float(ay));
  StoreF32(base, rect + 8, float(double(LoadF32(base, icon + 0x20C))));  // (through a double, as lfs/stfs)
  StoreF32(base, rect + 0xC, float(double(LoadF32(base, icon + 0x210))));
  if (index == 0) {
    G(821FDF08, extra);
    G(820DCF08, SuIcons(ctx, base), 4, empty, extra, 0);
    SuSpriteDrawInRect(ctx, base, rect, extra, colour, 0x22, own, own);
    G(821FDB18, extra);
  } else if (mark != 0) {
    G(821FDF08, extra);
    G(820DCF08, SuIcons(ctx, base), 3, index, extra, 0);
    SuSpriteDraw(ctx, base, double(float(ax + double(LoadF32(base, 0x82001BBC)))),
                 double(float(ay + double(LoadF32(base, 0x82001BC0)))), own, own, extra, colour);
    G(821FDB18, extra);
  }
  G(821FDB18, icon);
  G(821FE148, holder);
}

// MsgBoxFrame_Draw9Slice(rect {x, y, w, h}, style): draws the 9-slice frame of node Global/MsgBox's
// child `style` around the rect. Piece k (child k of the style, k = 3a + b) is a DrawQuad on the
// stack (frame +B0 + 0x24 k: table 82001FC0, +4 the piece's rect, +14 where it goes): its x is
// rect.x - piece w for a = 0, rect.x for a = 1 (and its width the rect's), rect.x + rect.w for
// a = 2; its y likewise from b and the rect's y and height. Each piece's image (child slot 0x5C into
// the quad at +60) is drawn with UIImage_DrawClipped; the 9 quads then get the table 82001BB0.
void Native_MsgBoxFrame_Draw9Slice(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32, style = ctx.r4.u32;
  Frame frame(ctx, base, 0x240);
  const uint32_t rect = frame.At(0x50), image = frame.At(0x60);
  auto quad = [&](uint32_t k) { return frame.At(0xB0) + k * 0x24; };
  for (uint32_t k = 0; k < 9; ++k) {
    for (uint32_t i = 4; i <= 0x20; i += 4) StoreF32(base, quad(k) + i, 0.0f);
    Store32(base, quad(k), 0x82001FC0);
  }
  G(820DC128, image);
  const uint32_t gm = uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038));
  const uint32_t file = uint32_t(G(821F5B20, Load32(base, gm + 0xEC), 0x82000B38));  // "Global"
  const uint32_t msgbox = uint32_t(G(821F64F0, file, 0x82000B1C));                 // "MsgBox"
  const uint32_t pieces = uint32_t(G(821FFCB0, msgbox, style));
  for (uint32_t i = 0; i < 16; i += 4) StoreF32(base, rect + i, 0.0f);
  auto piece_rect = [&](uint32_t k) {
    const uint32_t child = uint32_t(G(821FFCB0, pieces, k));
    G(821FFC88, child, rect);
  };
  auto f = [&](uint32_t a) { return double(LoadF32(base, a)); };
  for (uint32_t a = 0; a < 3; ++a)
    for (uint32_t b = 0; b < 3; ++b) {
      const uint32_t q = quad(a * 3 + b);
      piece_rect(a * 3 + b);
      for (uint32_t i = 0; i < 16; i += 4) {
        StoreF32(base, q + 0x14 + i, float(f(rect + i)));
        StoreF32(base, q + 4 + i, float(f(rect + i)));
      }
      double x;
      if (a == 0) {
        x = double(float(f(box) - f(rect + 8)));
      } else if (a == 1) {
        StoreF32(base, q + 0x1C, float(f(box + 8)));
        x = f(box);
      } else {
        x = double(float(f(box + 8) + f(box)));
      }
      StoreF32(base, q + 0x14, float(x));
    }
  for (uint32_t b = 0; b < 3; ++b)
    for (uint32_t a = 0; a < 3; ++a) {
      const uint32_t q = quad(a * 3 + b);
      piece_rect(a * 3 + b);
      double y;
      if (b == 0) {
        y = double(float(f(box + 4) - f(rect + 0xC)));
      } else if (b == 1) {
        StoreF32(base, q + 0x20, float(f(box + 0xC)));
        y = f(box + 4);
      } else {
        y = double(float(f(box + 0xC) + f(box + 4)));
      }
      StoreF32(base, q + 0x18, float(y));
    }
  for (uint32_t k = 0; k < 9; ++k) {
    const uint32_t child = uint32_t(G(821FFCB0, pieces, k));
    CallVirtual(ctx, base, child, 0x5C, image);
    G(821F5390, Load32(base, kSuRenderer2D), quad(k), image);
  }
  for (uint32_t k = 9; k-- > 0;) Store32(base, quad(k), 0x82001BB0);
}

// IconManager_LoadFlagIcons(manager): the flag list (+1FC) cleared for 13, then flag i loaded from
// ICON\FLAG\FL%03d with the i-th id of 82001D40.
void Native_IconManager_LoadFlagIcons(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32 + 0x1FC;
  Frame frame(ctx, base, 0x180);
  const uint32_t path = frame.At(0x50);
  G(82200B98, list, 0xD);
  for (uint32_t i = 0; i < 13; ++i) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82001D84, Load32(base, 0x82001D40 + i * 4));
    G(822009B0, list, path, i);
  }
}

// IconManager_LoadCharIcons(manager): with characters (+1A4 of them, ids at +100), the small
// portrait list (+1A8) cleared for that many, then each one's portrait loaded under its id.
void Native_IconManager_LoadCharIcons(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32, list = manager + 0x1A8;
  Frame frame(ctx, base, 0x80);
  if (Load32(base, manager + 0x1A4) == 0) return;
  G(82200B98, list, Load32(base, manager + 0x1A4));
  for (int32_t i = 0; i < S32(Load32(base, manager + 0x1A4)); ++i) {
    const uint32_t id = Load32(base, manager + 0x100 + uint32_t(i) * 4);
    const uint32_t path = uint32_t(G(820DCD58, manager, id));
    G(822009B0, list, path, id);
  }
}

// IconManager_ApplyIcon(manager, type, index, sprite, sub): puts icon `index` of `type` into the
// sprite; returns the sprite. 0 small portrait (list +1A8), 11 flag (list +1FC), 9 / 10 medium /
// large portrait (IconManager_LoadCharIcon), 1 / 2 / 7 / 4 atlas frames of +280 / +288 / +278 / +27C
// (type 4 index 10 instead the fixed rect of node +28C), 3 the fixed rect of node +290 (its texture
// +438, UV +204..+210), 5 / 8 1-based frames of +26C / +284 (0: no texture), 6 no texture, then
// for sub 3 / 4 frame index - 1 of +270 / +274. Types above 11 do nothing.
void Native_IconManager_ApplyIcon(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32, type = ctx.r4.u32, index = ctx.r5.u32, sprite = ctx.r6.u32;
  const int32_t sub = S32(ctx.r7.u32);
  Frame frame(ctx, base, 0x80);
  auto atlas = [&](uint32_t node, uint32_t frame_index) { G(821FE090, node, frame_index, sprite); };
  auto texture = [&](uint32_t t) { G(821FDE20, sprite, t); };
  auto rect = [&](uint32_t node) {
    ctx.r3.u64 = sprite;
    ctx.r4.u64 = Load32(base, node + 0x438);
    ctx.f1.f64 = LoadF32(base, node + 0x204);
    ctx.f2.f64 = LoadF32(base, node + 0x208);
    ctx.f3.f64 = LoadF32(base, node + 0x20C);
    ctx.f4.f64 = LoadF32(base, node + 0x210);
    CallSet(ctx, base, 0x821FDD08, sub_821FDD08, kR3 | kR4, kF1 | kF2 | kF3 | kF4);
  };
  switch (type) {
    case 0: texture(uint32_t(G(82200B00, manager + 0x1A8, index))); break;
    case 1: atlas(Load32(base, manager + 0x280), index); break;
    case 2: atlas(Load32(base, manager + 0x288), index); break;
    case 3: rect(Load32(base, manager + 0x290)); break;
    case 4:
      if (S32(index) == 10)
        rect(Load32(base, manager + 0x28C));
      else
        atlas(Load32(base, manager + 0x27C), index);
      break;
    case 5:
      if (index == 0)
        texture(0);
      else
        atlas(Load32(base, manager + 0x26C), index - 1);
      break;
    case 6:
      texture(0);
      if (sub == 3 || sub == 4) atlas(Load32(base, manager + (uint32_t(sub) + 0x99) * 4), index - 1);
      break;
    case 7: atlas(Load32(base, manager + 0x278), index); break;
    case 8:
      if (index == 0)
        texture(0);
      else
        atlas(Load32(base, manager + 0x284), index - 1);
      break;
    case 9: texture(uint32_t(G(820DCC88, manager, 0, index))); break;
    case 10: texture(uint32_t(G(820DCC88, manager, 1, index))); break;
    case 11: texture(uint32_t(G(82200B00, manager + 0x1FC, index))); break;
    default: break;
  }
  Ret(ctx, sprite);
}

// SceneLight_Constructor(lights): both slots' param arrays (+390, +6D0: 12 of 0x40 bytes) made with
// EmptyFunction as their constructor; no slot active (+0 = 3); returns the object.
void Native_SceneLight_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t lights = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t i = 0; i < 2; ++i) G(820CCC70, lights + 0x390 + i * 0x340, 0x40, 0xC, 0x823A73A8);
  Store32(base, lights, 3);
  Ret(ctx, lights);
}

// SpriteFont_DrawString(f1 x, f2 y, f3 w, f4 h, f5 spacing, text, atlas, r10 first char; on the
// stack: +54 align, +5C colour 0xAARRGGBB): draws the ASCII text one atlas frame per character
// (frame = char - first char; spaces are skipped but take their room) with a temporary sprite
// (frame +70) whose atlas (+4A0) is `atlas`. w or h of -1 means the atlas cell's size (821FDEC0).
// Characters are w + spacing apart; the whole line (n * (w + spacing) - spacing wide) is placed at
// (x, y) by `align`. Afterwards the 2D renderer's colour mode (+228) is reset to 0.
void Native_SpriteFont_DrawString(PPCContext& ctx, u8* base) {
  const double x = ctx.f1.f64, y = ctx.f2.f64, spacing = ctx.f5.f64;
  double w = ctx.f3.f64, h = ctx.f4.f64;
  const uint32_t text = ctx.r5.u32, atlas = ctx.r6.u32;
  const int8_t first = int8_t(ctx.r10.u8);
  const uint32_t align = Load32(base, ctx.r1.u32 + 0x54), colour = Load32(base, ctx.r1.u32 + 0x5C);
  Frame frame(ctx, base, 0x570);
  const uint32_t sprite = frame.At(0x70), at_x = frame.At(0x58), at_y = frame.At(0x50);
  uint32_t len = 0;
  while (Load8(base, text + len) != 0) ++len;
  G(821FDEC0, atlas, frame.At(0x60), frame.At(0x54));
  const double own = LoadF32(base, 0x82000CE0);  // -1
  if (w == own) w = LoadF32(base, frame.At(0x60));
  if (h == own) h = LoadF32(base, frame.At(0x54));
  const double step = double(float(w + spacing));
  // (the original converts the length through the frame word at +58, which Align then overwrites)
  Store64(base, at_x, uint64_t(int64_t(int32_t(len))));
  StoreF32(base, at_y, float(y));
  const double n = double(float(double(int32_t(len))));
  ctx.r7.u64 = align;
  ctx.r8.u64 = at_x;
  ctx.r9.u64 = at_y;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = double(float(std::fma(n, step, -spacing)));
  ctx.f4.f64 = h;
  CallSet(ctx, base, 0x820DBA10, sub_820DBA10, kR7 | kR8 | kR9, kF1 | kF2 | kF3 | kF4);
  double cx = LoadF32(base, at_x);
  G(821FE3F8, sprite);
  Store32(base, sprite + 0x4A0, atlas);
  G(821FFBC8, sprite, (colour >> 16) & 0xFF, (colour >> 8) & 0xFF, colour & 0xFF, colour >> 24);
  for (int32_t i = 0; i < S32(len); ++i) {
    const int32_t ch = int8_t(Load8(base, text + uint32_t(i)));
    if (ch != 0x20) {
      StoreF32(base, sprite + 0x1C, float(cx));
      StoreF32(base, sprite + 0x20, float(double(LoadF32(base, at_y))));
      StoreF32(base, sprite + 0x44, float(w));
      StoreF32(base, sprite + 0x48, float(h));
      G(821FE2C8, sprite, uint32_t(ch - first));
      G(821FE0D8, sprite);
    }
    cx = double(float(step + cx));
  }
  Store32(base, Load32(base, kSuRenderer2D) + 0x228, 0);
  G(821FE148, sprite);
}
void W_SuColourMode(std::vector<Range>& w, const PPCContext&, const u8* base) {
  w.push_back({Load32(base, kSuRenderer2D) + 0x228, 4});
}

// SpriteFont_DrawNumber(f1 x, f2 y, f3 w, f4 h, f5 spacing, value, atlas, r10 align; on the stack
// +54 colour): draws the number with SpriteFont_DrawString (digits from '0'). When y is exactly
// 299.5 (82001BB8) the colour mode ([825E89E4]+228) is first set from the value: 1 at 90 and over,
// 2 at 80 and over, 3 below; it is 0 again afterwards.
void Native_SpriteFont_DrawNumber(PPCContext& ctx, u8* base) {
  const double x = ctx.f1.f64, y = ctx.f2.f64, w = ctx.f3.f64, h = ctx.f4.f64, spacing = ctx.f5.f64;
  const int32_t value = S32(ctx.r5.u32);
  const uint32_t atlas = ctx.r6.u32, align = ctx.r10.u32;
  const uint32_t colour = Load32(base, ctx.r1.u32 + 0x54);
  Frame frame(ctx, base, 0xD0);
  const uint32_t digits = frame.At(0x60);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, digits, 0x820017BC, ctx.r5.u64);  // "%d"
  if (y == double(LoadF32(base, 0x82001BB8)))
    Store32(base, Load32(base, kSuRenderer2D) + 0x228, value >= 90 ? 1 : value >= 80 ? 2 : 3);
  Store32(base, frame.At(0x54), align);
  Store32(base, frame.At(0x5C), colour);
  ctx.r5.u64 = digits;
  ctx.r6.u64 = atlas;
  ctx.r10.u64 = 0x30;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = w;
  ctx.f4.f64 = h;
  ctx.f5.f64 = spacing;
  CallSet(ctx, base, 0x820DBCB8, sub_820DBCB8, kR5 | kR6 | kR10, 0x1F);
  Store32(base, Load32(base, kSuRenderer2D) + 0x228, 0);
}

// Guest C-string helpers for CutIn_LoadAnimation (its inline strcmp / strlen / strcat).
bool SuStrEq(const u8* base, uint32_t a, uint32_t b) {
  for (;; ++a, ++b) {
    if (base[a] != base[b]) return false;
    if (base[a] == 0) return true;
  }
}
uint32_t SuStrLen(const u8* base, uint32_t a) {
  uint32_t n = 0;
  while (base[a + n] != 0) ++n;
  return n;
}
void SuStrCat(u8* base, uint32_t to, uint32_t from) {
  to += SuStrLen(base, to);
  do base[to++] = base[from];
  while (base[from++] != 0);
}

// CutIn_LoadAnimation(cutin, uia): loads <data root>ANIM\<uia> (an XML: ObjectCount +108, Duration +4
// if given; +8 the time = 0) and binds its objects (821FF648 reads each, kept at +50 + 4i) to the
// nodes of the same name under Global/CUTIN (+18, found once; nodes at +20 + 4i). A "CutInFace"
// node gets ICON\CUTIN\ + the pending face name (+C8, then cleared) or else the object's image
// name (+BC); other objects with an image name get ICON\CUTIN\<name>; "view_window" becomes the
// clip window (+1C) and loads nothing. (Quirk kept: a face or other object without a name loads
// the path left from before if the previous object loaded one.) The texture (+38 + 4i) goes into a
// temporary sprite (frame +250) and from it into the node; the node is reset (slots 0x50, 0x54 white,
// 821FE258), its position / size moved by the object's offset (+13C..+148) by mode +154 / +158
// (1 add, 2 set, 3 scale), the result kept at +68 + 0x10 i and in the object, a view window's size
// zeroed, and its trail drawer (+264 = UIAnimGroup_DrawTrail, +268 = cutin +10C + 4i) set.
// +10 = 1 (loaded), +1C = -1 before the objects. Returns 1.
void Native_CutIn_LoadAnimation(PPCContext& ctx, u8* base) {
  const uint32_t cutin = ctx.r3.u32, uia = ctx.r4.u32;
  Frame frame(ctx, base, 0x710);
  const uint32_t file = frame.At(0x150), path = frame.At(0x50), temp = frame.At(0x250);
  if (Load32(base, cutin + 0x18) == 0) {
    const uint32_t gm = uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038));
    const uint32_t list = uint32_t(G(821F5B20, Load32(base, gm + 0xEC), 0x82000B38));  // "Global"
    Store32(base, cutin + 0x18, uint32_t(G(821F64F0, list, 0x82001B8C)));            // "CUTIN"
  }
  G(820DA100, cutin);
  Store32(base, cutin + 0x1C, 0xFFFFFFFFu);
  Store32(base, cutin + 0x10, 1);
  Store8(base, file, 0);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, file + 1, 0, 0xFF);
  CallPure(ctx, base, 0x82209E00, sub_82209E00, file, 0x82001B7C, Load32(base, kSuRenderer2D) + 8, 0x82001B84,
           uia);  // "%s%s%s", root, "ANIM\"
  const uint32_t doc = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x50, file));
  const uint32_t root = uint32_t(G(82123970, doc));
  Store32(base, cutin + 0x108, uint32_t(G(821235C8, uint32_t(G(821239A8, root, 0x82001B64)))));  // L"ObjectCount"
  if (const uint32_t duration = uint32_t(G(821239A8, root, 0x82001B50)); duration != 0) {      // L"Duration"
    G(821235A0, duration);
    StoreF32(base, cutin + 4, float(ctx.f1.f64));
  }
  StoreF32(base, cutin + 8, 0.0f);
  const uint32_t children = uint32_t(G(821239A0, root));
  uint32_t node = uint32_t(G(82123978, children));
  Store8(base, path, 0);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, path + 1, 0, 0xFF);
  G(821FDF08, temp);
  bool load = false;
  constexpr uint32_t kCutInFace = 0x82001B2C, kViewWindow = 0x82001B44, kIconDir = 0x82001B38;
  for (int32_t i = 0; node != 0; ++i, node = uint32_t(G(82123980, children))) {
    if (!(i < S32(Load32(base, cutin + 0x108)))) break;
    const uint32_t slot = cutin + 0x20 + uint32_t(i) * 4, rect = cutin + 0x68 + uint32_t(i) * 0x10;
    Store32(base, slot + 0x30, uint32_t(G(821FF648, node)));
    const uint32_t found = FindChild(ctx, base, Load32(base, cutin + 0x18), Load32(base, slot + 0x30) + 0x3C);
    Store32(base, slot, found);
    if (found == 0) continue;
    const uint32_t object = Load32(base, slot + 0x30);
    bool give_texture;
    if (SuStrEq(base, object + 0x3C, kCutInFace)) {
      CallPure(ctx, base, 0x8220A910, sub_8220A910, path, kIconDir, 0xC);
      if (SuStrLen(base, cutin + 0xC8) != 0) {
        SuStrCat(base, path, cutin + 0xC8);
        load = true;
        Store8(base, cutin + 0xC8, 0);
      } else if (SuStrLen(base, object + 0xBC) != 0) {
        SuStrCat(base, path, object + 0xBC);
        load = true;
      }
      give_texture = load;
    } else if (SuStrEq(base, object + 0x3C, kViewWindow)) {
      load = false;
      Store32(base, cutin + 0x1C, uint32_t(i));
      give_texture = false;
    } else {
      if (SuStrLen(base, object + 0xBC) != 0)
        CallPure(ctx, base, 0x82209E00, sub_82209E00, path, 0x82000B40, kIconDir, object + 0xBC);  // "%s%s"
      give_texture = load;
    }
    if (give_texture) {
      const uint32_t t = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x40, path, 0));
      Store32(base, slot + 0x18, t);
      G(821FDE20, temp, t);
      G(821FE270, Load32(base, slot), temp);
    }
    CallVirtual(ctx, base, Load32(base, slot), 0x50);
    CallVirtual(ctx, base, Load32(base, slot), 0x54, 0xFF, 0xFF, 0xFF, 0xFF);
    G(821FE258, Load32(base, slot));
    auto f = [&](uint32_t a) { return double(LoadF32(base, a)); };
    auto apply = [&](uint32_t mode, uint32_t field, uint32_t offset) {
      const uint32_t n = Load32(base, slot), o = Load32(base, slot + 0x30);
      if (mode == 1)
        StoreF32(base, n + field, float(f(o + offset) + f(n + field)));
      else if (mode == 2)
        StoreF32(base, n + field, float(f(o + offset)));
      else if (mode == 3)
        StoreF32(base, n + field, float(f(o + offset) * f(n + field)));
    };
    const uint32_t mode_pos = Load32(base, Load32(base, slot + 0x30) + 0x154);
    if (mode_pos == 1 || mode_pos == 2 || mode_pos == 3) {
      apply(mode_pos, 0x1C, 0x13C);
      apply(mode_pos, 0x20, 0x140);
    }
    const uint32_t mode_size = Load32(base, Load32(base, slot + 0x30) + 0x158);
    if (mode_size == 1 || mode_size == 2 || mode_size == 3) {
      apply(mode_size, 0x44, 0x144);
      apply(mode_size, 0x48, 0x148);
    }
    static constexpr uint32_t kFields[4] = {0x1C, 0x20, 0x44, 0x48};
    for (uint32_t k = 0; k < 4; ++k) StoreF32(base, rect + k * 4, float(f(Load32(base, slot) + kFields[k])));
    for (uint32_t k = 0; k < 4; ++k)
      StoreF32(base, Load32(base, slot + 0x30) + 0x13C + k * 4, float(f(Load32(base, slot) + kFields[k])));
    if (SuStrEq(base, Load32(base, slot + 0x30) + 0x3C, kViewWindow)) {
      StoreF32(base, Load32(base, slot) + 0x44, 0.0f);
      StoreF32(base, Load32(base, slot) + 0x48, 0.0f);
    }
    Store32(base, Load32(base, slot) + 0x264, 0x820DA3F0);  // UIAnimGroup_DrawTrail
    Store32(base, Load32(base, slot) + 0x268, slot + 0xEC);
  }
  G(821FDB18, temp);
  Ret(ctx, 1);
}
