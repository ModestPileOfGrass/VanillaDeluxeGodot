#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct OamSourceEntry;
typedef struct CellOneEntries {
    /* 00 */ OamSourceEntry *mStillEntries;
    /* 04 */ OamSourceEntry *mSecondFrameEntries;
    /* 08 */ OamSourceEntry *mThirdFrameEntries;
} CellOneEntries;

extern OamSourceEntry gCellOneStillEntries[];
extern OamSourceEntry gCellOneThirdFrameEntries[];
extern CellOneEntries gCellOneEntries;
extern OamSourceEntry gCellOneSecondFrameEntries[];
extern OamSourceEntry gTouchesRemaining3Entries[];
extern OamSourceEntry gTouchesRemaining4Entries[];
extern OamSourceEntry gTouchesRemaining2Entries[];
extern OamSourceEntry gTouchesRemaining0Entries[];
extern OamSourceEntry gTouchesRemaining1Entries[];
extern OamSourceEntry *gTouchesRemainingEntries[];
