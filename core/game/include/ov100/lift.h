#pragma once

#include "types.h"
#include "ov100/lift_line_set.h"

class Lift;

typedef BOOL (Lift::*LiftFn)(s32);

#define LIFT_KIND_PAUSE 1

#define LIFT_KIND_BALANCE 2

// mScaleState: hidden has an mScaleFactor of zero, wave and shrink are the scale animations, full is a scale of one.
#define LIFT_SCALE_STATE_HIDDEN 0

#define LIFT_SCALE_STATE_WAVE 1

#define LIFT_SCALE_STATE_FULL 2

#define LIFT_SCALE_STATE_SHRINK 3

class Lift : public LiftLineSet {
public:
    virtual ~Lift() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceBalance(s32 funcArgument);
    BOOL AdvanceHiddenBeforeBalance(s32 funcArgument);
    BOOL AdvanceStepBackward(s32 funcArgument);
    BOOL AdvancePauseBackward(s32 funcArgument);
    BOOL AdvanceHiddenBeforePauseBackward(s32 funcArgument);
    BOOL AdvanceStepForward(s32 funcArgument);
    BOOL AdvancePauseForward(s32 funcArgument);
    BOOL AdvanceHiddenBeforePauseForward(s32 funcArgument);
    BOOL AdvanceSpin(s32 funcArgument);
    BOOL AdvanceHiddenBeforeSpin(s32 funcArgument);
    s32 GetSideBalance();
    void StartHide();
    void ResetToHomeAndStartScaleWave();
    void UpdateFollowerSpeed();
    void SetFullScale();
    void StartScaleShrink();
    void StartScaleWave();
    void AdvanceScale();
    void InitScale();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(LiftFn newFunc, s32 funcArgument);

    /* 47c */ Vector mHomePos;
    /* 48c */ LiftFn mCurrentFunc;
    /* 494 */ s16 mAnglePerCall;
    /* 496 */ s16 mScaleFactor;
    /* 498 */ s16 mScaleAmplitude;
    /* 49a */ u16 mScaleAngle;
    /* 49c */ s8 mCurrentFuncStep;
    /* 49d */ u8 mIsFlagControlled;
    /* 49e */ u8 mStartOnLeftTile;
    /* 49f */ u8 mPauseMax;
    /* 4a0 */ u8 mPauseRemaining;
    /* 4a1 */ u8 mStopIndex;
    /* 4a2 */ u8 mScaleState;
    /* 4a3 */ u8 pad_4a3;
};

extern const u8 gLiftPauseFrameCounts[4];
extern const s16 gLiftStepAnglePerCall[2][2];
extern const s16 gLiftSpinAnglePerCall[2][2];
