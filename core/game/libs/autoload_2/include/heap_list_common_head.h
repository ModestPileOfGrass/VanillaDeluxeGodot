#pragma once

#include "types.h"
#include "heap_expanded_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

void NNSi_FndFinalizeHeap(NNSFndHeapHandle heap);
void NNSi_FndInitHeapHead(NNSFndHeapHandle heap, u32 signature, void *heapStart, void *heapEnd, u16 optFlag);
NNSFndList *FindListContainHeap(NNSFndHeapHandle heap);
NNSFndHeapHandle FindContainHeap(NNSFndList *list, NNSFndHeapHandle memBlock);
u32 NNS_FndGetSizeForMBlockExpHeap(NNSFndList *a);
void NNS_FndVisitAllocatedForExpHeap(NNSFndHeapHandle a, void (*b)(void *, NNSFndHeapHandle, u32), u32 c);
u16 NNS_FndGetGroupIDForExpHeap(NNSFndHeapHandle a);

#ifdef __cplusplus
}
#endif
