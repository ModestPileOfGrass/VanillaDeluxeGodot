#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov097/height_bump.h"
#include "ov097/three_part_height_band.h"

struct ProcessKindRecord;

class Process;

Process *CreateHeightBumpSurface(void);

extern ProcessKindRecord gHeightBumpSurfaceRecord;

void LoadWBouNsbtx(void);

class HeightBump;

class HeightBumpSurface : public ReactiveObject {
public:
    virtual ~HeightBumpSurface() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void UpdateColumnHeights();
    void UpdateContactsAndStartBump();

    /* 3f4 */ TileBoundsRecord mTileBoundsRecord;
    /* 400 */ ThreePartHeightBand mHeightBand;
    /* 430 */ Bounds mBounds;
    /* 49c */ HeightBump mBumps[1];
    /* 4b4 */ s16 mColumnHeights[0x42];
    /* 538 */ s32 mLeftX;
    /* 53c */ u8 mColumnCount;
    /* 53d */ u8 pad_53d[3];
};

extern const s32 gTileBoundsRecordValues[3];

// WBouDrawer: draws two quads end to end, turned about z by the angle it is given, with the texture file W_bou.nsbtx,
// which LoadWBouNsbtx requests.
class WBouDrawer {
public:
    void DrawAtAngle(Vector *drawPos, u16 angle);
    void SetupWithLength(s32 length);
    void SetupTextureParams();
    void RefreshFromLength(s32 length);
    BOOL TryLocateWBouTexture();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ TextureParams mTextureParams[2];
    /* 18 */ s32 mBottomLeftTextureCoord;
    /* 1c */ s32 mBottomRightTextureCoord;
    /* 20 */ s16 mFirstQuadLength;
    /* 22 */ u8 pad_22[2];
};
