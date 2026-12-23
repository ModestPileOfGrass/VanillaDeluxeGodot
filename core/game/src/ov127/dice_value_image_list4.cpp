#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_value_image_list4.h"

OamSourceEntry *gValueImageList4[3] = {gValueImage4Entry0, gValueImage4Entry1, gValueImage4Entry2};
OamSourceEntry gValueImage4Entry1[2] = {{0x41f800f8, 0x10c2}, {0x81f040f8, 0xffff2122}};
OamSourceEntry gValueImage4Entry0[2] = {{0x41f800f8, 0x10c2}, {0x81f040f8, 0xffff0122}};
OamSourceEntry gValueImage4Entry2[2] = {{0x41f800f8, 0x10c2}, {0x81f040f8, 0xffff1122}};
