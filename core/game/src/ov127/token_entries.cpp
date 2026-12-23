#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/token_entries.h"

OamSourceEntry *gTokenEntriesPointer = gTokenEntries;
OamSourceEntry gTokenEntries[1] = {{0x81f000f0, 0xffff4013}};
