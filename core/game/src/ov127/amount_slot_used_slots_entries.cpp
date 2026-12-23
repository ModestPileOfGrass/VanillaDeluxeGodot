#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/amount_slot_used_slots_entries.h"

OamSourceEntry gUsedSlots0Entries[1] = {{0x81f040f8, 0xffff1118}};
OamSourceEntry gUsedSlots1Entries[1] = {{0x81f040f8, 0xffff0118}};
OamSourceEntry *gUsedSlotsEntries[3] = {gUsedSlots0Entries, gUsedSlots1Entries, gUsedSlots2Entries};
OamSourceEntry gUsedSlots2Entries[4] = {
    {0x81e800e8, 0x158}, {0x800880e8, 0x15c}, {0x81e84008, 0x1d8}, {0x40080008, 0xffff01dc}};
