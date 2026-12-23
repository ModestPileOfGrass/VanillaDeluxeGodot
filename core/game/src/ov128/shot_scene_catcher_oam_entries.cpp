#include "main/sub_oam_entries.h"
#include "ov128/shot_scene_catcher_oam_entries.h"

OamSourceEntry gCatcherOamEntries[4] = {
    {0x91d84000, 0x1090}, {0x81d84010, 0x10d0}, {0x80080000, 0x1090}, {0xc1e040ee, 0xffff3098}};
OamSourceEntry *gCatcherOamEntry = gCatcherOamEntries;
