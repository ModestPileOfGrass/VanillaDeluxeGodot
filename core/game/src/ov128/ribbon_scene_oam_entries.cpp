#include "main/sub_oam_entries.h"
#include "ov128/ribbon_scene_oam_entries.h"

OamSourceEntry gRibbonSceneOamEntries[2] = {{0x81f04008, 0x1018}, {0x81f000e8, 0xffff1014}};
OamSourceEntry *gRibbonSceneOamEntry = gRibbonSceneOamEntries;
