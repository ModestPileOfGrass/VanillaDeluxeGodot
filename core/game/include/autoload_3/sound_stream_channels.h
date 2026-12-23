#pragma once

#include "types.h"

typedef struct NNSFndList NNSFndList;

typedef struct NNSSndStrmChannel {
    /* 00 */ s32 mBuffer;
    /* 04 */ s32 mVolume;
} NNSSndStrmChannel;

extern NNSFndList sStrmList;
extern NNSSndStrmChannel sStrmChannel[16];
