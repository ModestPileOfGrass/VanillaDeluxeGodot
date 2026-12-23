#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov090/rocking_mushroom_drawer.h"

struct ProcessKindRecord;

class Process;

BOOL LoadTiltingMushroomFiles(void);

Process *CreateTiltingMushroom(void);

extern ProcessKindRecord gTiltingMushroomRecord;

typedef struct AngleAccelerations {
    /* 00 */ s16 mAngleAccelerationByCreationParam[4];
} AngleAccelerations;

extern const AngleAccelerations gAngleAccelerations;

class TiltingMushroom;

class MushroomCap;

typedef BOOL (TiltingMushroom::*TiltingMushroomFn)(s32);

extern u32 gStalkStripTextureCoords[];

class StalkStrip {
public:
    void SetStripAndDrawTexturedStrip(Vector *drawPos, u16 unusedTiltAngle);
    void RefreshStripPoints(Vector *tipPosition, s32 tiltAngle);
    void ReadTextureParams(s32 tiltAngle);

    /* 00 */ TextureHolder mTextureHolder;
    /* 08 */ s16 mStripPoints[18][2];
    /* 50 */ u32 mTexImageParam;
    /* 54 */ u32 mTexPlttBase;
};

class MushroomCap {
public:
    void FlushBufferAndDrawAtOffsetPosition(Vector *basePos, u16 angle);
    s32 GetPlayerSideOnCap(s32 ownerX);
    void RotateOutlinePoints(PlaneVector *rotatedPoints, s32 angle);
    void RefreshLinePoints(TiltingMushroom *owner);
    void AddLinesAtOwner(TiltingMushroom *owner);
    void RefreshOutline();

    /* 00 */ Vector mTipOffset;
    /* 10 */ u8 mSizeIndex;
    /* 11 */ u8 pad_11[3];
    /* 14 */ TwoPointLine mLines[3];
    /* 164 */ PlaneVector mOutlinePoints[4];
    /* 194 */ AngledCapDrawer mCapDrawer;
};

#define TILTING_MUSHROOM_SIDE_INCREASE_ANGLE 1

#define TILTING_MUSHROOM_SIDE_DECREASE_ANGLE 2

// TiltingMushroom: kinoko kuki is Japanese for mushroom stalk.
class TiltingMushroom : public ReactiveObject {
public:
    TiltingMushroom() {}
    virtual ~TiltingMushroom() {
        mCap.mLines[0].RemoveFromList();
        mCap.mLines[1].RemoveFromList();
        mCap.mLines[2].RemoveFromList();
    }
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceCurrentFunc(s32 funcArgument);
    void AdvanceTiltAngle(s32 side);
    BOOL AdvanceTilt(s32 funcArgument);
    BOOL SetCurrentFunc(TiltingMushroomFn newFunc, s32 funcArgument);

    /* 3f4 */ TiltingMushroomFn mCurrentFunc;
    /* 3fc */ s16 mCurrentFuncStep;
    /* 3fe */ s16 mTiltAngle;
    /* 400 */ s16 mAppliedTiltAngle;
    /* 402 */ s8 mSide;
    /* 403 */ u8 pad_403;
    /* 404 */ Vector mUnk_404;
    /* 414 */ Vector mDrawPos;
    /* 424 */ s16 mAngleSpeed;
    /* 426 */ s16 mAngleAcceleration;
    /* 428 */ StalkStrip mStalk;
    /* 480 */ MushroomCap mCap;
};
