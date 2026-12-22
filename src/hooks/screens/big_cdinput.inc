// leafgen: calls only.
// sf3 - part of src/hooks/sf3_screens.cpp (included inside its namespace): see there.
// The character detail screen's input and state machine (WSCharDetail_Update, the vtable's
// Update(dt) slot, shared with the battle's BSCharDetail), native. The screen's other functions and
// the CD_ helpers are in chardetail.inc.
//
// Fields used here (besides those in chardetail.inc): +10 the equipment cursor's list, +14 the
// equipment cursor (0..8), +20 the skill cursor's list, +24 the skill cursor (0 = none, 1..3),
// +58 the page (1 status, 2 spec, 3 equipment, 4 choosing equipment, 5 skills, 6..9 the slide-in
// and slide-out of the equipment and skill panels), +5C the next page, +60 "the page changed this
// frame", +64 "move the arrow", +68 the page at the start of this update, +18E4C the equipment slot
// being changed (1..9), +18E58.. the ids of the nine pieces of equipment, +18EAC the one chosen,
// +18EEC where the character comes from (0..2 the HQ's lists, 3 a battle unit), +18F14/+18F18/
// +18F1C the panels' animation scenes, +18F58/+18F5C "the chosen piece has an ability / a skill",
// +18F60/+18F64 show the ability / the skill panel, +18F7C "the model is not ours", +19008/+1900C/
// +19010 the model's angles and +19020 its position (a vector), +19030 the model's turn (0 the
// stick, 1 and 2 turning back), +1903C, +19044 "character changed", +19048 the status page's
// second view, +1904C.. the three skills, +19090 the arrow (ArrowSystem), +19094.. its positions,
// +190D4.. the equipment's name texts, +190FC the chosen one's.

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_82170048)  // WSCharDetail_UpdateModelPose(screen, f1, f2, f3 angles, v1 position)
SF3_GUEST(sub_8216E7C0)  // WSCharDetail_BuildModelMatrix(screen, n, f1 dt)
SF3_GUEST(sub_82169890)  // WSCharDetail_ResetPhase(screen)
SF3_GUEST(sub_8216EAA0)  // WSCharDetail_Refresh(screen)
SF3_GUEST(sub_82168C50)  // WSCharDetail_CacheClassTypes(screen)
SF3_GUEST(sub_821692A0)  // WSCharDetail_PreviewEquipStats(screen)
SF3_GUEST(sub_821691F8)  // WSCharDetail_CountSkills(screen)
SF3_GUEST(sub_821694F8)  // WSCharDetail_PreviewSkillStats(screen)
SF3_GUEST(sub_8216D860)  // WSCharDetail_StepModelSpin(screen, f1 dt)
SF3_GUEST(sub_82168D28)  // WSCharDetail_CollectStats(screen)
SF3_GUEST(sub_82169178)  // WSCharDetail_SelectSkill(screen, n)
SF3_GUEST(sub_8216E738)  // WSCharDetail_ReleaseModel(screen)
SF3_GUEST(sub_82170440)  // WSCharDetail_Init(screen, source, character id, 0, 0)
SF3_GUEST(sub_820C7298)  // (out, input, 0): a stick as a vector (the one that turns the model; which stick not checked)
SF3_GUEST(sub_821214E8)  // (model +50, f1 dt): steps the model's animation
SF3_GUEST(sub_8212F340)  // (cursor list, f1 dt): steps the list; nonzero when the cursor moved
SF3_GUEST(sub_821600F0)  // ArrowSystem_SetPosition(arrow, f1 x, f2 y)
SF3_GUEST(sub_821602B8)  // ArrowSystem_SetAnimFrame(arrow, f1 time)
SF3_GUEST(sub_821602C8)  // ArrowSystem_AnimateIdle(arrow, f1 dt)
SF3_GUEST(sub_821F6FF8)  // (scene, -, r5 track, f1 time): sets the track's time
SF3_GUEST(sub_821F7050)  // (scene, track): puts the track back to its start
SF3_GUEST(sub_821F7720)  // (scene, mode, track)
// The HQ's character lists: the previous (button 8) and next (button 9) character, and going back
// (B) to the list the detail screen came from.
SF3_GUEST(sub_8213EE60)  // source 0 ([825E2148]): previous
SF3_GUEST(sub_8213EE18)  // source 0: next
SF3_GUEST(sub_8213F350)  // source 0: back
SF3_GUEST(sub_821372F0)  // source 1 ([825E2138]): previous
SF3_GUEST(sub_82137270)  // source 1: next
SF3_GUEST(sub_82136528)  // source 1: back (r4 0)
SF3_GUEST(sub_8215BFC8)  // source 2 ([825E21B0]): previous
SF3_GUEST(sub_8215C058)  // source 2: next
SF3_GUEST(sub_8215C0E8)  // source 2: back
SF3_GUEST(sub_820FD700)  // source 3 ([825E2074], the battle): back
#undef SF3_GUEST

constexpr uint32_t kUpdCuePage = 0x82001A9C;  // "5020002"
constexpr uint32_t kUpdCueNo = 0x82002990;    // "5020004"
constexpr uint32_t kUpdCueSet = 0x820020F4;   // "5020007"
constexpr uint32_t kUpdGroup3 = 0x82002604, kUpdGroup4 = 0x82002A50, kUpdGroup5 = 0x82002808,
                   kUpdGroup6 = 0x82002A48;
constexpr uint32_t kUpdInstance = 0x825E2214;  // the WSCharDetail singleton

// lvx: the 16 aligned bytes at `address` into a vector register (bytes reversed, as the
// recompiled code keeps them).
void UpdLoadV(const u8* base, uint32_t address, PPCVRegister& v) {
  const u8* p = base + (address & ~0xFu);
  for (int i = 0; i < 16; ++i) v.u8[i] = p[15 - i];
}

// WSCharDetail_UpdateModelPose(screen, f1 +19008, f2, f3, v1 the position at +19020).
void UpdModelPose(PPCContext& ctx, u8* base, uint32_t screen, double f1, double f2, double f3) {
  UpdLoadV(base, screen + 0x19020, ctx.v1);
  ctx.r3.u64 = screen;
  ctx.f1.f64 = f1;
  ctx.f2.f64 = f2;
  ctx.f3.f64 = f3;
  CallSet(ctx, base, 0x82170048, sub_82170048, kR3, kF1 | kF2 | kF3);
}

// The equipment cursor (+14, 0..8) on a piece the character has: that piece becomes the one to
// change (+18E4C its slot 1..9, +18EAC its id, +190FC its name text). Returns the cursor, -1 on
// an empty slot, -2 for a cursor out of range.
int32_t UpdPickEquip(u8* base, uint32_t screen) {
  static constexpr uint32_t kIds[9] = {0x18E58, 0x18E60, 0x18E64, 0x18E70, 0x18E74,
                                       0x18E78, 0x18E88, 0x18E8C, 0x18E90};
  static constexpr uint32_t kTexts[9] = {0x190DC, 0x190D4, 0x190D8, 0x190E0, 0x190E4,
                                         0x190E8, 0x190EC, 0x190F0, 0x190F4};
  const int32_t i = S32(Load32(base, screen + 0x14));
  if (i < 0 || i > 8) return -2;
  const uint32_t id = Load32(base, screen + kIds[i]);
  if (id == 0) return -1;
  Store32(base, screen + 0x18E4C, uint32_t(i + 1));
  Store32(base, screen + 0x18EAC, id);
  Store32(base, screen + 0x190FC, Load32(base, screen + kTexts[i]));
  return i;
}

// Clears the four panel flags (+18F60, +18F64, +18F58, +18F5C).
void UpdClearPanels(u8* base, uint32_t screen) {
  for (uint32_t at : {0x18F60u, 0x18F64u, 0x18F58u, 0x18F5Cu}) Store32(base, screen + at, 0);
}

// The animation-track calls on the scene kept at `scene_at` (loaded at each call).
void UpdSetTime(PPCContext& ctx, u8* base, uint32_t scene_at, uint32_t track, double time) {
  ctx.r3.u64 = Load32(base, scene_at);
  ctx.r5.u64 = track;
  ctx.f1.f64 = time;
  CallSet(ctx, base, 0x821F6FF8, sub_821F6FF8, kR3 | kR5, kF1);
}
uint32_t UpdPlay(PPCContext& ctx, u8* base, uint32_t scene_at, uint32_t track, double time, uint32_t reverse) {
  ctx.r3.u64 = Load32(base, scene_at);
  ctx.r5.u64 = track;
  ctx.r6.u64 = reverse;
  ctx.f1.f64 = time;
  return uint32_t(CallSet(ctx, base, 0x821F7150, sub_821F7150, kR3 | kR5 | kR6, kF1));
}

// The arrow (+19090): to its first frame, then beside the skill cursor (+24: 0 at +19094/+19098,
// else x +1909C and y +190A0 + (n-1) * +190A4) or the equipment cursor (+14: x +190A8, y +190AC +
// n * +190B0); "move the arrow" (+64) is cleared.
void UpdArrowFrame0(PPCContext& ctx, u8* base, uint32_t screen) {
  ctx.r3.u64 = Load32(base, screen + 0x19090);
  ctx.f1.f64 = 0.0;
  CallSet(ctx, base, 0x821602B8, sub_821602B8, kR3, kF1);
}
void UpdArrowToSkill(PPCContext& ctx, u8* base, uint32_t screen) {
  UpdArrowFrame0(ctx, base, screen);
  const uint32_t arrow = Load32(base, screen + 0x19090);
  const int32_t n = S32(Load32(base, screen + 0x24));
  if (n == 0) {
    ctx.f1.f64 = LoadF32(base, screen + 0x19094);
    ctx.f2.f64 = LoadF32(base, screen + 0x19098);
  } else {
    const double k = double(float(double(int32_t(uint32_t(n) - 1u))));
    ctx.f2.f64 = double(float(std::fma(k, double(LoadF32(base, screen + 0x190A4)),
                                       double(LoadF32(base, screen + 0x190A0)))));
    ctx.f1.f64 = LoadF32(base, screen + 0x1909C);
  }
  ctx.r3.u64 = arrow;
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  Store32(base, screen + 0x64, 0);
}
void UpdArrowToEquip(PPCContext& ctx, u8* base, uint32_t screen) {
  UpdArrowFrame0(ctx, base, screen);
  const uint32_t arrow = Load32(base, screen + 0x19090);
  const double k = double(float(double(S32(Load32(base, screen + 0x14)))));
  ctx.f1.f64 = LoadF32(base, screen + 0x190A8);
  ctx.f2.f64 = double(float(std::fma(k, double(LoadF32(base, screen + 0x190B0)),
                                     double(LoadF32(base, screen + 0x190AC)))));
  ctx.r3.u64 = arrow;
  CallSet(ctx, base, 0x821600F0, sub_821600F0, kR3, kF1 | kF2);
  Store32(base, screen + 0x64, 0);
}

// The skill cursor (+24, 1..3) on a skill the character has: shows it (SelectSkill), returns 1;
// 0 on an empty slot; -1 for no cursor.
int32_t UpdPickSkill(PPCContext& ctx, u8* base, uint32_t screen) {
  const int32_t n = S32(Load32(base, screen + 0x24));
  if (n < 1 || n > 3) return -1;
  if (Load32(base, screen + 0x1904C + 4 * uint32_t(n - 1)) == 0) return 0;
  G(82169178, screen, uint32_t(n));
  return 1;
}

// Back (B) to where the screen came from (+18EEC), giving back the model first.
void UpdLeave(PPCContext& ctx, u8* base, uint32_t screen) {
  switch (Load32(base, screen + 0x18EEC)) {
    case 0:
      G(8216E738, screen);
      G(8213F350, Load32(base, 0x825E2148));
      break;
    case 1:
      G(8216E738, screen);
      G(82136528, Load32(base, 0x825E2138), 0);
      break;
    case 2:
      G(8216E738, screen);
      G(8215C0E8, Load32(base, 0x825E21B0));
      break;
    case 3:
      G(8216E738, screen);
      G(820FD700, Load32(base, 0x825E2074));
      break;
    default:
      break;
  }
}

// WSCharDetail_Update(screen, f1 dt): the detail screen's frame. First the 3D model's pose, the
// page change flag (+60), then the shoulder buttons: 6/7 turn the page (1..3, wrapping; from the
// equipment pages 4/5 back to 3/2 first), 8/9 show the previous/next character of the list the
// screen came from (+18EEC; reloads the screen with WSCharDetail_Init when it is another one, or
// the "no" sound), and both bring the screen back to the page it was on. Then by page (+58):
// 1 the status page (the model turns with the stick (820C7298) or back to the front, B leaves, the
// 4 button switches the second view +19048), 2 the spec page (the skill cursor; 4 opens the skill
// panel: page 6), 3 the equipment page (the equipment cursor; 4 on a piece opens the equipment
// list: page 8), 4 the equipment list (4 or B closes it: page 9), 5 the skill panel (4 or B closes
// it: page 7), 6..9 wait for the panels' animations (Group3..6) to end and go to 5, 2, 4, 3.
// The "changed" flag (a piece picked) is one for the whole frame, so a pick made by the shoulder
// buttons carries over to page 4's sound, as in the original. Quirks kept: the model's angle at
// +19008 is clamped to 0 past +-360 after the stick turns it.
void W_WSCharDetail_Update(std::vector<Range>& w, const PPCContext& c, const u8*) {
  const uint32_t s = c.r3.u32;
  w.push_back({s + 0x58, 0x14});
  w.push_back({s + 0x18E4C, 4});
  w.push_back({s + 0x18EA4, 4});
  w.push_back({s + 0x18EAC, 4});
  w.push_back({s + 0x18F58, 0x10});
  w.push_back({s + 0x18F70, 0x10});  // the model, the unit: leaving the screen gives the model back
  w.push_back({s + 0x19008, 4});
  w.push_back({s + 0x19030, 4});
  w.push_back({s + 0x1903C, 4});
  w.push_back({s + 0x19044, 8});
  w.push_back({s + 0x190FC, 4});
}
void Native_WSCharDetail_Update(PPCContext& ctx, u8* base) {
  const uint32_t screen = ctx.r3.u32;
  const double dt = ctx.f1.f64;
  Frame frame(ctx, base, 0x140);
  const uint32_t input = Input(ctx, base);
  const uint32_t arrow_at = screen + 0x19090;
  Store32(base, screen + 0x68, Load32(base, screen + 0x58));
  UpdModelPose(ctx, base, screen, LoadF32(base, screen + 0x19008), LoadF32(base, screen + 0x1900C),
               LoadF32(base, screen + 0x19010));
  if (Load32(base, screen + 0x58) != Load32(base, screen + 0x5C)) {
    Store32(base, screen + 0x58, Load32(base, screen + 0x5C));
    Store32(base, screen + 0x60, 1);
  } else {
    Store32(base, screen + 0x60, 0);
  }
  bool changed = false;  // a piece of equipment was picked (r26)
  const auto pick = [&] {
    if (UpdPickEquip(base, screen) >= 0) changed = true;
  };
  const auto pressed = [&](uint32_t button) { return G(820C70E0, input, button, 0) != 0; };

  // The shoulder buttons.
  const bool left = pressed(6);
  if (left || pressed(7)) {
    PlayCue(ctx, base, kUpdCuePage);
    int32_t page = S32(Load32(base, screen + 0x5C));
    if (page == 4 || page == 5) {
      page = page == 4 ? 3 : 2;
      Store32(base, screen + 0x58, uint32_t(page));
      Store32(base, screen + 0x5C, uint32_t(page));
    }
    if (left) {
      Store32(base, screen + 0x5C, uint32_t(page - 1));
      if (page - 1 < 1) Store32(base, screen + 0x5C, 3);
    } else {
      Store32(base, screen + 0x5C, uint32_t(page + 1));
      if (page + 1 > 3) Store32(base, screen + 0x5C, 1);
    }
    if (S32(Load32(base, screen + 0x5C)) == 2) {
      UpdClearPanels(base, screen);
      G(8216EAA0, screen);
      pick();
      G(82168C50, screen);
      G(821692A0, screen);
      G(821691F8, screen);
    } else {
      G(82169890, screen);
    }
  } else {
    const bool previous = pressed(8);
    if (previous || pressed(9)) {
      const uint32_t source = Load32(base, screen + 0x18EEC);
      if (source != 3) {
        if (source < 3) {
          uint32_t id;
          if (source == 2)
            id = uint32_t(previous ? G(8215BFC8, Load32(base, 0x825E21B0)) : G(8215C058, Load32(base, 0x825E21B0)));
          else if (source == 1)
            id = uint32_t(previous ? G(821372F0, Load32(base, 0x825E2138)) : G(82137270, Load32(base, 0x825E2138)));
          else
            id = uint32_t(previous ? G(8213EE60, Load32(base, 0x825E2148)) : G(8213EE18, Load32(base, 0x825E2148)));
          if (Load32(base, screen + 0x18EA4) != id) {
            G(8216E738, screen);
            G(82170440, Load32(base, kUpdInstance), source, id, 0, 0);
            Store32(base, screen + 0x18EA4, id);
            Store32(base, screen + 0x19044, 1);
            PlayCue(ctx, base, kUpdCuePage);
          } else {
            PlayCue(ctx, base, kUpdCueNo);
          }
        }
        // Back to the page the screen was on.
        const uint32_t page = Load32(base, screen + 0x68);
        Store32(base, screen + 0x64, 1);
        Store32(base, screen + 0x5C, page);
        Store32(base, screen + 0x58, page);
        if (page == 5 || page == 2) {
          UpdClearPanels(base, screen);
          G(8216EAA0, screen);
          pick();
          G(82168C50, screen);
          G(821692A0, screen);
          G(821691F8, screen);
        } else {
          G(82169890, screen);
          UpdClearPanels(base, screen);
          G(8216EAA0, screen);
          pick();
          G(821694F8, screen);
        }
      }
    }
  }

  switch (Load32(base, screen + 0x58)) {
    case 1: {  // the status page
      const uint32_t second = screen + 0x19048, turn = screen + 0x19030;
      if (Load32(base, second) != 0) {
        if (Load32(base, screen + 0x18F7C) == 0) {
          if (const uint32_t model = Load32(base, screen + 0x18F70); model != 0) {
            ctx.r3.u64 = model + 0x50;
            ctx.f1.f64 = dt;
            CallSet(ctx, base, 0x821214E8, sub_821214E8, kR3, kF1);
          }
        }
        const uint32_t mode = Load32(base, turn);
        if (mode == 1 || mode == 2) {
          ctx.r3.u64 = screen;
          ctx.f1.f64 = dt;
          CallSet(ctx, base, 0x8216D860, sub_8216D860, kR3, kF1);
          if (double(LoadF32(base, screen + 0x19008)) == 0.0) {
            ctx.r3.u64 = screen;
            ctx.r4.u64 = mode;
            ctx.f1.f64 = dt;
            CallSet(ctx, base, 0x8216E7C0, sub_8216E7C0, kR3 | kR4, kF1);
          }
          UpdModelPose(ctx, base, screen, LoadF32(base, screen + 0x19008), 0.0, 0.0);
        } else if (mode == 0) {
          const uint32_t stick = frame.At(0x80);
          G(820C7298, stick, input, 0);
          const double x = LoadF32(base, stick);
          if (x != 0.0) {
            const uint32_t angle = screen + 0x19008;
            // fmul (not rounded), fmadd with 0.25, frsp
            const float a = float(std::fma(x * dt, 0.25, double(LoadF32(base, angle))));
            StoreF32(base, angle, a);
            if (double(a) > 360.0 || !(double(a) >= -360.0)) StoreF32(base, angle, 0.0f);
            UpdModelPose(ctx, base, screen, LoadF32(base, angle), LoadF32(base, screen + 0x1900C),
                         LoadF32(base, screen + 0x19010));
          } else {
            const double y = LoadF32(base, stick + 4);
            if (y > 0.0) {
              Store32(base, turn, 1);
            } else if (y < 0.0) {
              Store32(base, turn, 2);
            } else {
              ctx.r3.u64 = screen;
              ctx.f1.f64 = dt;
              CallSet(ctx, base, 0x8216D860, sub_8216D860, kR3, kF1);
            }
          }
        }
      } else {
        // The first view: the model turns back to the front three times as fast.
        const double fast = double(float(dt * double(3.0f)));
        ctx.r3.u64 = screen;
        ctx.f1.f64 = fast;
        CallSet(ctx, base, 0x8216D860, sub_8216D860, kR3, kF1);
        if (double(LoadF32(base, screen + 0x19008)) == 0.0) {
          // (r3 and f1 as StepModelSpin leaves them: the screen and the faster dt)
          ctx.r3.u64 = screen;
          ctx.r4.u64 = 2;
          ctx.f1.f64 = fast;
          CallSet(ctx, base, 0x8216E7C0, sub_8216E7C0, kR3 | kR4, kF1);
        }
        UpdModelPose(ctx, base, screen, LoadF32(base, screen + 0x19008), 0.0, 0.0);
        ctx.r3.u64 = Load32(base, screen + 0x18F70) + 0x50;
        ctx.r4.u64 = 1;
        ctx.f1.f64 = 0.0;
        CallSet(ctx, base, 0x821218A8, sub_821218A8, kR3 | kR4, kF1);
        Store32(base, screen + 0x1903C, 0);
      }
      G(82168D28, screen);
      if (pressed(1)) {
        if (Load32(base, second) != 0)
          Store32(base, second, 0);
        else
          UpdLeave(ctx, base, screen);
      } else if (pressed(4)) {
        const int32_t v = S32(Load32(base, second)) + 1;
        Store32(base, second, uint32_t(v - DivW(v, 2) * 2));
      }
      return;
    }
    case 2: {  // the spec page: the skill cursor
      ctx.r3.u64 = screen + 0x20;
      ctx.f1.f64 = dt;
      const uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1));
      if (Load32(base, screen + 0x60) != 0 || moved != 0 || Load32(base, screen + 0x64) != 0)
        UpdArrowToSkill(ctx, base, screen);
      ctx.r3.u64 = Load32(base, arrow_at);
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      UpdPickSkill(ctx, base, screen);
      if (pressed(1)) return UpdLeave(ctx, base, screen);
      if (!pressed(4)) return;
      if (Load32(base, screen + 0x18F58) != 0) Store32(base, screen + 0x18F60, 1);
      const int32_t picked = UpdPickSkill(ctx, base, screen);
      if (picked == 1) {
        Store32(base, screen + 0x18F60, 0);
        Store32(base, screen + 0x18F64, 1);
        PlayCue(ctx, base, kUpdCueSet);
      } else if (picked < 0) {
        Store32(base, screen + 0x18F64, 0);
        PlayCue(ctx, base, kUpdCueSet);
      }
      UpdSetTime(ctx, base, screen + 0x18F14, kUpdGroup3, 0.0);
      UpdPlay(ctx, base, screen + 0x18F14, kUpdGroup3, 0.0, 0);
      UpdSetTime(ctx, base, screen + 0x18F14, kUpdGroup4, 0.0);
      UpdPlay(ctx, base, screen + 0x18F14, kUpdGroup4, 0.0, 0);
      UpdSetTime(ctx, base, screen + 0x18F1C, kUpdGroup6, 0.0);
      UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup6, 0.0, 0);
      Store32(base, screen + 0x5C, 6);
      return;
    }
    case 3: {  // the equipment page: the equipment cursor
      G(8216EAA0, screen);
      ctx.r3.u64 = screen + 0x10;
      ctx.f1.f64 = dt;
      const uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1));
      if (Load32(base, screen + 0x60) != 0 || moved != 0 || Load32(base, screen + 0x64) != 0)
        UpdArrowToEquip(ctx, base, screen);
      ctx.r3.u64 = Load32(base, arrow_at);
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      pick();
      if (pressed(1)) return UpdLeave(ctx, base, screen);
      if (!pressed(4)) return;
      if (!changed) {
        Store32(base, screen + 0x18F60, 0);
        Store32(base, screen + 0x18F5C, 0);
        Store32(base, screen + 0x18F58, 0);
        Store32(base, screen + 0x18F64, 0);
        return PlayCue(ctx, base, kUpdCueNo);
      }
      // Open the list for the piece under the cursor.
      const int32_t i = UpdPickEquip(base, screen);
      if (i == -1) {
        PlayCue(ctx, base, kUpdCueNo);
      } else if (i >= 0) {
        PlayCue(ctx, base, kUpdCueSet);
        if (i >= 3) {
          Store32(base, screen + (i < 6 ? 0x18F60 : 0x18F64), 1);
          G(821F7720, Load32(base, screen + 0x18F1C), i < 6 ? 3u : 2u, kUpdGroup5);
          UpdSetTime(ctx, base, screen + 0x18F1C, kUpdGroup5, 0.0);
          UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup5, 0.0, 0);
        }
      }
      G(821694F8, screen);
      if (Load32(base, screen + 0x18F58) != 0)
        Store32(base, screen + 0x18F60, 1);
      else if (Load32(base, screen + 0x18F5C) != 0)
        Store32(base, screen + 0x18F64, 1);
      UpdSetTime(ctx, base, screen + 0x18F18, kUpdGroup3, 0.0);
      UpdPlay(ctx, base, screen + 0x18F18, kUpdGroup3, 0.0, 0);
      UpdSetTime(ctx, base, screen + 0x18F18, kUpdGroup4, 0.0);
      UpdPlay(ctx, base, screen + 0x18F18, kUpdGroup4, 0.0, 0);
      UpdSetTime(ctx, base, screen + 0x18F1C, kUpdGroup6, 0.0);
      UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup6, 0.0, 0);
      Store32(base, screen + 0x5C, 8);
      return;
    }
    case 4: {  // the equipment list
      Store32(base, screen + 0x18F60, 0);
      Store32(base, screen + 0x18F64, 0);
      Store32(base, screen + 0x18F58, 0);
      Store32(base, screen + 0x18F5C, 0);
      ctx.r3.u64 = screen + 0x10;
      ctx.f1.f64 = dt;
      const uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1));
      if (moved != 0 || Load32(base, screen + 0x64) != 0) UpdArrowToEquip(ctx, base, screen);
      ctx.r3.u64 = Load32(base, arrow_at);
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      const int32_t i = UpdPickEquip(base, screen);
      if (i >= 0) changed = true;
      if (i >= 3) {
        const uint32_t mode = i < 6 ? 3 : 2;
        Store32(base, screen + (i < 6 ? 0x18F60 : 0x18F64), 1);
        G(821F7720, Load32(base, screen + 0x18F1C), mode, kUpdGroup5);
        G(821F7050, Load32(base, screen + 0x18F1C), kUpdGroup5);
        UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup5, 0.0, 0);
      }
      if (changed) {
        G(821694F8, screen);
        if (Load32(base, screen + 0x18F58) != 0)
          Store32(base, screen + 0x18F60, 1);
        else if (Load32(base, screen + 0x18F5C) != 0)
          Store32(base, screen + 0x18F64, 1);
      } else {
        Store32(base, screen + 0x18F58, 0);
        Store32(base, screen + 0x18F5C, 0);
        Store32(base, screen + 0x18F60, 0);
        Store32(base, screen + 0x18F64, 0);
      }
      G(821F7050, Load32(base, screen + 0x18F18), kUpdGroup3);
      UpdPlay(ctx, base, screen + 0x18F18, kUpdGroup3, 0.0, 0);
      G(821F7050, Load32(base, screen + 0x18F18), kUpdGroup4);
      UpdPlay(ctx, base, screen + 0x18F18, kUpdGroup4, 0.0, 0);
      G(821F7050, Load32(base, screen + 0x18F1C), kUpdGroup6);
      UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup6, 0.0, 0);
      if (pressed(4) || pressed(1)) {
        Store32(base, screen + 0x5C, 9);
        PlayCue(ctx, base, changed ? kUpdCueSet : kUpdCueNo);
      }
      return;
    }
    case 5: {  // the skill panel
      ctx.r3.u64 = screen + 0x20;
      ctx.f1.f64 = dt;
      const uint32_t moved = uint32_t(CallSet(ctx, base, 0x8212F340, sub_8212F340, kR3, kF1));
      if (moved != 0 || Load32(base, screen + 0x64) != 0) UpdArrowToSkill(ctx, base, screen);
      ctx.r3.u64 = Load32(base, arrow_at);
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      if (Load32(base, screen + 0x18F58) != 0) Store32(base, screen + 0x18F60, 1);
      const int32_t picked = UpdPickSkill(ctx, base, screen);
      if (picked == 1) {
        Store32(base, screen + 0x18F60, 0);
        Store32(base, screen + 0x18F64, 1);
      } else if (picked < 0) {
        Store32(base, screen + 0x18F64, 0);
      }
      if (pressed(4) || pressed(1)) {
        Store32(base, screen + 0x5C, 7);
        PlayCue(ctx, base, kUpdCueSet);
      }
      return;
    }
    case 6:    // the skill panel slides in, then page 5
    case 7: {  // the skill panel slides out, then page 2
      const uint32_t reverse = Load32(base, screen + 0x58) == 7;
      ctx.r3.u64 = Load32(base, arrow_at);
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      const uint32_t a = UpdPlay(ctx, base, screen + 0x18F14, kUpdGroup3, dt, reverse);
      const uint32_t b = UpdPlay(ctx, base, screen + 0x18F14, kUpdGroup4, dt, reverse);
      const uint32_t c = UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup6, dt, reverse);
      if (a == 0 && b == 0 && c == 0) {
        if (reverse) {
          Store32(base, screen + 0x5C, 2);
          Store32(base, screen + 0x18F64, 0);
        } else {
          Store32(base, screen + 0x5C, 5);
        }
      }
      return;
    }
    case 8:    // the equipment list slides in, then page 4
    case 9: {  // the equipment list slides out, then page 3
      const uint32_t reverse = Load32(base, screen + 0x58) == 9;
      ctx.r3.u64 = Load32(base, arrow_at);
      ctx.f1.f64 = dt;
      CallSet(ctx, base, 0x821602C8, sub_821602C8, kR3, kF1);
      const uint32_t a = UpdPlay(ctx, base, screen + 0x18F18, kUpdGroup3, dt, reverse);
      const uint32_t b = UpdPlay(ctx, base, screen + 0x18F18, kUpdGroup4, dt, reverse);
      const uint32_t c = UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup6, dt, reverse);
      const uint32_t d = UpdPlay(ctx, base, screen + 0x18F1C, kUpdGroup5, dt, reverse);
      if (a == 0 && b == 0 && c == 0 && d == 0) Store32(base, screen + 0x5C, reverse ? 3 : 4);
      return;
    }
    default:
      return;
  }
}
