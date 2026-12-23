#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/drop_bin_actor_image_clear_entries.h"

OamSourceEntry *gDropBinClearEntryTable[1] = {gDropBinClearEntryTable0};
OamSourceEntry gDropBinClearEntryTable0[1] = {{0x81f000f0, 0xffff4180}};
OamSourceEntry gDropBinActorImage13Entries[1] = {{0xc1e040fc, 0xffff1109}};
OamSourceEntry gDropBinActorImage14Entries[1] = {{0xc1df40fc, 0xffff1109}};
OamSourceEntry gDropBinActorImage12Entries[2] = {{0x1e040f0, 0x1111}, {0xc1e040f8, 0xffff1100}};
OamSourceEntry gDropBinActorImage2Entries[6] = {{0x41fa00f3, 0x1096}, {0x400a0007, 0x115a}, {0x41f1000a, 0x115c},
                                                {0x800300e9, 0x4},    {0x81f700f5, 0x1080}, {0x40120004, 0xffff10d4}};
OamSourceEntry gDropBinActorImage10Entries[6] = {{0x81f400e5, 0x10},   {0x4001000c, 0x11da}, {0x41ec0008, 0x11d8},
                                                 {0x81f100f7, 0x108c}, {0x81df40fc, 0x10dc}, {0x800a4000, 0xffff111c}};
OamSourceEntry gDropBinActorImage8Entries[6] = {{0x81f000e5, 0x10},   {0x4001000c, 0x115a}, {0x41ef000c, 0x1158},
                                                {0x81f000f7, 0x101c}, {0x81e780f9, 0x1090}, {0x800880f9, 0xffff1092}};
OamSourceEntry gDropBinActorImage9Entries[6] = {{0x81f000e4, 0x14},   {0x4001000c, 0x115a}, {0x41ef000c, 0x1158},
                                                {0x81f000f7, 0x101c}, {0x81e780f8, 0x1090}, {0x800880f8, 0xffff1092}};
OamSourceEntry gDropBinActorImage3Entries[6] = {{0x800000ed, 0x4},    {0x400d000b, 0x119e}, {0x81ea400a, 0x119a},
                                                {0x41f500fa, 0x10d6}, {0x81f900f8, 0x1084}, {0x40150001, 0xffff10d4}};
OamSourceEntry gDropBinActorImage11Entries[6] = {{0x800740fe, 0x1118}, {0x81f700e4, 0x18},   {0x41ff000c, 0x11de},
                                                 {0x41ea0006, 0x11dc}, {0x81f200f5, 0x108c}, {0x81df40f5, 0xffff1114}};
OamSourceEntry gDropBinActorImage5Entries[6] = {{0x41f300fe, 0x10d6}, {0x81f300e8, 0x8},    {0x400d000b, 0x119e},
                                                {0x81ea400a, 0x119a}, {0x81f900f8, 0x1084}, {0x800880e3, 0xffff109a}};
OamSourceEntry gDropBinActorImage6Entries[6] = {{0x41f400fe, 0x10d6}, {0x81f300e8, 0x8},    {0x800980e3, 0x109a},
                                                {0x400d000b, 0x119e}, {0x81ea400a, 0x119a}, {0x81f900f8, 0xffff1084}};
OamSourceEntry gDropBinActorImage4Entries[6] = {{0x81fc00ee, 0x4},    {0x400d000b, 0x119e}, {0x81ea400a, 0x119a},
                                                {0x41f500fc, 0x10d6}, {0x81f900f8, 0x1084}, {0x800f80e5, 0xffff1098}};
OamSourceEntry gDropBinActorImage1Entries[6] = {{0x4007000b, 0x115a}, {0x41f1000a, 0x115c}, {0x41f500fa, 0x1094},
                                                {0x800200ec, 0x4},    {0x81f500f7, 0x1080}, {0x400b0005, 0xffff10d4}};
OamSourceEntry gDropBinActorImage7Entries[6] = {{0x81f300e3, 0xc},    {0x4009000a, 0x115e}, {0x41f2000a, 0x115c},
                                                {0x81f600f7, 0x101c}, {0x800a40f3, 0x109c}, {0x81eb80f9, 0xffff1090}};
OamSourceEntry gDropBinActorImage0Entries[6] = {{0x4001000c, 0x115a}, {0x81f000e6, 0x0},    {0x41ef000c, 0x1158},
                                                {0x81f000f8, 0x101c}, {0x81e780fa, 0x1090}, {0x800880fa, 0xffff1092}};
OamSourceEntry *gDropBinActorImageEntries[15] = {
    gDropBinActorImage0Entries,  gDropBinActorImage1Entries,  gDropBinActorImage2Entries,  gDropBinActorImage3Entries,
    gDropBinActorImage4Entries,  gDropBinActorImage5Entries,  gDropBinActorImage6Entries,  gDropBinActorImage7Entries,
    gDropBinActorImage8Entries,  gDropBinActorImage9Entries,  gDropBinActorImage10Entries, gDropBinActorImage11Entries,
    gDropBinActorImage12Entries, gDropBinActorImage13Entries, gDropBinActorImage14Entries};
