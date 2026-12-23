#include "ov000/sub_screen.h"
#include "ov052/sub_screen_panel_box_oam_entries.h"
#include "ov054/world_and_node_kind_decimal_digit_oam_entries.h"

u32 gDecimalPlaceValues[7] = {0x989680, 0xf4240, 0x186a0, 0x2710, 0x3e8, 0x64, 0xa};
OamSourceEntry *gBoxContentEntries[12] = {gBoxContentPower0Entries, &gBoxContentPower1Entry, &gBoxContentPower2Entry,
                                          &gBoxContentPower3Entry,  &gBoxContentPower4Entry, &gBoxContentPower5Entry,
                                          gBoxContentEntry6,        gBoxContentEntry7,       gBoxContentEntry8,
                                          gBoxContentEntry9,        gBoxContentEntry10,      gBoxContentEntry11};
u32 gBoxContentEntryIndices[12] = {0xf, 0xf, 0xf, 0xf, 0xf, 0xf, 0x9, 0x4, 0x5, 0x6, 0x8, 0x7};
OamSourceEntry *gWorldAndNodeKindEntries[24] = {
    gWorldAndNodeKindSharedEntries, gWorldAndNodeKind1Entries,      gWorldAndNodeKind2Entries,
    gWorldAndNodeKind3Entries,      gWorldAndNodeKind4Entries,      gWorldAndNodeKind5Entries,
    gWorldAndNodeKind6Entries,      gWorldAndNodeKind7Entries,      gWorldAndNodeKind8Entries,
    gWorldAndNodeKind9Entries,      gWorldAndNodeKind10Entries,     gWorldAndNodeKind11Entries,
    gWorldAndNodeKind12Entries,     gWorldAndNodeKind13Entries,     gWorldAndNodeKind14Entries,
    gWorldAndNodeKind15Entries,     gWorldAndNodeKind16Entries,     gWorldAndNodeKindSharedEntries,
    gWorldAndNodeKindSharedEntries, gWorldAndNodeKindSharedEntries, gWorldAndNodeKindSharedEntries,
    gWorldAndNodeKind21Entries,     gWorldAndNodeKind22Entries,     gWorldAndNodeKindSharedEntries};
