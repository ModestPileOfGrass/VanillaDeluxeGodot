#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/even_cycle_actor_frames.h"

OamSourceEntry *gEvenCycleActorFrames[4] = {gEvenCycleActorFrame0, gEvenCycleActorFrame1, gEvenCycleActorFrame2,
                                            gEvenCycleActorFrame3};
OamSourceEntry gEvenCycleActorFrame3[7] = {{0x41f000f0, 0x102},   {0x400000f0, 0x103}, {0x1f04000, 0x14b},
                                           {0x4000, 0x14c},       {0x100000, 0x14e},   {0x1000f8, 0x12e},
                                           {0x1000f0, 0xffff014a}};
OamSourceEntry gEvenCycleActorFrame2[7] = {{0x41f000f0, 0x105},   {0x400000f0, 0x106}, {0x1f04000, 0x14b},
                                           {0x4000, 0x14c},       {0x100000, 0x14e},   {0x1000f8, 0x12e},
                                           {0x1000f0, 0xffff014a}};
OamSourceEntry gEvenCycleActorFrame1[8] = {{0x41f000f0, 0x108}, {0x80f0, 0x109},       {0x880f0, 0x10a},
                                           {0x1f04000, 0x14b},  {0x4000, 0x14c},       {0x100000, 0x14e},
                                           {0x1000f8, 0x12e},   {0x1000f0, 0xffff014a}};
OamSourceEntry gEvenCycleActorFrame0[8] = {{0x41f000f0, 0x10b}, {0x1f04000, 0x14b},    {0x80f0, 0x10c},
                                           {0x0, 0x14c},        {0x880f0, 0x10d},      {0x80000, 0x14d},
                                           {0x1080f8, 0x12e},   {0x1000f0, 0xffff014a}};
