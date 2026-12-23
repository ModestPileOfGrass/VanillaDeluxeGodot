#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"

struct ProcessKindRecord;

extern ProcessKindRecord gKindRecord161;

class Vector;

class VerticalQuadMover;

class Process;

class VerticalQuadMover : public ThreePartQuadObject {
public:
    VerticalQuadMover() {}
    virtual ~VerticalQuadMover() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceMovingState(s32 funcArgument);
    BOOL AdvanceHiddenState(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(VerticalQuadMoverFn newFunc, s32 funcArgument);

    /* 430 */ AngleLine mLine;
    /* 4a0 */ s32 mLimitYs[2];
    /* 4a8 */ Vector mHomePos;
    /* 4b8 */ Vector mDrawOffset;
    /* 4c8 */ VerticalQuadMoverFn mCurrentFunc;
    /* 4d0 */ s32 mLength;
    /* 4d4 */ s32 mFlagGated;
    /* 4d8 */ s16 mMaxSpeed;
    /* 4da */ s8 mCurrentFuncStep;
    /* 4db */ u8 mLimitIndex;
    /* 4dc */ u8 mStartLimitIndex;
    /* 4dd */ u8 pad_4dd[3];
};

Process *CreateVerticalQuadMover(void);

extern const s16 gVerticalQuadMoverMaxSpeeds[2];
