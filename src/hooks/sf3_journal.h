// sf3 - a journal of the calls a guest function makes, for checking native code that calls other
// guest functions (retail build).
//
// How a check uses it (see sf3_screens.cpp):
//   1. The original runs for real with a journal set on its thread. Every call it makes to a hooked
//      function (every function tools/leafgen generated, every function leafgen stubs, and the hooks
//      that ask for it, such as SF3_JOURNALED below) is recorded: the target, r1, r3-r10, f1-f8, a
//      hash of the stack bytes each pointer argument points at, the result (r3, f1), and what the
//      call changed in the watched memory (the checked function's objects and its stack frame).
//      Calls inside those calls are not recorded: they run as usual.
//   2. The watched memory is put back as it was, and the native version runs with the journal as a
//      replay: each call it makes is compared with the next recorded one and answered from it (the
//      result, and the recorded changes to watched memory), instead of running again.
//   3. The check compares the calls, the result and the watched memory.
// So every call with outside effects (drawing, sound, allocation) runs once, as the original made
// it. A call the original made to a function with no hook shows up as a missing call in the replay.

#pragma once

#include <cstdint>
#include <string>
#include <vector>

#include "sf3_guest.h"

namespace sf3 {

struct Range {
  uint32_t at, size;
};

struct JournalEntry {
  uint32_t target;
  uint64_t r1;
  uint64_t r[8];  // r3-r10
  uint64_t f[8];  // f1-f8, as bits
  uint64_t stack_hash[8];  // per pointer argument into the caller's frame (0 if none)
  uint64_t r3_out, r4_out, f1_out;
  std::vector<std::pair<uint32_t, std::vector<uint8_t>>> changes;  // what it wrote in the watch
};

struct CallJournal {
  std::vector<Range> watch;  // the checked function's objects
  uint32_t frame_top = 0;    // r1 at the checked function's entry: its frame is below
  std::vector<JournalEntry> entries;
  // replay
  size_t next = 0;
  bool replaying = false;
  std::string mismatch;  // the first difference the replay found
};

// Thrown by a replay at its first difference; the check catches it.
struct ReplayStopped {};

// Set while some thread uses a journal: the hooks read t_journal only then.
extern bool g_journal_used;
extern thread_local CallJournal* t_journal;

// The call to `address` (whose hook is `hook`) while t_journal is recording: runs it with the
// journal unset and records it.
void JournalCall(uint32_t address, GuestFn hook, PPCContext& ctx, u8* base);

// The guest address in a recompiled function's name, "sub_820D5130".
inline uint32_t AddressOf(const char* symbol) {
  uint32_t a = 0;
  for (const char* c = symbol + 4; *c; ++c) a = a * 16 + uint32_t(*c <= '9' ? *c - '0' : *c - 'A' + 10);
  return a;
}

inline bool Journaling() { return g_journal_used && t_journal && !t_journal->replaying; }
inline bool Replaying() { return g_journal_used && t_journal && t_journal->replaying; }

// Native code calls guest functions through this. Normally it just calls. In a replay it takes the
// next recorded call instead; the arguments the native code passes must match it: the integer
// registers in `ints` (bit 0 = r3 ... bit 7 = r10) and the float registers in `floats` (bit 0 = f1).
// A function marked pure (one with a hand-written hook and no effects outside the memory it is
// given or that it only reads, such as sprintf or wcscpy) runs for real in a replay when the
// journal has no record of it, as it did when the original ran.
uint64_t ReplayCall(uint32_t address, PPCContext& ctx, u8* base, uint32_t ints, uint32_t floats, bool pure,
                    GuestFn fn);

inline uint64_t GuestCall(uint32_t address, GuestFn fn, PPCContext& ctx, u8* base, uint32_t ints,
                          uint32_t floats, bool pure = false) {
  if (Replaying()) [[unlikely]]
    return ReplayCall(address, ctx, base, ints, floats, pure, fn);
  fn(ctx, base);
  return ctx.r3.u64;
}

// The stack below a checked function's entry r1, put back before the replay so the native version
// starts from the same stack bytes as the original.
inline Range StackWindow(uint32_t entry_r1) { return {entry_r1 - 0x6000, 0x6000}; }

// Snapshots of watched memory.
std::vector<uint8_t> Snapshot(const u8* base, const std::vector<Range>& ranges);
void Restore(u8* base, const std::vector<Range>& ranges, const std::vector<uint8_t>& bytes);

}  // namespace sf3

// A hook that only records the call in a journal (for a recompiled function no other hook covers).
#define SF3_JOURNALED(symbol, address)                                     \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*);           \
  REX_HOOK_RAW(symbol) {                                                   \
    if (::sf3::Journaling()) [[unlikely]]                                  \
      return ::sf3::JournalCall(address, symbol, ctx, base);               \
    __imp__##symbol(ctx, base);                                            \
  }
