#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "ov010/tile_follower_platform_scale.h"

struct ProcessKindRecord;

class Process;

Process *CreateRiderStartedQuad(void);

extern ProcessKindRecord gRiderStartedQuadRecord;

class RiderStartedQuad;

typedef void (RiderStartedQuad::*RiderStartedQuadVoidNoArgFn)();

typedef BOOL (RiderStartedQuad::*RiderStartedQuadFn)(s32);

struct RiderStartedQuadVelocity {
    /* 00 */ s32 mVelocityX;
    /* 04 */ s32 mVelocityY;
};

extern const RiderStartedQuadVelocity gRiderStartedQuadVelocities[3][4];

class RiderStartedQuad : public ThreePartQuadObject {
public:
    virtual ~RiderStartedQuad() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    void FlushBufferAndDrawAtRoundedPosition();
    void NopDraw();
    BOOL AdvanceMovingState(s32 funcArgument);
    BOOL AdvanceShownState(s32 funcArgument);
    BOOL AdvanceHiddenState(s32 funcArgument);
    BOOL TryCombineRiderPushedSideBit();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(RiderStartedQuadFn newFunc, s32 funcArgument);

    /* 430 */ AngleLine mLine;
    /* 4a0 */ Vector mDrawOffset;
    /* 4b0 */ RiderStartedQuadFn mCurrentFunc;
    /* 4b8 */ RiderStartedQuadVoidNoArgFn mDrawFunc;
    /* 4c0 */ Vector mHomePos;
    /* 4d0 */ s32 mLength;
    /* 4d4 */ s32 mFlagGated;
    /* 4d8 */ s8 mCurrentFuncStep;
// mIsYClamped: creation bit 20; the moving state keeps y at or below -0x128000.
    /* 4d9 */ u8 mIsYClamped;
    /* 4da */ u8 pad_4da[2];
};
