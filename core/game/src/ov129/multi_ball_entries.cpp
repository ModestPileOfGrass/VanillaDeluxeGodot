#include "main/sub_oam_entries.h"
#include "ov129/multi_ball_entries.h"
#include "ov129/common.h"

OamSourceEntry gMultiBall0Entries[1] = {{0x41f800f0, 0xffff2018}};
OamSourceEntry gMultiBall1Entries[1] = {{0x41f800f0, 0xffff0018}};
OamSourceEntry gMultiBall2Entries[1] = {{0x41f800f0, 0xffff6018}};
OamSourceEntry gMultiBall3Entries[1] = {{0x41f800f0, 0xffff3018}};
OamSourceEntry *gMultiBallEntryLists[4] = {gMultiBall0Entries, gMultiBall1Entries, gMultiBall2Entries,
                                           gMultiBall3Entries};
