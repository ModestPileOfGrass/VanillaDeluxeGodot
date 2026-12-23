#pragma once

#include "types.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

class TextureHolder;

BOOL ResetNextZIndex(void);

class ThreePartQuad {
public:
    void DrawQuadsOfLength(Vector *drawPos, Vector *origin, s32 length, u16 rotationAngle);
    void SetupWithFlipBits(s32 flipBits);
    void SetScale(s32 scaleValue);
    void SetupTextureParams();
    BOOL TryLocateTextureById(u32 fileId);

    /* 00 */ TextureHolder mTextureParts;
    /* 08 */ TextureParams mFirstTextureParams;
    /* 10 */ TextureParams mMiddleTextureParams;
    /* 18 */ TextureParams mLastTextureParams;
    /* 20 */ Vector mScale;
    /* 30 */ u8 mFlipBits;
    /* 31 */ u8 pad_31[3];
};

extern u8 gNextZIndex;
