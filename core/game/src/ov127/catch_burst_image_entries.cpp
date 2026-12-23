#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/catch_burst_image_entries.h"

OamSourceEntry *gCatchBurstImageEntries[4] = {gCatchBurstImage0Entries, gCatchBurstImage1Entries,
                                              gCatchBurstImage2Entries, gCatchBurstImage3Entries};
OamSourceEntry gCatchBurstImage3Entries[5] = {
    {0x1fe00f1, 0x514c}, {0x1eb00e5, 0x514d}, {0x400e1, 0x514e}, {0xc00ea, 0x514d}, {0x1f600df, 0xffff514e}};
OamSourceEntry gCatchBurstImage2Entries[5] = {
    {0x41f900ee, 0x510c}, {0x1ea00e6, 0x514c}, {0x200e1, 0x514d}, {0x400900e5, 0x510c}, {0x31f600e0, 0xffff514d}};
OamSourceEntry gCatchBurstImage1Entries[9] = {{0x41f800f3, 0x510e}, {0x41e800ea, 0x510c}, {0x100e9, 0x514c},
                                              {0x400700ed, 0x510e}, {0x61f300e4, 0x510c}, {0x41f100e7, 0x5110},
                                              {0x180e7, 0x5112},    {0x1f140f7, 0x5150},  {0x100f7, 0xffff5152}};
OamSourceEntry gCatchBurstImage0Entries[11] = {{0x41e900f0, 0x510e}, {0x41f400f4, 0x5110},    {0x480f4, 0x5112},
                                               {0x1f44004, 0x5150},  {0x40004, 0x5152},       {0x41fc00e9, 0x510c},
                                               {0x400100ef, 0x5110}, {0x1180ef, 0x5112},      {0x140ff, 0x5150},
                                               {0x1100ff, 0x5152},   {0x41f200ed, 0xffff510e}};
