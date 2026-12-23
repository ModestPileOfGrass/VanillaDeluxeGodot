#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_value_image_list2.h"

OamSourceEntry *gValueImageList2[3] = {gValueImageList2Entries0, gValueImageList2Entries1, gValueImageList2Entries2};
OamSourceEntry gValueImageList2Entries1[2] = {{0x41f800f8, 0x10c0}, {0x81f040f8, 0xffff2122}};
OamSourceEntry gValueImageList2Entries0[2] = {{0x41f800f8, 0x10c0}, {0x81f040f8, 0xffff0122}};
OamSourceEntry gValueImageList2Entries2[2] = {{0x41f800f8, 0x10c0}, {0x81f040f8, 0xffff1122}};
