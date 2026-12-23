#include "main/sub_oam_entries.h"
#include "ov128/jump_scene_oam_entries.h"

OamSourceEntry gJumpSceneOamEntries[4] = {
    {0x41f100f4, 0x1015}, {0x180f4, 0x1017}, {0x1f14004, 0x1012}, {0x10004, 0xffff1014}};
OamSourceEntry *gJumpSceneOamEntry = gJumpSceneOamEntries;
