#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/curtain_entries.h"

OamSourceEntry *gCurtainEntriesPointer = gCurtainEntries;
OamSourceEntry gCurtainEntries[4] = {
    {0xc1c000c0, 0x18}, {0xd00000c0, 0x18}, {0xe1c00000, 0x18}, {0xf0000000, 0xffff0018}};
