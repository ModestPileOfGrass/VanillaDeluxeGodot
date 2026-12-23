#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/drop_image_spinner_entries.h"

OamSourceEntry gDropImageEntry0[1] = {{0x81f000f0, 0xffff3184}};
OamSourceEntry gDropImageEntry1[1] = {{0x81f880f0, 0xffff3188}};
OamSourceEntry gDropImageEntry2[1] = {{0x41fc80f0, 0xffff318a}};
OamSourceEntry gDropImageEntry3[1] = {{0x41fc80f0, 0xffff318b}};
OamSourceEntry gDropImageEntry4[1] = {{0x51fc80f0, 0xffff318a}};
OamSourceEntry gDropImageEntry5[1] = {{0x91f780f0, 0xffff3188}};
OamSourceEntry gSpinnerImageEntry0[1] = {{0x81f000f0, 0xffff2194}};
OamSourceEntry gSpinnerImageEntry1[1] = {{0x81f000f0, 0xffff2190}};
OamSourceEntry *gSpinnerImageEntries[2] = {gSpinnerImageEntry0, gSpinnerImageEntry1};
OamSourceEntry *gDropImageEntries[6] = {gDropImageEntry0, gDropImageEntry1, gDropImageEntry2,
                                        gDropImageEntry3, gDropImageEntry4, gDropImageEntry5};
