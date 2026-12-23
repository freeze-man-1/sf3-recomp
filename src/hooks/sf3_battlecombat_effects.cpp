// sf3 - battle effects: units in flight, effect tasks and their lists, native (retail build). The list is
// src/sites/retail/battlecombat_effects_sites.h; hooks and check are in sf3_battlecombat.cpp.
//
// Tasks. Everything that takes time after a hit is a small object with a virtual table:
//   +0 vtable   +4 kind (0 EffectFloat, 1 EffectPull, 2 FxCallback, 3 FxDelayedHit)
//   +8 state (0 ready, 1 running, 2 done)   +C the state asked for (7FFFFFFF: none)
// Its virtual functions: 0 destroy, 2 update (seconds), 3 draw, 4 ask for a state, 5 take on the state
// asked for. Task_Run (820F4988) does 5, then 2 while the task is running.
//
// FxCallback (24 bytes, vtable 82003AD4), a timer:
//   +10 interval   +14 elapsed   +18 repeats   +1C function (task, argument)   +20 argument
// EffectFloat (A0 bytes, vtable 820039E0) throws a unit into the air, EffectPull (vtable 82003A98)
// drags it along the ground. They differ only in motions and in the list their collisions go to:
//   +10 unit   +20 the way to go (x, y, z)   +30 damage of a collision (integer)   +40 where it starts
//   +50 where it ends after a collision   +70 the direction to face   +80 seconds the way takes
//   +84 seconds gone   +8C hits of the collision test   +90 phase   +94 next phase (0: stay)
//   +98 an FxCallback   +9C a block of 10 bytes
//   Phases: 1 begin, 2 on the way, 3 landing, 4 waiting for the landing motion, 5 moving to the middle
//   of the tile while that motion plays.
// Hit list (14 bytes, one for all floats at [825E20FC], one for all pulls at [825E2100]):
//   +8 entries of 14 bytes (+C a count, +10 the object struck)   +C number of entries
// FxGroup (34 bytes, vtable 82003A6C), a task made of tasks:
//   +10 list of its tasks: +1C the first node (node: +0 next, +8 task), +2C their number
//   Its virtual functions 6 to 9 pass update, draw, request and apply on; 10 makes a state of theirs.
//
// Containers (the game's AGSTL.h). An array has +8 elements, +10 count; a pool is an array with
// +C count and at +14 a list of the elements that are free.
//
// FxTasks (124 bytes) holds pools of ten: +0 floats, +38 pulls, +70 callbacks, +A8 delayed hits,
// +E0 groups. +118 is the group that waits, +11C the one that runs (0: none), +120 a flag that keeps
// the battle from being updated when the last group ends.
//
// BattleFx, [[825E1FC4]+34]:
//   +30, +40, +50 the camera's offset, its target's offset and a number, from BATTLE\Camera.xml
//   +78 pointers to the hits while they are sorted, +E0 their number   +E4 the FxTasks
//   +210 queued hits of 50 bytes (a hit, +40 the target), +A30 their number, +A34 queueing is on
// Hit (40 bytes): +0 flags (bit 31 it hits, bit 28 a second hit follows)   +4 damage of a collision
//   +10 direction   +20 reaction (0 normal, 1, 2, 3 thrown, 4 pulled)   +22 how many tiles
//
// Units and map objects share their start: +10 position, +30 flags (bit 27: thrown or pulled),
// +40 kind (1 unit, 2 map object), +48 model, +54 its list of colour effects, +70 the motion player of
// a unit (its first word is the motion, +4 the state), +74 the kind of a map object (2 explodes).
//
// leafgen: calls only.

#ifdef SF3_RETAIL

#include <cstdint>

#include "sf3_trace.h"

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_820C0038)  // GlobalManager_Get
SF3_GUEST(sub_820D7188)  // adds a colour effect to a list (list, effect)
SF3_GUEST(sub_820D7268)  // sets up a colour effect (effect, kind, the model's colour)
SF3_GUEST(sub_820D7420)  // takes a list of colour effects (pools)
SF3_GUEST(sub_820D7460)  // takes a colour effect (pools)
SF3_GUEST(sub_820D88F0)  // puts an element at a list's start (list, address of it)
SF3_GUEST(sub_820D89C0)  // empties a list
SF3_GUEST(sub_820D8B50)  // takes an element from a pool
SF3_GUEST(sub_820F2530)  // Terrain_TileToWorld
SF3_GUEST(sub_820F2DE8)  // Terrain_WorldToTileFloor
SF3_GUEST(sub_820F4988)  // Task_Run (task, seconds)
SF3_GUEST(sub_820FAC08)  // moves a matrix by a vector (matrix, vector, mode as in Matrix_Combine)
SF3_GUEST(sub_82114470)  // Battle_IsAllyOfActor
SF3_GUEST(sub_82114750)  // TurnOrder_Refresh
SF3_GUEST(sub_821172E8)  // BattleAttack_CollisionDamage
SF3_GUEST(sub_82117F00)  // Battle_CheckAllDefeated
SF3_GUEST(sub_82118C70)  // Knockback_Launch: EffectFloat's phase 1
SF3_GUEST(sub_82118CF0)  // Knockback_Land: ends an EffectFloat
SF3_GUEST(sub_82118D88)  // HitList_Reserve
SF3_GUEST(sub_82118E48)  // EffectFloat_Fly
SF3_GUEST(sub_821188F8)  // DelayedHit_Construct
SF3_GUEST(sub_821190E8)  // EffectFloat_Land
SF3_GUEST(sub_82119300)  // EffectFloat_Construct
SF3_GUEST(sub_82119530)  // FxTasks_IsMoving
SF3_GUEST(sub_821198B8)  // FxTasks_WaitUnit
SF3_GUEST(sub_82119928)  // FxTasks_AddFloat
SF3_GUEST(sub_82119990)  // FxTasks_AddPull
SF3_GUEST(sub_82119A00)  // FxTasks_AddDelayedHit
SF3_GUEST(sub_82119A48)  // FxTasks_AddExplode
SF3_GUEST(sub_82119AD8)  // BattleFx_FlushCamera
SF3_GUEST(sub_82119B38)  // BattleUnit_PlayMotionUnless15
SF3_GUEST(sub_82119B70)  // Matrix_InverseByValue
SF3_GUEST(sub_82119D90)  // Matrix_Inverse
SF3_GUEST(sub_82119E10)  // Matrix_Combine
SF3_GUEST(sub_8211A118)  // BattleFx_AttackCamera
SF3_GUEST(sub_8211A400)  // BattleFx_Launch
SF3_GUEST(sub_8211A540)  // BattleFx_HitReaction
SF3_GUEST(sub_8211A660)  // BattleFx_FaceAttacker
SF3_GUEST(sub_8211A7C0)  // BattleFx_ApplyHit
SF3_GUEST(sub_8211AAA8)  // EffectArray_Clear
SF3_GUEST(sub_8211AB38)  // FxCallbackArray_Clear
SF3_GUEST(sub_8211ABC8)  // FxDelayedHitArray_Clear
SF3_GUEST(sub_8211AC58)  // FxGroupArray_Clear
SF3_GUEST(sub_8211ACE8)  // EffectFloatArray_Resize
SF3_GUEST(sub_8211AD68)  // EffectPullArray_Resize
SF3_GUEST(sub_8211ADE8)  // FxCallbackArray_Resize
SF3_GUEST(sub_8211AE68)  // FxDelayedHitArray_Resize
SF3_GUEST(sub_8211B358)  // FxTasks_Release
SF3_GUEST(sub_8211B3B8)  // EffectFloatPool_Init
SF3_GUEST(sub_8211B428)  // EffectPullPool_Init
SF3_GUEST(sub_8211B498)  // FxCallbackPool_Init
SF3_GUEST(sub_8211B508)  // FxDelayedHitPool_Init
SF3_GUEST(sub_8211B690)  // EffectFloatPool_Construct
SF3_GUEST(sub_8211B710)  // EffectPullPool_Construct
SF3_GUEST(sub_8211B790)  // FxCallbackPool_Construct
SF3_GUEST(sub_8211B810)  // FxDelayedHitPool_Construct
SF3_GUEST(sub_8211BB28)  // FxGroupArray_Resize
SF3_GUEST(sub_8211BC10)  // FxGroupPool_Init
SF3_GUEST(sub_8211BC80)  // FxGroupPool_Construct
SF3_GUEST(sub_8211BE58)  // EffectPull_Begin
SF3_GUEST(sub_8211BED0)  // EffectPull_Finish
SF3_GUEST(sub_8211BF88)  // EffectPull_Move
SF3_GUEST(sub_8211C228)  // EffectPull_Settle
SF3_GUEST(sub_8211C440)  // EffectPull_Construct
SF3_GUEST(sub_8211C608)  // FxCallback_Construct
SF3_GUEST(sub_8211CD68)  // moves a unit or map object to a position
SF3_GUEST(sub_8211CFA8)  // turns a unit or map object to a direction
SF3_GUEST(sub_8211F410)  // BattleUnit_AttackType: the address of the type
SF3_GUEST(sub_82120CA8)  // how far a motion is, 0 to 1 (motion player)
SF3_GUEST(sub_82120EE8)  // Motion_SetKind
SF3_GUEST(sub_82120EF0)  // Motion_Reset
SF3_GUEST(sub_82121E38)  // MapObject_SetRequest
SF3_GUEST(sub_821235A0)  // TypedValue_Float
SF3_GUEST(sub_821235F0)  // TypedValue_Floats3
SF3_GUEST(sub_82123970)  // SkillXml_Name
SF3_GUEST(sub_82123978)  // SkillXml_FirstChild
SF3_GUEST(sub_82123980)  // SkillXml_NextChild
SF3_GUEST(sub_82123998)  // SkillXml_Text
SF3_GUEST(sub_821239A0)  // SkillXml_Children
SF3_GUEST(sub_821280B8)  // prepares the collision test (collision world)
SF3_GUEST(sub_821282C8)  // tests a way for collisions (world, object, from, way, position reached, hit list)
SF3_GUEST(sub_821739A8)  // draws a random number: true with this probability
SF3_GUEST(sub_82175A10)  // makes room in a list (list, elements)
SF3_GUEST(sub_8217DDF8)  // a model's colour
SF3_GUEST(sub_822005B8)  // puts an element at a list's end (list, address of it)
SF3_GUEST(sub_82209E00)  // sprintf
SF3_GUEST(sub_8220A690)  // wcscmp
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_8220AE40)  // qsort
#undef SF3_GUEST

namespace sf3::combat {

using namespace sf3::traced;

namespace {

// The game's objects, by address.
constexpr uint32_t kObjects = 0x825E1FC4;  // the battle's objects: +C the battle ...
constexpr uint32_t kObjBattle = 0xC, kObjTerrain = 0x10, kObjFx = 0x34, kObjCollision = 0x38;
constexpr uint32_t kAllocator = 0x825C8DB0;  // two functions: allocate (size, 0, file, line), free
constexpr uint32_t kFloatHits = 0x825E20FC, kPullHits = 0x825E2100;

// Any task.
constexpr uint32_t kKind = 4, kState = 8, kRequest = 0xC;
constexpr uint32_t kNoRequest = 0x7FFFFFFF;
enum TaskKind : uint32_t { kFloat = 0, kPull = 1 };
enum TaskState : int32_t { kReady = 0, kRunning = 1, kDone = 2 };
enum TaskSlot : uint32_t {
  kSlotDestroy = 0,
  kSlotUpdate = 2,
  kSlotDraw = 3,
  kSlotRequest = 4,
  kSlotApply = 5,
  kSlotChildrenState = 10,  // groups only
};
constexpr uint32_t kFloatSize = 0xA0, kCallbackSize = 0x24, kDelayedHitSize = 0x3C, kGroupSize = 0x34;

// EffectFloat and EffectPull.
constexpr uint32_t kTaskUnit = 0x10, kWay = 0x20, kDamage = 0x30, kStart = 0x40, kEnd = 0x50, kFacing = 0x70;
constexpr uint32_t kDuration = 0x80, kElapsed = 0x84, kHitCount = 0x8C, kPhase = 0x90, kNextPhase = 0x94;
constexpr uint32_t kTimer = 0x98, kBlock = 0x9C;
enum Phase : uint32_t { kBegin = 1, kMove = 2, kLand = 3, kWaitMotion = 4, kSettle = 5, kFinish = 6 };

// FxGroup, and the nodes of a list.
constexpr uint32_t kChildList = 0x10, kFirstChild = 0x1C, kChildCount = 0x2C;
constexpr uint32_t kNext = 0, kNodeTask = 8;

// Arrays and pools.
constexpr uint32_t kElements = 8, kPoolCount = 0xC, kCount = 0x10, kFreeList = 0x14;

// FxTasks.
constexpr uint32_t kFloats = 0, kPulls = 0x38, kCallbacks = 0x70, kDelayedHits = 0xA8, kGroups = 0xE0;
constexpr uint32_t kPending = 0x118, kActive = 0x11C, kNoBattleUpdate = 0x120;
constexpr int32_t kPoolSize = 10;

// BattleFx and its hits.
constexpr uint32_t kCameraEye = 0x30, kCameraAt = 0x40, kCameraNumber = 0x50, kSorted = 0x78, kSortedCount = 0xE0;
constexpr uint32_t kTasks = 0xE4, kQueue = 0x210, kQueueCount = 0xA30, kQueueing = 0xA34;
constexpr uint32_t kQueuedSize = 0x50, kQueuedTarget = 0x40;
constexpr uint32_t kHitDamage = 4, kHitDirection = 0x10, kHitReaction = 0x20, kHitTiles = 0x22;
constexpr uint32_t kHits = 0x80000000, kSecondHit = 0x10000000;

// Units and map objects.
constexpr uint32_t kPosition = 0x10, kFlags = 0x30, kObjectKind = 0x40, kModel = 0x48, kColorFx = 0x54;
constexpr uint32_t kMotion = 0x70, kMotionState = 0x74, kMapObjectKind = 0x74;
constexpr uint32_t kThrown = 0x08000000;
constexpr int32_t kUnit = 1, kMapObject = 2, kExplodes = 2;
constexpr int32_t kMotionThrown = 15;

struct Vec3 {
  float x, y, z;
};
Vec3 LoadVec3(const u8* base, uint32_t a) { return {LoadF32(base, a), LoadF32(base, a + 4), LoadF32(base, a + 8)}; }
void StoreVec3(u8* base, uint32_t a, const Vec3& v) {
  StoreF32(base, a, v.x);
  StoreF32(base, a + 4, v.y);
  StoreF32(base, a + 8, v.z);
}
Vec3 operator+(const Vec3& a, const Vec3& b) { return {a.x + b.x, a.y + b.y, a.z + b.z}; }
Vec3 operator-(const Vec3& a, const Vec3& b) { return {a.x - b.x, a.y - b.y, a.z - b.z}; }
Vec3 operator*(const Vec3& a, float f) { return {a.x * f, a.y * f, a.z * f}; }

struct Vec4 {
  float v[4];
};
Vec4 LoadVec4(const u8* base, uint32_t a) {
  a = Aligned(a);
  return {{LoadF32(base, a), LoadF32(base, a + 4), LoadF32(base, a + 8), LoadF32(base, a + 12)}};
}
void StoreVec4(u8* base, uint32_t a, const Vec4& v) {
  a = Aligned(a);
  for (uint32_t i = 0; i < 4; ++i) StoreF32(base, a + i * 4, v.v[i]);
}
Vec4 operator+(const Vec4& a, const Vec4& b) {
  return {{a.v[0] + b.v[0], a.v[1] + b.v[1], a.v[2] + b.v[2], a.v[3] + b.v[3]}};
}
Vec4 operator-(const Vec4& a, const Vec4& b) {
  return {{a.v[0] - b.v[0], a.v[1] - b.v[1], a.v[2] - b.v[2], a.v[3] - b.v[3]}};
}
Vec4 operator*(const Vec4& a, float f) { return {{a.v[0] * f, a.v[1] * f, a.v[2] * f, a.v[3] * f}}; }

// The vector unit, unlike the scalar one, takes the tiniest numbers (denormals) as 0 when told to.
class VectorMath {
 public:
  explicit VectorMath(PPCContext& ctx) : ctx_(ctx) { ctx.fpscr.SetFlushMode(ctx.vscr.nj); }
  ~VectorMath() { ctx_.fpscr.DisableFlushMode(); }
  VectorMath(const VectorMath&) = delete;
  VectorMath& operator=(const VectorMath&) = delete;

 private:
  PPCContext& ctx_;
};

uint32_t Objects(const u8* base, uint32_t field) { return Load32(base, Load32(base, kObjects) + field); }
uint32_t Allocate(PPCContext& ctx, u8* base, uint32_t size, uint32_t file, uint32_t line) {
  return CallPtr(Load32(base, kAllocator), ctx, base, size, 0, file, line);
}
void Free(PPCContext& ctx, u8* base, uint32_t block) { CallPtr(Load32(base, kAllocator + 4), ctx, base, block); }
void Request(PPCContext& ctx, u8* base, uint32_t task, TaskState state) {
  CallVirtual(task, kSlotRequest, ctx, base, int32_t(state));
}
void ClearThrown(u8* base, uint32_t unit) { Store32(base, unit + kFlags, Load32(base, unit + kFlags) & ~kThrown); }
}  // namespace

// ---- Tasks ----

// (task, seconds): whether the interval is over; an interval of 0 always is.
void Native_FxCallback_Tick(PPCContext& ctx, u8* base) {
  constexpr uint32_t kInterval = 0x10, kTickElapsed = 0x14;
  const uint32_t task = ctx.r3.u32;
  float seconds = float(ctx.f1.f64);
  const float interval = LoadF32(base, task + kInterval);
  if (interval == 0.0f) return Ret(ctx, 1);
  if (seconds > interval) seconds = interval;
  const float elapsed = LoadF32(base, task + kTickElapsed) + seconds;
  StoreF32(base, task + kTickElapsed, elapsed);
  if (elapsed < interval) return Ret(ctx, 0);
  StoreF32(base, task + kTickElapsed, elapsed - interval);
  Ret(ctx, 1);
}

// (group): running if one of its tasks is, else done if all are (or there is none), else ready.
void Native_FxGroup_ChildrenState(PPCContext& ctx, u8* base) {
  bool running = false, done = true;
  for (uint32_t node = Load32(base, ctx.r3.u32 + kFirstChild); node != 0; node = Load32(base, node + kNext)) {
    const int32_t state = LoadS32(base, Load32(base, node + kNodeTask) + kState);
    running |= state == kRunning;
    done &= state == kDone;
  }
  Ret(ctx, running ? kRunning : done ? kDone : kReady);
}

// (group, seconds): updates its running tasks.
void Native_FxGroup_UpdateChildren(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  const float seconds = float(ctx.f1.f64);
  Frame f(ctx, base, 0x70);
  for (uint32_t node = Load32(base, group + kFirstChild); node != 0; node = Load32(base, node + kNext)) {
    const uint32_t task = Load32(base, node + kNodeTask);
    if (LoadS32(base, task + kState) == kRunning) CallVirtual(task, kSlotUpdate, ctx, base, seconds);
  }
}

// (group): draws its running tasks.
void Native_FxGroup_DrawChildren(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  for (uint32_t node = Load32(base, group + kFirstChild); node != 0; node = Load32(base, node + kNext)) {
    const uint32_t task = Load32(base, node + kNodeTask);
    if (LoadS32(base, task + kState) == kRunning) CallVirtual(task, kSlotDraw, ctx, base);
  }
}

// (group, state): asks all its tasks for the state, and itself.
void Native_FxGroup_RequestChildren(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32, state = ctx.r4.u32;
  Frame f(ctx, base, 0x70);
  const uint32_t first = Load32(base, group + kFirstChild);
  Store32(base, group + kRequest, state);
  for (uint32_t node = first; node != 0; node = Load32(base, node + kNext))
    CallVirtual(Load32(base, node + kNodeTask), kSlotRequest, ctx, base, state);
  Ret(ctx, 1);
}

// (group): its tasks take on the states asked for; returns whether that changed the group's own.
void Native_FxGroup_ApplyChildren(PPCContext& ctx, u8* base) {
  const uint32_t group = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  bool changed = false;
  for (uint32_t node = Load32(base, group + kFirstChild); node != 0; node = Load32(base, node + kNext))
    changed |= CallVirtual(Load32(base, node + kNodeTask), kSlotApply, ctx, base) != 0;
  if (!changed) return Ret(ctx, 0);
  const uint32_t state = Load32(base, group + kChildCount) == 0 ? Load32(base, group + kState)
                                                                 : CallVirtual(group, kSlotChildrenState, ctx, base);
  if (Load32(base, group + kState) == state) return Ret(ctx, 0);
  Store32(base, group + kState, state);
  Ret(ctx, 1);
}

// ---- Arrays and pools of tasks ----

namespace {
constexpr uint32_t kArrayFile = 0x820019B8;  // ".\Utility\AGSTL.h"

// (array): destroys the tasks and frees the block.
void ClearArray(PPCContext& ctx, u8* base, uint32_t task_size) {
  const uint32_t array = ctx.r3.u32;
  Frame f(ctx, base, 0x80);
  if (Load32(base, array + kElements) == 0) return;
  for (int32_t i = 0; i < LoadS32(base, array + kCount); ++i)
    CallVirtual(Load32(base, array + kElements) + uint32_t(i) * task_size, kSlotDestroy, ctx, base, 0);
  Free(ctx, base, Load32(base, array + kElements));
  Store32(base, array + kElements, 0);
  Store32(base, array + kCount, 0);
}

// (array, count): replaces the elements by new ones; construct(address) builds one.
template <typename Construct>
void ResizeArray(PPCContext& ctx, u8* base, trace::Fn clear, uint32_t task_size, uint32_t frame, Construct construct) {
  const uint32_t array = ctx.r3.u32;
  const int32_t count = ctx.r4.s32;
  Frame f(ctx, base, frame);
  Call(clear, ctx, base, array);
  if (count != 0) {
    Store32(base, array + kElements, Allocate(ctx, base, uint32_t(count) * task_size, kArrayFile, 15));
    for (int32_t i = 0; i < count; ++i) {
      const uint32_t task = Load32(base, array + kElements) + uint32_t(i) * task_size;
      if (task != 0) construct(task);
    }
  }
  Store32(base, array + kCount, uint32_t(count));
}
void ResizeArray(PPCContext& ctx, u8* base, trace::Fn clear, uint32_t task_size, trace::Fn constructor) {
  ResizeArray(ctx, base, clear, task_size, 0x80, [&](uint32_t task) { Call(constructor, ctx, base, task); });
}

// (pool, count): makes the tasks and puts them all on the list of free ones.
void InitPool(PPCContext& ctx, u8* base, trace::Fn resize, uint32_t task_size) {
  const uint32_t pool = ctx.r3.u32, list = pool + kFreeList;
  const int32_t count = ctx.r4.s32;
  Frame f(ctx, base, 0x80);
  Call(resize, ctx, base, pool, count);
  Store32(base, pool + kPoolCount, Load32(base, pool + kCount));
  Call(sub_82175A10, ctx, base, list, count);
  Call(sub_820D89C0, ctx, base, list);
  for (int32_t i = 0; i < count; ++i) {
    Store32(base, f.At(0x50), Load32(base, pool + kElements) + uint32_t(i) * task_size);
    Call(sub_822005B8, ctx, base, list, f.At(0x50));
  }
}
}  // namespace

// (array): for both EffectFloat and EffectPull.
void Native_EffectArray_Clear(PPCContext& ctx, u8* base) { ClearArray(ctx, base, kFloatSize); }
void Native_FxCallbackArray_Clear(PPCContext& ctx, u8* base) { ClearArray(ctx, base, kCallbackSize); }
void Native_FxDelayedHitArray_Clear(PPCContext& ctx, u8* base) { ClearArray(ctx, base, kDelayedHitSize); }
void Native_FxGroupArray_Clear(PPCContext& ctx, u8* base) { ClearArray(ctx, base, kGroupSize); }

// (array, count)
void Native_EffectFloatArray_Resize(PPCContext& ctx, u8* base) {
  ResizeArray(ctx, base, sub_8211AAA8, kFloatSize, sub_82119300);
}
void Native_EffectPullArray_Resize(PPCContext& ctx, u8* base) {
  ResizeArray(ctx, base, sub_8211AAA8, kFloatSize, sub_8211C440);
}
void Native_FxCallbackArray_Resize(PPCContext& ctx, u8* base) {
  ResizeArray(ctx, base, sub_8211AB38, kCallbackSize, sub_8211C608);
}
void Native_FxDelayedHitArray_Resize(PPCContext& ctx, u8* base) {
  ResizeArray(ctx, base, sub_8211ABC8, kDelayedHitSize, sub_821188F8);
}

// (array, count): the constructor of a group, with its empty list, is inlined here.
void Native_FxGroupArray_Resize(PPCContext& ctx, u8* base) {
  ResizeArray(ctx, base, sub_8211AC58, kGroupSize, 0x70, [&](uint32_t group) {
    Store32(base, group + kKind, kNoRequest);
    Store32(base, group + kRequest, kNoRequest);
    Store32(base, group + kState, kDone);
    for (uint32_t field = 0x18; field <= 0x30; field += 4) Store32(base, group + field, 0);
    Store32(base, group + kChildList, 0x82002B08);  // the list's vtable
    Store32(base, group, 0x82003A6C);
  });
}

// (pool, count)
void Native_EffectFloatPool_Init(PPCContext& ctx, u8* base) { InitPool(ctx, base, sub_8211ACE8, kFloatSize); }
void Native_EffectPullPool_Init(PPCContext& ctx, u8* base) { InitPool(ctx, base, sub_8211AD68, kFloatSize); }
void Native_FxCallbackPool_Init(PPCContext& ctx, u8* base) { InitPool(ctx, base, sub_8211ADE8, kCallbackSize); }
void Native_FxDelayedHitPool_Init(PPCContext& ctx, u8* base) { InitPool(ctx, base, sub_8211AE68, kDelayedHitSize); }
void Native_FxGroupPool_Init(PPCContext& ctx, u8* base) { InitPool(ctx, base, sub_8211BB28, kGroupSize); }

// (tasks): the five pools, first empty, then with ten tasks each, and room for ten tasks in each group.
void Native_FxTasks_ConstructPools(PPCContext& ctx, u8* base) {
  const uint32_t tasks = ctx.r3.u32;
  struct Pool {
    uint32_t at;
    trace::Fn construct, init;
  };
  static constexpr Pool kPools[] = {
      {kFloats, sub_8211B690, sub_8211B3B8},      {kPulls, sub_8211B710, sub_8211B428},
      {kCallbacks, sub_8211B790, sub_8211B498},   {kDelayedHits, sub_8211B810, sub_8211B508},
      {kGroups, sub_8211BC80, sub_8211BC10},
  };
  Frame f(ctx, base, 0x80);
  for (const Pool& pool : kPools) Call(pool.construct, ctx, base, tasks + pool.at, 0);
  for (const Pool& pool : kPools) Call(pool.init, ctx, base, tasks + pool.at, kPoolSize);
  for (uint32_t i = 0; i < uint32_t(kPoolSize); ++i) {
    const uint32_t children = Load32(base, tasks + kGroups + kElements) + i * kGroupSize + kChildList;
    Call(sub_82175A10, ctx, base, children, kPoolSize);
    Call(sub_820D89C0, ctx, base, children);
  }
  Ret(ctx, tasks);
}

// ---- The groups of effects ----

namespace {
// The group's task that throws or pulls the unit, or 0.
uint32_t FindMove(const u8* base, uint32_t group, uint32_t unit) {
  for (uint32_t node = Load32(base, group + kFirstChild); node != 0; node = Load32(base, node + kNext)) {
    const uint32_t task = Load32(base, node + kNodeTask), kind = Load32(base, task + kKind);
    if ((kind == kFloat || kind == kPull) && Load32(base, task + kTaskUnit) == unit) return task;
  }
  return 0;
}
}  // namespace

// (tasks, unit): whether the unit is being thrown or pulled.
void Native_FxTasks_IsMoving(PPCContext& ctx, u8* base) {
  const uint32_t group = Load32(base, ctx.r3.u32 + kActive);
  Ret(ctx, group != 0 && FindMove(base, group, ctx.r4.u32) != 0);
}

// (tasks, task, now): starts the task in the running group, or readies it in the waiting one. A unit
// that is thrown or pulled already is not moved again: the move it has ends, and so does the new one.
void Native_FxTasks_Add(PPCContext& ctx, u8* base) {
  const uint32_t tasks = ctx.r3.u32, task = ctx.r4.u32;
  const bool now = ctx.r5.u32 != 0;
  Frame f(ctx, base, 0x70);
  const bool active = now && Load32(base, tasks + kActive) != 0;
  Request(ctx, base, task, active ? kRunning : kReady);
  const uint32_t group = Load32(base, tasks + (active ? kActive : kPending));
  const uint32_t kind = Load32(base, task + kKind);
  if (kind == kFloat || kind == kPull) {
    if (const uint32_t other = FindMove(base, group, Load32(base, task + kTaskUnit))) {
      Request(ctx, base, other, kDone);
      const uint32_t unit = Load32(base, task + kTaskUnit);
      Call(sub_82119B38, ctx, base, Objects(base, kObjFx), unit, kMotionThrown);
      Call(sub_8211B358, ctx, base, tasks, task);
      return;
    }
  }
  Store32(base, f.At(0x50), task);
  Call(sub_822005B8, ctx, base, group + kChildList, f.At(0x50));
}

// (tasks, seconds): runs the active group. When it is done its tasks go back to their pools and the
// waiting group takes its place; with nothing waiting the battle looks for defeated units.
void Native_FxTasks_Update(PPCContext& ctx, u8* base) {
  const uint32_t tasks = ctx.r3.u32;
  const float seconds = float(ctx.f1.f64);
  Frame f(ctx, base, 0x80);
  bool ended = false;
  if (const uint32_t active = Load32(base, tasks + kActive)) {
    Call(sub_820F4988, ctx, base, active, seconds);
    const uint32_t group = Load32(base, tasks + kActive);
    if (LoadS32(base, group + kState) == kDone) {
      const uint32_t count = Load32(base, group + kChildCount);
      for (uint32_t i = 0; i < count; ++i) {
        uint32_t node = Load32(base, Load32(base, tasks + kActive) + kFirstChild);
        for (uint32_t k = 0; k < i; ++k) node = node != 0 ? Load32(base, node + kNext) : 0;
        Call(sub_8211B358, ctx, base, tasks, Load32(base, node + kNodeTask));
      }
      Call(sub_820D89C0, ctx, base, Load32(base, tasks + kActive) + kChildList);
      Store32(base, f.At(0x50), Load32(base, tasks + kActive));
      Call(sub_820D88F0, ctx, base, tasks + kGroups + kFreeList, f.At(0x50));
      Store32(base, tasks + kActive, 0);
      ended = true;
    }
  }
  if (Load32(base, tasks + kActive) != 0) return;

  Call(sub_820F4988, ctx, base, Load32(base, tasks + kPending), seconds);
  const uint32_t pending = Load32(base, tasks + kPending);
  if (LoadS32(base, pending + kState) == kReady) {
    Store32(base, tasks + kActive, pending);
    const uint32_t next = Call(sub_820D8B50, ctx, base, tasks + kGroups);
    const uint32_t group = Load32(base, tasks + kActive);
    Store32(base, tasks + kPending, next);
    Request(ctx, base, group, kRunning);
  } else if (ended && Load32(base, tasks + kNoBattleUpdate) == 0) {
    Call(sub_82117F00, ctx, base, Objects(base, kObjBattle));
    Call(sub_82114750, ctx, base, Objects(base, kObjBattle));
  }
}

// ---- Units thrown and pulled ----

namespace {
// What EffectFloat and EffectPull do differently.
struct MoveKind {
  TaskKind kind;
  uint32_t vtable, file, hits;     // file: the source file's name, for the allocator
  int32_t land_motion[2];          // the states of the landing motion
  trace::Fn begin, move, settle, finish;
};
constexpr MoveKind kFloatMove = {kFloat, 0x820039E0, 0x820039FC, kFloatHits, {0x2C, 0x2E},
                                 sub_82118C70, sub_82118E48, sub_821190E8, sub_82118CF0};
constexpr MoveKind kPullMove = {kPull, 0x82003A98, 0x82003AB4, kPullHits, {0x28, 0x2A},
                                sub_8211BE58, sub_8211BF88, sub_8211C228, sub_8211BED0};

bool IsLanding(const u8* base, const MoveKind& kind, uint32_t unit) {
  const int32_t state = LoadS32(base, unit + kMotionState);
  return state == kind.land_motion[0] || state == kind.land_motion[1];
}

// (effect): a stopped effect with its timer; the first of its kind makes the shared hit list.
void ConstructMove(PPCContext& ctx, u8* base, const MoveKind& kind) {
  const uint32_t effect = ctx.r3.u32;
  Frame f(ctx, base, 0x90);
  Store32(base, effect, kind.vtable);
  Store32(base, effect + kKind, kind.kind);
  Store32(base, effect + kState, kDone);
  Store32(base, effect + kRequest, kNoRequest);
  for (uint32_t field : {kTaskUnit, kDamage, kDamage + 4, kDuration, kElapsed, 0x88u, kPhase, kNextPhase})
    Store32(base, effect + field, 0);
  for (uint32_t vector : {kStart, kEnd}) {
    if (kind.kind == kPull) {
      CopyVector(base, effect + vector, 0x825E7F40);  // a zero vector the game keeps
    } else {
      Store64(base, effect + vector, 0);
      Store64(base, effect + vector + 8, 0);
    }
  }
  if (Load32(base, kind.hits) == 0) {
    const uint32_t list = Allocate(ctx, base, 0x14, kind.file, 0x2D);
    if (list != 0) {
      for (uint32_t field : {0x8u, 0xCu, 0x10u}) Store32(base, list + field, 0);
      Store32(base, list, 0x82001FB0);  // its vtable
    }
    Store32(base, kind.hits, list);
    Call(sub_82118D88, ctx, base, list, 5);
    Store32(base, list + 0xC, 0);
  }
  uint32_t timer = Allocate(ctx, base, kCallbackSize, kind.file, 0x32);
  if (timer != 0) timer = Call(sub_8211C608, ctx, base, timer);
  Store32(base, effect + kTimer, timer);
  Request(ctx, base, timer, kDone);
  Store32(base, effect + kBlock, Allocate(ctx, base, 0x10, kind.file, 0x38));
  Ret(ctx, effect);
}

// (effect, seconds), phase 2: one step along the way, stopped by what stands in it. Whatever is struck
// takes damage, as does the unit, which then goes to the middle of the tile it was stopped on.
void MoveStep(PPCContext& ctx, u8* base, uint32_t hits) {
  const uint32_t effect = ctx.r3.u32;
  const float seconds = float(ctx.f1.f64);
  Frame f(ctx, base, 0x100);
  const uint32_t row = f.At(0x50), column = f.At(0x51), position = f.At(0x60), from = f.At(0x70);
  const uint32_t centre = f.At(0x80), step = f.At(0x90);
  const uint32_t collision = Objects(base, kObjCollision), terrain = Objects(base, kObjTerrain);

  const float before = LoadF32(base, effect + kElapsed), elapsed = before + seconds;
  const float rate = 1.0f / LoadF32(base, effect + kDuration);
  StoreF32(base, effect + kElapsed, elapsed);
  float part = elapsed * rate;
  if (part > 1.0f) part = 1.0f;
  const Vec3 start = LoadVec3(base, effect + kStart), way = LoadVec3(base, effect + kWay);
  const Vec3 old_position = start + way * (before * rate);
  StoreVec3(base, from, old_position);
  StoreVec3(base, step, start + way * part - old_position);
  Store32(base, Load32(base, hits) + 0xC, 0);
  Call(sub_821280B8, ctx, base, collision);
  CopyVector(base, position, from);
  const uint32_t struck = Call(sub_821282C8, ctx, base, collision, Load32(base, effect + kTaskUnit), from, step,
                               position, Load32(base, hits));
  Store32(base, effect + kHitCount, struck);
  if (struck != 0) {
    Call(sub_820F2DE8, ctx, base, terrain, from, row, column);
    bool damaged = false;
    for (int32_t i = 0; i < LoadS32(base, Load32(base, hits) + 0xC); ++i) {
      const uint32_t entry = Load32(base, Load32(base, hits) + 8) + uint32_t(i) * 0x14;
      const uint32_t object = Load32(base, entry + 0x10);
      if (object == 0 && LoadS32(base, entry + 0xC) <= 0) continue;
      Call(sub_821172E8, ctx, base, Objects(base, kObjBattle), Load32(base, effect + kTaskUnit), object,
           Load32(base, effect + kDamage));
      damaged = true;
    }
    Call(sub_820F2530, ctx, base, terrain, LoadS8(base, row), LoadS8(base, column), centre);
    if (!damaged) Call(sub_82120EF0, ctx, base, Load32(base, effect + kTaskUnit) + kMotion, 1);
    Store32(base, effect + kNextPhase, damaged ? kWaitMotion : kLand);
    ClearThrown(base, Load32(base, effect + kTaskUnit));
    const Vec3 rest = LoadVec3(base, centre) - LoadVec3(base, position);
    CopyVector(base, effect + kStart, position);
    CopyVector(base, effect + kEnd, centre);
    StoreVec3(base, effect + kWay, rest);
  } else if (part == 1.0f) {
    ClearThrown(base, Load32(base, effect + kTaskUnit));
    Call(sub_82120EE8, ctx, base, Load32(base, effect + kTaskUnit) + kMotion, 1);
    Store32(base, effect + kNextPhase, kLand);
  }
  Call(sub_8211CD68, ctx, base, Load32(base, effect + kTaskUnit), position);
}

// (effect, seconds), phase 5: the unit moves with its landing motion, and the effect ends with it.
void SettleStep(PPCContext& ctx, u8* base, const MoveKind& kind) {
  const uint32_t effect = ctx.r3.u32;
  const float seconds = float(ctx.f1.f64);
  Frame f(ctx, base, 0x80);
  const uint32_t unit = Load32(base, effect + kTaskUnit);
  StoreF32(base, effect + kElapsed, seconds + LoadF32(base, effect + kElapsed));
  float part = IsLanding(base, kind, unit) ? CallF(sub_82120CA8, ctx, base, unit + kMotion) : 1.0f;
  if (part > 1.0f) part = 1.0f;
  StoreVec3(base, f.At(0x50), LoadVec3(base, effect + kStart) + LoadVec3(base, effect + kWay) * part);
  Call(sub_8211CD68, ctx, base, Load32(base, effect + kTaskUnit), f.At(0x50));
  if (!(part < 1.0f)) Call(kind.finish, ctx, base, effect);
}

// Phase 3: whether a unit that struck nothing has landed.
bool HasLanded(PPCContext& ctx, u8* base, const MoveKind& kind, uint32_t unit) {
  if (kind.kind == kPull) return !IsLanding(base, kind, unit);
  return CallF(sub_82120CA8, ctx, base, unit + kMotion) == 1.0f;
}

// (effect, seconds): the phases; then the unit faces its direction and the timer runs.
void UpdateMove(PPCContext& ctx, u8* base, const MoveKind& kind) {
  const uint32_t effect = ctx.r3.u32;
  const float seconds = float(ctx.f1.f64);
  Frame f(ctx, base, 0x70);
  if (const uint32_t next = Load32(base, effect + kNextPhase)) {
    Store32(base, effect + kPhase, next);
    Store32(base, effect + kNextPhase, 0);
  }
  switch (Load32(base, effect + kPhase)) {
    case kBegin:
      Call(kind.begin, ctx, base, effect);
      Request(ctx, base, Load32(base, effect + kTimer), kReady);
      Store32(base, effect + kNextPhase, kMove);
      break;
    case kMove:
      Call(kind.move, ctx, base, effect, seconds);
      break;
    case kLand:
      if (Load32(base, effect + kHitCount) != 0) {
        Call(kind.settle, ctx, base, effect, seconds);
      } else if (HasLanded(ctx, base, kind, Load32(base, effect + kTaskUnit))) {
        Call(kind.finish, ctx, base, effect);
      }
      break;
    case kWaitMotion:
      if (IsLanding(base, kind, Load32(base, effect + kTaskUnit))) Store32(base, effect + kNextPhase, kSettle);
      break;
    case kSettle:
      Call(kind.settle, ctx, base, effect, seconds);
      break;
    case kFinish:
      Call(kind.finish, ctx, base, effect);
      break;
  }
  Call(sub_8211CFA8, ctx, base, Load32(base, effect + kTaskUnit), effect + kFacing);
  Call(sub_820F4988, ctx, base, Load32(base, effect + kTimer), seconds);
}
}  // namespace

void Native_EffectFloat_Construct(PPCContext& ctx, u8* base) { ConstructMove(ctx, base, kFloatMove); }
void Native_EffectPull_Construct(PPCContext& ctx, u8* base) { ConstructMove(ctx, base, kPullMove); }
void Native_EffectFloat_Fly(PPCContext& ctx, u8* base) { MoveStep(ctx, base, kFloatHits); }
void Native_EffectPull_Move(PPCContext& ctx, u8* base) { MoveStep(ctx, base, kPullHits); }
void Native_EffectFloat_Land(PPCContext& ctx, u8* base) { SettleStep(ctx, base, kFloatMove); }
void Native_EffectPull_Settle(PPCContext& ctx, u8* base) { SettleStep(ctx, base, kPullMove); }
void Native_EffectFloat_Update(PPCContext& ctx, u8* base) { UpdateMove(ctx, base, kFloatMove); }
void Native_EffectPull_Update(PPCContext& ctx, u8* base) { UpdateMove(ctx, base, kPullMove); }

// (effect), phase 1: from where the unit stands, facing the way it goes, with the motion for it.
void Native_EffectPull_Begin(PPCContext& ctx, u8* base) {
  const uint32_t effect = ctx.r3.u32;
  Frame f(ctx, base, 0x60);
  CopyVector(base, effect + kStart, Load32(base, effect + kTaskUnit) + kPosition);
  CopyVector(base, effect + kFacing, effect + kWay);
  Call(sub_8211CFA8, ctx, base, Load32(base, effect + kTaskUnit), effect + kFacing);
  Call(sub_82120EE8, ctx, base, Load32(base, effect + kTaskUnit) + kMotion, 0xC);
  const uint32_t unit = Load32(base, effect + kTaskUnit);
  Store32(base, unit + kFlags, Load32(base, unit + kFlags) | kThrown);
}

// ---- Hits ----

namespace {
bool Hits(const u8* base, uint32_t hit) { return (Load32(base, hit) & kHits) != 0; }

// Plays a unit's motion, but never over motion 15.
void PlayMotion(PPCContext& ctx, u8* base, uint32_t unit, int32_t motion) {
  if (LoadS32(base, unit + kMotion) != kMotionThrown) Call(sub_82120EF0, ctx, base, unit + kMotion, motion);
}

// What a target shows: a map object that explodes when hit is queued for it, all else reacts.
void React(PPCContext& ctx, u8* base, uint32_t fx, uint32_t target, uint32_t hit) {
  if (Hits(base, hit) && LoadS32(base, target + kObjectKind) == kMapObject &&
      LoadS32(base, target + kMapObjectKind) == kExplodes) {
    Call(sub_82119A48, ctx, base, fx + kTasks, target);
  } else {
    Call(sub_8211A540, ctx, base, fx, target, hit);
  }
}
}  // namespace

// (fx, attacker, target, attack, hit): shows a hit now, or queues it while hits are being collected.
void Native_BattleFx_ApplyHit(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32, attacker = ctx.r4.u32, target = ctx.r5.u32, attack = ctx.r6.u32, hit = ctx.r7.u32;
  Frame f(ctx, base, 0xA0);
  if (Load32(base, fx + kQueueing) != 0) {
    const uint32_t entry = fx + kQueue + Load32(base, fx + kQueueCount) * kQueuedSize;
    Store32(base, entry + kQueuedTarget, target);
    for (uint32_t at = 0; at < 0x40; at += 8) Store64(base, entry + at, Load64(base, hit + at));
    Store32(base, fx + kQueueCount, Load32(base, fx + kQueueCount) + 1);
    return;
  }
  Call(sub_82119AD8, ctx, base, fx);
  Call(sub_8211A118, ctx, base, fx, attacker, target, attack, f.At(0x60), f.At(0x50));  // nothing uses its result
  Call(sub_8211A660, ctx, base, fx, target, attacker);
  Call(sub_8211A400, ctx, base, fx, target, hit);
  if (Hits(base, hit) && (Load32(base, hit) & kSecondHit)) Call(sub_82119A00, ctx, base, fx + kTasks, attacker, target);
  React(ctx, base, fx, target, hit);
}

// (fx, attacker, queued hits, count): shows them, those farthest along the push first.
void Native_BattleFx_ApplyHits(PPCContext& ctx, u8* base) {
  constexpr uint32_t kHitQueueCompare = 0x8211A318;
  const uint32_t fx = ctx.r3.u32, attacker = ctx.r4.u32, queued = ctx.r5.u32;
  const int32_t count = ctx.r6.s32;
  Frame f(ctx, base, 0x80);
  if (count == 0) return;
  Store32(base, fx + kSortedCount, uint32_t(count));
  for (uint32_t i = 0; int32_t(i) < count; ++i) Store32(base, fx + kSorted + i * 4, queued + i * kQueuedSize);
  Call(sub_8220AE40, ctx, base, fx + kSorted, Load32(base, fx + kSortedCount), 4, kHitQueueCompare);
  for (uint32_t i = 0; int32_t(i) < count; ++i) {
    const uint32_t hit = Load32(base, fx + kSorted + i * 4);
    Call(sub_8211A7C0, ctx, base, fx, attacker, Load32(base, hit + kQueuedTarget), 0, hit);
  }
}

// (fx, mover, struck or 0, attack, hit): a unit that was thrown has run into something.
void Native_BattleFx_CollisionHit(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32, mover = ctx.r4.u32, struck = ctx.r5.u32, hit = ctx.r7.u32;
  Frame f(ctx, base, 0x80);
  if (LoadS32(base, mover + kObjectKind) == kUnit) {
    PlayMotion(ctx, base, mover, 0x10);
  } else {
    Call(sub_82121E38, ctx, base, mover, 1);
  }
  if (struck == 0) return;
  Call(sub_8211A660, ctx, base, fx, struck, mover);
  React(ctx, base, fx, struck, hit);
}

// (fx, target, hit): throws or pulls a unit that was hit by an attack that does so, a sixth of a
// second per tile.
void Native_BattleFx_Launch(PPCContext& ctx, u8* base) {
  const uint32_t tasks = ctx.r3.u32 + kTasks, target = ctx.r4.u32, hit = ctx.r5.u32;
  Frame f(ctx, base, 0x80);
  if (!Hits(base, hit) || LoadS32(base, target + kObjectKind) != kUnit) return;
  const int32_t reaction = LoadS16(base, hit + kHitReaction);
  if (reaction != 3 && reaction != 4) return;
  const float tiles = float(LoadS8(base, hit + kHitTiles));
  const uint32_t way = f.At(0x60);
  const float length = LoadF32(base, Objects(base, kObjTerrain) + 8) * tiles;  // +8: a tile's size
  {
    const VectorMath vector(ctx);
    StoreVec3(base, way, LoadVec3(base, hit + kHitDirection) * length);
    StoreF32(base, way + 12, 0.0f * length);
  }
  const int32_t damage = ToInt(LoadF32(base, hit + kHitDamage));
  const float seconds = tiles * LoadF32(base, 0x82003A38);  // 1/6
  Call(reaction == 3 ? sub_82119928 : sub_82119990, ctx, base, tasks, target, damage, way, seconds);
}

// (fx, target, hit): the motion of a unit that is hit or missed; a map object is told it was hit.
void Native_BattleFx_HitReaction(PPCContext& ctx, u8* base) {
  const uint32_t tasks = ctx.r3.u32 + kTasks, target = ctx.r4.u32, hit = ctx.r5.u32;
  Frame f(ctx, base, 0x70);
  if (LoadS32(base, target + kObjectKind) == kUnit && Call(sub_82119530, ctx, base, tasks, target) != 0) return;
  const bool ally = Call(sub_82114470, ctx, base, Objects(base, kObjBattle), target) != 0;
  const bool hits = Hits(base, hit);
  if (LoadS32(base, target + kObjectKind) != kUnit) {
    if (hits) Call(sub_82121E38, ctx, base, target, 1);
  } else if (!hits) {
    PlayMotion(ctx, base, target, 0xB);
    Call(sub_821198B8, ctx, base, tasks, target);
  } else {
    switch (LoadS16(base, hit + kHitReaction)) {
      case 0: return PlayMotion(ctx, base, target, ally ? 2 : 0x10);
      case 1: return PlayMotion(ctx, base, target, 0xD);
      case 2: return PlayMotion(ctx, base, target, kMotionThrown);
    }
  }
}

// ---- The camera of an attack ----

// (fx): reads BATTLE\Camera.xml: the "Camera" node's three children. Returns whether the file is there.
void Native_BattleFx_LoadCamera(PPCContext& ctx, u8* base) {
  constexpr uint32_t kXmlLoader = 0x825E89E0, kLoad = 20, kRelease = 21;  // the loader and its virtual functions
  const uint32_t fx = ctx.r3.u32;
  Frame f(ctx, base, 0x1B0);
  const uint32_t path = f.At(0x70), floats = f.At(0x58);
  Call(sub_82209E00, ctx, base, path, 0x8200209C, Load32(base, 0x825C06C8));  // the format, the data folder
  const uint32_t document = CallVirtual(Load32(base, kXmlLoader), kLoad, ctx, base, path);
  if (document == 0) return Ret(ctx, 0);

  uint32_t node = Call(sub_82123970, ctx, base, document);
  node = Call(sub_821239A0, ctx, base, node);
  node = Call(sub_82123978, ctx, base, node);
  if (node != 0 && Call(sub_8220A690, ctx, base, 0x82003A3C, Call(sub_82123970, ctx, base, node)) == 0) {  // "Camera"
    StoreVec3(base, floats, {0.0f, 0.0f, 0.0f});
    const uint32_t children = Call(sub_821239A0, ctx, base, node);
    uint32_t child = Call(sub_82123978, ctx, base, children);
    for (const uint32_t field : {kCameraEye, kCameraAt}) {
      Call(sub_821235F0, ctx, base, Call(sub_82123998, ctx, base, child), floats);
      StoreVec3(base, fx + field, LoadVec3(base, floats));
      StoreF32(base, fx + field + 12, 0.0f);
      child = Call(sub_82123980, ctx, base, children);
    }
    StoreF32(base, fx + kCameraNumber, CallF(sub_821235A0, ctx, base, Call(sub_82123998, ctx, base, child)));
  }
  CallVirtual(Load32(base, kXmlLoader), kRelease, ctx, base, document);
  Ret(ctx, 1);
}

// (fx, attacker, target, attack, eye, direction): a place for the camera and where it looks from there: at
// the point between the two, from behind or before the attacker and from either side, at random. 0 for the
// normal attacks 1 and 2.
void Native_BattleFx_AttackCamera(PPCContext& ctx, u8* base) {
  constexpr uint32_t kRow3 = 0x30, kMatrixSize = 0x40;
  constexpr int32_t kBefore = 1, kAfter = 2;  // Matrix_Combine's modes
  const uint32_t fx = ctx.r3.u32, attacker = ctx.r4.u32, target = ctx.r5.u32, attack = ctx.r6.u32;
  const uint32_t eye_out = ctx.r7.u32, direction_out = ctx.r8.u32;
  Frame f(ctx, base, 0x190);
  if (attack == 1 || attack == 2) return Ret(ctx, 0);
  const uint32_t offset = f.At(0x50), inverse = f.At(0x70), turned = f.At(0xB0), model = f.At(0xF0);
  const auto flip = [&](uint32_t a) { StoreF32(base, a, -LoadF32(base, a)); };
  const auto copy = [&](uint32_t to, uint32_t from) {
    for (uint32_t at = 0; at < kMatrixSize; at += 8) Store64(base, to + at, Load64(base, from + at));
  };

  const float half = LoadF32(base, 0x82000E0C);
  const Vec4 position = LoadVec4(base, attacker + kPosition);
  Vec4 centre;
  {
    const VectorMath vector(ctx);
    centre = (position + LoadVec4(base, target + kPosition)) * half + LoadVec4(base, fx + kCameraAt);
  }
  const uint32_t matrix = CallVirtual(Load32(base, Load32(base, attacker + kModel) + 8), 1, ctx, base);
  copy(model, matrix);
  copy(turned, matrix);
  {
    const VectorMath vector(ctx);
    StoreVec4(base, offset, centre - position);
  }
  // The camera's offset in the attacker's space, mirrored, on top of the centre.
  Call(sub_820FAC08, ctx, base, turned, offset, kAfter);
  Call(sub_82119D90, ctx, base, inverse, model, offset);  // the determinant is not used
  Call(sub_82119E10, ctx, base, turned, inverse, kAfter);
  StoreVec4(base, offset, LoadVec4(base, fx + kCameraEye));
  if (Call(sub_821739A8, ctx, base, half) != 0) flip(offset);
  const uint32_t type = Load16(base, Call(sub_8211F410, ctx, base, attacker, attack));
  if (type == 3 || Call(sub_821739A8, ctx, base, half) != 0) flip(offset + 8);
  {
    const VectorMath vector(ctx);
    StoreVec4(base, offset, LoadVec4(base, offset) + LoadVec4(base, turned + kRow3));
  }
  copy(inverse, model);
  Call(sub_820FAC08, ctx, base, inverse, offset, kBefore);
  const Vec4 eye = LoadVec4(base, inverse + kRow3);
  const VectorMath vector(ctx);
  StoreVec4(base, eye_out, eye);
  StoreVec4(base, direction_out, centre - eye);
  Ret(ctx, 1);
}

// ---- Units and map objects ----

// (object, kind, seconds in f1, repeats): starts a colour effect (fades, tints) and returns it. The one that
// was started last is kept if it is of the same kind; 0 when the pools are empty.
void Native_BattleObject_StartColorFx(PPCContext& ctx, u8* base) {
  constexpr uint32_t kPools = 0xC, kEffectSeconds = 0xC, kEffectFlags = 0x20, kInUse = 0x80000000;
  const uint32_t object = ctx.r3.u32, kind = ctx.r4.u32, repeats = ctx.r6.u32;
  const float seconds = float(ctx.f1.f64);
  Frame f(ctx, base, 0x80);
  if (const uint32_t list = Load32(base, object + kColorFx)) {
    const uint32_t newest = Load32(base, list);
    if (newest != 0 && Load32(base, newest) == kind) return Ret(ctx, newest);
  } else {
    const uint32_t manager = Call(sub_820C0038, ctx, base);
    Store32(base, object + kColorFx, Call(sub_820D7420, ctx, base, Load32(base, manager + kPools)));
  }
  const uint32_t manager = Call(sub_820C0038, ctx, base);
  const uint32_t effect = Call(sub_820D7460, ctx, base, Load32(base, manager + kPools));
  const uint32_t list = Load32(base, object + kColorFx);
  if (list == 0 || effect == 0) return Ret(ctx, 0);
  Store32(base, effect + kEffectFlags, Load32(base, effect + kEffectFlags) | kInUse);
  Store32(base, list + 4, Load32(base, list + 4) | kInUse);
  const uint32_t color = Call(sub_8217DDF8, ctx, base, Load32(base, object + kModel));
  Call(sub_820D7268, ctx, base, effect, kind, color);
  if (seconds > 0.0f) StoreF32(base, effect + kEffectSeconds, seconds);
  Store32(base, effect + kEffectFlags, (Load32(base, effect + kEffectFlags) & ~0x10000000u) | (repeats & 1) << 28);
  Call(sub_820D7188, ctx, base, Load32(base, object + kColorFx), effect);
  Ret(ctx, effect);
}

// (object, bone, position out): returns whether the object has a model and the model the bone.
void Native_BattleObject_BonePosition(PPCContext& ctx, u8* base) {
  constexpr uint32_t kFindBone = 12, kBoneMatrix = 2;  // virtual functions of a model and of a bone
  const uint32_t object = ctx.r3.u32, bone_id = ctx.r4.u32, out = ctx.r5.u32;
  Frame f(ctx, base, 0x60);
  const uint32_t model = Load32(base, object + kModel);
  if (model == 0) return Ret(ctx, 0);
  const uint32_t bone = CallVirtual(model, kFindBone, ctx, base, bone_id);
  if (bone == 0) return Ret(ctx, 0);
  const uint32_t position = CallVirtual(bone, kBoneMatrix, ctx, base) + 0x30;
  for (uint32_t i = 0; i < 12; i += 4) Store32(base, out + i, Load32(base, position + i));
  Ret(ctx, 1);
}

// ---- Matrices (four rows of four floats) ----

namespace {
// The vector unit's multiply-adds, with the rounding (and the sign of a zero) the recompiled code has.
float MulAddVector(float a, float b, float c) { return a * b + c; }
float NegMulSubVector(float a, float b, float c) { return -(a * b - c); }

float Dot(const Vec4& a, const Vec4& b) {
  return (a.v[0] * b.v[0] + a.v[1] * b.v[1]) + (a.v[2] * b.v[2] + a.v[3] * b.v[3]);
}
Vec4 Column(const Vec4 (&m)[4], uint32_t c) { return {{m[0].v[c], m[1].v[c], m[2].v[c], m[3].v[c]}}; }

// Row r of the adjugate of m: the inverse's row times the determinant. Each element comes from the three
// rows of m that are not its column, and from the determinants of 2 x 2 parts of them.
Vec4 AdjugateRow(const Vec4 (&m)[4], uint32_t r) {
  const uint32_t from = r ^ 1;            // the column of m that is multiplied
  const uint32_t pair = r < 2 ? 2 : 0;  // the other two columns: pair, pair + 1
  const auto minor = [&](uint32_t a, uint32_t b) {
    return NegMulSubVector(m[b].v[pair], m[a].v[pair + 1], m[a].v[pair] * m[b].v[pair + 1]);
  };
  Vec4 row;
  for (uint32_t c = 0; c < 4; ++c) {
    const uint32_t i = c == 0 ? 1 : 0, j = c <= 1 ? 2 : 1, k = c == 3 ? 2 : 3;
    const float x = m[i].v[from], y = m[j].v[from], z = m[k].v[from];
    if ((r + c) % 2 == 0) {
      row.v[c] = MulAddVector(z, minor(i, j), NegMulSubVector(y, minor(i, k), x * minor(j, k)));
    } else {
      row.v[c] = MulAddVector(-x, minor(j, k), NegMulSubVector(z, minor(i, j), y * minor(i, k)));
    }
  }
  return row;
}
}  // namespace

// (out, determinant out, matrix by value): the inverse, by its adjugate. (Not a product, whatever its name
// says.) The matrix comes in r5 to r10 and its last row on the stack; the original stores the registers in
// front of that row, at their places in the caller's frame, and reads it in one piece.
void Native_Matrix_InverseByValue(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, determinant_out = ctx.r4.u32, matrix = ctx.r1.u32 + 0x20;
  const uint64_t registers[] = {ctx.r5.u64, ctx.r6.u64, ctx.r7.u64, ctx.r8.u64, ctx.r9.u64, ctx.r10.u64};
  for (uint32_t i = 0; i < 6; ++i) Store64(base, matrix + i * 8, registers[i]);
  Vec4 m[4];
  for (uint32_t i = 0; i < 4; ++i) m[i] = LoadVec4(base, matrix + i * 0x10);

  const VectorMath vector(ctx);
  Vec4 adjugate[4];
  for (uint32_t r = 0; r < 4; ++r) adjugate[r] = AdjugateRow(m, r);
  const float determinant = Dot(adjugate[0], Column(m, 0));
  StoreVec4(base, determinant_out, {{determinant, determinant, determinant, determinant}});
  // Its reciprocal, refined twice; the first estimate stays where that gives no number.
  const float estimate = 1.0f / determinant;
  float reciprocal = MulAddVector(estimate, NegMulSubVector(determinant, estimate, 1.0f), estimate);
  const float refined = MulAddVector(reciprocal, NegMulSubVector(determinant, reciprocal, 1.0f), reciprocal);
  reciprocal = reciprocal == reciprocal ? refined : estimate;
  for (uint32_t r = 0; r < 4; ++r) StoreVec4(base, out + r * 0x10, adjugate[r] * reciprocal);
}

// (out, matrix, determinant out): the inverse of a matrix.
void Native_Matrix_Inverse(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, matrix = ctx.r4.u32, determinant_out = ctx.r5.u32;
  Frame f(ctx, base, 0xC0);
  Call(sub_8220A910, ctx, base, f.At(0x50), matrix + 0x30, 0x10);  // the last row, passed on the stack
  const uint32_t inverse =
      Call(sub_82119B70, ctx, base, f.At(0x60), determinant_out, Load64(base, matrix), Load64(base, matrix + 8),
           Load64(base, matrix + 0x10), Load64(base, matrix + 0x18), Load64(base, matrix + 0x20),
           Load64(base, matrix + 0x28));
  for (uint32_t row = 0; row < 0x40; row += 0x10) CopyVector(base, out + row, inverse + row);
}

// (matrix, other, mode): 0 copies the other, 1 makes other * matrix, 2 matrix * other.
void Native_Matrix_Combine(PPCContext& ctx, u8* base) {
  const uint32_t matrix = ctx.r3.u32, other = ctx.r4.u32;
  const int32_t mode = ctx.r5.s32;
  if (mode == 0) {
    for (uint32_t row = 0; row < 0x40; row += 0x10) CopyVector(base, matrix + row, other + row);
    return;
  }
  Vec4 left[4], right[4];
  for (uint32_t r = 0; r < 4; ++r) {
    left[r] = LoadVec4(base, (mode == 1 ? other : matrix) + r * 0x10);
    right[r] = LoadVec4(base, (mode == 1 ? matrix : other) + r * 0x10);
  }
  const VectorMath vector(ctx);
  for (uint32_t r = 0; r < 4; ++r) {
    Vec4 row;
    for (uint32_t c = 0; c < 4; ++c) row.v[c] = Dot(left[r], Column(right, c));
    StoreVec4(base, matrix + r * 0x10, row);
  }
}

}  // namespace sf3::combat

#endif  // SF3_RETAIL
