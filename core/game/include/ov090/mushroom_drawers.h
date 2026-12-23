#pragma once

#include "types.h"
#include "main/file_slot.h"
#include "ov090/rocking_mushroom_drawer.h"

void LoadIKinokoAshibTNsbtx(void);

BOOL LoadIKinokoKukiTLTexture(void);

void LoadSpringMushroomDrawerFiles(void);
void LoadIKinokoAshibYNsbtx(void);

BOOL LoadIKinokoKukiYLTexture(void);

void LoadPulsingMushroomDrawerFiles(void);
void LoadIKinokoAshibSNsbtx(void);

BOOL LoadIKinokoKukiSLTexture(void);

void LoadSeesawMushroomDrawerFiles(void);
void LoadRideHeightMushroomCapFiles(void);
void LoadIKinokoKukiUNsbtx(void);
void LoadRideHeightMushroomDrawerFiles(void);

extern const u32 gRideHeightCapFileIds[];

// SpringCapDrawer: draws a vertex strip; its top and bottom y move by a sine of the column angle times a displacement.
class SpringCapDrawer {
public:
    void DrawWithDisplacement(Vector *drawPos, s32 displacement);
    void SetupWithOffset(s32 offset);
    void RefreshVertexYs(s32 offset);
    BOOL TryLocateIKinokoAshibTTexture();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams;
    /* 10 */ s16 mTopVertexY;
    /* 12 */ s16 mBottomVertexY;
};

class SpringMushroomDrawer {
public:
    void DrawWithDisplacement(Vector *drawPos, s32 displacement);
    void InitSizes(s32 height);
    BOOL TryLocateTextures();

    /* 00 */ SpringCapDrawer mCapDrawer;
    /* 14 */ StalkBand mStalkBand;
};

class PulsingCapDrawer {
public:
    void DrawWithExtraWidth(Vector *drawPos, s32 extraWidth);
    void SetupWithTopAndBottom(s32 top, s32 bottom);
    void RefreshBottomVertexY(s32 bottom);
    void RefreshTopVertexY(s32 top);
    BOOL TryLocateIKinokoAshibYTexture();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams;
    /* 10 */ s16 mTopVertexY;
    /* 12 */ s16 mBottomVertexY;
};

class PulsingMushroomDrawer {
public:
    void SetCapThickness(s32 capThickness);
    void DrawWithExtraWidth(s32 extraWidth);
    void InitSizes(Vector *drawPos, s32 height, s32 capThickness);
    BOOL TryLocateTextures();

    /* 000 */ PulsingCapDrawer mCapDrawer;
    /* 014 */ StalkBand mStalkBand;
    /* 17c */ Vector mDrawPos;
    /* 18c */ s32 mHeight;
    /* 190 */ s32 mStalkLength;
};

class SeesawMushroomDrawer {
public:
    void DrawAtAngle(Vector *drawPos, u16 angle);
    void InitSizes(s32 widthIndex);
    BOOL TryLocateTextures();

    /* 00 */ AngledCapDrawer mCapDrawer;
    /* 18 */ StalkBand mStalkBand;
};

class RideHeightCapDrawer {
public:
    void DrawAtPosition(Vector *drawPos);
    void SetupWithOffsetAndWidthIndex(s32 offset, s32 widthIndex);
    void RefreshVertexYs(s32 offset);
    BOOL TryLocateTextureByTableIndex(u32 tableIndex);

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams;
    /* 10 */ s16 mTopVertexY;
    /* 12 */ s16 mBottomVertexY;
    /* 14 */ s16 mLeftVertexX;
    /* 16 */ s16 mMiddleEndVertexX;
};

class RideHeightStalkBodyDrawer {
public:
    void DrawAtPositionWithHeights(Vector *drawPos, s32 maxHeight, s32 height);
    void RefreshTextureParams();
    BOOL TryLocateIKinokoKukiUTexture();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ u32 mTexImageParam;
    /* 0c */ u32 mDerivedTexImageParam;
    /* 10 */ u32 mTexPlttBase;
};

class RideHeightMushroomDrawer {
public:
    void SetHeight(s32 height);
    void DrawAtPosition(Vector *drawPos);
    void InitSizes(s32 maxHeight, s32 height, s32 widthIndex);
    BOOL TryLocateTextures(u32 tableIndex);

    /* 00 */ RideHeightCapDrawer mCapDrawer;
    /* 18 */ RideHeightStalkBodyDrawer mStalkBody;
    /* 2c */ s32 mMaxHeight;
    /* 30 */ s32 mHeight;
};
