#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_value_image_list3.h"

OamSourceEntry *gValueImageList3[3] = {gValueImage3Entry0, gValueImage3Entry1, gValueImage3Entry2};
OamSourceEntry gValueImage3Entry1[2] = {{0x41f800f8, 0x10c4}, {0x81f040f8, 0xffff2122}};
OamSourceEntry gValueImage3Entry0[2] = {{0x41f800f8, 0x10c4}, {0x81f040f8, 0xffff0122}};
OamSourceEntry gValueImage3Entry2[2] = {{0x41f800f8, 0x10c4}, {0x81f040f8, 0xffff1122}};
