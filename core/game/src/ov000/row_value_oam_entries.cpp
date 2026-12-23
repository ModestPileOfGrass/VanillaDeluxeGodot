#include "ov000/row_value_oam_entries.h"
#include "types.h"
#include "ov054/row_entries_at_entry_pos.h"

OamSourceEntry *gRowPairOamEntries[2] = {gRowPairOamEntry0, gRowPairOamEntry1};
OamSourceEntry *gSecondRowValueOamEntries[2] = {gSecondRowValueOamEntry0, gSecondRowValueOamEntry1};
s32 gSecondRowPairPosIndices[2] = {0x10, 0x11};
s32 gFirstRowPairPosIndices[2] = {0xe, 0xf};
s32 gSecondRowValuePosIndices[2] = {0x8, 0x7};
OamSourceEntry *gSecondRowValuePairOamEntries[2] = {gSecondRowValuePairOamEntry0, gSecondRowValuePairOamEntry1};
s32 gFirstRowValuePosIndices[3] = {0x5, 0x3, 0x4};
OamSourceEntry *gFirstRowValueOamEntries[3] = {gFirstRowValueOamEntry0, gFirstRowValueOamEntry1,
                                               gFirstRowValueOamEntry2};
s32 gSecondRowValuePairPosIndices[5][2] = {{0xa, 0xb}, {0xc, 0xd}, {0, 0}, {0, 0}, {0, 0}};
