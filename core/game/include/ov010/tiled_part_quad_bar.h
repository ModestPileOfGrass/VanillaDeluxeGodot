#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"
#include "ov010/rotated_strip.h"

class Vector;

class PartQuadBar;

void DrawAtSnappedPos(PartQuadBar *bar, Vector *pos, u16 angle);

class Process;

struct TextureParams;
class TiledPartQuadBar;

class HiddenBlock;
typedef BOOL (HiddenBlock::*HiddenBlockFn)();

class HiddenBlock : public ReactiveObject {
public:
    virtual ~HiddenBlock() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
    static void ShiftPlayerAndFlagUpwardContact(Collider *self, Collider *otherCollider);
    BOOL AdvanceCreateOnUpwardContact();
    BOOL IsOffsetTileValueZero();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(HiddenBlockFn *newEntry);

    /* 3f4 */ HiddenBlockFn *mCurrentFuncEntry;
    /* 3f8 */ s32 mUnk_3f8;
    /* 3fc */ s32 mOffsetTileCountX;
    /* 400 */ s32 mOffsetDirectionX;
    /* 404 */ s32 mOffsetTileCountY;
    /* 408 */ s32 mOffsetDirectionY;
    /* 40c */ u16 mPlayerUpwardContact;
    /* 40e */ u16 mTimer;
    /* 410 */ u8 mOffsetTileFilled;
    /* 411 */ s8 mCurrentFuncStep;
    /* 412 */ u8 pad_412[2];
};

class RotatedStrip {
public:
    void ProjectRotatedPoint(Vector *point, Vector *projected);
    void FlushAndDrawStrip(Vector *pos);
    void InitWithAngle(u16 angle);
    void UpdateStripVertices();

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ s16 mStripVertices[18];
    /* 2c */ TextureParams mTextureParams;
    /* 34 */ u16 mAngle;
    /* 36 */ u8 pad_36[2];
};

extern HiddenBlockFn gDefaultCurrentFunc;
extern const ColliderParams gTiledPartQuadBarColliderParams;
extern const ColliderParams gHiddenBlockColliderParams;
extern const u32 gIDokanTextureIndices[6];
extern const u8 gPartQuadBarTextureSourceIndices[56];
extern const u32 gSoundIdsByCharacter[2];

void NopPartQuadBarSideContact(void);
void NopPartQuadBarUndersideContact(void);
void NopPartQuadBarBoundsCallback(void);
Process *CreateTiledPartQuadBar(void);
Process *CreateHiddenBlock(void);
void ApplyRotZByAngle(s32 angle);
void LoadIKaitenAmiNsbtx(void);
BOOL TryFillIDokanTextureParams(TextureParams *records);
BOOL TryFillPartQuadBarTextureParams(TextureParams *textureParams);
