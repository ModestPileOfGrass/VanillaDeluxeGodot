#include "main/sub_oam_entries.h"
#include "main/view_bounds_checks.h"
#include "main/file_slot.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "types.h"
#include "main/display_and_geometry_init.h"
#include "animation_blend_and_joint_calc.h"
#include "fixed_vector_math_3.h"
#include "fixed12.h"
#include "main/plane_vector.h"

BOOL AddSubOamEntriesWithScale(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, u32 flags, u8 addend,
                               u8 listRecordIndex, PlaneVector *scaleRecord, u16 angle, RotationCenter *center,
                               u8 stopBits) {
    MtxFx22 scaleMatrix;
    s32 absElement0;
    u16 flipBitsShifted;
    MTX_Identity22_(&scaleMatrix);
    if (scaleRecord != NULL) {
        scaleMatrix.mElements[0] = FX_Div(scaleMatrix.mElements[0], scaleRecord->mX);
        scaleMatrix.mElements[3] = FX_Div(scaleMatrix.mElements[3], scaleRecord->mY);
    }
    if (flags & 4 || scaleMatrix.mElements[0] == 0x1000 && scaleMatrix.mElements[3] == 0x1000 && angle == 0) {
        return AddSubOamEntriesUnscaled(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex, stopBits);
    }
    flipBitsShifted = (flags & 3) << 12;
    if ((entries->mUnk_02 ^ flipBitsShifted) & 0x1000) {
        scaleMatrix.mElements[0] = -scaleMatrix.mElements[0];
    }
    if ((entries->mUnk_02 ^ flipBitsShifted) & 0x2000) {
        scaleMatrix.mElements[3] = -scaleMatrix.mElements[3];
    }
    absElement0 = scaleMatrix.mElements[0];
    if (absElement0 < 0) {
        absElement0 = -absElement0;
    }
    if (absElement0 < 0x1000 ||
        (scaleMatrix.mElements[3] < 0 ? -scaleMatrix.mElements[3] : scaleMatrix.mElements[3]) < 0x1000 || angle != 0) {
        CopyableRotationCenter centerPoint;
        centerPoint.mCenterX = 0;
        centerPoint.mCenterY = 0;
        if (center != NULL) {
            centerPoint.mCenterX = center->mCenterX;
            centerPoint.mCenterY = center->mCenterY;
        }
        CopyableRotationCenter rotationCenter = centerPoint;
        return AddSubOamEntriesWithScaleAndAngle(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex,
                                                 scaleMatrix.mElements, angle, &rotationCenter, stopBits);
    } else {
        return AddSubOamEntriesWithMatrix(entries, anchorColumn, anchorRow, flags, addend, listRecordIndex,
                                          scaleMatrix.mElements, stopBits);
    }
}

BOOL AddSubOamEntriesUnscaled(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 flags, u8 addend,
                              u8 listRecordIndex, u8 stopBits) {
    OamSourceEntry newEntry;
    u32 flipBitsShifted;
    u32 columnFlipBit;
    u32 rowFlipBit;
    u8 flagBitsShifted;
    u8 flagBitsHigh;
    s32 y;
    u32 sizeTableIndex;
    s32 x;
    s16 signExtendedColumn;
    flipBitsShifted = (flags & 3) << 28;
    columnFlipBit = flags & 1;
    rowFlipBit = flags & 2;
    flagBitsShifted = (flags & 0x30) >> 4;
    flagBitsHigh = (flags & 0xc0) >> 6;

    do {
        if (gSubRemainingEntryCount == 0) {
            return FALSE;
        }
        if ((u8) entries->mUnk_06 != 1) {
            sizeTableIndex = entries->mSizeIndex + (entries->mShapeIndex << 2);
            signExtendedColumn = entries->mX;
            if (signExtendedColumn & 0x100) {
                signExtendedColumn = signExtendedColumn | 0xfe00;
            }
            if (columnFlipBit != 0) {
                x = anchorColumn - signExtendedColumn - gEntrySizes[sizeTableIndex].mWidth;
            } else {
                x = anchorColumn + signExtendedColumn;
            }
            if (x >= -gEntrySizes[sizeTableIndex].mWidth && x < 256) {
                if (rowFlipBit != 0) {
                    y = anchorRow - entries->mYSigned - gEntrySizes[sizeTableIndex].mHeight;
                } else {
                    y = anchorRow + entries->mYSigned;
                }
                if (y >= -gEntrySizes[sizeTableIndex].mHeight && y < 192) {
                    newEntry.mUnk_00 = entries->mUnk_00 & 0xc000fc00;
                    newEntry.mTileBits = entries->mTileBits & ~TILE_BITS_PALETTE_MASK;
                    newEntry.mX = x;
                    newEntry.mY = y;
                    newEntry.mUnk_00 |= (entries->mUnk_00 & 0x30000000) ^ flipBitsShifted;
                    newEntry.mAddendField = addend + entries->mAddendField;
                    newEntry.mFlagBits4To5 = flagBitsShifted;
                    newEntry.mFlagBits6To7 = flagBitsHigh;
                    if (flags & 8) {
                        newEntry.mUnk_06 = gSubEntryLists[listRecordIndex].mUnk_02;
                        gSubEntryPool[gSubSecondNextIndex] = newEntry;
                        gSubEntryLists[listRecordIndex].mUnk_02 = gSubSecondNextIndex;
                        gSubEntryLists[listRecordIndex].mUnk_06++;
                        gSubSecondNextIndex--;
                    } else {
                        newEntry.mUnk_06 = gSubEntryLists[listRecordIndex].mFirstListHead;
                        gSubEntryPool[gSubFirstNextIndex] = newEntry;
                        gSubEntryLists[listRecordIndex].mFirstListHead = gSubFirstNextIndex;
                        gSubEntryLists[listRecordIndex].mEntryCount++;
                        gSubFirstNextIndex++;
                    }
                    gSubRemainingEntryCount--;
                }
            }
        }
        if (entries->mUnk_06 & 0x8000) {
            break;
        }
        if (stopBits & 1) {
            break;
        }
        entries++;
    } while (1);
    return TRUE;
}

BOOL AddSubOamEntriesWithMatrix(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, u32 flags, u8 addend,
                                u8 listRecordIndex, s32 *matrix, u8 stopBits) {
    OamSourceEntry newEntry;
    s32 inverseScaleRow;
    s32 x;
    s32 signExtendedColumn;
    u8 flagBitsShifted;
    s32 width;
    s32 inverseScaleColumn;
    s32 height;
    OamMatrixRecord *matrixRecords;
    u16 matrixIndex;
    BoundsRect matrixBounds[2];
    u32 sizeTableIndex;
    s32 y;

    if (gSubMatrixRecordCount >= 128) {
        return FALSE;
    }
    flagBitsShifted = (s32) (flags & 0x30) >> 4;
    CopyBoundsRect((BoundsRect *) matrix, matrixBounds);
    inverseScaleRow = FX_Div(0x1000, matrix[3]);
    if (inverseScaleRow < 0) {
        inverseScaleRow = -inverseScaleRow;
    }
    inverseScaleColumn = FX_Div(0x1000, matrix[0]);
    if (inverseScaleColumn < 0) {
        inverseScaleColumn = -inverseScaleColumn;
    }
    matrixIndex = gSubMatrixRecordCount / 4;
    matrixRecords = &gSubOamRecords[gSubMatrixRecordCount];
    matrixRecords[0].mMatrixValue = matrixBounds[0].mOffsetX >> 4;
    matrixRecords[1].mMatrixValue = matrixBounds[0].mOffsetY >> 4;
    matrixRecords[2].mMatrixValue = matrixBounds[0].mHalfWidth >> 4;
    matrixRecords[3].mMatrixValue = matrixBounds[0].mHalfHeight >> 4;
    gSubMatrixRecordCount += 4;

    do {
        if (gSubRemainingEntryCount == 0) {
            return FALSE;
        }
        if ((u8) entries->mUnk_06 != 1) {
            sizeTableIndex = entries->mSizeIndex + (entries->mShapeIndex << 2);
            width = gEntrySizes[sizeTableIndex].mWidth;
            height = gEntrySizes[sizeTableIndex].mHeight;
            signExtendedColumn = entries->mX;
            if (signExtendedColumn & 0x100) {
                signExtendedColumn = (s16) (signExtendedColumn | 0xfe00);
            }
            if (flags & 1) {
                x = anchorColumn -
                    (s32) ((((s64) inverseScaleColumn * (signExtendedColumn + width / 2)) + 0x800) >> 12) - width / 2;
            } else {
                x = anchorColumn +
                    (s32) ((((s64) inverseScaleColumn * (signExtendedColumn + width / 2)) + 0x800) >> 12) - width / 2;
            }
            if (x >= -width && x < 256) {
                if (flags & 2) {
                    y = anchorRow - (s32) ((((s64) inverseScaleRow * (entries->mYSigned + height / 2)) + 0x800) >> 12) -
                        height / 2;
                } else {
                    y = anchorRow + (s32) ((((s64) inverseScaleRow * (entries->mYSigned + height / 2)) + 0x800) >> 12) -
                        height / 2;
                }
                if (y >= -height && y < 192) {
                    newEntry.mUnk_00 = (entries->mUnk_00 & 0xc000fc00) | 0x100;
                    newEntry.mTileBits = entries->mTileBits & ~TILE_BITS_PALETTE_MASK;
                    newEntry.mX = x;
                    newEntry.mY = y;
                    newEntry.mMatrixIndex = matrixIndex;
                    newEntry.mAddendField = addend + entries->mAddendField;
                    newEntry.mFlagBits4To5 = flagBitsShifted;
                    if (flags & 8) {
                        newEntry.mUnk_06 = gSubEntryLists[listRecordIndex].mUnk_02;
                        gSubEntryPool[gSubSecondNextIndex] = newEntry;
                        gSubEntryLists[listRecordIndex].mUnk_02 = gSubSecondNextIndex;
                        gSubEntryLists[listRecordIndex].mUnk_06++;
                        gSubSecondNextIndex--;
                    } else {
                        newEntry.mUnk_06 = gSubEntryLists[listRecordIndex].mFirstListHead;
                        gSubEntryPool[gSubFirstNextIndex] = newEntry;
                        gSubEntryLists[listRecordIndex].mFirstListHead = gSubFirstNextIndex;
                        gSubEntryLists[listRecordIndex].mEntryCount++;
                        gSubFirstNextIndex++;
                    }
                    gSubRemainingEntryCount--;
                }
            }
        }
        if (entries->mUnk_06 & 0x8000) {
            break;
        }
        if (stopBits & 1) {
            break;
        }
        entries++;
    } while (1);
    return TRUE;
}

BOOL AddSubOamEntriesWithScaleAndAngle(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, u32 flags, u8 addend,
                                       u8 listRecordIndex, s32 *matrix, u16 angle, RotationCenter *center,
                                       u8 stopBits) {
    s16 signExtendedColumn;
    s32 inverseScaleRow;
    s32 x;
    u8 flagBitsShifted;
    OamSourceEntry newEntry;
    u16 matrixIndex;
    s32 width;
    s32 height;
    s32 cosTimesScaleColumn;
    s32 y;
    OamMatrixRecord *matrixRecords;
    s32 sine;
    s32 inverseScaleColumn;
    s32 sinTimesScaleColumn;
    s32 negSinTimesScaleRow;
    s32 cosine;
    u32 sizeTableIndex;
    s32 cosTimesScaleRow;
    CopyableRotationCenter rotationCenterCopies[3];
    if (gSubMatrixRecordCount >= 128) {
        return FALSE;
    }
    sine = FX_SinIdx(angle);
    cosine = FX_CosIdx(angle);
    flagBitsShifted = (s32) (flags & 0x30) >> 4;
    cosTimesScaleColumn = (((s64) cosine * matrix[0]) + 0x800) >> 12;
    sinTimesScaleColumn = (((s64) sine * matrix[0]) + 0x800) >> 12;
    negSinTimesScaleRow = (((s64) -sine * matrix[3]) + 0x800) >> 12;
    cosTimesScaleRow = (((s64) cosine * matrix[3]) + 0x800) >> 12;
    inverseScaleRow = FX_Div(0x1000, matrix[3]);
    if (inverseScaleRow < 0) {
        inverseScaleRow = -inverseScaleRow;
    }
    inverseScaleColumn = FX_Div(0x1000, matrix[0]);
    if (inverseScaleColumn < 0) {
        inverseScaleColumn = -inverseScaleColumn;
    }
    matrixIndex = gSubMatrixRecordCount / 4;
    matrixRecords = &gSubOamRecords[gSubMatrixRecordCount];
    matrixRecords[0].mMatrixValue = cosTimesScaleColumn >> 4;
    matrixRecords[1].mMatrixValue = sinTimesScaleColumn >> 4;
    matrixRecords[2].mMatrixValue = negSinTimesScaleRow >> 4;
    matrixRecords[3].mMatrixValue = cosTimesScaleRow >> 4;
    gSubMatrixRecordCount += 4;

    do {
        if (gSubRemainingEntryCount == 0) {
            return FALSE;
        }
        if ((u8) entries->mUnk_06 != 1) {
            sizeTableIndex = entries->mSizeIndex + (entries->mShapeIndex << 2);
            width = gEntrySizes[sizeTableIndex].mWidth;
            height = gEntrySizes[sizeTableIndex].mHeight;
            signExtendedColumn = entries->mX;
            if (signExtendedColumn & 0x100) {
                signExtendedColumn = signExtendedColumn | 0xfe00;
            }
            if (flags & 1) {
                s32 halfW = width / 2;
                x = -MUL_FIXED12_ROUNDED(inverseScaleColumn, signExtendedColumn + halfW);
            } else {
                s32 halfW = width / 2;
                x = (((s64) inverseScaleColumn * (signExtendedColumn + halfW)) + 0x800) >> 12;
            }
            if (flags & 2) {
                s32 halfV4 = height / 2;
                y = -MUL_FIXED12_ROUNDED(inverseScaleRow, entries->mYSigned + halfV4);
            } else {
                s32 halfV4 = height / 2;
                y = (((s64) inverseScaleRow * (entries->mYSigned + halfV4)) + 0x800) >> 12;
            }
            if (angle != 0) {
                s32 centerColumn = center->mCenterX;
                s32 centerRow = center->mCenterY;
                x -= centerColumn;
                y -= centerRow;
                s32 yTimesV5 = ComputeFixed12Product(y, cosine);
                s32 xTimesV5 = ComputeFixed12Product(x, cosine);
                s32 yTimesV1 = ComputeFixed12Product(y, sine);
                s32 xTimesV1 = ComputeFixed12Product(x, sine);
                x = xTimesV5 - yTimesV1;
                y = xTimesV1 + yTimesV5;
                x += centerColumn;
                y += centerRow;
            }
            x -= width;
            y -= height;
            x += anchorColumn;
            y += anchorRow;
            if (x >= -width * 2 && x < 256 && y >= -height * 2 && y < 192) {
                newEntry.mUnk_00 = (entries->mUnk_00 & 0xc000fc00) | 0x300;
                newEntry.mTileBits = entries->mTileBits & ~TILE_BITS_PALETTE_MASK;
                newEntry.mX = x;
                newEntry.mY = y;
                newEntry.mMatrixIndex = matrixIndex;
                newEntry.mAddendField = addend + entries->mAddendField;
                newEntry.mFlagBits4To5 = flagBitsShifted;
                if (flags & 8) {
                    newEntry.mUnk_06 = gSubEntryLists[listRecordIndex].mUnk_02;
                    gSubEntryPool[gSubSecondNextIndex] = newEntry;
                    gSubEntryLists[listRecordIndex].mUnk_02 = gSubSecondNextIndex;
                    gSubEntryLists[listRecordIndex].mUnk_06++;
                    gSubSecondNextIndex--;
                } else {
                    newEntry.mUnk_06 = gSubEntryLists[listRecordIndex].mFirstListHead;
                    gSubEntryPool[gSubFirstNextIndex] = newEntry;
                    gSubEntryLists[listRecordIndex].mFirstListHead = gSubFirstNextIndex;
                    gSubEntryLists[listRecordIndex].mEntryCount++;
                    gSubFirstNextIndex++;
                }
                gSubRemainingEntryCount--;
            }
        }
        if (entries->mUnk_06 & 0x8000) {
            break;
        }
        if (stopBits & 1) {
            break;
        }
        entries++;
    } while (1);
    return TRUE;
}
