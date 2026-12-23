#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

typedef struct CellZeroEntries {
    /* 00 */ OamSourceEntry *mStillEntries;
    /* 04 */ OamSourceEntry *mSecondFrameEntries;
    /* 08 */ OamSourceEntry *mThirdFrameEntries;
} CellZeroEntries;

extern OamSourceEntry gCellZeroStillEntries[];
extern OamSourceEntry gCellZeroThirdFrameEntries[];
extern CellZeroEntries gCellZeroEntries;
extern OamSourceEntry gCellZeroSecondFrameEntries[];
