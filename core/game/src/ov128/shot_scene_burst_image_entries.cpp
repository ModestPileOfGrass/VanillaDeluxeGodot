#include "main/sub_oam_entries.h"
#include "ov128/shot_scene_burst_image_entries.h"

OamSourceEntry gBurstImage1Entries[6] = {{0x1f380f1, 0x5104}, {0x11fb00ef, 0x5105}, {0x1ff40f1, 0x5106},
                                         {0x700fb, 0x5125},   {0x1fd4004, 0x5165},  {0x1f280fb, 0xffff5144}};
OamSourceEntry gBurstImage2Entries[4] = {
    {0x1f200f0, 0x5145}, {0x800f0, 0x5146}, {0x80007, 0x5167}, {0x31f20007, 0xffff5146}};
OamSourceEntry *gBurstDefaultOamEntriesByImage[3] = {gBurstImage0Entries, gBurstImage1Entries, gBurstImage2Entries};
OamSourceEntry gBurstImage0Entries[1] = {{0x41f800f8, 0xffff5184}};
