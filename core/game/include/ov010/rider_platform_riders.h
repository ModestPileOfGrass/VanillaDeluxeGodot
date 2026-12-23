#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov010/three_part_quad.h"

class Vector;

class RiderPlatform;

typedef void (RiderPlatform::*RiderPlatformVoidNoArgFn)();

typedef s32 (RiderPlatform::*RiderPlatformFn)(s32);

class RiderPlatform : public ReactiveObject {
public:
    virtual ~RiderPlatform();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    u32 IsAnyRiderOn();
    s32 AdvanceLineAndRiders(s32 funcArgument);
    void UpdateRiders();
    void AdvanceCurrentFunc(s32 argument);
    s32 SetCurrentFunc(RiderPlatformFn newFunc, s32 argument);
    void FlushAndDraw();
    void StartWave();
    s32 AdvanceFallAndEndIfOutOfBounds(s32 funcArgument);
    s32 AdvanceFirstStepOnly(s32 funcArgument);
    void UpdateAngleFromWave();
    void AdvanceSecondCurrentFunc(s32 argument);
    s32 SetSecondCurrentFunc(RiderPlatformFn newFunc, s32 argument);

    /* 3f4 */ ThreePartQuad mThreePartQuad;
    /* 428 */ AngleLine mLine;
    /* 498 */ Vector mDrawOffset;
    /* 4a8 */ RiderPlatformFn mCurrentFunc;
    /* 4b0 */ RiderPlatformVoidNoArgFn mDrawFunc;
    /* 4b8 */ s32 mLength;
    /* 4bc */ s32 mLineHalfLength;
    /* 4c0 */ s32 mRiderOffsetSum;
    /* 4c4 */ u8 mRiderFlags[2];
    /* 4c6 */ s8 mCurrentFuncStep;
    /* 4c7 */ u8 mRemoveFromListPending;
    /* 4c8 */ RiderPlatformFn mSecondCurrentFunc;
    /* 4d0 */ s16 mWaveAngle;
    /* 4d2 */ s16 mWaveAmplitude;
    /* 4d4 */ s8 mSecondCurrentFuncStep;
    /* 4d5 */ u8 pad_4d5[3];
};
