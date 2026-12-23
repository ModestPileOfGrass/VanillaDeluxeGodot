#include "main/sub_oam_entries.h"
#include "ov128/ribbon_scene_image_entries.h"

OamSourceEntry gRibbonImage1Entries[1] = {{0x1f840fc, 0xffff107a}};
OamSourceEntry *gRibbonSceneOamEntryTable[2] = {gRibbonImage0Entries, gRibbonImage1Entries};
OamSourceEntry gRibbonImage0Entries[1] = {{0x1f840fc, 0xffff1078}};
