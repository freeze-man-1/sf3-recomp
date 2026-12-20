// sf3 - the Xbox system library's heap allocator (the NT 5 RtlHeap, 64 KB pages), 82183000..82187000,
// as native C++ in the retail build. Bodies are in src/hooks/sf3_heap.cpp, which includes this
// with its own SF3_HEAP definition. The heap's small functions (HeapSize, HeapDestroy, the
// __finally blocks and exception filters, RtlpDestroyHeapSegment) are in xapi_sites.h.

SF3_HEAP(RtlpCreateUnCommittedRange, sub_821836F8)
SF3_HEAP(RtlpInsertUnCommittedPages, sub_821838B8)
SF3_HEAP(RtlpFindAndCommitPages, sub_821839D8)
SF3_HEAP(RtlpCoalesceFreeBlocks, sub_82183CC0)
SF3_HEAP(RtlpInsertFreeBlock, sub_821840E8)
SF3_HEAP(RtlDestroyHeap, sub_82184220)
SF3_HEAP(RtlpGrowBlockInPlace, sub_82184330)
SF3_HEAP(RtlpInitializeHeapSegment, sub_82184968)
SF3_HEAP(RtlpExtendHeap, sub_82184AD0)
SF3_HEAP(RtlpDeCommitFreeBlock, sub_82184D10)
SF3_HEAP(RtlCreateHeap, sub_82185078)
SF3_HEAP(HeapAlloc, sub_82185620)
SF3_HEAP(HeapFree, sub_82185F10)
SF3_HEAP(HeapReAlloc, sub_82186200)
