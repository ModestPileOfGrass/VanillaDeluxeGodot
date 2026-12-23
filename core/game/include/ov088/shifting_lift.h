#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "ov088/lift_drawer.h"

struct ProcessKindRecord;

extern ProcessKindRecord gShiftingLiftRecord;

class ShiftingLift;

void DefeatAndAddScore(ReactiveObject *object);

typedef BOOL (ShiftingLift::*ShiftingLiftFn)(s32);

extern const s16 gShiftFactorByRiderCount[4];
extern const s32 gMiddleSegmentTextureIndices[2];
extern const s32 gLiftVerticalSpeeds[2];

#define SHIFTING_LIFT_MOVE_ADD_SPEED 0

#define SHIFTING_LIFT_MOVE_SUBTRACT_SPEED 1

#define SHIFTING_LIFT_MOVE_BY_MOVING_DOWN_FLAG 2

#define SHIFTING_LIFT_LIFETIME_COUNT_DOWN 1

#define SHIFTING_LIFT_LIFETIME_RESET_ONE_RIDER 2

#define SHIFTING_LIFT_LIFETIME_RESET_ALL_RIDERS 3

class ShiftingLift : public ReactiveObject {
public:
    virtual ~ShiftingLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceStopped(s32 funcArgument);
    BOOL AdvanceMoving(s32 funcArgument);
    BOOL AdvanceUntilEnoughRiders(s32 funcArgument);
    void AdvanceRotationToward(s16 targetAngle);
    s32 ScanRidersAndDefeatGroupTwo(s32 *offsetSum, s32 *diveFlag, s32 *contactFlags);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(ShiftingLiftFn newFunc, s32 funcArgument);

    /* 3f4 */ LiftDrawer mDrawer;
    /* 44c */ AngleLine mLine;
    /* 4bc */ ShiftingLiftFn mCurrentFunc;
    /* 4c4 */ s32 mKeepsLineOnRelease;
    /* 4c8 */ s16 mLifetimeFrameCount;
    /* 4ca */ s16 mLifetimeRemaining;
    /* 4cc */ u8 mMoveKind;
    /* 4cd */ u8 mRidersToStart;
    /* 4ce */ u8 mLifetimeKind;
    /* 4cf */ u8 mRidersToKeep;
    /* 4d0 */ u8 mDiveTimer;
    /* 4d1 */ u8 mUnk_4d1;
    /* 4d2 */ u8 mMovingDownTimer;
    /* 4d3 */ s8 mCurrentFuncStep;
    /* 4d4 */ u8 mIsMovingDown : 1;
    /* 4d5 */ u8 pad_4d5[3];
};
