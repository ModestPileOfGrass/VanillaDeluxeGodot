#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/chain_oam_entries_by_image_index.h"

OamSourceEntry gOamEntryOfImageIndex0[1] = {{0x81f000f0, 0xffff3104}};
OamSourceEntry gOamEntryOfImageIndex1[1] = {{0x41f800f8, 0xffff305e}};
OamSourceEntry gOamEntryOfImageIndex2[1] = {{0x41f800f8, 0xffff301e}};
OamSourceEntry gCloudOamEntryOfImageIndex0[1] = {{0x81f040f8, 0xffff314a}};
OamSourceEntry gCloudOamEntryOfImageIndex1[1] = {{0x81f040f8, 0xffff310a}};
OamSourceEntry *gCloudOamEntriesByImageIndex[2] = {gCloudOamEntryOfImageIndex0, gCloudOamEntryOfImageIndex1};
OamSourceEntry *gOamEntriesByImageIndex[3] = {gOamEntryOfImageIndex0, gOamEntryOfImageIndex1, gOamEntryOfImageIndex2};
