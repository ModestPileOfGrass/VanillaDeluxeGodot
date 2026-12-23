#pragma once

#include "types.h"

struct OSThreadQueue;

typedef struct SubBgScrollRequests {
    /* 0x00 */ u32 mScrollX[4];
    /* 0x10 */ u32 mScrollY[4];
    /* 0x20 */ u8 mRequested[4];
} SubBgScrollRequests;

extern u8 gSuspendedUntilIrqCount;
extern s32 gIrqCount;
extern u8 gUnreadSetWithIrqFunction;
extern void (*gIrqCountCallback)(void);
extern OSThreadQueue gIrqCountThreadQueue;
extern OSThreadQueue gNextIrqThreadQueue;
extern SubBgScrollRequests gSubBgScrollRequests;
