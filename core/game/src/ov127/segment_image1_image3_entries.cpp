#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/segment_image1_image3_entries.h"

OamSourceEntry *gSegmentImage1EntriesPointer = gSegmentImage1Entries;
OamSourceEntry gSegmentImage3Entries1[1] = {{0xc1f080e0, 0xffff4014}};
OamSourceEntry gSegmentImage3Entries2[1] = {{0xc1f080e0, 0xffff5014}};
OamSourceEntry gSegmentImage1Entries[1] = {{0xc1f080e0, 0xffff0100}};
OamSourceEntry gSegmentImage3Entries[1] = {{0xc1f080e0, 0xffff0014}};
OamSourceEntry *gSegmentImage3EntryTable[3] = {gSegmentImage3Entries, gSegmentImage3Entries1, gSegmentImage3Entries2};
