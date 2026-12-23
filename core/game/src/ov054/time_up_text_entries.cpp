#include "ov054/time_up_text_entries.h"

OamSourceEntry *gTimeUpTextEntriesPtr = gTimeUpTextEntries;
OamSourceEntry gTimeUpTextEntries[4] = {
    {0xc19040f0, 0x4000}, {0xc1d040f0, 0x4008}, {0xc01040f0, 0x4010}, {0x805000f0, 0xffff4018}};
