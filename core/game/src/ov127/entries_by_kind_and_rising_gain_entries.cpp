#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/entries_by_kind_and_rising_gain_entries.h"

OamSourceEntry gEntryOfKind1[1] = {{0x81f000f0, 0xffff5088}};
OamSourceEntry gEntryOfKind0[1] = {{0x81f000f0, 0xffff4084}};
OamSourceEntry gEntryOfKind3[1] = {{0x81f000f0, 0xffff7080}};
OamSourceEntry gEntryOfKind2[1] = {{0x81f000f0, 0xffff608c}};
OamSourceEntry *gEntriesByKind[4] = {gEntryOfKind0, gEntryOfKind1, gEntryOfKind2, gEntryOfKind3};
OamSourceEntry gRisingGainPressedSecondEntries[2] = {{0x81e74000, 0x45}, {0x40070000, 0xffff0049}};
OamSourceEntry gRisingGainRiseSecondEntries[2] = {{0x81ec4000, 0x40}, {0xc8000, 0xffff0044}};
OamSourceEntry gRisingGainPressedFirstEntries[2] = {{0x81e840f0, 0x5}, {0x400800f0, 0xffff0009}};
OamSourceEntry gRisingGainRiseFirstEntries[2] = {{0x81ec40f0, 0x0}, {0xc80f0, 0xffff0004}};
RisingGainEntries gRisingGainEntries = {gRisingGainRiseFirstEntries, gRisingGainRiseSecondEntries,
                                        gRisingGainPressedFirstEntries, gRisingGainPressedSecondEntries};
