#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/fall_outs_remaining_entries.h"

OamSourceEntry *gFallOutsRemainingEntries = gFallOutsRemainingEntriesArray;
OamSourceEntry gFallOutsRemainingEntriesArray[4] = {
    {0x41f100f4, 0x2049}, {0x180f4, 0x204b}, {0x1f14004, 0x2046}, {0x10004, 0xffff2048}};
