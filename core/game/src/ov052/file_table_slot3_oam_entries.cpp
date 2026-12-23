#include "ov052/file_table_slot3_oam_entries.h"
#include "main/sub_oam_entries.h"

OamSourceEntry gFileTableSlot3Tables0Entry2[3] = {{0x81d040f8, 8}, {0x81f040f8, 0xa}, {0x801040f8, 0xffff000c}};
OamSourceEntry gFileTableSlot3Tables0Entry0[4] = {
    {0x41f000f0, 0x1000}, {0x80f0, 0x1001}, {0x1f04000, 0x1002}, {0, 0xffff1003}};
OamSourceEntry gFileTableSlot3Tables0Entry1[4] = {
    {0x41f000f0, 0x1004}, {0x80f0, 0x1005}, {0x1f04000, 0x1006}, {0, 0xffff1007}};
OamSourceEntry *gFileTableSlot3Tables0[3] = {gFileTableSlot3Tables0Entry0, gFileTableSlot3Tables0Entry1,
                                             gFileTableSlot3Tables0Entry2};
