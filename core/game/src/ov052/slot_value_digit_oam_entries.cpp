#include "main/view_bounds_checks.h"
#include "ov052/file_table_slot8_oam_entries.h"
#include "ov052/file_table_slot3_oam_entries.h"
#include "ov052/link_round_banner_entries.h"
#include "ov052/drop_in_oam_source_entries.h"
#include "main/sub_oam_entries.h"
#include "ov052/slot_value_digit_oam_entries.h"

FileTableEntry gFileTableSlot8Table[2] = {{0xc00f0798, gFileTableSlot8Tables0, 0x19, 0},
                                          {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
FileTableEntry gFileTableSlot3Table[2] = {{0x78d, gFileTableSlot3Tables0, 3, 0},
                                          {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
OamSourceEntry gDigit7OamEntries[1] = {{0x40000000, 0xffff1007}};
OamSourceEntry gDigit2OamEntries[1] = {{0x40000000, 0xffff1002}};
OamSourceEntry gDigit5OamEntries[1] = {{0x40000000, 0xffff1005}};
OamSourceEntry gDigit9OamEntries[1] = {{0x40000000, 0xffff1009}};
OamSourceEntry gDigit0OamEntries[1] = {{0x40000000, 0xffff1000}};
OamSourceEntry gDigit8OamEntries[1] = {{0x40000000, 0xffff1008}};
OamSourceEntry gDigit6OamEntries[1] = {{0x40000000, 0xffff1006}};
OamSourceEntry gDigit3OamEntries[1] = {{0x40000000, 0xffff1003}};
OamSourceEntry gTransientFixedFrameEntry0[1] = {{0x41f820f8, 0xffff1000}};
OamSourceEntry *gSlotValueFixedPosEntryLists[2] = {gSlotValueFixedPos0Entries, gSlotValueFixedPos1Entries};
OamSourceEntry gDigit4OamEntries[1] = {{0x40000000, 0xffff1004}};
OamSourceEntry gSlotValueBeforeDigit0Entries[1] = {{0x40002000, 0xffff0000}};
OamSourceEntry gSlotValueBeforeDigit1Entries[1] = {{0x40002000, 0xffff0002}};
OamSourceEntry gDigit1OamEntries[1] = {{0x40000000, 0xffff1001}};
OamSourceEntry gPickupCoinEntries[1] = {{0x81f020f0, 0xffff7000}};
OamSourceEntry *gFileTableSlot11Tables3[1] = {gPickupCoinEntries};
OamSourceEntry *gTransientFixedFrameEntryList[1] = {gTransientFixedFrameEntry0};
OamSourceEntry gSlotValueBeforeDigit2Entries[1] = {{0x40002000, 0xffff0004}};
OamSourceEntry *gSlotValueBeforeDigitEntries[3] = {gSlotValueBeforeDigit0Entries, gSlotValueBeforeDigit1Entries,
                                                   gSlotValueBeforeDigit2Entries};
OamSourceEntry *gDigitOamEntries[10] = {gDigit0OamEntries, gDigit1OamEntries, gDigit2OamEntries, gDigit3OamEntries,
                                        gDigit4OamEntries, gDigit5OamEntries, gDigit6OamEntries, gDigit7OamEntries,
                                        gDigit8OamEntries, gDigit9OamEntries};
OamSourceEntry gSlotValueFixedPos0Entries[4] = {
    {0x80004000, 0x1000}, {0x80204000, 0x1002}, {0x80004018, 0x4004}, {0x80204018, 0xffff4006}};
OamSourceEntry gSlotValueFixedPos1Entries[4] = {
    {0x80004000, 0x3008}, {0x80204000, 0x300a}, {0x80004018, 0x4004}, {0x80204018, 0xffff4006}};
FileTableEntry gFileTableSlot14Table[3] = {{0xc5080696, gLinkRoundBannerEntryList, 1, 0},
                                           {0xc5060693, gDropInOamSourceEntryList, 1, 0},
                                           {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
FileTableEntry gFileTableSlot15Table[3] = {{0xc5050691, gLinkRoundBannerEntryList, 1, 0},
                                           {0xc504068f, gDropInOamSourceEntryList, 1, 0},
                                           {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
FileTableEntry gFileTableSlot11Table[6] = {{0xc500068d, gDigitOamEntries, 0xa, 0},
                                           {0xc5070694, gSlotValueFixedPosEntryLists, 2, 0},
                                           {0xc503068c, gSlotValueBeforeDigitEntries, 3, 0},
                                           {0xc51206b8, gFileTableSlot11Tables3, 1, 0},
                                           {0xc50f06aa, gTransientFixedFrameEntryList, 1, 0},
                                           {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
