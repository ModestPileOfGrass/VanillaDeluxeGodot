#include "main/main_oam_entries.h"
#include "main/view_bounds_checks.h"
#include "main/plane_vector.h"
#include "types.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/common.h"
#include "autoload_3/end_fade_hook.h"
#include "main/connection_callback_queue.h"
#include "main/archive_slots.h"
#include "vram_load_2d_graphics.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "animation_blend_and_joint_calc.h"
#include "fixed_vector_math_3.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "fixed12.h"

// PORT: wide picture (core/platform/sys_wide.cpp). Both are 0 except while it is drawn.
extern "C" s32 wide_cull_left, wide_cull_right;
extern "C" void wide_level_sprites(int begin);
#define WIDE_LEFT (((s64) wide_cull_left * gInverseZoomX) >> 24)
#define WIDE_RIGHT (((s64) wide_cull_right * gInverseZoomX) >> 24)

u8 gMatrixFlipBits[4] = {0, 1, 2, 3};

void ResetOamBuffers(void) {
    u32 firstFillWord;
    u32 secondFillWord;
    firstFillWord = gOamFillWords[0];
    secondFillWord = gOamFillWords[1];
    FillWordPairs(firstFillWord, secondFillWord, gMainOamRecords, 0x400);
    FillWordPairs(firstFillWord, secondFillWord, gMainEntryPool, 0x400);
    FillWordPairs(firstFillWord, secondFillWord, gSubOamRecords, 0x400);
    FillWordPairs(firstFillWord, secondFillWord, gSubEntryPool, 0x400);
    MIi_CpuClearFast(0, gMainEntryLists, 0x40);
    MIi_CpuClearFast(0, gSubEntryLists, 0x40);
    gMainRemainingEntryCount = 0x80;
    gMainFirstNextIndex = 0;
    gMainSecondNextIndex = 0x7f;
    gMainPrevMatrixRecordCount = gMainMatrixRecordCount;
    gMainMatrixRecordCount = 16;
    gSubRemainingEntryCount = 0x80;
    gSubFirstNextIndex = 0;
    gSubSecondNextIndex = 0x7f;
    gSubMatrixRecordCount = 0;
}

void RefreshZoomAndFourMatrices(void) {
    BoundsRect boundsRect;
    s32 recordIndex;
    s32 i;
    BoundsRect *slotBounds;

    gInverseZoomX = FX_Div(0x1000, gZoom[gCurrentSlot]);
    gInverseZoomY = FX_Div(0x1000, gZoom[gCurrentSlot]);
    slotBounds = &gSlotZoomBoundsRect[gCurrentSlot];
    u8 *flipBitsPtr = gMatrixFlipBits;
    for (i = recordIndex = 0; i < 4; i++) {
        CopyBoundsRect(slotBounds, &boundsRect);
        if (*flipBitsPtr & 1) {
            boundsRect.mOffsetX = -boundsRect.mOffsetX;
        }
        if (*flipBitsPtr & 2) {
            boundsRect.mHalfHeight = -boundsRect.mHalfHeight;
        }
        OamMatrixRecord *matrixRecords = &gMainOamRecords[recordIndex];
        matrixRecords[0].mMatrixValue = boundsRect.mOffsetX >> 4;
        matrixRecords[1].mMatrixValue = boundsRect.mOffsetY >> 4;
        matrixRecords[2].mMatrixValue = boundsRect.mHalfWidth >> 4;
        matrixRecords[3].mMatrixValue = boundsRect.mHalfHeight >> 4;
        recordIndex += 4;
        s32 recip = FX_Div(0x1000, boundsRect.mOffsetX);
        if (recip < 0) {
            recip = -recip;
        }
        gMatrixInverseScales[i].mX = recip;
        recip = FX_Div(0x1000, boundsRect.mHalfHeight);
        if (recip < 0) {
            recip = -recip;
        }
        gMatrixInverseScales[i].mY = recip;
        flipBitsPtr++;
    }
}

void BuildAndUploadOam(void) {
    unsigned long listIndex;
    u32 entryIndex;
    s32 groupStart;
    u32 sourceIndex;
    s32 destIndex;
    s32 entryCount;
    groupStart = 0;
    for (listIndex = 0; listIndex < 8; listIndex++) {
        entryCount = gMainEntryLists[listIndex].mEntryCount;
        destIndex = groupStart + entryCount - 1;
        sourceIndex = gMainEntryLists[listIndex].mFirstListHead;
        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            gMainOamRecords[destIndex].mPositionAndFlags = gMainEntryPool[sourceIndex].mUnk_00;
            gMainOamRecords[destIndex].mTileBits = gMainEntryPool[sourceIndex].mTileBits;
            sourceIndex = gMainEntryPool[sourceIndex].mUnk_06;
            destIndex--;
        }
        groupStart += entryCount;
        destIndex = groupStart;
        sourceIndex = gMainEntryLists[listIndex].mUnk_02;
        entryCount = gMainEntryLists[listIndex].mUnk_06;
        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            gMainOamRecords[destIndex].mPositionAndFlags = gMainEntryPool[sourceIndex].mUnk_00;
            gMainOamRecords[destIndex].mTileBits = gMainEntryPool[sourceIndex].mTileBits;
            sourceIndex = gMainEntryPool[sourceIndex].mUnk_06;
            destIndex++;
        }
        groupStart += entryCount;
    }
    groupStart = 0;
    for (listIndex = 0; listIndex < 8; listIndex++) {
        entryCount = gSubEntryLists[listIndex].mEntryCount;
        destIndex = groupStart + entryCount - 1;
        sourceIndex = gSubEntryLists[listIndex].mFirstListHead;
        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            gSubOamRecords[destIndex].mPositionAndFlags = gSubEntryPool[sourceIndex].mUnk_00;
            gSubOamRecords[destIndex].mTileBits = gSubEntryPool[sourceIndex].mTileBits;
            sourceIndex = gSubEntryPool[sourceIndex].mUnk_06;
            destIndex--;
        }
        groupStart += entryCount;
        destIndex = groupStart;
        sourceIndex = gSubEntryLists[listIndex].mUnk_02;
        entryCount = gSubEntryLists[listIndex].mUnk_06;
        for (entryIndex = 0; entryIndex < entryCount; entryIndex++) {
            gSubOamRecords[destIndex].mPositionAndFlags = gSubEntryPool[sourceIndex].mUnk_00;
            gSubOamRecords[destIndex].mTileBits = gSubEntryPool[sourceIndex].mTileBits;
            sourceIndex = gSubEntryPool[sourceIndex].mUnk_06;
            destIndex++;
        }
        groupStart += entryCount;
    }
    FlushCacheRangeOrAll(gMainOamRecords, 0x400);
    GX_LoadOAM(gMainOamRecords, 0, 0x400);
    FlushCacheRangeOrAll(gSubOamRecords, 0x400);
    GXS_LoadOAM(gSubOamRecords, 0, 0x400);
}

u16 gSubRemainingEntryCount;
u16 gMainFirstNextIndex;
u16 gMainRemainingEntryCount;
u16 gMainSecondNextIndex;
u16 gSubFirstNextIndex;
u16 gSubSecondNextIndex;
s32 gInverseZoomX;
u32 gMainPrevMatrixRecordCount;
u32 gSavedObjVramLoadOffset;
s32 gSubMatrixRecordCount;
s32 gInverseZoomY;
u32 gObjVramLoadOffset;
s32 gMainMatrixRecordCount;
PlaneVector gMatrixInverseScales[4];
OamSourceEntry gSubEntryLists[8];
OamSourceEntry gMainEntryLists[8] __attribute__((aligned(32)));
OamMatrixRecord gMainOamRecords[128];
OamMatrixRecord gSubOamRecords[128];
OamSourceEntry gSubEntryPool[128];
OamSourceEntry gMainEntryPool[128];

BOOL AddMainOamEntriesWithScale(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                                u8 listRecordIndex, PlaneVector *scale, u16 angle, RotationCenter *rotationCenter,
                                u8 optionBits) {
    MtxFx22 matrix;
    s32 absElementX;
    u16 flipBits;
    wide_level_sprites(0);  // PORT
    MTX_Identity22_(&matrix);
    if (scale != NULL) {
        matrix.mElements[0] = FX_Div(matrix.mElements[0], scale->mX);
        matrix.mElements[3] = FX_Div(matrix.mElements[3], scale->mY);
    }
    if (flags & 4 || matrix.mElements[0] == 0x1000 && matrix.mElements[3] == 0x1000 && angle == 0) {
        return AddMainOamEntriesUnscaled(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex, optionBits);
    }
    flipBits = (flags & 3) << 12;
    if ((entries->mUnk_02 ^ flipBits) & 0x1000) {
        matrix.mElements[0] = -matrix.mElements[0];
    }
    if ((entries->mUnk_02 ^ flipBits) & 0x2000) {
        matrix.mElements[3] = -matrix.mElements[3];
    }
    absElementX = matrix.mElements[0];
    if (absElementX < 0) {
        absElementX = -absElementX;
    }
    if (absElementX < 0x1000 || (matrix.mElements[3] < 0 ? -matrix.mElements[3] : matrix.mElements[3]) < 0x1000 ||
        angle != 0) {
        CopyableRotationCenter pivot;
        pivot.mCenterX = 0;
        pivot.mCenterY = 0;
        if (rotationCenter != NULL) {
            pivot.mCenterX = rotationCenter->mCenterX;
            pivot.mCenterY = rotationCenter->mCenterY;
        }
        CopyableRotationCenter pivotCopy = pivot;
        return AddMainOamEntriesRotatedScaled(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex,
                                              matrix.mElements, -1, angle, &pivotCopy, optionBits);
    } else {
        return AddMainOamEntriesWithMatrix(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex,
                                           matrix.mElements, -1, optionBits);
    }
}
void AddMainOamEntriesScrolled(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, u8 flags, u8 addend,
                               u8 listRecordIndex, PlaneVector *scale, u16 angle, RotationCenter *rotationCenter,
                               u8 optionBits) {
    s32 matrix[4];
    s32 absElementX;
    s32 matrixIndex;
    u16 flipBits;
    s32 currentSlot = gCurrentSlot;

    wide_level_sprites(1);  // PORT
    if ((u8) (gTransitionModelSlotBits & (1 << currentSlot))) {
        if ((flags & 0x30) < 0x10) {
            flags &= ~0x30;
            flags |= 0x10;
        }
    }
    anchorRow = -anchorRow;
    anchorColumn -= gCurrentViewLeft;
    anchorRow -= gViewTop[currentSlot];
    if ((optionBits & 2) == 0) {
        anchorColumn &= gWrapMask;
    }
    if (gWrapLevel == 2) {
        if (anchorColumn > (s32) (gWrapMask + -0x7ffff)) {
            anchorColumn -= gWrapMask + 1;
        }
    }
    anchorColumn = (s32) ((((s64) anchorColumn * gInverseZoomX) + 0x800) >> 12) >> 12;
    anchorRow = (s32) ((((s64) anchorRow * gInverseZoomY) + 0x800) >> 12) >> 12;
    CopyBoundsRect(&gSlotZoomBoundsRect[currentSlot], (BoundsRect *) matrix);
    if (scale != NULL) {
        matrix[0] = FX_Div(matrix[0], scale->mX);
        matrix[3] = FX_Div(matrix[3], scale->mY);
    }
    if ((flags & 4) || (matrix[0] == 0x1000 && matrix[3] == 0x1000 && angle == 0)) {
        AddMainOamEntriesUnscaled(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex, optionBits);
        return;
    }
    flipBits = (flags & 3) << 12;
    matrixIndex = 0;
    if ((entries->mUnk_02 ^ flipBits) & 0x1000) {
        matrix[0] = -matrix[0];
        matrixIndex |= 1;
    }
    if ((entries->mUnk_02 ^ flipBits) & 0x2000) {
        matrix[3] = -matrix[3];
        matrixIndex |= 2;
    }
    if (angle != 0 || (scale != NULL && (scale->mX != 0x1000 || scale->mY != 0x1000))) {
        matrixIndex = -1;
    }
    absElementX = matrix[0];
    if (absElementX < 0) {
        absElementX = -absElementX;
    }
    if (absElementX < 0x1000 || (matrix[3] < 0 ? -matrix[3] : matrix[3]) < 0x1000 || angle != 0) {
        CopyableRotationCenter pivot;
        pivot.mCenterX = 0;
        pivot.mCenterY = 0;
        if (rotationCenter != NULL) {
            pivot.mCenterX = rotationCenter->mCenterX;
            pivot.mCenterY = rotationCenter->mCenterY;
        }
        CopyableRotationCenter pivotCopy = pivot;
        AddMainOamEntriesRotatedScaled(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex, matrix,
                                       matrixIndex, angle, &pivotCopy, optionBits);
    } else {
        AddMainOamEntriesWithMatrix(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex, matrix,
                                    matrixIndex, optionBits);
    }
}

BOOL AddMainOamEntriesUnscaled(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                               u8 listRecordIndex, u8 optionBits) {
    OamSourceEntry entry;
    u32 flipBits;
    u32 flipX;
    u32 flipY;
    u8 flagsBits4To5;
    u8 flagsBits6To7;
    s32 y;
    u32 sizeIndex;
    s32 x;
    s16 entryX;
    flipBits = (flags & 3) << 28;
    flipX = flags & 1;
    flipY = flags & 2;
    flagsBits4To5 = (flags & 0x30) >> 4;
    flagsBits6To7 = (flags & 0xc0) >> 6;

    do {
        if (gMainRemainingEntryCount == 0) {
            return FALSE;
        }
        if ((u8) entries->mUnk_06 != 1) {
            sizeIndex = entries->mSizeIndex + (entries->mShapeIndex << 2);
            entryX = entries->mX;
            if (entryX & 0x100) {
                entryX = entryX | 0xfe00;
            }
            if (flipX != 0) {
                x = anchorColumn - entryX - gEntrySizes[sizeIndex].mWidth;
            } else {
                x = anchorColumn + entryX;
            }
            if (x >= -gEntrySizes[sizeIndex].mWidth - WIDE_LEFT && x < 256 + WIDE_RIGHT) {  // PORT
                if (flipY != 0) {
                    y = anchorRow - entries->mYSigned - gEntrySizes[sizeIndex].mHeight;
                } else {
                    y = anchorRow + entries->mYSigned;
                }
                if (y >= -gEntrySizes[sizeIndex].mHeight && y < 192) {
                    entry.mUnk_00 = entries->mUnk_00 & 0xc000fc00;
                    entry.mTileBits = entries->mTileBits & ~TILE_BITS_PALETTE_MASK;
                    entry.mX = x;
                    entry.mY = y;
                    entry.mUnk_00 |= (entries->mUnk_00 & 0x30000000) ^ flipBits;
                    entry.mAddendField = addend + entries->mAddendField;
                    entry.mFlagBits4To5 = flagsBits4To5;
                    entry.mFlagBits6To7 = flagsBits6To7;
                    if (flags & 8) {
                        entry.mUnk_06 = gMainEntryLists[listRecordIndex].mUnk_02;
                        gMainEntryPool[gMainSecondNextIndex] = entry;
                        gMainEntryLists[listRecordIndex].mUnk_02 = gMainSecondNextIndex;
                        gMainEntryLists[listRecordIndex].mUnk_06++;
                        gMainSecondNextIndex--;
                    } else {
                        entry.mUnk_06 = gMainEntryLists[listRecordIndex].mFirstListHead;
                        gMainEntryPool[gMainFirstNextIndex] = entry;
                        gMainEntryLists[listRecordIndex].mFirstListHead = gMainFirstNextIndex;
                        gMainEntryLists[listRecordIndex].mEntryCount++;
                        gMainFirstNextIndex++;
                    }
                    gMainRemainingEntryCount--;
                }
            }
        }
        if (entries->mUnk_06 & 0x8000) {
            break;
        }
        if (optionBits & 1) {
            break;
        }
        entries++;
    } while (1);
    return TRUE;
}

BOOL AddMainOamEntriesWithMatrix(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                                 u8 listRecordIndex, s32 *matrixValues, s32 matrixIndex, u8 optionBits) {
    s32 x;
    u32 sizeIndex;
    s32 entryWidth;
    s16 entryX;
    OamSourceEntry entry;
    s32 entryHeight;
    OamMatrixRecord *matrixRecords;
    s32 y;
    u8 flagsBits4To5;
    u8 flagsBits6To7;
    u16 matrixSlot;
    flagsBits4To5 = (flags & 0x30) >> 4;
    flagsBits6To7 = (flags & 0xc0) >> 6;
    PlaneVector inverseScale;
    s32 matrixCopy[4];
    if (matrixIndex < 0) {
        if (gMainMatrixRecordCount >= 128) {
            return FALSE;
        }
        CopyBoundsRect((BoundsRect *) matrixValues, (BoundsRect *) matrixCopy);
        matrixSlot = gMainMatrixRecordCount / 4;
        matrixRecords = &gMainOamRecords[gMainMatrixRecordCount];
        matrixRecords[0].mMatrixValue = matrixCopy[0] >> 4;
        matrixRecords[1].mMatrixValue = matrixCopy[1] >> 4;
        matrixRecords[2].mMatrixValue = matrixCopy[2] >> 4;
        matrixRecords[3].mMatrixValue = matrixCopy[3] >> 4;
        gMainMatrixRecordCount += 4;
        s32 recip = FX_Div(0x1000, matrixValues[0]);
        inverseScale.mX = recip < 0 ? -recip : recip;
        recip = FX_Div(0x1000, matrixValues[3]);
        inverseScale.mY = recip < 0 ? -recip : recip;
    } else {
        inverseScale = gMatrixInverseScales[matrixIndex];
        matrixSlot = matrixIndex;
    }

    do {
        if (gMainRemainingEntryCount == 0) {
            return FALSE;
        }
        if ((u8) entries->mUnk_06 != 1) {
            sizeIndex = entries->mSizeIndex + (entries->mShapeIndex << 2);
            entryWidth = gEntrySizes[sizeIndex].mWidth;
            entryHeight = gEntrySizes[sizeIndex].mHeight;
            entryX = entries->mX;
            if (entryX & 0x100) {
                entryX = entryX | 0xfe00;
            }
            if (flags & 1) {
                s32 halfWidth = entryWidth / 2;
                x = anchorColumn - (s32) ((((s64) inverseScale.mX * (entryX + halfWidth)) + 0x800) >> 12) - halfWidth;
            } else {
                s32 halfWidth = entryWidth / 2;
                x = anchorColumn + (s32) ((((s64) inverseScale.mX * (entryX + halfWidth)) + 0x800) >> 12) - halfWidth;
            }
            if (x >= -entryWidth - WIDE_LEFT && x < 256 + WIDE_RIGHT) {  // PORT
                if (flags & 2) {
                    s32 halfHeight = entryHeight / 2;
                    y = anchorRow - (s32) ((((s64) inverseScale.mY * (entries->mYSigned + halfHeight)) + 0x800) >> 12) -
                        halfHeight;
                } else {
                    s32 halfHeight = entryHeight / 2;
                    y = anchorRow + (s32) ((((s64) inverseScale.mY * (entries->mYSigned + halfHeight)) + 0x800) >> 12) -
                        halfHeight;
                }
                if (y >= -entryHeight && y < 192) {
                    entry.mUnk_00 = (entries->mUnk_00 & 0xc000fc00) | 0x100;
                    entry.mTileBits = entries->mTileBits & ~TILE_BITS_PALETTE_MASK;
                    entry.mX = x;
                    entry.mY = y;
                    entry.mMatrixIndex = matrixSlot;
                    entry.mAddendField = addend + entries->mAddendField;
                    entry.mFlagBits4To5 = flagsBits4To5;
                    entry.mFlagBits6To7 = flagsBits6To7;
                    if (flags & 8) {
                        entry.mUnk_06 = gMainEntryLists[listRecordIndex].mUnk_02;
                        gMainEntryPool[gMainSecondNextIndex] = entry;
                        gMainEntryLists[listRecordIndex].mUnk_02 = gMainSecondNextIndex;
                        gMainEntryLists[listRecordIndex].mUnk_06++;
                        gMainSecondNextIndex--;
                    } else {
                        entry.mUnk_06 = gMainEntryLists[listRecordIndex].mFirstListHead;
                        gMainEntryPool[gMainFirstNextIndex] = entry;
                        gMainEntryLists[listRecordIndex].mFirstListHead = gMainFirstNextIndex;
                        gMainEntryLists[listRecordIndex].mEntryCount++;
                        gMainFirstNextIndex++;
                    }
                    gMainRemainingEntryCount--;
                }
            }
        }
        if (entries->mUnk_06 & 0x8000) {
            break;
        }
        if (optionBits & 1) {
            break;
        }
        entries++;
    } while (1);
    return TRUE;
}

const u32 gOamFillWords[2] = {704, 0};
const EntrySize gEntrySizes[12] = {{8, 8},   {16, 16}, {32, 32}, {64, 64}, {16, 8},  {32, 8},
                                   {32, 16}, {64, 32}, {8, 16},  {8, 32},  {16, 32}, {32, 64}};

BOOL AddMainOamEntriesRotatedScaled(OamSourceEntry *sourceEntry, s32 offsetX, s32 offsetY, s32 flags, u8 addend,
                                    u8 listRecordIndex, s32 *scale, s32 matrixIndex, s32 angle,
                                    RotationCenter *rotationCenter, u8 singleEntryBits) {
    s32 x;
    u8 k;
    u32 sizeTableIndex;
    s32 sine;
    u8 entryMBits;
    s32 y;
    s32 cosine;
    OamSourceEntry outputEntry;
    s32 width;
    s16 entryX;
    u16 entryMatrixIndex;
    s32 height;
    k = (flags & 0x30) >> 4;
    entryMBits = (flags & 0xc0) >> 6;
    PlaneVector inverseScale;
    sine = FX_SinIdx(angle);
    cosine = FX_CosIdx(angle);
    if (matrixIndex < 0) {
        if (gMainMatrixRecordCount >= 128) {
            return FALSE;
        }
        s32 scaledValues[4];
        scaledValues[0] = (((s64) cosine * scale[0]) + 0x800) >> 12;
        scaledValues[1] = (((s64) sine * scale[0]) + 0x800) >> 12;
        scaledValues[2] = (((s64) -sine * scale[3]) + 0x800) >> 12;
        scaledValues[3] = (((s64) cosine * scale[3]) + 0x800) >> 12;
        entryMatrixIndex = gMainMatrixRecordCount / 4;
        OamMatrixRecord *matrixRecords = &gMainOamRecords[gMainMatrixRecordCount];
        matrixRecords[0].mMatrixValue = scaledValues[0] >> 4;
        matrixRecords[1].mMatrixValue = scaledValues[1] >> 4;
        matrixRecords[2].mMatrixValue = scaledValues[2] >> 4;
        matrixRecords[3].mMatrixValue = scaledValues[3] >> 4;
        gMainMatrixRecordCount += 4;
        s32 reciprocal = FX_Div(0x1000, scale[0]);
        inverseScale.mX = reciprocal < 0 ? -reciprocal : reciprocal;
        reciprocal = FX_Div(0x1000, scale[3]);
        inverseScale.mY = reciprocal < 0 ? -reciprocal : reciprocal;
    } else {
        entryMatrixIndex = matrixIndex;
        inverseScale = gMatrixInverseScales[matrixIndex];
    }

    do {
        if (gMainRemainingEntryCount == 0) {
            return FALSE;
        }
        if ((u8) sourceEntry->mUnk_06 != 1) {
            sizeTableIndex = sourceEntry->mSizeIndex + (sourceEntry->mShapeIndex << 2);
            width = gEntrySizes[sizeTableIndex].mWidth;
            height = gEntrySizes[sizeTableIndex].mHeight;
            entryX = sourceEntry->mX;
            if (entryX & 0x100) {
                entryX = entryX | 0xfe00;
            }
            if (flags & 1) {
                s32 halfW = width / 2;
                x = -MUL_FIXED12_ROUNDED(inverseScale.mX, entryX + halfW);
            } else {
                s32 halfW = width / 2;
                x = (((s64) inverseScale.mX * (entryX + halfW)) + 0x800) >> 12;
            }
            if (flags & 2) {
                s32 halfV4 = height / 2;
                y = -MUL_FIXED12_ROUNDED(inverseScale.mY, sourceEntry->mYSigned + halfV4);
            } else {
                s32 halfV4 = height / 2;
                y = (((s64) inverseScale.mY * (sourceEntry->mYSigned + halfV4)) + 0x800) >> 12;
            }
            if (angle != 0) {
                s16 centerX = rotationCenter->mCenterX;
                s16 centerY = rotationCenter->mCenterY;
                x -= centerX;
                y -= centerY;
                s32 yTimesCosine = ComputeFixed12Product(y, cosine);
                s32 xTimesSine = ComputeFixed12Product(x, sine);
                s32 xTimesCosine = ComputeFixed12Product(x, cosine);
                s32 yTimesSine = ComputeFixed12Product(y, sine);
                x = xTimesCosine - yTimesSine;
                x += centerX;
                y = xTimesSine + yTimesCosine;
                y += centerY;
            }
            x -= width;
            x += offsetX;
            y -= height;
            y += offsetY;
            if (x >= -width * 2 - WIDE_LEFT && x < 256 + WIDE_RIGHT && y >= -height * 2 && y < 192) {
                outputEntry.mUnk_00 = (sourceEntry->mUnk_00 & 0xc000fc00) | 0x300;
                outputEntry.mTileBits = sourceEntry->mTileBits & ~TILE_BITS_PALETTE_MASK;
                outputEntry.mX = x;
                outputEntry.mY = y;
                outputEntry.mMatrixIndex = entryMatrixIndex;
                outputEntry.mAddendField = addend + sourceEntry->mAddendField;
                outputEntry.mFlagBits4To5 = k;
                outputEntry.mFlagBits6To7 = entryMBits;
                if (flags & 8) {
                    outputEntry.mUnk_06 = gMainEntryLists[listRecordIndex].mUnk_02;
                    gMainEntryPool[gMainSecondNextIndex] = outputEntry;
                    gMainEntryLists[listRecordIndex].mUnk_02 = gMainSecondNextIndex;
                    gMainEntryLists[listRecordIndex].mUnk_06++;
                    gMainSecondNextIndex--;
                } else {
                    outputEntry.mUnk_06 = gMainEntryLists[listRecordIndex].mFirstListHead;
                    gMainEntryPool[gMainFirstNextIndex] = outputEntry;
                    gMainEntryLists[listRecordIndex].mFirstListHead = gMainFirstNextIndex;
                    gMainEntryLists[listRecordIndex].mEntryCount++;
                    gMainFirstNextIndex++;
                }
                gMainRemainingEntryCount--;
            }
        }
        if (sourceEntry->mUnk_06 & 0x8000) {
            break;
        }
        if (singleEntryBits & 1) {
            break;
        }
        sourceEntry++;
    } while (1);
    return TRUE;
}
