#include "main/sub_oam_entries.h"
#include "ov128/ball_scene_ball_progress_and_fixed_decor_entries.h"

OamSourceEntry gBallFixedEntries[16] = {
    {0x1f840c0, 0xa0},  {0x1f840c8, 0xc0},  {0x1f840d0, 0xc0},  {0x1f840d8, 0xc0},
    {0x1f840e0, 0xc0},  {0x1f840e8, 0xc0},  {0x1f840f0, 0xc0},  {0x1f840f8, 0xc0},
    {0x21f84038, 0xa0}, {0x21f84030, 0xc0}, {0x21f84028, 0xc0}, {0x21f84020, 0xc0},
    {0x21f84018, 0xc0}, {0x21f84010, 0xc0}, {0x21f84008, 0xc0}, {0x21f84000, 0xffff00c0}};
OamSourceEntry *gBallProgressAndFixedOamEntries[2] = {gBallProgressEntry, gBallFixedEntries};
OamSourceEntry gDecorEntry[1] = {{0xc1f080e0, 0xffff4005}};
OamSourceEntry gBallProgressEntry[1] = {{0x1fc00fc, 0xffff00a2}};
OamSourceEntry *gDecorOamEntry = gDecorEntry;
