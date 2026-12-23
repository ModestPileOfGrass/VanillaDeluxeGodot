#include "heap_expanded_allocator.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "heap_list_common_head.h"
#include "exit_abort_and_flush.h"

void GetRegionOfMBlock(NNSiMemRegion *region, NNSiFndExpHeapMBlockHead *block) {
    region->mStart = (u8 *) block - (u16) ((block->mAttribute >> 8) & 0x7f);
    region->mEnd = (void *) (block->mBlockSize + (u32) (block + 1));
}

// Unlinks block from list and returns the block before it.
NNSiFndExpHeapMBlockHead *RemoveMBlock(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *block) {
    NNSiFndExpHeapMBlockHead *prev;
    NNSiFndExpHeapMBlockHead *next;

    prev = block->mMBHeadPrev;
    next = block->mMBHeadNext;
    if (prev != 0) {
        prev->mMBHeadNext = next;
    } else {
        list->mHead = next;
    }
    if (next != 0) {
        next->mMBHeadPrev = prev;
    } else {
        list->mTail = prev;
    }
    return prev;
}

// Links target into list after prev, or at the start when prev is NULL, and returns it.
NNSiFndExpHeapMBlockHead *InsertMBlock(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *target,
                                       NNSiFndExpHeapMBlockHead *prev) {
    NNSiFndExpHeapMBlockHead *next;

    target->mMBHeadPrev = prev;
    if (prev != 0) {
        next = prev->mMBHeadNext;
        prev->mMBHeadNext = target;
    } else {
        next = list->mHead;
        list->mHead = target;
    }
    target->mMBHeadNext = next;
    if (next != 0) {
        next->mMBHeadPrev = target;
    } else {
        list->mTail = target;
    }
    return target;
}

NNSiFndExpHeapMBlockHead *InitMBlock(const NNSiMemRegion *region, u16 signature) {
    NNSiFndExpHeapMBlockHead *newBlock;

    newBlock = region->mStart;
    newBlock->mSignature = signature;
    newBlock->mAttribute = 0;
    newBlock->mBlockSize = (u32) region->mEnd - (u32) (newBlock + 1);
    newBlock->mMBHeadPrev = 0;
    newBlock->mMBHeadNext = 0;
    return newBlock;
}

NNSFndHeapHandle InitExpHeap(void *startAddress, void *endAddress, u16 optFlag) {
    NNSiFndExpHeapHead *d;
    NNSiMemRegion e;
    NNSiFndExpHeapMBlockHead *f;

    d = EXP_HEAP_BODY((NNSFndHeapHandle) startAddress);
    NNSi_FndInitHeapHead(startAddress, 0x45585048, d + 1, endAddress, optFlag);
    d->mGroupID = 0;
    d->mFeature = 0;
    d->mFeature &= ~1;
    e.mStart = ((NNSFndHeapHandle) startAddress)->mHeapStart;
    e.mEnd = ((NNSFndHeapHandle) startAddress)->mHeapEnd;
    f = InitMBlock(&e, 0x4652);
    d->mMbFreeList.mHead = f;
    d->mMbFreeList.mTail = f;
    d->mMbUsedList.mHead = 0;
    d->mMbUsedList.mTail = 0;
    return startAddress;
}

static inline void func_020563d8_inline(NNSiFndHeapHead *a, void *j, u32 l) {
    if ((u16) (a->mAttribute & 0xff) & 1) {
        MIi_CpuClear32(0, j, l);
    }
}
u32 AllocUsedBlockFromFreeBlock(NNSiFndExpHeapHead *expHeap, NNSiFndExpHeapMBlockHead *freeBlock, void *mblock,
                                u32 size, u16 direction) {
    NNSiMemRegion f;
    NNSiMemRegion g;
    NNSiMemRegion h;
    NNSiFndExpHeapMBlockHead *i;
    NNSiFndExpHeapMBlockHead *j;
    void *k;
    u16 l;
    u32 n;
    GetRegionOfMBlock(&f, freeBlock);
    k = mblock - 16;
    g.mEnd = f.mEnd;
    g.mStart = (u8 *) (size + (u32) mblock);
    f.mEnd = k;
    i = RemoveMBlock(&expHeap->mMbFreeList, freeBlock);
    if ((u32) f.mEnd - (u32) f.mStart < 16) {
        f.mEnd = f.mStart;
    } else {
        i = InsertMBlock(&expHeap->mMbFreeList, InitMBlock(&f, 0x4652), i);
    }
    if ((u32) g.mEnd - (u32) g.mStart < 16) {
        g.mStart = g.mEnd;
    } else {
        InsertMBlock(&expHeap->mMbFreeList, InitMBlock(&g, 0x4652), i);
    }
    func_020563d8_inline((NNSiFndHeapHead *) expHeap - 1, f.mEnd, (u32) g.mStart - (u32) f.mEnd);
    h.mStart = k;
    h.mEnd = g.mStart;
    j = InitMBlock(&h, 0x5544);
    j->mAttribute &= ~0x8000;
    j->mAttribute |= (direction & 1) << 15;
    n = (u32) j - (u32) f.mEnd;
    j->mAttribute &= ~0x7f00;
    j->mAttribute |= ((u16) n & 0x7f) << 8;
    l = expHeap->mGroupID;
    l = (u8) l;
    j->mAttribute &= ~0xff;
    j->mAttribute |= l & (s8) 0xff;
    InsertMBlock(&expHeap->mMbUsedList, j, expHeap->mMbUsedList.mTail);
    return (u32) mblock;
}

void *AllocFromHead(NNSFndHeapHandle heap, u32 size, u32 alignment) {
    NNSiFndExpHeapHead *d;
    NNSiFndExpHeapMBlockHead *e;
    NNSiFndExpHeapMBlockHead *f;
    u32 g;
    u32 h;
    u32 i;
    u32 j;
    BOOL k;
    d = (NNSiFndExpHeapHead *) (heap + 1);
    k = (u16) (d->mFeature & 1) == 0;
    e = d->mMbFreeList.mHead;
    f = 0;
    i = 0;
    h = ~0;
    if (e != 0) {
        do {
            g = ~(alignment - 1) & (u32) alignment - 1 + (u32) (e + 1);
            j = g - (u32) (e + 1);
            if (e->mBlockSize >= size + j && h > e->mBlockSize) {
                f = e;
                h = e->mBlockSize;
                i = g;
                if (k || e->mBlockSize == size) {
                    break;
                }
            }
            e = e->mMBHeadNext;
        } while (e != 0);
    }
    if (f == 0) {
        return 0;
    }
    return (void *) AllocUsedBlockFromFreeBlock(d, f, (void *) i, size, 0);
}

void *AllocFromTail(NNSFndHeapHandle heap, u32 size, u32 alignment) {
    NNSiFndExpHeapHead *d;
    NNSiFndExpHeapMBlockHead *e;
    NNSiFndExpHeapMBlockHead *f;
    u32 g;
    u32 h;
    u32 i;
    s32 j;
    BOOL k;
    d = (NNSiFndExpHeapHead *) (heap + 1);
    h = ~0;
    k = (u16) (d->mFeature & 1) == 0;
    f = 0;
    e = d->mMbFreeList.mTail;
    i = 0;
    if (e != 0) {
        alignment = ~(alignment - 1);
        do {
            g = e->mBlockSize + (u32) (e + 1);
            g = alignment & g - size;
            j = g - (u32) (e + 1);
            if (j >= 0 && h > e->mBlockSize) {
                f = e;
                h = e->mBlockSize;
                i = g;
                if (k || e->mBlockSize == size) {
                    break;
                }
            }
            e = e->mMBHeadPrev;
        } while (e != 0);
    }
    if (f == 0) {
        return 0;
    }
    return (void *) AllocUsedBlockFromFreeBlock(d, f, (void *) i, size, 1);
}

BOOL RecycleRegion(NNSiFndExpMBlockList *expHeap, NNSiMemRegion *region) {
    NNSiFndExpHeapMBlockHead *c;
    NNSiFndExpHeapMBlockHead *d;
    NNSiMemRegion e;

    e = *region;
    d = 0;
    c = expHeap->mHead;
    if (c != 0) {
        do {
            if (c < region->mStart) {
                d = c;
            } else {
                if (c == region->mEnd) {
                    e.mEnd = (void *) (c->mBlockSize + (u32) (c + 1));
                    RemoveMBlock(expHeap, c);
                }
                break;
            }
            c = c->mMBHeadNext;
        } while (c != 0);
    }
    if (d != 0 && (void *) (d->mBlockSize + (u32) (d + 1)) == region->mStart) {
        e.mStart = d;
        d = RemoveMBlock(expHeap, d);
    }
    if ((u32) e.mEnd - (u32) e.mStart < 16) {
        return 0;
    }
    InsertMBlock(expHeap, InitMBlock(&e, 0x4652), d);
    return 1;
}

NNSFndHeapHandle NNS_FndCreateExpHeapEx(void *startAddress, u32 size, u16 optFlag) {
    u32 d;
    u32 e;

    d = size + (u32) startAddress;
    e = (u32) startAddress + 3;
    d &= ~3;
    e &= ~3;
    if (e > d || d - e < 0x4c) {
        return 0;
    }
    return InitExpHeap((void *) e, (void *) d, optFlag);
}

void NNS_FndDestroyExpHeap(NNSFndHeapHandle heap) {
    NNSi_FndFinalizeHeap(heap);
}

void *NNS_FndAllocFromExpHeapEx(NNSFndHeapHandle heap, u32 size, s32 alignment) {
    if (size == 0) {
        size = 1;
    }
    size = (size + 3) & ~3;
    if (alignment >= 0) {
        return AllocFromHead(heap, size, alignment);
    }
    return AllocFromTail(heap, size, -alignment);
}

u32 NNS_FndResizeForMBlockExpHeap(NNSFndHeapHandle heap, void *memBlock, u32 size) {
    NNSiFndExpHeapMBlockHead *f;
    u32 k;
    void *j;
    void *q;
    NNSiMemRegion h;
    NNSiMemRegion i;
    NNSiFndExpHeapMBlockHead *g;
    NNSiFndExpHeapHead *d;
    NNSiFndExpHeapMBlockHead *e;
    e = (NNSiFndExpHeapMBlockHead *) memBlock - 1;
    k = e->mBlockSize;
    size = size + 3 & ~3;
    d = (NNSiFndExpHeapHead *) (heap + 1);
    if (size == k) {
        return size;
    }
    if (size > k) {
        f = d->mMbFreeList.mHead;
        q = (void *) (k + (u32) (e + 1));
        if (f != 0) {
            do {
                if (f == q) {
                    break;
                }
                f = f->mMBHeadNext;
            } while (f != 0);
        }
        if (f == 0 || size > k + (sizeof(NNSiFndExpHeapMBlockHead)) + f->mBlockSize) {
            return 0;
        }
        GetRegionOfMBlock(&h, f);
        g = RemoveMBlock(&d->mMbFreeList, f);
        j = h.mStart;
        h.mStart = (u8 *) (size + (u32) memBlock);
        if ((u32) h.mEnd - (u32) h.mStart < 16) {
            h.mStart = h.mEnd;
        }
        e->mBlockSize = (u32) h.mStart - (u32) memBlock;
        if ((u32) h.mEnd - (u32) h.mStart >= 16) {
            InsertMBlock(&d->mMbFreeList, InitMBlock(&h, 0x4652), g);
        }
        func_020563d8_inline(heap, j, (u32) h.mStart - (u32) j);
    } else {
        i.mStart = (u8 *) (size + (u32) memBlock);
        i.mEnd = (void *) (e->mBlockSize + (u32) (e + 1));
        e->mBlockSize = size;
        if (RecycleRegion(&d->mMbFreeList, &i) == 0) {
            e->mBlockSize = k;
        }
    }
    return e->mBlockSize;
}

void NNS_FndFreeToExpHeap(NNSFndHeapHandle heap, void *memBlock) {
    NNSiFndExpHeapHead *d;
    NNSiFndExpHeapMBlockHead *c;
    NNSiMemRegion e;

    c = (NNSiFndExpHeapMBlockHead *) memBlock - 1;
    d = EXP_HEAP_BODY(heap);
    GetRegionOfMBlock(&e, c);
    RemoveMBlock(&d->mMbUsedList, c);
    RecycleRegion((NNSiFndExpMBlockList *)d, &e);
}

u32 NNS_FndGetTotalFreeSizeForExpHeap(NNSFndHeapHandle heap) {
    NNSiFndExpHeapMBlockHead *block;
    u32 total;

    block = EXP_HEAP_BODY(heap)->mMbFreeList.mHead;
    total = 0;
    if (block == 0) {
        return total;
    }
    do {
        total += block->mBlockSize;
        block = block->mMBHeadNext;
    } while (block != 0);
    return total;
}

u32 NNS_FndGetAllocatableSizeForExpHeapEx(NNSFndHeapHandle heap, s32 alignment) {
    u32 d;
    u32 e;
    NNSiFndExpHeapMBlockHead *c;
    s32 f;
    u32 g;
    u32 h;
    u32 i;
    u32 j;

    f = Abs(alignment);
    c = EXP_HEAP_BODY(heap)->mMbFreeList.mHead;
    d = 0;
    e = -1;
    if (c != 0) {
        do {
            g = (u32) (c + 1);
            h = (f - 1 + g) & ~(f - 1);
            i = c->mBlockSize + g;
            if (h < i) {
                j = i - h;
                i = h - g;
                if (d < j || (d == j && e > i)) {
                    d = j;
                    e = i;
                }
            }
            c = c->mMBHeadNext;
        } while (c != 0);
    }
    return d;
}

u16 NNS_FndSetGroupIDForExpHeap(NNSFndHeapHandle heap, u16 groupID) {
    NNSiFndExpHeapHead *expHeap;
    u16 oldId;

    expHeap = EXP_HEAP_BODY(heap);
    oldId = expHeap->mGroupID;
    expHeap->mGroupID = groupID;
    return oldId;
}
