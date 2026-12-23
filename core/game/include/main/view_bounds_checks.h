#pragma once

#include "autoload_2/sine_table.h"
#include "types.h"
#include "autoload_2/approach_target_values.h"

struct BoundsRect;

extern u16 gSlotPressedBits[2];

struct OamSourceEntry;

extern BoundsRect gSlotZoomBoundsRect[];

#define FILE_TABLE_ENTRY_END_FILE_ID 0x7a5

struct FileTableEntry {
    /* 00 */ u32 mFileId;
    /* 04 */ OamSourceEntry **mTables;
    /* 08 */ u32 mTableCount;
    /* 0c */ s32 mTileOffset;
};

struct FileTableSlot {
    /* 00 */ FileTableEntry *mTable;
    /* 04 */ s32 mLoaded;
};

extern s32 gCurrentSlot;
extern s32 gViewTop[];
extern s32 gViewLeft[];
extern s32 gViewWidth[];
extern u32 gObjVramLoadOffset;

BOOL IsBoundsOutsideEverySlotView(Vector *position, const BoundsRect *boundsRect, s32 rectId);
BOOL IsBoundsOutsideViewPadded(Vector *position, const BoundsRect *boundsRect, s8 slotIndex, s32 rectId);
u16 GetBg3EntryScreenIndex(s32 tableIndex);
BOOL IsBoundsOutsideViewPaddedWrapped(Vector *position, const BoundsRect *boundsRect, s8 slotIndex, s32 rectId);
void CopyMatrix(s32 *source, s32 *destination);
PlaneVector ComputeRotatedPlaneVector(PlaneVector *planeVector, s16 angle);
PlaneVector ComputeRotatedPair(s32 vectorX, s32 vectorY, s16 angle);
extern "C" void FillWordPairs(u32 a, u32 b, void *c, u32 d);
void WriteDecimalDigitTiles(OamSourceEntry *entries, OamSourceEntry **digitEntries, s32 value, s32 digitCount,
                            u32 flags);
void LoadFileTableEntries(FileTableEntry *table);
void LoadFileTableByIndex(s32 index);
void RefreshTileIndicesForOffset(FileTableEntry *record, s32 newOffset);
void LoadFileTableToObjVram(FileTableEntry *table);
void LoadFileTableToObjVramOnce(s32 index);
void ClearFileTableLoadedFlags(void);
void CopyBoundsRect(BoundsRect *source, BoundsRect *destination);
