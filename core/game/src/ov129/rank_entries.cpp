#include "main/sub_oam_entries.h"
#include "ov129/rank_entries.h"
#include "ov129/common.h"

OamSourceEntry *gRankEntries[4] = {gRank0Entries, gRank1Entries, gRank2Entries, gRank3Entries};
OamSourceEntry gRank1Entries[3] = {{0x780f8, 0xd24c}, {0x180f8, 0xd24b}, {0x41f000f8, 0xffffd2c4}};
OamSourceEntry gRank2Entries[3] = {{0x780f8, 0xd24c}, {0x180f8, 0xd290}, {0x41f000f8, 0xffffd2c6}};
OamSourceEntry gRank3Entries[3] = {{0x780f8, 0xd291}, {0x180f8, 0xd246}, {0x41f000f8, 0xffffd2c8}};
OamSourceEntry gRank0Entries[3] = {{0x780f8, 0xd246}, {0x180f8, 0xd206}, {0x41f200f8, 0xffffd2c2}};
