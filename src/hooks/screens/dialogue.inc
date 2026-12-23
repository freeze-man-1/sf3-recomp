// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The dialogue scenes (DialogScenarioManager, its text player and table), the message boxes and
// their manager, the colour fades and the other small systems in 820D4E10..820DA628, native.

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_8220B288)  // wcscpy
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220A540)  // cos
SF3_GUEST(sub_8220A840)  // wcslen
SF3_GUEST(sub_820D5410)  // DialogResource_IsLoaded(box, texture)
SF3_GUEST(sub_820D6A50)  // DialogText_SetVisibleCount(text, n)
SF3_GUEST(sub_820D8410)  // MsgBox_Draw(box)
SF3_GUEST(sub_820D8BA0)  // MsgBoxManager_CloseTop(manager): 1 while boxes stay open
SF3_GUEST(sub_820D68C8)  // ResourcePath_Format(id, kind): a static path
SF3_GUEST(sub_820D8340)  // MessageBox_Constructor(box)
SF3_GUEST(sub_82175A10)  // ObjectPool_Allocate(pool, n): n nodes of 0xC bytes (+8), +20 = n
SF3_GUEST(sub_822005B8)  // ObjectPool_PushBack(pool, &item): a free node holding the item, at the end
SF3_GUEST(sub_821DDD10)  // (state machine base constructor)(object, number of states)
SF3_GUEST(sub_821FDF08)  // (UI text object constructor, 0x43C bytes)
SF3_GUEST(sub_821FDB18)  // (UI text object destructor)
SF3_GUEST(sub_820D6698)  // DialogScenarioTable_Constructor(table)
SF3_GUEST(sub_820D66D0)  // DialogScenarioTable_Destructor(table)
SF3_GUEST(sub_820D4D00)  // (text player constructor)
SF3_GUEST(sub_820D4C58)  // MotionPlayer_SetVtable(player): the text player's table
SF3_GUEST(sub_820D5748)  // DialogScenarioManager_Cleanup(box)
SF3_GUEST(sub_8217DBC8)  // (sound manager: the name of the music playing, or 0)
SF3_GUEST(sub_820D5588)  // DialogScenarioManager_PlayLineVoice(box, line)
SF3_GUEST(sub_820D4CC8)  // MotionPlayer_Stop(player): the text player stops
SF3_GUEST(sub_820D5AA8)  // DialogScenarioManager_LoadTextures(box)
SF3_GUEST(sub_820D5540)  // DialogScenarioManager_LoadScenarioFile(box)
SF3_GUEST(sub_820C7078)  // Input_SetField124(input, owner): gives the input focus to owner
SF3_GUEST(sub_821FF9F0)  // (UI animation release)
SF3_GUEST(sub_821FE0D8)  // UINode_GetRootAndDispatch(node)
SF3_GUEST(sub_821788B8)  // (text drawer: draw)(drawer, -, -, text, align, colour, f1 x, f2 y, f3-f8)
SF3_GUEST(sub_82178810)  // (text drawer: measure)(drawer, text, &width, &height, f1-f6)
SF3_GUEST(sub_820D5250)  // DialogScenarioManager_DrawVoiceId(box)
SF3_GUEST(sub_820D7688)  // MsgBox_GetChoiceText(box, i)
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_82200538)  // List_InsertAfter(list, node, after)
SF3_GUEST(sub_820CB010)  // Progress_FindEntry(progress, id)
SF3_GUEST(sub_820CB1D0)  // Progress_AddEntry(progress, id)
SF3_GUEST(sub_820D8FD8)  // GlobalDialogList_IsRead(list, id)
SF3_GUEST(sub_821FF078)  // (table reader: the next cell)(reader)
SF3_GUEST(sub_821FF0D0)  // (table reader: 1 for the "no value" cell text)(text)
SF3_GUEST(sub_821235C8)  // TypedValue_Int(cell)
SF3_GUEST(sub_82123898)  // TypedValue_String(cell, buffer)
SF3_GUEST(sub_820D6498)  // DialogScenarioRows_Reserve(rows, n)
SF3_GUEST(sub_820D76F0)  // MsgChoiceRows_Reserve(rows, n)
SF3_GUEST(sub_820D7760)  // MsgTextRows_Reserve(rows, n)
SF3_GUEST(sub_820D9190)  // GlobalDialogList_Clear(list)
SF3_GUEST(sub_820D9120)  // GlobalDialogList_Reserve(list, n)
SF3_GUEST(sub_82123970)  // SkillXml_Name(document): its root
SF3_GUEST(sub_821239A0)  // SkillXml_Children(node)
SF3_GUEST(sub_82123988)  // SkillXml_FindChild(children, name)
SF3_GUEST(sub_821FEF70)  // (table reader constructor)(reader)
SF3_GUEST(sub_821FEF90)  // (table reader: start on a table)(reader, table)
SF3_GUEST(sub_82124758)  // TypedValue_CopyString(cell, out, max, buffer)
SF3_GUEST(sub_823A73A8)  // EmptyFunction (the table reader's destructor)
SF3_GUEST(sub_820D9AB8)  // TableSetBase_Constructor(base, most derived)
SF3_GUEST(sub_820D9CC8)  // LevelUpTable_Constructor(table, most derived)
SF3_GUEST(sub_820CB750)  // TableRecords_ResetIdRange(records)
SF3_GUEST(sub_821FDE20)  // (UI text object: set texture)(object, texture)
SF3_GUEST(sub_821FE270)  // (UI node: take the texture of)(node, object)
SF3_GUEST(sub_821F7720)  // (scene animation: set up)(scene, kind, name)
SF3_GUEST(sub_821F6FF8)  // (scene animation: rewind)(scene, f1 time, name)
SF3_GUEST(sub_820D6728)  // DialogScenarioTable_Parse(table, file)
SF3_GUEST(sub_820D5460)  // DialogScenarioManager_ReleaseScenarioFile(box)
SF3_GUEST(sub_820D5B10)  // DialogScenarioManager_AreTexturesLoaded(box)
SF3_GUEST(sub_820D4E10)  // DialogTextPlayer_Start(player)
SF3_GUEST(sub_820D4E68)  // DialogTextPlayer_Advance(player): 1 when it moved to the next line
SF3_GUEST(sub_8217CB28)  // Sf3MoviePtr_IsOpen(movie)
SF3_GUEST(sub_8217CAF8)  // Sf3MoviePtr_Close(movie)
SF3_GUEST(sub_8217CCE8)  // Sf3Media_LoadMovieNumbered(movie, id, format)
SF3_GUEST(sub_820D53F8)  // DialogScenarioManager_IsFinished(box)
SF3_GUEST(sub_820D5308)  // DialogScenarioManager_Start(box, id)
SF3_GUEST(sub_820DD580)  // UITransition_Start(game, in)
SF3_GUEST(sub_820C9368)  // (database: a name by id, events 47xxxxx/48xxxxx)(database, id)
SF3_GUEST(sub_820C95E0)  // (database: a name by id, events 13xxxxx)(database, id)
SF3_GUEST(sub_820C9670)  // (database: a name by id, events 80xxxxx)(database, id)
SF3_GUEST(sub_820C9770)  // (database: a name by id, events 99xxxxx)(database, id)
SF3_GUEST(sub_820D8EB0)  // MsgBoxManager_OpenMessage(manager, callback, context, message, ...)
SF3_GUEST(sub_82175498)  // (frees a record's text block)(block)
SF3_GUEST(sub_820CB6A0)  // TableRecords_Free(records)
SF3_GUEST(sub_821FF158)  // (UI animation: advance)(anim, f1 dt, 0)
SF3_GUEST(sub_821FE258)  // (UI node: reset)(node)
SF3_GUEST(sub_821FF238)  // (UI animation: evaluate at a time)(anim, f1 time)
SF3_GUEST(sub_821FE3F8)  // (draw state constructor)(state)
SF3_GUEST(sub_821FFB30)  // (draw state: position)(state, f1 x, f2 y, f3 z)
SF3_GUEST(sub_821FFBC8)  // (draw state: colour)(state, r, g, b, a)
SF3_GUEST(sub_821FEEB8)  // (draw state: draw)(state)
SF3_GUEST(sub_821FE148)  // (draw state destructor)(state)
#undef SF3_GUEST

// A call through a plain function pointer.
template <typename... A>
uint64_t CallPtr(PPCContext& ctx, u8* base, uint32_t target, A... args) {
  ctx.ctr.u64 = target;
  return CallG(ctx, base, target, rex::ppc::ResolveFunction(target), args...);
}
// The game's allocator: a table of functions (+0 allocate(size, 0, file, line), +4 free(p)).
constexpr uint32_t kAllocator = 0x825C8DB0;
constexpr uint32_t kAgstlFile = 0x820019B8;  // ".\\Utility\\AGSTL.h"

constexpr uint32_t kF5 = 16, kF6 = 32, kF7 = 64, kF8 = 128;

// The text drawer (821788B8) as the dialogue and the message boxes call it: [GlobalManager+4],
// the text (r6), the alignment (r7), the colour (r8), at x, y; scale 1, 1, clip 5000, 5000, 0, 0
// (the constants 82000CEC, 82001834, 82000CDC).
void DrawText(PPCContext& ctx, u8* base, uint32_t drawer, uint32_t text, uint32_t align, uint32_t colour, double x,
              double y) {
  ctx.r3.u64 = drawer;
  ctx.r6.u64 = text;
  ctx.r7.u64 = align;
  ctx.r8.u64 = colour;
  ctx.f1.f64 = x;
  ctx.f2.f64 = y;
  ctx.f3.f64 = ctx.f4.f64 = LoadF32(base, 0x82000CEC);
  ctx.f5.f64 = ctx.f6.f64 = LoadF32(base, 0x82001834);
  ctx.f7.f64 = ctx.f8.f64 = LoadF32(base, 0x82000CDC);
  CallSet(ctx, base, 0x821788B8, sub_821788B8, kR3 | kR6 | kR7 | kR8, kF1 | kF2 | kF3 | kF4 | kF5 | kF6 | kF7 | kF8);
}
uint32_t TextDrawer(PPCContext& ctx, u8* base) {
  return Load32(base, uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)) + 4);
}

// A watch for functions that store nothing.
void W_None(std::vector<Range>&, const PPCContext&, const u8*) {}

// Float and double constants in the game's data.
double ConstF(const u8* base, uint32_t at) { return LoadF32(base, at); }
double ConstD(const u8* base, uint32_t at) { return std::bit_cast<double>(Load64(base, at)); }
// fctidz then the low byte of the 64-bit result (the original stores the double and reads its last
// byte): NaN and values below -2^63 give 0x8000..., values from 2^63 0x7FFF..., as the recompiler.
uint8_t FctidzByte(double v) {
  const int64_t r = std::isnan(v)       ? INT64_MIN
                    : v >= 0x1p63       ? INT64_MAX
                    : v < -0x1p63       ? INT64_MIN
                                        : int64_t(v);
  return uint8_t(r);
}
double Single(double v) { return double(float(v)); }

// fctiwz as the recompiler does it: toward zero; NaN and too small give INT_MIN, too large INT_MAX.
int32_t Fctiwz(double v) {
  if (std::isnan(v) || v < -2147483648.0) return INT32_MIN;
  if (v >= 2147483647.0) return INT32_MAX;
  return int32_t(v);
}

// ================================================================================================
// Dialogue scenes
// ================================================================================================

// DialogScenarioManager_AreActorTexturesLoaded(box): 1 unless DialogResource_IsLoaded says 1 for
// one of the two actors' next textures (+109C, 0xC per actor). (DialogResource_IsLoaded gives 1 for a
// texture that exists and whose slot 0x58 says 0, so it looks like "still loading".)
void Native_DialogScenarioManager_AreActorTexturesLoaded(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t i = 0; i < 2; ++i)
    if (uint32_t(G(820D5410, box, Load32(base, box + 0x109C + 0xC * i))) != 0) return void(Ret(ctx, 0));
  Ret(ctx, 1);
}

// DialogScenarioManager_Constructor(box): the state machine (6 states) with the box's table
// (82001844), the three UI text objects at +48 (0x43C each), the scenario table (+D10) and the text
// player (+D38); scene and input owner (+18, +1C), +D0C, the file (+108C), the controller (+10F0)
// and the textures (+1090, 0x1C bytes) cleared; +10BC set; the actors' +10C0, +10C8, +10D0, +10D8
// cleared. Returns the box.
void Native_DialogScenarioManager_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  G(821DDD10, box, 6);
  Store32(base, box + 0x18, 0);
  Store32(base, box, 0x82001844);
  Store32(base, box + 0x1C, 0);
  for (uint32_t i = 0; i < 3; ++i) G(821FDF08, box + 0x48 + 0x43C * i);
  Store32(base, box + 0xD0C, 0);
  G(820D6698, box + 0xD10);
  G(820D4D00, box + 0xD38);
  Store32(base, box + 0x108C, 0);
  Store32(base, box + 0x10F0, 0);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, box + 0x1090, 0, 0x1C);  // memset
  Store32(base, box + 0x10BC, 1);
  for (uint32_t i = 0; i < 2; ++i) {
    Store32(base, box + 0x10C0 + 4 * i, 0);
    Store32(base, box + 0x10C8 + 4 * i, 0);
    Store32(base, box + 0x10D0 + 4 * i, 0);
    Store32(base, box + 0x10D8 + 4 * i, 0);
  }
  Ret(ctx, box);
}

// DialogScenarioManager_Destructor(box): the box's table back, Cleanup, then the text player's
// table, the scenario table and the three UI text objects (last first).
void Native_DialogScenarioManager_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  Store32(base, box, 0x82001844);
  G(820D5748, box);
  G(820D4C58, box + 0xD38);
  G(820D66D0, box + 0xD10);
  for (int32_t i = 2; i >= 0; --i) G(821FDB18, box + 0x48 + 0x43C * uint32_t(i));
}

// DialogScenarioManager_StartLineAudio(box): on the first line (+D54 == 0) of a scene with music
// (+D1C, a BGM id; +D08 says so) keeps the name of the music playing (+10E0, empty if none), fades
// it out over half a second and starts the scene's ("%d"); then the line's voice.
void W_StartLineAudio(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 0x10F8});
  w.push_back({Load32(base, kAudio) + 0x219, 0x40});  // the music's name, which the new music replaces
}
void Native_DialogScenarioManager_StartLineAudio(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0xA0);
  const uint32_t line = Load32(base, box + 0xD54);
  if (line == 0) {
    const uint32_t bgm = Load32(base, box + 0xD1C);
    Store32(base, box + 0xD08, bgm != 0);
    if (bgm != 0) {
      const uint32_t playing = uint32_t(G(8217DBC8, Load32(base, kAudio)));
      if (playing != 0) {
        for (uint32_t i = 0;; ++i) {
          const uint8_t c = Load8(base, playing + i);
          Store8(base, box + 0x10E0 + i, c);
          if (c == 0) break;
        }
      } else {
        Store8(base, box + 0x10E0, 0);
      }
      ctx.r3.u64 = Load32(base, kAudio);
      ctx.f1.f64 = ConstF(base, 0x82000E0C);  // 0.5
      CallSet(ctx, base, 0x8217D628, sub_8217D628, kR3, kF1);
      const uint32_t name = frame.At(0x50);
      CallPure(ctx, base, 0x82209E00, sub_82209E00, name, 0x820017BC, bgm);  // "%d"
      G(8217D410, Load32(base, kAudio), name);
    }
  }
  G(820D5588, box, line);
}

// DialogScenarioManager_OnEnterState(box, state) (slot 0): 0 tells the resource manager (slot 0xC
// with 1), clears the UI text objects (+48, 0xCC0 bytes) and loads the scenario file; 1 loads the
// background and portraits; 3 stops the voice and loads the next line's portraits; 4 starts the
// line's music and voice and clears the wait timer (+10F4); 6 (finished) stops the text player,
// tells the resource manager (slot 0xC with 0), gives the input focus back (+1C) and cleans up.
void Native_DialogScenarioManager_OnEnterState(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32, state = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  switch (state) {
    case 0:
      CallVirtual(ctx, base, Load32(base, kResources), 0xC, 1);
      CallPure(ctx, base, 0x82209D60, sub_82209D60, box + 0x48, 0, 0xCC0);  // memset
      G(820D5540, box);
      break;
    case 1:
      G(820D5AA8, box);
      break;
    case 3:
      G(8217D650, Load32(base, kAudio));
      G(8217DB60, Load32(base, kAudio));
      G(820D57A0, box);
      break;
    case 4:
      G(820D59E8, box);
      Store32(base, box + 0x10F4, Load32(base, 0x82000CDC));  // 0.0
      break;
    case 6: {
      G(820D4CC8, box + 0xD38);
      CallVirtual(ctx, base, Load32(base, kResources), 0xC, 0);
      const uint32_t input = Input(ctx, base);
      G(820C7078, input, Load32(base, box + 0x1C));
      G(820D5748, box);
      break;
    }
    default:
      break;
  }
}

// DialogScenarioManager_Draw(box): unless finished (state +4 == 6): the scene (+18) in states
// 2-5; while the text player is not done (+D3C < 2) the line (+EE8) at the text node (+24) and each
// actor's name (+CFC) at its name text node (+3C) in that node's colour (+40, ARGB bytes) when the
// name node (+34) is shown (+25C); then the voice id when +D0C says so.
void Native_DialogScenarioManager_Draw(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0xE0);
  const int32_t state = S32(Load32(base, box + 4));
  if (state == 6) return;
  if (state >= 2 && state <= 5) G(821FE0D8, Load32(base, box + 0x18));
  if (Load32(base, box + 0xD3C) < 2) {
    const uint32_t node = Load32(base, box + 0x24);
    const double y = LoadF32(base, node + 0x20), x = LoadF32(base, node + 0x1C);
    DrawText(ctx, base, TextDrawer(ctx, base), box + 0xEE8, 0, 0xFFFFFFFF, x, y);
    for (uint32_t i = 0; i < 2; ++i) {
      const uint32_t name = Load32(base, box + 0xCFC + 4 * i);
      const uint32_t text = Load32(base, box + 0x3C + 4 * i);
      if (name == 0 || Load32(base, Load32(base, box + 0x34 + 4 * i) + 0x25C) == 0) continue;
      const uint32_t colour = Load32(base, text + 0x40);
      const double ty = LoadF32(base, text + 0x20), tx = LoadF32(base, text + 0x1C);
      DrawText(ctx, base, TextDrawer(ctx, base), name, 0, colour, tx, ty);
    }
  }
  if (Load32(base, box + 0xD0C) != 0) G(820D5250, box);
}

// The box (to +10F8) and the nodes ShowLine and Update touch: the button (+44), the actor names
// (+34) and the leaving portraits (+10B0).
void W_DialogScene(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t box = c.r3.u32;
  w.push_back({box, 0x10F8});
  if (const uint32_t node = Load32(base, box + 0x44)) w.push_back({node + 0x25C, 4});
  for (uint32_t i = 0; i < 2; ++i) {
    if (const uint32_t node = Load32(base, box + 0x34 + 4 * i)) w.push_back({node + 0x25C, 4});
    if (const uint32_t node = Load32(base, box + 0x10B0 + 4 * i)) w.push_back({node + 0x49C, 4});
  }
}

// DialogScenarioManager_ShowLine(box): shows the current line (+D54 of the rows at +D28). The
// textures move up a slot (+1098 -> +1094, +109C -> +1098, +109C cleared); the button (+44) is
// hidden. With a UI text object built on the stack (+D0) each speaker i gets: the portrait node
// (+2C) the texture at +1098; its name (+CFC) from the row; full colour (FF) when present (row
// +14 == 0) and dimmed (7F) when not, the name node (+34) shown accordingly; +10D8 the previous
// presence and +10D0 the new one. Then one of the portrait animations plays (821F7720 with a
// kind, rewound to 0 and played with 821F7150 on the scene +10AC; +10BC cleared, +10C0 set, +10C8
// set when the leaving portrait also plays): comes in (2) when it had no texture, cross-fades
// (8/9 after 5/7 for "Gone", the old texture on the leaving portrait +10B0) when a new speaker
// appears, swaps (4/6) when the speaker changes, leaves (3) when it goes away. Afterwards state 3
// (load the next portraits) or, on the last line, the music and voice. On the first line the
// background (+1090) goes onto "BG" (+28).
void Native_DialogScenarioManager_ShowLine(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x580);
  const uint32_t name = frame.At(0x50), object = frame.At(0xD0);
  for (uint32_t k = 0; k < 2; ++k) {
    const uint32_t at = box + 0x1098 + 0xC * k;
    const uint32_t a = Load32(base, at), b = Load32(base, at + 4);
    Store32(base, at + 4, 0);
    Store32(base, at - 4, a);
    Store32(base, at, b);
  }
  Store32(base, Load32(base, box + 0x44) + 0x25C, 0);
  G(821FDF08, object);
  const double zero = ConstF(base, 0x82000CDC);
  const uint32_t line = Load32(base, box + 0xD54);
  const uint32_t row = Load32(base, box + 0xD28) + line * 0x28;
  const uint32_t scene_at = box + 0x10AC;
  // Plays the animation `name` with 821F7720(kind), rewound and started at 0.
  auto play = [&](uint32_t kind) {
    G(821F7720, Load32(base, scene_at), kind, name);
    ctx.r3.u64 = Load32(base, scene_at);
    ctx.r5.u64 = name;
    ctx.f1.f64 = zero;
    CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
    ctx.r3.u64 = Load32(base, scene_at);
    ctx.r5.u64 = name;
    ctx.r6.u64 = 0;
    ctx.f1.f64 = zero;
    CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1);
  };
  auto format = [&](uint32_t fmt, uint32_t n) { CallPure(ctx, base, 0x82209E00, sub_82209E00, name, fmt, n); };
  constexpr uint32_t kImage = 0x820017D4, kGone = 0x820017E4;  // "ActorImage_%02d", "ActorImage_Gone_%02d"
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t next = box + 0x1098 + 0xC * i;
    const uint32_t portrait = box + 0x2C + 4 * i;
    G(821FDE20, object, Load32(base, next));
    G(821FE270, Load32(base, portrait), object);
    const uint32_t actor = row + 0xC * i;
    Store32(base, box + 0xCFC + 4 * i, Load32(base, actor + 0x10));
    const uint32_t present = Load32(base, actor + 0x14) == 0;
    const uint32_t colour = present ? 0xFF : 0x7F;
    CallVirtual(ctx, base, Load32(base, portrait), 0x54, colour, colour, colour, 0xFF);
    Store32(base, Load32(base, box + 0x34 + 4 * i) + 0x25C, present);
    const uint32_t was_at = box + 0x10D8 + 4 * i, now_at = box + 0x10D0 + 4 * i;
    Store32(base, was_at, Load32(base, now_at));
    Store32(base, now_at, present);
    const uint32_t playing = box + 0x10C0 + 4 * i, gone = box + 0x10C8 + 4 * i;
    const uint32_t texture = Load32(base, box + 0x1094 + 0xC * i);
    auto start = [&](uint32_t gone_too) {
      Store32(base, box + 0x10BC, 0);
      Store32(base, playing, 1);
      Store32(base, gone, gone_too);
    };
    // The leaving portrait gets the old texture and both animations are set up.
    auto cross = [&](uint32_t first_kind, uint32_t then_kind) {
      G(821FDE20, object, Load32(base, box + 0x1094 + 0xC * i));
      G(821FE270, Load32(base, box + 0x10B0 + 4 * i), object);
      if (i > 1) return;
      format(kImage, i + 1);
      play(first_kind);
      format(kGone, i + 1);
      play(then_kind);
    };
    if (present) {
      if (texture == 0) {
        start(0);
        format(kImage, i + 1);
        play(2);
      } else if (Load32(base, was_at) == 0) {
        const uint32_t current = Load32(base, next);
        Store32(base, box + 0x10BC, 0);
        Store32(base, playing, 1);
        if (current == texture) {
          Store32(base, gone, 0);
          format(kImage, i + 1);
          play(2);
        } else {
          Store32(base, gone, 1);
          cross(i == 0 ? 5 : 7, i == 0 ? 8 : 9);
        }
      } else if (Load32(base, next) != texture) {
        start(1);
        cross(i == 0 ? 5 : 7, i == 0 ? 4 : 6);
      }
    } else if (Load32(base, was_at) != 0 || texture == 0) {
      Store32(base, box + 0x10BC, 0);
      format(kImage, i + 1);
      Store32(base, playing, 1);
      Store32(base, gone, 0);
      play(3);
    }
  }
  if (S32(Load32(base, box + 0xD54)) < S32(Load32(base, box + 0xD2C) - 1)) {
    Store32(base, box + 0x14, 0);
    Store32(base, box + 8, 3);
  } else {
    G(820D59E8, box);
  }
  if (line == 0) {
    G(821FDE20, object, Load32(base, box + 0x1090));
    G(821FE270, Load32(base, box + 0x28), object);
  }
  G(821FDB18, object);
}

// DialogScenarioManager_Update(box, f1 dt) (slot 6): keeps dt (+10B8), runs the text player
// (+D38, slot 0x1C) except in state 2, then by state (+4): 0 once the scenario file (+108C) has
// loaded (resource slot 0x58) parses it, releases it, goes to 1; 1 once the textures are in starts
// the text player on the table and shows the first line, goes to 2; 2 unless the game is busy
// ([825E1FB8]+1CE84) goes to 3 or, on the last line, 4; 3 to 4 once the next portraits are in; 4
// runs the portrait animations and after 0.6 s (+10F4) goes to 5; 5 finishes once the text player
// is done (+D3C == 2), else (showing the button while the line types) runs the animations and
// after 0.6 s reads the pad: A advances the text (the next line, or else shows the button and
// restarts the wait), Start (2) finishes.
void Native_DialogScenarioManager_Update(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  StoreF32(base, box + 0x10B8, float(dt));
  if (S32(Load32(base, box + 4)) != 2) {
    const uint32_t player = box + 0xD38;
    const uint32_t target = Load32(base, Load32(base, player) + 0x1C);
    ctx.ctr.u64 = target;
    ctx.r3.u64 = player;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, target, rex::ppc::ResolveFunction(target), kR3, kF1);
  }
  const double wait = ConstF(base, 0x82001840);  // 0.6
  auto next_state = [&](uint32_t state) {
    Store32(base, box + 0x14, 0);
    Store32(base, box + 8, state);
  };
  auto actor_anims = [&] {
    ctx.r3.u64 = box;
    ctx.f1.f64 = dt;
    return uint32_t(CallSet(ctx, base, 0x820D5130, sub_820D5130, kR3, kF1));
  };
  // The wait timer (+10F4) plus dt: true once it reaches 0.6 s.
  auto waited = [&] {
    const float t = float(dt + double(LoadF32(base, box + 0x10F4)));
    StoreF32(base, box + 0x10F4, t);
    return !(double(t) < wait);
  };
  auto show_button = [&] {
    Store32(base, Load32(base, box + 0x44) + 0x25C, 1);
    ctx.r3.u64 = Load32(base, box + 0x10AC);
    ctx.r5.u64 = 0x820017CC;  // "Button"
    ctx.r6.u64 = 0;
    ctx.f1.f64 = LoadF32(base, box + 0x10B8);
    CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1);
  };
  const uint32_t state = Load32(base, box + 4);
  if (state == 6) return;
  switch (state) {
    case 0:
      if (uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x58, Load32(base, box + 0x108C))) == 0) return;
      G(820D6728, box + 0xD10, Load32(base, box + 0x108C));
      G(820D5460, box);
      return next_state(1);
    case 1:
      if (uint32_t(G(820D5B10, box)) == 0) return;
      Store32(base, box + 0xD50, box + 0xD10);
      G(820D4E10, box + 0xD38);
      G(820D5B68, box);
      return next_state(2);
    case 2: {
      if (const uint32_t game = Load32(base, 0x825E1FB8); game != 0 && Load32(base, game + 0x1CE84) != 0) return;
      const bool more = S32(Load32(base, box + 0xD54)) < S32(Load32(base, box + 0xD2C) - 1);
      Store32(base, box + 0x14, 0);
      Store32(base, box + 8, more ? 3 : 4);
      return;
    }
    case 3:
      if (uint32_t(G(820D5878, box)) == 0) return;
      return next_state(4);
    case 4:
      actor_anims();
      if (!waited()) return;
      return next_state(5);
    case 5: {
      const uint32_t text_state = Load32(base, box + 0xD3C);
      if (text_state == 2) return void(G(820D5358, box));
      if (text_state == 0) show_button();
      if (actor_anims() != 0) return;
      if (!waited()) return;
      G(820C7088, Input(ctx, base), box);
      const uint32_t controller = Load32(base, box + 0x10F0);
      if (uint32_t(G(820C70E0, Input(ctx, base), 0, controller)) != 0) {
        if (uint32_t(G(820D4E68, box + 0xD38)) != 0) {
          G(820D5B68, box);
        } else {
          show_button();
          Store32(base, box + 0x10F4, Load32(base, 0x82000CDC));  // 0.0
        }
      } else if (uint32_t(G(820C70E0, Input(ctx, base), 2, 0)) != 0) {
        G(820D5358, box);
      }
      G(820C7090, Input(ctx, base));
      return;
    }
    default:
      return;
  }
}

// DialogScenarioManager_LoadNextActorTextures(box): starts loading the portraits of the two
// speakers of the next line (row +D54 + 1 of the rows at +D28, 0x28 bytes each; the image ids at
// +C and +18) into +109C (0xC per actor; 0 for none), through the resource manager (slot 0x40,
// path kind 4 "UN"). While the portrait animations run (+10BC) the textures at +1094 are given
// back (slot 0x44).
void Native_DialogScenarioManager_LoadNextActorTextures(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t row = (Load32(base, box + 0xD54) + 1) * 0x28;
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t id = Load32(base, Load32(base, box + 0xD28) + 0xC * i + row + 0xC);
    uint32_t texture = 0;
    if (id != 0) {
      const uint32_t resources = Load32(base, kResources);
      const uint32_t path = uint32_t(G(820D68C8, id, 4));
      texture = uint32_t(CallVirtual(ctx, base, resources, 0x40, path, 0));
    }
    Store32(base, box + 0x109C + 0xC * i, texture);
  }
  if (Load32(base, box + 0x10BC) == 0) return;
  for (uint32_t i = 0; i < 2; ++i) {
    const uint32_t at = box + 0x1094 + 0xC * i;
    if (const uint32_t t = Load32(base, at); t != 0) {
      CallVirtual(ctx, base, Load32(base, kResources), 0x44, t);
      Store32(base, at, 0);
    }
  }
}

// Table readers (the cells of an XML "Table", read in order with 821FF078).
uint32_t NextInt(PPCContext& ctx, u8* base, uint32_t reader) {
  return uint32_t(G(821235C8, uint32_t(G(821FF078, reader))));
}
// A text cell (TypedValue_String into `buffer`), 0 for the "no value" text when `nullable`.
uint32_t NextString(PPCContext& ctx, u8* base, uint32_t reader, uint32_t buffer, bool nullable) {
  const uint32_t text = uint32_t(G(82123898, uint32_t(G(821FF078, reader)), buffer));
  if (nullable && uint32_t(G(821FF0D0, text)) != 0) return 0;
  return text;
}

// DialogScenarioTable_ReadRows(table, reader): one 0x28-byte row (rows at +18) per table row
// (reader +10): id, voice cue, text, per speaker an image id, a name (0 for none) and a "gone"
// flag (set when the cell is 0), a last cell that is read and dropped, +24 = 7FFFFFFF. The rows are
// allocated here (DialogScenarioRows_Reserve at +10), so the check cannot watch them.
void Native_DialogScenarioTable_ReadRows(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, reader = ctx.r4.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t buffer = frame.At(0x50);
  G(820D6498, table + 0x10, Load32(base, reader + 0x10));
  Store32(base, table + 0x1C, 0);
  Store32(base, table + 0x1C, Load32(base, table + 0x20));
  for (int32_t i = 0; i < S32(Load32(base, reader + 0x10)); ++i) {
    const uint32_t row = Load32(base, table + 0x18) + 0x28 * uint32_t(i);
    Store32(base, row, NextInt(ctx, base, reader));
    Store32(base, row + 4, NextInt(ctx, base, reader));
    Store32(base, row + 8, NextString(ctx, base, reader, buffer, false));
    for (uint32_t k = 0; k < 2; ++k) {
      const uint32_t actor = row + 0xC + 0xC * k;
      Store32(base, actor, NextInt(ctx, base, reader));
      const uint32_t text = uint32_t(G(82123898, uint32_t(G(821FF078, reader)), buffer));
      Store32(base, actor + 4, text);
      if (uint32_t(G(821FF0D0, text)) != 0) Store32(base, actor + 4, 0);
      Store32(base, actor + 8, NextInt(ctx, base, reader) == 0);
    }
    NextInt(ctx, base, reader);
    Store32(base, row + 0x24, 0x7FFFFFFF);
  }
}

// DialogText (0x334 bytes): +0 the whole line, +190 the part shown, +320 letters per second, +324
// the time so far, +328 the part shown (0..1), +32C the length, +330 the letters shown.

// DialogText_SetText(text, line): copies the line (wchar) and its length; '@' becomes '"'. No
// line: empty.
void Native_DialogText_SetText(PPCContext& ctx, u8* base) {
  const uint32_t text = ctx.r3.u32, line = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (line == 0) {
    Store32(base, text + 0x32C, 0);
    Store16(base, text, 0);
    return;
  }
  Store32(base, text + 0x32C, uint32_t(CallPure(ctx, base, 0x8220A840, sub_8220A840, line)));  // wcslen
  CallPure(ctx, base, 0x8220B288, sub_8220B288, text, line);                                     // wcscpy
  for (uint32_t at = text; Load16(base, at) != 0; at += 2)
    if (Load16(base, at) == '@') Store16(base, at, '"');
}

// DialogText_Update(text, f1 dt): the typewriter. Unless the whole line is out (+328 == 1), adds dt
// to the time (+324) and shows speed * time letters (at most the length), then the part shown.
void Native_DialogText_Update(PPCContext& ctx, u8* base) {
  const uint32_t text = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x70);
  if (double(LoadF32(base, text + 0x328)) == ConstF(base, 0x82000CEC)) return;  // 1.0
  const double length = Single(double(S32(Load32(base, text + 0x32C))));
  const float time = float(dt + double(LoadF32(base, text + 0x324)));
  StoreF32(base, text + 0x324, time);
  double shown = Single(double(LoadF32(base, text + 0x320)) * time);
  if (shown > length) shown = length;
  G(820D6A50, text, uint32_t(Fctiwz(shown)));
  const double total = Single(double(S32(Load32(base, text + 0x32C))));
  const double count = Single(double(S32(Load32(base, text + 0x330))));
  StoreF32(base, text + 0x328, float(count / total));
}

// ================================================================================================
// UIAnimGroup (vtable 82001B24)
// ================================================================================================

// UIAnimGroup_Constructor(group): the table, six empty slots (+20, +38, +50 cleared, +10C the slot
// numbers 0-5), time +4 = 0, and +10, +14, +18, +C8 (a byte), +108 cleared.
void Native_UIAnimGroup_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Store32(base, group + 0x18, 0);
  Store32(base, group, 0x82001B24);
  for (uint32_t i = 0; i < 6; ++i) {
    Store32(base, group + 0x10C + 4 * i, i);
    Store32(base, group + 0x20 + 4 * i, 0);
    Store32(base, group + 0x38 + 4 * i, 0);
    Store32(base, group + 0x50 + 4 * i, 0);
  }
  Store32(base, group + 0x108, 0);
  Store32(base, group + 4, Load32(base, 0x82000CDC));  // 0.0
  Store8(base, group + 0xC8, 0);
  Store32(base, group + 0x10, 0);
  Store32(base, group + 0x14, 0);
}

// UIAnimGroup_Release(group): for each of its +108 slots gives back the texture (+38, through the
// resource manager's slot 0x44) and releases the animation (+50); +10 cleared. Returns 1.
void Native_UIAnimGroup_Release(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, group + 0x10, 0);
  for (int32_t i = 0; i < S32(Load32(base, group + 0x108)); ++i) {
    const uint32_t texture = group + 0x38 + 4 * uint32_t(i), anim = group + 0x50 + 4 * uint32_t(i);
    if (const uint32_t t = Load32(base, texture); t != 0) {
      CallVirtual(ctx, base, Load32(base, kResources), 0x44, t);
      Store32(base, texture, 0);
    }
    if (const uint32_t a = Load32(base, anim); a != 0) {
      G(821FF9F0, a);
      Store32(base, anim, 0);
    }
  }
  Ret(ctx, 1);
}

// The group (to +124), each slot's node (+1C..+4C) and its animation's +168.
void W_UIAnimGroup(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t group = c.r3.u32;
  w.push_back({group, 0x124});
  const int32_t n = std::min(S32(Load32(base, group + 0x108)), 6);
  for (int32_t i = 0; i < n; ++i) {
    if (const uint32_t node = Load32(base, group + 0x20 + 4 * i)) w.push_back({node + 0x1C, 0x30});
    if (const uint32_t anim = Load32(base, group + 0x50 + 4 * i)) w.push_back({anim + 0x168, 4});
  }
}

// UIAnimGroup_Update(group, f1 dt): while playing (+10) advances the time (+8) and each slot's
// animation (+50, 821FF158), applying it to the slot's node (+20) by its flags (+0): 1 position
// (+20/+24 plus the slot's base +68/+6C, 0x10 per slot), 2 colour (bytes +30.. as A R G B, node
// slot 0x54), 4 size (+34/+38 times the slot's +70/+74). Past the length (+4) every node is
// reset (slots 0x50, 0x54 white, 821FE258), each animation's +168 cleared, the time cleared,
// and it keeps playing only when looping (+14); returns 0. Otherwise the slots whose animation
// is over (+160 set, +168 past +164) are reset likewise; returns 1. Not playing: 0.
void Native_UIAnimGroup_Update(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x90);
  if (Load32(base, group + 0x10) == 0) return void(Ret(ctx, 0));
  StoreF32(base, group + 8, float(dt + double(LoadF32(base, group + 8))));
  auto f = [&](uint32_t at) { return double(LoadF32(base, at)); };
  for (int32_t i = 0; i < S32(Load32(base, group + 0x108)); ++i) {
    const uint32_t node_at = group + 0x20 + 4 * uint32_t(i), anim_at = group + 0x50 + 4 * uint32_t(i);
    const uint32_t slot = group + 0x6C + 0x10 * uint32_t(i);
    ctx.r3.u64 = Load32(base, anim_at);
    ctx.r5.u64 = 0;
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x821FF158, sub_821FF158, kR3 | kR5, kF1);
    const uint32_t anim = Load32(base, anim_at);
    const uint32_t flags = Load32(base, anim);
    if (flags & 1) {
      StoreF32(base, Load32(base, node_at) + 0x1C, float(f(slot - 4) + f(anim + 0x20)));
      StoreF32(base, Load32(base, node_at) + 0x20, float(f(anim + 0x24) + f(slot)));
    }
    if (flags & 2) {
      const uint32_t a = Load32(base, anim_at);
      CallVirtual(ctx, base, Load32(base, node_at), 0x54, Load8(base, a + 0x31), Load8(base, a + 0x32),
                  Load8(base, a + 0x33), Load8(base, a + 0x30));
    }
    if (flags & 4) {
      const uint32_t a = Load32(base, anim_at);
      const double w = f(a + 0x34), h = f(a + 0x38);
      StoreF32(base, Load32(base, node_at) + 0x44, float(f(slot + 4) * w));
      StoreF32(base, Load32(base, node_at) + 0x48, float(f(slot + 8) * h));
    }
  }
  const float zero = LoadF32(base, 0x82000CDC);
  auto reset = [&](uint32_t node_at) {
    CallVirtual(ctx, base, Load32(base, node_at), 0x50);
    CallVirtual(ctx, base, Load32(base, node_at), 0x54, 0xFF, 0xFF, 0xFF, 0xFF);
    G(821FE258, Load32(base, node_at));
    StoreF32(base, Load32(base, node_at + 0x30) + 0x168, zero);
  };
  if (f(group + 8) > f(group + 4)) {
    for (int32_t i = 0; i < S32(Load32(base, group + 0x108)); ++i) reset(group + 0x20 + 4 * uint32_t(i));
    StoreF32(base, group + 8, zero);
    Store32(base, group + 0x10, Load32(base, group + 0x14) != 0);
    return void(Ret(ctx, 0));
  }
  for (int32_t i = 0; i < S32(Load32(base, group + 0x108)); ++i) {
    const uint32_t node_at = group + 0x20 + 4 * uint32_t(i);
    const uint32_t anim = Load32(base, node_at + 0x30);
    if (Load32(base, anim + 0x160) == 0) continue;
    if (!(f(Load32(base, node_at + 0x30) + 0x168) > f(Load32(base, node_at + 0x30) + 0x164))) continue;
    reset(node_at);
  }
  Ret(ctx, 1);
}

// The animation of the slot DrawTrail draws ([GlobalManager+104] slot [r4]): 821FF238 moves it.
void W_UIAnimGroup_DrawTrail(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t group = Load32(base, 0x825E16E0 + 0x104);  // g_GlobalManager
  if (group < 0x10000 || c.r4.u32 < 0x10000) return;
  const int32_t slot = S32(Load32(base, c.r4.u32));
  if (slot < 0 || slot >= S32(Load32(base, group + 0x108))) return;
  if (const uint32_t anim = Load32(base, group + 0x50 + 4 * uint32_t(slot))) w.push_back({anim, 0x16C});
}

// UIAnimGroup_DrawTrail(node, &slot): draws the after-images of a slot of the UI animation group
// ([GlobalManager+104]; its animation +50 and texture +38, both 0 past the group's count): for
// k = count (+150) down to 1, at time +168 - k * spacing (+14C) while that is above 0, the
// animation is evaluated there (821FF238) and drawn with a draw state built on the stack (+90,
// 0x4A0 bytes; +52C the texture, +4FC.. 0, 0, 1, 1, +AC/+B0 from +13C/+140, size +D4/+D8) at its
// position (+20/+24 truncated to whole pixels), in its colour (+31.. R G B) with alpha
// +30 * (count + 1 - k) * 0.8 / (count + 1), at its size (+34/+38 times +144/+148). Then the
// state is destroyed and the node drawn (slot 0x3C).
void Native_UIAnimGroup_DrawTrail(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  const int32_t slot = S32(Load32(base, ctx.r4.u32));
  Frame frame(ctx, base, 0x590);
  auto group = [&] { return Load32(base, uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)) + 0x104); };
  uint32_t g = group();
  const uint32_t anim = slot < S32(Load32(base, g + 0x108)) ? Load32(base, g + 0x50 + 4 * uint32_t(slot)) : 0;
  g = group();
  const uint32_t texture = slot < S32(Load32(base, g + 0x108)) ? Load32(base, g + 0x38 + 4 * uint32_t(slot)) : 0;
  const int32_t count = S32(Load32(base, anim + 0x150));
  const double spacing = LoadF32(base, anim + 0x14C);
  for (int k = 0; k < 3; ++k) CallPure(ctx, base, 0x820C0038, sub_820C0038);  // (unused, as the original)
  const uint32_t state = frame.At(0x90);
  G(821FE3F8, state);
  Store32(base, frame.At(0x52C), texture);
  const uint32_t zero = Load32(base, 0x82000CDC), one = Load32(base, 0x82000CEC);
  Store32(base, frame.At(0x4FC), zero);
  Store32(base, frame.At(0x500), zero);
  Store32(base, frame.At(0x504), one);
  Store32(base, frame.At(0x508), one);
  const double fade = ConstF(base, 0x82001B28);  // 0.8
  for (int32_t k = count, n = 1; k >= 1; --k, ++n) {
    Store32(base, frame.At(0xAC), Load32(base, anim + 0x13C));
    Store32(base, frame.At(0xB0), Load32(base, anim + 0x140));
    Store32(base, frame.At(0xD4), Load32(base, anim + 0x144));
    Store32(base, frame.At(0xD8), Load32(base, anim + 0x148));
    const double time = Single(-std::fma(Single(double(k)), spacing, -double(LoadF32(base, anim + 0x168))));
    if (!(time > 0.0)) continue;
    ctx.r3.u64 = anim;
    ctx.f1.f64 = time;
    CallSet(ctx, base, 0x821FF238, sub_821FF238, kR3, kF1);
    const int32_t x = Fctiwz(LoadF32(base, anim + 0x20)), y = Fctiwz(LoadF32(base, anim + 0x24));
    ctx.r3.u64 = state;
    ctx.f1.f64 = Single(double(x));
    ctx.f2.f64 = Single(double(y));
    ctx.f3.f64 = LoadF32(base, 0x82000CDC);
    CallSet(ctx, base, 0x821FFB30, sub_821FFB30, kR3, kF1 | kF2 | kF3);
    const double alpha =
        Single(Single(Single(double(Load8(base, anim + 0x30)) * Single(double(n))) * fade) / Single(double(S32(uint32_t(count) + 1))));
    G(821FFBC8, state, Load8(base, anim + 0x31), Load8(base, anim + 0x32), Load8(base, anim + 0x33), FctidzByte(alpha));
    StoreF32(base, frame.At(0xD4), float(double(LoadF32(base, anim + 0x34)) * LoadF32(base, anim + 0x144)));
    StoreF32(base, frame.At(0xD8), float(double(LoadF32(base, anim + 0x148)) * LoadF32(base, anim + 0x38)));
    G(821FEEB8, state);
  }
  G(821FE148, state);
  CallVirtual(ctx, base, node, 0x3C);
}

// ================================================================================================
// Colour fades: a pool (0xA00 bytes) of 64 fades of 0x24 bytes (+0 type, +4 next in its list, +20
// flags: bit 31 in use) and from +900 32 lists of 8 bytes (+0 the first fade, +4 flags: bit 31 in use).
// ================================================================================================

// ColorFade_SetRange(fade, colour, a, b): for a pulse between a and b (four floats each, in the
// order R, G, B, A; the colour bytes are A, R, G, B) works out per channel the middle byte
// (colour * (a + b) / 2, +18..+1B, alpha first) and the swing byte (colour * a - middle,
// +1C..+1F). All in single precision, bytes truncated as the original's fctidz.
void Native_ColorFade_SetRange(PPCContext& ctx, u8* base) {
  const uint32_t fade = ctx.r3.u32, colour = ctx.r4.u32, a = ctx.r5.u32, b = ctx.r6.u32;
  const double half = ConstF(base, 0x82000E0C);  // 0.5
  for (uint32_t k = 0; k < 4; ++k) {
    const uint32_t byte = (k + 1) & 3;  // R, G, B, then A
    const double mid = Single(Single(double(LoadF32(base, a + 4 * k)) + LoadF32(base, b + 4 * k)) * half);
    Store8(base, fade + 0x18 + byte, FctidzByte(Single(double(Load8(base, colour + byte)) * mid)));
  }
  for (uint32_t k = 0; k < 4; ++k) {
    const uint32_t byte = (k + 1) & 3;
    const double c = Load8(base, colour + byte), m = Load8(base, fade + 0x18 + byte);
    Store8(base, fade + 0x1C + byte, FctidzByte(Single(std::fma(c, LoadF32(base, a + 4 * k), -m))));
  }
}

// ColorFade_Update(fade, f1 dt): advances the timer (+8) towards the duration (+C) and sets the
// colour (+14..+17, A R G B) from the base colour (+10..+13) by type (+0): 1 alpha fades in, 2 out,
// 3 a flash (alpha kept, R FF, G and B 64), 4 R G B pulse together, 5 alpha pulses, 6 R twice as
// fast as G and alpha (the cosines go round 2 pi, or 4 pi for 6; middle +18.., swing +1C..).
// At the end it starts over when it loops (+20 bit 30), or else stops there (+20 bit 29: later
// calls do nothing and return 0) and returns 1.
void Native_ColorFade_Update(PPCContext& ctx, u8* base) {
  const uint32_t fade = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x90);
  uint32_t flags = Load32(base, fade + 0x20);
  if (flags & 0x20000000) return void(Ret(ctx, 0));
  const double duration = LoadF32(base, fade + 0xC);
  uint32_t done = 0;
  if (!(double(LoadF32(base, fade + 8)) < duration)) {
    if (flags & 0x40000000) {
      StoreF32(base, fade + 8, LoadF32(base, 0x82000CDC));  // 0.0
    } else {
      StoreF32(base, fade + 8, float(duration));
      done = 1;
      Store32(base, fade + 0x20, flags | 0x20000000);
    }
  }
  auto cosine = [&](double x) {
    ctx.f1.f64 = x;
    CallPure(ctx, base, 0x8220A540, sub_8220A540);  // cos
    return ctx.f1.f64;
  };
  auto progress = [&] { return Single(double(LoadF32(base, fade + 8)) / LoadF32(base, fade + 0xC)); };
  // middle + cos * swing for channel `c` (0 alpha .. 3 blue)
  auto pulse = [&](double cos, uint32_t c) {
    return FctidzByte(std::fma(cos, double(Load8(base, fade + 0x1C + c)), double(Load8(base, fade + 0x18 + c))));
  };
  const double two_pi = ConstD(base, 0x820019A0);  // 6.28
  switch (S32(Load32(base, fade))) {
    case 1:
    case 2: {
      const double t = Load32(base, fade) == 1
                           ? Single(double(LoadF32(base, fade + 8)) / duration)
                           : Single(Single(duration - double(LoadF32(base, fade + 8))) / duration);
      const uint8_t alpha = FctidzByte(Single(t * ConstF(base, 0x82001998)));  // 255
      Store8(base, fade + 0x17, Load8(base, fade + 0x13));
      Store8(base, fade + 0x16, Load8(base, fade + 0x12));
      Store8(base, fade + 0x15, Load8(base, fade + 0x11));
      Store8(base, fade + 0x14, alpha);
      break;
    }
    case 3:
      Store8(base, fade + 0x16, 0x64);
      Store8(base, fade + 0x15, 0xFF);
      Store8(base, fade + 0x17, 0x64);
      Store8(base, fade + 0x14, Load8(base, fade + 0x10));
      break;
    case 4: {
      double c = cosine(Single(double(LoadF32(base, fade + 8)) / duration) * two_pi);
      Store8(base, fade + 0x15, pulse(c, 1));
      c = cosine(progress() * two_pi);
      Store8(base, fade + 0x16, pulse(c, 2));
      c = cosine(progress() * two_pi);
      Store8(base, fade + 0x14, Load8(base, fade + 0x10));
      Store8(base, fade + 0x17, pulse(c, 3));
      break;
    }
    case 5: {
      Store8(base, fade + 0x15, Load8(base, fade + 0x11));
      Store8(base, fade + 0x16, Load8(base, fade + 0x12));
      Store8(base, fade + 0x17, Load8(base, fade + 0x13));
      const double c = cosine(Single(double(LoadF32(base, fade + 8)) / duration) * two_pi);
      Store8(base, fade + 0x14, pulse(c, 0));
      break;
    }
    case 6: {
      const double four_pi = ConstD(base, 0x820019B0);
      double c = cosine(Single(double(LoadF32(base, fade + 8)) / duration) * four_pi);
      Store8(base, fade + 0x15, pulse(c, 1));
      c = cosine(progress() * four_pi);
      const double t = progress();
      Store8(base, fade + 0x17, Load8(base, fade + 0x13));
      const uint8_t green = pulse(c, 2);
      Store8(base, fade + 0x16, green);
      c = cosine(t * ConstD(base, 0x820019A8));  // 2 pi
      Store8(base, fade + 0x14, pulse(c, 0));
      break;
    }
    default:
      break;
  }
  StoreF32(base, fade + 8, float(double(LoadF32(base, fade + 8)) + dt));
  Ret(ctx, done);
}

// ColorFade_Init(fade, type, colour): clears the fade, keeps the type (+0) and the colour (ARGB,
// 0 meaning white; +10 and +14), marks it in use (+20 bit 31, bit 28 cleared) and sets it up by type:
// 1 and 2 (fades) one second, 3 (flash) a tenth, both without looping; looping pulses: 4 one
// second between 100% and 60% of R G B, 5 one second of alpha between 75% and 50%, 6 1.5 s of
// R and G between 100% and 90% and alpha between 100% and 20%. Returns 1.
void Native_ColorFade_Init(PPCContext& ctx, u8* base) {
  const uint32_t fade = ctx.r3.u32, type = ctx.r4.u32;
  uint32_t colour = ctx.r5.u32;
  Frame frame(ctx, base, 0x90);
  CallPure(ctx, base, 0x82209D60, sub_82209D60, fade, 0, 0x24);  // memset
  if (colour == 0) colour = 0xFFFFFFFF;
  uint32_t flags = Load32(base, fade + 0x20) & ~0x10000000u;
  Store32(base, fade, type);
  Store8(base, fade + 0x11, uint8_t(colour >> 16));
  Store8(base, fade + 0x10, uint8_t(colour >> 24));
  Store8(base, fade + 0x13, uint8_t(colour));
  Store8(base, fade + 0x12, uint8_t(colour >> 8));
  Store8(base, fade + 0x14, Load8(base, fade + 0x10));
  Store8(base, fade + 0x15, Load8(base, fade + 0x11));
  Store8(base, fade + 0x16, uint8_t(colour >> 8));
  Store8(base, fade + 0x17, uint8_t(colour));
  flags |= 0x80000000u;
  Store32(base, fade + 0x20, flags);
  const uint32_t a = frame.At(0x50), b = frame.At(0x60);  // four floats each
  auto put = [&](uint32_t at, uint32_t constant) { Store32(base, at, Load32(base, constant)); };
  for (uint32_t i = 0; i < 4; ++i) {
    put(a + 4 * i, 0x82000CDC);  // 0.0
    put(b + 4 * i, 0x82000CDC);
  }
  switch (S32(type)) {
    case 1:
    case 2:
    case 3:
      put(fade + 0xC, S32(type) == 3 ? 0x82001120 : 0x82000CEC);  // 0.1, 1.0
      Store32(base, fade + 0x20, flags & ~0x40000000u);
      break;
    case 4:
    case 5:
    case 6:
      if (S32(type) == 6) {
        put(fade + 0xC, 0x82001650);  // 1.5
        put(a + 0xC, 0x82000CEC);     // 1.0
        put(b + 0xC, 0x82000E88);     // 0.2
      } else if (S32(type) == 5) {
        put(fade + 0xC, 0x82000CEC);  // 1.0
        put(a + 0xC, 0x82001644);     // 0.75
        put(b + 0xC, 0x82000E0C);     // 0.5
      } else {
        put(fade + 0xC, 0x82000CEC);  // 1.0
        put(a + 8, 0x82000CEC);
        put(b + 8, 0x82001840);  // 0.6
      }
      if (S32(type) != 5) {
        const uint32_t level = S32(type) == 6 ? 0x82001630 : 0x82001840;  // 0.9, 0.6
        put(b + 4, level);
        put(b, level);
        put(a + 4, 0x82000CEC);
        put(a, 0x82000CEC);
      }
      Store32(base, fade + 0x20, flags | 0x40000000u);
      G(820D6BA0, fade, fade + 0x10, a, b);
      break;
    default:
      break;
  }
  Ret(ctx, 1);
}

// The list head (r3) and every fade in the list.
void W_ColorFadeList(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  w.push_back({c.r3.u32, 4});
  uint32_t node = Load32(base, c.r3.u32);
  for (int n = 0; node != 0 && n < 64; ++n, node = Load32(base, node + 4)) w.push_back({node, 0x24});
  if (c.r4.u32 >= 0x10000) w.push_back({c.r4.u32 + 0x20, 4});
}

// ColorFadeList_IndexOf(list, fade): 0 if the fade is in the list, -1 if not (no real index).
void Native_ColorFadeList_IndexOf(PPCContext& ctx, u8* base) {
  for (uint32_t node = Load32(base, ctx.r3.u32); node != 0; node = Load32(base, node + 4))
    if (node == ctx.r4.u32) return void(Ret(ctx, 0));
  Ret(ctx, uint32_t(-1));
}

// ColorFadeList_HasType(list, type): 1 if a fade in the list has that type (+0).
void Native_ColorFadeList_HasType(PPCContext& ctx, u8* base) {
  for (uint32_t node = Load32(base, ctx.r3.u32); node != 0; node = Load32(base, node + 4))
    if (Load32(base, node) == ctx.r4.u32) return void(Ret(ctx, 1));
  Ret(ctx, 0);
}

// ColorFadeList_Remove(list, fade): marks the fade free (+20 bit 31) and unlinks it (+4 the next);
// nothing more if it is not in the list.
void Native_ColorFadeList_Remove(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, fade = ctx.r4.u32;
  Store32(base, fade + 0x20, Load32(base, fade + 0x20) & 0x7FFFFFFF);
  uint32_t prev = Load32(base, list);
  if (prev == fade) return Store32(base, list, Load32(base, fade + 4));
  uint32_t node = Load32(base, prev + 4);
  while (node != fade) {
    if (node == 0) return;
    prev = node;
    node = Load32(base, node + 4);
  }
  Store32(base, prev + 4, Load32(base, node + 4));
}

// ColorFadeList_RemoveType(list, type): unlinks and frees every fade of that type.
void Native_ColorFadeList_RemoveType(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  uint32_t prev = 0;
  for (uint32_t node = Load32(base, list); node != 0; node = Load32(base, node + 4)) {
    if (Load32(base, node) != ctx.r4.u32) {
      prev = node;
      continue;
    }
    Store32(base, node + 0x20, Load32(base, node + 0x20) & 0x7FFFFFFF);
    Store32(base, prev != 0 ? prev + 4 : list, Load32(base, node + 4));
  }
}

// ColorFadePool_AllocList(pool): the first list not in use (its flags +4 bit 31 clear), or 0.
void Native_ColorFadePool_AllocList(PPCContext& ctx, u8* base) {
  const uint32_t pool = ctx.r3.u32;
  for (uint32_t i = 0; i < 0x20; ++i)
    if ((Load32(base, pool + 0x904 + 8 * i) & 0x80000000u) == 0) return void(Ret(ctx, pool + 0x900 + 8 * i));
  Ret(ctx, 0);
}

// ColorFadePool_AllocFade(pool): the first fade not in use (+20 bit 31 clear), or 0.
void Native_ColorFadePool_AllocFade(PPCContext& ctx, u8* base) {
  const uint32_t pool = ctx.r3.u32;
  for (uint32_t i = 0; i < 0x40; ++i)
    if ((Load32(base, pool + 0x20 + 0x24 * i) & 0x80000000u) == 0) return void(Ret(ctx, pool + 0x24 * i));
  Ret(ctx, 0);
}

// ColorFadePool_Update(pool, f1 dt): runs the first fade of each list in use, and takes it out of
// its list once it is over (only the first one: the others wait their turn).
void Native_ColorFadePool_Update(PPCContext& ctx, u8* base) {
  const uint32_t pool = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x80);
  for (uint32_t i = 0; i < 0x20; ++i) {
    const uint32_t list = pool + 0x900 + 8 * i;
    if ((Load32(base, list + 4) & 0x80000000u) == 0) continue;
    const uint32_t fade = Load32(base, list);
    if (fade == 0) continue;
    ctx.r3.u64 = fade;
    ctx.f1.f64 = dt;
    if (uint32_t(CallSet(ctx, base, 0x820D6D90, sub_820D6D90, kR3, kF1)) != 0) G(820D71C0, list, fade);
  }
}

// ================================================================================================
// Message boxes and their data
// ================================================================================================

// MessageBoxBase_Constructor(box): the base table (82001BB0), no question (+44), the two choices
// (+444, +454) empty, none of them (+464) and the first selected (+468); +4 is cleared too.
void Native_MessageBoxBase_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Store32(base, box + 0x464, 0);
  Store32(base, box, 0x82001BB0);
  Store32(base, box + 0x468, 0);
  Store16(base, box + 0x44, 0);
  Store16(base, box + 4, 0);
  Store16(base, box + 0x444, 0);
  Store16(base, box + 0x454, 0);
}

// MsgBox_SetChoices(box, n, texts): copies the n choice texts (wchar strings) to +444 (0x10 bytes
// each, unchecked) and keeps their number (+464).
void Native_MsgBox_SetChoices(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32, texts = ctx.r5.u32;
  const int32_t n = S32(ctx.r4.u32);
  Frame frame(ctx, base, 0x80);
  for (int32_t i = 0; i < n; ++i)
    CallPure(ctx, base, 0x8220B288, sub_8220B288, box + 0x444 + 0x10 * i, Load32(base, texts + 4 * i));
  Store32(base, box + 0x464, uint32_t(n));
}

// MsgBox_BindUI(box, group): finds the box's nodes under the scene node `group` (slot 0x14):
// "MsgBox_Message" +470, "MsgBox_Selection_Mark" +474, "MsgBox_Selection" +478, per choice
// "MsgBox_Selection_%02d_Text" +47C and "_MarkPos" +484, and the nine frame pieces
// "MsgBox_BG_Sub_%02d" (01-09) +48C; without a group all of these are cleared. Keeps the group (+46C).
void Native_MsgBox_BindUI(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32, group = ctx.r4.u32;
  Frame frame(ctx, base, 0x190);
  const uint32_t name = frame.At(0x50);
  auto find_numbered = [&](uint32_t format, uint32_t n) {
    CallPure(ctx, base, 0x82209E00, sub_82209E00, name, format, n);
    return FindChild(ctx, base, group, name);
  };
  if (group != 0) {
    Store32(base, box + 0x470, FindChild(ctx, base, group, 0x82001A8C));  // "MsgBox_Message"
    Store32(base, box + 0x474, FindChild(ctx, base, group, 0x82001A74));  // "MsgBox_Selection_Mark"
    Store32(base, box + 0x478, FindChild(ctx, base, group, 0x82001A60));  // "MsgBox_Selection"
    for (uint32_t i = 0; i < 2; ++i) {
      Store32(base, box + 0x47C + 4 * i, find_numbered(0x82001A24, i + 1));  // "MsgBox_Selection_%02d_Text"
      Store32(base, box + 0x484 + 4 * i, find_numbered(0x82001A40, i + 1));  // "MsgBox_Selection_%02d_MarkPos"
    }
    for (uint32_t i = 0; i < 9; ++i)
      Store32(base, box + 0x48C + 4 * i, find_numbered(0x82001A10, i + 1));  // "MsgBox_BG_Sub_%02d"
  } else {
    CallPure(ctx, base, 0x82209D60, sub_82209D60, box + 0x470, 0, 0x40);  // memset
  }
  Store32(base, box + 0x46C, group);
}

// The nodes MsgBox_Layout moves or reads after the group's update: the nine frame pieces (+48C),
// the message (+470), the mark (+474) and the selection (+478).
void W_MsgBoxNodes(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t box = c.r3.u32;
  for (uint32_t i = 0; i < 9; ++i)
    if (const uint32_t node = Load32(base, box + 0x48C + 4 * i)) w.push_back({node + 0x1C, 0x30});
  if (const uint32_t node = Load32(base, box + 0x470)) w.push_back({node + 0x1C, 0x30});
  if (const uint32_t node = Load32(base, box + 0x474)) w.push_back({node + 0x1C, 0x244});
  if (const uint32_t node = Load32(base, box + 0x478)) w.push_back({node + 0x1C, 0x30});
}

// MsgBox_Layout(box): updates the group node (slot 0x50), then lays the nine-slice frame out from
// the rectangle +4B8..+4D4: the pieces at +48C (three rows of three) get their x (+1C) from the
// left edge (+4C8) less their width (+44), the inner left with the inner width (+4D0), or the
// right edge; their y (+20) likewise from +4CC and +4D4 (and +48). The message node goes to
// +4B8/+4BC with width +4C0; the selection node is moved (slot 0x4C) to the box's bottom right
// corner less its own size and position; the mark (+474) goes over the selected choice's MarkPos
// (+484) and is shown (+25C) when there are choices.
void Native_MsgBox_Layout(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  CallVirtual(ctx, base, Load32(base, box + 0x46C), 0x50);
  auto f = [&](uint32_t at) { return double(LoadF32(base, at)); };
  for (uint32_t col = 0; col < 3; ++col) {
    for (uint32_t k = 0; k < 3; ++k) {
      const uint32_t node = Load32(base, box + 0x48C + 0xC * col + 4 * k);
      if (col == 0) {
        StoreF32(base, node + 0x1C, float(f(box + 0x4C8) - f(node + 0x44)));
      } else if (col == 1) {
        StoreF32(base, node + 0x1C, LoadF32(base, box + 0x4C8));
        StoreF32(base, node + 0x44, LoadF32(base, box + 0x4D0));
      } else {
        StoreF32(base, node + 0x1C, float(f(box + 0x4D0) + f(box + 0x4C8)));
      }
    }
  }
  for (uint32_t row = 0; row < 3; ++row) {
    for (uint32_t k = 0; k < 3; ++k) {
      const uint32_t node = Load32(base, box + 0x48C + 4 * row + 0xC * k);
      if (row == 0) {
        StoreF32(base, node + 0x20, float(f(box + 0x4CC) - f(node + 0x48)));
      } else if (row == 1) {
        StoreF32(base, node + 0x20, LoadF32(base, box + 0x4CC));
        StoreF32(base, node + 0x48, LoadF32(base, box + 0x4D4));
      } else {
        StoreF32(base, node + 0x20, float(f(box + 0x4D4) + f(box + 0x4CC)));
      }
    }
  }
  const uint32_t message = Load32(base, box + 0x470);
  StoreF32(base, message + 0x1C, LoadF32(base, box + 0x4B8));
  StoreF32(base, message + 0x20, LoadF32(base, box + 0x4BC));
  StoreF32(base, message + 0x44, LoadF32(base, box + 0x4C0));
  const uint32_t selection = Load32(base, box + 0x478);
  const double right = Single(f(box + 0x4C0) + f(box + 0x4B8));
  const double bottom = Single(f(box + 0x4C4) + f(box + 0x4BC));
  ctx.f1.f64 = Single(Single(right - f(selection + 0x44)) - f(selection + 0x1C));
  ctx.f2.f64 = Single(Single(bottom - f(selection + 0x48)) - f(selection + 0x20));
  ctx.f3.f64 = LoadF32(base, 0x82000CDC);  // 0.0
  const uint32_t target = Load32(base, Load32(base, selection) + 0x4C);
  ctx.ctr.u64 = target;
  ctx.r3.u64 = selection;
  CallSet(ctx, base, target, rex::ppc::ResolveFunction(target), kR3, kF1 | kF2 | kF3);
  const uint32_t pos = Load32(base, box + 0x484 + 4 * Load32(base, box + 0x468));
  const uint32_t mark = Load32(base, box + 0x474);
  Store32(base, mark + 0x25C, S32(Load32(base, box + 0x464)) > 0 ? 1 : 0);
  const float y = LoadF32(base, pos + 0x48), py = LoadF32(base, pos + 0x20), w = LoadF32(base, pos + 0x44),
              x = LoadF32(base, pos + 0x1C);
  StoreF32(base, mark + 0x1C, x);
  StoreF32(base, mark + 0x20, py);
  StoreF32(base, mark + 0x44, w);
  StoreF32(base, mark + 0x48, y);
}

// MsgBox_Draw(box): lays the box out, draws its scene (the group +46C), the question (+44)
// centred on the message node and each choice centred on its text node (+47C).
void Native_MsgBox_Draw(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0xD0);
  G(820D8110, box);
  G(821FE0D8, Load32(base, box + 0x46C));
  const double half = ConstF(base, 0x82000E0C);  // 0.5
  auto centre = [&](uint32_t node) {
    return Single(std::fma(double(LoadF32(base, node + 0x44)), half, double(LoadF32(base, node + 0x1C))));
  };
  const uint32_t message = Load32(base, box + 0x470);
  const double my = LoadF32(base, message + 0x20), mx = centre(message);
  DrawText(ctx, base, TextDrawer(ctx, base), box + 0x44, 1, 0xFFFFFFFF, mx, my);
  for (int32_t i = 0; i < S32(Load32(base, box + 0x464)); ++i) {
    const uint32_t node = Load32(base, box + 0x47C + 4 * uint32_t(i));
    const double y = LoadF32(base, node + 0x20), x = centre(node);
    const uint32_t drawer = TextDrawer(ctx, base);
    const uint32_t text = uint32_t(G(820D7688, box, uint32_t(i)));
    DrawText(ctx, base, drawer, text, 1, 0xFFFFFFFF, x, y);
  }
}

// MsgBox_UpdateLayout(box): measures the question (+44) and sizes the box around it: the width
// (+4C0) at least that of the selection node when there are choices (+478 +44; its height +48 plus
// 10 is added below the text), centred on +4B0/+4B4 (+4B8, +4BC, height +4C4); the frame's inner
// size +4D0/+4D4 is 20 more, its corner +4C8/+4CC 10 up and to the left.
void Native_MsgBox_UpdateLayout(PPCContext& ctx, u8* base) {
  const uint32_t box = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const double zero = ConstF(base, 0x82000CDC);
  for (uint32_t at = 0x60; at < 0x70; at += 4) Store32(base, frame.At(at), Load32(base, 0x82000CDC));
  ctx.r3.u64 = TextDrawer(ctx, base);
  ctx.r4.u64 = box + 0x44;
  ctx.r5.u64 = frame.At(0x68);
  ctx.r6.u64 = frame.At(0x6C);
  ctx.f1.f64 = ctx.f2.f64 = ConstF(base, 0x82001834);  // 5000
  ctx.f3.f64 = ctx.f4.f64 = ConstF(base, 0x82000CEC);  // 1.0
  ctx.f5.f64 = ctx.f6.f64 = zero;
  CallSet(ctx, base, 0x82178810, sub_82178810, kR3 | kR4 | kR5 | kR6, kF1 | kF2 | kF3 | kF4 | kF5 | kF6);
  const double margin = ConstF(base, 0x820017B8);  // 10
  double min_width = zero, extra = zero;
  if (Load32(base, box + 0x464) != 0) {
    const uint32_t selection = Load32(base, box + 0x478);
    min_width = LoadF32(base, selection + 0x44);
    extra = Single(double(LoadF32(base, selection + 0x48)) + margin);
  }
  double width = LoadF32(base, frame.At(0x68));
  if (!(width >= min_width)) width = min_width;
  const double height = Single(double(LoadF32(base, frame.At(0x6C))) + extra);
  const double cx = LoadF32(base, box + 0x4B0);
  StoreF32(base, box + 0x4C0, float(width));
  const double cy = LoadF32(base, box + 0x4B4);
  const double half = ConstF(base, 0x82000E0C), border = ConstF(base, 0x82001AC4);  // 0.5, 20
  const double left = Single(-std::fma(width, half, -cx));
  StoreF32(base, box + 0x4D0, float(width + border));
  StoreF32(base, box + 0x4C4, float(height));
  StoreF32(base, box + 0x4B8, float(left));
  const double top = Single(-std::fma(height, half, -cy));
  StoreF32(base, box + 0x4BC, float(top));
  StoreF32(base, box + 0x4D4, float(height + border));
  StoreF32(base, box + 0x4C8, float(left - margin));
  StoreF32(base, box + 0x4CC, float(top - margin));
}

// MsgBoxArray (+8 the boxes, 0x4E8 bytes each; +10 their number)

// MsgBoxArray_Free(array): destroys every box (slot 0 with 0: not deleting) and frees the array.
void Native_MsgBoxArray_Free(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  if (Load32(base, array + 8) == 0) return;
  for (int32_t i = 0; i < S32(Load32(base, array + 0x10)); ++i)
    CallVirtual(ctx, base, Load32(base, array + 8) + 0x4E8 * uint32_t(i), 0, 0);
  CallPtr(ctx, base, Load32(base, kAllocator + 4), Load32(base, array + 8));
  Store32(base, array + 8, 0);
  Store32(base, array + 0x10, 0);
}

// MsgBoxArray_Allocate(array, n): frees the old boxes, then allocates and constructs n new ones.
void Native_MsgBoxArray_Allocate(PPCContext& ctx, u8* base) {
  const uint32_t array = ctx.r3.u32, n = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  G(820D86A0, array);
  if (n != 0) {
    Store32(base, array + 8, uint32_t(CallPtr(ctx, base, Load32(base, kAllocator), n * 0x4E8, 0, kAgstlFile, 0xF)));
    for (int32_t i = 0; i < S32(n); ++i)
      if (const uint32_t box = Load32(base, array + 8) + 0x4E8 * uint32_t(i); box != 0) G(820D8340, box);
  }
  Store32(base, array + 0x10, n);
}

// MsgBoxPool_Init(pool, n): n message boxes (an array at +0, +C their number) and the free list
// at +14 holding every one of them.
void Native_MsgBoxPool_Init(PPCContext& ctx, u8* base) {
  const uint32_t pool = ctx.r3.u32, n = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  G(820D8730, pool, n);
  Store32(base, pool + 0xC, Load32(base, pool + 0x10));
  const uint32_t list = pool + 0x14;
  G(82175A10, list, n);
  G(820D89C0, list);
  const uint32_t item = frame.At(0x50);
  for (int32_t i = 0; i < S32(n); ++i) {
    Store32(base, item, Load32(base, pool + 8) + 0x4E8 * uint32_t(i));
    G(822005B8, list, item);
  }
}

// MessageBoxData_FindChoiceSet(data, id): the choice-set row (0x10 bytes from +8, +C of them) with
// that id, or 0.
void Native_MessageBoxData_FindChoiceSet(PPCContext& ctx, u8* base) {
  const uint32_t data = ctx.r3.u32;
  const int32_t count = S32(Load32(base, data + 0xC));
  const uint32_t rows = Load32(base, data + 8);
  for (int32_t i = 0; i < count; ++i)
    if (Load32(base, rows + 0x10 * i) == ctx.r4.u32) return void(Ret(ctx, rows + 0x10 * i));
  Ret(ctx, 0);
}

// MessageBoxData_FindMessage(data, id): the message row (0xC bytes from +1C, +20 of them) with that
// id, or 0.
void Native_MessageBoxData_FindMessage(PPCContext& ctx, u8* base) {
  const uint32_t data = ctx.r3.u32;
  const int32_t count = S32(Load32(base, data + 0x20));
  const uint32_t rows = Load32(base, data + 0x1C);
  for (int32_t i = 0; i < count; ++i)
    if (Load32(base, rows + 0xC * i) == ctx.r4.u32) return void(Ret(ctx, rows + 0xC * i));
  Ret(ctx, 0);
}

// The data and the reader's +4 (the copy of the table text) for the MessageBoxData readers.
void W_MessageBoxData(std::vector<Range>& w, const PPCContext& c, const u8*) {
  w.push_back({c.r3.u32, 0x30});
  w.push_back({c.r4.u32 + 4, 4});
}
// The table text (reader +4, +8 bytes) copied into a new block (MessageBoxData.cpp, `line`),
// which becomes the reader's text and the data's `keep`.
void CopyTableText(PPCContext& ctx, u8* base, uint32_t data, uint32_t reader, uint32_t line, uint32_t keep) {
  const uint32_t size = Load32(base, reader + 8), text = Load32(base, reader + 4);
  const uint32_t copy = uint32_t(CallPtr(ctx, base, Load32(base, kAllocator), size, 0, 0x820019CC, line));
  // memcpy. Not again in a check's replay: the copy is new memory the check cannot watch, so it
  // still holds what the original left there, the text the table reader (wcstok) has cut into
  // cells; copying the text over it again would undo those cuts, which the replay does not redo,
  // and leave the rows' strings running on into the following cells.
  if (!Replaying()) CallPure(ctx, base, 0x8220A910, sub_8220A910, copy, text, size);
  Store32(base, reader + 4, copy);
  Store32(base, data + keep, copy);
}

// MessageBoxData_ReadChoiceSets(data, reader): keeps a copy of the table text (+28), then one
// 0x10-byte row (+8, count +C) per table row: the id, the number of choices (up to the first
// missing one) and the two choice texts (0 for none). The rows are allocated here
// (MsgChoiceRows_Reserve), so the check cannot watch them.
void Native_MessageBoxData_ReadChoiceSets(PPCContext& ctx, u8* base) {
  const uint32_t data = ctx.r3.u32, reader = ctx.r4.u32;
  Frame frame(ctx, base, 0xB0);
  CopyTableText(ctx, base, data, reader, 0x42, 0x28);
  const int32_t n = S32(Load32(base, reader + 0x10));
  G(820D76F0, data, uint32_t(n));
  Store32(base, data + 0xC, Load32(base, data + 0x10));
  for (int32_t i = 0; i < n; ++i) {
    const uint32_t row = Load32(base, data + 8) + 0x10 * uint32_t(i);
    Store32(base, row, NextInt(ctx, base, reader));
    for (uint32_t k = 0; k < 2; ++k) Store32(base, row + 8 + 4 * k, NextString(ctx, base, reader, frame.At(0x50), true));
    uint32_t count = 0;
    while (count < 2 && Load32(base, row + 8 + 4 * count) != 0) ++count;
    Store32(base, row + 4, count);
  }
}

// MessageBoxData_ReadMessages(data, reader): keeps a copy of the table text (+2C), then one
// 0xC-byte row (+1C, count +20) per table row: the id, the text (+4) and the choice set (+8,
// looked up by id). The rows are allocated here (MsgTextRows_Reserve at +14), so the check
// cannot watch them.
void Native_MessageBoxData_ReadMessages(PPCContext& ctx, u8* base) {
  const uint32_t data = ctx.r3.u32, reader = ctx.r4.u32;
  Frame frame(ctx, base, 0x90);
  CopyTableText(ctx, base, data, reader, 0x6C, 0x2C);
  const int32_t n = S32(Load32(base, reader + 0x10));
  G(820D7760, data + 0x14, uint32_t(n));
  Store32(base, data + 0x20, 0);
  Store32(base, data + 0x20, Load32(base, data + 0x24));
  for (int32_t i = 0; i < n; ++i) {
    const uint32_t row = Load32(base, data + 0x1C) + 0xC * uint32_t(i);
    Store32(base, row, NextInt(ctx, base, reader));
    const uint32_t set = NextInt(ctx, base, reader);
    Store32(base, row + 8, uint32_t(G(820D77D0, data, set)));
    Store32(base, row + 4, NextString(ctx, base, reader, frame.At(0x50), false));
  }
}

// ObjectPool_Reset(pool): empties the pool's lists (+C, +10, +14, +18; +1C the count in use) and
// puts each of its +20 nodes (0xC bytes from +8) on the free list (+14), in order.
void Native_ObjectPool_Reset(PPCContext& ctx, u8* base) {
  const uint32_t pool = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, pool + 0xC, 0);
  Store32(base, pool + 0x10, 0);
  Store32(base, pool + 0x14, 0);
  Store32(base, pool + 0x18, 0);
  for (int32_t i = 0; i < S32(Load32(base, pool + 0x20)); ++i)
    G(82200538, pool + 0x14, Load32(base, pool + 8) + 0xC * uint32_t(i), Load32(base, pool + 0x18));
  Store32(base, pool + 0x1C, 0);
}

// ================================================================================================
// The message box manager: +524 the open boxes (a list: +530 first node, +540 count; each node +0
// the next, +8 the box)
// ================================================================================================

// MsgBoxManager_Update(manager, f1 dt): updates every open box, first to last.
void Native_MsgBoxManager_Update(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, manager + 0x540) == 0) return;
  for (uint32_t node = Load32(base, manager + 0x530); node != 0; node = Load32(base, node)) {
    ctx.r3.u64 = Load32(base, node + 8);
    ctx.f1.f64 = dt;
    CallSet(ctx, base, 0x820D7F20, sub_820D7F20, kR3, kF1);
  }
}

// MsgBoxManager_Draw(manager): draws every open box, first to last.
void Native_MsgBoxManager_Draw(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  if (Load32(base, manager + 0x540) == 0) return;
  for (uint32_t node = Load32(base, manager + 0x530); node != 0; node = Load32(base, node))
    G(820D8410, Load32(base, node + 8));
}

// MsgBoxManager_Close(manager, all): closes the top box, or with `all` every box.
void Native_MsgBoxManager_Close(PPCContext& ctx, u8* base) {
  const uint32_t manager = ctx.r3.u32, all = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (uint32_t(G(820D8BA0, manager)) == 0 || all == 0) return;
  while (uint32_t(G(820D8BA0, manager)) != 0) {
  }
}

// ================================================================================================
// The list of dialogues to look back on (DIALOG\Global.txt): +8 the entries (0x88 bytes, +0 the
// id), +C their number, +14 an object pool of the available ones (+20 the first node: +0 next,
// +8 the entry; +30 their number).
// ================================================================================================

// GlobalDialogList_RegisterProgress(list): adds a progress entry ([GlobalManager+C4]) for every
// dialogue in the list that has none yet.
void Native_GlobalDialogList_RegisterProgress(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  const int32_t count = S32(Load32(base, list + 0xC));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t id = Load32(base, Load32(base, list + 8) + 0x88 * uint32_t(i));
    auto progress = [&] { return Load32(base, uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)) + 0xC4); };
    if (uint32_t(G(820CB010, progress(), id)) == 0) G(820CB1D0, progress(), id);
  }
}

// GlobalDialogList_BuildAvailable(list): refills the available list (+14) with the dialogues whose
// progress entry is unlocked (+4 bit 31), leaving out read ones that are marked to hide once read
// (+86).
void Native_GlobalDialogList_BuildAvailable(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t pool = list + 0x14, item = frame.At(0x50);
  const int32_t count = S32(Load32(base, list + 0xC));
  G(820D89C0, pool);
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t entry = Load32(base, list + 8) + 0x88 * uint32_t(i);
    Store32(base, item, entry);
    const uint32_t id = Load32(base, entry);
    const uint32_t progress = Load32(base, uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)) + 0xC4);
    const uint32_t found = uint32_t(G(820CB010, progress, id));
    if ((Load32(base, found + 4) & 0x80000000u) == 0) continue;
    if (uint32_t(G(820D8FD8, list, id)) != 0 && Load16(base, entry + 0x86) != 0) continue;
    G(822005B8, pool, item);
  }
}

// GlobalDialogList_Load(list): clears the list and reads DIALOG\Global.txt (loaded and released
// through the resource manager, slots 0x50 and 0x54): under L"List" the L"Table" rows, one 0x88-byte
// entry each (+8, count +C): id, name (wchar, at most 0x40), two shorts (+84, +86); the available
// list (+14) gets as many nodes. The entries are allocated here (GlobalDialogList_Reserve), so the
// check cannot watch them.
void Native_GlobalDialogList_Load(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0xC0);
  const uint32_t reader = frame.At(0x60), buffer = frame.At(0x50);
  G(820D9190, list);
  const uint32_t file = uint32_t(CallVirtual(ctx, base, Load32(base, kResources), 0x50, 0x82001AEC));  // "DIALOG\Global.txt"
  uint32_t node = uint32_t(G(82123970, file));
  node = uint32_t(G(82123988, uint32_t(G(821239A0, node)), 0x82001AE0));  // L"List"
  const uint32_t table = uint32_t(G(82123988, uint32_t(G(821239A0, node)), 0x820018E4));  // L"Table"
  G(821FEF70, reader);
  G(821FEF90, reader, table);
  const uint32_t n = Load32(base, reader + 0x10);
  G(820D9120, list, n);
  Store32(base, list + 0xC, 0);
  G(82175A10, list + 0x14, n);
  G(820D89C0, list + 0x14);
  Store32(base, list + 0xC, Load32(base, list + 0x10));
  for (int32_t i = 0; i < S32(n); ++i) {
    const uint32_t at = 0x88 * uint32_t(i);
    const uint32_t id = NextInt(ctx, base, reader);
    Store32(base, Load32(base, list + 8) + at, id);
    const uint32_t name = Load32(base, list + 8) + at + 4;
    G(82124758, uint32_t(G(821FF078, reader)), name, 0x40, buffer);
    const uint32_t a = NextInt(ctx, base, reader);
    const uint32_t b = NextInt(ctx, base, reader);
    Store16(base, Load32(base, list + 8) + at + 0x84, uint16_t(a));
    Store16(base, Load32(base, list + 8) + at + 0x86, uint16_t(b));
  }
  CallVirtual(ctx, base, Load32(base, kResources), 0x54, file);
  G(823A73A8, reader);
}

// GlobalDialogList_GetAvailable(list, out, max): rebuilds the available list and copies up to max
// of its entries to out; returns how many there are (which can be more than max).
void Native_GlobalDialogList_GetAvailable(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, out = ctx.r4.u32;
  const int32_t max = S32(ctx.r5.u32);
  Frame frame(ctx, base, 0x70);
  G(820D91D8, list);
  uint32_t node = Load32(base, list + 0x20);
  for (int32_t i = 0; i < max && node != 0; ++i, node = Load32(base, node))
    Store32(base, out + 4 * i, Load32(base, node + 8));
  Ret(ctx, Load32(base, list + 0x30));
}
void W_GlobalDialogList_GetAvailable(std::vector<Range>& w, const PPCContext& c, const u8*) {
  if (S32(c.r5.u32) > 0) w.push_back({c.r4.u32, 4 * std::min<uint32_t>(c.r5.u32, 0x1000)});
}

// ================================================================================================
// LevelUpTableSet (virtual inheritance: vbtable at +4 and +8, the virtual base at +[vbtable+4])
// ================================================================================================

void W_LevelUpTableSet(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t set = c.r3.u32;
  const uint32_t vbase = c.r4.u32 != 0 ? Load32(base, 0x82001B18 + 4) : Load32(base, Load32(base, set + 4) + 4);
  w.push_back({set, 0x154});
  if (vbase < 0x10000) w.push_back({set + vbase, 0x14});
}

// LevelUpTableSet_Constructor(set, most_derived): as the most derived object sets the vbtables
// (+4 82001B18, +8 82001B10) and the virtual base's table (+150); the table 82004B44, the virtual
// base's interim table, the TableSetBase part (+8, then its virtual base's table 82001B00), the
// eight LevelUpTables (+C, 0x28 each), then the final virtual-base table (82001B08), its
// displacement (vbase - 0x14C), its records pointer (+10 = the first table) and an empty id range
// (TableRecords_ResetIdRange at +8). Returns the set.
void Native_LevelUpTableSet_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t set = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  if (ctx.r4.u32 != 0) {
    Store32(base, set + 4, 0x82001B18);
    Store32(base, set + 8, 0x82001B10);
    Store32(base, set + 0x150, 0x82001B00);
  }
  auto vbase = [&] { return Load32(base, Load32(base, set + 4) + 4); };
  const uint32_t first = Load32(base, set + 4);
  Store32(base, set, 0x82004B44);
  Store32(base, set + Load32(base, first + 4) + 4, 0x820008FC);
  G(820D9AB8, set + 8, 0);
  Store32(base, set + 8 + Load32(base, Load32(base, set + 8) + 4), 0x82001B00);
  for (uint32_t i = 0; i < 8; ++i) G(820D9CC8, set + 0xC + 0x28 * i, 1);
  const uint32_t again = Load32(base, set + 4);
  Store32(base, set, 0x82004B44);
  Store32(base, set + Load32(base, again + 4) + 4, 0x82001B08);
  const uint32_t off = vbase();
  Store32(base, set + off, off - 0x14C);
  Store32(base, set + vbase() + 0x10, set + 0xC);
  G(820CB750, set + vbase() + 8);
  Ret(ctx, set);
}

// ================================================================================================
// EventSequence: +0 state (0 idle, 1 running an event, 2 start the next), +4 with a screen
// transition, +8 the event's kind (1 movie, 2 dialogue, 3 message box), +C the index, +10 how many
// are left, +14 up to 8 event ids.
// ================================================================================================

// EventSequence_Update(seq): while an event runs: Start (button 2) ends it (closing the movie
// whatever the kind), as does the end of a movie or of a dialogue scene (the latter with a
// transition back when +4); then the next one, or all cleared after the last. Starting an event
// by id / 100000: 20 a movie, 17-19 a dialogue scenario (with a transition when +4), 0x0D, 0x47,
// 0x48, 0x50 and 0x63 a message box (8-14) naming something from the database ([GlobalManager+C0]),
// closed by EventSequence_OnMsgBoxDone; anything else clears the sequence. Returns the state.
void Native_EventSequence_Update(PPCContext& ctx, u8* base) {
  const uint32_t seq = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  auto manager = [&] { return uint32_t(CallPure(ctx, base, 0x820C0038, sub_820C0038)); };
  const uint32_t input = Load32(base, manager());
  constexpr uint32_t kMovie = 0x825E2830, kGame = 0x825E1FB8;
  auto clear = [&] {
    Store32(base, seq, 0);
    Store32(base, seq + 8, 0);
    Store32(base, seq + 0xC, 0);
    Store32(base, seq + 0x10, 0);
    CallPure(ctx, base, 0x82209D60, sub_82209D60, seq + 0x14, 0, 0x20);  // memset
  };
  auto after = [&] {  // the event is over: the next one, or the end
    if (Load32(base, seq + 0x10) == 0) clear();
    else Store32(base, seq, 2);
  };
  if (S32(Load32(base, seq)) == 1) {
    const int32_t kind = S32(Load32(base, seq + 8));
    bool end = kind == 1 && (uint32_t(G(8217CB28, Load32(base, kMovie))) & 0xFF) == 0;
    if (!end) end = uint32_t(G(820C70E0, input, 2, 0)) != 0;
    if (end) {
      G(8217CAF8, Load32(base, kMovie));
      Store32(base, seq + 0xC, Load32(base, seq + 0xC) + 1);
      const uint32_t left = Load32(base, seq + 0x10) - 1;
      Store32(base, seq + 0x10, left);
      if (left != 0) Store32(base, seq, 2);
      else clear();
    } else if (kind == 2 && uint32_t(G(820D53F8, Load32(base, manager() + 0xF0))) != 0) {
      Store32(base, seq + 0xC, Load32(base, seq + 0xC) + 1);
      Store32(base, seq + 0x10, Load32(base, seq + 0x10) - 1);
      if (Load32(base, seq + 4) != 0) G(820DD580, Load32(base, kGame), 1);
      after();
    }
  }
  if (S32(Load32(base, seq)) == 2) {
    const uint32_t id = Load32(base, seq + 0x14 + 4 * Load32(base, seq + 0xC));
    const int32_t group = DivW(S32(id), 100000);
    const uint32_t rest = id - uint32_t(group) * 100000u;  // divw, mullw, subf
    switch (group) {
      case 20:
        Store32(base, seq + 8, 1);
        Store32(base, seq, 1);
        G(8217CCE8, Load32(base, kMovie), id, 0x825C0298);
        break;
      case 17:
      case 18:
      case 19:
        Store32(base, seq + 8, 2);
        Store32(base, seq, 1);
        G(820D5308, Load32(base, manager() + 0xF0), id);
        if (Load32(base, seq + 4) != 0) G(820DD580, Load32(base, kGame), 0);
        break;
      case 0x47:
      case 0x48:
      case 0x50:
      case 0x63:
      case 0x0D: {
        Store32(base, seq + 8, 3);
        Store32(base, seq, 1);
        uint32_t message = 0, name = 0;
        if (group == 0x50) {
          message = 10;
          name = uint32_t(G(820C9670, Load32(base, manager() + 0xC0), rest));
        } else if (group == 0x63) {
          message = 12;
          name = uint32_t(G(820C9770, Load32(base, manager() + 0xC0), rest));
        } else if (group == 0x0D) {
          if (id == 1300000) {
            message = 13;
          } else {
            message = 14;
            name = uint32_t(G(820C95E0, Load32(base, manager() + 0xC0), id));
          }
        } else {
          message = group == 0x47 ? 8 : 9;
          name = uint32_t(G(820C9368, Load32(base, manager() + 0xC0), rest));
        }
        G(820D8EB0, Load32(base, manager() + 0xF8), 0x820D9538, seq, message, name);  // EventSequence_OnMsgBoxDone
        break;
      }
      default:
        clear();
        break;
    }
  }
  Ret(ctx, Load32(base, seq));
}

// ================================================================================================
// MissionTextTable (virtual inheritance: vbtable at +4, the virtual base at +[vbtable+4] holding
// the records: +C their number, +10 the records, 0x58 bytes each with a text block at +54)
// ================================================================================================

void W_MissionTextTable(std::vector<Range>& w, const PPCContext& c, const u8* base) {
  const uint32_t table = c.r3.u32;
  w.push_back({table, 0x10});
  const uint32_t off = Load32(base, Load32(base, table + 4) + 4);
  if (off >= 0x10000) return;
  w.push_back({table + off, 0xC});
  const uint32_t vbase = table + off;
  const int32_t n = std::min(S32(Load32(base, vbase + 0xC)), 0x1000);
  const uint32_t records = Load32(base, vbase + 0x10);
  for (int32_t i = 0; i < n; ++i) w.push_back({records + 0x54 + 0x58 * uint32_t(i), 4});
}

// MissionTextTable_Destructor(table): sets the tables back (82000C88, +C 82004B44, the virtual
// base's 82000C38 and its displacement vbase - 0x14), frees each record's text block (+54, then
// cleared), sets the base part's virtual-base table (82001B00) and frees the records.
void Native_MissionTextTable_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t vbtable = Load32(base, table + 4);
  Store32(base, table, 0x82000C88);
  Store32(base, table + 0xC, 0x82004B44);
  Store32(base, table + Load32(base, vbtable + 4) + 4, 0x82000C38);
  auto off = [&] { return Load32(base, Load32(base, table + 4) + 4); };
  const uint32_t o = off();
  Store32(base, table + o, o - 0x14);
  const uint32_t vbase = table + off();
  const int32_t n = S32(Load32(base, vbase + 0xC));
  const uint32_t records = Load32(base, vbase + 0x10);
  for (int32_t i = 0; i < n; ++i) {
    const uint32_t at = records + 0x54 + 0x58 * uint32_t(i);
    if (const uint32_t block = Load32(base, at); block != 0) {
      G(82175498, block);
      Store32(base, at, 0);
    }
  }
  const uint32_t part = table + 4;
  Store32(base, part + Load32(base, Load32(base, part) + 4), 0x82001B00);
  G(820CB6A0, part);
}
