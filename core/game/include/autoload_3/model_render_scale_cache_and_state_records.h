#pragma once

#include "types.h"
#include "geometry_flush_and_node_opcodes.h"
#include "node_mix_opcode.h"

typedef struct NNSG3dRSOnGlb {
    /* 0000 */ NNSG3dMatAnmResult mMatCache[64];
    /* 0e00 */ s32 mScaleCache[64][6];
    /* 1400 */ Unk02058bb4N mEvpCache[64];
} NNSG3dRSOnGlb;

extern NNSG3dRSOnGlb NNS_G3dRSOnGlb;
