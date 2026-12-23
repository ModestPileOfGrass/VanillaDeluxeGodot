#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadBarrelNsbmd(void);

Process *CreateBarrel(void);

extern ProcessKindRecord gBarrelRecord;

class Barrel;

typedef BOOL (Barrel::*BarrelFn)(s32);

class Barrel : public ReactiveObject {
public:
    virtual ~Barrel() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceBobByImpactDepth(s32 funcArgument);
    BOOL AdvanceRiseThenSinkNearSurface(s32 funcArgument);
    BOOL AdvanceRiseUntilSurfaceThenBob(s32 funcArgument);
    BOOL AdvanceTwoFramesThenSecondSpin(s32 funcArgument);
    BOOL AdvanceSinkWithRiderState(s32 funcArgument);
    BOOL AdvanceRiseState(s32 funcArgument);
    BOOL AdvanceLowerState(s32 funcArgument);
    BOOL AdvanceTinyRiderAtSurfaceState(s32 funcArgument);
    BOOL AdvanceFollowSurfaceState(s32 funcArgument);
    BOOL TryUpdateRiderPower();
    void SetCurrentFunc(BarrelFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mBarrelNsbmd;
    /* 484 */ BarrelFn mCurrentFunc;
    /* 48c */ s16 mCurrentFuncStep;
    /* 48e */ u8 pad_48e[2];
    /* 490 */ s32 mSurfaceY;
    /* 494 */ s32 mVelocityYDecreasePerCall;
    /* 498 */ s32 mVelocityYPerCall;
    /* 49c */ u16 mStateFrames;
    /* 49e */ u16 mFirstSpinTimer;
    /* 4a0 */ u16 mSecondSpinTimer;
    /* 4a2 */ s16 mFirstSpinAnglePerCall;
    /* 4a4 */ s16 mSecondSpinAnglePerCall;
    /* 4a6 */ u8 mImpactDepth;
    /* 4a7 */ s8 mRiderPower;
    /* 4a8 */ u8 mIsEndCheckSkipped;
    /* 4a9 */ u8 mHasHalvedVelocity;
    /* 4aa */ u8 mIsFirstSpinReturning;
    /* 4ab */ u8 mIsSecondSpinReturning;
    /* 4ac */ AngleLine mLine;
};
