// Native C++ versions of the Xbox system library's heap allocator, retail build: RtlCreateHeap,
// RtlDestroyHeap, HeapAlloc, HeapFree, HeapReAlloc and their internals (addresses in
// src/sites/retail/heap_sites.h). It is the NT 5 RtlHeap cut down for the Xbox 360: 16-byte block
// headers, 64 KB pages, no lookaside lists, no tags beyond the header fields.
//
// Layout (offsets from the recompiled code):
//   heap     +0x10 signature EEFFEEFF, +0x14 flags, +0x18 force flags, +0x1C virtual memory
//            threshold (blocks), +0x20 segment reserve, +0x24 segment commit, +0x28 decommit
//            free block threshold, +0x2C decommit total free threshold (blocks), +0x30 total free
//            (blocks), +0x34 maximum allocation, +0x48 uncommitted range segments, +0x4C unused
//            uncommitted range entries, +0x50 align round, +0x54 align mask, +0x58 big (virtual)
//            blocks, +0x60 64 segments, +0x160 bitmap of the non-empty small free lists, +0x17B
//            process type, +0x17C pseudo tag entries, +0x180 128 free lists (list 0: blocks of
//            0x80 or more, by size), +0x580 lock, +0x584 commit routine.
//   segment  +0x14 flags, +0x18 heap, +0x1C largest uncommitted range, +0x20 base, +0x24 64 KB
//            pages, +0x28 first block, +0x2C end, +0x30 uncommitted pages, +0x34 uncommitted
//            ranges, +0x38 their list {next, address, size}, +0x40 last block.
//   block    +0 size, +2 previous size (16-byte units), +4 segment, +5 flags (1 busy, 2 extra,
//            4 fill pattern, 8 virtual, 0x10 last in segment), +6 unused bytes (header included),
//            +7 tag; a free block links into its list at +8/+0xC.
//   big      +0 list, +0x18 committed, +0x1C reserved, +0x20 the block header; data at +0x30.
//
// Each function follows the original line for line, including its quirks: a free list entry whose
// neighbours disagree is left in place, RtlpGrowBlockInPlace counts freshly committed pages twice
// when it cannot use them, and HeapReAlloc returns the block unchanged if it is not busy.
//
// SF3_NATIVE_HEAP selects:
//   native (default)  the native versions run.
//   off               the recompiled originals run.
//   check             the originals run, and on the first HeapFree a self-test runs: random
//                     allocations, frees and reallocations on a heap in committed memory, each
//                     one by the original and then by the native code on the same bytes; and a
//                     growable heap per side (segments, commits, decommits, big blocks) compared
//                     with their addresses rebased.

#ifdef SF3_RETAIL

#include <algorithm>
#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <cstring>
#include <format>
#include <string>
#include <string_view>
#include <utility>
#include <vector>

#include <rex/logging/log_category.h>
#include <rex/ppc/hook.h>
#include <rex/ppc/recompiled_code.h>

#include "sf3_guest.h"

#define SF3_IMPORT(name) extern "C" void __imp__##name(PPCContext& __restrict, u8*);
SF3_IMPORT(NtAllocateVirtualMemory)
SF3_IMPORT(NtFreeVirtualMemory)
SF3_IMPORT(NtQueryVirtualMemory)
SF3_IMPORT(RtlCompareMemoryUlong)
SF3_IMPORT(RtlInitializeCriticalSection)
SF3_IMPORT(RtlEnterCriticalSection)
SF3_IMPORT(RtlLeaveCriticalSection)
SF3_IMPORT(RtlRaiseException)
SF3_IMPORT(KeGetCurrentProcessType)
SF3_IMPORT(KeBugCheckEx)
#undef SF3_IMPORT

#define SF3_HEAP(name, symbol)                                   \
  extern "C" void __imp__##symbol(PPCContext& __restrict, u8*); \
  extern "C" void symbol(PPCContext& __restrict, u8*);
#include "sites/retail/heap_sites.h"
#undef SF3_HEAP

extern "C" void sub_82183C68(PPCContext& __restrict, u8*);  // RtlpDestroyHeapSegment (sf3_xapi.cpp)

namespace {

using namespace sf3;

#define L8(a) Load8(base, (a))
#define L16(a) Load16(base, (a))
#define L32(a) Load32(base, (a))
#define S8(a, v) Store8(base, (a), uint8_t(v))
#define S16(a, v) Store16(base, (a), uint16_t(v))
#define S32(a, v) Store32(base, (a), uint32_t(v))

constexpr uint32_t kGlobalFlag = 0x826505B4;              // NtGlobalFlag-like word
constexpr uint32_t kDefaultSegmentReserve = 0x825C1040;
constexpr uint32_t kDefaultSegmentCommit = 0x825C1044;
constexpr uint32_t kDefaultDeCommitTotalFree = 0x825C1048;
constexpr uint32_t kDefaultDeCommitFreeBlock = 0x825C104C;
constexpr uint32_t kStatusNoMemory = 0xC0000017;
constexpr uint32_t kFillPattern = 0xFEEEFEEE;

constexpr uint32_t kMemCommit = 0x60001000, kMemReserve = 0x60002000;
constexpr uint32_t kMemDecommit = 0x4000, kMemRelease = 0x8000;
constexpr uint32_t kMemNoZero = 0x00800000;

enum : uint32_t {
  kHeapFlags = 0x14,
  kHeapForceFlags = 0x18,
  kHeapVirtualThreshold = 0x1C,
  kHeapSegmentReserve = 0x20,
  kHeapSegmentCommit = 0x24,
  kHeapDeCommitFreeBlock = 0x28,
  kHeapDeCommitTotalFree = 0x2C,
  kHeapTotalFree = 0x30,
  kHeapUcrSegments = 0x48,
  kHeapUnusedUcrs = 0x4C,
  kHeapAlignRound = 0x50,
  kHeapAlignMask = 0x54,
  kHeapBigBlocks = 0x58,
  kHeapSegments = 0x60,
  kHeapProcessType = 0x17B,
  kHeapPseudoTags = 0x17C,
  kHeapFreeLists = 0x180,
  kHeapLock = 0x580,
  kHeapCommitRoutine = 0x584,
};
enum : uint32_t {
  kSegHeap = 0x18,
  kSegLargestUcr = 0x1C,
  kSegBase = 0x20,
  kSegPages = 0x24,
  kSegFirst = 0x28,
  kSegEnd = 0x2C,
  kSegUcrPages = 0x30,
  kSegUcrCount = 0x34,
  kSegUcrs = 0x38,
  kSegLast = 0x40,
};
enum : uint8_t { kBusy = 1, kExtra = 2, kFill = 4, kVirtual = 8, kLast = 0x10 };

bool Failed(uint32_t status) { return int32_t(status) < 0; }

// How often each native function ran on this thread; the self-test reports what it reached.
enum Fn {
  kFnCreateUcr, kFnInsertUcr, kFnFindAndCommit, kFnCoalesce, kFnInsertFreeBlock, kFnDestroy,
  kFnGrowInPlace, kFnInitSegment, kFnExtend, kFnDeCommit, kFnCreate, kFnAlloc, kFnFree, kFnReAlloc,
  kFnCount
};
constexpr const char* kFnNames[kFnCount] = {
    "CreateUnCommittedRange", "InsertUnCommittedPages", "FindAndCommitPages", "CoalesceFreeBlocks",
    "InsertFreeBlock", "RtlDestroyHeap", "GrowBlockInPlace", "InitializeHeapSegment", "ExtendHeap",
    "DeCommitFreeBlock", "RtlCreateHeap", "HeapAlloc", "HeapFree", "HeapReAlloc"};
thread_local uint32_t tl_calls[kFnCount];

uint32_t Imp(GuestFn fn, PPCContext& ctx, u8* base, uint64_t r3, uint64_t r4 = 0, uint64_t r5 = 0,
             uint64_t r6 = 0, uint64_t r7 = 0) {
  return uint32_t(Call(fn, ctx, base, r3, r4, r5, r6, r7));
}
uint32_t NtAlloc(PPCContext& ctx, u8* base, uint32_t address, uint32_t size, uint32_t type,
                 uint32_t protect = 4) {
  return Imp(__imp__NtAllocateVirtualMemory, ctx, base, address, size, type, protect, 0);
}
uint32_t NtFree(PPCContext& ctx, u8* base, uint32_t address, uint32_t size, uint32_t type) {
  return Imp(__imp__NtFreeVirtualMemory, ctx, base, address, size, type, 0);
}

// A heap of another process type is a bug check (only with heap flag 0x40000).
void CheckProcessType(PPCContext& ctx, u8* base, uint32_t heap, uint32_t frame_word, uint32_t line,
                      uint32_t r7) {
  if (!(L32(heap + kHeapFlags) & 0x40000)) return;
  const uint32_t type = Imp(__imp__KeGetCurrentProcessType, ctx, base, 0);
  if (L8(heap + kHeapProcessType) != type)
    Imp(__imp__KeBugCheckEx, ctx, base, 0xF4, heap, frame_word, line, r7);
}

void Lock(PPCContext& ctx, u8* base, uint32_t heap) {
  Imp(__imp__RtlEnterCriticalSection, ctx, base, L32(heap + kHeapLock));
}
void Unlock(PPCContext& ctx, u8* base, uint32_t heap) {
  Imp(__imp__RtlLeaveCriticalSection, ctx, base, L32(heap + kHeapLock));
}

uint32_t SegmentOf(u8* base, uint32_t heap, uint32_t block) {
  return L32(heap + kHeapSegments + L8(block + 4) * 4);
}
void AddFree(u8* base, uint32_t heap, uint32_t blocks) {
  S32(heap + kHeapTotalFree, L32(heap + kHeapTotalFree) + blocks);
}
void SubFree(u8* base, uint32_t heap, uint32_t blocks) {
  S32(heap + kHeapTotalFree, L32(heap + kHeapTotalFree) - blocks);
}
uint32_t BitmapWord(uint32_t heap, uint32_t size) { return heap + ((size >> 5) + 0x58) * 4; }

// Takes a free block off its list if both neighbours point back at it; true if the list is now
// empty.
bool Unlink(u8* base, uint32_t block) {
  const uint32_t blink = L32(block + 0xC), flink = L32(block + 8);
  const uint32_t blink_next = L32(blink), flink_prev = L32(flink + 4);
  if (blink_next != flink_prev || blink_next != block + 8) return false;
  S32(blink, flink);
  S32(flink + 4, blink);
  return flink == blink;
}

// Unlink, and clear the block's bit in the small list bitmap if its list became empty (only for
// sizes under 0x80 when small_only; HeapAlloc takes blocks from small lists and skips the check).
void RemoveFree(u8* base, uint32_t heap, uint32_t block, bool small_only) {
  if (!Unlink(base, block)) return;
  const uint32_t size = L16(block);
  if (small_only && size >= 0x80) return;
  const uint32_t word = BitmapWord(heap, size);
  S32(word, L32(word) ^ (1u << (size & 31)));
}

// A free block with the fill pattern flag is checked for writes after free (the result is unused).
void FillCheck(PPCContext& ctx, u8* base, uint32_t block) {
  const uint8_t flags = L8(block + 5);
  if (!(flags & kFill)) return;
  uint32_t length = (uint32_t(L16(block)) << 4) - 0x18;
  if ((flags & kExtra) && length > 4) length -= 4;
  Imp(__imp__RtlCompareMemoryUlong, ctx, base, block + 0x18, length, kFillPattern);
}

// Links a free block into the list for its size: the end of an exact small list (marking it in
// the bitmap if it was empty), or before the first block at least as large in list 0.
void InsertFree(u8* base, uint32_t heap, uint32_t block, uint32_t size) {
  uint32_t list;
  if (size < 0x80) {
    list = heap + kHeapFreeLists + size * 8;
    if (L32(list) == list) {
      const uint32_t s = L16(block), word = BitmapWord(heap, s);
      S32(word, L32(word) | (1u << (s & 31)));
    }
  } else {
    const uint32_t head = heap + kHeapFreeLists;
    list = L32(head);
    while (list != head && size > L16(list - 8)) list = L32(list);
  }
  const uint32_t blink = L32(list + 4);
  S32(block + 8, list);
  S32(block + 0xC, blink);
  S32(blink, block + 8);
  S32(list + 4, block + 8);
}

void InsertFreeBlock(PPCContext& ctx, u8* base, uint32_t heap, uint32_t block, uint32_t size);

// --- Uncommitted ranges ---------------------------------------------------------------------------

// 821836F8: takes an entry from the heap's pool of uncommitted range records, growing the pool by
// 64 KB (in a 1 MB reservation of its own) when it is empty.
uint32_t CreateUnCommittedRange(PPCContext& ctx, u8* base, uint32_t seg) {
  ++tl_calls[kFnCreateUcr];
  Frame f(ctx, base, 0x80);
  const uint32_t heap = L32(seg + kSegHeap);
  if (L32(heap + kHeapUnusedUcrs) == 0) {
    const uint32_t pool = L32(heap + kHeapUcrSegments);
    S32(f.At(0x50), pool);
    uint32_t block, first;
    if (pool != 0 && L32(pool + 8) != L32(pool + 4)) {
      S32(f.At(0x54), 0x10000);
      S32(f.At(0x5C), L32(pool + 8) + pool);
      if (Failed(NtAlloc(ctx, base, f.At(0x5C), f.At(0x54), kMemCommit))) return 0;
      S32(pool + 8, L32(pool + 8) + L32(f.At(0x54)));
      block = L32(f.At(0x50));
      first = L32(f.At(0x5C));
    } else {
      S32(f.At(0x50), 0);
      S32(f.At(0x58), 0x100000);
      if (Failed(NtAlloc(ctx, base, f.At(0x50), f.At(0x58), kMemReserve))) return 0;
      S32(f.At(0x54), 0x10000);
      if (Failed(NtAlloc(ctx, base, f.At(0x50), f.At(0x54), kMemCommit))) {
        NtFree(ctx, base, f.At(0x50), f.At(0x58), kMemRelease);
        return 0;
      }
      block = L32(f.At(0x50));
      S32(block, L32(L32(seg + kSegHeap) + kHeapUcrSegments));
      S32(L32(seg + kSegHeap) + kHeapUcrSegments, block);
      S32(block + 4, L32(f.At(0x58)));
      S32(block + 8, L32(f.At(0x54)));
      first = block + 0x10;
      S32(f.At(0x5C), first);
    }
    const uint32_t end = L32(block + 8) + block;
    uint32_t link = L32(seg + kSegHeap) + kHeapUnusedUcrs;
    for (uint32_t p = first; p < end; p += 0x10) {
      S32(link, p);
      link = p;
    }
    S32(link, 0);
  }
  const uint32_t list = L32(seg + kSegHeap) + kHeapUnusedUcrs;
  const uint32_t ucr = L32(list);
  S32(list, L32(ucr));
  return ucr;
}

// 821838B8: records [address, address + size) as uncommitted, merging with its neighbours.
void InsertUnCommittedPages(PPCContext& ctx, u8* base, uint32_t seg, uint32_t address,
                            uint32_t size) {
  ++tl_calls[kFnInsertUcr];
  Frame f(ctx, base, 0x80);
  uint32_t link = seg + kSegUcrs;
  for (uint32_t r = L32(link); r != 0; r = L32(link)) {
    const uint32_t a = L32(r + 4);
    if (a > address) {
      if (address + size != a) break;
      S32(r + 4, address);
      const uint32_t s = size + L32(r + 8);
      S32(r + 8, s);
      if (s > L32(seg + kSegLargestUcr)) S32(seg + kSegLargestUcr, s);
      return;
    }
    const uint32_t s = L32(r + 8);
    if (a + s == address) {
      const uint32_t next = L32(r);
      address = a;
      size = s + size;
      S32(link, next);
      S32(r, L32(L32(seg + kSegHeap) + kHeapUnusedUcrs));
      S32(L32(seg + kSegHeap) + kHeapUnusedUcrs, r);
      S32(r + 4, 0);
      S32(r + 8, 0);
      const uint32_t largest = L32(seg + kSegLargestUcr);
      S32(seg + kSegUcrCount, L32(seg + kSegUcrCount) - 1);
      if (size > largest) S32(seg + kSegLargestUcr, size);
    } else {
      link = r;
    }
  }
  const uint32_t ucr = CreateUnCommittedRange(ctx, base, seg);
  if (ucr == 0) return;
  S32(ucr + 8, size);
  S32(ucr + 4, address);
  S32(ucr, L32(link));
  S32(link, ucr);
  const uint32_t largest = L32(seg + kSegLargestUcr);
  S32(seg + kSegUcrCount, L32(seg + kSegUcrCount) + 1);
  if (size >= largest) S32(seg + kSegLargestUcr, size);
}

// 821839D8: commits *size bytes of an uncommitted range (the one at `want`, or the first big
// enough) and makes them a free block after the segment's last block. Returns it, or 0.
uint32_t FindAndCommitPages(PPCContext& ctx, u8* base, uint32_t heap, uint32_t seg, uint32_t sizep,
                            uint32_t want) {
  ++tl_calls[kFnFindAndCommit];
  Frame f(ctx, base, 0xA0);
  uint32_t link = seg + kSegUcrs, prev = 0, r = L32(seg + kSegUcrs);
  for (;;) {
    if (r == 0) return 0;
    if (L32(r + 8) >= L32(sizep) && (want == 0 || L32(r + 4) == want)) break;
    prev = r;
    link = r;
    r = L32(r);
  }
  S32(f.At(0x50), L32(r + 4));
  uint32_t status;
  if (const uint32_t routine = L32(heap + kHeapCommitRoutine)) {
    ctx.r3.u64 = heap;
    ctx.r4.u64 = f.At(0x50);
    ctx.r5.u64 = sizep;
    rex::ppc::ResolveFunction(routine)(ctx, base);
    status = ctx.r3.u32;
  } else {
    status = NtAlloc(ctx, base, f.At(0x50), sizep, kMemCommit);
  }
  if (Failed(status)) return 0;
  S32(seg + kSegUcrPages, L32(seg + kSegUcrPages) - L16(sizep));  // the high half: 64 KB pages
  if (L32(seg + kSegLargestUcr) == L32(r + 8)) S32(seg + kSegLargestUcr, 0);

  // Find the block before the new pages: the segment's last block if it ends there, else walk.
  const uint32_t fresh = L32(f.At(0x50));
  uint32_t e = L32(seg + kSegLast);
  if (!((L8(e + 5) & kLast) && e + (uint32_t(L16(e)) << 4) == L32(r + 4))) {
    e = prev == 0 ? L32(seg + kSegFirst) : L32(prev + 8) + L32(prev + 4);
    if (!(L8(e + 5) & kLast)) {
      for (;;) {
        const uint32_t end = L32(seg + kSegEnd), before = e;
        e += uint32_t(L16(e)) << 4;
        if (e >= end || L16(e) == 0) {
          if (e != fresh) return 0;
          e = before;
          break;
        }
        if (L8(e + 5) & kLast) break;
      }
    }
  }
  S8(e + 5, L8(e + 5) & 0xEF);
  const uint32_t left = L32(r + 8);
  S32(r + 4, L32(r + 4) + L32(sizep));
  const uint32_t rest = left - L32(sizep);
  S32(r + 8, rest);
  if (rest == 0) {
    if (L32(r + 4) == L32(seg + kSegEnd)) {
      S8(fresh + 5, kLast);
      S32(seg + kSegLast, fresh);
    } else {
      S8(fresh + 5, 0);
      S32(seg + kSegLast, L32(seg + kSegFirst));
    }
    S32(link, L32(r));
    S32(r, L32(L32(seg + kSegHeap) + kHeapUnusedUcrs));
    S32(L32(seg + kSegHeap) + kHeapUnusedUcrs, r);
    S32(r + 4, 0);
    S32(r + 8, 0);
    S32(seg + kSegUcrCount, L32(seg + kSegUcrCount) - 1);
  } else {
    S8(fresh + 5, kLast);
    S32(seg + kSegLast, fresh);
  }
  const uint8_t fresh_flags = L8(fresh + 5);
  S8(fresh + 4, L8(e + 4));
  const uint32_t blocks = (L32(sizep) >> 4) & 0xFFFF;
  S16(fresh, blocks);
  S16(fresh + 2, L16(e));
  if (!(fresh_flags & kLast)) S16(fresh + (blocks << 4) + 2, blocks);
  if (L32(seg + kSegLargestUcr) == 0) {
    for (uint32_t u = L32(seg + kSegUcrs); u != 0; u = L32(u))
      if (L32(u + 8) >= L32(seg + kSegLargestUcr)) S32(seg + kSegLargestUcr, L32(u + 8));
  }
  return fresh;
}

// --- Free blocks ----------------------------------------------------------------------------------

// 82183CC0: merges a free block with free neighbours (up to 0xF000 blocks); *sizep is its size in
// and the merged size out. With `remove`, the block itself is on a free list and comes off first.
uint32_t CoalesceFreeBlocks(PPCContext& ctx, u8* base, uint32_t heap, uint32_t block, uint32_t sizep,
                            bool remove) {
  ++tl_calls[kFnCoalesce];
  Frame f(ctx, base, 0x90);
  const uint32_t prev = block - (uint32_t(L16(block + 2)) << 4);
  if (prev != block && !(L8(prev + 5) & kBusy) && L16(prev) + L32(sizep) <= 0xF000) {
    if (remove) {
      RemoveFree(base, heap, block, true);
      FillCheck(ctx, base, block);
      remove = false;
      SubFree(base, heap, L16(block));
    }
    RemoveFree(base, heap, prev, true);
    FillCheck(ctx, base, prev);
    const uint8_t last = L8(block + 5) & kLast;
    S8(prev + 5, last);
    if (last) S32(SegmentOf(base, heap, prev) + kSegLast, prev);
    block = prev;
    S32(sizep, L16(prev) + L32(sizep));
    SubFree(base, heap, L16(prev));
    S16(prev, L32(sizep));
    if (!(L8(prev + 5) & kLast)) S16(prev + (L32(sizep) << 4) + 2, L32(sizep));
  }
  if (!(L8(block + 5) & kLast)) {
    const uint32_t next = block + (L32(sizep) << 4);
    if (!(L8(next + 5) & kBusy) && L16(next) + L32(sizep) <= 0xF000) {
      if (remove) {
        RemoveFree(base, heap, block, true);
        FillCheck(ctx, base, block);
        SubFree(base, heap, L16(block));
      }
      const uint8_t last = L8(next + 5) & kLast;
      S8(block + 5, last);
      if (last) S32(SegmentOf(base, heap, block) + kSegLast, block);
      RemoveFree(base, heap, next, true);
      FillCheck(ctx, base, next);
      S32(sizep, L32(sizep) + L16(next));
      SubFree(base, heap, L16(next));
      S16(block, L32(sizep));
      if (!(L8(block + 5) & kLast)) S16(block + (L32(sizep) << 4) + 2, L32(sizep));
    }
  }
  return block;
}

// 821840E8: puts `size` blocks starting at `block` on the free lists, in pieces of at most 0xF000
// (0xEFF0 if one block would be left), up to the segment's end.
void InsertFreeBlock(PPCContext& ctx, u8* base, uint32_t heap, uint32_t block, uint32_t size) {
  ++tl_calls[kFnInsertFreeBlock];
  const uint8_t index = L8(block + 4), flags = L8(block + 5);
  uint32_t prev = L16(block + 2);
  AddFree(base, heap, size);
  const uint32_t seg = L32(heap + kHeapSegments + index * 4);
  while (size != 0) {
    uint32_t piece;
    if (size > 0xF000) {
      piece = size == 0xF001 ? 0xEFF0 : 0xF000;
      S8(block + 5, 0);
    } else {
      piece = size & 0xFFFF;
      S8(block + 5, flags);
    }
    const uint8_t piece_flags = L8(block + 5) & 0xF8;
    S16(block + 2, prev);
    S8(block + 4, index);
    S16(block, piece);
    S8(block + 5, piece_flags);
    InsertFree(base, heap, block, piece);
    prev = piece;
    size -= piece;
    block += piece << 4;
    if (block >= L32(seg + kSegEnd)) return;
  }
  if (!(flags & kLast)) S16(block + 2, prev);
}

// 82184D10: returns the whole 64 KB pages inside a big free block to the kernel and puts the
// pieces before and after them on the free lists.
void DeCommitFreeBlock(PPCContext& ctx, u8* base, uint32_t heap, uint32_t block, uint32_t size) {
  ++tl_calls[kFnDeCommit];
  Frame f(ctx, base, 0xD0);
  if (L32(heap + kHeapCommitRoutine) != 0) return InsertFreeBlock(ctx, base, heap, block, size);
  const uint32_t seg = SegmentOf(base, heap, block);
  uint32_t start = (block + 0xFFFF) & 0xFFFF0000;
  S32(f.At(0x54), start);
  uint32_t lead = uint32_t(int32_t(start - block) >> 4) & 0xFFFF;
  uint32_t before = 0;
  if (lead == 1) {
    start += 0x10000;
    lead = 0x1001;
    S32(f.At(0x54), start);
  } else if (L16(block + 2) != 0 && start == block) {
    before = block - (uint32_t(L16(block + 2)) << 4);
  }
  const uint32_t end = block + (size << 4);
  uint32_t stop = end & 0xFFFF0000;
  uint32_t trail = uint32_t(int32_t(end - stop) >> 4) & 0xFFFF;
  uint32_t after = 0;
  if (trail == 1) {
    trail = 0x1001;
    stop -= 0x10000;
  } else if (trail == 0 && !(L8(block + 5) & kLast)) {
    after = end;
  }
  const uint32_t trail_bytes = (trail << 4) & 0xFFFF0;
  const uint32_t trail_block = end - trail_bytes;
  const uint32_t length = stop > start ? stop - start : 0;
  S32(f.At(0x50), length);
  if (length == 0) return InsertFreeBlock(ctx, base, heap, block, size);
  const uint32_t ucr = CreateUnCommittedRange(ctx, base, seg);
  if (ucr == 0) return InsertFreeBlock(ctx, base, heap, block, size);
  const uint32_t status = NtFree(ctx, base, f.At(0x54), f.At(0x50), kMemDecommit);
  S32(ucr, L32(L32(seg + kSegHeap) + kHeapUnusedUcrs));  // the record goes back either way
  S32(L32(seg + kSegHeap) + kHeapUnusedUcrs, ucr);
  S32(ucr + 4, 0);
  S32(ucr + 8, 0);
  if (Failed(status)) return InsertFreeBlock(ctx, base, heap, block, size);
  InsertUnCommittedPages(ctx, base, seg, L32(f.At(0x54)), L32(f.At(0x50)));
  S32(seg + kSegUcrPages, L32(seg + kSegUcrPages) + (L32(f.At(0x50)) >> 16));
  if (lead != 0) {
    S16(block, lead);
    S8(block + 5, kLast);
    AddFree(base, heap, lead);
    S32(seg + kSegLast, block);
    S8(block + 5, L8(block + 5) & 0xF8);
    InsertFree(base, heap, block, lead);
  } else if (before != 0) {
    S8(before + 5, L8(before + 5) | kLast);
    S32(seg + kSegLast, before);
  } else {
    const uint32_t last = L32(seg + kSegLast), from = L32(f.At(0x54));
    if (last >= from && last < L32(f.At(0x50)) + from) S32(seg + kSegLast, L32(seg + kSegFirst));
  }
  if (trail != 0) {
    S16(trail_block + 2, 0);
    const uint8_t index = L8(seg + 4);
    S8(trail_block + 5, 0);
    S8(trail_block + 4, index);
    S16(trail_block, trail);
    S16(trail_block + trail_bytes + 2, trail);
    S8(trail_block + 5, L8(trail_block + 5) & 0xF8);
    InsertFree(base, heap, trail_block, trail);
    AddFree(base, heap, trail);
  } else if (after != 0) {
    S16(after + 2, 0);
  }
}

// --- Segments -------------------------------------------------------------------------------------

// 82184968: fills in a segment header, records the reserved but uncommitted part, and makes the
// committed rest one free block. The original keeps `uncommitted` in its argument slot in the
// caller's frame (+0x3C) and passes that slot to the kernel.
bool InitializeHeapSegment(PPCContext& ctx, u8* base, uint32_t heap, uint32_t seg, uint32_t index,
                           uint32_t flags, uint32_t seg_base, uint32_t uncommitted, uint32_t limit) {
  ++tl_calls[kFnInitSegment];
  const uint32_t home = ctx.r1.u32 + 0x3C;
  Frame f(ctx, base, 0xB0);
  S32(home, uncommitted);
  const uint32_t first = (seg + 0x57) & ~0xFu;
  const uint32_t pages = uint32_t(int32_t(limit - seg_base) / 0x10000);
  const uint32_t prev = heap == seg_base ? L16(heap) : 0;
  const uint32_t header = uint32_t(int32_t(first - seg) >> 4) & 0xFFFF;
  if (first + 0x10 >= uncommitted) {
    if (first + 0x10 >= limit) return false;
    S32(f.At(0x50), first - uncommitted + 0x10);
    if (Failed(NtAlloc(ctx, base, home, f.At(0x50), kMemCommit))) return false;
    uncommitted = L32(home) + L32(f.At(0x50));
    S32(home, uncommitted);
  }
  const uint32_t ucr_pages = uint32_t(int32_t(limit - uncommitted) / 0x10000);
  S16(seg + 2, prev);
  S16(seg, header);
  S8(seg + 4, index);
  S32(seg + 0x14, flags);
  S32(seg + kSegHeap, heap);
  S32(seg + kSegBase, seg_base);
  S32(seg + kSegFirst, first);
  S8(seg + 5, 1);
  S32(seg + 0x10, 0xFFEEFFEE);
  S32(seg + kSegEnd, (pages << 16) + seg_base);
  S32(seg + kSegPages, pages);
  S32(seg + kSegUcrPages, ucr_pages);
  if (ucr_pages != 0) {
    InsertUnCommittedPages(ctx, base, seg, uncommitted, ucr_pages << 16);
    uncommitted = L32(home);
  }
  S32(heap + kHeapSegments + (index & 0xFF) * 4, seg);
  S8(first + 5, kLast);
  S32(seg + kSegLast, first);
  S8(first + 4, index);
  S16(first + 2, L16(seg));
  InsertFreeBlock(ctx, base, heap, first, uint32_t(int32_t(uncommitted - first) >> 4));
  return true;
}

// 82184AD0: finds `size` bytes of free space by committing pages of an existing segment, or (in a
// growable heap) reserving a new one. Returns the free block, or 0.
uint32_t ExtendHeap(PPCContext& ctx, u8* base, uint32_t heap, uint32_t size) {
  ++tl_calls[kFnExtend];
  Frame f(ctx, base, 0x90);
  const uint32_t pages = (size + 0xFFFF) >> 16;
  uint32_t empty = 0x40;
  S32(f.At(0x58), pages << 16);
  for (uint32_t i = 0; i < 0x40; ++i) {
    const uint32_t seg = L32(heap + kHeapSegments + i * 4);
    S32(f.At(0x54), seg);
    if (seg == 0) {
      if (empty == 0x40) empty = i;
      continue;
    }
    if (pages > L32(seg + kSegUcrPages) || L32(f.At(0x58)) > L32(seg + kSegLargestUcr)) continue;
    const uint32_t fresh = FindAndCommitPages(ctx, base, heap, seg, f.At(0x58), 0);
    if (fresh == 0) continue;
    S32(f.At(0x58), L32(f.At(0x58)) >> 4);
    const uint32_t merged = CoalesceFreeBlocks(ctx, base, heap, fresh, f.At(0x58), false);
    InsertFreeBlock(ctx, base, heap, merged, L32(f.At(0x58)));
    return merged;
  }
  if (empty == 0x40 || !(L32(heap + kHeapFlags) & 2)) return 0;
  const uint32_t want = size + 0x10000;
  S32(f.At(0x50), want);
  S32(f.At(0x54), 0);
  if (want <= L32(heap + kHeapSegmentReserve)) S32(f.At(0x50), L32(heap + kHeapSegmentReserve));
  uint32_t status = NtAlloc(ctx, base, f.At(0x54), f.At(0x50), kMemReserve);
  while (Failed(status)) {  // ask for half as much, down to what is needed
    if (L32(f.At(0x50)) == want) return 0;
    const uint32_t half = L32(f.At(0x50)) >> 1;
    S32(f.At(0x50), half);
    if (half < want) S32(f.At(0x50), want);
    status = NtAlloc(ctx, base, f.At(0x54), f.At(0x50), kMemReserve);
  }
  S32(heap + kHeapSegmentReserve, L32(heap + kHeapSegmentReserve) + L32(f.At(0x50)));
  S32(f.At(0x5C), want);
  if (want <= L32(heap + kHeapSegmentCommit)) S32(f.At(0x5C), L32(heap + kHeapSegmentCommit));
  status = NtAlloc(ctx, base, f.At(0x54), f.At(0x5C), kMemCommit);
  if (!Failed(status)) {
    const uint32_t seg = L32(f.At(0x54));
    if (!InitializeHeapSegment(ctx, base, heap, seg, empty, 0, seg, L32(f.At(0x5C)) + seg,
                               L32(f.At(0x50)) + seg))
      status = kStatusNoMemory;
    if (!Failed(status)) return L32(L32(f.At(0x54)) + kSegFirst);
  }
  NtFree(ctx, base, f.At(0x54), f.At(0x50), kMemRelease);
  return 0;
}

// --- Create and destroy ---------------------------------------------------------------------------

// 82185078: RtlCreateHeap(flags, base, reserve, commit, lock, parameters).
uint32_t CreateHeap(PPCContext& ctx, u8* base, uint32_t flags, uint32_t heap_base, uint32_t reserve,
                    uint32_t commit, uint32_t lock, uint32_t params) {
  ++tl_calls[kFnCreate];
  Frame f(ctx, base, 0x110);
  S32(f.At(0x124), flags);  // the argument slots in the caller's frame; 0x134 and 0x13C are the
  S32(f.At(0x12C), heap_base);  // reserve and commit sizes the kernel calls update
  S32(f.At(0x134), reserve);
  S32(f.At(0x13C), commit);
  S32(f.At(0x144), lock);
  S32(f.At(0x50), 0);
  const uint32_t p = f.At(0x80);  // {length, segment reserve, segment commit, decommit free block,
                                  //  decommit total free, maximum allocation, virtual memory
                                  //  threshold, initial commit, initial reserve, commit routine}
  std::memset(base + p, 0, 0x30);
  if (params != 0 && L32(params) == 0x30) std::memmove(base + p, base + params, 0x30);
  const uint32_t reserve_in = L32(f.At(0x134)), commit_in = L32(f.At(0x13C));
  if (L32(kGlobalFlag) & 0x00200000) flags |= 0x80;
  if (L32(p + 4) == 0) S32(p + 4, L32(kDefaultSegmentReserve));
  if (L32(p + 8) == 0) S32(p + 8, L32(kDefaultSegmentCommit));
  if (L32(p + 0xC) == 0) S32(p + 0xC, L32(kDefaultDeCommitFreeBlock));
  if (L32(p + 0x10) == 0) S32(p + 0x10, L32(kDefaultDeCommitTotalFree));
  if (L32(p + 0x14) == 0) S32(p + 0x14, 0x7FFCFFFF);
  if (L32(p + 0x18) == 0 || L32(p + 0x18) > 0xF0000) S32(p + 0x18, 0xF0000);
  uint32_t reserve_size;
  if (commit_in == 0) {
    S32(f.At(0x13C), 0x10000);
    reserve_size = reserve_in == 0 ? 0x400000 : (reserve_in + 0xFFFF) & 0xFFFF0000;
  } else {
    const uint32_t c = (commit_in + 0xFFFF) & 0xFFFF0000;
    S32(f.At(0x13C), c);
    reserve_size = reserve_in != 0 ? (reserve_in + 0xFFFF) & 0xFFFF0000 : (c + 0xFFFFF) & 0xFFF00000;
  }
  S32(f.At(0x134), reserve_size);
  uint32_t header = 0x590;
  if (flags & 1) {
    if (lock != 0) return 0;
  } else if (lock == 0) {
    header = 0x5AC;  // room for a critical section of its own
    lock = 0xFFFFFFFF;
  } else {
    flags |= 0x80000000;
  }

  const uint32_t routine = L32(p + 0x24);
  uint32_t user = 0, uncommitted;
  if (heap_base != 0) {
    if (routine != 0) {
      const uint32_t initial_commit = L32(p + 0x1C), initial_reserve = L32(p + 0x20);
      if (initial_commit == 0 || initial_reserve == 0 || initial_commit > initial_reserve ||
          (flags & 2))
        return 0;
      S32(f.At(0x54), heap_base);
      S32(f.At(0x134), initial_reserve);
      std::memset(base + heap_base, 0, 0x10000);
      uncommitted = initial_commit + heap_base;
    } else {
      // MEMORY_BASIC_INFORMATION at 0x60: +0 base, +0xC size, +0x10 state.
      if (Failed(Imp(__imp__NtQueryVirtualMemory, ctx, base, heap_base, f.At(0x60), 0))) return 0;
      const uint32_t region = L32(f.At(0x60));
      if (region != heap_base || L32(f.At(0x70)) == 0x10000) return 0;  // MEM_FREE
      S32(f.At(0x54), region);
      if (L32(f.At(0x70)) == 0x1000) {  // committed: use it, and any reservation after it
        std::memset(base + region, 0, 0x10000);
        const uint32_t size = L32(f.At(0x6C));
        uncommitted = size + L32(f.At(0x54));
        S32(f.At(0x13C), size);
        const uint32_t status = Imp(__imp__NtQueryVirtualMemory, ctx, base, uncommitted, f.At(0x60), 0);
        S32(f.At(0x134), L32(f.At(0x13C)));
        if (!Failed(status) && L32(f.At(0x70)) == 0x2000)
          S32(f.At(0x134), L32(f.At(0x6C)) + L32(f.At(0x13C)));
      } else {
        uncommitted = region;
        S32(f.At(0x13C), 0x10000);
      }
    }
    S32(f.At(0x50), heap_base);
    user = 1;
  } else {
    if (routine != 0) return 0;
    if (Failed(NtAlloc(ctx, base, f.At(0x50), f.At(0x134), kMemReserve))) return 0;
    if (L32(f.At(0x13C)) == 0) S32(f.At(0x13C), 0x10000);
    S32(f.At(0x54), L32(f.At(0x50)));
    uncommitted = L32(f.At(0x50));
  }
  if (L32(f.At(0x54)) == uncommitted) {
    if (Failed(NtAlloc(ctx, base, f.At(0x54), f.At(0x13C), kMemCommit))) {
      if (heap_base == 0) NtFree(ctx, base, f.At(0x50), f.At(0x134), kMemRelease);
      return 0;
    }
    uncommitted += L32(f.At(0x13C));
  }

  const uint32_t heap = L32(f.At(0x50));
  uint32_t ucr = (heap + 0x597) & ~7u;  // 8 uncommitted range records after the header
  uint32_t size = header + 0x80;
  uint32_t link = heap + kHeapUnusedUcrs;
  for (int i = 0; i < 8; ++i) {
    S32(link, ucr);
    link = ucr;
    ucr += 0x10;
  }
  S32(link, 0);
  uint32_t after = ucr;
  if (L32(kGlobalFlag) & 0x800) {
    S32(heap + kHeapPseudoTags, (ucr + 7) & ~7u);
    size += 0x60C;
    after = L32(heap + kHeapPseudoTags) + 0x60C;
  }
  const uint32_t header_size = (size + 0xF) & ~0xFu;
  S16(heap, header_size >> 4);
  S8(heap + 5, kBusy);
  S32(heap + 0x10, 0xEEFFEEFF);
  S32(heap + kHeapFlags, flags);
  S32(heap + kHeapForceFlags, flags & 0x6001007D);
  S16(heap + 0x170, 0xFFFF);
  S16(heap + 0x3A, after - heap);
  S32(heap + 0x3C, 0);
  S8(heap + kHeapProcessType, Imp(__imp__KeGetCurrentProcessType, ctx, base, 0));
  for (uint32_t i = 0; i < 0x80; ++i) {
    const uint32_t list = heap + kHeapFreeLists + i * 8;
    S32(list, list);
    S32(list + 4, list);
  }
  S32(heap + kHeapBigBlocks, heap + kHeapBigBlocks);
  S32(heap + kHeapBigBlocks + 4, heap + kHeapBigBlocks);
  if (lock == 0xFFFFFFFF) {
    Imp(__imp__RtlInitializeCriticalSection, ctx, base, after);
    lock = after;
  }
  S32(heap + kHeapLock, lock);
  if (!InitializeHeapSegment(ctx, base, heap, header_size + heap, 0, user, L32(f.At(0x54)),
                             uncommitted, L32(f.At(0x54)) + L32(f.At(0x134))))
    return 0;
  S16(heap + 0x38, 0);
  S32(heap + kHeapSegmentReserve, L32(p + 4));
  S32(heap + kHeapSegmentCommit, L32(p + 8));
  S32(heap + kHeapDeCommitFreeBlock, L32(p + 0xC) >> 4);
  S32(heap + kHeapDeCommitTotalFree, L32(p + 0x10) >> 4);
  S32(heap + 0x34, L32(p + 0x14));
  S32(heap + kHeapVirtualThreshold, (L32(p + 0x18) + 0xF) >> 4);
  S32(heap + kHeapCommitRoutine, L32(p + 0x24));
  S32(heap + kHeapAlignRound, 0x1F);
  S32(heap + kHeapAlignMask, 0xFFFFFFF0);
  return heap;
}

// 82184220: RtlDestroyHeap. Frees the big blocks, the uncommitted range record pool and every
// segment the heap reserved itself; always returns 0.
uint32_t DestroyHeap(PPCContext& ctx, u8* base, uint32_t heap) {
  ++tl_calls[kFnDestroy];
  Frame f(ctx, base, 0x80);
  if (heap == 0) return 0;
  CheckProcessType(ctx, base, heap, L32(f.At(0x78)), 0x4F0, 0);
  const uint32_t head = heap + kHeapBigBlocks;
  for (uint32_t p = L32(head); p != head;) {
    S32(f.At(0x50), p);
    p = L32(p);
    S32(f.At(0x54), 0);
    NtFree(ctx, base, f.At(0x50), f.At(0x54), kMemRelease);
  }
  if (!(L32(heap + kHeapFlags) & 1)) S32(heap + kHeapLock, 0);
  uint32_t pool = L32(heap + kHeapUcrSegments);
  S32(heap + kHeapUcrSegments, 0);
  while (pool != 0) {
    S32(f.At(0x50), pool);
    pool = L32(pool);
    S32(f.At(0x54), 0);
    NtFree(ctx, base, f.At(0x50), f.At(0x54), kMemRelease);
  }
  for (int i = 0x3F; i >= 0; --i) {
    if (const uint32_t seg = L32(heap + kHeapSegments + i * 4)) Call(sub_82183C68, ctx, base, seg);
  }
  return 0;
}

// --- Allocation -----------------------------------------------------------------------------------

// 82185620: HeapAlloc(heap, flags, size).
uint32_t HeapAllocImpl(PPCContext& ctx, u8* base, uint32_t heap, uint32_t flags, uint32_t size) {
  ++tl_calls[kFnAlloc];
  Frame f(ctx, base, 0x140);
  S32(f.At(0x64), 0);     // the result
  S32(f.At(0x7C), heap);  // the heap and the lock flag, for the exception dispatcher's __finally
  S32(f.At(0x68), 0);
  CheckProcessType(ctx, base, heap, L32(f.At(0x138)), 0x5B3, size);
  flags |= L32(heap + kHeapForceFlags);
  const uint32_t allocation = ((size != 0 ? size : 1) + 0x1F) & ~0xFu;  // header included
  S32(f.At(0x58), allocation);
  const uint32_t blocks = allocation >> 4;
  bool locked = false;
  if (!(flags & 1)) {
    Lock(ctx, base, heap);
    locked = true;
    S32(f.At(0x68), 1);
  }
  uint32_t result = 0;
  uint32_t busy = 0, block = 0;
  uint8_t keep_last = 0;
  bool done = false;

  if (blocks < 0x80) {
    const uint32_t list = heap + kHeapFreeLists + blocks * 8;
    if (L32(list) != list) {  // an exact fit: take the list's last block
      const uint32_t e = L32(list + 4) - 8;
      const uint8_t e_flags = L8(e + 5);
      RemoveFree(base, heap, e, false);
      SubFree(base, heap, blocks);
      busy = e;
      S8(e + 5, (e_flags & kLast) | kBusy);
      S8(e + 6, allocation - size);
      S8(e + 7, 0);
      done = true;
    } else {  // the smallest non-empty larger small list, from the bitmap
      uint32_t word = blocks >> 5;
      uint32_t bits = L32(heap + (word + 0x58) * 4) & ~((1u << (blocks & 31)) - 1);
      while (bits == 0 && ++word < 4) bits = L32(heap + (word + 0x58) * 4);
      if (bits != 0) {
        const uint32_t lists = heap + kHeapFreeLists + word * 0x100;
        block = L32(lists + __builtin_ctz(bits) * 8 + 4) - 8;
        RemoveFree(base, heap, block, false);
      }
    }
  } else if (blocks > L32(heap + kHeapVirtualThreshold)) {
    // Too big for a segment: a block of its own from the kernel (growable heaps only).
    if (L32(heap + kHeapFlags) & 2) {
      S32(f.At(0x54), 0);
      S32(f.At(0x58), allocation + 0x20);
      const uint32_t type = kMemCommit | ((flags & 8) ? 0 : kMemNoZero);
      if (!Failed(NtAlloc(ctx, base, f.At(0x54), f.At(0x58), type))) {
        const uint32_t big = L32(f.At(0x54));
        std::memset(base + big, 0, 0x30);
        const uint32_t committed = L32(f.At(0x58));
        S16(big + 0x20, committed - size + 0x10000 - 0x30);  // unused bytes, in the size field
        S8(big + 0x25, kBusy | kExtra | kVirtual);
        S32(big + 0x18, committed);
        S32(big + 0x1C, committed);
        const uint32_t blink = L32(heap + kHeapBigBlocks + 4);
        S32(big, heap + kHeapBigBlocks);
        S32(big + 4, blink);
        S32(blink, big);
        S32(heap + kHeapBigBlocks + 4, big);
        result = big + 0x30;
        S32(f.At(0x64), result);
        if (locked) Unlock(ctx, base, heap);
        return result;
      }
    }
    goto failed;
  }

  if (!done && block == 0) {
    // List 0, sorted by size: the first block big enough, if its last one is.
    const uint32_t head = heap + kHeapFreeLists, last = L32(head + 4);
    if (last != head && L16(last - 8) >= blocks) {
      for (uint32_t p = L32(head); p != head; p = L32(p)) {
        if (L16(p - 8) >= blocks) {
          block = p - 8;
          break;
        }
      }
    }
    if (block == 0) {
      block = ExtendHeap(ctx, base, heap, allocation);
      if (block == 0) goto failed;
    }
    Unlink(base, block);
  }

  if (!done) {
    // Use the front of the block; free the rest (one spare block just stays with it).
    const uint8_t b_flags = L8(block + 5);
    keep_last = b_flags;
    SubFree(base, heap, L16(block));
    busy = block;
    S8(block + 5, kBusy);
    const uint32_t rest = L16(block) - blocks;
    S16(block, blocks);
    S8(block + 6, allocation - size);
    S8(block + 7, 0);
    if (rest == 1) {
      S16(block, L16(block) + 1);
      S8(block + 6, L8(block + 6) + 0x10);
    } else if (rest != 0) {
      const uint32_t split = block + (blocks << 4);
      const uint32_t rest16 = rest & 0xFFFF;
      S8(split + 5, b_flags);
      S16(split + 2, blocks);
      S8(split + 4, L8(block + 4));
      S16(split, rest16);
      if (b_flags & kLast) {
        S8(split + 5, L8(split + 5) & kLast);
        InsertFree(base, heap, split, rest16);
        AddFree(base, heap, rest);
      } else {
        const uint32_t next = split + (rest << 4);
        const uint8_t n_flags = L8(next + 5);
        if (n_flags & kBusy) {
          S16(next + 2, rest16);
          S8(split + 5, L8(split + 5) & kLast);
          InsertFree(base, heap, split, rest16);
          AddFree(base, heap, rest);
        } else {
          S8(split + 5, n_flags);
          RemoveFree(base, heap, next, true);
          SubFree(base, heap, L16(next));
          const uint32_t merged = L16(next) + rest;
          if (merged > 0xF000) {
            InsertFreeBlock(ctx, base, heap, split, merged);
          } else {
            S16(split, merged);
            if (!(L8(split + 5) & kLast)) S16(split + (merged << 4) + 2, merged);
            S8(split + 5, L8(split + 5) & kLast);
            InsertFree(base, heap, split, merged & 0xFFFF);
            AddFree(base, heap, merged);
          }
        }
      }
      keep_last = 0;
      if (L8(split + 5) & kLast) S32(SegmentOf(base, heap, split) + kSegLast, split);
    }
    if (keep_last & kLast) S8(busy + 5, L8(busy + 5) | kLast);
  }

  result = busy + 0x10;
  S32(f.At(0x64), result);
  if (locked) {
    Unlock(ctx, base, heap);
    locked = false;
    S32(f.At(0x68), 0);
  }
  if (flags & 8) std::memset(base + result, 0, size);
  return result;

failed:
  if (flags & 4) {  // HEAP_GENERATE_EXCEPTIONS
    const uint32_t record = f.At(0x90);
    S32(record, kStatusNoMemory);
    S32(record + 8, 0);
    S32(record + 0x10, 1);
    S32(record + 4, 0);
    S32(record + 0x14, L32(f.At(0x58)));
    Imp(__imp__RtlRaiseException, ctx, base, record);
  }
  S32(f.At(0x64), 0);
  if (locked) Unlock(ctx, base, heap);
  return 0;
}

// 82185F10: HeapFree(heap, flags, block); 1, or 0 if the kernel would not free a big block.
uint32_t HeapFreeImpl(PPCContext& ctx, u8* base, uint32_t heap, uint32_t flags, uint32_t pointer) {
  ++tl_calls[kFnFree];
  Frame f(ctx, base, 0xB0);
  S32(f.At(0x58), 1);
  S32(f.At(0x64), heap);
  S32(f.At(0x54), 0);
  CheckProcessType(ctx, base, heap, L32(f.At(0xA8)), 0x1126, pointer);
  if (pointer == 0) return 1;
  flags |= L32(heap + kHeapForceFlags);
  const uint32_t block = pointer - 0x10;
  bool locked = false;
  if (!(flags & 1)) {
    Lock(ctx, base, heap);
    locked = true;
    S32(f.At(0x54), 1);
  }
  if (L8(block + 5) & kVirtual) {
    const uint32_t big = block - 0x20;
    S32(f.At(0x60), big);
    const uint32_t flink = L32(big), blink = L32(big + 4);
    S32(blink, flink);
    S32(flink + 4, blink);
    if (locked) {
      Unlock(ctx, base, heap);
      locked = false;
      S32(f.At(0x54), 0);
    }
    S32(f.At(0x50), 0);
    if (Failed(NtFree(ctx, base, f.At(0x60), f.At(0x50), kMemRelease))) S32(f.At(0x58), 0);
  } else {
    S32(f.At(0x50), L16(block));
    const uint32_t merged = CoalesceFreeBlocks(ctx, base, heap, block, f.At(0x50), false);
    const uint32_t size = L32(f.At(0x50));
    if (size < 0x80) {
      S8(merged + 5, L8(merged + 5) & kLast);
      InsertFree(base, heap, merged, size & 0xFFFF);
      AddFree(base, heap, size);
    } else if (size >= L32(heap + kHeapDeCommitFreeBlock) &&
               L32(heap + kHeapTotalFree) + size >= L32(heap + kHeapDeCommitTotalFree)) {
      DeCommitFreeBlock(ctx, base, heap, merged, size);
    } else if (size <= 0xF000) {
      S8(merged + 5, L8(merged + 5) & kLast);
      InsertFree(base, heap, merged, size & 0xFFFF);
      AddFree(base, heap, size);
    } else {
      InsertFreeBlock(ctx, base, heap, merged, size);
    }
  }
  if (locked) Unlock(ctx, base, heap);
  return L32(f.At(0x58));
}

// 82184330: grows a busy block into the free space after it (committing pages if it is the last
// block of its segment) to `blocks` 16-byte units for a request of `size` bytes.
bool GrowBlockInPlace(PPCContext& ctx, u8* base, uint32_t heap, uint32_t flags, uint32_t block,
                      uint32_t size, uint32_t blocks) {
  ++tl_calls[kFnGrowInPlace];
  Frame f(ctx, base, 0xB0);
  if (blocks > L32(heap + kHeapVirtualThreshold)) return false;
  const uint32_t old = L16(block);
  const uint8_t b_flags = L8(block + 5);
  const uint32_t next = block + (old << 4);
  uint8_t n_flags;
  uint32_t total;  // the block and the free space after it
  if (b_flags & kLast) {
    S32(f.At(0x50), (((blocks - old) << 4) + 0xFFFF) & 0xFFFF0000);
    const uint32_t fresh =
        FindAndCommitPages(ctx, base, heap, SegmentOf(base, heap, block), f.At(0x50), next);
    if (fresh == 0) return false;
    S32(f.At(0x50), L32(f.At(0x50)) >> 4);
    const uint32_t merged = CoalesceFreeBlocks(ctx, base, heap, fresh, f.At(0x50), false);
    n_flags = L8(merged + 5);
    total = L16(block) + L32(f.At(0x50));
    if (total < blocks) {
      InsertFreeBlock(ctx, base, heap, merged, L32(f.At(0x50)));
      AddFree(base, heap, L32(f.At(0x50)));  // a second time, as the original does
      return false;
    }
  } else {
    n_flags = L8(next + 5);
    if (n_flags & kBusy) return false;
    total = L16(next) + old;
    S32(f.At(0x50), total);
    if (total < blocks) return false;
    RemoveFree(base, heap, next, true);
    FillCheck(ctx, base, next);
    SubFree(base, heap, L16(next));
  }

  uint32_t rest = total - blocks;
  S32(f.At(0x50), rest);
  const uint32_t old_bytes = (uint32_t(L16(block)) << 4) - L8(block + 6);
  if (rest <= 2) {
    blocks += rest;
    rest = 0;
    S32(f.At(0x50), 0);
  }
  if (b_flags & kExtra) {  // the 16-byte extra record moves to the new end
    const uint32_t from = block + (uint32_t(L16(block)) << 4) - 0x10, to = block + (blocks << 4) - 0x10;
    Store64(base, to, Load64(base, from));
    Store64(base, to + 8, Load64(base, from + 8));
  }
  if (L32(f.At(0x50)) == 0) {
    S8(block + 5, L8(block + 5) | (n_flags & kLast));
    S8(block + 6, (blocks << 4) - size);
    S16(block, blocks);
    if (!(n_flags & kLast)) S16(block + ((blocks & 0xFFFF) << 4) + 2, blocks);
    else S32(SegmentOf(base, heap, block) + kSegLast, block);
  } else {
    const uint32_t split = block + (blocks << 4);
    S16(block, blocks);
    S8(block + 6, (blocks << 4) - size);
    S16(split + 2, blocks);
    S8(split + 4, L8(block + 4));
    bool listed = true;
    if (n_flags & kLast) {
      S32(SegmentOf(base, heap, split) + kSegLast, split);
      S8(split + 5, n_flags);
      S8(split + 5, n_flags & 0xF8);
      S16(split, rest);
      InsertFree(base, heap, split, rest & 0xFFFF);
    } else {
      const uint32_t after = split + (rest << 4);
      const uint8_t a_flags = L8(after + 5);
      if (a_flags & kBusy) {
        S8(split + 5, n_flags & 0xEF);
        S16(split, rest);
        S16(split + (rest << 4) + 2, rest);
        S8(split + 5, L8(split + 5) & 0xF8);
        InsertFree(base, heap, split, rest & 0xFFFF);
      } else {
        RemoveFree(base, heap, after, true);
        FillCheck(ctx, base, after);
        SubFree(base, heap, L16(after));
        rest += L16(after);
        S32(f.At(0x50), rest);
        S8(split + 5, a_flags);
        if (rest > 0xF000) {
          InsertFreeBlock(ctx, base, heap, split, rest);
          listed = false;
        } else {
          S16(split, rest);
          if (!(a_flags & kLast)) S16(split + (rest << 4) + 2, rest);
          else S32(SegmentOf(base, heap, split) + kSegLast, split);
          S8(split + 5, L8(split + 5) & 0xF8);
          InsertFree(base, heap, split, rest & 0xFFFF);
        }
      }
    }
    if (listed) AddFree(base, heap, L32(f.At(0x50)));
  }
  if ((flags & 8) && size > old_bytes)
    std::memset(base + block + old_bytes + 0x10, 0, size - old_bytes);
  S8(block + 5, (L8(block + 5) & 0x1F) | ((flags >> 4) & 0xE0));  // the settable user flags
  return true;
}

// The extra record of a block (16 bytes before its end, or in a big block's header).
uint32_t ExtraOf(u8* base, uint32_t block) {
  if (L8(block + 5) & kVirtual) return block - 0x20 + 8;
  return block + (uint32_t(L16(block)) << 4) - 0x10;
}

// 82186200: HeapReAlloc(heap, flags, block, size).
uint32_t HeapReAllocImpl(PPCContext& ctx, u8* base, uint32_t heap, uint32_t flags, uint32_t pointer,
                         uint32_t size) {
  ++tl_calls[kFnReAlloc];
  Frame f(ctx, base, 0x140);
  S32(f.At(0x154), heap);
  S32(f.At(0x60), 0);  // the lock flag and heap, for the exception dispatcher's __finally
  S32(f.At(0x164), pointer);  // the result
  S32(f.At(0x16C), size);
  S32(f.At(0x54), heap);
  CheckProcessType(ctx, base, heap, L32(f.At(0x138)), 0xC48, pointer);
  if (pointer == 0) return 0;
  flags |= L32(heap + kHeapForceFlags);
  if (size > 0x7FFFFFFF) return 0;
  uint32_t bytes = (L32(heap + kHeapAlignRound) + (size != 0 ? size : 1)) & L32(heap + kHeapAlignMask);
  if ((flags & 0x3C000100) || L32(heap + kHeapPseudoTags) != 0 || (L8(pointer - 0xB) & kExtra))
    bytes += 0x10;
  S32(f.At(0x50), bytes);
  bool locked = false;
  if (!(flags & 1)) {
    Lock(ctx, base, heap);
    flags ^= 1;  // the HeapAlloc and HeapFree below run under this lock
    locked = true;
    S32(f.At(0x60), 1);
    S32(f.At(0x15C), flags);
  }
  uint32_t result = pointer;
  const uint32_t block = pointer - 0x10;
  S32(f.At(0x7C), block);
  const uint8_t b_flags = L8(block + 5);
  if (b_flags & kBusy) {
    const uint32_t virt = b_flags & kVirtual;
    const uint32_t field = L16(block);
    uint32_t old_blocks, old_bytes;
    if (virt) {
      const uint32_t committed = L32(block - 8);
      bytes = (bytes + 0x20 + 0xFFFF) & 0xFFFF0000;
      old_bytes = committed - field - 0x30;
      old_blocks = committed >> 4;
    } else {
      old_blocks = field;
      old_bytes = (field << 4) - L8(block + 6);
    }
    S32(f.At(0x5C), old_bytes);
    uint32_t blocks = bytes >> 4;
    S32(f.At(0x64), blocks);
    if (blocks <= old_blocks) {
      // Shrink (or keep) in place.
      if (blocks + 1 == old_blocks) {
        ++blocks;
        bytes += 0x10;
      }
      if (virt) {
        S16(block, bytes - size + 0x10000 - 0x30);
      } else if (b_flags & kExtra) {
        const uint32_t from = block + (field << 4) - 0x10, to = block + (blocks << 4) - 0x10;
        Store64(base, to, Load64(base, from));
        Store64(base, to + 8, Load64(base, from + 8));
        S8(block + 6, bytes - size);
      } else {
        S8(block + 6, bytes - size);
      }
      if (size > old_bytes && (flags & 8))
        std::memset(base + pointer + old_bytes, 0, size - old_bytes);
      if (blocks != old_blocks) {
        const uint8_t now = L8(block + 5) & ~kBusy;
        if (now & kVirtual) {
          const uint32_t big = block - 0x20;
          S32(f.At(0x68), big + bytes);
          S32(f.At(0x58), (old_blocks << 4) - bytes);
          if (!Failed(NtFree(ctx, base, f.At(0x68), f.At(0x58), kMemRelease)))
            S32(big + 0x18, L32(big + 0x18) - L32(f.At(0x58)));
        } else {
          const uint32_t split = block + (blocks << 4);
          S8(split + 5, now);
          S16(split + 2, blocks);
          S8(split + 4, L8(block + 4));
          uint32_t rest = L16(block) - blocks;
          S16(block, blocks);
          S8(block + 5, L8(block + 5) & ~kLast);
          if (now & kLast) {
            S32(SegmentOf(base, heap, split) + kSegLast, split);
            S16(split, rest);
            S8(split + 5, L8(split + 5) & 0xF8);
            InsertFree(base, heap, split, rest & 0xFFFF);
            AddFree(base, heap, rest);
          } else {
            const uint32_t after = split + (rest << 4);
            const uint8_t a_flags = L8(after + 5);
            if (a_flags & kBusy) {
              S16(split, rest);
              S16(after + 2, rest);
              S8(split + 5, L8(split + 5) & 0xF8);
              InsertFree(base, heap, split, rest & 0xFFFF);
              AddFree(base, heap, rest);
            } else {
              S8(split + 5, a_flags);
              RemoveFree(base, heap, after, true);
              FillCheck(ctx, base, after);
              SubFree(base, heap, L16(after));
              const uint32_t merged = L16(after) + rest;
              if (merged > 0xF000) {
                InsertFreeBlock(ctx, base, heap, split, merged);
              } else {
                S16(split, merged);
                if (!(L8(split + 5) & kLast)) S16(split + (merged << 4) + 2, merged);
                else S32(SegmentOf(base, heap, split) + kSegLast, split);
                S8(split + 5, L8(split + 5) & 0xF8);
                InsertFree(base, heap, split, merged & 0xFFFF);
                AddFree(base, heap, merged);
              }
            }
          }
        }
      }
    } else {
      // Grow: in place if the next block is free (or pages can be committed), else move.
      bool moved = true;
      if (!virt && GrowBlockInPlace(ctx, base, heap, flags, block, size, blocks)) moved = false;
      if (moved) {
        if (flags & 0x10) {  // HEAP_REALLOC_IN_PLACE_ONLY
          result = 0;
        } else {
          flags &= 0xC003FFFF;  // no tag bits
          const uint8_t now = L8(block + 5);
          if (now & kExtra) {
            flags = (flags & ~0xE00u) | 0x100 | ((uint32_t(now) << 4) & 0xE00);
            const uint32_t tag = L16(ExtraOf(base, block) + 2);
            if (tag != 0 && !(tag & 0x8000)) flags |= tag << 18;
          } else if (const uint32_t tag = L8(block + 7)) {
            flags |= tag << 18;
          }
          S32(f.At(0x15C), flags);
          const uint32_t fresh = HeapAllocImpl(ctx, base, heap, flags & ~8u, size);
          if (fresh != 0) {
            const uint32_t fresh_block = fresh - 0x10;
            if (L8(fresh - 0xB) & kExtra) {
              const uint32_t to = ExtraOf(base, fresh_block);
              if (L8(block + 5) & kExtra) {
                S32(to + 4, L32(ExtraOf(base, block) + 4));
              } else {
                Store64(base, to, 0);
                Store64(base, to + 8, 0);
              }
            }
            std::memmove(base + fresh, base + pointer, size < old_bytes ? size : old_bytes);
            if (size > old_bytes && (flags & 8))
              std::memset(base + fresh + old_bytes, 0, size - old_bytes);
            HeapFreeImpl(ctx, base, heap, flags, pointer);
          }
          result = fresh;
        }
        S32(f.At(0x164), result);
      }
    }
    if (result == 0 && (flags & 4)) {
      const uint32_t record = f.At(0x80);
      S32(record, kStatusNoMemory);
      S32(record + 8, 0);
      S32(record + 0x10, 1);
      S32(record + 4, 0);
      S32(record + 0x14, bytes);
      Imp(__imp__RtlRaiseException, ctx, base, record);
    }
  }
  if (locked) Unlock(ctx, base, heap);
  return result;
}

// --- Mode, self-test ------------------------------------------------------------------------------

void Return(PPCContext& ctx, uint32_t value) { ctx.r3.u64 = value; }

void Native_RtlpCreateUnCommittedRange(PPCContext& ctx, u8* base) {
  Return(ctx, CreateUnCommittedRange(ctx, base, ctx.r3.u32));
}
void Native_RtlpInsertUnCommittedPages(PPCContext& ctx, u8* base) {
  InsertUnCommittedPages(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32);
}
void Native_RtlpFindAndCommitPages(PPCContext& ctx, u8* base) {
  Return(ctx, FindAndCommitPages(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32));
}
void Native_RtlpCoalesceFreeBlocks(PPCContext& ctx, u8* base) {
  Return(ctx, CoalesceFreeBlocks(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32 != 0));
}
void Native_RtlpInsertFreeBlock(PPCContext& ctx, u8* base) {
  InsertFreeBlock(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32);
}
void Native_RtlDestroyHeap(PPCContext& ctx, u8* base) {
  Return(ctx, DestroyHeap(ctx, base, ctx.r3.u32));
}
void Native_RtlpGrowBlockInPlace(PPCContext& ctx, u8* base) {
  Return(ctx, GrowBlockInPlace(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32,
                               ctx.r7.u32));
}
void Native_RtlpInitializeHeapSegment(PPCContext& ctx, u8* base) {
  Return(ctx, InitializeHeapSegment(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32,
                                    ctx.r7.u32, ctx.r8.u32, ctx.r9.u32));
}
void Native_RtlpExtendHeap(PPCContext& ctx, u8* base) {
  Return(ctx, ExtendHeap(ctx, base, ctx.r3.u32, ctx.r4.u32));
}
void Native_RtlpDeCommitFreeBlock(PPCContext& ctx, u8* base) {
  DeCommitFreeBlock(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32);
}
void Native_RtlCreateHeap(PPCContext& ctx, u8* base) {
  Return(ctx, CreateHeap(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32, ctx.r7.u32,
                         ctx.r8.u32));
}
void Native_HeapAlloc(PPCContext& ctx, u8* base) {
  Return(ctx, HeapAllocImpl(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32));
}
void Native_HeapFree(PPCContext& ctx, u8* base) {
  Return(ctx, HeapFreeImpl(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32));
}
void Native_HeapReAlloc(PPCContext& ctx, u8* base) {
  Return(ctx, HeapReAllocImpl(ctx, base, ctx.r3.u32, ctx.r4.u32, ctx.r5.u32, ctx.r6.u32));
}

enum class Mode { kNative, kOff, kCheck };

Mode GetMode() {
  static const Mode mode = [] {
    const char* value = std::getenv("SF3_NATIVE_HEAP");
    std::string_view v = value ? value : "";
    Mode m = v == "off" ? Mode::kOff : v == "check" ? Mode::kCheck : Mode::kNative;
    REXLOG_INFO("[sf3 heap] heap functions: {}",
                m == Mode::kOff     ? "recompiled originals (SF3_NATIVE_HEAP=off)"
                : m == Mode::kCheck ? "originals, with a self-test (SF3_NATIVE_HEAP=check)"
                                    : "native");
    return m;
  }();
  return mode;
}

// The self-test. Its heaps live in memory of its own, so the game's heaps are not touched.
struct HeapTest {
  PPCContext& ctx;
  u8* base;
  uint32_t seed = 0x48EA1;
  int runs = 0, failures = 0;

  uint32_t Next() { return seed = seed * 1664525 + 1013904223; }
  uint32_t Below(uint32_t n) { return (Next() >> 8) % n; }

  void Fail(const std::string& what) {
    if (++failures <= 20) REXLOG_WARN("[sf3 heap] self-test: {}", what);
  }

  // A request size: mostly small, sometimes large, rarely too large for a segment.
  uint32_t Size(uint32_t huge) {
    const uint32_t r = Below(100);
    if (r < 3) return 0;
    if (r < 60) return 1 + Below(0x80);
    if (r < 80) return 0x80 + Below(0x780);
    if (r < 92) return 0x800 + Below(0x7800);
    if (r < 98) return 0x8000 + Below(0x18000);
    return huge + Below(huge);
  }

  // Fills a block with bytes 1..0x3F (so no word of it looks like an address).
  void Fill(uint32_t p, uint32_t from, uint32_t to) {
    const uint8_t start = uint8_t(Next());
    for (uint32_t i = from; i < to; ++i) base[p + i] = uint8_t(1 + (start + i) % 0x3F);
  }

  // --- Part 1: same bytes ------------------------------------------------------------------------
  // A heap in committed memory of the test's own (not growable, no decommits): every call touches
  // only that memory, so the original and the native version run from the same bytes and must
  // leave the same bytes.
  uint32_t region = 0, region_size = 0;
  std::vector<u8> before, after_original;

  uint32_t Both(const char* name, GuestFn original, GuestFn native, uint64_t r3, uint64_t r4 = 0,
                uint64_t r5 = 0, uint64_t r6 = 0, uint64_t r7 = 0, uint64_t r8 = 0) {
    before.assign(base + region, base + region + region_size);
    const uint32_t result = uint32_t(Call(original, ctx, base, r3, r4, r5, r6, r7, r8));
    after_original.assign(base + region, base + region + region_size);
    std::memcpy(base + region, before.data(), region_size);
    const uint32_t native_result = uint32_t(Call(native, ctx, base, r3, r4, r5, r6, r7, r8));
    ++runs;
    std::string what;
    if (result != native_result) {
      what = "result";
    } else if (std::memcmp(base + region, after_original.data(), region_size) != 0) {
      size_t i = 0;
      while (base[region + i] == after_original[i]) ++i;
      what = "memory at heap+" + std::to_string(i);
    }
    if (!what.empty()) {
      Fail(std::string(name) + "(" + std::to_string(uint32_t(r4)) + ", " +
           std::to_string(uint32_t(r5)) + ", " + std::to_string(uint32_t(r6)) + "): " + what +
           " differs (" + std::to_string(result) + " vs " + std::to_string(native_result) + ")");
      std::memcpy(base + region, after_original.data(), region_size);  // go on from the original's
    }
    return result;
  }

  void SameBytes() {
    region_size = 0x140000;
    Frame f(ctx, base, 0x100);
    S32(f.At(0x50), 0);
    S32(f.At(0x54), region_size + 0x10000);
    if (Failed(NtAlloc(ctx, base, f.At(0x50), f.At(0x54), kMemReserve))) {
      Fail("no memory for the fixed heap");
      return;
    }
    region = L32(f.At(0x50));
    // Commit the heap's part read-write and the 64 KB after it read-only, so the region the heap
    // finds when it queries its base ends where the test's memory does.
    S32(f.At(0x58), region);
    S32(f.At(0x5C), region_size);
    S32(f.At(0x60), region + region_size);
    S32(f.At(0x64), 0x10000);
    if (Failed(NtAlloc(ctx, base, f.At(0x58), f.At(0x5C), kMemCommit)) ||
        Failed(NtAlloc(ctx, base, f.At(0x60), f.At(0x64), kMemCommit, 2))) {
      Fail("could not commit the fixed heap's memory");
      return;
    }
    const uint32_t params = f.At(0x80);
    std::memset(base + params, 0, 0x30);
    S32(params, 0x30);
    S32(params + 0xC, 0xFFFFFFF0);  // never decommit
    S32(params + 0x10, 0xFFFFFFF0);
    for (uint32_t heap_flags : {0u, 1u}) {
      const uint32_t heap = Both("RtlCreateHeap", __imp__sub_82185078, Native_RtlCreateHeap,
                                 heap_flags, region, 0, 0, 0, params);
      if (heap == 0) {
        Fail("RtlCreateHeap on the test's memory failed");
        continue;
      }
      const uint32_t seg0 = L32(heap + kHeapSegments);
      if (L32(seg0 + kSegUcrPages) != 0) {
        Fail("the fixed heap has uncommitted pages; skipping it");
        continue;
      }
      std::vector<std::pair<uint32_t, uint32_t>> live;
      for (int op = 0; op < 1500 && failures < 20; ++op) {
        const uint32_t kind = Below(100);
        const uint32_t flags = Below(4) == 0 ? 8 : 0;
        if (kind < 45 || live.empty()) {
          const uint32_t size = Size(0x100000);
          const uint32_t p = Both("HeapAlloc", __imp__sub_82185620, Native_HeapAlloc, heap, flags, size);
          if (p != 0) {
            Fill(p, 0, size);
            live.emplace_back(p, size);
          }
        } else if (kind < 82) {
          const size_t i = Below(uint32_t(live.size()));
          Both("HeapFree", __imp__sub_82185F10, Native_HeapFree, heap, 0, live[i].first);
          live[i] = live.back();
          live.pop_back();
        } else {
          const size_t i = Below(uint32_t(live.size()));
          const uint32_t size = Below(3) == 0 ? live[i].second + Below(0x100)
                                              : Size(0x100000);
          const uint32_t realloc_flags = flags | (Below(5) == 0 ? 0x10 : 0);
          const uint32_t p = Both("HeapReAlloc", __imp__sub_82186200, Native_HeapReAlloc, heap,
                                  realloc_flags, live[i].first, size);
          if (p != 0) {
            if (size > live[i].second) Fill(p, live[i].second, size);
            live[i] = {p, size};
          }
        }
      }
      // Free everything left in a random order, which merges the free space back together.
      while (!live.empty() && failures < 20) {
        const size_t i = Below(uint32_t(live.size()));
        Both("HeapFree", __imp__sub_82185F10, Native_HeapFree, heap, 0, live[i].first);
        live[i] = live.back();
        live.pop_back();
      }
      Both("RtlDestroyHeap", __imp__sub_82184220, Native_RtlDestroyHeap, heap);
    }
    S32(f.At(0x50), region);
    S32(f.At(0x54), 0);
    NtFree(ctx, base, f.At(0x50), f.At(0x54), kMemRelease);
  }

  // --- Part 2: two growable heaps ----------------------------------------------------------------
  // One heap driven by the originals and one by the native code, with the same calls. Their
  // memory comes from the kernel at different addresses, so each address is compared as (which
  // region, offset): the heap's segments, its big blocks and its range record pool.
  struct Region {
    uint32_t start, end;
  };
  std::vector<Region> Regions(uint32_t heap) {
    std::vector<Region> regions;
    for (uint32_t i = 0; i < 0x40; ++i) {
      const uint32_t seg = L32(heap + kHeapSegments + i * 4);
      if (seg == 0) regions.push_back({0, 0});
      else regions.push_back({L32(seg + kSegBase), L32(seg + kSegBase) + (L32(seg + kSegPages) << 16)});
    }
    for (uint32_t p = L32(heap + kHeapBigBlocks); p != heap + kHeapBigBlocks; p = L32(p))
      regions.push_back({p, p + L32(p + 0x18)});  // committed: a shrink can release the rest
    for (uint32_t p = L32(heap + kHeapUcrSegments); p != 0; p = L32(p))
      regions.push_back({p, p + L32(p + 4)});
    return regions;
  }
  static uint64_t Token(const std::vector<Region>& regions, uint32_t value) {
    for (size_t k = 0; k < regions.size(); ++k)
      if (regions[k].start != 0 && value >= regions[k].start && value < regions[k].end)
        return (uint64_t(k + 1) << 32) | (value - regions[k].start);
    return value;
  }
  // The segment end fields (+0x2C) of the two heaps' segments and their bases: an end can equal the
  // start of another region on one side only, so it is compared to its own segment's base.
  struct EndField {
    uint32_t a, b, base_a, base_b;
  };
  std::vector<EndField> ends;
  // Compares words [a, a + length) and [b, b + length) as tokens; "" if they match.
  std::string Words(const std::vector<Region>& ra, const std::vector<Region>& rb, uint32_t a,
                    uint32_t b, uint32_t length, const char* what) {
    for (uint32_t i = 0; i + 4 <= length; i += 4) {
      // Equal words match (a bitmap word can look like an address); else compare rebased.
      if (L32(a + i) == L32(b + i) || Token(ra, L32(a + i)) == Token(rb, L32(b + i))) continue;
      const auto end = std::find_if(ends.begin(), ends.end(), [&](const EndField& e) {
        return e.a == a + i && e.b == b + i;
      });
      if (end != ends.end() && L32(a + i) - end->base_a == L32(b + i) - end->base_b) continue;
      std::string dump;
      for (uint32_t k = (i & ~0xFu) - 0x30; k < (i & ~0xFu) + 0x30; k += 4)
        dump += std::format("{}{:08X}/{:08X}", k % 16 ? " " : "\n  ", L32(a + k), L32(b + k));
      return std::format("{}+{:X} ({:08X} vs {:08X}, at {:08X} and {:08X}){}", what, i, L32(a + i),
                         L32(b + i), a + i, b + i, dump);
    }
    return "";
  }
  struct Live {
    uint32_t a, b, size;
  };
  // Compares the two heaps' memory (and the data of the live blocks, which in big blocks is not
  // otherwise covered); "" if they match.
  std::string Compare(uint32_t a, uint32_t b, const std::vector<Live>& live) {
    for (const Live& l : live)
      if (std::memcmp(base + l.a, base + l.b, l.size) != 0) return "block data";
    const std::vector<Region> ra = Regions(a), rb = Regions(b);
    if (ra.size() != rb.size()) return "region count";
    for (size_t k = 0; k < ra.size(); ++k)
      if ((ra[k].start == 0) != (rb[k].start == 0) || ra[k].end - ra[k].start != rb[k].end - rb[k].start)
        return "region " + std::to_string(k);
    ends.clear();
    for (uint32_t i = 0; i < 0x40; ++i) {
      const uint32_t sa = L32(a + kHeapSegments + i * 4), sb = L32(b + kHeapSegments + i * 4);
      if (sa != 0) ends.push_back({sa + kSegEnd, sb + kSegEnd, ra[i].start, rb[i].start});
    }
    for (uint32_t i = 0; i < 0x40; ++i) {
      const uint32_t sa = L32(a + kHeapSegments + i * 4), sb = L32(b + kHeapSegments + i * 4);
      if (sa == 0) continue;
      const uint32_t base_a = ra[i].start, base_b = rb[i].start, span = ra[i].end - ra[i].start;
      std::vector<std::pair<uint32_t, uint32_t>> holes;  // uncommitted, as offsets
      uint32_t ua = L32(sa + kSegUcrs), ub = L32(sb + kSegUcrs);
      for (; ua != 0 && ub != 0; ua = L32(ua), ub = L32(ub)) {
        if (L32(ua + 4) - base_a != L32(ub + 4) - base_b || L32(ua + 8) != L32(ub + 8))
          return "uncommitted ranges of segment " + std::to_string(i);
        holes.emplace_back(L32(ua + 4) - base_a, L32(ua + 8));
      }
      if (ua != ub) return "uncommitted range count of segment " + std::to_string(i);
      std::sort(holes.begin(), holes.end());
      uint32_t at = 0;
      holes.emplace_back(span, 0);
      for (const auto& [hole, length] : holes) {
        if (hole > at) {
          const std::string d = Words(ra, rb, base_a + at, base_b + at, hole - at, "segment");
          if (!d.empty()) return d + " (segment " + std::to_string(i) + ")";
        }
        at = hole + length;
      }
    }
    size_t k = 0x40;
    for (uint32_t pa = L32(a + kHeapBigBlocks), pb = L32(b + kHeapBigBlocks);
         pa != a + kHeapBigBlocks && pb != b + kHeapBigBlocks; pa = L32(pa), pb = L32(pb), ++k) {
      const std::string d = Words(ra, rb, pa, pb, 0x30, "big block header");
      if (!d.empty()) return d;
    }
    for (uint32_t pa = L32(a + kHeapUcrSegments), pb = L32(b + kHeapUcrSegments); pa && pb;
         pa = L32(pa), pb = L32(pb)) {
      const std::string d = Words(ra, rb, pa, pb, L32(pa + 8), "range record pool");
      if (!d.empty()) return d;
    }
    return "";
  }

  // The bytes a block can hold: its whole 16-byte units (big blocks: what was asked for). The
  // growable test fills all of it, so no stale free list pointer is left in a block's tail, where
  // it could not be compared rebased.
  uint32_t Capacity(uint32_t p, uint32_t size) {
    const uint32_t block = p - 0x10;
    if (L8(block + 5) & kVirtual) return size;
    return (uint32_t(L16(block)) << 4) - 0x10;
  }

  void Growable() {
    Frame f(ctx, base, 0x100);
    const uint32_t params = f.At(0x80);
    std::memset(base + params, 0, 0x30);
    S32(params, 0x30);
    S32(params + 4, 0x40000);    // segment reserve
    S32(params + 8, 0x10000);    // segment commit
    S32(params + 0xC, 0x4000);   // decommit free blocks of 16 KB...
    S32(params + 0x10, 0x8000);  // ...once 32 KB are free
    S32(params + 0x18, 0x8000);  // big blocks from 32 KB
    const uint32_t flags = 2;    // growable
    const uint32_t a = uint32_t(Call(__imp__sub_82185078, ctx, base, flags, 0, 0x30000, 0x10000, 0, params));
    const uint32_t b = uint32_t(Call(Native_RtlCreateHeap, ctx, base, flags, 0, 0x30000, 0x10000, 0, params));
    ++runs;
    if (a == 0 || b == 0) {
      Fail("RtlCreateHeap (growable) failed: " + std::to_string(a) + ", " + std::to_string(b));
      return;
    }
    std::string d = Compare(a, b, {});
    if (!d.empty()) Fail("RtlCreateHeap (growable): " + d);
    std::vector<Live> live;
    std::string last_op;
    auto check = [&](const char* name, uint32_t ra_, uint32_t rb_, int op) {
      ++runs;
      if (Token(Regions(a), ra_) != Token(Regions(b), rb_)) {
        const std::vector<Region> ra = Regions(a), rb = Regions(b);
        Fail(std::format("{} at step {} ({}): result differs: {:08X} vs {:08X} (tokens {:X} vs {:X}; "
                         "{} vs {} regions)",
                         name, op, last_op, ra_, rb_, Token(ra, ra_), Token(rb, rb_), ra.size(),
                         rb.size()));
        return false;
      }
      return true;
    };
    for (int op = 0; op < 2000 && failures < 20; ++op) {
      const uint32_t kind = Below(100);
      const uint32_t aflags = Below(4) == 0 ? 8 : 0;
      // Grow to a few hundred blocks, then shrink, then grow again, so segments fill and empty.
      const bool grow = (op / 400) % 2 == 0;
      if (kind < (grow ? 55u : 30u) || live.empty()) {
        const uint32_t size = Size(0x20000);
        last_op = std::format("HeapAlloc({:X}, {:X})", aflags, size);
        const uint32_t pa = uint32_t(Call(__imp__sub_82185620, ctx, base, a, aflags, size));
        const uint32_t pb = uint32_t(Call(Native_HeapAlloc, ctx, base, b, aflags, size));
        if (!check("HeapAlloc", pa, pb, op)) break;
        if (pa != 0) {
          const uint32_t s = seed;
          Fill(pa, 0, Capacity(pa, size));
          seed = s;
          Fill(pb, 0, Capacity(pb, size));
          live.push_back({pa, pb, size});
        }
      } else if (kind < 85) {
        const size_t i = Below(uint32_t(live.size()));
        last_op = std::format("HeapFree({:08X}, size {:X})", live[i].a, live[i].size);
        const uint32_t ra = uint32_t(Call(__imp__sub_82185F10, ctx, base, a, 0, live[i].a));
        const uint32_t rb = uint32_t(Call(Native_HeapFree, ctx, base, b, 0, live[i].b));
        if (!check("HeapFree", ra, rb, op)) break;
        live[i] = live.back();
        live.pop_back();
      } else {
        const size_t i = Below(uint32_t(live.size()));
        const uint32_t size = Below(2) == 0 ? live[i].size + Below(0x2000) : Size(0x20000);
        const uint32_t rflags = aflags | (Below(5) == 0 ? 0x10 : 0);
        last_op = std::format("HeapReAlloc({:X}, {:08X} size {:X} flags {:02X}, {:X})", rflags, live[i].a,
                              live[i].size, L8(live[i].a - 0xB), size);
        const uint32_t pa = uint32_t(Call(__imp__sub_82186200, ctx, base, a, rflags, live[i].a, size));
        const uint32_t pb = uint32_t(Call(Native_HeapReAlloc, ctx, base, b, rflags, live[i].b, size));
        if (!check("HeapReAlloc", pa, pb, op)) break;
        if (pa != 0) {
          if (size > live[i].size) {
            const uint32_t s = seed;
            Fill(pa, live[i].size, Capacity(pa, size));
            seed = s;
            Fill(pb, live[i].size, Capacity(pb, size));
          }
          live[i] = {pa, pb, size};
        }
      }
      d = Compare(a, b, live);
      ++runs;
      if (!d.empty()) {
        Fail(std::format("growable heaps differ after step {} ({}): {}", op, last_op, d));
        break;
      }
    }
    for (const Live& l : live) {
      Call(__imp__sub_82185F10, ctx, base, a, 0, l.a);
      Call(Native_HeapFree, ctx, base, b, 0, l.b);
    }
    d = Compare(a, b, {});
    ++runs;
    if (!d.empty()) Fail("growable heaps differ after freeing everything: " + d);
    const uint32_t da = uint32_t(Call(__imp__sub_82184220, ctx, base, a));
    const uint32_t db = uint32_t(Call(Native_RtlDestroyHeap, ctx, base, b));
    ++runs;
    if (da != db) Fail("RtlDestroyHeap results differ");
  }
};

void RunSelfTestOnce(PPCContext& ctx, u8* base) {
  static std::atomic_flag tested;
  if (tested.test_and_set()) return;
  const PPCContext saved = ctx;  // guest calls run on the thread's own register file
  uint32_t calls_before[kFnCount];
  std::memcpy(calls_before, tl_calls, sizeof(tl_calls));
  HeapTest test{ctx, base};
  if (const char* seed = std::getenv("SF3_HEAP_TEST_SEED")) test.seed = uint32_t(std::strtoul(seed, nullptr, 0));
  REXLOG_INFO("[sf3 heap] self-test seed {:X}", test.seed);
  test.SameBytes();
  test.Growable();
  std::string reached;
  for (int i = 0; i < kFnCount; ++i) {
    reached += (i ? ", " : "") + std::string(kFnNames[i]) + " " +
               std::to_string(tl_calls[i] - calls_before[i]);
  }
  REXLOG_INFO("[sf3 heap] self-test done: {} of {} runs differ", test.failures, test.runs);
  REXLOG_INFO("[sf3 heap] native calls in the self-test: {}", reached);
  ctx = saved;
}

}  // namespace

// Logs the first call of each native function, to show which ones a session reached.
#define SF3_HEAP(name, symbol)                                                         \
  REX_HOOK_RAW(symbol) {                                                               \
    const Mode mode = GetMode();                                                       \
    if (mode != Mode::kNative) {                                                       \
      if (mode == Mode::kCheck && std::string_view(#name) == "HeapFree")               \
        RunSelfTestOnce(ctx, base);                                                    \
      return __imp__##symbol(ctx, base);                                               \
    }                                                                                  \
    static std::atomic_flag called;                                                    \
    if (!called.test(std::memory_order_relaxed) && !called.test_and_set())             \
      REXLOG_INFO("[sf3 heap] first call: " #name);                                    \
    Native_##name(ctx, base);                                                          \
  }
#include "sites/retail/heap_sites.h"
#undef SF3_HEAP

#endif  // SF3_RETAIL
