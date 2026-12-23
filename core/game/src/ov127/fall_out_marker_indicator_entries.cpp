#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/fall_out_marker_indicator_entries.h"

OamSourceEntry *gIndicatorEntry = gIndicatorEntries;
OamSourceEntry gIndicatorEntries[1] = {{0x41f800f8, 0xffff001e}};
OamSourceEntry *gFallOutMarkerImages[3] = {gFallOutMarkerImage0Entries, gFallOutMarkerImage1Entries,
                                           gFallOutMarkerImage2Entries};
OamSourceEntry gFallOutMarkerImage1Entries[3] = {{0x41f000f8, 0x40}, {0x81b040f8, 0x2}, {0x81d040f8, 0xffff0006}};
OamSourceEntry gFallOutMarkerImage0Entries[3] = {{0x81b040f8, 0x2}, {0x81d040f8, 0x6}, {0x41f000f8, 0xffff0000}};
OamSourceEntry gFallOutMarkerImage2Entries[3] = {{0x41f000f8, 0x44}, {0x81b040f8, 0x2}, {0x81d040f8, 0xffff0006}};
