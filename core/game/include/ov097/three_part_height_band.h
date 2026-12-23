#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov010/rotated_strip.h"

// ThreePartHeightBand: mTextureParams[1] is drawn first, then [0] and then [2].
class ThreePartHeightBand {
public:
    void DrawWithHeights(Vector *drawPos, s16 *heights, s32 columnCount, s32 leftX, s32 useFirstHeightOnly);
    void SetupTextureParams();
    BOOL TryLocateAllTexture();
    static void LoadThreePartHeightBandFiles();
    static BOOL LoadThreePartHeightBandFilesWrapper();

    /* 00 */ TextureHolder mTextureHolders[3];
    /* 18 */ TextureParams mTextureParams[3];
};

extern const u16 gThreePartHeightBandFileIds[3];
