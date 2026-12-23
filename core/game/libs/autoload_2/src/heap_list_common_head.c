#include "heap_list_common_head.h"
#include "linked_list_ops.h"
#include "linked_list_init.h"

#include "autoload_3/root_list_and_random_state.h"

u16 NNS_FndGetGroupIDForExpHeap(NNSFndHeapHandle a) {
    return EXP_HEAP_BODY(a)->mGroupID;
}

void NNS_FndVisitAllocatedForExpHeap(NNSFndHeapHandle a, void (*b)(void *, NNSFndHeapHandle, u32), u32 c) {
    NNSiFndExpHeapMBlockHead *d;
    NNSiFndExpHeapMBlockHead *e;

    d = EXP_HEAP_BODY(a)->mMbUsedList.mHead;
    if (d == 0) {
        return;
    }
    do {
        e = d->mMBHeadNext;
        b(d + 1, a, c);
        d = e;
    } while (e != 0);
}

u32 NNS_FndGetSizeForMBlockExpHeap(NNSFndList *a) {
    return PTR_AT(NNSiFndHeapHead, a, -12)->mSignature;
}

NNSFndHeapHandle FindContainHeap(NNSFndList *list, NNSFndHeapHandle memBlock) {
    NNSFndHeapHandle c;
    NNSFndHeapHandle d;

    c = NNS_FndGetNextListObject(list, 0);
    while (c != 0) {
        if (c->mHeapStart <= (u8 *) memBlock && (u8 *) memBlock < c->mHeapEnd) {
            d = FindContainHeap(&c->mChildList, memBlock);
            if (d == 0) {
                d = c;
            }
            return d;
        }
        c = NNS_FndGetNextListObject(list, c);
    }
    return 0;
}

NNSFndList *FindListContainHeap(NNSFndHeapHandle heap) {
    NNSFndList *b;
    NNSFndHeapHandle c;

    b = &sRootList;
    c = FindContainHeap(b, heap);
    if (c != 0) {
        b = &c->mChildList;
    }
    return b;
}

void NNSi_FndInitHeapHead(NNSFndHeapHandle heap, u32 signature, void *heapStart, void *heapEnd, u16 optFlag) {
    heap->mSignature = signature;
    heap->mHeapStart = heapStart;
    heap->mHeapEnd = heapEnd;
    heap->mAttribute = 0;
    heap->mAttribute &= ~0xff;
    heap->mAttribute |= (u8) optFlag;
    NNS_FndInitList(&heap->mChildList, 4);
    if (sRootListInitialized == 0) {
        NNS_FndInitList(&sRootList, 4);
        sRootListInitialized = 1;
    }
    NNS_FndAppendListObject(FindListContainHeap(heap), heap);
}

void NNSi_FndFinalizeHeap(NNSFndHeapHandle heap) {
    NNS_FndRemoveListObject(FindListContainHeap(heap), heap);
}
