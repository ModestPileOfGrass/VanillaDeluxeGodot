#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/pile_target_entries.h"

OamSourceEntry *gPileTargetEntries = gPileTargetEntriesArray;
OamSourceEntry gPileTargetEntriesArray[2] = {{0x500000f8, 0x208e}, {0x41f000f8, 0xffff208e}};
