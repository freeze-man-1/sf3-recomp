// sf3 - the roster queries and campaign updates (defeated nations, wanderers, level-up tables,
// neighbours, conquest), stage object manager and motion helpers, native (retail build).
//
// SF3_NATIVE_STAGEOBJ=off runs the recompiled originals. =check runs the originals, and
//   - on the first call, runs the functions that only touch their arguments on random inputs
//     (SF3_STAGEOBJ_TEST_SEED),
//   - for every call the game makes, runs the native version too and compares.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <climits>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

#define SF3_STAGE(name, symbol, result, output)                 \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/stageobj_sites.h"
#undef SF3_STAGE

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0088)  // Table_FindByIndexOfId
SF3_GUEST(sub_820C38A8)  // RecordId32_Get
SF3_GUEST(sub_820CB930)  // TableDirect_FindById
SF3_GUEST(sub_820D19F0)  // CharStatus_ServesOtherNation
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

// Guest functions the campaign updates call, declared from their bare addresses (tools/leafgen
// takes a function written "sub_" plus its address in src/ as written by hand).
#define SF3_GUEST_AT(address) extern "C" void sub_##address(PPCContext& __restrict, u8*);
#define G(address) sub_##address
SF3_GUEST_AT(820C8DF0)  // Game_ArmyFlag(tables, index)
SF3_GUEST_AT(820C8E28)  // Game_ArmyFlagOfNation(tables, nation)
SF3_GUEST_AT(820C9CB8)  // Tables_LegionAt(tables, index)
SF3_GUEST_AT(820C9D58)  // Tables_DomainRecords(tables)
SF3_GUEST_AT(820C9D90)  // Tables_DomainAt(tables, index)
SF3_GUEST_AT(820CAA90)  // Progress_Byte70At(progress, domain): the domain's owner, 1-based
SF3_GUEST_AT(820CAD88)  // Progress_ArmyFlag(progress, index)
SF3_GUEST_AT(820CADB0)  // Progress_SetArmyFlag(progress, index, on)
SF3_GUEST_AT(820CADE0)  // Progress_ArmyValueA(progress, index)
SF3_GUEST_AT(820CAE58)  // Progress_ArmyValueB(progress, index)
SF3_GUEST_AT(820CAF28)  // Progress_Byte70(progress, domain)
SF3_GUEST_AT(820CAF50)  // Progress_SetByte70(progress, domain, owner)
SF3_GUEST_AT(820D1338)  // CharStatus_Reset
SF3_GUEST_AT(820D1758)  // CharStatus_SetNation(status, nation)
SF3_GUEST_AT(820D1A70)  // CharStatus_IsInAnyArmy
SF3_GUEST_AT(820D1A88)  // CharStatus_IsInArmyOf(status, nation)
SF3_GUEST_AT(820D27D0)  // CharStatus_BuildSkills
SF3_GUEST_AT(820D2EC0)  // CharStatus_ApplyLevelUp(status, row)
SF3_GUEST_AT(820D32A8)  // Roster_ListNationIds (native here)
SF3_GUEST_AT(820D36C0)  // Nations_ListNeighbours (native here)
SF3_GUEST_AT(820D44F8)  // Roster_UpdateNations
SF3_GUEST_AT(82174778)  // Weights_PickRandom(count, stride, weights)
SF3_GUEST_AT(82123970)  // SkillXml_Name(node)
SF3_GUEST_AT(82123A88)  // SkillXml_ReadInt(node, attribute, int*)
SF3_GUEST_AT(8220A690)  // wcscmp
#undef SF3_GUEST_AT

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS32(const u8* base, uint32_t a) { return int32_t(Load32(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }

constexpr uint32_t kManager = 0x825E1808;  // the stage object manager
constexpr uint32_t kDisplay = 0x825E89E4;  // +4 the display scale (float)
constexpr uint32_t kRectScale = 0x82001730;  // 0.6222f
constexpr uint32_t kEntry = 0xB8;          // a roster entry

// The roster's entries, through its virtual base: [this + [[this+4]+4] + 0x10].
uint32_t VirtualBase(const u8* base, uint32_t self) { return self + Load32(base, Load32(base, self + 4) + 4); }
uint32_t Entries(const u8* base, uint32_t self) { return Load32(base, VirtualBase(base, self) + 0x10); }

// (roster, n): up to 32 reserve slots; the end of the used entries moves with it.
void Native_Roster_SetReserve(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const int32_t n = S32(ctx.r4.u64);
  if (n > 32) return Ret(ctx, 0);
  Store32(base, self + 0x14, uint32_t(n));
  Store32(base, VirtualBase(base, self) + 0xC, Load32(base, self + 0x10) + uint32_t(n));
  Ret(ctx, 1);
}

// (roster, nation, count in/out, out or 0): the characters of a nation, into out (at most the count
// passed in; 0 if out fills up), counting all of them.
template <typename Want, typename Value>
uint32_t ListNation(u8* base, uint32_t self, int32_t nation, uint32_t count, uint32_t out, Want want, Value value) {
  const int32_t room = std::max(LoadS32(base, count), 0);
  Store32(base, count, 0);
  const uint32_t first = Entries(base, self);
  const uint32_t end = Load32(base, self + 0x10) * kEntry + first;
  for (uint32_t e = first; e != end; e += kEntry) {
    if (int32_t(Load8(base, Load32(base, e) + 1) & 0x7F) != nation || !want(e)) continue;
    if (out != 0) {
      const int32_t n = LoadS32(base, count);
      if (!(n < room)) return 0;
      Store32(base, uint32_t(n) * 4 + out, value(e));
    }
    Store32(base, count, Load32(base, count) + 1);
  }
  return 1;
}
void Native_Roster_ListNation(PPCContext& ctx, u8* base) {
  Ret(ctx, ListNation(base, ctx.r3.u32, S32(ctx.r4.u64), ctx.r5.u32, ctx.r6.u32, [](uint32_t) { return true; },
                      [](uint32_t e) { return e; }));
}
// The same for the characters that serve another nation; out gets their ids (status +38).
void Native_Roster_ListNationIds(PPCContext& ctx, u8* base) {
  Frame f(ctx, base, 0x90);
  Ret(ctx, ListNation(
               base, ctx.r3.u32, S32(ctx.r4.u64), ctx.r5.u32, ctx.r6.u32,
               [&](uint32_t e) { return S32(Call(sub_820D19F0, ctx, base, e)) != 0; },
               [&](uint32_t e) { return Load32(base, Load32(base, e) + 0x38); }));
}

void Native_CharStatus_IsNation11To14(PPCContext& ctx, u8* base) {
  const int32_t nation = int8_t(Load8(base, Load32(base, ctx.r3.u32) + 9));
  Ret(ctx, nation >= 11 && nation <= 14);
}

// 1..10: 3, 3, 2, 3, 2, 1, 1, 1, 2, 2 (anything else reads the stack; left to the original).
void Native_Nation_TierOf(PPCContext& ctx, u8* base) {
  static constexpr uint8_t kTiers[10] = {3, 3, 2, 3, 2, 1, 1, 1, 2, 2};
  const int32_t n = S32(ctx.r4.u64);
  if (n < 1 || n > 10) return __imp__sub_820D38C0(ctx, base);
  Ret(ctx, kTiers[n - 1]);
}

void Native_StageObjects_SetLoaders(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 8, 0);
  Store32(base, self + 4, 0x820D39E8);     // the model loader (INGAME\%07d.XXM)
  Store32(base, self + 0xC, 0x820D3A70);   // the animation loader (INGAME\%07d.anm)
  Store32(base, self + 0x10, 0);
  Store32(base, self + 0x14, 0x820D3AE8);
  Store32(base, self + 0x18, 0x823A73A8);  // EmptyFunction
  Store32(base, self + 0x8C, 0x820D3A50);
  Store32(base, self + 0x90, 0x820D3AC8);
}
void Native_StageObjects_Instance(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, kManager)); }
void Native_StageObjects_IsLoading(PPCContext& ctx, u8* base) { Ret(ctx, (Load32(base, ctx.r3.u32 + 0x88) & 0xF) != 0); }
void Native_StageObjects_Construct(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store32(base, self + 0x20, 0);
  Store32(base, self, 0x820016F0);
  for (uint32_t at : {0x1Cu, 0x28u, 0x2Cu, 0x88u, 0x24u}) Store32(base, self + at, 0);
  Store32(base, kManager, self);
}
void Native_StageObjects_Stage(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r3.u32 + 0x28)); }
void Native_StageObjects_Camera(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r3.u32 + 0x2C)); }

// fctiwz: toward zero; NaN and too small give INT_MIN, too large INT_MAX.
uint32_t ToIntTowardZero(double v) {
  if (std::isnan(v) || v < double(INT_MIN)) return uint32_t(INT_MIN);
  if (v >= double(INT_MAX)) return uint32_t(INT_MAX);
  return uint32_t(int32_t(v));
}
// (rect, a, b, x f1, y f2): +4/+8 (or +C/+10) a and b, +14/+18 (or +1C/+20) x and y scaled.
void SetRect(PPCContext& ctx, u8* base, uint32_t ints, uint32_t sizes) {
  const uint32_t self = ctx.r3.u32;
  const double scale = LoadF32(base, Load32(base, kDisplay) + 4), k = LoadF32(base, kRectScale);
  Store32(base, self + ints, ctx.r4.u32);
  Store32(base, self + ints + 4, ctx.r5.u32);
  const float x = float(double(float(scale * ctx.f1.f64)) * k);
  const float y = float(double(float(scale * ctx.f2.f64)) * k);
  Store32(base, self + sizes, ToIntTowardZero(x));
  Store32(base, self + sizes + 4, ToIntTowardZero(y));
}
void Native_ScreenRect_SetFrom(PPCContext& ctx, u8* base) { SetRect(ctx, base, 4, 0x14); }
void Native_ScreenRect_SetTo(PPCContext& ctx, u8* base) { SetRect(ctx, base, 0xC, 0x1C); }

void Native_Motions_At(PPCContext& ctx, u8* base) {
  const int32_t i = S32(ctx.r4.u64);
  const uint32_t self = ctx.r3.u32;
  Ret(ctx, i >= 0 && i < LoadS32(base, self + 0x18) ? Load32(base, self + 0x1C) + uint32_t(i) * 8 : 0);
}
// Thunks from an interface pointer to the object (its offset is the word before it).
void Native_MotionTable_RecordId(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = ctx.r3.u32 - Load32(base, ctx.r3.u32 - 4);
  sub_820C38A8(ctx, base);
}
void Native_MotionTable_FindById(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = uint32_t(ctx.r3.u32 - Load32(base, ctx.r3.u32 - 4) - 0x14);
  sub_820CB930(ctx, base);
}
void Native_MotionTable_Count(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r4.u32 + 0x14)); }
void Native_MotionTable_FindByIndex(PPCContext& ctx, u8* base) {
  ctx.r3.u64 = uint32_t(ctx.r3.u32 - 0xBC0);
  sub_820C0088(ctx, base);
}
void Native_MotionTable_CountThunk(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r4.u32 + 0x14)); }
void Native_MotionPlayer_SetVtable(PPCContext& ctx, u8* base) { Store32(base, ctx.r3.u32, 0x82001798); }
void Native_MotionPlayer_Stop(PPCContext& ctx, u8* base) {
  Store32(base, ctx.r3.u32 + 8, 2);
  Store32(base, ctx.r3.u32 + 0x14, 0);
}

// --- Campaign updates on the roster and the nations ---------------------------------------------

constexpr uint32_t kGlobalManager = 0x825E16E0;  // GlobalManager_Get returns it
constexpr uint32_t kRandomState = 0x825E2360;    // the game's random numbers (Weights_PickRandom)
constexpr int32_t kNations = 10;
constexpr uint8_t kFreeNation = 13, kWandering = 14, kPlayerNation = 12;
uint32_t Tables(const u8* base) { return Load32(base, kGlobalManager + 0xC0); }
uint32_t ProgressBlock(const u8* base) { return Load32(base, kGlobalManager + 0xC4); }
uint32_t TheRoster(const u8* base) { return Load32(base, kGlobalManager + 0xAC); }
uint8_t NationOf(const u8* base, uint32_t entry) { return Load8(base, Load32(base, entry) + 1) & 0x7F; }
uint32_t CallFn(PPCContext& ctx, u8* base, uint32_t fn, uint64_t r3, uint64_t r4 = 0) {
  return uint32_t(Call(rex::ppc::ResolveFunction(fn), ctx, base, r3, r4));
}
// The army flag of nation index i (0..9): set once the nation is defeated.
bool ArmyDefeated(PPCContext& ctx, u8* base, int32_t i) {
  return Call(G(820C8DF0), ctx, base, Tables(base), uint64_t(int64_t(i))) != 0;
}

// Roster_ResetAll(roster): CharStatus_Reset and CharStatus_BuildSkills on every entry (all of
// them, the count at V+C, not only the generals).
void Native_Roster_ResetAll(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t first = Entries(base, self);
  const uint32_t end = Load32(base, VirtualBase(base, self) + 0xC) * kEntry + first;
  for (uint32_t e = first; e != end; e += kEntry) {
    Call(G(820D1338), ctx, base, e);  // CharStatus_Reset
    Call(G(820D27D0), ctx, base, e);  // CharStatus_BuildSkills
  }
}

// Roster_ReleaseDefeatedNations(roster): the characters of a defeated nation become wandering (14)
// if they are in some army's list, free (13) otherwise.
void Native_Roster_ReleaseDefeatedNations(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t tables = Tables(base);
  const uint32_t first = Entries(base, self);
  const uint32_t end = Load32(base, self + 0x10) * kEntry + first;
  for (uint32_t e = first; e != end; e += kEntry) {
    if (Call(G(820C8E28), ctx, base, tables, NationOf(base, e)) == 0) continue;  // Game_ArmyFlagOfNation
    const bool in_army = Call(G(820D1A70), ctx, base, e) != 0;                  // CharStatus_IsInAnyArmy
    Call(G(820D1758), ctx, base, e, in_army ? kWandering : kFreeNation);         // CharStatus_SetNation
  }
}

// Roster_AssignWanderers(roster): each nation still in the war has room for its legion's size
// (legion record byte 1) less the characters it has; each wandering character in some army goes
// to a random one of its armies with room; the ones left become free (13).
void Native_Roster_AssignWanderers(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame f(ctx, base, 0xF0);
  const uint32_t tables = Tables(base);
  const uint32_t count = f.At(0x50), room = f.At(0x60), weights = f.At(0x90);
  for (int32_t i = 0; i < kNations; ++i) Store32(base, room + uint32_t(i) * 4, 0);
  for (int32_t i = 0; i < kNations; ++i) {
    if (ArmyDefeated(ctx, base, i)) continue;
    const uint32_t legion = uint32_t(Call(G(820C9CB8), ctx, base, tables, uint64_t(i)));  // Tables_LegionAt
    if (legion == 0) continue;
    Store32(base, count, 0);
    Call(G(820D32A8), ctx, base, self, uint64_t(int64_t(int8_t(Load8(base, legion)))), count, 0);  // Roster_ListNationIds
    Store32(base, room + uint32_t(i) * 4, uint32_t(int8_t(Load8(base, legion + 1)) - LoadS32(base, count)));
  }
  const uint32_t first = Entries(base, self);
  const uint32_t end = Load32(base, self + 0x10) * kEntry + first;
  for (uint32_t e = first; e != end; e += kEntry) {
    if (NationOf(base, e) == kWandering && Call(G(820D1A70), ctx, base, e) != 0) {
      for (int32_t i = 0; i < kNations; ++i) Store32(base, weights + uint32_t(i) * 4, 0);
      for (int32_t i = 0; i < kNations; ++i) {
        if (ArmyDefeated(ctx, base, i) || LoadS32(base, room + uint32_t(i) * 4) <= 0) continue;
        if (Call(G(820D1A88), ctx, base, e, uint64_t(i + 1)) != 0) Store32(base, weights + uint32_t(i) * 4, 1);  // CharStatus_IsInArmyOf
      }
      const int32_t pick = S32(Call(G(82174778), ctx, base, kNations, 4, weights));  // Weights_PickRandom
      if (pick >= 0) {
        Call(G(820D1758), ctx, base, e, uint8_t(pick + 1));
        const uint32_t at = room + uint32_t(pick) * 4;
        Store32(base, at, Load32(base, at) - 1);
      }
    }
    if (NationOf(base, e) == kWandering) Call(G(820D1758), ctx, base, e, kFreeNation);
  }
}

// Roster_ApplyLevelUps(roster, level-up table, skip the player's): for each 0x2C-byte row the
// character with the row's id (the roster's FindById) gets CharStatus_ApplyLevelUp and loses the
// "left the player's army" bit (nation bit 7); with the flag, the player's characters are left.
void Native_Roster_ApplyLevelUps(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, table = ctx.r4.u32, skip_player = ctx.r5.u32;
  Frame f(ctx, base, 0x80);
  const uint32_t rows = VirtualBase(base, table);
  const uint32_t first = Load32(base, rows + 0x10);
  const uint32_t end = Load32(base, rows + 0xC) * 0x2C + first;
  for (uint32_t row = first; row != end; row += 0x2C) {
    const uint32_t ids = VirtualBase(base, self) + 4;  // the id object: virtual FindById is slot 1
    const uint32_t e = CallFn(ctx, base, Load32(base, Load32(base, ids) + 4), ids, Load32(base, row));
    if (e == 0 || (skip_player != 0 && NationOf(base, e) == kPlayerNation)) continue;
    Call(G(820D2EC0), ctx, base, e, row);  // CharStatus_ApplyLevelUp
    const uint32_t record = Load32(base, e);
    Store8(base, record + 1, Load8(base, record + 1) & 0x7F);
  }
}

// Nations_ListNeighbours(out): nations are neighbours when they own neighbouring domains (each
// domain record has five neighbour numbers at +2..+6, 0 for none; the owner of domain i is the
// progress block's byte +70+i, 1-based). out has a 10-word row per nation: the count, then the
// 1-based numbers of its neighbours; a defeated nation's row is empty. (Owners are not checked:
// an owner of 0 would mark outside the matrix on the stack, as in the original.)
void Native_Nations_ListNeighbours(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32;
  Frame f(ctx, base, 0x220);
  const uint32_t matrix = f.At(0x50);  // 10 x 10 words
  std::memset(base + matrix, 0, 0x190);
  const uint32_t tables = Tables(base), progress = ProgressBlock(base);
  Call(G(820C9D58), ctx, base, tables);  // Tables_DomainRecords (result unused)
  auto owner = [&](int32_t domain) {      // 0-based nation index
    return int32_t(int8_t(Load8(base, uint32_t(Call(G(820CAA90), ctx, base, progress, uint64_t(int64_t(domain))))))) - 1;
  };
  for (int32_t d = 0; d < kNations; ++d) {
    const uint32_t domain = uint32_t(Call(G(820C9D90), ctx, base, tables, uint64_t(d)));  // Tables_DomainAt
    const int32_t a = owner(d);
    for (uint32_t k = 0; k < 5; ++k) {
      const int32_t next = int8_t(Load8(base, domain + 2 + k));
      if (next == 0) continue;
      const int32_t b = owner(next - 1);
      if (a == b) continue;
      Store32(base, matrix + uint32_t(a * 10 + b) * 4, 1);
      Store32(base, matrix + uint32_t(b * 10 + a) * 4, 1);
    }
  }
  for (int32_t n = 0; n < kNations; ++n) {
    const uint32_t row = out + uint32_t(n) * 0x28;
    Store32(base, row, 0);
    if (Call(G(820CAD88), ctx, base, progress, uint64_t(n)) != 0) continue;  // Progress_ArmyFlag
    for (int32_t m = 0; m < kNations; ++m) {
      if (Load32(base, matrix + uint32_t(n * 10 + m) * 4) == 0) continue;
      Store32(base, row + (Load32(base, row) + 1) * 4, uint32_t(m + 1));
      Store32(base, row, Load32(base, row) + 1);
    }
  }
}

// Nation_Conquer(out, winner, loser): the loser's army flag is set and its domains go to the
// winner; then the neighbour lists into out and Roster_UpdateNations.
void Native_Nation_Conquer(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32;
  const int32_t winner = S32(ctx.r4.u64), loser = S32(ctx.r5.u64);
  Frame f(ctx, base, 0x80);
  const uint32_t progress = ProgressBlock(base);
  Call(G(820CADB0), ctx, base, progress, uint64_t(int64_t(loser - 1)), 1);  // Progress_SetArmyFlag
  for (int32_t d = 0; d < kNations; ++d) {
    if (int8_t(Call(G(820CAF28), ctx, base, progress, uint64_t(d))) != loser) continue;  // Progress_Byte70
    Call(G(820CAF50), ctx, base, progress, uint64_t(d), uint64_t(int64_t(int8_t(winner))));  // Progress_SetByte70
  }
  Call(G(820D36C0), ctx, base, out);  // Nations_ListNeighbours
  Call(G(820D44F8), ctx, base, 0);    // Roster_UpdateNations
}

// Nation_ScaleByArmyValues(this, nation, value): for nations 1..11,
// int((ArmyValueB + ArmyValueA + k1) * value * k2) in floats, toward zero; otherwise the value.
void Native_Nation_ScaleByArmyValues(PPCContext& ctx, u8* base) {
  const int32_t nation = S32(ctx.r4.u64), value = S32(ctx.r5.u64);
  if (nation < 1 || nation > 11) return Ret(ctx, uint32_t(value));
  Frame f(ctx, base, 0x80);
  const uint32_t progress = ProgressBlock(base);
  const double a = double(float(int16_t(Call(G(820CADE0), ctx, base, progress, uint64_t(nation - 1)))));  // Progress_ArmyValueA
  const double b = double(float(int16_t(Call(G(820CAE58), ctx, base, progress, uint64_t(nation - 1)))));  // Progress_ArmyValueB
  const double k1 = LoadF32(base, 0x82001698), k2 = LoadF32(base, 0x82001694);
  double v = double(float(b + a));
  v = double(float(v + k1));
  v = double(float(v * double(float(value))));
  v = double(float(v * k2));
  Ret(ctx, ToIntTowardZero(v));
}

// --- Motion set files ----------------------------------------------------------------------------

// MotionSetXml_ReadEntry(node, cursors): one child of a motion set's XML. cursors +0 points at the
// next motion entry, +4 at the next key entry (8 bytes each). L"Motion": L"Start" and L"End"
// frames times k (82001750) as floats; L"Key": L"ID" and L"Frame" times k. Returns what the last
// call returned (the walker that calls it looks at it).
void Native_MotionSetXml_ReadEntry(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32, cursors = ctx.r4.u32;
  Frame f(ctx, base, 0x90);
  const double k = LoadF32(base, 0x82001750);
  auto frames = [&](uint32_t at) { return double(float(double(float(double(LoadS32(base, at)))) * k)); };
  uint32_t name = uint32_t(Call(G(82123970), ctx, base, node));  // SkillXml_Name
  uint32_t r = uint32_t(Call(G(8220A690), ctx, base, 0x82001760, name));  // L"Motion"
  if (r == 0) {
    Store32(base, f.At(0x50), 0);
    Call(G(82123A88), ctx, base, node, 0x82001754, f.At(0x50));  // L"Start"
    StoreF32(base, Load32(base, cursors), float(frames(f.At(0x50))));
    Store32(base, f.At(0x54), 0);
    r = uint32_t(Call(G(82123A88), ctx, base, node, 0x82001748, f.At(0x54)));  // L"End"
    const uint32_t motion = Load32(base, cursors);
    StoreF32(base, motion + 4, float(frames(f.At(0x54))));
    Store32(base, cursors, motion + 8);
    return Ret(ctx, r);
  }
  name = uint32_t(Call(G(82123970), ctx, base, node));
  r = uint32_t(Call(G(8220A690), ctx, base, 0x82001740, name));  // L"Key"
  if (r != 0) return Ret(ctx, r);
  Call(G(82123A88), ctx, base, node, 0x82000F18, Load32(base, cursors + 4));  // L"ID" into the entry
  Store32(base, f.At(0x54), 0);
  r = uint32_t(Call(G(82123A88), ctx, base, node, 0x82001734, f.At(0x54)));  // L"Frame"
  const uint32_t key = Load32(base, cursors + 4);
  StoreF32(base, key + 4, float(frames(f.At(0x54))));
  Store32(base, cursors + 4, key + 8);
  Ret(ctx, r);
}

// --- Check ----------------------------------------------------------------------------------------

enum class Result { Int, Void };
enum class Output { None, Roster, List, Manager, ManagerAndInstance, Rect, Word0, Player, Campaign, Conquest, Neighbours, MotionCursors };
using NativeFn = void (*)(PPCContext&, u8*);
using GuestFn = void (*)(PPCContext& __restrict, u8*);
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_STAGE(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/stageobj_sites.h"
};
#undef SF3_STAGE
#define SF3_STAGE(name, symbol, result, output) kStage_##name,
enum FunctionIndex {
#include "sites/retail/stageobj_sites.h"
};
#undef SF3_STAGE

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_STAGEOBJ");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 stageobj] roster, stage objects and motions: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_STAGEOBJ=check)"
                                    : "recompiled originals (SF3_NATIVE_STAGEOBJ=off)");
    return m;
  }();
  return mode;
}
enum class Side { kNone, kOriginal, kNative };
thread_local Side t_side = Side::kNone;

struct Range {
  uint32_t at, size;
};
std::atomic<uint32_t> g_calls[std::size(kFunctions)];
std::atomic<int> g_cases{0}, g_failures{0};

void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 stageobj] {} differs: {}", name, what);
}

void Compare(const Function& f, PPCContext& ctx, u8* base, std::vector<Range> ranges) {
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000 || r.size == 0; });
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  f.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const uint32_t sp = ctx.r1.u32;
  for (const Range& r : ranges) native.insert(native.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data() + before.size();
  for (auto r = ranges.rbegin(); r != ranges.rend(); ++r) {
    from -= r->size;
    std::memcpy(base + r->at, from, r->size);
  }
  ctx = args;
  t_side = Side::kOriginal;
  f.original(ctx, base);
  t_side = Side::kNone;
  ++g_cases;
  if (f.result == Result::Int && ctx.r3.u32 != n3)
    Fail(f.name, std::format("r3 is {:08X}, native {:08X} (args {:08X} {:08X} {:08X} {:08X})", ctx.r3.u32, n3,
                             args.r3.u32, args.r4.u32, args.r5.u32, args.r6.u32));
  if (sp != args.r1.u32) Fail(f.name, "the stack pointer moved");
  const u8* expected = native.data();
  for (const Range& r : ranges) {
    for (uint32_t i = 0; i < r.size; ++i) {
      if (base[r.at + i] == expected[i]) continue;
      Fail(f.name, std::format("memory at {:08X}+{:X} is {:02X}, native {:02X}", r.at, i, base[r.at + i], expected[i]));
      return;
    }
    expected += r.size;
  }
}

// What the campaign updates can write: the progress block (character records, army flags, domain
// owners, item counts), the inventory's item counts that CharStatus_SetNation changes, the
// roster's entries and the random numbers.
std::vector<Range> CampaignRanges(const u8* base, uint32_t roster) {
  const uint32_t v = VirtualBase(base, roster);
  const uint32_t n = std::min(std::max(Load32(base, v + 0xC), Load32(base, roster + 0x10)), 0x200u);
  return {{ProgressBlock(base), 0x6B80},
          {Tables(base) + 0x3834 + 0x14A8, 0x690},
          {Load32(base, v + 0x10), n * kEntry},
          {kRandomState, 0xE4}};
}

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  const uint32_t r3 = ctx.r3.u32;
  switch (f.output) {
    case Output::None: return {};
    case Output::Roster: return {{r3, 0x20}, {VirtualBase(base, r3) + 0xC, 4}};
    case Output::List: {
      const uint32_t room = uint32_t(std::clamp(LoadS32(base, ctx.r5.u32), 0, 0x400));
      return {{ctx.r5.u32, 4}, {ctx.r6.u32, room * 4}};
    }
    case Output::Manager: return {{r3, 0x94}};
    case Output::ManagerAndInstance: return {{r3, 0x94}, {kManager, 4}};
    case Output::Rect: return {{r3, 0x24}};
    case Output::Word0: return {{r3, 4}};
    case Output::Player: return {{r3, 0x18}};
    case Output::Campaign: return CampaignRanges(base, r3);
    case Output::Conquest: {
      std::vector<Range> ranges = CampaignRanges(base, TheRoster(base));
      ranges.push_back({r3, 0x190});
      return ranges;
    }
    case Output::Neighbours: return {{r3, 0x190}};
    case Output::MotionCursors:
      return {{ctx.r4.u32, 8}, {Load32(base, ctx.r4.u32), 8}, {Load32(base, ctx.r4.u32 + 4), 8}};
  }
  return {};
}

struct Rng {
  uint64_t s;
  uint32_t Next() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return uint32_t(s >> 21);
  }
  int32_t Between(int32_t a, int32_t b) { return a + int32_t(Next() % uint32_t(b - a + 1)); }
  bool Chance(int32_t percent) { return Between(0, 99) < percent; }
};

// The functions that only touch their arguments, in a block of their own (the stack 0x100 inside
// its end). The roster gets a virtual base and a table of entries pointing to random statuses.
void SelfTest(PPCContext& ctx, u8* base) {
  constexpr uint32_t kRegion = 0x8000;
  const PPCContext saved = ctx;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  ctx = saved;
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const uint32_t obj = R, vbtable = R + 0x100, statuses = R + 0x200, entries = R + 0x1200, out = R + 0x5000,
                 count = R + 0x5800, data = R + 0x5900, stack = R + kRegion - 0x100;
  const char* seed = std::getenv("SF3_STAGEOBJ_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  const uint32_t saved_manager = Load32(base, kManager);
  const uint32_t display = Load32(base, kDisplay);
  for (int n = 0; n < 2000; ++n) {
    const uint32_t chars = uint32_t(rng.Between(0, 60));
    for (uint32_t i = 0; i < 0x1000; i += 4) Store32(base, statuses + i, rng.Next());
    for (uint32_t i = 0; i < 64; ++i) {
      Store32(base, entries + i * kEntry, statuses + uint32_t(rng.Between(0, 0x3F)) * 0x40);
      Store8(base, statuses + i * 0x40 + 1, uint8_t(rng.Between(0, 5) | (rng.Chance(50) ? 0x80 : 0)));
    }
    for (uint32_t i = 0; i < 0x100; i += 4) Store32(base, data + i, rng.Next());
    const uint32_t vb = uint32_t(rng.Between(0x20, 0x60)) & ~3u;
    Store32(base, obj + 4, vbtable);
    Store32(base, vbtable + 4, vb);
    Store32(base, obj + vb + 0x10, entries);
    Store32(base, obj + 0x10, chars);
    for (const uint32_t index : {kStage_Roster_SetReserve, kStage_Roster_ListNation, kStage_CharStatus_IsNation11To14,
                                 kStage_Nation_TierOf, kStage_StageObjects_SetLoaders, kStage_StageObjects_IsLoading,
                                 kStage_StageObjects_Construct, kStage_StageObjects_Stage, kStage_StageObjects_Camera,
                                 kStage_ScreenRect_SetFrom, kStage_ScreenRect_SetTo, kStage_Motions_At,
                                 kStage_MotionTable_Count, kStage_MotionTable_CountThunk,
                                 kStage_MotionPlayer_SetVtable, kStage_MotionPlayer_Stop}) {
      const Function& f = kFunctions[index];
      PPCContext c = saved;
      c.r1.u64 = stack;
      c.r3.u64 = data;
      c.r4.u64 = data + uint32_t(rng.Between(0, 0x20)) * 4;
      c.r5.u64 = rng.Next();
      c.f1.f64 = double(float(rng.Between(-5000, 5000)) / 7.0f);
      c.f2.f64 = rng.Chance(5) ? NAN : double(float(rng.Between(-5000, 5000)) / 3.0f);
      switch (index) {
        case kStage_Roster_SetReserve:
          c.r3.u64 = obj;
          c.r4.u64 = uint32_t(rng.Between(-3, 40));
          break;
        case kStage_Roster_ListNation:
          c.r3.u64 = obj;
          c.r4.u64 = uint32_t(rng.Between(0, 5));
          c.r5.u64 = count;
          Store32(base, count, uint32_t(rng.Between(-2, 70)));
          c.r6.u64 = rng.Chance(20) ? 0 : out;
          break;
        case kStage_CharStatus_IsNation11To14:
          c.r3.u64 = data;
          Store32(base, data, statuses + uint32_t(rng.Between(0, 0x3F)) * 0x40);
          Store8(base, Load32(base, data) + 9, uint8_t(rng.Between(8, 16)));
          break;
        case kStage_Nation_TierOf: c.r4.u64 = uint32_t(rng.Between(1, 10)); break;
        case kStage_Motions_At:
          Store32(base, data + 0x18, uint32_t(rng.Between(-2, 20)));
          c.r4.u64 = uint32_t(rng.Between(-3, 25));
          break;
        default: break;
      }
      Compare(f, c, base, OutputsOf(f, c, base));
    }
  }
  Store32(base, kManager, saved_manager);
  Store32(base, kDisplay, display);
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 stageobj] self-test: {} cases, {} differ", g_cases.exchange(0), g_failures.load());
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  static std::atomic<bool> tested{false};
  if (!tested.exchange(true)) SelfTest(ctx, base);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 stageobj] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 stageobj] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_STAGE(name, symbol, result, output)                                     \
  REX_HOOK_RAW(symbol) {                                                            \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kStage_##name, ctx, base);             \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 stageobj] first call: " #name);   \
    Native_##name(ctx, base);                                                       \
  }
#define SF3_STAGE_UNREACHED(name, symbol, result, output)                          \
  REX_HOOK_RAW(symbol) {                                                           \
    if (::sf3::Journaling()) [[unlikely]]                                          \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    if (GetMode() == Mode::kCheck) return Checked(kStage_##name, ctx, base);       \
    __imp__##symbol(ctx, base);                                                    \
  }
#include "sites/retail/stageobj_sites.h"

#endif  // SF3_RETAIL
