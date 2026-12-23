// Native C++ versions of the game's data table code, retail build.
//
// The game's rules data is in text files on the disc: characters (CHAR\CHAR.CP1..CP7), abilities,
// skills, things, items, equipment, legions, domains, level ups, random items and battle dialogue.
// A file starts with "Count n MinID a MaxID b", then a line of column captions, then one row per
// record, all separated by tabs. The .DSP files hold names and descriptions as UTF-16 text, with
// the strings in quotes.
//
// A table object (Aet = ANSI text, Uet = Unicode text) has a virtual base, found through the
// second word of the object: V = table + [[table + 4] + 4].
//   V+4   "id accessor" object; its virtual functions are GetId(record) and FindById(id)
//   V+8   record size     V+C  count     V+10  records     V+14  smallest id     V+18  largest id
// A table can be loaded from several files: the first allocates the records, the following ones
// find each record by its id and fill in more fields (CHAR.CP1 to CP7, EQUIP.EP1 and EP2).
// There are four kinds of lookup: "direct" (a slot per id), "by category" (binary search inside the
// part of the table given by the id's fifth digit), "sorted" (binary search) and "linear".
//
// The comments on the row functions give the file's own column captions. Addresses are in
// src/sites/retail/table_sites.h. The same file also has the id range of the generic id indexes
// and two functions of the effects manager (FXManager.cpp), which live in this part of the code.
//
// SF3_NATIVE_TABLES=off runs the recompiled originals. =check runs the originals, and
//   - on the first table load, runs the testable functions on random input (SF3_TABLE_TEST_SEED),
//   - for every row the game reads, reads it natively too and compares the records,
//   - for every file the game loads, loads it natively too and compares the tables,
//   - for every call of an SF3_TABLE_CALL function, runs it natively, undoes its writes, runs the
//     original and compares the result and what each wrote.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cctype>
#include <cstring>
#include <format>
#include <initializer_list>
#include <map>
#include <mutex>
#include <string>
#include <string_view>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>

#include "sf3_guest.h"
#include "sf3_journal.h"

// The functions themselves: originals and hooked symbols.
#define SF3_TABLE(name, symbol)                                 \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#define SF3_TABLE_ENUM SF3_TABLE
#define SF3_TABLE_ROW SF3_TABLE
#define SF3_TABLE_LOAD SF3_TABLE
#define SF3_TABLE_TEXTS SF3_TABLE
#define SF3_TABLE_SET SF3_TABLE
#define SF3_TABLE_CALL(name, symbol, output) SF3_TABLE(name, symbol)
#include "sites/retail/table_sites.h"
#undef SF3_TABLE_CALL
#undef SF3_TABLE
#undef SF3_TABLE_ENUM
#undef SF3_TABLE_ROW
#undef SF3_TABLE_LOAD
#undef SF3_TABLE_TEXTS
#undef SF3_TABLE_SET

// Guest functions outside the list.
#define SF3_GUEST(symbol) extern "C" void symbol(PPCContext& __restrict, u8*);
SF3_GUEST(sub_8220B1F0)  // atoi
SF3_GUEST(sub_8220B200)  // _wtoi
SF3_GUEST(sub_8220B538)  // atof
SF3_GUEST(sub_8220B210)  // wcschr
SF3_GUEST(sub_8220A910)  // memcpy
SF3_GUEST(sub_82175448)  // the game's malloc
SF3_GUEST(sub_82175450)  // the game's malloc, zeroed
SF3_GUEST(sub_82175498)  // the game's free
SF3_GUEST(sub_82177BC0)  // reads a whole file: f(path, size*) returns the bytes
SF3_GUEST(sub_820C631C)  // the stripped debug print
SF3_GUEST(sub_821DD698)  // the engine's malloc (the self-test's region)
SF3_GUEST(sub_821E88B8)  // and free
#undef SF3_GUEST

namespace {

using namespace sf3;

int32_t S32(uint64_t v) { return int32_t(uint32_t(v)); }
void Ret(PPCContext& ctx, uint32_t v) { ctx.r3.u64 = v; }
void RetS(PPCContext& ctx, int32_t v) { ctx.r3.s64 = v; }

// Separator strings in the game's data.
constexpr uint32_t kBlanks = 0x82001220;        // " \t\n\r"
constexpr uint32_t kBlanksW = 0x82001278;       // L" \t\n\r"
constexpr uint32_t kBlanksQuoteW = 0x820012B8;  // L" \t\n\r\""
constexpr uint32_t kQuoteW = 0x82001B20;        // L"\""

// The virtual base of a table, and its fields.
uint32_t BaseOf(const u8* base, uint32_t table) {
  return table + Load32(base, Load32(base, table + 4) + 4);
}
// The same for a subobject whose first word is the offset table (the record lists do this).
uint32_t BaseOf0(const u8* base, uint32_t object) { return object + Load32(base, Load32(base, object) + 4); }
constexpr uint32_t kIds = 4, kRecords = 8, kSize = 8, kCount = 0xC, kData = 0x10, kMinId = 0x14, kMaxId = 0x18;

// Calls virtual function `index` of an object.
uint32_t CallVirtual(PPCContext& ctx, u8* base, uint32_t object, uint32_t index, uint32_t r4, uint32_t r5 = 0) {
  const uint32_t fn = Load32(base, Load32(base, object) + index * 4);
  return uint32_t(Call(rex::ppc::ResolveFunction(fn), ctx, base, object, r4, r5));
}
uint32_t RecordAt(PPCContext& ctx, u8* base, uint32_t records, int32_t index) {
  return uint32_t(Call(sub_820CB220, ctx, base, records, uint64_t(int64_t(index))));
}

// ------------------------------------------------------------------------------------------------
// Records and lookup
// ------------------------------------------------------------------------------------------------

// TableRecords_At(records, index): the record, or null when the index is out of range.
void Native_TableRecords_At(PPCContext& ctx, u8* base) {
  const uint32_t records = ctx.r3.u32;
  const int32_t index = ctx.r4.s32;
  if (index < 0 || index >= S32(Load32(base, records + 4))) return Ret(ctx, 0);
  Ret(ctx, Load32(base, records) * uint32_t(index) + Load32(base, records + 8));
}

// TableRecords_Free(list): frees the records and clears the count.
void Native_TableRecords_Free(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const uint32_t data = Load32(base, BaseOf0(base, list) + 0xC);
  if (data == 0) return;
  Call(sub_82175498, ctx, base, data);
  const uint32_t v = BaseOf0(base, list);
  Store32(base, v + 0xC, 0);
  Store32(base, v + 8, 0);
}

// TableRecords_ResetIdRange(records): an empty range, smallest > largest.
void Native_TableRecords_ResetIdRange(PPCContext& ctx, u8* base) {
  Store32(base, ctx.r3.u32 + 0x10, 0x80000000u);
  Store32(base, ctx.r3.u32 + 0xC, 0x7FFFFFFFu);
}

// IdValueList_Find(list, id, first, last): binary search in {id, value} pairs; the value or 0.
void Native_IdValueList_Find(PPCContext& ctx, u8* base) {
  const uint32_t list = ctx.r3.u32;
  const int32_t id = ctx.r4.s32;
  int32_t lo = ctx.r5.s32, hi = ctx.r6.s32;
  if (id < S32(Load32(base, list + 0x10)) || id > S32(Load32(base, list + 0x14))) return Ret(ctx, 0);
  const uint32_t pairs = Load32(base, list + 0x18);
  auto pair = [&](int32_t i) { return pairs + uint32_t(i) * 8; };
  auto id_at = [&](int32_t i) { return S32(Load32(base, pair(i))); };
  while (lo < hi) {
    if (id == id_at(lo)) return Ret(ctx, Load32(base, pair(lo) + 4));
    if (id == id_at(hi)) return Ret(ctx, Load32(base, pair(hi) + 4));
    const int32_t mid = S32(uint32_t(lo) + uint32_t(hi)) / 2;
    if (id == id_at(mid)) return Ret(ctx, Load32(base, pair(mid) + 4));
    if (id > id_at(mid)) {
      lo = mid + 1;
      --hi;
    } else {
      ++lo;
      hi = mid - 1;
    }
  }
  Ret(ctx, lo == hi && id_at(lo) == id ? Load32(base, pair(lo) + 4) : 0);
}

// TableDirect_IdRange(table): how many slots the ids need.
void Native_TableDirect_IdRange(PPCContext& ctx, u8* base) {
  const uint32_t v = BaseOf(base, ctx.r3.u32);
  Ret(ctx, Load32(base, v + kMaxId) - Load32(base, v + kMinId) + 1);
}

// TableDirect_SlotOfId(table, id)
void Native_TableDirect_SlotOfId(PPCContext& ctx, u8* base) {
  Ret(ctx, ctx.r4.u32 - Load32(base, BaseOf(base, ctx.r3.u32) + kMinId));
}

// TableSorted_IndexOfId(table, id): binary search over the whole table.
void Native_TableSorted_IndexOfId(PPCContext& ctx, u8* base) {
  ctx.r5.u64 = 0;
  ctx.r6.s64 = S32(Load32(base, BaseOf(base, ctx.r3.u32) + kCount) - 1);
  sub_820CB768(ctx, base);
}

// Table_FindByIndexOfId(ids, id): asks the table (8 bytes before) for the index, then the record.
void Native_Table_FindByIndexOfId(PPCContext& ctx, u8* base) {
  const uint32_t ids = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  const uint32_t fn = Load32(base, Load32(base, ids - 8));
  ctx.r3.u64 = ids - 8;
  rex::ppc::ResolveFunction(fn)(ctx, base);
  RecordAt(ctx, base, ids + Load32(base, Load32(base, ids - 4) + 4), ctx.r3.s32);
}

// TableDense_FindById(ids, id): the records are in id order without gaps.
void Native_TableDense_FindById(PPCContext& ctx, u8* base) {
  const uint32_t records = ctx.r3.u32 + Load32(base, Load32(base, ctx.r3.u32 - 4) + 4);
  RecordAt(ctx, base, records, S32(ctx.r4.u32 - Load32(base, records + 0xC)));
}

// TableBy100_FindById(ids, id): the same for ids in steps of 100 (skills).
void Native_TableBy100_FindById(PPCContext& ctx, u8* base) {
  const uint32_t records = ctx.r3.u32 + Load32(base, Load32(base, ctx.r3.u32 - 4) + 4);
  RecordAt(ctx, base, records, S32(ctx.r4.u32 - Load32(base, records + 0xC)) / 100);
}

// The id of record `index`, through the table's id accessor.
int32_t IdAt(PPCContext& ctx, u8* base, uint32_t table, int32_t index) {
  const uint32_t record = RecordAt(ctx, base, BaseOf(base, table) + kRecords, index);
  return S32(CallVirtual(ctx, base, BaseOf(base, table) + kIds, 0, record));
}

// TableSorted_BinarySearch(table, id, first, last): the index, or -1.
void Native_TableSorted_BinarySearch(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  const int32_t id = ctx.r4.s32;
  int32_t lo = ctx.r5.s32, hi = ctx.r6.s32;
  Frame frame(ctx, base, 0xA0);
  const uint32_t v = BaseOf(base, table);
  if (id < S32(Load32(base, v + kMinId)) || id > S32(Load32(base, v + kMaxId))) return RetS(ctx, -1);
  int32_t found = -1;
  while (lo < hi) {
    if (id == IdAt(ctx, base, table, lo)) {
      found = lo;
      break;
    }
    if (id == IdAt(ctx, base, table, hi)) {
      found = hi;
      break;
    }
    const int32_t mid = S32(uint32_t(lo) + uint32_t(hi)) / 2;
    const int32_t mid_id = IdAt(ctx, base, table, mid);
    if (id == mid_id) {
      found = mid;
      break;
    }
    if (id > mid_id) {
      lo = mid + 1;
      --hi;
    } else {
      ++lo;
      hi = mid - 1;
    }
  }
  if (lo == hi) {
    const uint32_t record = RecordAt(ctx, base, BaseOf(base, table) + kRecords, lo);
    if (record != 0 && id == S32(CallVirtual(ctx, base, BaseOf(base, table) + kIds, 0, record))) found = lo;
  }
  RetS(ctx, found);
}

// TableDirect_FindById(ids, id): the record in the id's slot, or null.
void Native_TableDirect_FindById(PPCContext& ctx, u8* base) {
  const uint32_t ids = ctx.r3.u32;
  const int32_t id = ctx.r4.s32;
  Frame frame(ctx, base, 0x60);
  const uint32_t records = ids + Load32(base, Load32(base, ids - 0xC) + 4);
  if (id < S32(Load32(base, records + 4)) || id > S32(Load32(base, records + 8))) return Ret(ctx, 0);
  const uint32_t slot = CallVirtual(ctx, base, ids - 0x10, 1, uint32_t(id));
  Ret(ctx, Load32(base, Load32(base, ids - 8) + slot * 4));
}

// TableDirect_FreeSlots(slots)
void Native_TableDirect_FreeSlots(PPCContext& ctx, u8* base) {
  const uint32_t slots = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  if (Load32(base, slots + 8) == 0) return;
  Call(sub_82175498, ctx, base, Load32(base, slots + 8));
  Store32(base, slots + 8, 0);
}

// TableDirect_BuildSlots(slots): allocates a pointer per id and fills in the records' addresses;
// of two records with the same id the first one counts.
void Native_TableDirect_BuildSlots(PPCContext& ctx, u8* base) {
  const uint32_t slots = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  if (Load32(base, slots + 8) != 0) {
    Call(sub_82175498, ctx, base, Load32(base, slots + 8));
    Store32(base, slots + 8, 0);
  }
  const uint32_t bytes = CallVirtual(ctx, base, slots, 0, 0) << 2;
  if (S32(bytes) <= 0) return Ret(ctx, 0);
  Store32(base, slots + 8, uint32_t(Call(sub_82175450, ctx, base, bytes)));
  const int32_t count = S32(Load32(base, BaseOf(base, slots) + kCount));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t record = RecordAt(ctx, base, BaseOf(base, slots) + kRecords, i);
    if (record == 0) continue;
    const uint32_t id = CallVirtual(ctx, base, BaseOf(base, slots) + kIds, 0, record);
    const uint32_t at = Load32(base, slots + 8) + CallVirtual(ctx, base, slots, 1, id) * 4;
    if (Load32(base, at) == 0) Store32(base, at, record);
  }
  Ret(ctx, 1);
}

// Which of the six parts of an item table an id is in: its fifth digit, 5 or more together.
// (Item ids are 13cnnnn, with c = 0 weapons, 1 armour, 2 accessories, 3 seals, 5 materials.)
uint32_t ItemCategory(int32_t id) {
  const uint32_t digit = uint32_t(id / 10000 % 10);
  return digit > 4 ? 5 : digit;
}

// TableByCategory_IndexOfId(table, id): binary search inside the id's category.
void Native_TableByCategory_IndexOfId(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, v = BaseOf(base, table);
  const int32_t id = ctx.r4.s32;
  if (id < S32(Load32(base, v + kMinId)) || id > S32(Load32(base, v + kMaxId))) return RetS(ctx, -1);
  const uint32_t range = table + 8 + ItemCategory(id) * 8;
  ctx.r5.s64 = S32(Load32(base, range));
  ctx.r6.s64 = S32(Load32(base, range + 4));
  sub_820CB768(ctx, base);
}

// TableByCategory_BuildRanges(index): the first and last record index of each category.
void Native_TableByCategory_BuildRanges(PPCContext& ctx, u8* base) {
  const uint32_t index = ctx.r3.u32;
  Frame frame(ctx, base, 0x80);
  for (uint32_t c = 0; c < 6; ++c) {
    Store32(base, index + 8 + c * 8, 0x7FFFFFFFu);
    Store32(base, index + 12 + c * 8, 0x80000000u);
  }
  const int32_t count = S32(Load32(base, BaseOf(base, index) + kCount));
  for (int32_t i = 0; i < count; ++i) {
    const uint32_t range = index + 8 + ItemCategory(IdAt(ctx, base, index, i)) * 8;
    if (S32(Load32(base, range)) > i) Store32(base, range, uint32_t(i));
    if (S32(Load32(base, range + 4)) < i) Store32(base, range + 4, uint32_t(i));
  }
}

// TableLinear_FindById(ids, id): looks at every record.
void Native_TableLinear_FindById(PPCContext& ctx, u8* base) {
  const uint32_t ids = ctx.r3.u32, id = ctx.r4.u32;
  Frame frame(ctx, base, 0x80);
  auto records = [&] { return ids + Load32(base, Load32(base, ids - 4) + 4); };
  for (int32_t i = 0; i < S32(Load32(base, records() + 4)); ++i) {
    const uint32_t record = RecordAt(ctx, base, records(), i);
    if (CallVirtual(ctx, base, records() - 4, 0, record) == id) return Ret(ctx, record);
  }
  Ret(ctx, 0);
}

// ------------------------------------------------------------------------------------------------
// Id indexes over a record list (map events, map layout, the roster, motion sets)
// ------------------------------------------------------------------------------------------------
// An index object: +0 its virtual functions (slot 0 the id of a record for the sorted kind, slot
// 2 for the slot kind), +4 a record list {size, count, data}, +10 the smallest id, +14 the
// largest, +18 its sorted pairs or slots.

// The smallest and largest id of records first..last (inclusive), from virtual function `slot`.
void IdIndexRange(PPCContext& ctx, u8* base, uint32_t slot) {
  const uint32_t index = ctx.r3.u32;
  const int32_t first = S32(ctx.r4.u64), last = S32(ctx.r5.u64);
  Frame frame(ctx, base, 0x80);
  Store32(base, index + 0x14, 0x80000000u);  // TableRecords_ResetIdRange(index + 4)
  Store32(base, index + 0x10, 0x7FFFFFFFu);
  for (int32_t i = first; i <= last; ++i) {
    const uint32_t record = RecordAt(ctx, base, index + 4, i);
    const int32_t id = S32(CallVirtual(ctx, base, index, slot, record));
    if (S32(Load32(base, index + 0x10)) > id) Store32(base, index + 0x10, uint32_t(id));
    if (S32(Load32(base, index + 0x14)) < id) Store32(base, index + 0x14, uint32_t(id));
  }
}
// IdSlotIndex_ComputeRange(index, first, last): ids from virtual function 2 (MapEvents_Load).
void Native_IdSlotIndex_ComputeRange(PPCContext& ctx, u8* base) { IdIndexRange(ctx, base, 2); }
// IdIndex_ComputeRange(index, first, last): ids from virtual function 0 (the roster, motion sets).
void Native_IdIndex_ComputeRange(PPCContext& ctx, u8* base) { IdIndexRange(ctx, base, 0); }

// ------------------------------------------------------------------------------------------------
// The effects manager (.\Module\FXManager.cpp, the one instance at 825E1804)
// ------------------------------------------------------------------------------------------------
// 650 slots of 0x17C bytes (an engine effect object), then +3C4D8 the slots in use and +3C4DC how
// many of them are temporary (a stage's, at the end). Slot +160 its state (0 free, 1 requested,
// 2 loaded, 3 playing), +168 how it plays (1 normal, 2 fading out), +16C the effect id, +170
// temporary, +174 looped, +178 the object it follows.
constexpr uint32_t kFxSlot = 0x17C, kFxSlots = 650, kFxUsed = 0x3C4D8, kFxTemporary = 0x3C4DC;
constexpr uint32_t kFxState = 0x160, kFxMode = 0x168, kFxId = 0x16C;

// FxManager_SortPending(fx): bubble sort by id (unsigned) of the slots before the temporary ones,
// as long as every pair it looks at is still requested; it stops at the first that is not.
void Native_FxManager_SortPending(PPCContext& ctx, u8* base) {
  const uint32_t fx = ctx.r3.u32;
  const int32_t n = S32(Load32(base, fx + kFxUsed) - Load32(base, fx + kFxTemporary)) - 1;
  for (int32_t pass = 0, left = n; pass < n; ++pass, --left) {
    for (int32_t i = 0; i < left; ++i) {
      const uint32_t slot = fx + uint32_t(i) * kFxSlot, next = slot + kFxSlot;
      if (Load32(base, slot + kFxState) != 1 || Load32(base, next + kFxState) != 1) return;
      const uint32_t a = Load32(base, slot + kFxId), b = Load32(base, next + kFxId);
      if (a > b) {
        Store32(base, slot + kFxId, b);
        Store32(base, next + kFxId, a);
      }
    }
  }
}

// The first loaded slot (state 2) with this effect id, or 0.
uint32_t FxFindLoaded(const u8* base, uint32_t fx, uint32_t id) {
  const int32_t used = S32(Load32(base, fx + kFxUsed));
  for (int32_t i = 0; i < used; ++i) {
    const uint32_t slot = fx + uint32_t(i) * kFxSlot;
    if (Load32(base, slot + kFxId) == id && Load32(base, slot + kFxState) == 2) return slot;
  }
  return 0;
}
// FxManager_Play(fx, id): starts the first loaded slot of the effect (state 3, mode 0); the slot or 0.
void Native_FxManager_Play(PPCContext& ctx, u8* base) {
  const uint32_t slot = FxFindLoaded(base, ctx.r3.u32, ctx.r4.u32);
  if (slot != 0) {
    Store32(base, slot + kFxState, 3);
    Store32(base, slot + kFxMode, 0);
  }
  Ret(ctx, slot);
}

// ------------------------------------------------------------------------------------------------
// Text
// ------------------------------------------------------------------------------------------------

template <int W>
uint32_t LoadC(const u8* base, uint32_t a) {
  if constexpr (W == 1) return Load8(base, a);
  return Load16(base, a);
}

// The next token: skips separators, then takes at least one character up to the next separator.
// Returns the start; the end goes to *end. It does not stop at a terminating zero, like the original.
template <int W>
uint32_t NextToken(const u8* base, uint32_t text, uint32_t separators, uint32_t* end) {
  auto separator = [&](uint32_t c) {
    for (uint32_t s = separators; LoadC<W>(base, s) != 0; s += W)
      if (LoadC<W>(base, s) == c) return true;
    return false;
  };
  while (separator(LoadC<W>(base, text))) text += W;
  uint32_t e = text + W;
  while (!separator(LoadC<W>(base, e))) e += W;
  *end = e;
  return text;
}

// Text_NextToken(text, end*, separators) and the UTF-16 version.
void Native_Text_NextToken(PPCContext& ctx, u8* base) {
  uint32_t end;
  const uint32_t at = ctx.r4.u32, start = NextToken<1>(base, ctx.r3.u32, ctx.r5.u32, &end);
  Store32(base, at, end);
  Ret(ctx, start);
}
void Native_Text_NextTokenW(PPCContext& ctx, u8* base) {
  uint32_t end;
  const uint32_t at = ctx.r4.u32, start = NextToken<2>(base, ctx.r3.u32, ctx.r5.u32, &end);
  Store32(base, at, end);
  Ret(ctx, start);
}

// A position in a table's text, moving one token at a time.
template <int W>
struct Reader {
  PPCContext& ctx;
  u8* base;
  uint32_t at;

  uint32_t Token(uint32_t separators = W == 1 ? kBlanks : kBlanksW) {
    return NextToken<W>(base, at, separators, &at);
  }
  int32_t Int() { return S32(Call(W == 1 ? sub_8220B1F0 : sub_8220B200, ctx, base, Token())); }
  // The first letter of the next token.
  int8_t Letter() { return int8_t(Load8(base, Token())); }
  // A 0 or 1 column: true unless the token starts with '0'.
  bool Flag() { return Load8(base, Token()) != '0'; }
  // An enum word: ends the token with a zero in the text, and looks it up.
  uint32_t Word(GuestFn from_word) {
    const uint32_t word = Token();
    Store8(base, at, 0);
    ++at;
    return uint32_t(Call(from_word, ctx, base, word));
  }
  double Float() {
    Call(sub_8220B538, ctx, base, Token());
    return ctx.f1.f64;
  }
  // After a line end.
  void SkipLine() {
    while (LoadC<W>(base, at) != '\n') at += W;
    at += W;
  }
};

// "Count n MinID a MaxID b": three names, each followed by its number.
template <int W>
void ReadCounts(Reader<W>& in, int32_t* count, int32_t* min_id, int32_t* max_id) {
  for (int32_t* value : {count, min_id, max_id}) {
    in.Token();
    *value = in.Int();
  }
}

// Reads the header of a table file and allocates the records. For a table that has them already
// the count and ids must be the same. Leaves the position at the first row.
template <int W>
void ReadHeader(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, position = ctx.r4.u32;
  Frame frame(ctx, base, 0x90);
  Reader<W> in{ctx, base, Load32(base, position)};
  int32_t count, min_id, max_id;
  ReadCounts(in, &count, &min_id, &max_id);
  uint32_t v = BaseOf(base, table);
  if (Load32(base, v + kData) != 0) {
    if (count != S32(Load32(base, v + kCount)) || min_id != S32(Load32(base, v + kMinId)) ||
        max_id != S32(Load32(base, v + kMaxId)))
      return Ret(ctx, 0);
  } else {
    if (min_id > max_id) return Ret(ctx, 0);
    Store32(base, v + kCount, uint32_t(count));
    Store32(base, v + kMinId, uint32_t(min_id));
    Store32(base, v + kMaxId, uint32_t(max_id));
    const int32_t bytes = S32(Load32(base, v + kCount) * Load32(base, v + kSize));
    if (bytes <= 0) return Ret(ctx, 0);
    const uint32_t data = uint32_t(Call(sub_82175450, ctx, base, uint64_t(bytes)));
    v = BaseOf(base, table);
    Store32(base, v + kData, data);
  }
  in.SkipLine();
  in.SkipLine();
  Store32(base, position, in.at);
  Ret(ctx, 1);
}
void Native_CAetEntitySetBase_ReadHeader(PPCContext& ctx, u8* base) { ReadHeader<1>(ctx, base); }
void Native_CUetEntitySetBase_ReadHeader(PPCContext& ctx, u8* base) { ReadHeader<2>(ctx, base); }

// iLoadFromFile(table, path, read_row): reads a file into the table. Each row starts with the id;
// read_row gets the record, the rest of the row and [table + 8], and returns where it stopped.
template <int W>
void LoadFromFile(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, path = ctx.r4.u32, read_row = ctx.r5.u32;
  Frame frame(ctx, base, 0xB0);
  const uint32_t position = frame.At(0x50), file_size = frame.At(0x54);
  Store32(base, file_size, 0);
  const uint32_t file = uint32_t(Call(sub_82177BC0, ctx, base, path, file_size));
  if (file == 0) {
    Call(sub_820C631C, ctx, base, W == 1 ? 0x82001244 : 0x82001284, path);
    return Ret(ctx, 0);
  }
  if (W == 2 && Load16(base, file) != 0xFEFF) return Ret(ctx, 0);
  Store32(base, position, file);
  const bool loaded = Load32(base, BaseOf(base, table) + kData) != 0;
  if (Call(W == 1 ? sub_820CBE78 : sub_820CC2F8, ctx, base, table, position) == 0) return Ret(ctx, 0);
  uint32_t record = Load32(base, BaseOf(base, table) + kData);
  Reader<W> in{ctx, base, Load32(base, position)};
  for (int32_t i = 0; i < S32(Load32(base, BaseOf(base, table) + kCount)); ++i) {
    const uint32_t id = uint32_t(in.Int());
    if (loaded) {
      record = CallVirtual(ctx, base, BaseOf(base, table) + kIds, 1, id);
      if (record == 0) {
        Call(sub_820C631C, ctx, base, 0x82001228, id, path);
        continue;
      }
    } else {
      CallVirtual(ctx, base, table, 0, record, id);  // sets the id
    }
    in.at = uint32_t(Call(rex::ppc::ResolveFunction(read_row), ctx, base, record, in.at, Load32(base, table + 8)));
    if (!loaded) record += Load32(base, BaseOf(base, table) + kSize);
  }
  Ret(ctx, 1);
}
void Native_CAetEntitySetBase_iLoadFromFile(PPCContext& ctx, u8* base) { LoadFromFile<1>(ctx, base); }
void Native_CUetEntitySetBase_iLoadFromFile(PPCContext& ctx, u8* base) { LoadFromFile<2>(ctx, base); }

// TableDirect_LoadAndIndex(table, path, read_row): the slots are built by the first file.
void Native_TableDirect_LoadAndIndex(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const bool loaded = Load32(base, BaseOf(base, table) + kData) != 0;
  sub_820CBFE0(ctx, base);
  if (ctx.r3.s32 == 0) return;
  if (loaded) return Ret(ctx, 1);
  Call(sub_820CB9E8, ctx, base, table + 0xC);
}

// TableByCategory_LoadAndIndex(table, path, read_row)
void Native_TableByCategory_LoadAndIndex(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  Frame frame(ctx, base, 0x70);
  const bool loaded = Load32(base, BaseOf(base, table) + kData) != 0;
  sub_820CBFE0(ctx, base);
  if (ctx.r3.s32 == 0) return;
  if (!loaded) Call(sub_820CBB90, ctx, base, table + 0xC);
  Ret(ctx, 1);
}

// A text in a UTF-16 table: a token, or everything between two quotes. A line end just before the
// closing quote is left out. Gives the start and length; the position moves behind it.
struct Text {
  uint32_t start;
  int32_t length;
};
Text QuotedText(PPCContext& ctx, u8* base, Reader<2>& in) {
  uint32_t start = in.Token();
  uint32_t end = in.at;
  if (Load16(base, start) == '"') {
    start += 2;
    const uint32_t quote = uint32_t(Call(sub_8220B210, ctx, base, start, '"'));
    end = quote;
    if (Load16(base, quote - 2) == '\n' && quote > start + 4) end = quote - 2;
    in.at = quote + 2;
  }
  return {start, S32(end - start) >> 1};
}

// CDescriptionManager::LoadFromFile(table, path, texts): a .DSP file, {id, text* ...} per record.
// Only one file per table.
void Native_CDescriptionManager_LoadFromFile(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32, path = ctx.r4.u32;
  const int32_t texts = ctx.r5.s32;
  Frame frame(ctx, base, 0xB0);
  uint32_t v = BaseOf(base, table);
  if (Load32(base, v + kData) != 0) {
    Call(sub_820C631C, ctx, base, 0x82001300, path);
    return Ret(ctx, 0);
  }
  const uint32_t file = uint32_t(Call(sub_82177BC0, ctx, base, path, frame.At(0x54)));
  if (file == 0) {
    Call(sub_820C631C, ctx, base, 0x820012C4, path);
    return Ret(ctx, 0);
  }
  if (Load16(base, file) != 0xFEFF) return Ret(ctx, 0);
  Reader<2> in{ctx, base, file};
  for (uint32_t field : {kCount, kMinId, kMaxId}) {
    in.Token();
    const uint32_t value = uint32_t(in.Int());
    Store32(base, BaseOf(base, table) + field, value);
  }
  v = BaseOf(base, table);
  if (S32(Load32(base, v + kMinId)) > S32(Load32(base, v + kMaxId))) return Ret(ctx, 0);
  const int32_t bytes = S32(Load32(base, v + kCount) * 12);
  if (bytes <= 0) return Ret(ctx, 1);
  const uint32_t data = uint32_t(Call(sub_82175450, ctx, base, uint64_t(bytes)));
  Store32(base, BaseOf(base, table) + kData, data);
  in.SkipLine();
  in.SkipLine();
  for (int32_t i = 0; i < S32(Load32(base, BaseOf(base, table) + kCount)); ++i) {
    const uint32_t id = in.Token(kBlanksQuoteW);
    const uint32_t record = RecordAt(ctx, base, BaseOf(base, table) + kRecords, i);
    if (record == 0) continue;
    Store32(base, record, uint32_t(Call(sub_8220B200, ctx, base, id)));
    for (int32_t k = 0; k < texts; ++k) {
      const Text text = QuotedText(ctx, base, in);
      const uint32_t length = uint32_t(text.length) * 2;
      if (S32(length + 2) <= 0) continue;
      const uint32_t copy = uint32_t(Call(sub_82175448, ctx, base, length + 2));
      Store32(base, record + 4 + uint32_t(k) * 4, copy);
      Call(sub_8220A910, ctx, base, copy, text.start, length);
      Store16(base, copy + length, 0);
    }
  }
  Ret(ctx, 1);
}

// ------------------------------------------------------------------------------------------------
// Enum words (compared without regard to case)
// ------------------------------------------------------------------------------------------------

struct Name {
  const char* word;
  int32_t value;
};

int32_t FromWord(const u8* base, uint32_t word, std::initializer_list<Name> names, int32_t otherwise) {
  auto lower = [](uint8_t c) { return c >= 'A' && c <= 'Z' ? uint8_t(c + 32) : c; };
  for (const Name& name : names) {
    for (uint32_t i = 0;; ++i) {
      const uint8_t a = lower(Load8(base, word + i)), b = lower(uint8_t(name.word[i]));
      if (a != b) break;
      if (a == 0) return name.value;
    }
  }
  return otherwise;
}

// When an ability can be used.
void Native_AbilityCondition_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32,
                     {{"AbnormalStatus", 1}, {"Movable", 2}, {"Armed", 3}, {"HPNonFull", 4}, {"SPNonFull", 5},
                      {"APNonFull", 6}, {"FGSPNonFull", 7}, {"MoraleNonFull", 8}, {"MoraleNonZero", 9}},
                     0));
}
// When a passive ability works.
void Native_AbilityTiming_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32,
                     {{"Always", 1}, {"HighMorale", 2}, {"LowMorale", 3}, {"NearDeath", 4}, {"BattleStart", 5}}, 0));
}
// What an ability restores or gives.
void Native_AbilityEffect_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32,
                     {{"Cure", 1}, {"HP", 2}, {"AP", 3}, {"FG", 4}, {"Morale", 5}, {"Invincible", 6}}, 0));
}
// The shape of an attack's range.
void Native_AttackRangeType_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32, {{"CROSS", 1}, {"MELEE2", 2}, {"MELEE3", 3}, {"RANGED", 4}, {"RECT", 5}}, 0));
}
// How far up or down an attack reaches ("SAME" is 0).
void Native_AttackHeight_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32, {{"DIFF1", 1}, {"RAY", 2}, {"NONE", 3}}, 0));
}
// For skills: as above, and LV3 (-1, the character's own level 3 attack). Unknown words are RANGED.
void Native_SkillRangeType_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32,
                     {{"CROSS", 1}, {"MELEE2", 2}, {"MELEE3", 3}, {"RANGED", 4}, {"RECT", 5}, {"LV3", -1}}, 4));
}
// A skill's special effect: the attack types of AttackType_FromLetter, states and stat changes.
void Native_SkillEffect_FromWord(PPCContext& ctx, u8* base) {
  RetS(ctx, FromWord(base, ctx.r3.u32,
                     {{"L", 1}, {"K", 2}, {"F", 3}, {"P", 4}, {"POISON", 5}, {"SILENT", 6}, {"BLIND", 7},
                      {"HEAVY", 8}, {"SLOW", 9}, {"STEAL", 10}, {"STR", 11}, {"VIT", 12}, {"DEX", 13},
                      {"MGR", 14}, {"GREEN", 15}},
                     0));
}
// The type of a character's special attacks; "N" and anything else is 0.
void Native_AttackType_FromLetter(PPCContext& ctx, u8* base) {
  switch (ctx.r3.u8) {
    case 'L': return Ret(ctx, 1);
    case 'K': return Ret(ctx, 2);
    case 'F': return Ret(ctx, 3);
    case 'P': return Ret(ctx, 4);
    default: return Ret(ctx, 0);
  }
}
// Elements are 1..8 in the files and 0..7 in memory, with 7 and 8 kept in order but anything else
// becoming 6.
void Native_Element_FromNumber(PPCContext& ctx, u8* base) {
  const uint32_t n = ctx.r3.u32 - 1;
  Ret(ctx, n <= 7 ? n : 6);
}

// ------------------------------------------------------------------------------------------------
// One row of each file: f(record, text, [table + 8]), returns where the row's text ends
// ------------------------------------------------------------------------------------------------

using Columns = Reader<1>;

void SetBit(u8* base, uint32_t a, uint32_t bit, bool on) {
  const uint32_t v = Load32(base, a);
  Store32(base, a, on ? v | 1u << bit : v & ~(1u << bit));
}
void SetBit8(u8* base, uint32_t a, uint32_t bit, bool on) {
  const uint8_t v = Load8(base, a);
  Store8(base, a, uint8_t(on ? v | 1u << bit : v & ~(1u << bit)));
}
void Bytes(Columns& in, uint32_t record, std::initializer_list<uint32_t> offsets) {
  for (uint32_t offset : offsets) Store8(in.base, record + offset, uint8_t(in.Int()));
}
void Halves(Columns& in, uint32_t record, std::initializer_list<uint32_t> offsets) {
  for (uint32_t offset : offsets) Store16(in.base, record + offset, uint16_t(in.Int()));
}
void Words(Columns& in, uint32_t record, std::initializer_list<uint32_t> offsets) {
  for (uint32_t offset : offsets) Store32(in.base, record + offset, uint32_t(in.Int()));
}

// MELEE2 and MELEE3 ranges have a fixed reach of 2 and 1, no length and the same height.
// Fields: type, range, length, height.
void FixMeleeRange(u8* base, uint32_t type, uint32_t range, uint32_t length, uint32_t height) {
  const int8_t t = int8_t(Load8(base, type));
  if (t != 2 && t != 3) return;
  Store8(base, range, t == 2 ? 2 : 1);
  Store8(base, height, 0);
  Store8(base, length, 0);
}

// CHAR.CP1: Radius, DFF, Motion, ANM, State, State Trait, RHW DFF, RHW ANM, LHW DFF, LHW ANM,
// Move, Jump, level 1 weapon, ATKTYPE (Physical or Magic), RANGETYPE, RANGE, RANGELENTH, Height.
// (DFF and ANM are the model and animation numbers; RHW and LHW the right and left hand weapon.)
void Native_CharTable_ReadModelRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  SetBit8(base, c + 0x84, 7, in.Int() != 0);
  Words(in, c, {0x3C, 0x54, 0x40, 0x58, 0x5C, 0x44, 0x48, 0x4C, 0x50});
  Bytes(in, c, {0xA, 0xB});
  Words(in, c, {0x60});
  const int8_t attack = in.Letter();
  if (attack == 'M') Store8(base, c + 0xC, 1);
  if (attack == 'P') Store8(base, c + 0xC, 0);
  Store8(base, c + 0xF8, uint8_t(in.Word(sub_820CE000)));
  Bytes(in, c, {0xF9, 0xFA});
  const bool is_233 = Load16(base, c + 2) == 233;  // one character is different here
  Store8(base, c + 0xFC, is_233);
  Store8(base, c + 0xFD, !is_233);
  Store8(base, c + 0xFB, uint8_t(in.Word(sub_820CE0C8)));
  FixMeleeRange(base, c + 0xF8, c + 0xF9, c + 0xFA, c + 0xFB);
  if (Load8(base, c + 0xC) == 0) {
    // A physical attacker in melee range: MELEE2, MELEE3, or CROSS with a reach of 1.
    const int8_t type = int8_t(Load8(base, c + 0xF8)), range = int8_t(Load8(base, c + 0xF9));
    if (type == 2 || type == 3 || (type == 1 && range < 2)) Store8(base, c, 1);
    for (uint32_t flag : {0x10Du, 0x111u, 0x115u}) Store8(base, c + flag, 1);
  }
  Ret(ctx, in.at);
}

// CHAR.CP2: LV3 TYPE, LV3 Type Range, then for EX1 and EX2: RANGETYPE, RANGE, RANGELENTH, Height,
// TYPE; EX2 TYPE RANGE, EX2 Air.
void Native_CharTable_ReadSpecialAttackRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  auto type = [&] {
    const int8_t letter = in.Letter();
    return uint16_t(Call(sub_820CE148, ctx, base, uint8_t(letter)));
  };
  Store16(base, c + 0x10A, type());
  Bytes(in, c, {0x10C});
  Store8(base, c + 0xFE, uint8_t(in.Word(sub_820CE000)));
  Bytes(in, c, {0xFF, 0x100});
  Store8(base, c + 0x102, 1);
  Store8(base, c + 0x101, uint8_t(in.Word(sub_820CE0C8)));
  Store16(base, c + 0x10E, type());
  Store8(base, c + 0x110, 0);
  Store8(base, c + 0x104, uint8_t(in.Word(sub_820CE000)));
  Bytes(in, c, {0x105, 0x106});
  Store8(base, c + 0x107, uint8_t(in.Word(sub_820CE0C8)));
  Store16(base, c + 0x112, type());
  Bytes(in, c, {0x114, 0x108});
  FixMeleeRange(base, c + 0xFE, c + 0xFF, c + 0x100, c + 0x101);
  FixMeleeRange(base, c + 0x104, c + 0x105, c + 0x106, c + 0x107);
  Ret(ctx, in.at);
}

// CHAR.CP3: general, order, Class, AI, sees hidden units, Job, Element, HP, SP, CP, stamina,
// strength, wisdom, will, speed, luck, resistance to wind, water, fire, earth, dark and holy, three
// special skills with the level they come at, two item drops with their chance in percent.
// Counts the generals in the table.
void Native_CharTable_ReadStatsRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32, generals = ctx.r5.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  const uint8_t general = uint8_t(in.Int());
  Store8(base, c + 1, general);
  if (general != 0 && generals != 0) Store32(base, generals, Load32(base, generals) + 1);
  Halves(in, c, {4});
  Bytes(in, c, {8, 9});
  SetBit8(base, c + 0x84, 6, in.Int() != 0);
  Store8(base, c + 7, uint8_t(in.Int() - 1));
  const int32_t element = in.Int();
  Store8(base, c + 0xE, uint8_t(Call(sub_820CF5C8, ctx, base, uint64_t(int64_t(element)))));
  Halves(in, c, {0x38, 0x3A});
  Bytes(in, c, {0xD, 0x10, 0xF, 0x11, 0x12, 0x13, 0x14, 0x15, 0x16, 0x17, 0x18, 0x1A, 0x19});
  for (uint32_t skill = 0; skill < 3; ++skill) {
    Words(in, c, {0x20 + skill * 4});
    Bytes(in, c, {0x1B + skill});
  }
  for (uint32_t drop = 0; drop < 2; ++drop) {
    Words(in, c, {0x2C + drop * 4});
    Bytes(in, c, {0x34 + drop});
  }
  Store8(base, c + 7, uint8_t(std::clamp<int8_t>(int8_t(Load8(base, c + 7)), 0, 6)));
  Ret(ctx, in.at);
}

// CHAR.CP4: LV1 FX, LV2 FX, LV3 FX and type, EX1 FX and type, EX2 FX and type, Bone4, map icon.
// The types are P or T, kept as bits 5, 4 and 3 of byte 84.
void Native_CharTable_ReadEffectRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Words(in, c, {0x64, 0x68});
  for (uint32_t i = 0; i < 3; ++i) {
    Words(in, c, {0x6C + i * 4});
    const int8_t type = in.Letter();
    if (type == 'P' || type == 'T') SetBit8(base, c + 0x84, 5 - i, type == 'P');
  }
  Words(in, c, {0x78, 0x7C});
  Ret(ctx, in.at);
}

// CHAR.CP5: 24 sound numbers: steps, landing, then attack, hit and voice for each attack, win
// voice, avoid, special voices.
void Native_CharTable_ReadSoundRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  for (uint32_t i = 0; i < 24; ++i) Words(in, c, {0x88 + i * 4});
  Ret(ctx, in.at);
}

// CHAR.CP6: Country, then ten flags: is in the army of nation 1 to 10 (bits 1 to 10).
void Native_CharTable_ReadCountryRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  Bytes(in, c, {6});
  for (uint32_t nation = 1; nation <= 10; ++nation) {
    const bool member = in.Int() != 0;
    const uint16_t armies = Load16(base, c + 0x36);
    Store16(base, c + 0x36, uint16_t(member ? armies | 1u << nation : armies & ~(1u << nation)));
  }
  Ret(ctx, in.at);
}

// CHAR.CP7: the weapon curve number, then the colors of the weapon's trail: StartHead, EndHead,
// StartTail, EndTail, each red, green, blue, alpha in the file and alpha first in memory.
void Native_CharTable_ReadTrailColorRow(PPCContext& ctx, u8* base) {
  const uint32_t c = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Words(in, c, {0x80});
  for (uint32_t color = c + 0xE8; color < c + 0xF8; color += 4) Bytes(in, color, {1, 2, 3, 0});
  Ret(ctx, in.at);
}

// ABILITY.APF: active, use condition, timing, "on its turn", special standby, immediate, AP/SP,
// repeatable, effect, Value, SP, then flags: dark, poison, silence, slow, heavy, blown away,
// floating, knocked down; strength, stamina, speed, wisdom, magic guard; effect number, sound.
void Native_AbilityTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t a = ctx.r3.u32, flags = a + 0x14;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  SetBit(base, flags, 31, in.Int() & 1);
  Store8(base, a + 2, uint8_t(in.Word(sub_820CD840)));
  Store8(base, a + 3, uint8_t(in.Word(sub_820CD988)));
  for (uint32_t bit : {27, 28, 29}) SetBit(base, flags, bit, in.Int() & 1);
  Halves(in, a, {8});
  SetBit(base, flags, 30, in.Int() & 1);
  Store8(base, a + 4, uint8_t(in.Word(sub_820CDA50)));
  Halves(in, a, {6, 0xA});
  for (uint32_t bit : {7, 6, 5, 4, 3, 1, 2, 0}) SetBit8(base, a, bit, in.Flag());
  for (uint32_t bit : {26, 25, 22, 24, 23}) SetBit(base, flags, bit, in.Flag());
  Words(in, a, {0xC, 0x10});
  Ret(ctx, in.at);
}

// SKILL.SPF: class (P, M or B), element, A/G, presentation (M or B), RANGETYPE, RANGE, RANGELENTH,
// Height, hits, base power, special effect, its VALUE, SP cost, morale needed, animation.
void Native_SkillTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  switch (in.Letter()) {
    case 'P': Store8(base, s + 4, 0); break;
    case 'M': Store8(base, s + 4, 1); break;
    case 'B': Store8(base, s + 4, 2); break;
  }
  const int32_t element = in.Int();
  Store8(base, s + 5, uint8_t(Call(sub_820CF5C8, ctx, base, uint64_t(int64_t(element)))));
  switch (in.Letter()) {
    case 'A': Store8(base, s + 0x20, 1); break;
    case 'G': Store8(base, s + 7, 1); break;
  }
  switch (in.Letter()) {
    case 'M': Store8(base, s + 6, 0); break;
    case 'B': Store8(base, s + 6, 1); break;
  }
  Store8(base, s + 0x1C, uint8_t(in.Word(sub_820CF640)));
  Bytes(in, s, {0x1D, 0x1E});
  Store8(base, s + 0x1F, uint8_t(in.Word(sub_820CE0C8)));
  Bytes(in, s, {8});
  Halves(in, s, {0xC});
  Store8(base, s + 9, uint8_t(in.Word(sub_820CF728)));
  Bytes(in, s, {0xA});
  Halves(in, s, {0xE, 0x10});
  Words(in, s, {0x14});
  // Effects 1 to 4 are attack types; F and P come with a range (the effect's value).
  Store32(base, s + 0x18, 0);
  const int8_t effect = int8_t(Load8(base, s + 9));
  if (effect >= 1 && effect <= 4) Store16(base, s + 0x18, uint16_t(effect));
  if (effect == 3 || effect == 4) Store8(base, s + 0x1A, Load8(base, s + 0xA));
  Ret(ctx, in.at);
}

// THING.TPF: -, DFF, DFF2, ANM2, OpenFX, DeathFX (chests and other objects on the map).
void Native_ThingTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t t = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Halves(in, t, {2});
  Words(in, t, {4, 8, 0xC, 0x10, 0x14});
  Ret(ctx, in.at);
}

// ITEM.IPF: PRICE, then three materials for forging it: M1, M1_Count, M2, M2_Count, M3, M3_Count.
void Native_ItemTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t i = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Words(in, i, {4, 8, 0x14, 0xC, 0x18, 0x10, 0x1C});
  Ret(ctx, in.at);
}

// EQUIP.EP1: CP, HP, SP, Atk, M-Atk, Def, M-Def, Move, Build, Strength, Wisdom, M Guard, Speed,
// Luck, WIND, WATER, FIRE, EARTH, DARK, HOLY, Skill.
void Native_EquipTable_ReadStatsRow(PPCContext& ctx, u8* base) {
  const uint32_t e = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Bytes(in, e, {4});
  Halves(in, e, {6, 8, 0xA, 0xC, 0xE, 0x10});
  Bytes(in, e, {5, 0x1D, 0x1C, 0x1E, 0x1F, 0x20, 0x21, 0x22, 0x23, 0x24, 0x25, 0x27, 0x26});
  Words(in, e, {0x18});
  Ret(ctx, in.at);
}

// EQUIP.EP2: T01 to T19, flags kept as bits 1 to 19.
void Native_EquipTable_ReadTraitRow(PPCContext& ctx, u8* base) {
  const uint32_t e = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  for (uint32_t bit = 1; bit <= 19; ++bit) SetBit(base, e + 0x14, bit, in.Int() != 0);
  Ret(ctx, in.at);
}

// LEGION.LPF: Lord ID, Reserve No, Power, R, G, B, Friendship.
void Native_LegionTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t l = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  Halves(in, l, {2});
  Bytes(in, l, {1});
  Halves(in, l, {4});
  uint32_t color = 0xFF;  // alpha, then R, G, B
  for (int i = 0; i < 3; ++i) color = color << 8 | uint8_t(in.Int());
  Store32(base, l + 8, color);
  Halves(in, l, {0xC});
  Ret(ctx, in.at);
}

// DOMAIN.DPF: Nation ID, five neighbouring domains.
void Native_DomainTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t d = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x80);
  Bytes(in, d, {1, 2, 3, 4, 5, 6});
  Ret(ctx, in.at);
}

// MISC\2100001.UTF to 2100005: a character's level and equipment at a point of the story:
// LvUpMin, LvUpMax, WeaponLv, WeaponElement, Armor, Accessary1, Accessary2, Seal 1, 2, 3.
void Native_LevelUpTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t l = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Bytes(in, l, {4, 5, 6});
  const int32_t element = in.Int();
  Store8(base, l + 7, uint8_t(Call(sub_820CF5C8, ctx, base, uint64_t(int64_t(element)))));
  Words(in, l, {8, 0xC, 0x10, 0x14, 0x18, 0x1C});
  Ret(ctx, in.at);
}

// MissionD.txt (UTF-16): Name, kept in the record (39 characters at most), and Desc, allocated.
void Native_MissionTextTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t m = ctx.r3.u32;
  Frame frame(ctx, base, 0x90);
  Reader<2> in{ctx, base, ctx.r4.u32};
  const Text name = QuotedText(ctx, base, in);
  const int32_t length = std::min(name.length, 39);
  Call(sub_8220A910, ctx, base, m + 4, name.start, uint64_t(int64_t(length + 1) * 2));
  Store16(base, m + 4 + uint32_t(length) * 2, 0);
  Store32(base, m + 0x54, 0);
  in.at = uint32_t(Call(sub_8220B210, ctx, base, in.at, '"'));
  if (Load16(base, in.at) == '"') in.at += 2;
  const uint32_t desc = in.Token(kQuoteW);
  const uint32_t bytes = (in.at - desc) & ~1u;
  if (Load16(base, in.at) == '"') in.at += 2;
  if (bytes != 0) {
    const uint32_t copy = uint32_t(Call(sub_82175448, ctx, base, bytes + 2));
    Store32(base, m + 0x54, copy);
    Call(sub_8220A910, ctx, base, copy, desc, bytes);
    Store16(base, Load32(base, m + 0x54) + bytes, 0);
  }
  Ret(ctx, in.at);
}

// RANDITEM\*.RIT: PERCENT (the id is the item).
void Native_RandomItemTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t r = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Words(in, r, {4});
  Ret(ctx, in.at);
}

// BTLDLG.BDE: A and B, the two characters who talk when they meet (the id is the dialogue).
void Native_BattleDialogueTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t d = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x70);
  Halves(in, d, {4, 6});
  Ret(ctx, in.at);
}

// fctiwz, then the low byte.
uint8_t TruncateToByte(double v) {
  if (!(v > -2147483648.0)) return 0;  // also NaN
  if (v >= 2147483647.0) return 0xFF;
  return uint8_t(int32_t(v));
}

// ACTOR\STATE\*.AST: a column that is not used, a number, then two pairs of numbers kept as bytes.
void Native_StateTraitTable_ReadRow(PPCContext& ctx, u8* base) {
  const uint32_t s = ctx.r3.u32;
  Columns in{ctx, base, ctx.r4.u32};
  Frame frame(ctx, base, 0x90);
  in.Token();
  StoreF32(base, s + 4, float(in.Float()));
  for (uint32_t i = 8; i < 12; ++i) Store8(base, s + i, TruncateToByte(in.Float()));
  Ret(ctx, in.at);
}

// ------------------------------------------------------------------------------------------------
// One file each
// ------------------------------------------------------------------------------------------------

void LoadWith(PPCContext& ctx, u8* base, GuestFn load, uint32_t read_row) {
  ctx.r5.u64 = read_row;
  load(ctx, base);
}
// CHAR.CP3 to CP7: the row function gets the address of the count of generals.
void LoadCharWithCount(PPCContext& ctx, u8* base, uint32_t read_row) {
  Store32(base, ctx.r3.u32 + 8, ctx.r3.u32 + 0x18);
  LoadWith(ctx, base, sub_820CC168, read_row);
}
#define SF3_LOADER(name, load, read_row) \
  void Native_##name(PPCContext& ctx, u8* base) { LoadWith(ctx, base, load, read_row); }
SF3_LOADER(CharTable_LoadModels, sub_820CC168, 0x820CE190)
SF3_LOADER(CharTable_LoadSpecialAttacks, sub_820CC168, 0x820CE498)
void Native_CharTable_LoadStats(PPCContext& ctx, u8* base) { LoadCharWithCount(ctx, base, 0x820CE720); }
void Native_CharTable_LoadEffects(PPCContext& ctx, u8* base) { LoadCharWithCount(ctx, base, 0x820CEB18); }
void Native_CharTable_LoadSounds(PPCContext& ctx, u8* base) { LoadCharWithCount(ctx, base, 0x820CECE0); }
void Native_CharTable_LoadCountries(PPCContext& ctx, u8* base) { LoadCharWithCount(ctx, base, 0x820CED48); }
void Native_CharTable_LoadTrailColors(PPCContext& ctx, u8* base) { LoadCharWithCount(ctx, base, 0x820CEDF0); }
SF3_LOADER(AbilityTable_Load, sub_820CBFE0, 0x820CDB38)
SF3_LOADER(SkillTable_Load, sub_820CBFE0, 0x820CF930)
SF3_LOADER(ThingTable_Load, sub_820CBFE0, 0x820CFC08)
SF3_LOADER(ItemTable_Load, sub_820CC1D8, 0x820CF3B8)
SF3_LOADER(EquipTable_LoadStats, sub_820CC1D8, 0x820CF0A0)
SF3_LOADER(EquipTable_LoadTraits, sub_820CC1D8, 0x820CF338)
SF3_LOADER(LegionTable_Load, sub_820CBFE0, 0x820CF4B8)
SF3_LOADER(DomainTable_Load, sub_820CBFE0, 0x820CF020)
SF3_LOADER(LevelUpTable_Load, sub_820CBFE0, 0x820D9870)
SF3_LOADER(MissionTextTable_Load, sub_820CC460, 0x820D9E78)
SF3_LOADER(RandomItemTable_Load, sub_820CBFE0, 0x8212C850)
SF3_LOADER(StateTraitTable_Load, sub_820CBFE0, 0x8212E818)
#undef SF3_LOADER

// Battle dialogue: 360 lines at most (the flags for the ones already heard have that size).
void Native_BattleDialogueTable_Load(PPCContext& ctx, u8* base) {
  const uint32_t table = ctx.r3.u32;
  Frame frame(ctx, base, 0x60);
  LoadWith(ctx, base, sub_820CBFE0, 0x8212CC10);
  const uint32_t count = BaseOf(base, table) + kCount;
  if (S32(Load32(base, count)) > 360) Store32(base, count, 360);
}

// Set_Add(set, path, number): loads a file into the set's next free table and gives it a number.
// A set is a table of tables: its own records are the table objects, starting 0xC into it.
void AddToSet(PPCContext& ctx, u8* base, uint32_t limit, uint32_t size, uint32_t number_at, GuestFn load) {
  const uint32_t set = ctx.r3.u32, number = ctx.r5.u32;
  Frame frame(ctx, base, 0x70);
  const int32_t used = S32(Load32(base, BaseOf(base, set) + kCount));
  if (used >= int32_t(limit)) return Ret(ctx, 0);
  ctx.r3.u64 = set + uint32_t(used) * size + 0xC;
  load(ctx, base);
  if (ctx.r3.s32 == 0) return Ret(ctx, 0);
  Store32(base, set + Load32(base, BaseOf(base, set) + kCount) * size + number_at, number);
  const uint32_t v = BaseOf(base, set);
  Store32(base, v + kCount, Load32(base, v + kCount) + 1);
  if (S32(Load32(base, v + kMaxId)) < S32(number)) Store32(base, v + kMaxId, number);
  if (S32(Load32(base, v + kMinId)) > S32(number)) Store32(base, v + kMinId, number);
  Ret(ctx, 1);
}
void Native_LevelUpTableSet_Add(PPCContext& ctx, u8* base) { AddToSet(ctx, base, 8, 0x28, 0x18, sub_820D99B8); }
void Native_RandomItemTableSet_Add(PPCContext& ctx, u8* base) { AddToSet(ctx, base, 32, 0x28, 0x18, sub_8212C8A0); }
void Native_StateTraitTableSet_Add(PPCContext& ctx, u8* base) { AddToSet(ctx, base, 50, 0x30, 0x20, sub_8212E8D0); }

// ================================================================================================
// Self-test (SF3_NATIVE_TABLES=check)
// ================================================================================================

using NativeFn = void (*)(PPCContext&, u8*);

std::atomic<int> g_cases{0}, g_failures{0}, g_rows{0}, g_files{0};

// Reports the first three differences of each function.
void Fail(const char* name, const std::string& what) {
  static std::mutex mutex;
  static std::map<std::string, int> reported;
  ++g_failures;
  std::lock_guard lock(mutex);
  if (reported[name]++ < 3) REXLOG_WARN("[sf3 tables] self-test: {} differs: {}", name, what);
}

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
};

// Runs a function as the original and natively from the same region and registers.
struct Tester {
  PPCContext& ctx;
  u8* base;
  uint32_t region, size;
  Rng rng;
  std::vector<u8> before, after;

  void Fill(uint32_t at, uint32_t bytes) {
    for (uint32_t i = 0; i < bytes; ++i) Store8(base, at + i, uint8_t(rng.Next()));
  }
  void Run(const char* name, GuestFn original, NativeFn native, bool result = true) {
    ++g_cases;
    const PPCContext args = ctx;
    before.assign(base + region, base + region + size);
    original(ctx, base);
    const uint32_t r3 = ctx.r3.u32;
    after.assign(base + region, base + region + size);
    std::memcpy(base + region, before.data(), size);
    ctx = args;
    native(ctx, base);
    const uint32_t n3 = ctx.r3.u32;
    ctx = args;
    const auto diff = std::mismatch(after.begin(), after.end(), base + region);
    if ((result && r3 != n3) || diff.first != after.end())
      Fail(name, std::format("r3 {:08X} / {:08X}, first byte at +{:X}", r3, n3, diff.first - after.begin()));
  }
};

const char* const kTestWords[] = {
    "AbnormalStatus", "Movable", "Armed", "SPNonFull", "HPNonFull", "APNonFull", "FGSPNonFull", "MoraleNonFull",
    "MoraleNonZero", "Always", "HighMorale", "LowMorale", "NearDeath", "BattleStart", "Cure", "Morale",
    "Invincible", "HP", "AP", "FG", "SP", "CROSS", "MELEE2", "MELEE3", "RANGED", "RECT", "LV3", "DIFF1", "NONE",
    "RAY", "SAME", "L", "K", "F", "P", "M", "B", "T", "A", "G", "N", "STEAL", "POISON", "SILENT", "BLIND", "HEAVY",
    "SLOW", "STR", "VIT", "DEX", "MGR", "GREEN", "None", "MELEE", "cross", "Hp", "poisons", "0", "1", "-"};

// A random table value: a small or large number, a word or a fraction.
std::string RandomValue(Rng& rng) {
  if (rng.Chance(35)) {
    std::string word = kTestWords[rng.Below(std::size(kTestWords))];
    if (rng.Chance(15))
      for (char& c : word) c = char(rng.Chance(50) ? std::tolower(uint8_t(c)) : std::toupper(uint8_t(c)));
    return word;
  }
  if (rng.Chance(10)) return std::to_string(rng.Below(5000)) + "." + std::to_string(rng.Below(1000));
  const uint32_t limits[] = {2, 10, 300, 70000, 0x7FFFFFFF};
  return (rng.Chance(10) ? "-" : "") + std::to_string(rng.Below(limits[rng.Below(5)]));
}

void PutString(u8* base, uint32_t at, const std::string& s) { std::memcpy(base + at, s.c_str(), s.size() + 1); }
void PutStringW(u8* base, uint32_t at, const std::string& s) {
  for (size_t i = 0; i <= s.size(); ++i) Store16(base, at + uint32_t(i) * 2, uint8_t(s.c_str()[i]));
}

struct Entry {
  const char* name;
  uint32_t address;
  GuestFn original;
  NativeFn native;
};
#define SF3_TABLE(name, symbol)
#define SF3_TABLE_LOAD(name, symbol)
#define SF3_TABLE_TEXTS(name, symbol)
#define SF3_TABLE_SET(name, symbol)
#define SF3_TABLE_CALL(name, symbol, output)
#define SF3_TABLE_ENUM(name, symbol)
#define SF3_TABLE_ROW(name, symbol) {#name, 0, __imp__##symbol, Native_##name},
const Entry kRows[] = {
#include "sites/retail/table_sites.h"
};
#undef SF3_TABLE_ROW
#undef SF3_TABLE_ENUM
#define SF3_TABLE_ROW(name, symbol)
#define SF3_TABLE_ENUM(name, symbol) {#name, 0, __imp__##symbol, Native_##name},
const Entry kEnums[] = {
#include "sites/retail/table_sites.h"
};
#undef SF3_TABLE
#undef SF3_TABLE_LOAD
#undef SF3_TABLE_TEXTS
#undef SF3_TABLE_SET
#undef SF3_TABLE_CALL
#undef SF3_TABLE_ROW
#undef SF3_TABLE_ENUM

void SelfTest(PPCContext& ctx, u8* base) {
  const PPCContext saved = ctx;
  constexpr uint32_t kRegion = 0x8000;
  const uint32_t raw = uint32_t(Call(sub_821DD698, ctx, base, kRegion + 0x100));
  if (raw == 0) return;
  const uint32_t R = (raw + 0xFF) & ~0xFFu;
  const char* seed = std::getenv("SF3_TABLE_TEST_SEED");
  Tester t{ctx, base, R, kRegion, Rng{seed ? std::strtoull(seed, nullptr, 0) | 1 : 0x5EED5EEDull}, {}, {}};
  Rng& rng = t.rng;
  t.Fill(R, kRegion);

  // Words, letters, elements.
  for (const Entry& e : kEnums) {
    for (int i = 0; i < 300; ++i) {
      PutString(base, R + 0x100, i < int(std::size(kTestWords)) ? kTestWords[i] : RandomValue(rng));
      ctx.r3.u64 = R + 0x100;
      t.Run(e.name, e.original, e.native);
    }
  }
  for (uint32_t i = 0; i < 256; ++i) {
    ctx.r3.u64 = i;
    t.Run("AttackType_FromLetter", __imp__sub_820CE148, Native_AttackType_FromLetter);
    ctx.r3.s64 = int32_t(i) - 20;
    t.Run("Element_FromNumber", __imp__sub_820CF5C8, Native_Element_FromNumber);
  }

  // Tokens: random text made of separators, letters and zeros, ended by a separator.
  for (int i = 0; i < 2000; ++i) {
    const char chars[] = " \t\n\r\"ab1\0\xC3";
    for (uint32_t k = 0; k < 64; ++k) {
      const uint8_t c = k == 63 ? ' ' : k == 62 ? 'x' : uint8_t(chars[rng.Below(10)]);
      Store8(base, R + 0x100 + k, c);
      Store16(base, R + 0x200 + k * 2, rng.Chance(5) && k < 62 ? uint16_t(c << 8) : c);
    }
    ctx.r3.u64 = R + 0x100 + rng.Below(50);
    ctx.r4.u64 = R + 0x10;
    ctx.r5.u64 = kBlanks;
    t.Run("Text_NextToken", __imp__sub_820CBDF0, Native_Text_NextToken);
    ctx.r3.u64 = R + 0x200 + rng.Below(50) * 2;
    ctx.r4.u64 = R + 0x10;
    ctx.r5.u64 = rng.Chance(50) ? kBlanksW : kBlanksQuoteW;
    t.Run("Text_NextTokenW", __imp__sub_820CC248, Native_Text_NextTokenW);
  }

  // Rows of random values over random records. (The mission texts allocate: real rows only.)
  for (const Entry& e : kRows) {
    if (e.original == __imp__sub_820D9E78) continue;
    for (int i = 0; i < 400; ++i) {
      std::string row;
      for (int k = 0; k < 40; ++k) row += (rng.Chance(5) ? "\t\t" : "\t") + RandomValue(rng);
      PutString(base, R + 0x400, row + "\r\n");
      t.Fill(R + 0x100, 0x180);
      if (rng.Chance(10)) Store16(base, R + 0x102, 233);
      ctx.r3.u64 = R + 0x100;
      ctx.r4.u64 = R + 0x400;
      ctx.r5.u64 = rng.Chance(50) ? R + 0x20 : 0;
      t.Run(e.name, e.original, e.native);
    }
  }

  // Record lists and lookup, on a made-up table: the record is a 32-bit id and a value. The
  // offset table makes the object's virtual base sit 0x60 into it. Virtual functions are the
  // game's: 820C38A8 reads a 32-bit id, 820C0000 and 820C0020 are the direct table's.
  const uint32_t T = R + 0x1000, offsets = R + 0x40, accessor = R + 0x60, direct = R + 0x70;
  const uint32_t V = T + 0x60, data = R + 0x2000;
  for (int i = 0; i < 1500; ++i) {
    t.Fill(R + 0x1000, 0x1000);
    const bool items = rng.Chance(50);
    const uint32_t count = 1 + rng.Below(60), size = 8 + rng.Below(4) * 4;
    int32_t id = items ? 1300000 + int32_t(rng.Below(60000)) : int32_t(rng.Below(50)) - 10;
    const int32_t first = id;
    int32_t last = id;
    for (uint32_t k = 0; k < count; ++k) {
      Store32(base, data + k * size, uint32_t(id));
      Store32(base, data + k * size + 4, rng.Next());
      last = id;
      id += int32_t(items ? 10 * (1 + rng.Below(900)) : 1 + rng.Below(4));
    }
    Store32(base, offsets + 4, 0x60 - 4);   // for an offset pointer at object + 4
    Store32(base, offsets + 0xC, 0x60);     // for BaseOf(T)
    Store32(base, accessor, 0x820C38A8);
    Store32(base, direct, 0x820C0000);
    Store32(base, direct + 4, 0x820C0020);
    Store32(base, T, direct);
    Store32(base, T + 4, offsets + 8);
    Store32(base, V + kIds, accessor);
    Store32(base, V + kSize, size);
    Store32(base, V + kCount, count);
    Store32(base, V + kData, data);
    Store32(base, V + kMinId, uint32_t(first));
    Store32(base, V + kMaxId, uint32_t(last));
    auto any_id = [&] {
      return int64_t(rng.Chance(60) ? S32(Load32(base, data + rng.Below(count) * size))
                                    : first - 5 + int32_t(rng.Below(uint32_t(last - first) + 10)));
    };
    ctx.r3.u64 = V + kRecords;
    ctx.r4.s64 = int32_t(rng.Below(count + 6)) - 3;
    t.Run("TableRecords_At", __imp__sub_820CB220, Native_TableRecords_At);
    ctx.r3.u64 = V + kRecords;
    t.Run("TableRecords_ResetIdRange", __imp__sub_820CB750, Native_TableRecords_ResetIdRange, false);
    ctx.r3.u64 = T;
    t.Run("TableDirect_IdRange", __imp__sub_820C0000, Native_TableDirect_IdRange);
    ctx.r4.s64 = any_id();
    t.Run("TableDirect_SlotOfId", __imp__sub_820C0020, Native_TableDirect_SlotOfId);
    for (int k = 0; k < 4; ++k) {
      ctx.r3.u64 = T;
      ctx.r4.s64 = any_id();
      t.Run("TableSorted_IndexOfId", __imp__sub_820C0068, Native_TableSorted_IndexOfId);
      ctx.r5.s64 = rng.Below(count);
      ctx.r6.s64 = ctx.r5.s64 + rng.Below(count - uint32_t(ctx.r5.s64));
      t.Run("TableSorted_BinarySearch", __imp__sub_820CB768, Native_TableSorted_BinarySearch);
    }

    // The accessor's side: the pointer is to V+4, the table's offset pointer 4 (or C) before it.
    const uint32_t ids = V + kIds;
    Store32(base, offsets + 0x14, 4);  // from ids to the records
    Store32(base, ids - 4, offsets + 0x10);
    ctx.r3.u64 = ids;
    ctx.r4.s64 = any_id();
    t.Run("TableDense_FindById", __imp__sub_820C00D8, Native_TableDense_FindById);
    ctx.r4.s64 = first + int32_t(rng.Below(count * 100 + 200)) - 100;
    t.Run("TableBy100_FindById", __imp__sub_820C00F0, Native_TableBy100_FindById);
    ctx.r4.s64 = any_id();
    t.Run("TableLinear_FindById", __imp__sub_820CBD58, Native_TableLinear_FindById);

    // Categories: the index object is {-, offsets, six ranges}; the table object looks the same.
    ctx.r3.u64 = T;
    t.Run("TableByCategory_BuildRanges", __imp__sub_820CBB90, Native_TableByCategory_BuildRanges, false);
    Call(__imp__sub_820CBB90, ctx, base, T);
    for (int k = 0; k < 4; ++k) {
      ctx.r3.u64 = T;
      ctx.r4.s64 = any_id();
      t.Run("TableByCategory_IndexOfId", __imp__sub_820CBAE0, Native_TableByCategory_IndexOfId);
    }

    // Pairs in id order.
    const uint32_t pairs = R + 0x3000;
    int32_t pair_id = int32_t(rng.Below(20)) - 10;
    const int32_t pair_first = pair_id;
    int32_t pair_last = pair_id;
    for (uint32_t k = 0; k < count; ++k) {
      Store32(base, pairs + k * 8, uint32_t(pair_id));
      Store32(base, pairs + k * 8 + 4, rng.Next());
      pair_last = pair_id;
      pair_id += 1 + int32_t(rng.Below(4));
    }
    Store32(base, T + 0x10, uint32_t(pair_first));
    Store32(base, T + 0x14, uint32_t(pair_last));
    Store32(base, T + 0x18, pairs);
    for (int k = 0; k < 4; ++k) {
      ctx.r3.u64 = T;
      ctx.r4.s64 = pair_first - 3 + int32_t(rng.Below(uint32_t(pair_last - pair_first) + 6));
      ctx.r5.u64 = 0;
      ctx.r6.s64 = int32_t(count) - 1;
      t.Run("IdValueList_Find", __imp__sub_820CB378, Native_IdValueList_Find);
    }
  }

  Call(sub_821E88B8, ctx, base, raw);
  REXLOG_INFO("[sf3 tables] self-test: {} cases, {} differ", g_cases.load(), g_failures.load());
  ctx = saved;
}

// Reads a real row natively first, puts everything back, then runs the original and compares.
// Only the bytes between the row's start and end can be written (enum words are cut in place).
void CheckRow(const char* name, GuestFn original, NativeFn native, PPCContext& ctx, u8* base) {
  constexpr uint32_t kRecord = 0x118, kMaxRow = 0x4000;
  const uint32_t record = ctx.r3.u32, text = ctx.r4.u32, extra = ctx.r5.u32;
  const bool mission = original == __imp__sub_820D9E78, stats = original == __imp__sub_820CE720;
  // Records are smaller in most tables; the bytes behind belong to the next record or the heap,
  // so restore only what changed.
  const std::vector<u8> before(base + record, base + record + kRecord);
  const uint32_t generals = stats && extra ? Load32(base, extra) : 0;
  const PPCContext args = ctx;
  std::vector<u8> row(base + text, base + text + kMaxRow);
  native(ctx, base);
  const uint32_t native_end = ctx.r3.u32;
  std::vector<u8> result(base + record, base + record + kRecord);
  if (native_end - text > kMaxRow) return Fail(name, "the row is too long to check");
  const std::vector<u8> native_text(base + text, base + native_end + 1);
  std::vector<u8> native_desc;
  if (mission) {
    const uint32_t desc = Load32(base, record + 0x54);
    for (uint32_t a = desc; desc != 0; a += 2) {
      native_desc.push_back(base[a]);
      native_desc.push_back(base[a + 1]);
      if (Load16(base, a) == 0) break;
    }
    if (desc != 0) Call(sub_82175498, ctx, base, desc);
  }
  const uint32_t native_generals = stats && extra ? Load32(base, extra) : 0;
  for (uint32_t i = 0; i < kRecord; ++i)
    if (base[record + i] != before[i]) base[record + i] = before[i];
  for (uint32_t i = 0; i < native_text.size(); ++i)
    if (base[text + i] != row[i]) base[text + i] = row[i];
  if (stats && extra) Store32(base, extra, generals);
  ctx = args;
  original(ctx, base);
  ++g_rows;
  if (ctx.r3.u32 != native_end) Fail(name, std::format("end {:08X} / {:08X}", ctx.r3.u32, native_end));
  if (std::memcmp(native_text.data(), base + text, native_text.size()) != 0) Fail(name, "the text");
  if (stats && extra && Load32(base, extra) != native_generals) Fail(name, "the count of generals");
  if (mission) {
    const uint32_t desc = Load32(base, record + 0x54);
    if ((desc == 0) != native_desc.empty() ||
        (desc != 0 && std::memcmp(native_desc.data(), base + desc, native_desc.size()) != 0))
      Fail(name, "the description");
    std::memcpy(result.data() + 0x54, base + record + 0x54, 4);
  }
  const auto diff = std::mismatch(result.begin(), result.end(), base + record);
  if (diff.first != result.end()) Fail(name, std::format("record {:08X} at +{:X}", record, diff.first - result.begin()));
}

// Frees what a load allocated in a table we made.
struct TableView {
  uint32_t v, size, count, data, min_id, max_id;
};
TableView View(const u8* base, uint32_t table) {
  const uint32_t v = BaseOf(base, table);
  return {v, Load32(base, v + kSize), Load32(base, v + kCount), Load32(base, v + kData), Load32(base, v + kMinId),
          Load32(base, v + kMaxId)};
}

// Loads a file with the original, then natively into a copy of the table object made before, and
// compares the two. `native` starts with the file's own function, then uses the native versions of
// the loaders below it, called directly (the hooked symbols run the originals in this mode).
void CheckLoad(const char* name, GuestFn original, NativeFn native, PPCContext& ctx, u8* base) {
  constexpr uint32_t kObject = 0x80;  // the largest table object is 5C bytes
  const PPCContext args = ctx;
  const uint32_t table = ctx.r3.u32;
  const TableView before = View(base, table);
  const bool item = before.v - table > 0x30, chars = original == __imp__sub_820CE488 ||
                                                      original == __imp__sub_820CE710 || original == __imp__sub_820CEB00 ||
                                                      original == __imp__sub_820CECC8 || original == __imp__sub_820CED30 ||
                                                      original == __imp__sub_820CEDD8 || original == __imp__sub_820CF008;
  const uint32_t copy = uint32_t(Call(sub_821DD698, ctx, base, kObject));
  std::memcpy(base + copy, base + table, before.v - table + 0x1C);
  ctx = args;
  original(ctx, base);
  const PPCContext after = ctx;
  const TableView want = View(base, table);
  std::vector<u8> records;
  if (want.data) records.assign(base + want.data, base + want.data + uint64_t(want.size) * want.count);
  ctx = args;
  ctx.r3.u64 = copy;
  native(ctx, base);
  const TableView got = View(base, copy);
  ++g_files;
  if (uint32_t(ctx.r3.u32) != after.r3.u32) Fail(name, "the result");
  if (got.count != want.count || got.min_id != want.min_id || got.max_id != want.max_id || got.size != want.size)
    Fail(name, "the count or ids");
  else if (want.data && got.data) {
    for (uint64_t i = 0; i < records.size(); ++i) {
      if (original == __imp__sub_820D9FD0 && i % want.size >= 0x54 && i % want.size < 0x58) continue;  // a pointer
      if (base[got.data + i] != records[i]) {
        Fail(name, std::format("record {} at +{:X}", i / want.size, i % want.size));
        break;
      }
    }
  } else if ((want.data == 0) != (got.data == 0)) {
    Fail(name, "the records");
  }
  if (before.data == 0 && chars) {
    const uint32_t a = Load32(base, table + 0x14), b = Load32(base, copy + 0x14);
    for (uint32_t i = 0; i < want.max_id - want.min_id + 1; ++i) {
      const uint32_t x = Load32(base, a + i * 4), y = Load32(base, b + i * 4);
      if ((x ? x - want.data : 1) != (y ? y - got.data : 1)) {
        Fail(name, std::format("slot {}", i));
        break;
      }
    }
    if (b) Call(sub_82175498, ctx, base, b);
  }
  if (chars && Load32(base, table + 0x18) != Load32(base, copy + 0x18)) Fail(name, "the count of generals");
  if (item && !chars && std::memcmp(base + table + 0x14, base + copy + 0x14, 0x30) != 0) Fail(name, "the categories");
  if (before.data == 0 && got.data) Call(sub_82175498, ctx, base, got.data);
  Call(sub_821E88B8, ctx, base, copy);
  ctx = after;
  REXLOG_INFO("[sf3 tables] {}: {} records of {:X} bytes; so far {} rows and {} files checked, {} differ", name,
              want.count, want.size, g_rows.load(), g_files.load(), g_failures.load());
}

// The same for the description files: compares every text.
void CheckDescriptions(const char* name, GuestFn original, NativeFn native, PPCContext& ctx, u8* base) {
  const PPCContext args = ctx;
  const uint32_t table = ctx.r3.u32;
  const int32_t texts = ctx.r5.s32;
  const TableView before = View(base, table);
  const uint32_t copy = uint32_t(Call(sub_821DD698, ctx, base, 0x80));
  std::memcpy(base + copy, base + table, before.v - table + 0x1C);
  ctx = args;
  original(ctx, base);
  const PPCContext after = ctx;
  const TableView want = View(base, table);
  ctx = args;
  ctx.r3.u64 = copy;
  native(ctx, base);
  const TableView got = View(base, copy);
  ++g_files;
  if (ctx.r3.u32 != after.r3.u32) Fail(name, "the result");
  if (got.count != want.count || got.min_id != want.min_id || got.max_id != want.max_id ||
      (got.data == 0) != (want.data == 0)) {
    Fail(name, "the count or ids");
  } else if (before.data == 0 && want.data != 0) {
    for (uint32_t i = 0; i < want.count; ++i) {
      const uint32_t a = want.data + i * 12, b = got.data + i * 12;
      bool same = Load32(base, a) == Load32(base, b);
      for (int32_t k = 1; k <= 2; ++k) {
        const uint32_t x = Load32(base, a + uint32_t(k) * 4), y = Load32(base, b + uint32_t(k) * 4);
        if ((x == 0) != (y == 0) || (k > texts && y != 0)) same = false;
        if (x == 0 || y == 0) continue;
        for (uint32_t c = 0;; c += 2) {
          if (Load16(base, x + c) != Load16(base, y + c)) same = false;
          if (Load16(base, x + c) == 0 || !same) break;
        }
        Call(sub_82175498, ctx, base, y);
      }
      if (!same) Fail(name, std::format("record {}", i));
    }
    Call(sub_82175498, ctx, base, got.data);
  }
  Call(sub_821E88B8, ctx, base, copy);
  ctx = after;
}

// And for the numbered sets: loads into a copy of the set, then compares the set's own fields and
// the new table's number. The file's records were compared by CheckLoad.
void CheckSet(const char* name, GuestFn original, NativeFn native, PPCContext& ctx, u8* base) {
  const PPCContext args = ctx;
  const uint32_t set = ctx.r3.u32, size = original == __imp__sub_8212E8E0 ? 0x30 : 0x28;
  const TableView before = View(base, set);
  const uint32_t object = before.v - set + 0x1C;
  const uint32_t copy = uint32_t(Call(sub_821DD698, ctx, base, object));
  std::memcpy(base + copy, base + set, object);
  ctx = args;
  original(ctx, base);
  const PPCContext after = ctx;
  ctx = args;
  ctx.r3.u64 = copy;
  native(ctx, base);
  if (ctx.r3.u32 != after.r3.u32) Fail(name, "the result");
  if (std::memcmp(base + before.v + kCount, base + copy + (before.v - set) + kCount, 0x10) != 0)
    Fail(name, "the count or numbers");
  if (after.r3.u32 != 0) {
    const uint32_t table = 0xC + before.count * size;
    const TableView want = View(base, set + table), got = View(base, copy + table);
    if (std::memcmp(base + set + table + 8, base + copy + table + 8, 4) != 0 ||
        std::memcmp(base + want.v + kSize, base + got.v + kSize, 8) != 0 ||
        std::memcmp(base + want.v + kMinId, base + got.v + kMinId, size - (want.v + kMinId - set - table)) != 0)
      Fail(name, "the new table");
    if (got.data != 0) Call(sub_82175498, ctx, base, got.data);
  }
  ++g_files;
  Call(sub_821E88B8, ctx, base, copy);
  ctx = after;
}

// ------------------------------------------------------------------------------------------------
// The SF3_TABLE_CALL functions: checked on every call the game makes (they work on the game's
// own objects): the native version runs, its writes are undone, the original runs, and r3 and
// the memory each may write are compared.
// ------------------------------------------------------------------------------------------------

struct Range {
  uint32_t at, size;
};
enum class Output { IdRange, FxSlots, FxPlay };

std::vector<Range> OutputsOf(Output output, const PPCContext& ctx, const u8* base) {
  const uint32_t r3 = ctx.r3.u32;
  switch (output) {
    case Output::IdRange: return {{r3 + 0x10, 8}};
    case Output::FxSlots: return {{r3, std::min(Load32(base, r3 + kFxUsed), kFxSlots) * kFxSlot}};
    case Output::FxPlay: {
      const uint32_t slot = FxFindLoaded(base, r3, ctx.r4.u32);
      return {{slot + kFxState, 0xC}};
    }
  }
  return {};
}

void CheckCall(const char* name, GuestFn original, NativeFn native, Output output, PPCContext& ctx, u8* base) {
  std::vector<Range> ranges = OutputsOf(output, ctx, base);
  std::erase_if(ranges, [](const Range& r) { return r.at < 0x10000 || r.size == 0; });
  thread_local std::vector<u8> before, mine;
  before.clear();
  mine.clear();
  for (const Range& r : ranges) before.insert(before.end(), base + r.at, base + r.at + r.size);
  const PPCContext args = ctx;
  native(ctx, base);
  const uint32_t n3 = ctx.r3.u32, sp = ctx.r1.u32;
  for (const Range& r : ranges) mine.insert(mine.end(), base + r.at, base + r.at + r.size);
  const u8* from = before.data();
  for (const Range& r : ranges) {
    std::memcpy(base + r.at, from, r.size);
    from += r.size;
  }
  ctx = args;
  original(ctx, base);
  ++g_cases;
  if (output == Output::FxPlay && ctx.r3.u32 != n3) Fail(name, std::format("r3 {:08X} / native {:08X}", ctx.r3.u32, n3));
  if (sp != args.r1.u32) Fail(name, "the stack pointer moved");
  const u8* expected = mine.data();
  for (const Range& r : ranges) {
    const auto diff = std::mismatch(base + r.at, base + r.at + r.size, expected);
    if (diff.first != base + r.at + r.size) {
      Fail(name, std::format("memory at {:08X}+{:X}", r.at, diff.first - (base + r.at)));
      return;
    }
    expected += r.size;
  }
}

// ------------------------------------------------------------------------------------------------

enum class Mode { kNative, kOff, kCheck };
Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_TABLES");
    const std::string_view v = value ? value : "";
    const Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 tables] data tables: {}",
                m == Mode::kNative  ? "native"
                : m == Mode::kCheck ? "originals, checked against native (SF3_NATIVE_TABLES=check)"
                                    : "recompiled originals (SF3_NATIVE_TABLES=off)");
    return m;
  }();
  return mode;
}

// While a checked load runs natively, the functions it calls are the native ones too.
thread_local int t_native_load = 0;
bool UseNative() { return GetMode() == Mode::kNative || t_native_load > 0; }

void MaybeSelfTest(PPCContext& ctx, u8* base) {
  static std::atomic_flag done;
  if (GetMode() == Mode::kCheck && !done.test_and_set()) SelfTest(ctx, base);
}

template <NativeFn F>
void InNativeLoad(PPCContext& ctx, u8* base) {
  ++t_native_load;
  F(ctx, base);
  --t_native_load;
}

}  // namespace

// Each hook logs the first native call, to show which ones a session reached.
#define SF3_FIRST_CALL(name)      \
  static std::atomic_flag called; \
  if (!called.test_and_set()) REXLOG_INFO("[sf3 tables] first call: " #name);
#define SF3_TABLE(name, symbol)                                \
  REX_HOOK_RAW(symbol) {                                       \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    if (!UseNative()) return __imp__##symbol(ctx, base);       \
    SF3_FIRST_CALL(name)                                       \
    Native_##name(ctx, base);                                  \
  }
#define SF3_TABLE_ENUM SF3_TABLE
#define SF3_TABLE_ROW(name, symbol)                                                                \
  REX_HOOK_RAW(symbol) {                                                                           \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    if (GetMode() == Mode::kCheck && t_native_load == 0)                                           \
      return CheckRow(#name, __imp__##symbol, Native_##name, ctx, base);                           \
    if (!UseNative()) return __imp__##symbol(ctx, base);                                           \
    SF3_FIRST_CALL(name)                                                                           \
    Native_##name(ctx, base);                                                                      \
  }
#define SF3_CHECKED(check, name, symbol)                                                           \
  REX_HOOK_RAW(symbol) {                                                                           \
    if (::sf3::Journaling()) [[unlikely]] /* a check in sf3_screens.cpp records it */ \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);     \
    MaybeSelfTest(ctx, base);                                                                      \
    if (GetMode() == Mode::kCheck && t_native_load == 0)                                           \
      return check(#name, __imp__##symbol, InNativeLoad<Native_##name>, ctx, base);                \
    if (!UseNative()) return __imp__##symbol(ctx, base);                                           \
    SF3_FIRST_CALL(name)                                                                           \
    Native_##name(ctx, base);                                                                      \
  }
#define SF3_TABLE_LOAD(name, symbol) SF3_CHECKED(CheckLoad, name, symbol)
#define SF3_TABLE_TEXTS(name, symbol) SF3_CHECKED(CheckDescriptions, name, symbol)
#define SF3_TABLE_SET(name, symbol) SF3_CHECKED(CheckSet, name, symbol)
#define SF3_TABLE_CALL(name, symbol, output)                                                       \
  REX_HOOK_RAW(symbol) {                                                                           \
    if (::sf3::Journaling()) [[unlikely]] /* a journal check records it */                         \
      return ::sf3::JournalCall(::sf3::AddressOf(#symbol), symbol, ctx, base);                     \
    if (GetMode() == Mode::kCheck && t_native_load == 0) {                                         \
      static std::atomic_flag checked;                                                             \
      if (!checked.test_and_set()) REXLOG_INFO("[sf3 tables] first checked call: " #name);         \
      return CheckCall(#name, __imp__##symbol, Native_##name, Output::output, ctx, base);         \
    }                                                                                              \
    if (!UseNative()) return __imp__##symbol(ctx, base);                                           \
    SF3_FIRST_CALL(name)                                                                           \
    Native_##name(ctx, base);                                                                      \
  }
#include "sites/retail/table_sites.h"

#endif  // SF3_RETAIL
