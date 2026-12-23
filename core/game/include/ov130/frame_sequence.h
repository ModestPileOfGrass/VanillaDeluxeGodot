#pragma once

#include "types.h"
#include "main/screen_oam.h"
#include "overlay_rom_loader.h"

struct OamSourceEntry;
struct NNSG3dResFileHeader;

struct NNSG3dResMdl;

struct NNSG3dResTex;

s32 FindOrAddMatrix(OamRecord *records, s32 *usedCountPointer, s32 *matrix);

void AddOamEntriesToSecondList(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow);

void AddOamEntriesToSecondListEx(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                                 s32 lowerField);

OamRecord *AddOamEntryWithScaleAndAngle(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow,
                                        s32 upperField, s32 lowerField, s32 scale, u16 angle);

void AddOamEntryWithMatrix(s32 listIndex, OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                           s32 lowerField, s32 *matrix);

static inline void WriteOamRecordWords(OamRecord *record, s32 column, s32 row, s32 lowerField, u32 entryM,
                                       u32 sourceFlagBit, s32 recordWordBits, u32 flagBits, u32 i, u32 j, s32 k,
                                       s32 matrixIndex) {
    if (recordWordBits == 0x100 || recordWordBits == 0x300) {
        if (entryM == 3) {
            *(u32 *) record =
                recordWordBits |
                (flagBits | (((row & 0xff) | (matrixIndex << 25)) | (entryM << 10) | (sourceFlagBit << 12)) |
                 ((column & 0x1ff) << 16));
        } else {
            *(u32 *) record =
                recordWordBits |
                (flagBits |
                 (((row & 0xff) | ((matrixIndex << 25) | (i << 13))) | (entryM << 10) | (sourceFlagBit << 12)) |
                 ((column & 0x1ff) << 16));
        }
    } else {
        if (entryM == 3) {
            *(u32 *) record = recordWordBits | (flagBits | ((row & 0xff) | (entryM << 10) | (sourceFlagBit << 12)) |
                                                ((column & 0x1ff) << 16));
        } else {
            *(u32 *) record =
                recordWordBits | (flagBits | ((row & 0xff) | (i << 13) | (entryM << 10) | (sourceFlagBit << 12)) |
                                  ((column & 0x1ff) << 16));
        }
    }
    record->mTileBits = j | (lowerField << 10) | (k << 12);
}
