#pragma once

#include "types.h"
#include "main/frame_counter.h"
#include "ov010/rotated_strip.h"

class Process;

Process *CreateBellowsCorkParent(void);

BOOL LoadBellowsCorkParentFiles(void);

struct WaveQuadDrawer {
    u16 ComputeWhiteToRedColor(s32 scaleFactor);
    void DrawAtPosition(Vector *position);
    s32 SetHeightAndComputeScaledHeight(s32 height);
    void DrawWaveQuads(s32 amplitude);

    /* 00 */ TextureParams mTextureParams[4];
    /* 20 */ u8 pad_20[0x10];
    /* 30 */ s32 mHeight;
    /* 34 */ s16 mCoordFactor;
    /* 36 */ u8 pad_36[2];
};
