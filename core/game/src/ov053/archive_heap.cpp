#include "ov053/archive_heap.h"
#include "ov053/common.h"
#include "heap_block_free_and_resize.h"

u8 gArchiveHeapBlock[0x2a800];

void CreateArchiveHeap(void) {
    gArchiveHeap = CreateExpHeapInBlock(gArchiveHeapBlock, 0x2a800);
}

void DeleteArchiveHeap(void) {
    DeleteHeap(gArchiveHeap);
    gArchiveHeap = NULL;
}

Heap *GetArchiveHeap(void) {
    return gArchiveHeap;
}
