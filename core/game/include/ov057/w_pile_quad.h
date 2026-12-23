#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

class Process;

void LoadWPileNsbtx(void);

BOOL LoadWPileNsbtxAndWanwanFiles(void);

Process *CreateWanwanAnchor(void);

BOOL LoadWanwanChainNsbmd(void);

BOOL LoadWanwanFiles(void);

class WPileQuad {
public:
    void DrawWithHeight(Vector *position, s32 height);
    void InitTextureParams();
    BOOL TryLocateWPileTexture();

    /* 00 */ TextureHolder mWPileNsbtx;
    /* 08 */ TextureParams mTextureParams;
};
