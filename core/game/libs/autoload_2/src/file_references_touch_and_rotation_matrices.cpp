#include "file_references_touch_and_rotation_matrices.h"
#include "heap_block_free_and_resize.h"
#include "matrix_4x3_basic_2.h"
#include "heap_frame_allocator.h"
#include "touch_panel_sampling.h"
#include "heap_list_common_head.h"
#include "digest_hmac_overlay_hash.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/touch_history_and_file_callback.h"
#include "registers.h"
#include "particle_system.h"
#include "matrix_scale_and_rotation_43.h"
#include "autoload_2/sine_table.h"

extern "C" {

#include "main/halt_screen_and_irq_wait.h"

extern const Unk02044444 gTouchFoldDefaultSample = {0xff, 0xff, 0, 0};

}

s32 GetExpHeapBlockSize(s32 a, s32 b) {
    return NNS_FndGetSizeForMBlockExpHeap((NNSFndList *) b);
}

s32 NopAlwaysMinusOneFrameBlockSize(void) {
    return -1;
}

s32 ExchangeHeapGroupId(Heap *heap, s32 groupId) {
    s32 c;

    LockHeap(heap);
    c = heap->SetGroupId(groupId);
    UnlockHeap(heap);
    return c;
}

u16 SetExpHeapGroupId(Heap *a, u16 b) {
    return NNS_FndSetGroupIDForExpHeap(a->mHandle, b);
}

s32 NopAlwaysZeroFrameHeapSetGroup(void) {
    return 0;
}

s32 GetExpHeapGroupId(Heap *a) {
    return NNS_FndGetGroupIDForExpHeap(a->mHandle);
}

s32 NopAlwaysZeroFrameHeapGetGroup(void) {
    return 0;
}

s32 AdjustHeap(Heap *heap) {
    s32 result;

    LockHeap(heap);
    result = heap->ShrinkToUsed();
    if (result == 0 && (heap->mBits & HEAP_FLAG_HALT_ON_ZERO_RESULT)) {
        HaltWithRegisters();
    }
    UnlockHeap(heap);
    return result;
}

s32 NopAlwaysZeroExpHeapShrink(void) {
    return 0;
}

u32 ShrinkFrameHeapToUsed(Heap *a) {
    u32 b;
    u32 c;

    b = NNS_FndAdjustFrmHeap(a->mHandle);
    if (b == 0) {
        return 0;
    }
    c = b + (a->mStart - (u32) a);
    if ((s32) ResizeHeapBlock(a->mParent, (s32) a, c) < 0) {
        return 0;
    }
    a->mExtent = b;
    return c;
}

u32 ExchangeHeapBits(Heap *a, u32 b) {
    u32 c;
    u32 d;

    c = OS_DisableInterrupts();
    d = a->mBits;
    if (!(b & 0x8000)) {
        a->mBits = b;
    }
    OS_RestoreInterrupts(c);
    return d;
}

Heap *SetCurrentHeap(Heap *a) {
    u32 b;
    Heap *c;

    b = OS_DisableInterrupts();
    c = gCurrentHeap;
    gCurrentHeap = a;
    OS_RestoreInterrupts(b);
    return c;
}

void *AllocFromHeapExWrapper(Heap *a, u32 b, s32 c) {
    return AllocFromHeapEx(a, b, c);
}

void *AllocFromHeap(Heap *a, u32 b) {
    return AllocFromHeapEx(a, b, 4);
}

void FreeToHeapWrapper(Heap *a, void *b) {
    FreeToHeap(a, b);
}

void GetHeapBlockSizeWrapper(Heap *a) {
    ((void (*)(void)) GetHeapBlockSize)();
}

void *ResizeHeapBlockOrNull(Heap *heap, void *block, u32 size) {
    if (ResizeHeapBlock(heap, (s32) block, size) == 0) {
        block = 0;
    }
    return block;
}

void CreateProcessHeap(u32 a, Heap *b) {
    gProcessHeap = CreateExpHeap(a, b);
}

void FreeToHeapOrCurrent(void *a, Heap *b) {
    if (b == 0) {
        b = gCurrentHeap;
    }
    FreeToHeap(b, a);
}

void *AllocFromCurrentHeapEx(s32 a, u32 b) {
    return AllocFromHeapEx(gCurrentHeap, a, b);
}

void *AllocFromCurrentHeap(u32 a) {
    return AllocFromHeapEx(gCurrentHeap, a, 4);
}

void FreeToCurrentHeap(void *a) {
    FreeToHeap(gCurrentHeap, a);
}

void ConcatTranslationMatrix(MtxFx43 *matrix, s32 horizontal, s32 vertical, s32 depth) {
    MtxFx43 translation;

    WriteTranslationMatrix(&translation, horizontal, vertical, depth);
    MTX_Concat43(&translation, matrix, matrix);
}

void ConcatScaleMatrix(MtxFx43 *a, s32 b, s32 c, s32 d) {
    MtxFx43 e;

    MTX_Scale43_(&e, b, c, d);
    MTX_Concat43(&e, a, a);
}

void ConcatRotationsZYX(MtxFx43 *matrix, s16 angleHorizontal, s16 angleVertical, s16 angleDepth) {
    MtxFx43 rotation;

    if (angleDepth != 0) {
        WriteRotationMatrixZ(&rotation, angleDepth);
        MTX_Concat43(&rotation, matrix, matrix);
    }
    if (angleVertical != 0) {
        WriteRotationMatrixY(&rotation, angleVertical);
        MTX_Concat43(&rotation, matrix, matrix);
    }
    if (angleHorizontal != 0) {
        WriteRotationMatrixX(&rotation, angleHorizontal);
        MTX_Concat43(&rotation, matrix, matrix);
    }
}

void ConcatRotationsYXZ(MtxFx43 *matrix, s16 angleHorizontal, s16 angleVertical, s16 angleDepth) {
    MtxFx43 rotation;

    if (angleVertical != 0) {
        WriteRotationMatrixY(&rotation, angleVertical);
        MTX_Concat43(&rotation, matrix, matrix);
    }
    if (angleHorizontal != 0) {
        WriteRotationMatrixX(&rotation, angleHorizontal);
        MTX_Concat43(&rotation, matrix, matrix);
    }
    if (angleDepth != 0) {
        WriteRotationMatrixZ(&rotation, angleDepth);
        MTX_Concat43(&rotation, matrix, matrix);
    }
}

void ConcatRotationMatrixX(MtxFx43 *a, s16 b) {
    MtxFx43 c;

    WriteRotationMatrixX(&c, b);
    MTX_Concat43(&c, a, a);
}

void ConcatRotationMatrixY(MtxFx43 *a, s16 b) {
    MtxFx43 c;

    WriteRotationMatrixY(&c, b);
    MTX_Concat43(&c, a, a);
}

void ConcatRotationMatrixZ(MtxFx43 *a, s16 b) {
    MtxFx43 c;

    WriteRotationMatrixZ(&c, b);
    MTX_Concat43(&c, a, a);
}

void WriteTranslationMatrix(MtxFx43 *a, s32 b, s32 c, s32 d) {
    a->mRows[0].x = 0x1000;
    a->mRows[0].y = 0;
    a->mRows[0].z = 0;
    a->mRows[1].x = 0;
    a->mRows[1].y = 0x1000;
    a->mRows[1].z = 0;
    a->mRows[2].x = 0;
    a->mRows[2].y = 0;
    a->mRows[2].z = 0x1000;
    a->mRows[3].x = b;
    a->mRows[3].y = c;
    a->mRows[3].z = d;
}

void WriteRotationsYXZ(MtxFx43 *a, s16 b, s16 c, s16 d) {
    MtxFx43 e;

    if (c != 0) {
        WriteRotationMatrixY(a, c);
    } else {
        *a = gNoRotationMatrix;
    }
    if (b != 0) {
        WriteRotationMatrixX(&e, b);
        MTX_Concat43(&e, a, a);
    }
    if (d != 0) {
        WriteRotationMatrixZ(&e, d);
        MTX_Concat43(&e, a, a);
    }
}

void WriteRotationMatrixX(MtxFx43 *matrix, s16 angle) {
    s32 tableIndex = (u16) angle >> 4;

    MTX_RotX43_(matrix, FX_SinCosTable_[tableIndex * 2], FX_SinCosTable_[tableIndex * 2 + 1]);
}

void WriteRotationMatrixY(MtxFx43 *a, s16 b) {
    s32 c = (u16) b >> 4;

    MTX_RotY43_(a, FX_SinCosTable_[c * 2], FX_SinCosTable_[c * 2 + 1]);
}

void WriteRotationMatrixZ(MtxFx43 *a, s16 b) {
    s32 c = (u16) b >> 4;

    MTX_RotZ43_(a, FX_SinCosTable_[c * 2], FX_SinCosTable_[c * 2 + 1]);
}

void NopInitDisplay(void) {}

u16 GetInputDown(void) {
    s32 a;

    if (((s32) (*HW_BUTTON_XY_BUF & PAD_DETECT_FOLD_MASK)) >> 15 != 0) {
        return 0;
    }
    a = (u16) (((reg_PAD_KEYINPUT | *HW_BUTTON_XY_BUF) ^ 0x2fff) & 0x2fff);
    if ((a & 0x30) == 0x30) {
        a &= ~0x30;
    }
    if ((a & 0xc0) == 0xc0) {
        a &= ~0xc0;
    }
    return a;
}

void InitTouch(void) {
    TPCalibrateParam a;

    TP_Init();
    if (TP_GetUserInfo(&a)) {
        TP_SetCalibrateParam(&a);
    }
    TP_RequestAutoSamplingStartAsync(0, 4, (TPData *) gTouchHistory, 9);
    TP_WaitBusy(2);
    if (TP_CheckError(2)) {
        HaltWithRegisters();
    }
}

void ComputeTouch(Unk02044444 *a) {
    Unk02044444 b[4];
    s32 d;
    s32 e;
    s32 f;
    u32 g;

    if (((s32) (*HW_BUTTON_XY_BUF & PAD_DETECT_FOLD_MASK)) >> 15 != 0) {
        *(Unk02044444A *) a = *(Unk02044444A *) &gTouchFoldDefaultSample;
        return;
    }
    g = TP_GetLatestIndexInAuto();
    e = 0;
    for (d = 0; d < 4; d++) {
        f = g - 4 + d;
        if (f < 0) {
            f += 9;
        }
        if (((Unk02044444A *) gTouchHistory)[f].mUnk_00[2] != 0) {
            e = 1;
        }
        const Unk02044444 *history = gTouchHistory;
        if (history[f].mUnk_06 != 0) {
            b[d].mUnk_04 = 0;
        } else {
            b[d].mUnk_00 = gTouchHistory[f].mUnk_00;
            b[d].mUnk_02 = gTouchHistory[f].mUnk_02;
            b[d].mUnk_04 = gTouchHistory[f].mUnk_04;
            b[d].mUnk_06 = gTouchHistory[f].mUnk_06;
        }
    }
    if (b[3].mUnk_04 != 0 && b[2].mUnk_04 != 0 && b[1].mUnk_04 != 0) {
        TP_GetCalibratedPoint((TPData *) &gTouch, (TPData *) &b[2]);
    } else if (b[0].mUnk_04 != 0 && b[1].mUnk_04 != 0 && b[2].mUnk_04 != 0) {
        TP_GetCalibratedPoint((TPData *) &gTouch, (TPData *) &b[1]);
    } else if (e == 0) {
        gTouch.mUnk_04 = 0;
        gTouch.mUnk_00 = 255;
        gTouch.mUnk_02 = 255;
        gTouch.mUnk_06 = 0;
    }
    *(Unk02044444A *) a = *(Unk02044444A *) &gTouch;
}

ReferenceCountedFile *SetFileIdGlobal(ReferenceCountedFile *a) {
    gUnreadLastFileId = a->mId;
    return a;
}

void InitReferenceCountedFile(ReferenceCountedFile *a, u16 b) {
    a->mData = 0;
    a->mReferenceCount = 0;
    a->mUnk_03 = 0;
    a->mId = b;
}

void *StoreIdAndLoadFileData(ReferenceCountedFile *a) {
    gUnreadLastFileId = a->mId;
    if (gFileLoadCallback == 0) {
        return 0;
    }
    a->mData = (NNSG3dResFileHeader *) gFileLoadCallback(a->mId);
    return a->mData;
}

void StoreIdAndFreeFileData(ReferenceCountedFile *a) {
    gUnreadLastFileId = a->mId;
    FreeToCurrentHeap(a->mData);
    a->mData = 0;
}

void *AcquireFileReference(ReferenceCountedFile *a) {
    gUnreadLastFileId = a->mId;
    if (a->mReferenceCount == 0) {
        if (StoreIdAndLoadFileData(a) == 0) {
            return 0;
        }
    }
    if (a->mReferenceCount >= 255) {
        return 0;
    }
    a->mReferenceCount++;
    return a->mData;
}

void ReleaseFileReference(ReferenceCountedFile *a) {
    gUnreadLastFileId = a->mId;
    if (a->mReferenceCount == 0) {
        return;
    }
    a->mReferenceCount--;
    if (a->mReferenceCount != 0) {
        return;
    }
    StoreIdAndFreeFileData(a);
}

void *(*gFileLoadCallback)(u32);
u32 gUnreadLastFileId;
Unk02044444 gTouch;
Unk02044444 gTouchHistory[9];
extern const MtxFx43 gNoRotationMatrix = {{{{0x1000, 0, 0}, {0, 0x1000, 0}, {0, 0, 0x1000}, {0, 0, 0}}}};
