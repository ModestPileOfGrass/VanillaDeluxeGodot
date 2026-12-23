#include "ov054/slide_in_oam_source_entries.h"

OamSourceEntry *gSlideInOamSourceEntryList = gSlideInOamSourceEntries;
OamSourceEntry gSlideInOamSourceEntries[4] = {
    {0xc19040f0, 0}, {0xc1d040f0, 8}, {0xc01040f0, 0x10}, {0x805000f0, 0xffff0018}};
