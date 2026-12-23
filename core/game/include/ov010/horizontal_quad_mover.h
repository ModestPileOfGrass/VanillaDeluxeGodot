#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "ov010/tile_follower_platform_scale.h"

struct ProcessKindRecord;

extern ProcessKindRecord gHorizontalQuadMoverKind162Record;
extern ProcessKindRecord gHorizontalQuadMoverRecord;

struct BoundsRect;

class Vector;

class Process;

class VerticalQuadMover;

typedef BOOL (VerticalQuadMover::*VerticalQuadMoverFn)(s32);

class HorizontalQuadMover;

typedef BOOL (HorizontalQuadMover::*HorizontalQuadMoverFn)(s32);

class HorizontalQuadMover : public ThreePartQuadObject {
public:
    HorizontalQuadMover() {}
    virtual ~HorizontalQuadMover() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    BOOL AdvanceMovingState(s32 funcArgument);
    BOOL AdvanceHiddenState(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(HorizontalQuadMoverFn newFunc, s32 funcArgument);

    /* 430 */ HorizontalQuadMoverFn mCurrentFunc;
    /* 438 */ AngleLine mLine;
    /* 4a8 */ BoundsRect mOverlapBox;
    /* 4b8 */ Vector mDrawOffset;
    /* 4c8 */ s32 mOffsetX;
    /* 4cc */ s32 mLimitOffsetXs[2];
    /* 4d4 */ s32 mLength;
    /* 4d8 */ s32 mHalfLength;
    /* 4dc */ s32 mFlagGated;
    /* 4e0 */ s16 mMaxSpeed;
    /* 4e2 */ s16 mVelocityX;
    /* 4e4 */ s8 mCurrentFuncStep;
    /* 4e5 */ u8 mStartLimitIndex;
    /* 4e6 */ u8 pad_4e6[2];
};

class BoundedNinePartQuadObject;

typedef void (BoundedNinePartQuadObject::*BoundedNinePartQuadObjectFn)();

Process *CreateHorizontalQuadMover(void);

Process *CreateHorizontalQuadMoverKind162(void);

extern const s16 gHorizontalQuadMoverMaxSpeeds[2];
