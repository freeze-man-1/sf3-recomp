// sf3 - skill playback and the XML reader it uses, native (retail build).
//
// Skills and attacks are played from scripts (SKILL\SKPnn, camera animations in CAMANIM\) that are
// XML documents of states, transitions, sub-states and keys. Their values are "typed": TYPE(value),
// with the types listed at 825C0700 (on when 825C06FC is set). This file has the XML reading, the
// typed values and the small helpers of the player; the loading and playing itself stays recompiled.
//
// SF3_NATIVE_SKILLPLAY=off runs the recompiled originals. =check runs the originals, and
//   - on the first call, runs the self-contained helpers on random input (SF3_SKILLPLAY_TEST_SEED),
//   - for every call the game makes, runs the native version too and compares.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <limits>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

#define SF3_SKILL(name, symbol, result, output)                 \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/skillplay_sites.h"
#undef SF3_SKILL

#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_8220B200)  // wtoi
SF3_GUEST(sub_8220BBA8)  // wtof
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
int32_t LoadS8(const u8* base, uint32_t a) { return int8_t(Load8(base, a)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
void RetS(PPCContext& ctx, int32_t v) { ctx.r3.s64 = v; }
int32_t ToInt(double v) {
  if (std::isnan(v)) return std::numeric_limits<int32_t>::min();
  return int32_t(std::clamp(v, -2147483648.0, 2147483647.0));
}

// Wide strings in guest memory (big-endian UTF-16).
uint32_t WcsLen(const u8* base, uint32_t s) {
  uint32_t n = 0;
  while (Load16(base, s + n * 2) != 0) ++n;
  return n;
}
bool WcsEqual(const u8* base, uint32_t a, uint32_t b) {
  for (uint32_t i = 0;; ++i) {
    const uint16_t x = Load16(base, a + i * 2), y = Load16(base, b + i * 2);
    if (x != y) return false;
    if (x == 0) return true;
  }
}
bool WcsStartsWith(const u8* base, uint32_t s, uint32_t prefix) {
  for (uint32_t i = 0;; ++i) {
    const uint16_t p = Load16(base, prefix + i * 2);
    if (p == 0) return true;
    if (Load16(base, s + i * 2) != p) return false;
  }
}
bool WcsIs(const u8* base, uint32_t s, std::u16string_view text) {
  for (size_t i = 0; i < text.size(); ++i)
    if (Load16(base, s + uint32_t(i) * 2) != text[i]) return false;
  return Load16(base, s + uint32_t(text.size()) * 2) == 0;
}

// ------------------------------------------------------------------------------------------------
// The XML reader
// ------------------------------------------------------------------------------------------------

uint32_t Name(const u8* base, uint32_t node) { return Load32(base, node); }
uint32_t Children(const u8* base, uint32_t node) { return Load32(base, node + 8); }
uint32_t FirstChild(u8* base, uint32_t list) {
  const uint32_t first = Load32(base, list + 4);
  Store32(base, list + 0xC, first);
  if (first != 0) Store32(base, list + 0xC, Load32(base, first + 4));
  return first;
}
uint32_t NextChild(u8* base, uint32_t list) {
  const uint32_t next = Load32(base, list + 0xC);
  if (next != 0) Store32(base, list + 0xC, Load32(base, next + 4));
  return next;
}
uint32_t FindFrom(u8* base, uint32_t list, uint32_t node, uint32_t name) {
  while (node != 0 && !WcsEqual(base, name, Name(base, node))) node = Load32(base, node + 4);
  Store32(base, list + 0x10, node);
  return node;
}
uint32_t Attribute(const u8* base, uint32_t node, uint32_t name) {
  for (uint32_t a = Load32(base, node + 0xC); a != 0; a = Load32(base, a + 8))
    if (WcsEqual(base, name, Load32(base, a))) return Load32(base, a + 4);
  return 0;
}

void Native_Xml_Name(PPCContext& ctx, u8* base) { Ret(ctx, Name(base, ctx.r3.u32)); }
void Native_Xml_FirstChild(PPCContext& ctx, u8* base) { Ret(ctx, FirstChild(base, ctx.r3.u32)); }
void Native_Xml_NextChild(PPCContext& ctx, u8* base) { Ret(ctx, NextChild(base, ctx.r3.u32)); }
void Native_Xml_FindChild(PPCContext& ctx, u8* base) {
  Ret(ctx, FindFrom(base, ctx.r3.u32, Load32(base, ctx.r3.u32 + 4), ctx.r4.u32));
}
void Native_Xml_FindNextChild(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, at = Load32(base, list + 0x10);
  if (at == 0) return Ret(ctx, 0);
  Ret(ctx, FindFrom(base, list, Load32(base, at + 4), ctx.r4.u32));
}
void Native_Xml_Text(PPCContext& ctx, u8* base) { Ret(ctx, Load32(base, ctx.r3.u32 + 0x1C)); }
void Native_Xml_Children(PPCContext& ctx, u8* base) { Ret(ctx, Children(base, ctx.r3.u32)); }
void Native_Xml_Attribute(PPCContext& ctx, u8* base) { Ret(ctx, Attribute(base, ctx.r3.u32, ctx.r4.u32)); }
void Native_Xml_AttributeAt(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32, i = ctx.r4.u32;
  if (i >= Load32(base, list + 0x20)) return Ret(ctx, 0);
  Ret(ctx, Load32(base, Load32(base, Load32(base, list + 0x14) + i * 4) + 4));
}
void Native_SkillXml_Name(PPCContext& ctx, u8* base) { Native_Xml_Name(ctx, base); }
void Native_SkillXml_FirstChild(PPCContext& ctx, u8* base) { Native_Xml_FirstChild(ctx, base); }
void Native_SkillXml_NextChild(PPCContext& ctx, u8* base) { Native_Xml_NextChild(ctx, base); }
void Native_SkillXml_FindChild(PPCContext& ctx, u8* base) { Native_Xml_FindChild(ctx, base); }
void Native_SkillXml_FindNextChild(PPCContext& ctx, u8* base) { Native_Xml_FindNextChild(ctx, base); }
void Native_SkillXml_Text(PPCContext& ctx, u8* base) { Native_Xml_Text(ctx, base); }
void Native_SkillXml_Children(PPCContext& ctx, u8* base) { Native_Xml_Children(ctx, base); }
void Native_SkillXml_Attribute(PPCContext& ctx, u8* base) { Native_Xml_Attribute(ctx, base); }
void Native_SkillXml_AttributeAt(PPCContext& ctx, u8* base) { Native_Xml_AttributeAt(ctx, base); }
void Native_SkillXml_FirstChildName(PPCContext& ctx, u8* base) {
  const uint32_t list = Children(base, ctx.r3.u32);
  Ret(ctx, list == 0 ? 0 : Load32(base, list));
}
// The number of children with a name.
void Native_SkillXml_CountChildren(PPCContext& ctx, u8* base) {
  const uint32_t list = Children(base, ctx.r3.u32), name = ctx.r4.u32;
  if (list == 0) return Ret(ctx, 0);
  int32_t n = 0;
  for (uint32_t c = FirstChild(base, list); c != 0; c = NextChild(base, list)) n += WcsEqual(base, Name(base, c), name);
  RetS(ctx, n);
}
int32_t CountDescendants(u8* base, uint32_t node, uint32_t name) {
  const uint32_t list = Children(base, node);
  if (list == 0) return 0;
  int32_t n = 0;
  for (uint32_t c = FirstChild(base, list); c != 0; c = NextChild(base, list))
    n += CountDescendants(base, c, name) + WcsEqual(base, Name(base, c), name);
  return n;
}
void Native_SkillXml_CountDescendants(PPCContext& ctx, u8* base) {
  RetS(ctx, CountDescendants(base, ctx.r3.u32, ctx.r4.u32));
}
// A document whose root is "Root", or whose DocType is "TypedAttribute".
void Native_SkillXml_IsTypedDocument(PPCContext& ctx, u8* base) {
  const uint32_t root = Load32(base, ctx.r3.u32);
  if (WcsIs(base, Name(base, root), u"Root")) return Ret(ctx, 1);
  for (uint32_t a = Load32(base, root + 0xC); a != 0; a = Load32(base, a + 8)) {
    if (!WcsIs(base, Load32(base, a), u"DocType")) continue;
    return Ret(ctx, WcsIs(base, Load32(base, a + 4), u"TypedAttribute"));
  }
  Ret(ctx, 0);
}

// Typed values: "TYPE(value)".
constexpr uint32_t kTypesOn = 0x825C06FC, kTypes = 0x825C0700, kTypeCount = 9;
int32_t TypeOf(const u8* base, uint32_t text) {
  if (Load32(base, kTypesOn) == 0) return 8;
  for (uint32_t i = 0; i < kTypeCount; ++i)
    if (WcsStartsWith(base, text, Load32(base, kTypes + i * 8 + 4))) return int32_t(Load32(base, kTypes + i * 8));
  return 0x7FFFFFFF;
}
uint32_t ValueText(const u8* base, uint32_t text) {
  if (Load32(base, kTypesOn) == 0) return text;
  const int32_t n = int32_t(WcsLen(base, text)) - 1;
  for (int32_t i = 0; i < n; ++i)
    if (Load16(base, text + uint32_t(i) * 2) == '(') return text + uint32_t(i) * 2 + 2;
  return 0;
}
int32_t Wtoi(PPCContext& ctx, u8* base, uint32_t s) { return S32(Call(sub_8220B200, ctx, base, s)); }
float Wtof(PPCContext& ctx, u8* base, uint32_t s) {
  Call(sub_8220BBA8, ctx, base, s);
  return float(ctx.f1.f64);
}
// The text of the value and its length (without the closing bracket of a typed one).
uint32_t ValueString(u8* base, uint32_t text, uint32_t length_out) {
  Store32(base, length_out, 0);
  const uint32_t value = ValueText(base, text);
  uint32_t length = WcsLen(base, value);
  Store32(base, length_out, length);
  if (TypeOf(base, text) == 0) Store32(base, length_out, length - 1);
  return value;
}
void CopyString(u8* base, uint32_t text, uint32_t to, uint32_t length_out) {
  const uint32_t value = ValueString(base, text, length_out);
  const uint32_t n = Load32(base, length_out);
  if (n == 0) return;
  // wcsncpy: copies up to n characters and pads with zeros.
  bool ended = false;
  for (uint32_t i = 0; i < n; ++i) {
    const uint16_t c = ended ? 0 : Load16(base, value + i * 2);
    ended = ended || c == 0;
    Store16(base, to + i * 2, c);
  }
  Store16(base, to + n * 2, 0);
}

void Native_TypedValue_Type(PPCContext& ctx, u8* base) { RetS(ctx, TypeOf(base, ctx.r3.u32)); }
void Native_TypedValue_Text(PPCContext& ctx, u8* base) { Ret(ctx, ValueText(base, ctx.r3.u32)); }
void Native_TypedValue_Float(PPCContext& ctx, u8* base) { ctx.f1.f64 = Wtof(ctx, base, ValueText(base, ctx.r3.u32)); }
void Native_TypedValue_Int(PPCContext& ctx, u8* base) { RetS(ctx, Wtoi(ctx, base, ValueText(base, ctx.r3.u32))); }
// "EN_n".
void Native_TypedValue_EnumInt(PPCContext& ctx, u8* base) {
  RetS(ctx, Wtoi(ctx, base, ValueText(base, ctx.r3.u32) + 3 * 2));
}
void Native_TypedValue_String(PPCContext& ctx, u8* base) { Ret(ctx, ValueString(base, ctx.r3.u32, ctx.r4.u32)); }
void Native_TypedValue_CopyString(PPCContext& ctx, u8* base) { CopyString(base, ctx.r3.u32, ctx.r4.u32, ctx.r6.u32); }

// (node, name, out): 1 and the value if the attribute is there.
template <typename Store>
void ReadAttribute(PPCContext& ctx, u8* base, Store store) {
  const uint32_t out = ctx.r5.u32;
  const uint32_t text = Attribute(base, ctx.r3.u32, ctx.r4.u32);
  if (text == 0) return Ret(ctx, 0);
  store(out, text);
  Ret(ctx, 1);
}
void Native_SkillXml_ReadFloat(PPCContext& ctx, u8* base) {
  ReadAttribute(ctx, base, [&](uint32_t out, uint32_t text) { StoreF32(base, out, Wtof(ctx, base, ValueText(base, text))); });
}
void Native_SkillXml_ReadInt(PPCContext& ctx, u8* base) {
  ReadAttribute(ctx, base, [&](uint32_t out, uint32_t text) { Store32(base, out, uint32_t(Wtoi(ctx, base, ValueText(base, text)))); });
}
void Native_SkillXml_ReadEnum(PPCContext& ctx, u8* base) {
  ReadAttribute(ctx, base, [&](uint32_t out, uint32_t text) {
    Store32(base, out, uint32_t(Wtoi(ctx, base, ValueText(base, text) + 3 * 2)));
  });
}
void Native_SkillXml_ReadByte(PPCContext& ctx, u8* base) {
  ReadAttribute(ctx, base, [&](uint32_t out, uint32_t text) { Store8(base, out, uint8_t(Wtoi(ctx, base, ValueText(base, text)))); });
}
void Native_SkillXml_ReadShort(PPCContext& ctx, u8* base) {
  ReadAttribute(ctx, base, [&](uint32_t out, uint32_t text) {
    Store16(base, out, uint16_t(Wtoi(ctx, base, ValueText(base, text))));
  });
}
// (node, name, to, -, length): 1 and a copy of the value if the attribute is there.
void Native_SkillXml_ReadString(PPCContext& ctx, u8* base) {
  const uint32_t text = Attribute(base, ctx.r3.u32, ctx.r4.u32);
  if (text == 0) return Ret(ctx, 0);
  CopyString(base, text, ctx.r5.u32, ctx.r7.u32);
  Ret(ctx, 1);
}

// ------------------------------------------------------------------------------------------------
// Skill playback helpers
// ------------------------------------------------------------------------------------------------

// A table of 8-byte entries keyed by their first (signed) byte: +4 count, +C entries.
void Native_SkillTable_FindEntry(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  const int32_t n = LoadS8(base, table + 4), key = int8_t(ctx.r4.u8);
  const uint32_t entries = n > 0 ? Load32(base, table + 0xC) : 0;
  for (int32_t i = 0; i < n; ++i)
    if (LoadS8(base, entries + uint32_t(i) * 8) == key) return Ret(ctx, entries + uint32_t(i) * 8);
  Ret(ctx, 0);
}

// Slots of 0x28 bytes (128 of them): +0 flags (top bit playing, bits 1-3 fade state, 0x08000000 in
// use), +4 speed, +8.. fade, +18 and +1C what plays.
constexpr uint32_t kSlotSize = 0x28, kSlotsSize = 0x1400, kSlotUsed = 0x08000000;
void Native_SkillSlot_StartFade(PPCContext& ctx, u8* base) {
  const uint32_t slot = ctx.r3.u32;
  const uint32_t flags = Load32(base, slot);
  if (!(flags & 0x80000000)) return;
  StoreF32(base, slot + 8, float(ctx.f3.f64));
  StoreF32(base, slot + 0xC, float(ctx.f4.f64));
  StoreF32(base, slot + 0x10, float(ctx.f1.f64));
  StoreF32(base, slot + 0x14, float(ctx.f2.f64));
  Store32(base, slot, (flags & ~0x70000000u) | 0x30000000);
}
void Native_SkillSlots_Add(PPCContext& ctx, u8* base) {
  const uint32_t slots = ctx.r3.u32, a = ctx.r4.u32, b = ctx.r5.u32;
  if (a == 0 || b == 0) return Ret(ctx, 0);
  for (uint32_t s = slots; s != slots + kSlotsSize; s += kSlotSize) {
    const uint32_t flags = Load32(base, s);
    if (flags & kSlotUsed) continue;
    Store32(base, s + 0x18, a);
    Store32(base, s + 0x1C, b);
    Store32(base, s, flags | kSlotUsed);
    return Ret(ctx, s);
  }
  Ret(ctx, 0);
}

// The action state a skill script's state name plays.
void Native_SkillPlay_StateOfName(PPCContext& ctx, u8* base) {
  struct Entry {
    std::u16string_view name;
    int32_t state;
  };
  static constexpr Entry kStates[] = {
      {u"LV1A", 0x31},    {u"LV1B", 0x34},    {u"LV2A", 0x37},    {u"LV2B", 0x3A},  {u"LV3", 0x3E},
      {u"SKILL1", 0x4A},  {u"SKILL2", 0x4B},  {u"FSKILL1", 0x47}, {u"FSKILL2", 0x48}, {u"FSKILL3", 0x49},
      {u"USLV3", 0x52},   {u"USEX1", 0x56},   {u"USEX2", 0x5A},   {u"EX1", 0x42},   {u"EX2", 0x46},
      {u"ARMEDREADY", 2}, {u"DAZE", 0x1B},
  };
  for (const Entry& e : kStates)
    if (WcsIs(base, ctx.r4.u32, e.name)) return RetS(ctx, e.state);
  RetS(ctx, 0);
}
// (player, &head, node): takes node out of a list linked through +64.
void Native_SkillPlay_Unlink(PPCContext& ctx, u8* base) {
  const uint32_t head = ctx.r4.u32, node = ctx.r5.u32;
  uint32_t previous = 0;
  for (uint32_t at = Load32(base, head); at != 0; previous = at, at = Load32(base, at + 0x64)) {
    if (at != node) continue;
    const uint32_t next = Load32(base, at + 0x64);
    Store32(base, previous != 0 ? previous + 0x64 : head, next);
    return Ret(ctx, 1);
  }
  Ret(ctx, 0);
}
// Each byte of a moved towards b by t, truncated.
void Native_Color_Lerp(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, b = ctx.r4.u32;
  const double t = ctx.f1.f64;
  uint32_t out = 0;
  for (uint32_t shift = 0; shift < 32; shift += 8) {
    const int32_t from = int32_t(a >> shift & 0xFF), to = int32_t(b >> shift & 0xFF);
    const float step = float(double(float(double(to - from))) * t);
    out |= uint32_t(from + ToInt(step)) << shift & (0xFFu << shift);
  }
  Ret(ctx, out);
}
// y is 0 and x or z is.
void Native_Vec3_IsFlat(PPCContext& ctx, u8* base) {
  const uint32_t v = ctx.r3.u32;
  const float x = LoadF32(base, v), y = LoadF32(base, v + 4), z = LoadF32(base, v + 8);
  Ret(ctx, y == 0.0f && (x == 0.0f || z == 0.0f));
}
// A list of 20-byte events: +8 entries, +C count, +10 room.
void Native_SkillPlay_PushEvent(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const int32_t n = int32_t(Load32(base, list + 0xC));
  if (n >= int32_t(Load32(base, list + 0x10))) return Ret(ctx, 0);
  const uint32_t to = Load32(base, list + 8) + uint32_t(n) * 0x14;
  for (uint32_t i = 0; i < 0x14; i += 4) Store32(base, to + i, Load32(base, ctx.r4.u32 + i));
  Store32(base, list + 0xC, uint32_t(n + 1));
  Ret(ctx, 1);
}

// ================================================================================================
// Check (SF3_NATIVE_SKILLPLAY=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);
enum class Result { Int, Float, Void };
enum class Output { None, ListR3, ChildrenOfR3, Tree, WordR4, WordR5, CopyR4, CopyR5, Slot, Slots, Unlink, Events };
struct Function {
  const char* name;
  GuestFn original;
  NativeFn native;
  Result result;
  Output output;
};
#define SF3_SKILL(name, symbol, result, output) {#name, __imp__##symbol, Native_##name, Result::result, Output::output},
const Function kFunctions[] = {
#include "sites/retail/skillplay_sites.h"
};
#undef SF3_SKILL
#define SF3_SKILL(name, symbol, result, output) kSkill_##name,
enum FunctionIndex {
#include "sites/retail/skillplay_sites.h"
};
#undef SF3_SKILL

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_SKILLPLAY");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 skillplay] skill playback and XML reading: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_SKILLPLAY=check)"
                                    : "recompiled originals (SF3_NATIVE_SKILLPLAY=off)");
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
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 skillplay] {} differs: {}", name, what);
}

void Compare(const Function& f, PPCContext& ctx, u8* base, std::vector<Range> ranges) {
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000; });
  thread_local std::vector<u8> before, native;
  before.clear();
  native.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  t_side = Side::kNative;
  f.native(ctx, base);
  const uint32_t n3 = ctx.r3.u32;
  const uint64_t n1 = ctx.f1.u64;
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
    Fail(f.name, std::format("r3 is {:08X}, native {:08X}", ctx.r3.u32, n3));
  if (f.result == Result::Float && ctx.f1.u64 != n1)
    Fail(f.name, std::format("f1 is {}, native {}", ctx.f1.f64, std::bit_cast<double>(n1)));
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

void TreeLists(const u8* base, uint32_t node, std::vector<Range>& out) {
  const uint32_t list = Children(base, node);
  if (list == 0 || out.size() > 4096) return;
  out.push_back({list, 0x14});
  for (uint32_t c = Load32(base, list + 4); c != 0 && out.size() <= 4096; c = Load32(base, c + 4)) TreeLists(base, c, out);
}

std::vector<Range> OutputsOf(const Function& f, const PPCContext& ctx, const u8* base) {
  const uint32_t r3 = ctx.r3.u32;
  constexpr uint32_t kText = 0x400;
  switch (f.output) {
    case Output::None: return {};
    case Output::ListR3: return {{r3, 0x14}};
    case Output::ChildrenOfR3: return {{r3 < 0x10000 ? 0 : Children(base, r3), 0x14}};
    case Output::Tree: {
      std::vector<Range> out;
      if (r3 >= 0x10000) TreeLists(base, r3, out);
      return out;
    }
    case Output::WordR4: return {{ctx.r4.u32, 4}};
    case Output::WordR5: return {{ctx.r5.u32, 4}};
    case Output::CopyR4: return {{ctx.r4.u32, kText}, {ctx.r6.u32, 4}};
    case Output::CopyR5: return {{ctx.r5.u32, kText}, {ctx.r7.u32, 4}};
    case Output::Slot: return {{r3, kSlotSize}};
    case Output::Slots: return {{r3, kSlotsSize}};
    case Output::Unlink: {
      std::vector<Range> out = {{ctx.r4.u32, 4}};
      for (uint32_t at = Load32(base, ctx.r4.u32); at != 0 && out.size() < 4096; at = Load32(base, at + 0x64))
        out.push_back({at + 0x64, 4});
      return out;
    }
    case Output::Events: {
      const uint32_t to = Load32(base, r3 + 8) + Load32(base, r3 + 0xC) * 0x14;
      return {{r3, 0x14}, {to, 0x14}};
    }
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

// The self-contained helpers on random input.
void SelfTest(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  constexpr uint32_t kRegion = 0x3000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const char* seed = std::getenv("SF3_SKILLPLAY_TEST_SEED");
  Rng rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull};
  const uint32_t slots = R, data = R + 0x1400, text = R + 0x1800, stack = R + kRegion - 0x100;
  static constexpr std::u16string_view kNames[] = {u"LV1A", u"LV1B", u"LV2A", u"LV2B", u"LV3", u"SKILL1", u"SKILL2",
                                                   u"FSKILL1", u"FSKILL2", u"FSKILL3", u"USLV3", u"USEX1", u"USEX2",
                                                   u"EX1", u"EX2", u"ARMEDREADY", u"DAZE", u"LV1", u"", u"DAZED", u"EX"};
  auto words = [&](uint32_t at, uint32_t bytes) {
    for (uint32_t i = 0; i < bytes; i += 4) Store32(base, at + i, rng.Next() ^ (rng.Next() << 11));
  };
  for (int n = 0; n < 2000; ++n) {
    for (size_t index : {kSkill_SkillTable_FindEntry, kSkill_SkillSlot_StartFade, kSkill_SkillSlots_Add,
                         kSkill_SkillPlay_StateOfName, kSkill_SkillPlay_Unlink, kSkill_Color_Lerp, kSkill_Vec3_IsFlat,
                         kSkill_SkillPlay_PushEvent}) {
      const Function& f = kFunctions[index];
      ctx = saved;
      ctx.r1.u64 = stack;
      words(data, 0x400);
      ctx.r3.u64 = data;
      ctx.r4.u64 = rng.Next();
      ctx.r5.u64 = rng.Next();
      ctx.f1.f64 = double(float(rng.Between(-200, 1200)) / 1000.0f);
      ctx.f2.f64 = double(float(rng.Between(-1000, 1000)) / 7.0f);
      ctx.f3.f64 = double(float(rng.Between(-1000, 1000)) / 3.0f);
      ctx.f4.f64 = double(float(rng.Between(-1000, 1000)) / 9.0f);
      switch (index) {
        case kSkill_SkillTable_FindEntry:
          Store8(base, data + 4, uint8_t(rng.Between(-2, 30)));
          Store32(base, data + 0xC, data + 0x100);
          ctx.r4.u64 = Load8(base, data + 0x100 + uint32_t(rng.Between(0, 31)) * 8) | (rng.Chance(50) ? 0x100u : 0);
          break;
        case kSkill_SkillSlots_Add:
          words(slots, kSlotsSize);
          if (rng.Chance(30))
            for (uint32_t s = 0; s < kSlotsSize; s += kSlotSize) Store32(base, slots + s, Load32(base, slots + s) | kSlotUsed);
          ctx.r3.u64 = slots;
          if (rng.Chance(10)) ctx.r4.u64 = 0;
          if (rng.Chance(10)) ctx.r5.u64 = 0;
          break;
        case kSkill_SkillPlay_StateOfName: {
          const std::u16string_view name = kNames[rng.Next() % std::size(kNames)];
          for (size_t i = 0; i <= name.size(); ++i) Store16(base, text + uint32_t(i) * 2, i < name.size() ? name[i] : 0);
          ctx.r4.u64 = text;
          break;
        }
        case kSkill_SkillPlay_Unlink: {
          const uint32_t count = uint32_t(rng.Between(0, 6));
          Store32(base, data, count ? data + 0x10 : 0);
          for (uint32_t i = 0; i < count; ++i) Store32(base, data + 0x10 + i * 0x70 + 0x64, i + 1 < count ? data + 0x10 + (i + 1) * 0x70 : 0);
          ctx.r4.u64 = data;
          ctx.r5.u64 = data + 0x10 + uint32_t(rng.Between(0, 7)) * 0x70;
          break;
        }
        case kSkill_SkillPlay_PushEvent:
          Store32(base, data + 8, data + 0x40);
          Store32(base, data + 0xC, uint32_t(rng.Between(0, 8)));
          Store32(base, data + 0x10, uint32_t(rng.Between(0, 8)));
          ctx.r4.u64 = data + 0x300;
          break;
        default: break;
      }
      std::vector<Range> ranges = OutputsOf(f, ctx, base);
      ranges.push_back({data, 0x400});
      if (index == kSkill_SkillSlots_Add) ranges.push_back({slots, kSlotsSize});
      Compare(f, ctx, base, ranges);
    }
  }
  ctx = saved;
  Call(sub_821E88B8, ctx, base, raw);
  ctx = saved;
  REXLOG_INFO("[sf3 skillplay] self-test: {} cases, {} differ", g_cases.exchange(0), g_failures.load());
}

void Checked(uint32_t index, PPCContext& ctx, u8* base) {
  const Function& f = kFunctions[index];
  if (t_side == Side::kNative) return f.native(ctx, base);
  if (t_side == Side::kOriginal) return f.original(ctx, base);
  static std::atomic<bool> tested{false};
  if (!tested.exchange(true)) SelfTest(ctx, base);
  Compare(f, ctx, base, OutputsOf(f, ctx, base));
  if (g_calls[index]++ == 0) REXLOG_INFO("[sf3 skillplay] first checked call: {}", f.name);
  static std::atomic<uint32_t> total{0};
  const uint32_t n = ++total;
  if ((n & (n - 1)) == 0 || n % 100000 == 0)
    REXLOG_INFO("[sf3 skillplay] {} calls of the game checked, {} differences so far", n, g_failures.load());
}

}  // namespace

#define SF3_SKILL(name, symbol, result, output)                                     \
  REX_HOOK_RAW(symbol) {                                                            \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    const Mode mode = GetMode();                                                    \
    if (mode == Mode::kOff) return __imp__##symbol(ctx, base);                      \
    if (mode == Mode::kCheck) return Checked(kSkill_##name, ctx, base);             \
    static std::atomic_flag called;                                                 \
    if (!called.test_and_set()) REXLOG_INFO("[sf3 skillplay] first call: " #name);  \
    Native_##name(ctx, base);                                                       \
  }
#include "sites/retail/skillplay_sites.h"

#endif  // SF3_RETAIL
