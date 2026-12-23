#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/flyer_entries_for_index.h"

OamSourceEntry gFlyerEntriesForIndex0[1] = {{0x81f000f0, 0xffff1090}};
OamSourceEntry gFlyerEntriesForIndex1[1] = {{0x91f000f0, 0xffff1090}};
OamSourceEntry gFlyerEntriesForIndex2[1] = {{0x81f000f0, 0xffff1054}};
OamSourceEntry gFlyerEntriesForIndex3[1] = {{0x91f000f0, 0xffff1054}};
OamSourceEntry gFlyerEntriesForIndex4[1] = {{0x81f040f8, 0xffff10d4}};
OamSourceEntry gChainHeadMoveShrinkEntries[1] = {{0xc1f080e8, 0xffff010e}};
OamSourceEntry gChainHeadReactionShrinkEntries[1] = {{0xc1f080e8, 0xffff1112}};
ChainHeadShrinkEntries gChainHeadShrinkEntries = {gChainHeadMoveShrinkEntries, gChainHeadReactionShrinkEntries};
OamSourceEntry *gFlyerEntriesByIndex[5] = {gFlyerEntriesForIndex0, gFlyerEntriesForIndex1, gFlyerEntriesForIndex2,
                                           gFlyerEntriesForIndex3, gFlyerEntriesForIndex4};
