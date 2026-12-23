#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

class Process;

void LoadNLiftLineNsbtx(void);

BOOL LoadSPulleyFilesAndResetNextZIndex(void);

Process *CreateSPulley(void);

class NLiftLineQuad {
public:
    BOOL TryLocateNLiftLineTexture();
    void DrawQuadAtPosition(Vector *position, s32 scaleY, s32 angle);

    /* 00 */ TextureHolder mTexture;
    /* 08 */ TextureParams mTextureParams;
};
