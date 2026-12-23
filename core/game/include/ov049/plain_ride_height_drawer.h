#pragma once

#include "types.h"
#include "ov010/rotated_strip.h"
#include "main/model_render.h"

class Process;

class Collider;

void LoadIKinokoAshib3UNsbtx(void);
void LoadIKinokoKukiU3Nsbtx(void);
void LoadPlainRideHeightDrawerFiles(void);

BOOL LoadPlainRideHeightMushroomFiles(void);

Process *CreatePlainRideHeightMushroom(void);

void ResolvePlainRideHeightPlayerContact(Collider *ownCollider, Collider *otherCollider);

// PlainRideHeightStalkBodyDrawer: draws a quad as high as its last argument >> 6 and a quad 0x400 high above it.
class PlainRideHeightStalkBodyDrawer {
public:
    void DrawWithHeights(Vector *drawPos, s32 maxHeight, s32 height);
    void SetupTextureParams();
    BOOL TryLocateIKinokoKukiU3Texture();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ u32 mSecondQuadTexImageParam;
    /* 0c */ u32 mFirstQuadTexImageParam;
    /* 10 */ u32 mTexPlttBase;
};

// PlainRideHeightDrawer: the cap quad members, a PlainRideHeightStalkBodyDrawer and the two heights it is drawn with.
class PlainRideHeightDrawer {
public:
    void DrawCapAtPosition(Vector *drawPos);
    void SetupWithOffsetAndWidthIndex(s32 offset, s32 widthIndex);
    void RefreshVertexYs(s32 offset);
    BOOL TryLocateIKinokoAshib3UTexture();
    void SetHeight(s32 height);
    void DrawAtPosition(Vector *drawPos);
    void InitSizes(s32 maxHeight, s32 height, s32 widthIndex);
    BOOL TryLocateTextures();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams;
    /* 10 */ s16 mTopVertexY;
    /* 12 */ s16 mBottomVertexY;
    /* 14 */ s16 mLeftVertexX;
    /* 16 */ s16 mMiddleEndVertexX;
    /* 18 */ PlainRideHeightStalkBodyDrawer mStalkBody;
    /* 2c */ s32 mMaxHeight;
    /* 30 */ s32 mHeight;
};
