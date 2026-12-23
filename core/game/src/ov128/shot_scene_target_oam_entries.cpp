#include "main/sub_oam_entries.h"
#include "ov128/shot_scene_target_oam_entries.h"

OamSourceEntry gTargetEntriesForImageIndex0[3] = {{0x41f04008, 0x3168}, {0x81f040f0, 0x1108}, {0x41f04000, 0xffff1148}};
OamSourceEntry *gTargetOamEntriesByImage[2] = {gTargetEntriesForImageIndex0, gTargetEntriesForImageIndex1};
OamSourceEntry gTargetEntriesForImageIndex1[1] = {{0x41f04008, 0xffff3188}};
