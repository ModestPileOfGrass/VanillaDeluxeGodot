#include "main/sub_oam_entries.h"
#include "ov128/ribbon_scene_side_blink_oam_entries.h"

OamSourceEntry gSideBlinkOamEntries[1] = {{0x81f000f0, 0xffff101c}};
OamSourceEntry *gSideBlinkOamEntry = gSideBlinkOamEntries;
