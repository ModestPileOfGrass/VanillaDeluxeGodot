#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Pointer to the T that starts offset bytes after base.
#define PTR_AT(T, base, offset) ((T *) ((offset) + (u8 *) (base)))

// Links of an element in an NNSFndList: previous and next element.
typedef struct NNSFndLink {
    /* 0 */ void *mPrevObject;
    /* 4 */ void *mNextObject;
} NNSFndLink;

// A list header: the first and last element, the number of elements and the offset of the links in an element.
typedef struct NNSFndList {
    /* 00 */ void *mHead;
    /* 04 */ void *mTail;
    /* 08 */ u16 mCount;
    /* 0a */ u16 mLinkOffset;
} NNSFndList;

void *NNS_FndGetPrevListObject(NNSFndList *list, void *object);
void *NNS_FndGetNextListObject(NNSFndList *list, void *object);

#ifdef __cplusplus
}
#endif

typedef struct NNSFndList NNSFndList;

#ifdef __cplusplus
extern "C" {
#endif

void NNS_FndRemoveListObject(NNSFndList *list, void *object);
void NNS_FndInsertListObject(NNSFndList *list, void *target, void *object);
void NNS_FndPrependListObject(NNSFndList *list, void *object);
void NNS_FndAppendListObject(NNSFndList *list, void *object);

#ifdef __cplusplus
}
#endif
