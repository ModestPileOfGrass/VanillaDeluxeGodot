#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

class Process;

class TextureHolder;

void LoadBLiftNsbtx(void);

BOOL TryLocateBLiftTexture(TextureHolder *holder);

BOOL LoadShiftingLiftFiles(void);

Process *CreateShiftingLift(void);

class LiftDrawer {
public:
    void DrawSegments(Vector *translation, u16 angleZ);
    void InitSegments();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams[9];
    /* 50 */ u8 mSegmentTextureIndices[7];
    /* 57 */ u8 pad_57;
};
