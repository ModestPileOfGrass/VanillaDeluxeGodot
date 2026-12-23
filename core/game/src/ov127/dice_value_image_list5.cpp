#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_value_image_list5.h"

OamSourceEntry *gValueImageList5[3] = {gValueImage5Entry0, gValueImage5Entry1, gValueImage5Entry2};
OamSourceEntry gValueImage5Entry1[2] = {{0x41f800f7, 0x11d2}, {0x81f000f0, 0xffff2102}};
OamSourceEntry gValueImage5Entry0[2] = {{0x41f800f7, 0x11d2}, {0x81f000f0, 0xffff0102}};
OamSourceEntry gValueImage5Entry2[2] = {{0x41f800f7, 0x11d2}, {0x81f000f0, 0xffff1102}};
