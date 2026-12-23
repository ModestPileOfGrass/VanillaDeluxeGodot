#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/burst_entries_by_image_index.h"

OamSourceEntry gBurstEntriesForImageIndex0[1] = {{0x41f800f8, 0xffff11c9}};
OamSourceEntry gBurstEntriesForImageIndex4[2] = {{0x1f800f8, 0x11ef}, {0x1fd0000, 0xffff11ef}};
OamSourceEntry *gBurstEntriesByImageIndex[5] = {gBurstEntriesForImageIndex0, gBurstEntriesForImageIndex1,
                                                gBurstEntriesForImageIndex2, gBurstEntriesForImageIndex3,
                                                gBurstEntriesForImageIndex4};
OamSourceEntry gBurstEntriesForImageIndex3[5] = {
    {0x1f500f7, 0x11ef}, {0x1fc00f1, 0x11ef}, {0x1fa0000, 0x11ef}, {0x200fd, 0x11ef}, {0x200f5, 0xffff11ef}};
OamSourceEntry gBurstEntriesForImageIndex1[5] = {
    {0x41f800ee, 0x110b}, {0x51f000fb, 0x110b}, {0x61fe00fb, 0x110b}, {0x1f500f6, 0x11ee}, {0x100f7, 0xffff11ee}};
OamSourceEntry gBurstEntriesForImageIndex2[9] = {{0x1f400f5, 0x11ee}, {0x1fa0000, 0x11ef}, {0x1fd00f7, 0x11ee},
                                                 {0x10000, 0x11ee},   {0x1f100ff, 0x11ee}, {0x1f90005, 0x11ee},
                                                 {0x200f9, 0x11ee},   {0x1f500fa, 0x11ef}, {0x1fa00f3, 0xffff11ef}};
