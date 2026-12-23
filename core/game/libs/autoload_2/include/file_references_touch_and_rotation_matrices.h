#pragma once

#include "types.h"

struct MtxFx43;
class Heap;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ReferenceCountedFile {
    /* 00 */ u16 mId;
    /* 02 */ u8 mReferenceCount;
    /* 03 */ u8 mUnk_03;
    /* 04 */ struct NNSG3dResFileHeader *mData;
} ReferenceCountedFile;

typedef struct Unk02044444 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
} Unk02044444;

typedef struct Unk02044444A {
    /* 00 */ u16 mUnk_00[4];
} Unk02044444A;

s32 GetExpHeapBlockSize(s32 a, s32 b);
s32 NopAlwaysMinusOneFrameBlockSize(void);
s32 ExchangeHeapGroupId(Heap *heap, s32 groupId);
s32 NopAlwaysZeroFrameHeapSetGroup(void);
u16 SetExpHeapGroupId(Heap *a, u16 b);
s32 GetExpHeapGroupId(Heap *a);
s32 NopAlwaysZeroFrameHeapGetGroup(void);
s32 AdjustHeap(Heap *heap);
s32 NopAlwaysZeroExpHeapShrink(void);
u32 ShrinkFrameHeapToUsed(Heap *a);
u32 ExchangeHeapBits(Heap *a, u32 b);
Heap *SetCurrentHeap(Heap *a);
void *AllocFromHeapExWrapper(Heap *a, u32 b, s32 c);
void *AllocFromHeap(Heap *a, u32 b);
void FreeToHeapWrapper(Heap *a, void *b);
void GetHeapBlockSizeWrapper(Heap *a, void *b);  // PORT: b was only in the register
void *ResizeHeapBlockOrNull(Heap *heap, void *block, u32 size);
void CreateProcessHeap(u32 a, Heap *b);
void FreeToHeapOrCurrent(void *a, Heap *b);
void *AllocFromCurrentHeapEx(s32 a, u32 b);
void *AllocFromCurrentHeap(u32 a);
void FreeToCurrentHeap(void *a);
void ConcatTranslationMatrix(MtxFx43 *matrix, s32 horizontal, s32 vertical, s32 depth);
void ConcatScaleMatrix(MtxFx43 *a, s32 b, s32 c, s32 d);
void ConcatRotationsZYX(MtxFx43 *matrix, s16 angleHorizontal, s16 angleVertical, s16 angleDepth);
void ConcatRotationsYXZ(MtxFx43 *matrix, s16 angleHorizontal, s16 angleVertical, s16 angleDepth);
void ConcatRotationMatrixX(MtxFx43 *a, s16 b);
void ConcatRotationMatrixY(MtxFx43 *a, s16 b);
void ConcatRotationMatrixZ(MtxFx43 *a, s16 b);
void WriteTranslationMatrix(MtxFx43 *a, s32 b, s32 c, s32 d);
void WriteRotationsYXZ(MtxFx43 *a, s16 b, s16 c, s16 d);
void WriteRotationMatrixX(MtxFx43 *matrix, s16 angle);
void WriteRotationMatrixY(MtxFx43 *a, s16 b);
void WriteRotationMatrixZ(MtxFx43 *a, s16 b);
#ifdef __cplusplus
}
extern const MtxFx43 gNoRotationMatrix;  // PORT: C++ linkage, as in main/g3x_init.h
extern "C" {
#endif

void NopInitDisplay(void);
u16 GetInputDown(void);
void InitTouch(void);
void ComputeTouch(Unk02044444 *a);
ReferenceCountedFile *SetFileIdGlobal(ReferenceCountedFile *a);
void InitReferenceCountedFile(ReferenceCountedFile *a, u16 b);
void *StoreIdAndLoadFileData(ReferenceCountedFile *a);
void StoreIdAndFreeFileData(ReferenceCountedFile *a);
void *AcquireFileReference(ReferenceCountedFile *a);
void ReleaseFileReference(ReferenceCountedFile *a);

#ifdef __cplusplus
}
#endif
