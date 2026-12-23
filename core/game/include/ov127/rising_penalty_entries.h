#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct OamSourceEntry;
typedef struct RisingPenaltyEntries {
    /* 00 */ OamSourceEntry *mRiseFirstEntries;
    /* 04 */ OamSourceEntry *mRiseSecondEntries;
    /* 08 */ OamSourceEntry *mRiseThirdEntries;
    /* 0c */ OamSourceEntry *mRiseFourthEntries;
    /* 10 */ OamSourceEntry *mPressedFirstEntries;
    /* 14 */ OamSourceEntry *mPressedSecondEntries;
    /* 18 */ OamSourceEntry *mPressedThirdEntries;
    /* 1c */ OamSourceEntry *mPressedFourthEntries;
} RisingPenaltyEntries;

extern OamSourceEntry gRisingPenaltyPressedFourthEntries[];
extern OamSourceEntry gRisingPenaltyPressedThirdEntries[];
extern OamSourceEntry gRisingPenaltyPressedSecondEntries[];
extern OamSourceEntry gRisingPenaltyPressedFirstEntries[];
extern OamSourceEntry gRisingPenaltyRiseFourthEntries[];
extern OamSourceEntry gRisingPenaltyRiseThirdEntries[];
extern OamSourceEntry gRisingPenaltyRiseSecondEntries[];
extern OamSourceEntry gRisingPenaltyRiseFirstEntries[];
extern RisingPenaltyEntries gRisingPenaltyEntries;
