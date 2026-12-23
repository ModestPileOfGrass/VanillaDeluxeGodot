#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_value_image_list0.h"

OamSourceEntry *gValueImageList0[3] = {gValueImageList0Image0Entries, gValueImageList0Image1Entries,
                                       gValueImageList0Image2Entries};
OamSourceEntry gValueImageList0Image1Entries[2] = {{0x41f800f8, 0x11d6}, {0x81f040f8, 0xffff2122}};
OamSourceEntry gValueImageList0Image0Entries[2] = {{0x41f800f8, 0x11d6}, {0x81f040f8, 0xffff0122}};
OamSourceEntry gValueImageList0Image2Entries[2] = {{0x41f800f8, 0x11d6}, {0x81f040f8, 0xffff1122}};
