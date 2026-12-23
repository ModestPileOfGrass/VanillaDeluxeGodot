#pragma once

#include "types.h"
#include "linked_list_ops.h"

#ifdef __cplusplus
extern "C" {
#endif

// The header before each block of an Exp heap, linking the blocks through mMBHeadPrev and mMBHeadNext.
// mAttribute holds the group ID, the offset to the start of the block and the end of the heap the block was taken from.
typedef struct NNSiFndExpHeapMBlockHead {
    /* 00 */ u16 mSignature;
    /* 02 */ u16 mAttribute;
    /* 04 */ u32 mBlockSize;
    /* 08 */ struct NNSiFndExpHeapMBlockHead *mMBHeadPrev;
    /* 0c */ struct NNSiFndExpHeapMBlockHead *mMBHeadNext;
} NNSiFndExpHeapMBlockHead;

// First and last blocks of a chain linked through mMBHeadPrev and mMBHeadNext of NNSiFndExpHeapMBlockHead.
typedef struct NNSiFndExpMBlockList {
    /* 00 */ NNSiFndExpHeapMBlockHead *mHead;
    /* 04 */ NNSiFndExpHeapMBlockHead *mTail;
} NNSiFndExpMBlockList;

// Follows the NNSiFndHeapHead of an Exp heap: its free and used blocks, the group ID given to new blocks, and the
// allocation mode in bit 0 of mFeature (0 takes the first free block that fits).
typedef struct NNSiFndExpHeapHead {
    /* 00 */ NNSiFndExpMBlockList mMbFreeList;
    /* 08 */ NNSiFndExpMBlockList mMbUsedList;
    /* 10 */ u16 mGroupID;
    /* 12 */ u16 mFeature;
} NNSiFndExpHeapHead;

// The Exp heap head sits right after the common head.
#define EXP_HEAP_BODY(heap) ((NNSiFndExpHeapHead *) (1 + (heap)))

// Header at the start of every heap: mSignature tells the heap type, mLink puts the heap in the child list of the heap
// that contains it, and the heap's own children hang off mChildList (link offset 4). The memory the heap hands out lies
// between mHeapStart and mHeapEnd. The low byte of mAttribute holds the heap's option optFlag.
typedef struct NNSiFndHeapHead {
    /* 00 */ u32 mSignature;
    /* 04 */ NNSFndLink mLink;
    /* 0c */ NNSFndList mChildList;
    /* 18 */ u8 *mHeapStart;
    /* 1c */ u8 *mHeapEnd;
    /* 20 */ u32 mAttribute;
} NNSiFndHeapHead;

typedef NNSiFndHeapHead *NNSFndHeapHandle;

u16 NNS_FndSetGroupIDForExpHeap(NNSFndHeapHandle heap, u16 groupID);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u32 NNS_FndGetAllocatableSizeForExpHeapEx(NNSFndHeapHandle heap, s32 alignment);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u32 NNS_FndGetTotalFreeSizeForExpHeap(NNSFndHeapHandle heap);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void NNS_FndFreeToExpHeap(NNSFndHeapHandle heap, void *memBlock);

#ifdef __cplusplus
}
#endif

typedef struct NNSiMemRegion NNSiMemRegion;

#ifdef __cplusplus
extern "C" {
#endif

u32 NNS_FndResizeForMBlockExpHeap(NNSFndHeapHandle heap, void *memBlock, u32 size);
void *NNS_FndAllocFromExpHeapEx(NNSFndHeapHandle heap, u32 size, s32 alignment);
void NNS_FndDestroyExpHeap(NNSFndHeapHandle heap);
NNSFndHeapHandle NNS_FndCreateExpHeapEx(void *startAddress, u32 size, u16 optFlag);
BOOL RecycleRegion(NNSiFndExpMBlockList *expHeap, NNSiMemRegion *region);
void *AllocFromTail(NNSFndHeapHandle heap, u32 size, u32 alignment);
void *AllocFromHead(NNSFndHeapHandle heap, u32 size, u32 alignment);
u32 AllocUsedBlockFromFreeBlock(NNSiFndExpHeapHead *expHeap, NNSiFndExpHeapMBlockHead *freeBlock, void *mblock,
                                u32 size, u16 direction);
NNSFndHeapHandle InitExpHeap(void *startAddress, void *endAddress, u16 optFlag);

#ifdef __cplusplus
}
#endif

typedef struct NNSiFndExpHeapMBlockHead NNSiFndExpHeapMBlockHead;
typedef struct NNSiFndExpMBlockList NNSiFndExpMBlockList;

#ifdef __cplusplus
extern "C" {
#endif

// Start and end of a block of memory: GetRegionOfMBlock writes the start of a block (minus its offset) and the end of
// its data.
typedef struct NNSiMemRegion {
    /* 00 */ void *mStart;
    /* 04 */ void *mEnd;
} NNSiMemRegion;

NNSiFndExpHeapMBlockHead *InitMBlock(const NNSiMemRegion *region, u16 signature);
NNSiFndExpHeapMBlockHead *InsertMBlock(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *target,
                                       NNSiFndExpHeapMBlockHead *prev);
NNSiFndExpHeapMBlockHead *RemoveMBlock(NNSiFndExpMBlockList *list, NNSiFndExpHeapMBlockHead *block);
void GetRegionOfMBlock(NNSiMemRegion *region, NNSiFndExpHeapMBlockHead *block);

#ifdef __cplusplus
}
#endif
