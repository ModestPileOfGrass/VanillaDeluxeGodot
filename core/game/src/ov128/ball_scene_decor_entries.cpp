#include "main/sub_oam_entries.h"
#include "ov128/ball_scene_decor_entries.h"

OamSourceEntry gDecorBySide1Entries[10] = {
    {0x51f700e0, 0x504e}, {0x41dc00ed, 0x7019}, {0x1ec80ed, 0x701b},  {0x1dc40fd, 0x7059},  {0x1ec00fd, 0x705b},
    {0x51fc00f2, 0x500d}, {0x10040005, 0x504d}, {0x1005000d, 0x506d}, {0x91f000e7, 0x5009}, {0x91f000f8, 0xffff5089}};
OamSourceEntry gDecorBySide0Entries[8] = {{0x41f900e0, 0x504e}, {0x41f400f2, 0x500d},    {0x1f40005, 0x504d},
                                          {0x1f3000d, 0x506d},  {0x81f000e7, 0x5009},    {0x81f000f8, 0x5089},
                                          {0x81e280e5, 0x701c}, {0x41f280e5, 0xffff701e}};
OamSourceEntry *gDecorOamEntriesBySide[2] = {gDecorBySide0Entries, gDecorBySide1Entries};
