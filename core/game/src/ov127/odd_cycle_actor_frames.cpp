#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/odd_cycle_actor_frames.h"

OamSourceEntry *gRoamerTrapMarkerEntriesPointer = gRoamerTrapMarkerEntries;
OamSourceEntry *gOddCycleActorFrames[4] = {gOddCycleActorFrame0, gOddCycleActorFrame1, gOddCycleActorFrame2,
                                           gOddCycleActorFrame3};
OamSourceEntry gRoamerTrapMarkerEntries[2] = {{0x1fc80f4, 0x1ad}, {0x1fc0004, 0xffff01ed}};
OamSourceEntry gOddCycleActorFrame1[3] = {{0x21f040fc, 0x125}, {0x200040fc, 0x126}, {0x1000fc, 0xffff010e}};
OamSourceEntry gOddCycleActorFrame2[3] = {{0x21f040fc, 0x122}, {0x200040fc, 0x123}, {0x1000fc, 0xffff010e}};
OamSourceEntry gOddCycleActorFrame3[3] = {{0x21f040fc, 0x12b}, {0x200040fc, 0x12c}, {0x1000fc, 0xffff010e}};
OamSourceEntry gOddCycleActorFrame0[3] = {{0x21f040fc, 0x128}, {0x200040fc, 0x129}, {0x1000fc, 0xffff010e}};
