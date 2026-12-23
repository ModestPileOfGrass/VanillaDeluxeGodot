#include "ov009/file_table_slot4_slot5_entries.h"
#include "ov009/file_table_slot4_tables0_entries.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/view_bounds_checks.h"

OamSourceEntry *gFileTableSlot5Tables0[3] = {gFileTableSlot5Tables0Entry0, gFileTableSlot5Tables0Entry1,
                                             gFileTableSlot5Tables0Entry2};
FileTableEntry gFileTableSlot4Table[2] = {{0x7a2, gFileTableSlot4Tables0, 8, 0},
                                          {FILE_TABLE_ENTRY_END_FILE_ID, NULL, 1, 0}};
FileTableEntry gFileTableSlot5Table[2] = {{0x777, gFileTableSlot5Tables0, 3, 0},
                                          {FILE_TABLE_ENTRY_END_FILE_ID, NULL, 1, 0}};
OamSourceEntry gFileTableSlot5Tables0Entry0[6] = {{0xc1c040e8, 0x3000}, {0xc00040e8, 0x3008}, {0x81c04008, 0x3010},
                                                  {0x81e04008, 0x3012}, {0x80004008, 0x3014}, {0x80204008, 0xffff3016}};
OamSourceEntry gFileTableSlot5Tables0Entry1[12] = {
    {0xc18000d8, 0x3018}, {0xc1c000d8, 0x3028}, {0xc00000d8, 0x3038}, {0xc04000d8, 0x3048},
    {0x41804018, 0x3058}, {0x41a04018, 0x3059}, {0x41c04018, 0x305a}, {0x41e04018, 0x305b},
    {0x40004018, 0x305c}, {0x40204018, 0x305d}, {0x40404018, 0x305e}, {0x40604018, 0xffff305f}};
OamSourceEntry gFileTableSlot5Tables0Entry2[18] = {
    {0xc1d340c3, 0x3000}, {0xc01340c3, 0x3008}, {0x81d340e3, 0x3010},    {0x81f340e3, 0x3012}, {0x801340e3, 0x3014},
    {0x803340e3, 0x3016}, {0xc18000e0, 0x3018}, {0xc1c000e0, 0x3028},    {0xc00000e0, 0x3038}, {0xc04000e0, 0x3048},
    {0x41804020, 0x3058}, {0x41a04020, 0x3059}, {0x41c04020, 0x305a},    {0x41e04020, 0x305b}, {0x40004020, 0x305c},
    {0x40204020, 0x305d}, {0x40404020, 0x305e}, {0x40604020, 0xffff305f}};
