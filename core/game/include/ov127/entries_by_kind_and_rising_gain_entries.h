#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct OamSourceEntry;
typedef struct RisingGainEntries {
    /* 00 */ OamSourceEntry *mRiseFirstEntries;
    /* 04 */ OamSourceEntry *mRiseSecondEntries;
    /* 08 */ OamSourceEntry *mPressedFirstEntries;
    /* 0c */ OamSourceEntry *mPressedSecondEntries;
} RisingGainEntries;

extern OamSourceEntry gEntryOfKind3[];
extern OamSourceEntry gEntryOfKind2[];
extern OamSourceEntry gEntryOfKind1[];
extern OamSourceEntry gEntryOfKind0[];
extern OamSourceEntry *gEntriesByKind[];
extern OamSourceEntry gRisingGainPressedFirstEntries[];
extern OamSourceEntry gRisingGainPressedSecondEntries[];
extern OamSourceEntry gRisingGainRiseSecondEntries[];
extern OamSourceEntry gRisingGainRiseFirstEntries[];
extern RisingGainEntries gRisingGainEntries;
