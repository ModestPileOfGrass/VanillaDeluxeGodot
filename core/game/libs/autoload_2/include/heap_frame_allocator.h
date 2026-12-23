#pragma once

#include "types.h"
#include "heap_expanded_allocator.h"

#ifdef __cplusplus
extern "C" {
#endif

// A state recorded in a frame heap: the tag name and both allocation positions, chained through mPrevState.
typedef struct NNSiFndFrmHeapState {
    /* 00 */ u32 mTagName;
    /* 04 */ u8 *mHeadAllocator;
    /* 08 */ u8 *mTailAllocator;
    /* 0c */ struct NNSiFndFrmHeapState *mPrevState;
} NNSiFndFrmHeapState;

typedef struct NNSiFndFrmHeapHead {
    /* 00 */ u8 *mHeadAllocator;
    /* 04 */ u8 *mTailAllocator;
    /* 08 */ NNSiFndFrmHeapState *mState;
} NNSiFndFrmHeapHead;

// The frame heap head sits right after the common head.
#define FRM_HEAP_BODY(heap) ((NNSiFndFrmHeapHead *) (1 + (heap)))

u32 NNS_FndAdjustFrmHeap(NNSFndHeapHandle heap);
BOOL NNS_FndFreeByStateToFrmHeap(NNSFndHeapHandle heap, u32 tagName);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

NNSFndHeapHandle NNS_FndCreateFrmHeapEx(void *startAddress, u32 size, u16 optFlag);
void NNS_FndDestroyFrmHeap(NNSFndHeapHandle heap);
void *NNS_FndAllocFromFrmHeapEx(NNSFndHeapHandle heap, u32 size, s32 alignment);
void NNS_FndFreeToFrmHeap(NNSFndHeapHandle heap, u32 mode);
u32 NNS_FndGetAllocatableSizeForFrmHeapEx(NNSFndHeapHandle heap, s32 alignment);
BOOL NNS_FndRecordStateForFrmHeap(NNSFndHeapHandle heap, u32 tagName);

#ifdef __cplusplus
}
#endif

typedef struct NNSiFndHeapHead NNSiFndHeapHead;

#ifdef __cplusplus
extern "C" {
#endif

void FreeTail(NNSiFndHeapHead *heap);
void FreeHead(NNSiFndHeapHead *heap);

#ifdef __cplusplus
}
#endif
