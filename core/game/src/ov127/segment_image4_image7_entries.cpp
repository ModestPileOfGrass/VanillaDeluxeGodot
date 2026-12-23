#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/segment_image4_image7_entries.h"

OamSourceEntry *gSegmentImage4EntriesPointer = gSegmentImage4Entries;
OamSourceEntry gSegmentImage7Entries1[1] = {{0x81f000f0, 0xffff400c}};
OamSourceEntry gSegmentImage7Entries2[1] = {{0x81f000f0, 0xffff500c}};
OamSourceEntry gSegmentImage8Entries[1] = {{0x81f000f0, 0xffff008c}};
OamSourceEntry gSegmentImage8Entries1[1] = {{0x81f000f0, 0xffff408c}};
OamSourceEntry gSegmentImage8Entries2[1] = {{0x81f000f0, 0xffff508c}};
OamSourceEntry gSegmentImageEntryTable6[1] = {{0x81f000f0, 0xffff0010}};
OamSourceEntry gSegmentImage10Entries2[1] = {{0x81f000f0, 0xffff5090}};
OamSourceEntry gSegmentImageEntryTable8[1] = {{0x81f000f0, 0xffff5010}};
OamSourceEntry gSegmentImage10Entries[1] = {{0x81f000f0, 0xffff0090}};
OamSourceEntry gSegmentImage10Entries1[1] = {{0x81f000f0, 0xffff4090}};
OamSourceEntry gSegmentImageEntryTable7[1] = {{0x81f000f0, 0xffff4010}};
OamSourceEntry gSegmentImage4Entries[1] = {{0xc1f080e0, 0xffff1006}};
OamSourceEntry gSegmentImage7Entries[1] = {{0x81f000f0, 0xffff000c}};
OamSourceEntry *gSegmentImageEntryTable[12] = {
    gSegmentImage7Entries,    gSegmentImage7Entries1, gSegmentImage7Entries2,   gSegmentImage8Entries,
    gSegmentImage8Entries1,   gSegmentImage8Entries2, gSegmentImageEntryTable6, gSegmentImageEntryTable7,
    gSegmentImageEntryTable8, gSegmentImage10Entries, gSegmentImage10Entries1,  gSegmentImage10Entries2};
