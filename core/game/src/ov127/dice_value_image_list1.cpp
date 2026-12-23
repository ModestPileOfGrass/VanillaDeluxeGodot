#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_value_image_list1.h"

OamSourceEntry *gValueImageList1[3] = {gValueImageList1Entries0, gValueImageList1Entries1, gValueImageList1Entries2};
OamSourceEntry gValueImageList1Entries1[2] = {{0x41f800f8, 0x11d4}, {0x81f040f8, 0xffff2122}};
OamSourceEntry gValueImageList1Entries0[2] = {{0x41f800f8, 0x11d4}, {0x81f040f8, 0xffff0122}};
OamSourceEntry gValueImageList1Entries2[2] = {{0x41f800f8, 0x11d4}, {0x81f040f8, 0xffff1122}};
