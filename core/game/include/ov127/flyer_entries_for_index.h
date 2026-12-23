#pragma once

#include "main/sub_oam_entries.h"

#include "types.h"

struct OamSourceEntry;
typedef struct ChainHeadShrinkEntries {
    /* 00 */ OamSourceEntry *mHeadMoveShrinkEntries;
    /* 04 */ OamSourceEntry *mHeadReactionShrinkEntries;
} ChainHeadShrinkEntries;

extern ChainHeadShrinkEntries gChainHeadShrinkEntries;
extern OamSourceEntry gChainHeadReactionShrinkEntries[];
extern OamSourceEntry gChainHeadMoveShrinkEntries[];
extern OamSourceEntry gFlyerEntriesForIndex4[];
extern OamSourceEntry gFlyerEntriesForIndex3[];
extern OamSourceEntry gFlyerEntriesForIndex2[];
extern OamSourceEntry gFlyerEntriesForIndex1[];
extern OamSourceEntry gFlyerEntriesForIndex0[];
extern OamSourceEntry *gFlyerEntriesByIndex[];
