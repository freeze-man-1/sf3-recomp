// Native C++ versions of the engine's sound range (82206000..82209C00), retail build.
//
// The range holds more than sound: it starts with the animation tracks the engine loads from XML
// (keys with a time and a position and quaternion, an event value, or a segment of an animation
// file), then the movie player wrappers, XAudio start-up, the background music calls through the
// Xbox music player, WAV sounds, a wave bank streamer with its reader and voice threads, and the
// standard library code these use (vector<DWORD>, exception reporting). Addresses are in
// src/sites/retail/sound_sites.h.
//
// Each function follows the recompiled code: the same stack frame size, the same guest calls with
// the same arguments, the same fields written in the same order. Calls into the range go through
// the hooked symbols, so they reach the native versions too.
//
// SF3_NATIVE_SOUND=off runs the recompiled originals. =check runs the originals, with a self-test on
// the first Sf3Audio_Initialize: the testable functions run once as the original and once natively
// on the same random input (SF3_SOUND_TEST_SEED), and the results must match.

#ifdef SF3_RETAIL

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <cmath>
#include <string_view>
#include <tuple>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include <rex/ppc/vmx.h>

#include "sf3_guest.h"
#include "sf3_journal.h"
#include "sf3_sfx.h"

// Imports (ReXGlue's implementations).
extern "C" void __imp__RtlEnterCriticalSection(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlLeaveCriticalSection(PPCContext& __restrict, u8*);
extern "C" void __imp__RtlInitializeCriticalSection(PPCContext& __restrict, u8*);

// The range's own functions: originals and hooked symbols.
#define SF3_SOUND(name, symbol)                                    \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#define SF3_SOUND_ORIGINAL(name, symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/sound_sites.h"
#undef SF3_SOUND
#undef SF3_SOUND_ORIGINAL

// Guest functions outside the range.
#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_82123970)  // XML node: name
SF3_GUEST(sub_82123978)  // XML node list: first
SF3_GUEST(sub_82123980)  // XML node list: next
SF3_GUEST(sub_82123998)  // XML node: value
SF3_GUEST(sub_821239A0)  // XML node: children
SF3_GUEST(sub_821239B0)  // XML node: attribute n
SF3_GUEST(sub_821235A0)  // XML value as float
SF3_GUEST(sub_821235C8)  // XML value as int
SF3_GUEST(sub_821235F0)  // XML value as 3 floats
SF3_GUEST(sub_82123680)  // XML value as 4 floats
SF3_GUEST(sub_821C0C30)  // quaternion slerp (v1, v2, v3 = t) -> v1
SF3_GUEST(sub_82205D58)  // animation track base destructor
SF3_GUEST(sub_82205DE8)  // animation track: key index for the time in f1
SF3_GUEST(sub_82205F00)  // transform track destructor
SF3_GUEST(sub_82205FE8)  // segment track constructor
SF3_GUEST(sub_821DD698)  // operator new
SF3_GUEST(sub_821DD758)  // operator new[]
SF3_GUEST(sub_8220BCC8)  // operator delete[]
SF3_GUEST(sub_821E88B8)  // operator delete
SF3_GUEST(sub_8220BCD0)  // malloc
SF3_GUEST(sub_8220BF38)  // free
SF3_GUEST(sub_82209D60)  // memset
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_8220F6F0)  // memmove_s
SF3_GUEST(sub_8220A690)  // wcscmp
SF3_GUEST(sub_82181700)  // WaitForSingleObject
SF3_GUEST(sub_82181708)  // CloseHandle
SF3_GUEST(sub_82181750)  // CreateThread
SF3_GUEST(sub_82181DD8)  // ReadFile
SF3_GUEST(sub_82181F60)  // CreateFileA
SF3_GUEST(sub_82182328)  // GetFileSize
SF3_GUEST(sub_82182F08)  // SetThreadPriority
SF3_GUEST(sub_82223498)  // QueryPerformanceCounter
SF3_GUEST(sub_82223670)  // QueryPerformanceFrequency
SF3_GUEST(sub_82223860)  // SetFilePointer
SF3_GUEST(sub_823D4C30)  // ResetEvent
SF3_GUEST(sub_823F0CB0)  // XAudio source voice: release
SF3_GUEST(sub_823F0D18)  // XAudio source voice: get state
SF3_GUEST(sub_823F0DC8)  // XAudio source voice: submit packet
SF3_GUEST(sub_823F0E28)  // XAudio source voice: flush packets
SF3_GUEST(sub_823F0E80)  // XAudio source voice: start
SF3_GUEST(sub_823F0EC8)  // XAudio source voice: stop
SF3_GUEST(sub_823F0F88)  // XAudio source voice: get position
SF3_GUEST(sub_823F0FE0)  // XAudio source voice: set volume
SF3_GUEST(sub_823F11B0)  // XAudioInitialize
SF3_GUEST(sub_823F11B8)  // XAudioCreateSourceVoice
SF3_GUEST(sub_823F1338)  // create event
SF3_GUEST(sub_823F13B8)  // close event
SF3_GUEST(sub_823F13E0)  // SetEvent
SF3_GUEST(sub_823F13F0)  // WaitForMultipleObjectsEx
SF3_GUEST(sub_82414650)  // X3DAudioInitialize
SF3_GUEST(sub_824146C8)  // movie player: release
SF3_GUEST(sub_824146D8)  // movie player: render the next frame
SF3_GUEST(sub_824146E8)  // movie player: stop
SF3_GUEST(sub_824147C8)  // movie player: get the audio description
SF3_GUEST(sub_82419C40)  // movie player: get the source voice
SF3_GUEST(sub_82415500)  // create a movie player from a file
SF3_GUEST(sub_82415550)  // create a movie player from memory
SF3_GUEST(sub_82188088)  // D3D device
SF3_GUEST(sub_821892D8)  // D3D device
SF3_GUEST(sub_82189480)  // D3D device
SF3_GUEST(sub_8218D0C0)  // D3D device
SF3_GUEST(sub_8218D3C0)  // D3D device
SF3_GUEST(sub_8218D5D8)  // D3D device
SF3_GUEST(sub_82197708)  // D3D device
SF3_GUEST(sub_821F0288)  // vector<DWORD>: clear
SF3_GUEST(sub_824F5D40)  // XMPPlayTitlePlaylist
SF3_GUEST(sub_824F5DE8)  // XMPPause
SF3_GUEST(sub_824F6420)  // XMPCreateTitlePlaylist
SF3_GUEST(sub_824F6440)  // XMPDeleteTitlePlaylist
SF3_GUEST(sub_824F6450)  // XMPStop
SF3_GUEST(sub_824F6460)  // XMPSetPlaybackBehavior
SF3_GUEST(sub_824F6478)  // XMPGetStatus
SF3_GUEST(sub_824F6488)  // XMPSetVolume
SF3_GUEST(sub_824F6498)  // XMPOverrideBackgroundMusic
SF3_GUEST(sub_824F6570)  // XMPRestoreBackgroundMusic
SF3_GUEST(sub_821DE498)  // std::exception constructor
SF3_GUEST(sub_821DD510)  // std::exception copy constructor
SF3_GUEST(sub_821DD5B0)  // std::exception destructor
SF3_GUEST(sub_821DEC50)  // std::string destructor
SF3_GUEST(sub_821DE920)  // std::string tidy
SF3_GUEST(sub_821DEE58)  // throw length_error
SF3_GUEST(sub_821DF298)  // std::string copy constructor
SF3_GUEST(sub_821DF2F0)  // out_of_range / length_error constructor
SF3_GUEST(sub_821DF340)  // logic_error constructor
SF3_GUEST(sub_821DF398)  // std::string from a C string
SF3_GUEST(sub_8220F4D8)  // _CxxThrowException
SF3_GUEST(sub_822100F0)  // abort
SF3_GUEST(sub_822101C8)  // fputs
SF3_GUEST(sub_822103F0)  // __iob_func
SF3_GUEST(sub_82210980)  // _set_error_mode
#undef SF3_GUEST

namespace {

using sf3::Call;
using sf3::Frame;
using sf3::GuestFn;
using sf3::Load16;
using sf3::Load32;
using sf3::Load64;
using sf3::Load8;
using sf3::LoadF32;
using sf3::Store16;
using sf3::Store32;
using sf3::Store64;
using sf3::Store8;
using sf3::StoreF32;

constexpr int32_t kFail = int32_t(0x80004005);  // E_FAIL
constexpr uint32_t kZeroF = 0x82000CDC;           // 0.0f
constexpr uint32_t kMinusOneF = 0x82000CE0;       // -1.0f
constexpr uint32_t kOneF = 0x82000CEC;            // 1.0f
constexpr uint32_t kDevice = 0x825E86D8;          // the D3D device pointer
constexpr uint32_t kRingSize = 0x2B800;           // a wave bank slot's ring buffer
constexpr uint32_t kPacketSize = 0x800;

void Ret(PPCContext& ctx, int64_t v) { ctx.r3.s64 = v; }
void RetU(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }

// Calls the guest function at a guest address (bctrl), through the runtime's table.
uint64_t CallAt(uint32_t address, PPCContext& ctx, u8* base, uint64_t r3, uint64_t r4 = 0,
                uint64_t r5 = 0, uint64_t r6 = 0) {
  return Call(rex::ppc::ResolveFunction(address), ctx, base, r3, r4, r5, r6);
}
// A virtual call: slot n of the object's vtable.
uint64_t Virtual(PPCContext& ctx, u8* base, uint32_t object, uint32_t slot, uint64_t r4 = 0,
                 uint64_t r5 = 0, uint64_t r6 = 0) {
  return CallAt(Load32(base, Load32(base, object) + slot * 4), ctx, base, object, r4, r5, r6);
}
void Trap(PPCContext& ctx, u8* base) { rex::ppc::Trap(ctx, base, 0); }

void EnterCs(PPCContext& ctx, u8* base, uint32_t cs) {
  ctx.r3.u64 = cs;
  __imp__RtlEnterCriticalSection(ctx, base);
}
void LeaveCs(PPCContext& ctx, u8* base, uint32_t cs) {
  ctx.r3.u64 = cs;
  __imp__RtlLeaveCriticalSection(ctx, base);
}

// ================================================================================================
// Animation tracks and keys
// ================================================================================================
//
// A track (base vtable 8201BF8C) holds its keys in an array at +0x10 with the count at +0xC, its
// type at +8 and an output object at +0x14 (the transform and segment tracks). Keys start with
// the key vtable 8201BF88 and the time at +4. Slot 1 of a track evaluates it at a time (f1) into
// a target object, slot 2 interpolates between two keys, slot 3 loads the keys from XML.

constexpr uint32_t kKeyVtable = 0x8201BF88;
constexpr uint32_t kTransformTrackVtable = 0x8201BF9C;  // type 1
constexpr uint32_t kSegmentTrackVtable = 0x8201BFAC;    // type 2
constexpr uint32_t kEventTrackVtable = 0x8201BFBC;      // type 3
constexpr uint32_t kType4TrackVtable = 0x8201BFCC;      // type 4
constexpr uint32_t kType5TrackVtable = 0x8201BFDC;      // types 5 and 6
constexpr uint32_t kStrFile = 0x8201BF7C;               // L"File"
constexpr uint32_t kStrTransition = 0x82003C58;         // L"Transition"
constexpr uint32_t kStrSegment = 0x8201BFEC;            // L"Segment"
constexpr uint32_t kStrLoop = 0x8201BB84;               // L"Loop"
constexpr uint32_t kStrLand = 0x8201BFFC;               // L"Land"
constexpr uint32_t kStrPosition = 0x82002ED4;           // L"Position"
constexpr uint32_t kStrQuaternion = 0x8201C008;         // L"Quaternion"

uint32_t XmlAttrFloatTo(PPCContext& ctx, u8* base, uint32_t node, uint32_t out) {
  Call(sub_821239B0, ctx, base, node, 0);
  sub_821235A0(ctx, base);
  StoreF32(base, out, float(ctx.f1.f64));
  return 0;
}
uint32_t XmlAttrInt(PPCContext& ctx, u8* base, uint32_t node, uint32_t index) {
  Call(sub_821239B0, ctx, base, node, index);
  sub_821235C8(ctx, base);
  return ctx.r3.u32;
}
// operator new(size), then a key's base fields: vtable and time 0.
uint32_t NewKey(PPCContext& ctx, u8* base, uint32_t size) {
  const uint32_t key = uint32_t(Call(sub_821DD698, ctx, base, size));
  if (key == 0) return 0;
  Store32(base, key, kKeyVtable);
  StoreF32(base, key + 4, LoadF32(base, kZeroF));
  return key;
}

// AnimTrackSegments_Destructor: destructor body of the segment track (vtable 8201BFAC): deletes
// the output object at +0x14 through its own deleting destructor, then the base destructor.
void Native_AnimTrackSegments_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  Store32(base, self, kSegmentTrackVtable);
  const uint32_t out = Load32(base, self + 0x14);
  if (out != 0) {
    Virtual(ctx, base, out, 0, 1);
    Store32(base, self + 0x14, 0);
  }
  Call(sub_82205D58, ctx, base, self);
}

// AnimTrackSegments_Evaluate(track, target, time f1): finds the key for the time, fills the
// output object (+0x14) with the time into the segment (+8) and the key's segment, loop and land
// fields, and passes it to slot 0 of the target with the track's +8.
void Native_AnimTrackSegments_Evaluate(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, target = ctx.r4.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t count = Load32(base, self + 0xC);
  if (count == 0) return Ret(ctx, 0);
  ctx.r3.u64 = self;
  sub_82205DE8(ctx, base);
  const uint32_t index = ctx.r3.u32;
  const double time = ctx.f1.f64;  // f1 as the call left it; fsubs rounds the double difference
  const uint32_t keys = Load32(base, self + 0x10);
  const uint32_t key = Load32(base, keys + index * 4);
  const uint32_t last = Load32(base, keys + count * 4 - 4);
  const float zero = LoadF32(base, kZeroF);
  const float into = float(time - double(LoadF32(base, key + 4)));
  uint32_t from;
  if (into > zero) {
    const float length = LoadF32(base, key + 8);
    if (into >= length) {
      StoreF32(base, Load32(base, self + 0x14) + 8, float(time - double(length)));
    } else {
      StoreF32(base, Load32(base, self + 0x14) + 8, (LoadF32(base, kMinusOneF) / length) * into);
    }
    from = last;
  } else {
    StoreF32(base, Load32(base, self + 0x14) + 8, zero);
    from = key;
  }
  Store32(base, Load32(base, self + 0x14) + 0x14, Load32(base, from + 0x14));
  Store32(base, Load32(base, self + 0x14) + 0xC, Load32(base, from + 0xC));
  Store32(base, Load32(base, self + 0x14) + 0x10, Load32(base, from + 0x10));
  Virtual(ctx, base, target, 0, Load32(base, self + 0x14), Load32(base, self + 8));
}


// Allocates the key pointer array for count keys (+0x10, count at +0xC).
void AllocKeyArray(PPCContext& ctx, u8* base, uint32_t self, uint32_t count) {
  const uint64_t bytes = count > 0x3FFFFFFF ? ~0ull : uint64_t(count) << 2;
  Store32(base, self + 0x10, uint32_t(Call(sub_821DD698, ctx, base, bytes)));
  Store32(base, self + 0xC, count);
}

// AnimTrackSegments_Load(track, count, children): slot 3 of the segment track. Skips a leading
// "File" child, then makes one segment key from each of the next count children.
void Native_AnimTrackSegments_Load(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, children = ctx.r5.u32;
  uint32_t count = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  AllocKeyArray(ctx, base, self, count);
  uint32_t node = uint32_t(Call(sub_82123978, ctx, base, children));
  Call(sub_82123970, ctx, base, node);
  if (S32(Call(sub_8220A690, ctx, base, ctx.r3.u64, kStrFile)) == 0)
    node = uint32_t(Call(sub_82123980, ctx, base, children));
  for (uint32_t offset = 0; count != 0; --count, offset += 4) {
    const uint32_t key = uint32_t(Call(sub_822068D8, ctx, base, node));
    Store32(base, Load32(base, self + 0x10) + offset, key);
    node = uint32_t(Call(sub_82123980, ctx, base, children));
  }
  Ret(ctx, 1);
}

// AnimTrackEvent_Apply(track, target, value): slot 2 of the event track: target slot 0 with the
// value and the track's +8.
void Native_AnimTrackEvent_Apply(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, target = ctx.r4.u32;
  const uint64_t value = ctx.r5.u64;
  ctx.r3.u64 = target;
  ctx.r4.u64 = value;
  ctx.r5.u64 = Load32(base, self + 8);
  const uint32_t fn = Load32(base, Load32(base, target));
  rex::ppc::ResolveFunction(fn)(ctx, base);
}

// Loads count keys, one per child, with make(child).
void LoadKeys(PPCContext& ctx, u8* base, GuestFn make) {
  const uint32_t self = ctx.r3.u32, children = ctx.r5.u32;
  uint32_t count = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  AllocKeyArray(ctx, base, self, count);
  uint32_t node = uint32_t(Call(sub_82123978, ctx, base, children));
  for (uint32_t offset = 0; count != 0; --count, offset += 4) {
    const uint32_t key = uint32_t(Call(make, ctx, base, node));
    Store32(base, Load32(base, self + 0x10) + offset, key);
    node = uint32_t(Call(sub_82123980, ctx, base, children));
  }
  Ret(ctx, 1);
}
// AnimTrack_LoadEventKeys(track, count, children): keys with a time and a value.
void Native_AnimTrack_LoadEventKeys(PPCContext& ctx, u8* base) { LoadKeys(ctx, base, sub_82206B70); }
// AnimTrack_LoadTimeKeys(track, count, children): keys with only a time.
void Native_AnimTrack_LoadTimeKeys(PPCContext& ctx, u8* base) { LoadKeys(ctx, base, sub_82206C08); }

// A deleting destructor: sets the vtable (unless 0), runs the destructor body, frees the object
// if bit 0 of r4 is set, returns it.
void DeletingDestructor(PPCContext& ctx, u8* base, uint32_t vtable, GuestFn body) {
  const uint32_t self = ctx.r3.u32, flags = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (vtable != 0) Store32(base, self, vtable);
  Call(body, ctx, base, self, flags);
  if (flags & 1) Call(sub_821E88B8, ctx, base, self);
  RetU(ctx, self);
}
void Native_AnimTrackEvent_DeletingDestructor(PPCContext& ctx, u8* base) {
  DeletingDestructor(ctx, base, kEventTrackVtable, sub_82205D58);
}
void Native_AnimTrackType4_DeletingDestructor(PPCContext& ctx, u8* base) {
  DeletingDestructor(ctx, base, kType4TrackVtable, sub_82205D58);
}
void Native_AnimTrackType5_DeletingDestructor(PPCContext& ctx, u8* base) {
  DeletingDestructor(ctx, base, kType5TrackVtable, sub_82205D58);
}
void Native_AnimTrack_DeletingDestructor(PPCContext& ctx, u8* base) {
  DeletingDestructor(ctx, base, 0, sub_82205D58);
}
void Native_AnimTrackTransform_DeletingDestructor(PPCContext& ctx, u8* base) {
  DeletingDestructor(ctx, base, 0, sub_82205F00);
}
void Native_AnimTrackSegments_DeletingDestructor(PPCContext& ctx, u8* base) {
  DeletingDestructor(ctx, base, 0, sub_82206088);
}

// AnimTrackTransform_Constructor: type 1 (vtable 8201BF9C) with a 0x30-byte output key at +0x14.
void Native_AnimTrackTransform_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  Store32(base, self + 0x10, 0);
  Store32(base, self + 8, 1);
  Store32(base, self, kTransformTrackVtable);
  Store32(base, self + 0xC, 0);
  Store32(base, self + 0x14, NewKey(ctx, base, 0x30));
  RetU(ctx, self);
}

// AnimKey_DeletingDestructor: the key base (vtable 8201BF88) has nothing to destroy.
void Native_AnimKey_DeletingDestructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  Store32(base, self, kKeyVtable);
  if (ctx.r4.u32 & 1) Call(sub_821E88B8, ctx, base, self);
  RetU(ctx, self);
}

// AnimTrack_CreateFromXml(node): attribute 0 is the type (1 transform, 2 segments, 3 events,
// 4, 5 and 6 plain tracks), attribute 1 the key count; slot 3 of the new track loads the keys
// from the node's children. An unknown type uses whatever the frame held (as the original).
void Native_AnimTrack_CreateFromXml(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t type = XmlAttrInt(ctx, base, node, 0);
  uint32_t track = 0;
  auto plain = [&](uint32_t vtable) {
    const uint32_t t = uint32_t(Call(sub_821DD698, ctx, base, 0x14));
    if (t == 0) return 0u;
    Store32(base, t + 0x10, 0);
    Store32(base, t + 8, type);
    Store32(base, t, vtable);
    Store32(base, t + 0xC, 0);
    return t;
  };
  switch (type) {
    case 1: {
      const uint32_t t = uint32_t(Call(sub_821DD698, ctx, base, 0x18));
      track = t ? uint32_t(Call(sub_82206530, ctx, base, t)) : 0;
      break;
    }
    case 2: {
      const uint32_t t = uint32_t(Call(sub_821DD698, ctx, base, 0x18));
      track = t ? uint32_t(Call(sub_82205FE8, ctx, base, t)) : 0;
      break;
    }
    case 3: track = plain(kEventTrackVtable); break;
    case 4: track = plain(kType4TrackVtable); break;
    case 5:
    case 6: track = plain(kType5TrackVtable); break;
    default: track = Load32(base, frame.At(0x50)); break;
  }
  const uint32_t count = XmlAttrInt(ctx, base, node, 1);
  const uint32_t vtable = Load32(base, track);
  const uint32_t children = uint32_t(Call(sub_821239A0, ctx, base, node));
  CallAt(Load32(base, vtable + 0xC), ctx, base, track, count, children);
  RetU(ctx, track);
}

// Guest vectors: lvx/stvx (16-byte aligned), each register holding the bytes reversed.
void LoadV(const u8* base, uint32_t address, PPCVRegister& v) {
  const u8* p = base + (address & ~0xFu);
  for (int i = 0; i < 16; ++i) v.u8[i] = p[15 - i];
}
void StoreV(u8* base, uint32_t address, const PPCVRegister& v) {
  u8* p = base + (address & ~0xFu);
  for (int i = 0; i < 16; ++i) p[i] = v.u8[15 - i];
}
void SplatV(PPCVRegister& v, float f) {
  for (float& lane : v.f32) lane = f;
}

// AnimTrackTransform_Interpolate(track, target, key a, key b, time f1): slot 2 of the transform
// track. t = (time - a.time) / (b.time - a.time); the output key gets the position a*(1-t) + b*t
// (+0x10) and the slerp of the quaternions (+0x20, through 821C0C30), then goes to target slot 0.
void Native_AnimTrackTransform_Interpolate(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, target = ctx.r4.u32, a = ctx.r5.u32, b = ctx.r6.u32;
  Frame frame(ctx, base, 0x90);
  ctx.fpscr.DisableFlushMode();
  const float t_a = LoadF32(base, a + 4);
  const float t = float(ctx.f1.f64 - double(t_a)) / (LoadF32(base, b + 4) - t_a);
  StoreF32(base, frame.At(0x50), t);
  LoadV(base, b + 0x10, ctx.v63);
  LoadV(base, a + 0x10, ctx.v0);
  SplatV(ctx.v62, t);
  ctx.fpscr.SetFlushMode(ctx.vscr.nj);
  simde_mm_store_ps(ctx.v13.f32, simde_mm_mul_ps(simde_mm_load_ps(ctx.v63.f32), simde_mm_load_ps(ctx.v62.f32)));
  ctx.fpscr.DisableFlushModeUnconditional();
  const float u = LoadF32(base, kOneF) - t;
  StoreF32(base, frame.At(0x50), u);
  SplatV(ctx.v63, u);
  SplatV(ctx.v12, u);
  ctx.fpscr.SetFlushMode(ctx.vscr.nj);
  simde_mm_store_ps(ctx.v0.f32, simde_mm_add_ps(simde_mm_mul_ps(simde_mm_load_ps(ctx.v0.f32), simde_mm_load_ps(ctx.v12.f32)),
                                                simde_mm_load_ps(ctx.v13.f32)));
  ctx.fpscr.DisableFlushModeUnconditional();
  for (uint32_t i = 0; i < 4; ++i) StoreF32(base, frame.At(0x60 + i * 4), t);
  SplatV(ctx.v3, t);
  StoreV(base, Load32(base, self + 0x14) + 0x10, ctx.v0);
  LoadV(base, a + 0x20, ctx.v1);
  LoadV(base, b + 0x20, ctx.v2);
  ctx.f0.f64 = double(t);
  ctx.f13.f64 = double(u);
  sub_821C0C30(ctx, base);
  StoreV(base, Load32(base, self + 0x14) + 0x20, ctx.v1);
  Virtual(ctx, base, target, 0, Load32(base, self + 0x14), Load32(base, self + 8));
}

// Children of node with their names: fn(child, name) for each.
template <typename Fn>
void ForEachChild(PPCContext& ctx, u8* base, uint32_t node, Fn fn) {
  const uint32_t children = uint32_t(Call(sub_821239A0, ctx, base, node));
  for (uint32_t child = uint32_t(Call(sub_82123978, ctx, base, children)); child != 0;
       child = uint32_t(Call(sub_82123980, ctx, base, children))) {
    const uint32_t name = uint32_t(Call(sub_82123970, ctx, base, child));
    fn(child, name);
  }
}
bool NameIs(PPCContext& ctx, u8* base, uint32_t name, uint32_t literal) {
  return S32(Call(sub_8220A690, ctx, base, name, literal)) == 0;
}
uint32_t ChildValue(PPCContext& ctx, u8* base, uint32_t child) {
  return uint32_t(Call(sub_82123998, ctx, base, child));
}

// AnimSegmentKey_CreateFromXml(node): a 0x18-byte key: time (attribute 0), then the children
// Transition (+8, float), Segment (+0x14), Loop (+0xC) and Land (+0x10).
void Native_AnimSegmentKey_CreateFromXml(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0xA0);
  uint32_t key = uint32_t(Call(sub_821DD698, ctx, base, 0x18));
  if (key != 0) {
    const float zero = LoadF32(base, kZeroF);
    Store32(base, key + 0xC, 1);
    Store32(base, key, kKeyVtable);
    StoreF32(base, key + 4, zero);
    StoreF32(base, key + 8, zero);
    Store32(base, key + 0x10, 0);
  }
  XmlAttrFloatTo(ctx, base, node, key + 4);
  ForEachChild(ctx, base, node, [&](uint32_t child, uint32_t name) {
    if (NameIs(ctx, base, name, kStrTransition)) {
      Call(sub_821235A0, ctx, base, ChildValue(ctx, base, child));
      StoreF32(base, key + 8, float(ctx.f1.f64));
    } else if (NameIs(ctx, base, name, kStrSegment)) {
      Store32(base, key + 0x14, uint32_t(Call(sub_821235C8, ctx, base, ChildValue(ctx, base, child))));
    } else if (NameIs(ctx, base, name, kStrLoop)) {
      Store32(base, key + 0xC, uint32_t(Call(sub_821235C8, ctx, base, ChildValue(ctx, base, child))));
    } else if (NameIs(ctx, base, name, kStrLand)) {
      Store32(base, key + 0x10, uint32_t(Call(sub_821235C8, ctx, base, ChildValue(ctx, base, child))));
    }
  });
  RetU(ctx, key);
}

// AnimTransformKey_CreateFromXml(node): a 0x30-byte key: time, Position (+0x10, 3 floats),
// Quaternion (+0x20, 4 floats).
void Native_AnimTransformKey_CreateFromXml(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t key = NewKey(ctx, base, 0x30);
  XmlAttrFloatTo(ctx, base, node, key + 4);
  ForEachChild(ctx, base, node, [&](uint32_t child, uint32_t name) {
    if (NameIs(ctx, base, name, kStrPosition)) {
      Call(sub_821235F0, ctx, base, ChildValue(ctx, base, child), frame.At(0x50));
      for (uint32_t i = 0; i < 12; i += 4) Store32(base, key + 0x10 + i, Load32(base, frame.At(0x50 + i)));
    } else if (NameIs(ctx, base, name, kStrQuaternion)) {
      Call(sub_82123680, ctx, base, ChildValue(ctx, base, child), frame.At(0x60));
      for (uint32_t i = 0; i < 16; i += 4) Store32(base, key + 0x20 + i, Load32(base, frame.At(0x60 + i)));
    }
  });
  RetU(ctx, key);
}

// AnimEventKey_CreateFromXml(node): a 0xC-byte key: time and the value of the first child (+8).
void Native_AnimEventKey_CreateFromXml(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t key = NewKey(ctx, base, 0xC);
  XmlAttrFloatTo(ctx, base, node, key + 4);
  const uint32_t children = uint32_t(Call(sub_821239A0, ctx, base, node));
  const uint32_t first = uint32_t(Call(sub_82123978, ctx, base, children));
  Store32(base, key + 8, uint32_t(Call(sub_821235C8, ctx, base, ChildValue(ctx, base, first))));
  RetU(ctx, key);
}

// AnimTimeKey_CreateFromXml(node): an 8-byte key with only the time.
void Native_AnimTimeKey_CreateFromXml(PPCContext& ctx, u8* base) {
  const uint32_t node = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t key = NewKey(ctx, base, 8);
  XmlAttrFloatTo(ctx, base, node, key + 4);
  RetU(ctx, key);
}

// ================================================================================================
// Movie player, audio start-up, background music
// ================================================================================================

// Sf3Movie_StopPlayer(movie): stops the player at +0.
void Native_Sf3Movie_StopPlayer(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t player = Load32(base, self);
  if (player == 0 || S32(Call(sub_824146E8, ctx, base, player)) < 0) return Ret(ctx, kFail);
  Ret(ctx, 0);
}

// Sf3Movie_GetPositionMs(movie, out): the movie's audio position in milliseconds: samples played
// (from its source voice) * 1000 / sample rate.
void Native_Sf3Movie_GetPositionMs(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, out = ctx.r4.u32;
  Frame frame(ctx, base, 0x90);
  if (Load32(base, self) == 0) return Ret(ctx, kFail);
  if (S32(Call(sub_82419C40, ctx, base, Load32(base, self), frame.At(0x50))) < 0) return Ret(ctx, kFail);
  if (S32(Call(sub_824147C8, ctx, base, Load32(base, self), frame.At(0x60))) < 0) return Ret(ctx, kFail);
  if (S32(Call(sub_823F0F88, ctx, base, Load32(base, frame.At(0x50)), frame.At(0x54))) < 0)
    return Ret(ctx, kFail);
  const uint32_t samples = Load32(base, frame.At(0x54)) * 1000u;
  const uint32_t rate = Load32(base, frame.At(0x64));
  const uint32_t ms = rate ? samples / rate : 0;
  if (rate == 0) Trap(ctx, base);
  Store32(base, out, ms);
  Ret(ctx, 0);
}

// Sf3Movie_SetVolume(movie, volume f1): sets the volume of the movie's source voice.
void Native_Sf3Movie_SetVolume(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const double volume = ctx.f1.f64;
  Frame frame(ctx, base, 0x70);
  if (S32(Call(sub_82419C40, ctx, base, Load32(base, self), frame.At(0x50))) < 0) return Ret(ctx, kFail);
  ctx.f1.f64 = volume;
  Call(sub_823F0FE0, ctx, base, Load32(base, frame.At(0x50)));
  Ret(ctx, 0);
}

// Sf3Movie_IsOpen(movie): whether a player is open.
void Native_Sf3Movie_IsOpen(PPCContext& ctx, u8* base) { RetU(ctx, Load32(base, ctx.r3.u32) != 0); }

// Sf3Audio_Initialize(): XAudioInitialize with a 12-byte parameter block (+2 = 0x30, +4 =
// 8205CA10), then X3DAudioInitialize(speakers 0x3F, speed of sound 340.29, 8263FB40).
void Native_Sf3Audio_Initialize(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x70);
  const uint32_t params = frame.At(0x50);
  Store8(base, params, 0);
  Call(sub_82209D60, ctx, base, params + 1, 0, 0xB);
  Store8(base, params + 2, 0x30);
  Store32(base, params + 4, 0x8205CA10);
  ctx.r3.u64 = params;
  sub_823F11B0(ctx, base);
  if (S32(ctx.r3.u64) < 0) return Ret(ctx, kFail);
  ctx.r3.u64 = 0x3F;
  ctx.r5.u64 = 0x8263FB40;
  ctx.f1.f64 = double(LoadF32(base, 0x8201C030));
  sub_82414650(ctx, base);
  Ret(ctx, 0);
}

// Sf3Bgm_Constructor: no playlist, not playing.
void Native_Sf3Bgm_Constructor(PPCContext& ctx, u8* base) {
  Store32(base, ctx.r3.u32, 0);
  Store32(base, ctx.r3.u32 + 4, 0);
}

// Sf3Bgm_CreatePlaylist(bgm, name, songs, count): deletes the old playlist, builds count XMP
// song descriptors from the game's 0xC0C-byte song records (six 0x200-byte strings, two words,
// and a format word taken from the first record), and creates the title playlist into +0.
void Native_Sf3Bgm_CreatePlaylist(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, name = ctx.r4.u32, songs = ctx.r5.u32, count = ctx.r6.u32;
  Frame frame(ctx, base, 0x90);
  if (songs == 0) return Ret(ctx, kFail);
  if (Load32(base, self) != 0) {
    if (uint32_t(Call(sub_824F6440, ctx, base, Load32(base, self))) != 0) return Ret(ctx, kFail);
    Store32(base, self, 0);
  }
  const uint64_t bytes = count > 0x071C71C7 ? ~0ull : uint64_t(count * 0x24);
  const uint32_t list = uint32_t(Call(sub_821DD758, ctx, base, bytes));
  for (uint32_t i = 0; i < count; ++i) {
    const uint32_t d = list + i * 0x24, s = songs + i * 0xC0C;
    for (uint32_t k = 0; k < 6; ++k) Store32(base, d + k * 4, s + k * 0x200);
    Store32(base, d + 0x18, Load32(base, s + 0xC00));
    Store32(base, d + 0x1C, Load32(base, s + 0xC04));
    const int32_t format = S32(Load32(base, songs + 0xC08));
    if (format == 0) Store32(base, d + 0x20, 0);
    else if (format == 1) Store32(base, d + 0x20, 1);
  }
  const uint32_t result = uint32_t(Call(sub_824F6420, ctx, base, list, count, 0, name, 0, self));
  Call(sub_8220BCC8, ctx, base, list);
  Ret(ctx, result != 0 ? kFail : 0);
}

// 0 and 1 pass through; other values use the frame's +0x50 (as the original).
uint32_t ZeroOrOne(const u8* base, uint32_t v, uint32_t slot) { return v < 2 ? v : Load32(base, slot); }

// Sf3Bgm_SetPlaybackBehavior(bgm, mode, repeat): XMPSetPlaybackBehavior(mode, repeat, 0, 0).
void Native_Sf3Bgm_SetPlaybackBehavior(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r4.u32, b = ctx.r5.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t mode = ZeroOrOne(base, a, frame.At(0x50));
  const uint32_t repeat = ZeroOrOne(base, b, frame.At(0x50));
  Ret(ctx, uint32_t(Call(sub_824F6460, ctx, base, mode, repeat, 0, 0)) != 0 ? kFail : 0);
}

// Sf3Bgm_SetVolume(bgm, volume f1): XMPSetVolume(volume, no overlapped).
void Native_Sf3Bgm_SetVolume(PPCContext& ctx, u8* base) {
  Frame frame(ctx, base, 0x60);
  ctx.r4.u64 = 0;
  sub_824F6488(ctx, base);
  Ret(ctx, ctx.r3.u32 != 0 ? kFail : 0);
}

// Sf3Bgm_GetStatus(bgm, out): XMPGetStatus as 0 (idle), 1 (playing) or 2 (paused); a status of
// 3 or more leaves out alone.
void Native_Sf3Bgm_GetStatus(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  if (uint32_t(Call(sub_824F6478, ctx, base, frame.At(0x50))) != 0) return Ret(ctx, kFail);
  const uint32_t status = Load32(base, frame.At(0x50));
  if (status < 1) Store32(base, out, 0);
  else if (status == 1) Store32(base, out, 1);
  else if (status < 3) Store32(base, out, 2);
  Ret(ctx, 0);
}

// ================================================================================================
// RIFF chunks and WAV sounds
// ================================================================================================
//
// A chunk finder: +0 the chunk id, +4 the parent finder, +8 the data, +0xC its size; on success
// +0x10 the chunk's offset, +0x14 its size, and bit 0 of +0x18 set.

constexpr uint32_t kRiff = 0x52494646;
constexpr uint32_t kWave = 0x57415645;

// RiffChunk_Find(finder): searches the parent's chunk (after the form type for RIFF) or the
// data from the start.
void Native_RiffChunk_Find(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  uint32_t offset = 0;
  const uint32_t parent = Load32(base, c + 4);
  if (parent != 0) {
    offset = Load32(base, parent + 0x10);
    if (Load32(base, parent) == kRiff) offset += 4;
  }
  while (offset + 8 <= Load32(base, c + 0xC)) {
    const uint32_t at = Load32(base, c + 8) + offset;
    const uint32_t id = Load32(base, at);
    const uint32_t size = __builtin_bswap32(Load32(base, at + 4));
    if (Load32(base, c) == id) {
      Store32(base, c + 0x14, size);
      Store32(base, c + 0x10, offset + 8);
      Store32(base, c + 0x18, Load32(base, c + 0x18) | 1);
      return Ret(ctx, 0);
    }
    offset = size + offset + 8;
  }
  Ret(ctx, kFail);
}

// Sf3Wave_Read(wave, offset, dst, length, out length): copies from the data chunk (clipped to
// +0x150), swapping 16-bit samples of PCM; remembers the last buffer (+0x158, +0x15C).
void Native_Sf3Wave_Read(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, offset = ctx.r4.u32, dst = ctx.r5.u32, out = ctx.r7.u32;
  uint32_t length = ctx.r6.u32;
  Frame frame(ctx, base, 0x80);
  if (offset + length > Load32(base, self + 0x150)) length = Load32(base, self + 0x150) - offset;
  const uint32_t start = Load32(base, self + 0x14C);
  if (start + offset + length > Load32(base, self + 0x148)) return Ret(ctx, kFail);
  Call(sub_8220A910, ctx, base, dst, Load32(base, self + 0x144) + start + offset, length);
  if (Load16(base, self + 0x1F0) == 1 && Load16(base, self + 0x1FE) == 16) {
    for (uint32_t n = length >> 1, p = dst; n != 0; --n, p += 2)
      Store16(base, p, __builtin_bswap16(Load16(base, p)));
  }
  if (out != 0) Store32(base, out, length);
  Store32(base, self + 0x158, dst);
  Store32(base, self + 0x15C, length);
  Ret(ctx, 0);
}

// Sf3Wave_CreateVoice(wave, out voice): an XAudio source voice for the wave's format (channels
// +0x1F2, rate +0x1F4) with a six-channel output map, then submits the whole wave (+0x158).
void Native_Sf3Wave_CreateVoice(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, out = ctx.r4.u32;
  // Native output (sf3_sfx.h): 16-bit PCM plays through the native mixer; anything else (and
  // SF3_SFX_OUTPUT=xaudio) gets an XAudio voice as below.
  if (sf3::sfx::Enabled() && Load16(base, self + 0x1F0) == 1 && Load16(base, self + 0x1FE) == 16) {
    const uint32_t data = Load32(base, self + 0x158), bytes = Load32(base, self + 0x15C);
    const uint32_t handle = sf3::sfx::Create(base + data, bytes, Load16(base, self + 0x1F2),
                                             Load32(base, self + 0x1F4));
    if (handle != 0) {
      Store16(base, self + 0x1FE, 0x10);
      Store32(base, out, handle);
      return Ret(ctx, 0);
    }
  }
  Frame frame(ctx, base, 0x150);
  const uint32_t sp = frame.At(0);
  Call(sub_82209D60, ctx, base, sp + 0xA4, 0, 0x58);
  const uint16_t channels = Load16(base, self + 0x1F2);
  const uint32_t rate = Load32(base, self + 0x1F4);
  Store16(base, self + 0x1FE, 0x10);
  const float one = LoadF32(base, kOneF);
  Store8(base, sp + 0x50, 0);
  for (uint32_t i = 0; i < 6; ++i) StoreF32(base, sp + 0x54 + i * 8, one);
  Store8(base, sp + 0x51, 0);
  Store32(base, sp + 0xA8, rate);
  for (uint32_t i = 1; i < 6; ++i) {
    Store8(base, sp + 0x50 + i * 8, 0);
    Store8(base, sp + 0x51 + i * 8, uint8_t(i));
  }
  Store8(base, sp + 0x90, 6);
  Store32(base, sp + 0x94, sp + 0x50);
  Store8(base, sp + 0x88, 1);
  Store32(base, sp + 0x8C, sp + 0x80);
  Store32(base, sp + 0x80, 0);
  Store32(base, sp + 0x84, sp + 0x90);
  Store8(base, sp + 0xA0, 1);
  Store8(base, sp + 0xD9, 1);
  Store8(base, sp + 0xDA, 6);
  Store8(base, sp + 0xA4, uint8_t(channels));
  Store8(base, sp + 0xDB, 1);
  Store32(base, sp + 0xE8, sp + 0x88);
  // The original leaves r5..r8 holding the output map pointer, the rate, the channels and 3.
  if (S32(Call(sub_823F11B8, ctx, base, sp + 0xA0, out, sp + 0x88, rate, channels, 3)) < 0)
    return Ret(ctx, kFail);
  if (S32(Call(sub_823F0DC8, ctx, base, Load32(base, out), self + 0x158, 1)) < 0) return Ret(ctx, kFail);
  Ret(ctx, 0);
}

// Sf3Wave_Reset(wave): forgets the last buffer and the voice state.
void Native_Sf3Wave_Reset(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  Store8(base, self + 4, 0);
  Call(sub_82209D60, ctx, base, self + 0x158, 0, 0x58);
  Store32(base, self + 0x1B0, 0);
  Store32(base, self + 0x1B4, 0);
}

// Sf3Wave_ReadFormat(wave, out): the 0x28-byte format chunk, little-endian fields swapped,
// zero-padded when the chunk is shorter.
void Native_Sf3Wave_ReadFormat(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, out = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  if (out == 0) return Ret(ctx, kFail);
  const uint32_t offset = Load32(base, self + 0x130);
  if (offset + 0x28 > Load32(base, self + 0x12C)) return Ret(ctx, kFail);
  const uint32_t length = Load32(base, self + 0x134);
  Call(sub_8220A910, ctx, base, out, Load32(base, self + 0x128) + offset, 0x28);
  auto swap16 = [&](uint32_t a) { Store16(base, out + a, __builtin_bswap16(Load16(base, out + a))); };
  auto swap32 = [&](uint32_t a) { Store32(base, out + a, __builtin_bswap32(Load32(base, out + a))); };
  swap16(0); swap16(2); swap32(4); swap32(8); swap16(0xC); swap16(0xE);
  swap16(0x10); swap16(0x12); swap32(0x14); swap32(0x18); swap16(0x1C); swap16(0x1E);
  if (length < 0x28) Call(sub_82209D60, ctx, base, length + out, 0, 0x28 - length);
  Ret(ctx, 0);
}

// ================================================================================================
// Sound voices
// ================================================================================================
//
// Sf3Voice: +0 state (1 playing, 2 stopped), +4 name, +0x104 XAudio source voice, +0x108 played.

void Native_Sf3Voice_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Store8(base, self + 4, 0);
  Store32(base, self, 2);
  Store32(base, self + 0x104, 0);
  Store32(base, self + 0x108, 0);
}

// Sf3Voice_SetName(voice, name, source voice): copies the name and keeps the voice.
void Native_Sf3Voice_SetName(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, voice = ctx.r5.u32;
  uint32_t src = ctx.r4.u32;
  if (voice == 0) return Ret(ctx, kFail);
  for (uint32_t dst = self + 4;; ++src, ++dst) {
    const uint8_t c = Load8(base, src);
    Store8(base, dst, c);
    if (c == 0) break;
  }
  Store32(base, self + 0x104, voice);
  Ret(ctx, 0);
}

// Sf3Voice_Release(voice): releases the source voice and clears the name.
void Native_Sf3Voice_Release(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t voice = Load32(base, self + 0x104);
  if (voice != 0) {
    if (sf3::sfx::IsHandle(voice)) {
      sf3::sfx::Release(voice);
    } else if (S32(Call(sub_823F0CB0, ctx, base, voice)) < 0) {
      return Ret(ctx, kFail);
    }
    Store8(base, self + 4, 0);
    Store32(base, self + 0x104, 0);
    Store32(base, self + 0x108, 0);
  }
  Ret(ctx, 0);
}

// Calls fn(voice) with f1 as given; E_FAIL without a voice or on failure.
void VoiceSetVolume(PPCContext& ctx, u8* base, uint32_t voice) {
  Frame frame(ctx, base, 0x60);
  if (voice == 0) return Ret(ctx, kFail);
  if (sf3::sfx::IsHandle(voice)) {
    sf3::sfx::SetVolume(voice, float(ctx.f1.f64));
    return Ret(ctx, 0);
  }
  if (S32(Call(sub_823F0FE0, ctx, base, voice)) < 0) return Ret(ctx, kFail);
  Ret(ctx, 0);
}
void Native_Sf3Voice_SetVolume(PPCContext& ctx, u8* base) {
  VoiceSetVolume(ctx, base, Load32(base, ctx.r3.u32 + 0x104));
}

// Sf3Voice_Play(voice): starts a stopped voice.
void Native_Sf3Voice_Play(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t voice = Load32(base, self + 0x104);
  if (voice == 0 || Load32(base, self) != 2) return Ret(ctx, kFail);
  if (sf3::sfx::IsHandle(voice)) {
    sf3::sfx::Start(voice);
  } else if (S32(Call(sub_823F0E80, ctx, base, voice, 0)) < 0) {
    return Ret(ctx, kFail);
  }
  Store32(base, self, 1);
  Store32(base, self + 0x108, 1);
  Ret(ctx, 0);
}

// Sf3Voice_Stop(voice): stops a playing voice and releases it.
void Native_Sf3Voice_Stop(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t voice = Load32(base, self + 0x104);
  if (voice == 0 || Load32(base, self) != 1) return Ret(ctx, kFail);
  if (sf3::sfx::IsHandle(voice)) {
    sf3::sfx::Stop(voice);
  } else if (S32(Call(sub_823F0EC8, ctx, base, voice, 1)) < 0) {
    return Ret(ctx, kFail);
  }
  Call(sub_82207520, ctx, base, self);
  Store32(base, self, 2);
  Ret(ctx, 0);
}

// Sf3Voice_Update(voice): releases the voice once it has finished playing.
void Native_Sf3Voice_Update(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t voice = Load32(base, self + 0x104);
  if (voice == 0) return Ret(ctx, kFail);
  if (sf3::sfx::IsHandle(voice)) {
    if (!sf3::sfx::Playing(voice)) {
      Call(sub_82207520, ctx, base, self);
      Store32(base, self, 2);
    }
    return Ret(ctx, 0);
  }
  if (S32(Call(sub_823F0D18, ctx, base, voice, frame.At(0x50))) < 0) return Ret(ctx, kFail);
  if ((Load8(base, frame.At(0x50)) & 1) == 0) {
    Call(sub_82207520, ctx, base, self);
    Store32(base, self, 2);
  }
  Ret(ctx, 0);
}

// Releases an XAudio source voice or a native one (sf3_sfx.h).
void ReleaseVoice(PPCContext& ctx, u8* base, uint32_t voice) {
  if (sf3::sfx::IsHandle(voice)) {
    sf3::sfx::Release(voice);
    ctx.r3.u64 = 0;
  } else {
    Call(sub_823F0CB0, ctx, base, voice);
  }
}

// Submits an XAudio packet (+0 data, +4 bytes, +0x54 context) to a source voice or a native one.
int32_t SubmitPacket(PPCContext& ctx, u8* base, uint32_t voice, uint32_t packet, uint32_t flags) {
  if (sf3::sfx::IsHandle(voice)) {
    sf3::sfx::Submit(voice, base + Load32(base, packet), Load32(base, packet + 4),
                     Load32(base, packet + 0x54));
    ctx.r3.u64 = 0;
    return 0;
  }
  return S32(Call(sub_823F0DC8, ctx, base, voice, packet, flags));
}

// Sf3SourceVoice_Release(holder): releases the source voice at +4.
void Native_Sf3SourceVoice_Release(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t voice = Load32(base, self + 4);
  if (voice == 0) return RetU(ctx, 0);
  ReleaseVoice(ctx, base, voice);
  Store32(base, self + 4, 0);
}

// Sf3SourceVoice_SetVolume(holder, volume f1).
void Native_Sf3SourceVoice_SetVolume(PPCContext& ctx, u8* base) {
  VoiceSetVolume(ctx, base, Load32(base, ctx.r3.u32 + 4));
}

// ================================================================================================
// Wave bank streaming
// ================================================================================================
//
// Sf3WaveBank: +0/+4 reader and voice threads, +8 the file without buffering, +0xC with,
// +0x10 voices in use, two voices of 0x18 bytes at +0x14 (state +0: 0 free, 1 playing,
// 2 stopped; +4 source voice, +8 bank, +0xC slot, +0x10 entry, +0x14 started; the bank's
// +0x24 + slot*0x18 is the entry), per slot (s = 0, 1) the ring buffer [0x11+s], packets taken
// [0x13+s], bytes read [0x15+s], bytes played [0x17+s], whole entry in the buffer [0x21+s] and
// the slot's event [0x23+s] (word indexes), a vector of packet lengths per slot (+0x64 + s*16),
// the events +0x94 (quit voices), +0x98 (read), +0x9C (quit reader), the vector of slots to
// read (+0xA0), the lock (+0xB0), the file size (+0xCC), the bank header (+0xD0), bank data
// (+0xD4), entries (+0xD8, 0x18 bytes each), entry names (+0xDC, 64 bytes each), the slowest
// read (+0xE0 seconds, +0xE4 bytes).

uint32_t W(const u8* base, uint32_t bank, uint32_t index) { return Load32(base, bank + index * 4); }
void SetW(u8* base, uint32_t bank, uint32_t index, uint32_t v) { Store32(base, bank + index * 4, v); }
uint32_t EntryOf(const u8* base, uint32_t bank, uint32_t slot) { return Load32(base, bank + slot * 0x18 + 0x24); }
uint64_t Iterator(uint32_t container, uint32_t at) { return (uint64_t(container) << 32) | at; }

// Sf3WaveBankVoice_OnPacketDone(callback data): XAudio's packet callback. While the voice plays,
// a callback with no packet context marks the slot's whole entry as played; then the slot's
// event wakes the voice thread.
void Native_Sf3WaveBankVoice_OnPacketDone(PPCContext& ctx, u8* base) {
  const uint32_t data = ctx.r3.u32;
  const uint32_t voice = Load32(base, data);
  if (Load32(base, voice) != 1) return;
  if (Load32(base, data + 4) == 0) {
    const uint32_t bank = Load32(base, voice + 8), slot = Load32(base, voice + 0xC);
    SetW(base, bank, slot + 0x21, W(base, bank, slot + 0x21) | 1);
  }
  const uint32_t bank = Load32(base, voice + 8), slot = Load32(base, voice + 0xC);
  ctx.r3.u64 = W(base, bank, slot + 0x23);
  sub_823F13E0(ctx, base);
}

// Sf3WaveBankVoice_OnNothing: an empty callback.
void Native_Sf3WaveBankVoice_OnNothing(PPCContext&, u8*) {}

// Sf3WaveBankVoice_GetStatus(voice, out): state, entry length, packets taken, bytes read and
// played, whole flag, and the slowest read, under the bank's lock.
void Native_Sf3WaveBankVoice_GetStatus(PPCContext& ctx, u8* base) {
  const uint32_t voice = ctx.r3.u32, out = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  Store32(base, out, Load32(base, voice));
  if (Load32(base, voice) == 0) return;
  const uint32_t bank = Load32(base, voice + 8), slot = Load32(base, voice + 0xC);
  EnterCs(ctx, base, bank + 0xB0);
  Store32(base, out + 4, Load32(base, Load32(base, bank + 0xD8) + Load32(base, voice + 0x10) * 0x18 + 0xC));
  Store32(base, out + 8, W(base, bank, slot + 0x13));
  Store32(base, out + 0xC, W(base, bank, slot + 0x15));
  Store32(base, out + 0x10, W(base, bank, slot + 0x17));
  Store32(base, out + 0x18, Load32(base, bank + 0xE0));
  Store32(base, out + 0x1C, Load32(base, bank + 0xE4));
  Store32(base, out + 0x14, W(base, bank, slot + 0x21));
  LeaveCs(ctx, base, bank + 0xB0);
}

void Native_ReturnZero(PPCContext& ctx, u8*) { Ret(ctx, 0); }

// Sf3WaveBank_Close(bank): stops both threads, frees the tables, closes the files and events.
void Native_Sf3WaveBank_Close(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  if (Load32(base, bank + 0x9C) != 0) {
    Call(sub_823F13E0, ctx, base, Load32(base, bank + 0x9C));
    Call(sub_82181700, ctx, base, Load32(base, bank), ~0ull);
  }
  if (Load32(base, bank + 0x94) != 0) {
    Call(sub_823F13E0, ctx, base, Load32(base, bank + 0x94));
    Call(sub_82181700, ctx, base, Load32(base, bank + 4), ~0ull);
  }
  for (uint32_t field : {0xD0u, 0xD4u, 0xD8u, 0xDCu}) {
    if (Load32(base, bank + field) != 0) {
      Call(sub_8220BF38, ctx, base, Load32(base, bank + field));
      Store32(base, bank + field, 0);
    }
  }
  for (uint32_t field : {8u, 0xCu, 0u, 4u}) {
    if (Load32(base, bank + field) != 0) {
      Call(sub_82181708, ctx, base, Load32(base, bank + field));
      Store32(base, bank + field, 0);
    }
  }
  for (uint32_t field : {0x98u, 0x9Cu, 0x8Cu, 0x90u, 0x94u}) {
    if (Load32(base, bank + field) != 0) {
      Call(sub_823F13B8, ctx, base, Load32(base, bank + field));
      Store32(base, bank + field, 0);
    }
  }
}

// Sf3WaveBank_GetEntryCount(bank).
void Native_Sf3WaveBank_GetEntryCount(PPCContext& ctx, u8* base) {
  const uint32_t data = Load32(base, ctx.r3.u32 + 0xD4);
  RetU(ctx, data ? Load32(base, data + 4) : 0);
}

// Without bank data or entries, and no out pointer, the getters fail; otherwise they read the
// entry count from the bank data (as the original, even when it is missing).
bool NoBank(const u8* base, uint32_t bank, uint32_t out) {
  return Load32(base, bank + 0xD4) == 0 && Load32(base, bank + 0xD8) == 0 && out == 0;
}

// Sf3WaveBank_GetEntryFormat(bank, entry, out): decodes the entry's mini wave format (or the
// bank's compact one): +0 1 for 16-bit or 2 for 8-bit, +4 channels, +8 sample rate. Only PCM.
void Native_Sf3WaveBank_GetEntryFormat(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, entry = ctx.r4.u32, out = ctx.r5.u32;
  if (NoBank(base, bank, out)) return Ret(ctx, kFail);
  const uint32_t data = Load32(base, bank + 0xD4);
  if (entry >= Load32(base, data + 4)) return Ret(ctx, kFail);
  const uint32_t format = (Load32(base, data) & 0x20000)
                              ? Load32(base, data + 0x54)
                              : Load32(base, Load32(base, bank + 0xD8) + entry * 0x18 + 4);
  if (format & 3) return Ret(ctx, kFail);
  Store8(base, out, (format >> 31) ? 1 : 2);
  Store32(base, out + 8, (format >> 5) & 0x3FFFF);
  Store8(base, out + 4, (format >> 2) & 7);
  Ret(ctx, 0);
}

// Sf3WaveBank_GetEntryLength(bank, entry, out): the entry's data length.
void Native_Sf3WaveBank_GetEntryLength(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, entry = ctx.r4.u32, out = ctx.r5.u32;
  if (NoBank(base, bank, out)) return Ret(ctx, kFail);
  if (entry >= Load32(base, Load32(base, bank + 0xD4) + 4)) return Ret(ctx, kFail);
  Store32(base, out, Load32(base, Load32(base, bank + 0xD8) + entry * 0x18 + 0xC));
  Ret(ctx, 0);
}

// Sf3WaveBank_GetEntryName(bank, entry, out): a pointer to the entry's 64-byte name.
void Native_Sf3WaveBank_GetEntryName(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, entry = ctx.r4.u32, out = ctx.r5.u32;
  if (Load32(base, bank + 0xD0) == 0) return Ret(ctx, kFail);
  if (entry >= Load32(base, Load32(base, bank + 0xD4) + 4)) return Ret(ctx, kFail);
  const uint32_t names = Load32(base, bank + 0xDC);
  if (names == 0) return Ret(ctx, kFail);
  Store32(base, out, names + entry * 64);
  Ret(ctx, 0);
}

// Sf3WaveBank_GetDataOffset(bank, slot, position, out remaining): the file offset of a position
// in the slot's entry (looping), and the bytes left to the entry's end.
void Native_Sf3WaveBank_GetDataOffset(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, slot = ctx.r4.u32, position = ctx.r5.u32, out = ctx.r6.u32;
  if (Load32(base, bank + 0xD0) == 0 && S32(position) < 0) return Ret(ctx, 0);
  const uint32_t record = Load32(base, bank + 0xD8) + EntryOf(base, bank, slot) * 0x18;
  const uint32_t length = Load32(base, record + 0xC);
  const uint32_t loops = length ? position / length : 0;
  if (length == 0) Trap(ctx, base);
  const uint32_t into = position - loops * length;
  if (out != 0) Store32(base, out, length - into);
  RetU(ctx, Load32(base, record + 8) + Load32(base, Load32(base, bank + 0xD0) + 0x2C) + into);
}

// VectorDword_Allocate(count): operator new for count DWORDs. On overflow the original builds a
// bad_alloc it never throws.
void Native_VectorDword_Allocate(PPCContext& ctx, u8* base) {
  const uint32_t count = ctx.r3.u32;
  const uint64_t r4 = ctx.r4.u64;
  Frame frame(ctx, base, 0x70);
  if (count != 0 && 0xFFFFFFFFu / count < 4) {
    Store32(base, frame.At(0x54), 0);
    Store32(base, frame.At(0x50), 0x8201A6BC);
    Call(sub_821DE498, ctx, base, frame.At(0x50), r4);
    Store32(base, frame.At(0x50), 0x8201A6B0);
  }
  Call(sub_821DD698, ctx, base, uint64_t(count) << 2);
}

// ---- Movie player and background music, continued ----

// Sf3Movie_Close(movie): resets the D3D device state the movie used, releases the player and
// gives the music back to the player's own background music.
void Native_Sf3Movie_Close(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, self) != 0) {
    const uint32_t device = Load32(base, kDevice);
    Call(sub_82197708, ctx, base, device, 0, 0, 0x80000000u);
    Call(sub_821892D8, ctx, base, Load32(base, kDevice), 0, 0, 0, 0, 1);
    Call(sub_82189480, ctx, base, Load32(base, kDevice), 0);
    Call(sub_8218D5D8, ctx, base, Load32(base, kDevice), 0);
    Call(sub_8218D3C0, ctx, base, Load32(base, kDevice), 0);
    Call(sub_8218D0C0, ctx, base, Load32(base, kDevice), 0);
    if (S32(Call(sub_824146C8, ctx, base, Load32(base, self))) < 0) return Ret(ctx, kFail);
    Store32(base, self, 0);
    sub_824F6570(ctx, base);
  }
  Store32(base, self + 4, 0);
  Store32(base, self + 8, 0);
  Ret(ctx, 0);
}

// Sf3Movie_CloseIfFinished(movie): closes when the state (+8) is 0x10.
void Native_Sf3Movie_CloseIfFinished(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  if (Load32(base, self + 8) == 0x10) Call(sub_82207CD8, ctx, base, self, ctx.r4.u64);
  Ret(ctx, 0);
}

// Sf3Movie_RenderFrame(movie): renders the next frame until the player returns 0x16660026 (end
// of the movie), then counts frames at +8.
void Native_Sf3Movie_RenderFrame(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t player = Load32(base, self);
  if (player == 0) return Ret(ctx, kFail);
  if (S32(Load32(base, self + 4)) != 0x16660026) {
    Store32(base, self + 4, uint32_t(Call(sub_824146D8, ctx, base, player, 0, 0)));
    Call(sub_82188088, ctx, base, Load32(base, kDevice), 1);
  } else {
    Store32(base, self + 8, Load32(base, self + 8) + 1);
  }
  Ret(ctx, 0);
}

// Sf3Bgm_Play(bgm): plays the playlist from its first song.
void Native_Sf3Bgm_Play(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, self) == 0) return Ret(ctx, kFail);
  if (S32(Call(sub_82207060, ctx, base, self, frame.At(0x50))) < 0) return Ret(ctx, kFail);
  Call(sub_824F5D40, ctx, base, Load32(base, self), 0, 0);
  Store32(base, self + 4, 1);
  Ret(ctx, 0);
}

// Pauses or stops a playing playlist.
void BgmIfPlaying(PPCContext& ctx, u8* base, uint32_t frame_size, GuestFn fn, bool stop) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, frame_size);
  if (Load32(base, self) == 0) return Ret(ctx, kFail);
  if (S32(Call(sub_82207060, ctx, base, self, frame.At(0x50))) < 0) return Ret(ctx, kFail);
  if (S32(Load32(base, frame.At(0x50))) != 1) return Ret(ctx, kFail);
  Call(fn, ctx, base, 0);
  if (stop) Store32(base, self + 4, 0);
  Ret(ctx, 0);
}
void Native_Sf3Bgm_Pause(PPCContext& ctx, u8* base) { BgmIfPlaying(ctx, base, 0x60, sub_824F5DE8, false); }
void Native_Sf3Bgm_Stop(PPCContext& ctx, u8* base) { BgmIfPlaying(ctx, base, 0x70, sub_824F6450, true); }

// Sf3Bgm_TakeOverAndPlay(bgm): XMPOverrideBackgroundMusic, XMPRestoreBackgroundMusic, play.
void Native_Sf3Bgm_TakeOverAndPlay(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  if (uint32_t(Call(sub_824F6498, ctx, base, self)) != 0) return Ret(ctx, kFail);
  if (uint32_t(Call(sub_824F6570, ctx, base, 0)) != 0) return Ret(ctx, kFail);
  if (S32(Call(sub_82207E50, ctx, base, self)) < 0) return Ret(ctx, kFail);
  Ret(ctx, 0);
}

// Sf3Wave_Constructor: vtable 8201C034, everything cleared.
void Native_Sf3Wave_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  for (uint32_t off = 0x104; off <= 0x154; off += 4) Store32(base, self + off, 0);
  Store32(base, self, 0x8201C034);
  for (uint32_t off = 0x1B8; off <= 0x1EC; off += 4) Store32(base, self + off, 0);
  Store8(base, self + 4, 0);
  Call(sub_82209D60, ctx, base, self + 0x158, 0, 0x58);
  Store32(base, self + 0x1B0, 0);
  Store32(base, self + 0x1B4, 0);
  RetU(ctx, self);
}

// Sf3Wave_Load(wave, data, size): finds the RIFF, fmt, data, wsmp and lsmp chunks, checks the
// WAVE form type and reads the format into +0x1F0.
void Native_Sf3Wave_Load(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32, data = ctx.r4.u32, size = ctx.r5.u32;
  Frame frame(ctx, base, 0x90);
  if (data == 0) return Ret(ctx, kFail);
  const uint32_t riff = self + 0x104;
  auto finder = [&](uint32_t f, uint32_t id, uint32_t parent) {
    Store32(base, f, id);
    Store32(base, f + 4, parent);
    Store32(base, f + 8, data);
    Store32(base, f + 0xC, size);
  };
  finder(riff, kRiff, 0);
  finder(self + 0x120, 0x666D7420, riff);  // 'fmt '
  finder(self + 0x13C, 0x64617461, riff);  // 'data'
  finder(self + 0x1B8, 0x77736D70, riff);  // 'wsmp'
  finder(self + 0x1D4, 0x6C736D70, riff);  // 'lsmp'
  for (uint32_t f : {riff, self + 0x120u, self + 0x13Cu}) {
    if (S32(Call(sub_822070D8, ctx, base, f)) < 0) return;  // keeps the finder's result
  }
  Call(sub_822070D8, ctx, base, self + 0x1B8);
  Call(sub_822070D8, ctx, base, self + 0x1D4);
  const uint32_t offset = Load32(base, riff + 0x10);
  if (offset + 4 > Load32(base, riff + 0xC)) return Ret(ctx, kFail);
  if (Load32(base, Load32(base, riff + 8) + offset) != kWave) return Ret(ctx, kFail);
  if (S32(Call(sub_822073C0, ctx, base, self, self + 0x1F0)) < 0) return Ret(ctx, kFail);
  Ret(ctx, 0);
}

// Sf3Voice_Destroy: Sf3Voice_Release.
void Native_Sf3Voice_Destroy(PPCContext& ctx, u8* base) { sub_82207520(ctx, base); }

// Sf3WaveBankVoice_Setup(voice, bank, slot, entry): a new source voice for the entry's format
// with the packet callback 822077A0 (context: the voice); the voice is then stopped (2).
void Native_Sf3WaveBankVoice_Setup(PPCContext& ctx, u8* base) {
  const uint32_t voice = ctx.r3.u32, bank = ctx.r4.u32, slot = ctx.r5.u32, entry = ctx.r6.u32;
  Frame frame(ctx, base, 0xE0);
  if (bank == 0) return Ret(ctx, kFail);
  if (Load32(base, voice + 4) != 0) ReleaseVoice(ctx, base, Load32(base, voice + 4));
  const uint32_t init = frame.At(0x50);
  Store8(base, init, 0);
  Call(sub_82209D60, ctx, base, init + 4, 0, 0x58);
  if (S32(Call(sub_82207A58, ctx, base, bank, entry, init)) < 0) return Ret(ctx, kFail);
  Store32(base, init + 0x58, voice);
  Store8(base, init + 0x3B, 8);
  Store32(base, init + 0x50, 0x822077A0);
  // Native output (sf3_sfx.h): the entry's format (+0 1 for 16-bit, 2 for 8-bit, +4 channels,
  // +8 rate) makes a native streaming voice; the voice thread then reports its packets.
  const uint32_t native = sf3::sfx::Enabled() ? sf3::sfx::CreateStream(Load8(base, init + 4),
                                                                      Load32(base, init + 8),
                                                                      Load8(base, init) == 2 ? 8 : 16)
                                              : 0;
  if (native != 0) {
    Store32(base, voice + 4, native);
  } else if (S32(Call(sub_823F11B8, ctx, base, init, voice + 4)) < 0) {
    return Ret(ctx, kFail);
  }
  Store32(base, voice + 8, bank);
  Store32(base, voice + 0xC, slot);
  Store32(base, voice + 0x10, entry);
  Store32(base, voice, 2);
  Ret(ctx, 0);
}

// Sf3Movie_Destroy: Sf3Movie_Close.
void Native_Sf3Movie_Destroy(PPCContext& ctx, u8* base) { sub_82207CD8(ctx, base); }

// Sf3Movie_OpenFile(movie, path) and Sf3Movie_OpenMemory(movie, data, size): close the old
// movie, create a player on the D3D device into +0, and take the music over.
void Native_Sf3Movie_OpenFile(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const uint64_t path = ctx.r4.u64;
  Frame frame(ctx, base, 0x70);
  Call(sub_82207CD8, ctx, base, self, path);
  const uint64_t r = Call(sub_82415500, ctx, base, Load32(base, kDevice), path, self);
  if (S32(r) < 0) return Ret(ctx, kFail);
  Call(sub_824F6498, ctx, base, r);
  Ret(ctx, 0);
}
void Native_Sf3Movie_OpenMemory(PPCContext& ctx, u8* base) {
  const uint32_t self = ctx.r3.u32;
  const uint64_t data = ctx.r4.u64, size = ctx.r5.u64;
  Frame frame(ctx, base, 0x70);
  Call(sub_82207CD8, ctx, base, self, data, size);
  const uint64_t r = Call(sub_82415550, ctx, base, Load32(base, kDevice), data, size, self);
  if (S32(r) < 0) return Ret(ctx, kFail);
  Call(sub_824F6498, ctx, base, r);
  Ret(ctx, 0);
}

// VectorDword_Erase(out iterator, vector, iterator): removes one element, moving the rest down.
void Native_VectorDword_Erase(PPCContext& ctx, u8* base) {
  const uint32_t out = ctx.r3.u32, vec = ctx.r4.u32;
  const uint64_t it = ctx.r5.u64;
  const uint32_t caller_sp = ctx.r1.u32;
  Frame frame(ctx, base, 0x70);
  Store64(base, caller_sp + 0x20, it);
  const uint32_t at = uint32_t(it);
  const int32_t rest = S32(Load32(base, vec + 8) - (at + 4)) >> 2;
  if (rest > 0) Call(sub_8220F6F0, ctx, base, at, uint32_t(rest) << 2, at + 4, uint32_t(rest) << 2);
  const uint32_t end = Load32(base, vec + 8);
  Store64(base, out, it);
  Store32(base, vec + 8, end - 4);
  RetU(ctx, out);
}

// Sf3WaveBank_Destructor(bank): Sf3WaveBank_Close, frees the three vectors, releases the voices.
void Native_Sf3WaveBank_Destructor(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  Call(sub_822078F8, ctx, base, bank);
  if (Load32(base, bank + 0xA4) != 0) Call(sub_821E88B8, ctx, base, Load32(base, bank + 0xA4));
  Store32(base, bank + 0xA4, 0);
  Store32(base, bank + 0xA8, 0);
  Store32(base, bank + 0xAC, 0);
  for (uint32_t v : {bank + 0x78, bank + 0x68}) {
    if (Load32(base, v) != 0) Call(sub_821E88B8, ctx, base, Load32(base, v));
    Store32(base, v, 0);
    Store32(base, v + 4, 0);
    Store32(base, v + 8, 0);
  }
  for (uint32_t v : {bank + 0x30, bank + 0x18}) {
    if (Load32(base, v) != 0) {
      ReleaseVoice(ctx, base, Load32(base, v));
      Store32(base, v, 0);
    }
  }
}

// Finds value in the vector of DWORDs (vec: +4 begin, +8 end) the way the checked iterators
// of the original do, trapping where they would; returns the element's address or end.
uint32_t FindDword(PPCContext& ctx, u8* base, uint32_t vec, uint32_t it_slot, uint32_t value) {
  uint32_t at = Load32(base, vec + 4);
  if (at > Load32(base, vec + 8)) Trap(ctx, base);
  Store32(base, it_slot, vec);
  Store32(base, it_slot + 4, at);
  for (;;) {
    if (Load32(base, vec + 4) > Load32(base, vec + 8)) Trap(ctx, base);
    const uint32_t end = Load32(base, vec + 8);
    if (at == end) return at;
    if (at >= end) Trap(ctx, base);
    if (S32(Load32(base, at)) == S32(value)) return at;
    at += 4;
    Store32(base, it_slot + 4, at);
  }
}

// Sf3WaveBank_StartSlot(bank, slot): reads the start of the slot's entry into its ring buffer
// (all of it, rounded to 2 KB, when it fits), resets the slot's counters and drops the slot
// from the reader's queue.
void Native_Sf3WaveBank_StartSlot(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, slot = ctx.r4.u32;
  Frame frame(ctx, base, 0x90);
  if (Load32(base, bank + 0xD4) == 0 && Load32(base, bank + 8) == 0) return Ret(ctx, kFail);
  const uint32_t offset = uint32_t(Call(sub_82207BE8, ctx, base, bank, slot, 0, 0));
  Call(sub_82223860, ctx, base, Load32(base, bank + 8), offset, 0, 0);
  Call(sub_82207B48, ctx, base, bank, EntryOf(base, bank, slot), frame.At(0x58));
  uint32_t size = kRingSize, whole = 0;
  if (Load32(base, frame.At(0x58)) <= kRingSize) {
    whole = 1;
    size = (Load32(base, frame.At(0x58)) + 0x7FF) & ~0x7FFu;
  }
  Call(sub_82181DD8, ctx, base, Load32(base, bank + 8), W(base, bank, slot + 0x11), size, frame.At(0x50), 0);
  if (Load32(base, frame.At(0x50)) != size) return Ret(ctx, kFail);
  EnterCs(ctx, base, bank + 0xB0);
  SetW(base, bank, slot + 0x13, 0);
  SetW(base, bank, slot + 0x17, 0);
  SetW(base, bank, slot + 0x21, whole);
  SetW(base, bank, slot + 0x15, Load32(base, frame.At(0x50)));
  const uint32_t queue = bank + 0xA0;
  const uint32_t at = FindDword(ctx, base, queue, frame.At(0x58), slot);
  if (at != Load32(base, queue + 8))
    Call(sub_822083B8, ctx, base, frame.At(0x58), queue, Iterator(queue, at));
  LeaveCs(ctx, base, bank + 0xB0);
  Ret(ctx, 0);
}

// Sf3WaveBank_ReaderThread(bank): waits for the read event (or quit); reads the next chunk
// (at most 0x32000 bytes, to the end of the entry or the free part of the ring) for the slot
// at the head of the queue, through the unbuffered file when the offset and length are 2 KB
// aligned; then counts the bytes, drops the slot from the queue (resetting the read event when
// the queue is empty) and keeps the slowest read.
void Native_Sf3WaveBank_ReaderThread(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32;
  Frame frame(ctx, base, 0x120);
  const uint32_t sp = frame.At(0);
  const uint32_t queue = bank + 0xA0, lock = bank + 0xB0;
  while (S32(Call(sub_823F13F0, ctx, base, 2, bank + 0x98, 0, ~0ull, 0)) != 1) {
    EnterCs(ctx, base, lock);
    uint32_t head = Load32(base, queue + 4);
    if (head > Load32(base, queue + 8)) Trap(ctx, base);
    if (!(head < Load32(base, queue + 8))) Trap(ctx, base);
    const uint32_t slot = Load32(base, head);
    const uint32_t read = W(base, bank, slot + 0x15);
    const uint32_t ring_pos = read - (read / kRingSize) * kRingSize;
    uint32_t want = W(base, bank, slot + 0x17) - read + 0x2B000;
    if (want + ring_pos > kRingSize) want = kRingSize - ring_pos;
    const uint32_t overlapped = sp + 0x90;
    for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, overlapped + i, 0);
    Store32(base, sp + 0x98, uint32_t(Call(sub_82207BE8, ctx, base, bank, slot, read, sp + 0x50)));
    if (want > Load32(base, sp + 0x50)) want = Load32(base, sp + 0x50);
    if (want > 0x32000) want = 0x32000;
    const uint32_t dst = W(base, bank, slot + 0x11) + ring_pos;
    LeaveCs(ctx, base, lock);
    Call(sub_82223498, ctx, base, sp + 0x68);
    Call(sub_82207B48, ctx, base, bank, EntryOf(base, bank, slot), sp + 0x54);
    if (!(Load32(base, sp + 0x54) > W(base, bank, slot + 0x15))) want = 0;
    uint32_t file;
    if (((Load32(base, sp + 0x98) | want) & 0x7FF) != 0) {
      file = Load32(base, bank + 0xC);
    } else {
      Store32(base, sp + 0x98, Load32(base, sp + 0x98) & ~0x7FFu);
      file = Load32(base, bank + 8);
      want = (want + 0x7FF) & ~0x7FFu;
    }
    Call(sub_82181DD8, ctx, base, file, dst, want, sp + 0x58, overlapped);
    Call(sub_82223498, ctx, base, sp + 0x78);
    if (want == 0) continue;
    EnterCs(ctx, base, lock);
    const uint32_t played = W(base, bank, slot + 0x17);
    const uint32_t total = W(base, bank, slot + 0x15) + want;
    SetW(base, bank, slot + 0x15, total);
    if (played > 0x70000000) {
      SetW(base, bank, slot + 0x17, played - 0x70000000);
      SetW(base, bank, slot + 0x15, total - 0x70000000);
      SetW(base, bank, slot + 0x13, W(base, bank, slot + 0x13) - 0x70000000);
    }
    head = Load32(base, queue + 4);
    if (head > Load32(base, queue + 8)) Trap(ctx, base);
    Store32(base, sp + 0x64, head);
    Store32(base, sp + 0x60, queue);
    Call(sub_822083B8, ctx, base, sp + 0x88, queue, Iterator(queue, head));
    head = Load32(base, queue + 4);
    if (head == 0 || (S32(Load32(base, queue + 8) - head) >> 2) == 0)
      Call(sub_823D4C30, ctx, base, Load32(base, bank + 0x98));
    Call(sub_82223670, ctx, base, sp + 0x70);
    const int64_t elapsed = int64_t(Load64(base, sp + 0x78) - Load64(base, sp + 0x68));
    Store64(base, sp + 0x80, uint64_t(elapsed));
    const float frequency = float(double(int64_t(Load64(base, sp + 0x70))));
    const float seconds = float(double(elapsed)) / frequency;
    if (!(LoadF32(base, bank + 0xE0) >= seconds)) {
      StoreF32(base, bank + 0xE0, seconds);
      Store32(base, bank + 0xE4, want);
    }
    LeaveCs(ctx, base, lock);
  }
  Ret(ctx, 0);
}

// Sf3WaveBankVoice_Finish(voice): stops a playing voice, clears its packet vector and reloads
// the start of its entry.
void Native_Sf3WaveBankVoice_Finish(PPCContext& ctx, u8* base) {
  const uint32_t voice = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  if (Load32(base, voice + 8) == 0 || Load32(base, voice) != 1) return Ret(ctx, kFail);
  Store32(base, voice, 2);
  if (const uint32_t source = Load32(base, voice + 4); sf3::sfx::IsHandle(source)) {
    sf3::sfx::Flush(source);
    sf3::sfx::Stop(source);
  } else {
    Call(sub_823F0E28, ctx, base, source);
    if (S32(Call(sub_823F0EC8, ctx, base, source, 0)) < 0) return Ret(ctx, kFail);
  }
  Call(sub_821F0288, ctx, base, Load32(base, voice + 8) + Load32(base, voice + 0xC) * 16 + 0x64);
  Call(sub_822084B8, ctx, base, Load32(base, voice + 8), Load32(base, voice + 0xC));
  Store32(base, voice + 0x14, 0);
  Ret(ctx, 0);
}

// Sf3WaveBank_Play(bank, entry, out voice): takes a free voice slot (two at most), sets it up
// for the entry and loads the entry's start; without a free slot it returns 0 and no voice.
void Native_Sf3WaveBank_Play(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, entry = ctx.r4.u32, out = ctx.r5.u32;
  Frame frame(ctx, base, 0x80);
  if (NoBank(base, bank, out)) return Ret(ctx, kFail);
  if (entry >= Load32(base, Load32(base, bank + 0xD4) + 4)) return Ret(ctx, kFail);
  if (Load32(base, bank + 0x10) >= 2) return Ret(ctx, kFail);
  uint32_t slot = 0;
  while (Load32(base, bank + 0x14 + slot * 0x18) != 0) {
    if (++slot >= 2) return Ret(ctx, 0);
  }
  const uint32_t voice = bank + 0x14 + slot * 0x18;
  Call(sub_82208230, ctx, base, voice, bank, slot, entry);
  Call(sub_822084B8, ctx, base, bank, slot);
  Store32(base, bank + 0x10, Load32(base, bank + 0x10) + 1);
  Store32(base, out, voice);
  Ret(ctx, 0);
}

// Sf3WaveBank_Restart(bank, slot, entry): sets a stopped voice up again for an entry.
void Native_Sf3WaveBank_Restart(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, slot = ctx.r4.u32, entry = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  if (Load32(base, bank + 0xD4) == 0 && Load32(base, bank + 8) == 0) return Ret(ctx, kFail);
  if (entry >= Load32(base, Load32(base, bank + 0xD4) + 4)) return Ret(ctx, kFail);
  if (slot >= 2) return Ret(ctx, kFail);
  const uint32_t voice = bank + 0x14 + slot * 0x18;
  if (Load32(base, voice) == 2) {
    Call(sub_82208230, ctx, base, voice, bank, slot, entry);
    Call(sub_822084B8, ctx, base, bank, slot);
  }
  Ret(ctx, 0);
}

// Sf3WaveBank_Constructor(bank): clears the voices, vectors, tables and the voice count.
void Native_Sf3WaveBank_Constructor(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32;
  for (uint32_t v = bank + 0x14; v <= bank + 0x2C; v += 0x18) {
    Store32(base, v + 4, 0);
    Store32(base, v + 8, 0);
    Store32(base, v, 0);
    Store32(base, v + 0x14, 0);
  }
  for (uint32_t v = bank + 0x6C; v <= bank + 0x7C; v += 0x10) {
    Store32(base, v - 4, 0);
    Store32(base, v, 0);
    Store32(base, v + 4, 0);
  }
  for (uint32_t off : {0xA4u, 0xA8u, 0xACu, 0xCCu, 0xD0u, 0xD4u, 0xD8u, 0xDCu, 0x10u}) Store32(base, bank + off, 0);
}

// VectorDword_PushBack(vector, value pointer): stores in place when there is room, otherwise
// inserts at the end (growing the buffer).
void Native_VectorDword_PushBack(PPCContext& ctx, u8* base) {
  const uint32_t vec = ctx.r3.u32, value = ctx.r4.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t begin = Load32(base, vec + 4);
  const uint32_t size = begin ? uint32_t(S32(Load32(base, vec + 8) - begin) >> 2) : 0;
  if (begin != 0 && size < uint32_t(S32(Load32(base, vec + 0xC) - begin) >> 2)) {
    const uint32_t end = Load32(base, vec + 8);
    Store32(base, end, Load32(base, value));
    Store32(base, vec + 8, end + 4);
    return;
  }
  const uint32_t end = Load32(base, vec + 8);
  if (begin > end) Trap(ctx, base);
  Store32(base, frame.At(0x50), vec);
  Store32(base, frame.At(0x54), end);
  Call(sub_82208E98, ctx, base, frame.At(0x58), vec, Iterator(vec, end), value);
}

// Sf3WaveBank_NextPacket(bank, slot, out length, out pointer): the next packet (at most 2 KB,
// not past the ring's end) of the slot's ring, recorded in the slot's packet vector; a whole
// entry comes as one packet; length 0 when nothing has been read yet.
void Native_Sf3WaveBank_NextPacket(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, slot = ctx.r4.u32, out_len = ctx.r5.u32, out_ptr = ctx.r6.u32;
  Frame frame(ctx, base, 0x90);
  const uint32_t lock = bank + 0xB0;
  EnterCs(ctx, base, lock);
  if (W(base, bank, slot + 0x21) != 0) {
    Call(sub_82207B48, ctx, base, bank, EntryOf(base, bank, slot), out_len);
    Store32(base, out_ptr, W(base, bank, slot + 0x11));
  } else {
    const uint32_t taken = W(base, bank, slot + 0x13);
    const uint32_t avail = W(base, bank, slot + 0x15) - taken;
    if (avail == 0) {
      LeaveCs(ctx, base, lock);
      Store32(base, out_len, 0);
      return Ret(ctx, 0);
    }
    const uint32_t pos = taken - (taken / kRingSize) * kRingSize;
    uint32_t n = pos + avail > kRingSize ? kRingSize - pos : avail;
    if (n > kPacketSize) n = kPacketSize;
    Store32(base, frame.At(0x50), n);
    Store32(base, out_ptr, W(base, bank, slot + 0x11) + pos);
    Store32(base, out_len, n);
    SetW(base, bank, slot + 0x13, W(base, bank, slot + 0x13) + n);
    Call(sub_82208FF0, ctx, base, bank + slot * 16 + 0x64, frame.At(0x50));
  }
  LeaveCs(ctx, base, lock);
  Ret(ctx, 0);
}

// Sf3WaveBank_NextPacketOrSilence(bank, slot, out length, out pointer): the next packet, or,
// when the reader has fallen behind, 2 KB of silence from the ring (skipping that much). For a
// whole entry it fails without leaving the lock (as the original; it is never called then).
void Native_Sf3WaveBank_NextPacketOrSilence(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, slot = ctx.r4.u32, out_len = ctx.r5.u32, out_ptr = ctx.r6.u32;
  Frame frame(ctx, base, 0xA0);
  const uint32_t lock = bank + 0xB0;
  EnterCs(ctx, base, lock);
  if (W(base, bank, slot + 0x21) != 0) return Ret(ctx, kFail);
  const uint32_t taken = W(base, bank, slot + 0x13);
  if (W(base, bank, slot + 0x15) != taken) {
    LeaveCs(ctx, base, lock);
    ctx.r3.u64 = Call(sub_82209090, ctx, base, bank, slot, out_len, out_ptr);
    return;
  }
  const uint32_t pos = taken - (taken / kRingSize) * kRingSize;
  uint32_t n = pos + kPacketSize > kRingSize ? kRingSize - pos : kPacketSize;
  if (n > kPacketSize) n = kPacketSize;
  Store32(base, frame.At(0x50), n);
  SetW(base, bank, slot + 0x13, taken + kPacketSize);
  SetW(base, bank, slot + 0x15, taken + kPacketSize);
  Store32(base, out_ptr, W(base, bank, slot + 0x11) + pos);
  Store32(base, out_len, n);
  Call(sub_82208FF0, ctx, base, bank + slot * 16 + 0x64, frame.At(0x50));
  LeaveCs(ctx, base, lock);
  Call(sub_82209D60, ctx, base, W(base, bank, slot + 0x11) + pos, 0, n);
  Ret(ctx, 0);
}

// Sf3WaveBank_PacketDone(bank, slot, length): counts the played bytes; when less than 0x1B800
// bytes are buffered, queues the slot for the reader (once) and wakes it. For a whole entry it
// returns without leaving the lock (as the original; it is never called then).
void Native_Sf3WaveBank_PacketDone(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, slot = ctx.r4.u32, length = ctx.r5.u32;
  const uint32_t caller_sp = ctx.r1.u32;
  Frame frame(ctx, base, 0x80);
  Store32(base, caller_sp + 0x1C, slot);
  const uint32_t lock = bank + 0xB0;
  EnterCs(ctx, base, lock);
  if (W(base, bank, slot + 0x21) != 0) return;
  SetW(base, bank, slot + 0x17, W(base, bank, slot + 0x17) + length);
  if (W(base, bank, slot + 0x15) - W(base, bank, slot + 0x13) < 0x1B800) {
    const uint32_t queue = bank + 0xA0;
    uint32_t at = Load32(base, queue + 4);
    if (at > Load32(base, queue + 8)) Trap(ctx, base);
    Store32(base, frame.At(0x50), queue);
    Store32(base, frame.At(0x54), at);
    if (Load32(base, queue + 4) > Load32(base, queue + 8)) Trap(ctx, base);
    for (;;) {
      const uint32_t end = Load32(base, queue + 8);
      if (at == end) break;
      if (at >= end) Trap(ctx, base);
      if (S32(Load32(base, at)) == S32(slot)) break;
      at += 4;
    }
    if (at == Load32(base, queue + 8)) Call(sub_82208FF0, ctx, base, queue, caller_sp + 0x1C);
    Call(sub_823F13E0, ctx, base, Load32(base, bank + 0x98));
  }
  LeaveCs(ctx, base, lock);
}

// Sf3WaveBank_VoiceThread(bank): waits on the two slot events (or quit); for a streaming slot
// drops the oldest packet, counts it as played and submits the next packet (or silence); a
// whole entry that finished stops its voice.
//
// With native voices (sf3_sfx.h) nothing calls the packet callback, so the thread waits at most
// 5 ms and does the callback's work itself for each packet the mixer has played: a packet without
// context marks the whole entry as played, and while the voice plays each packet is serviced as
// a wake of its slot's event would be.
void Native_Sf3WaveBank_VoiceThread(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32;
  Frame frame(ctx, base, 0x110);
  const uint32_t sp = frame.At(0);
  const bool native = sf3::sfx::Enabled();
  auto service = [&](uint32_t slot) {
    const uint32_t voice = bank + 0x14 + slot * 0x18;
    if (W(base, bank, slot + 0x21) != 0) {
      Call(sub_82208938, ctx, base, voice);
      return;
    }
    const uint32_t vec = bank + slot * 16 + 0x64;
    const uint32_t front = Load32(base, vec + 4);
    if (front > Load32(base, vec + 8)) Trap(ctx, base);
    if (!(front < Load32(base, vec + 8))) Trap(ctx, base);
    const uint32_t played = Load32(base, front);
    const uint32_t begin = Load32(base, vec + 4);
    Store32(base, sp + 0x50, played);
    if (begin > Load32(base, vec + 8)) Trap(ctx, base);
    Store32(base, sp + 0x5C, begin);
    Store32(base, sp + 0x58, vec);
    Call(sub_822083B8, ctx, base, sp + 0x60, vec, Iterator(vec, begin));
    Call(sub_822092E0, ctx, base, bank, slot, played);
    Store32(base, sp + 0x70, 0);
    Call(sub_82209D60, ctx, base, sp + 0x74, 0, 0x54);
    Call(sub_82209090, ctx, base, bank, slot, sp + 0x50, sp + 0x70);
    uint32_t length = Load32(base, sp + 0x50);
    if (length != 0) {
      Store32(base, sp + 0xC4, length);
    } else {
      Call(sub_822091B8, ctx, base, bank, slot, sp + 0x50, sp + 0x70);
      length = Load32(base, sp + 0x50);
      Store32(base, sp + 0xC4, 0);
    }
    Store32(base, sp + 0x74, length);
    SubmitPacket(ctx, base, Load32(base, voice + 4), sp + 0x70, 0);
  };
  for (;;) {
    const uint32_t slot =
        uint32_t(Call(sub_823F13F0, ctx, base, 3, bank + 0x8C, 0, native ? 5ull : ~0ull, 0));
    if (slot == 2) break;
    if (slot < 2) service(slot);
    if (!native) continue;
    for (uint32_t s = 0; s < 2; ++s) {
      const uint32_t voice = bank + 0x14 + s * 0x18;
      uint32_t context;
      while (sf3::sfx::IsHandle(Load32(base, voice + 4)) &&
             sf3::sfx::PopDone(Load32(base, voice + 4), &context)) {
        if (Load32(base, voice) != 1) continue;
        if (context == 0) SetW(base, bank, s + 0x21, W(base, bank, s + 0x21) | 1);
        service(s);
      }
    }
  }
  Ret(ctx, 0);
}

// Sf3WaveBankVoice_Start(voice): submits the first packets (one for a whole entry, else eight)
// and starts the voice.
void Native_Sf3WaveBankVoice_Start(PPCContext& ctx, u8* base) {
  const uint32_t voice = ctx.r3.u32;
  Frame frame(ctx, base, 0x100);
  const uint32_t sp = frame.At(0);
  if (Load32(base, voice + 8) == 0 || Load32(base, voice) != 2) return Ret(ctx, kFail);
  Store32(base, sp + 0x80, 0);
  Call(sub_82209D60, ctx, base, sp + 0x84, 0, 0x54);
  Call(sub_822077F8, ctx, base, voice, sp + 0x60);
  const uint32_t count = (Load32(base, sp + 0x74) & 1) ? 1 : 8;
  for (uint32_t i = 0; i < count; ++i) {
    Call(sub_82209090, ctx, base, Load32(base, voice + 8), Load32(base, voice + 0xC), sp + 0x50, sp + 0x80);
    const uint32_t length = Load32(base, sp + 0x50);
    if (length == 0) return Ret(ctx, kFail);
    Store32(base, sp + 0x84, length);
    Store32(base, sp + 0xD4, length);
    if (SubmitPacket(ctx, base, Load32(base, voice + 4), sp + 0x80, 0) < 0) return Ret(ctx, kFail);
  }
  if (const uint32_t source = Load32(base, voice + 4); sf3::sfx::IsHandle(source)) {
    sf3::sfx::Start(source);
  } else if (S32(Call(sub_823F0E80, ctx, base, source, 0)) < 0) {
    return Ret(ctx, kFail);
  }
  Store32(base, voice, 1);
  Store32(base, voice + 0x14, 1);
  Ret(ctx, 0);
}

// Sf3WaveBank_Open(bank, path): opens the bank file twice (buffered, and unbuffered for 2 KB
// aligned reads), reads the 'WBND' header, bank data, entries and names, sets up the two ring
// buffers (825E8B40), the events and the lock, and starts the reader and voice threads.
void Native_Sf3WaveBank_Open(PPCContext& ctx, u8* base) {
  const uint32_t bank = ctx.r3.u32, path = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  const uint32_t got = frame.At(0x50);
  if (path == 0) return Ret(ctx, kFail);
  ctx.r9.u64 = 0;
  const uint32_t buffered = uint32_t(Call(sub_82181F60, ctx, base, path, 0x80000000u, 1, 0, 3, 0));
  Store32(base, bank + 0xC, buffered);
  if (S32(buffered) == -1) return Ret(ctx, kFail);
  ctx.r9.u64 = 0;
  const uint32_t direct = uint32_t(Call(sub_82181F60, ctx, base, path, 0x80000000u, 1, 0, 3, 0x20000000u));
  Store32(base, bank + 8, direct);
  if (S32(direct) == -1) return Ret(ctx, kFail);
  Store32(base, bank + 0xCC, uint32_t(Call(sub_82182328, ctx, base, direct, 0)));
  auto read_table = [&](uint32_t field, uint32_t size) {
    const uint32_t p = uint32_t(Call(sub_8220BCD0, ctx, base, size));
    Store32(base, bank + field, p);
    if (p == 0) return false;
    Call(sub_82181DD8, ctx, base, Load32(base, bank + 0xC), p, size, got, 0);
    return Load32(base, got) == size;
  };
  if (!read_table(0xD0, 0x34)) return Ret(ctx, kFail);
  const uint32_t header = Load32(base, bank + 0xD0);
  if (header == 0 || Load32(base, header) != 0x444E4257) return Ret(ctx, kFail);
  if (!read_table(0xD4, Load32(base, header + 0x10))) return Ret(ctx, kFail);
  if (Load32(base, Load32(base, bank + 0xD4)) == 0) return Ret(ctx, kFail);
  if (!read_table(0xD8, Load32(base, Load32(base, bank + 0xD0) + 0x18))) return Ret(ctx, kFail);
  const uint32_t names = Load32(base, Load32(base, bank + 0xD0) + 0x28);
  if (names != 0 && !read_table(0xDC, names)) return Ret(ctx, kFail);
  for (uint32_t i = 0; i < 2; ++i) {
    SetW(base, bank, 0x11 + i, 0x825E8B40 + i * kRingSize);
    Store32(base, bank + 0x8C + i * 4, uint32_t(Call(sub_823F1338, ctx, base, 0, 0)));
  }
  for (uint32_t field : {0x94u, 0x98u, 0x9Cu}) Store32(base, bank + field, uint32_t(Call(sub_823F1338, ctx, base, 0, 0)));
  ctx.r3.u64 = bank + 0xB0;
  __imp__RtlInitializeCriticalSection(ctx, base);
  Store32(base, bank, uint32_t(Call(sub_82181750, ctx, base, 0, 0, 0x82208680, bank, 0, 0)));
  Call(sub_82182F08, ctx, base, Load32(base, bank), 1);
  Store32(base, bank + 4, uint32_t(Call(sub_82181750, ctx, base, 0, 0, 0x82209450, bank, 0, 0)));
  Call(sub_82182F08, ctx, base, Load32(base, bank + 4), 1);
  Ret(ctx, 0);
}

// ================================================================================================
// Self-test (SF3_NATIVE_SOUND=check)
// ================================================================================================
//
// On the first call of Sf3Audio_Initialize, a 256 KB region of guest memory gets random inputs
// for each testable function; the function runs once as the recompiled original and once
// natively from the same bytes and registers, and the region and the result must match. Calls
// out of the range reach the originals in both runs. Functions with outside effects (XAudio,
// XMP, files, threads, the D3D device, allocation) are not in it.

struct Rng {
  uint64_t s;
  uint32_t Next() {
    s ^= s << 13;
    s ^= s >> 7;
    s ^= s << 17;
    return uint32_t(s >> 21);
  }
  uint32_t Below(uint32_t n) { return n ? Next() % n : 0; }
  bool Chance(uint32_t percent) { return Below(100) < percent; }
  float Float(float lo, float hi) { return lo + (hi - lo) * float(Next() & 0xFFFFFF) / float(0x1000000); }
};

using NativeFn = void (*)(PPCContext&, u8*);

struct Tester {
  PPCContext& ctx;
  u8* base;
  uint32_t region;
  uint32_t size;
  Rng rng;
  std::vector<u8> before, after;
  int cases = 0, failures = 0;

  void Fill(uint32_t at, uint32_t bytes) {
    for (uint32_t i = 0; i < bytes; ++i) Store8(base, at + i, uint8_t(rng.Next()));
  }

  // Runs one case: setup has written the region and the argument registers.
  bool Run(const char* name, GuestFn original, NativeFn native, bool result) {
    ++cases;
    const PPCContext args = ctx;
    before.assign(base + region, base + region + size);
    original(ctx, base);
    const uint64_t r3 = ctx.r3.u64;
    after.assign(base + region, base + region + size);
    std::memcpy(base + region, before.data(), size);
    ctx = args;
    native(ctx, base);
    const uint64_t n3 = ctx.r3.u64;
    ctx = args;
    bool same = !result || uint32_t(r3) == uint32_t(n3);
    uint32_t first = size;
    for (uint32_t i = 0; i < size; ++i) {
      if (after[i] != base[region + i]) {
        first = i;
        break;
      }
    }
    if (first != size) same = false;
    if (!same && failures++ < 20) {
      REXLOG_WARN("[sf3 sound] self-test: {} differs (case {}): r3 {:08X} / {:08X}, first byte at +{:X} "
                  "{:02X} / {:02X}",
                  name, cases, uint32_t(r3), uint32_t(n3), first, first < size ? after[first] : 0,
                  first < size ? base[region + first] : 0);
    }
    return same;
  }
};

void SoundSelfTest(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  constexpr uint32_t kSize = 0x40000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kSize + 0x100));
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const char* seed_env = std::getenv("SF3_SOUND_TEST_SEED");
  Tester t{ctx, base, R, kSize, Rng{seed_env ? std::strtoull(seed_env, nullptr, 0) | 1 : 0x5EED5EEDull}};
  const uint32_t event = uint32_t(Call(sub_823F1338, ctx, base, 0, 0));
  const int kRounds = 400;
  std::memset(base + R, 0, kSize);

  // RiffChunk_Find: chunk lists with known and random ids, a RIFF or other parent, or none.
  REXLOG_INFO("[sf3 sound] self-test part 1: {} cases so far", t.cases);
  const uint32_t ids[] = {kRiff, 0x666D7420, 0x64617461, 0x77736D70, 0x6C736D70};
  for (int i = 0; i < kRounds; ++i) {
    const uint32_t data = R + 0x1000, finder = R + 0x140, parent = R + 0x100;
    // Chunks from the offset the search starts at, to past the largest size (a random length could
    // wrap the offset and loop forever, in the original too).
    std::memset(base + data, 0, 0xA00);
    const bool has_parent = t.rng.Chance(70), riff_parent = t.rng.Chance(50);
    const uint32_t parent_offset = t.rng.Below(0x40);
    const uint32_t start = has_parent ? parent_offset + (riff_parent ? 4 : 0) : 0;
    for (uint32_t off = start; off + 8 < 0x800;) {
      const uint32_t len = t.rng.Below(0x100);
      Store32(base, data + off, t.rng.Chance(70) ? ids[t.rng.Below(5)] : t.rng.Next());
      Store32(base, data + off + 4, __builtin_bswap32(len));
      off += len + 8;
    }
    t.Fill(R, 0x200);
    Store32(base, parent, riff_parent ? kRiff : t.rng.Next() | 1);
    Store32(base, parent + 0x10, parent_offset);
    Store32(base, finder, ids[t.rng.Below(5)]);
    Store32(base, finder + 4, has_parent ? parent : 0);
    Store32(base, finder + 8, data);
    Store32(base, finder + 0xC, t.rng.Below(0x800));
    ctx.r3.u64 = finder;
    t.Run("RiffChunk_Find", __imp__sub_822070D8, Native_RiffChunk_Find, true);
  }

  // Sf3Wave_Load and Sf3Wave_ReadFormat: WAV files with optional, short or broken chunks.
  REXLOG_INFO("[sf3 sound] self-test part 2: {} cases so far", t.cases);
  for (int i = 0; i < kRounds; ++i) {
    const uint32_t wave = R + 0x200, data = R + 0x2000;
    t.Fill(wave, 0x200);
    std::memset(base + data, 0, 0x400);  // zero chunks after the list: the search cannot loop
    uint32_t off = 0;
    auto chunk = [&](uint32_t id, uint32_t len) {
      Store32(base, data + off, id);
      Store32(base, data + off + 4, __builtin_bswap32(len));
      off += 8 + len;
    };
    Store32(base, data, kRiff);
    Store32(base, data + 4, __builtin_bswap32(0x300));
    Store32(base, data + 8, t.rng.Chance(85) ? kWave : t.rng.Next());
    off = 12;
    if (t.rng.Chance(30)) chunk(0x77736D70, t.rng.Below(0x20));
    if (t.rng.Chance(90)) chunk(0x666D7420, t.rng.Chance(70) ? 0x10 + t.rng.Below(0x19) : t.rng.Below(0x30));
    if (t.rng.Chance(20)) chunk(0x6C736D70, t.rng.Below(0x20));
    if (t.rng.Chance(90)) chunk(0x64617461, t.rng.Below(0x100));
    ctx.r3.u64 = wave;
    ctx.r4.u64 = t.rng.Chance(5) ? 0 : data;
    ctx.r5.u64 = t.rng.Chance(80) ? off : t.rng.Below(off + 0x10);
    t.Run("Sf3Wave_Load", __imp__sub_822080E8, Native_Sf3Wave_Load, true);

    t.Fill(wave, 0x200);
    Store32(base, wave + 0x128, data);
    Store32(base, wave + 0x12C, t.rng.Below(0x80));
    Store32(base, wave + 0x130, t.rng.Below(0x60));
    Store32(base, wave + 0x134, t.rng.Below(0x30));
    ctx.r3.u64 = wave;
    ctx.r4.u64 = t.rng.Chance(5) ? 0 : R + 0x6000;
    t.Run("Sf3Wave_ReadFormat", __imp__sub_822073C0, Native_Sf3Wave_ReadFormat, true);
  }

  // Sf3Wave_Read: offsets and lengths around the clip limit and the data end, PCM 16 or not.
  REXLOG_INFO("[sf3 sound] self-test part 3: {} cases so far", t.cases);
  for (int i = 0; i < kRounds; ++i) {
    const uint32_t wave = R + 0x200, data = R + 0x3000;
    t.Fill(wave, 0x200);
    t.Fill(data, 0x1000);
    t.Fill(R + 0x6000, 0x1000);
    const uint32_t limit = t.rng.Below(0x900);
    const uint32_t offset = t.rng.Below(limit + 1);
    Store32(base, wave + 0x144, data);
    Store32(base, wave + 0x148, 0x400 + t.rng.Below(0xC00));
    Store32(base, wave + 0x14C, t.rng.Below(0x100));
    Store32(base, wave + 0x150, limit);
    Store16(base, wave + 0x1F0, t.rng.Chance(70) ? 1 : 2);
    Store16(base, wave + 0x1FE, t.rng.Chance(70) ? 16 : 8);
    ctx.r3.u64 = wave;
    ctx.r4.u64 = offset;
    ctx.r5.u64 = R + 0x6000;
    ctx.r6.u64 = t.rng.Below(0x800);
    ctx.r7.u64 = t.rng.Chance(70) ? R + 0x50 : 0;
    t.Run("Sf3Wave_Read", __imp__sub_82207180, Native_Sf3Wave_Read, true);
  }

  // Constructors and resets on random bytes.
  REXLOG_INFO("[sf3 sound] self-test part 4: {} cases so far", t.cases);
  for (int i = 0; i < 50; ++i) {
    const uint32_t obj = R + 0x200;
    t.Fill(obj, 0x200);
    ctx.r3.u64 = obj;
    t.Run("Sf3Wave_Constructor", __imp__sub_82207FF8, Native_Sf3Wave_Constructor, true);
    t.Fill(obj, 0x200);
    ctx.r3.u64 = obj;
    t.Run("Sf3Wave_Reset", __imp__sub_82207370, Native_Sf3Wave_Reset, false);
    t.Fill(obj, 0x200);
    ctx.r3.u64 = obj;
    t.Run("Sf3Voice_Constructor", __imp__sub_822074C0, Native_Sf3Voice_Constructor, false);
    t.Fill(obj, 0x200);
    ctx.r3.u64 = obj;
    t.Run("Sf3WaveBank_Constructor", __imp__sub_82208F78, Native_Sf3WaveBank_Constructor, false);
    t.Fill(obj, 0x200);
    ctx.r3.u64 = obj;
    t.Run("Sf3Bgm_Constructor", __imp__sub_82206E60, Native_Sf3Bgm_Constructor, false);
    t.Fill(obj, 0x200);
    ctx.r3.u64 = t.rng.Chance(50) ? obj : R + 0x1000;
    Store32(base, R + 0x1000, 0);
    t.Run("Sf3Movie_IsOpen", __imp__sub_82206DC8, Native_Sf3Movie_IsOpen, true);
  }

  // A wave bank with header, bank data, entries and names in the region.
  REXLOG_INFO("[sf3 sound] self-test part 5: {} cases so far", t.cases);
  const uint32_t bank = R + 0x400, header = R + 0x7000, bdata = R + 0x8000, entries = R + 0x9000,
                 names = R + 0xA000;
  auto make_bank = [&](uint32_t count) {
    t.Fill(bank, 0x100);
    t.Fill(header, 0x40);
    t.Fill(bdata, 0x60);
    t.Fill(entries, 0x18 * 40);
    Store32(base, bank + 0xD0, header);
    Store32(base, bank + 0xD4, bdata);
    Store32(base, bank + 0xD8, entries);
    Store32(base, bank + 0xDC, t.rng.Chance(85) ? names : 0);
    Store32(base, header + 0x2C, t.rng.Below(0x100000));
    Store32(base, bdata, t.rng.Chance(30) ? 0x20000 : t.rng.Next() & ~0x20000u);
    Store32(base, bdata + 4, count);
    Store32(base, bdata + 0x54, t.rng.Next() & (t.rng.Chance(80) ? ~3u : ~0u));
    for (uint32_t e = 0; e < count; ++e) {
      const uint32_t r = entries + e * 0x18;
      Store32(base, r + 4, t.rng.Next() & (t.rng.Chance(80) ? ~3u : ~0u));
      Store32(base, r + 8, t.rng.Below(0x1000000));
      Store32(base, r + 0xC, 1 + t.rng.Below(t.rng.Chance(50) ? 0x2B800 : 0x100000));
    }
    for (uint32_t s = 0; s < 2; ++s) Store32(base, bank + 0x24 + s * 0x18, t.rng.Below(count));
  };
  for (int i = 0; i < kRounds; ++i) {
    const uint32_t count = 1 + t.rng.Below(32);
    make_bank(count);
    ctx.r3.u64 = bank;
    t.Run("Sf3WaveBank_GetEntryCount", __imp__sub_82207A40, Native_Sf3WaveBank_GetEntryCount, true);
    for (auto [name, original, native] : {std::tuple{"Sf3WaveBank_GetEntryFormat", &__imp__sub_82207A58,
                                                     &Native_Sf3WaveBank_GetEntryFormat},
                                          std::tuple{"Sf3WaveBank_GetEntryLength", &__imp__sub_82207B48,
                                                     &Native_Sf3WaveBank_GetEntryLength},
                                          std::tuple{"Sf3WaveBank_GetEntryName", &__imp__sub_82207BA0,
                                                     &Native_Sf3WaveBank_GetEntryName}}) {
      ctx.r3.u64 = bank;
      ctx.r4.u64 = t.rng.Below(count + 3);
      ctx.r5.u64 = R + 0x60;
      t.Run(name, original, native, true);
    }
    const bool no_header = t.rng.Chance(10);
    if (no_header) Store32(base, bank + 0xD0, 0);
    ctx.r3.u64 = bank;
    ctx.r4.u64 = t.rng.Below(2);
    ctx.r5.u64 = no_header ? 0x80000000u | t.rng.Next() : t.rng.Next() >> t.rng.Below(12);
    ctx.r6.u64 = t.rng.Chance(70) ? R + 0x60 : 0;
    t.Run("Sf3WaveBank_GetDataOffset", __imp__sub_82207BE8, Native_Sf3WaveBank_GetDataOffset, true);
  }

  // vector<DWORD>: erase anywhere, push_back with room.
  for (int i = 0; i < kRounds; ++i) {
    const uint32_t vec = R + 0x500, items = R + 0xB000;
    t.Fill(vec, 0x10);
    t.Fill(items, 0x200);
    const uint32_t n = 1 + t.rng.Below(64);
    Store32(base, vec + 4, items);
    Store32(base, vec + 8, items + n * 4);
    Store32(base, vec + 0xC, items + (n + 1 + t.rng.Below(16)) * 4);
    ctx.r3.u64 = R + 0x60;
    ctx.r4.u64 = vec;
    ctx.r5.u64 = Iterator(vec, items + t.rng.Below(n) * 4);
    t.Run("VectorDword_Erase", __imp__sub_822083B8, Native_VectorDword_Erase, true);
    ctx.r3.u64 = vec;
    ctx.r4.u64 = R + 0x58;
    t.Run("VectorDword_PushBack", __imp__sub_82208FF0, Native_VectorDword_PushBack, false);
  }

  // The streaming packets: NextPacket, NextPacketOrSilence (streaming only) and PacketDone, on a
  // bank with an initialized lock, ring buffers in the region and vectors with room.
  REXLOG_INFO("[sf3 sound] self-test part 6: {} cases so far", t.cases);
  for (int i = 0; i < kRounds; ++i) {
    make_bank(4);
    ctx.r3.u64 = bank + 0xB0;
    __imp__RtlInitializeCriticalSection(ctx, base);
    const uint32_t slot = t.rng.Below(2);
    Store32(base, bank + 0x98, event);
    for (uint32_t s = 0; s < 2; ++s) {
      SetW(base, bank, 0x11 + s, R + 0x10000);
      const uint32_t taken = t.rng.Next() >> t.rng.Below(20);
      const uint32_t avail = t.rng.Chance(25) ? 0 : t.rng.Below(0x2B000);
      SetW(base, bank, 0x13 + s, taken);
      SetW(base, bank, 0x15 + s, taken + avail);
      SetW(base, bank, 0x17 + s, taken - t.rng.Below(0x10000));
      SetW(base, bank, 0x21 + s, t.rng.Chance(20));
      const uint32_t v = bank + 0x64 + s * 16, items = R + 0xC000 + s * 0x400;
      Store32(base, v + 4, items);
      Store32(base, v + 8, items + t.rng.Below(16) * 4);
      Store32(base, v + 0xC, items + 0x100);
    }
    const uint32_t queue = bank + 0xA0, qitems = R + 0xD000;
    const uint32_t qn = t.rng.Below(4);
    for (uint32_t k = 0; k < qn; ++k) Store32(base, qitems + k * 4, t.rng.Below(3));
    Store32(base, queue + 4, qitems);
    Store32(base, queue + 8, qitems + qn * 4);
    Store32(base, queue + 0xC, qitems + 0x40);
    const uint32_t which = t.rng.Below(3);
    ctx.r3.u64 = bank;
    ctx.r4.u64 = slot;
    if (which == 0) {
      ctx.r5.u64 = R + 0x50;
      ctx.r6.u64 = R + 0x54;
      t.Run("Sf3WaveBank_NextPacket", __imp__sub_82209090, Native_Sf3WaveBank_NextPacket, true);
    } else if (which == 1) {
      SetW(base, bank, 0x21 + slot, 0);
      ctx.r5.u64 = R + 0x50;
      ctx.r6.u64 = R + 0x54;
      t.Run("Sf3WaveBank_NextPacketOrSilence", __imp__sub_822091B8, Native_Sf3WaveBank_NextPacketOrSilence,
            true);
    } else {
      SetW(base, bank, 0x21 + slot, 0);
      ctx.r5.u64 = t.rng.Below(0x900);
      t.Run("Sf3WaveBank_PacketDone", __imp__sub_822092E0, Native_Sf3WaveBank_PacketDone, false);
    }
  }

  // Animation: segment track evaluation and transform interpolation; the target's slot 0 is
  // ReturnZero.
  REXLOG_INFO("[sf3 sound] self-test part 7: {} cases so far", t.cases);
  const uint32_t track = R + 0x600, out = R + 0x700, target = R + 0x900, vtable = R + 0x980;
  for (int i = 0; i < kRounds; ++i) {
    t.Fill(R + 0x600, 0x800);
    Store32(base, target, vtable);
    Store32(base, vtable, 0x822078F0);
    Store32(base, track + 0x14, out);
    const uint32_t count = t.rng.Chance(10) ? 0 : 1 + t.rng.Below(6);
    const uint32_t keys = R + 0xA00, key0 = R + 0xB00;
    Store32(base, track + 0xC, count);
    Store32(base, track + 0x10, keys);
    float time = 0;
    for (uint32_t k = 0; k < count; ++k) {
      Store32(base, keys + k * 4, key0 + k * 0x20);
      time += t.rng.Float(0.1f, 5.0f);
      StoreF32(base, key0 + k * 0x20 + 4, time);
      StoreF32(base, key0 + k * 0x20 + 8, t.rng.Float(0.0f, 3.0f));
    }
    ctx.r3.u64 = track;
    ctx.r4.u64 = target;
    ctx.f1.f64 = double(t.rng.Float(-1.0f, time + 4.0f));
    t.Run("AnimTrackSegments_Evaluate", __imp__sub_822060F0, Native_AnimTrackSegments_Evaluate, true);

    const uint32_t a = R + 0xC00, b = R + 0xC80;
    const float ta = t.rng.Float(0, 10), tb = ta + t.rng.Float(0.01f, 5);
    StoreF32(base, a + 4, ta);
    StoreF32(base, b + 4, tb);
    for (uint32_t k : {a, b}) {
      for (uint32_t j = 0; j < 4; ++j) StoreF32(base, k + 0x10 + j * 4, t.rng.Float(-100, 100));
      float q[4], len = 0;
      for (float& c : q) {
        c = t.rng.Float(-1, 1);
        len += c * c;
      }
      len = std::sqrt(len);
      for (uint32_t j = 0; j < 4; ++j) StoreF32(base, k + 0x20 + j * 4, q[j] / len);
    }
    ctx.r3.u64 = track;
    ctx.r4.u64 = target;
    ctx.r5.u64 = a;
    ctx.r6.u64 = b;
    ctx.f1.f64 = double(t.rng.Float(ta, tb));
    t.Run("AnimTrackTransform_Interpolate", __imp__sub_82206810, Native_AnimTrackTransform_Interpolate, true);
  }

  Call(sub_823F13B8, ctx, base, event);
  Call(sub_821E88B8, ctx, base, raw);
  REXLOG_INFO("[sf3 sound] self-test: {} cases, {} differ", t.cases, t.failures);
  ctx = saved;
}

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_SOUND");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 sound] sound functions: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, with a self-test (SF3_NATIVE_SOUND=check)"
                                    : "recompiled originals (SF3_NATIVE_SOUND=off)");
    return m;
  }();
  return mode;
}

bool NativeEnabled() { return GetMode() == Mode::kNative; }

void MaybeSelfTest(std::string_view name, PPCContext& ctx, u8* base) {
  static std::atomic_flag done;
  if (GetMode() == Mode::kCheck && name == "Sf3Audio_Initialize" && !done.test_and_set())
    SoundSelfTest(ctx, base);
}

}  // namespace

// Logs the first call of each native function, to show which ones a session reached.
#define SF3_SOUND(name, symbol)                                                  \
  REX_HOOK_RAW(symbol) {                                                         \
    if (::sf3::Journaling()) [[unlikely]] /* a journal check records it */       \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    MaybeSelfTest(#name, ctx, base);                                             \
    if (!NativeEnabled()) return __imp__##symbol(ctx, base);                     \
    static std::atomic_flag called;                                              \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 sound] first call: " #name);   \
    Native_##name(ctx, base);                                                    \
  }
#define SF3_SOUND_ORIGINAL(name, symbol)
#include "sites/retail/sound_sites.h"

#endif  // SF3_RETAIL
