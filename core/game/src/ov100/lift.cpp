#include "autoload_2/process_create_delete.h"
#include "ov000/reactive_object.h"
#include "fixed12.h"
#include "main/sub_screen_animation.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "ov100/common.h"
#include "ov010/common.h"
#include "ov010/slot_player.h"
#include "main/smoothed_value.h"
#include "ov100/lift_line_set.h"
#include "ov100/lift.h"
#include "angle.h"
#include "func_step.h"

BOOL Lift::SetCurrentFunc(LiftFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Lift::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void Lift::InitScale() {
    mScaleFactor = 0;
    mScaleAmplitude = 0x1000;
    mScaleAngle = 0;
    mScaleState = LIFT_SCALE_STATE_HIDDEN;
}

void Lift::AdvanceScale() {
    if (mScaleState == LIFT_SCALE_STATE_WAVE) {
        s16 amplitude = mScaleAmplitude;
        s32 nextAmplitude = amplitude - ((amplitude >> 4) + 0x80);
        if (nextAmplitude < 0) {
            nextAmplitude = 0;
        }
        s32 scaleValue;
        if (nextAmplitude == 0) {
            mScaleState = LIFT_SCALE_STATE_FULL;
            scaleValue = 0x1000;
        } else {
            u16 nextAngle = mScaleAngle + 0x1000;
            mScaleAngle = nextAngle;
            s32 swingOffset = MUL_FIXED12_ROUNDED(nextAmplitude, FX_CosIdx(nextAngle));
            scaleValue = 0x1000;
            scaleValue -= swingOffset;
        }
        mScaleAmplitude = nextAmplitude;
        mScaleFactor = scaleValue;
        mScale.x = scaleValue;
        mScale.y = scaleValue;
        mScale.z = scaleValue;
    } else if (mScaleState == LIFT_SCALE_STATE_SHRINK) {
        s32 shrunkScale = mScaleFactor - 0x1c0;
        if (shrunkScale <= 0x200) {
            shrunkScale = 0;
            mScaleState = LIFT_SCALE_STATE_HIDDEN;
        }
        mScaleFactor = shrunkScale;
        mScale.x = shrunkScale;
        mScale.y = shrunkScale;
        mScale.z = shrunkScale;
    }
}

void Lift::StartScaleWave() {
    mScaleFactor = 0;
    mScaleAmplitude = 0x1000;
    mScaleAngle = ANGLE_EIGHTH_TURN;
    mScaleState = LIFT_SCALE_STATE_WAVE;
}

void Lift::StartScaleShrink() {
    if (mScaleFactor != 0) {
        mScaleState = LIFT_SCALE_STATE_SHRINK;
    } else {
        mScaleState = LIFT_SCALE_STATE_HIDDEN;
    }
}

void Lift::SetFullScale() {
    mScaleFactor = 0x1000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mScaleState = LIFT_SCALE_STATE_FULL;
}

void Lift::UpdateFollowerSpeed() {
    TileFollower *follower = &mTileFollower;
    s32 angleSpeed = mAnglePerCall;
    s32 followerSpeed;
    switch (follower->mHandlerKind) {
        case TILE_FOLLOWER_HANDLER_DIAGONAL_RISE:
            if (angleSpeed < 0) {
                followerSpeed = angleSpeed * -10;
            } else {
                followerSpeed = angleSpeed * -21;
            }
            break;
        case TILE_FOLLOWER_HANDLER_DIAGONAL_LOWER:
            if (angleSpeed < 0) {
                followerSpeed = angleSpeed * -21;
            } else {
                followerSpeed = angleSpeed * -10;
            }
            break;
        default:
            followerSpeed = angleSpeed * -14;
            break;
    }
    follower->SetSpeedWithDirection(followerSpeed);
}

void Lift::ResetToHomeAndStartScaleWave() {
    TileFollower *follower = &mTileFollower;
    mPos.x = mHomePos.x;
    mPos.y = mHomePos.y;
    mPos.z = mHomePos.z;
    mRotation.mAngleZ = 0;
    mStopIndex = 0;
    {
        PlaneVector followerPos(mPos.x, mPos.y);
        follower->InitAtPosWithSpeed(&followerPos, 0, 1);
    }
    if (mStartOnLeftTile != 0) {
        follower->StartOnLeftTileOrFall();
    }
    mIsActive = 1;
    StartScaleWave();
}

void Lift::StartHide() {
    mIsActive = 0;
    StartScaleShrink();
}

s32 Lift::GetSideBalance() {
    s32 balance = 0;
    SlotPlayer **rider = UpdateRiders();
    SlotPlayer **ridersEnd = rider + 2;
    do {
        if (*rider != NULL) {
            if ((*rider)->mPos.x - mPos.x < 0) {
                balance += 8;
            } else {
                balance -= 8;
            }
        }
        rider++;
    } while (rider < ridersEnd);
    return balance;
}

BOOL Lift::AdvanceHiddenBeforeSpin(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartHide();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            ResetToHomeAndStartScaleWave();
            SetCurrentFunc(&Lift::AdvanceSpin, 0);
        }
    }
    return TRUE;
}

BOOL Lift::AdvanceSpin(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        BOOL isFlagOff = FALSE;
        if (mIsFlagControlled != 0) {
            isFlagOff = !(gFlags & mFlagMask);
        }
        if (isFlagOff != 0) {
            SetCurrentFunc(&Lift::AdvanceHiddenBeforeSpin, 0);
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ + mAnglePerCall;
        }
    }
    UpdateFollowerSpeed();
    return TRUE;
}

BOOL Lift::AdvanceHiddenBeforePauseForward(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartHide();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            ResetToHomeAndStartScaleWave();
            SetCurrentFunc(&Lift::AdvancePauseForward, 0);
        }
    }
    return TRUE;
}

BOOL Lift::AdvancePauseForward(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mPauseRemaining = mPauseMax;
    } else if (step != FUNC_STEP_EXIT) {
        BOOL isFlagOff = FALSE;
        if (mIsFlagControlled != 0) {
            isFlagOff = !(gFlags & mFlagMask);
        }
        if (isFlagOff != 0) {
            SetCurrentFunc(&Lift::AdvanceHiddenBeforePauseForward, 0);
        } else {
            mPauseRemaining = mPauseRemaining - 1;
            if (mPauseRemaining == 0) {
                SetCurrentFunc(&Lift::AdvanceStepForward, 0);
            }
        }
    }
    return TRUE;
}

BOOL Lift::AdvanceStepForward(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        UpdateFollowerSpeed();
        const StopTable *stopTable = mTable;
        mStopIndex = mStopIndex + 1;
        if (mStopIndex >= stopTable->mCount) {
            mStopIndex = 0;
        }
    } else if (step == FUNC_STEP_EXIT) {
        mTileFollower.SetSpeedWithDirection(0);
    } else {
        BOOL isFlagOff = FALSE;
        if (mIsFlagControlled != 0) {
            isFlagOff = !(gFlags & mFlagMask);
        }
        if (isFlagOff != 0) {
            SetCurrentFunc(&Lift::AdvanceHiddenBeforePauseForward, 0);
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ + mAnglePerCall;
            const StopRecord *stopRecord = mTable->mRecords + mStopIndex;
            u16 stopAngle = stopRecord->mAngle;
            s16 angleRemaining = stopAngle - mRotation.mAngleZ;
            if (angleRemaining <= 0) {
                mRotation.mAngleZ = stopAngle;
                SetCurrentFunc(&Lift::AdvancePauseForward, 0);
            } else {
                UpdateFollowerSpeed();
            }
        }
    }
    return TRUE;
}

BOOL Lift::AdvanceHiddenBeforePauseBackward(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartHide();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            ResetToHomeAndStartScaleWave();
            SetCurrentFunc(&Lift::AdvancePauseBackward, 0);
        }
    }
    return TRUE;
}

BOOL Lift::AdvancePauseBackward(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mPauseRemaining = mPauseMax;
    } else if (step != FUNC_STEP_EXIT) {
        BOOL isFlagOff = FALSE;
        if (mIsFlagControlled != 0) {
            isFlagOff = !(gFlags & mFlagMask);
        }
        if (isFlagOff != 0) {
            SetCurrentFunc(&Lift::AdvanceHiddenBeforePauseBackward, 0);
        } else {
            mPauseRemaining = mPauseRemaining - 1;
            if (mPauseRemaining == 0) {
                SetCurrentFunc(&Lift::AdvanceStepBackward, 0);
            }
        }
    }
    return TRUE;
}

BOOL Lift::AdvanceStepBackward(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        UpdateFollowerSpeed();
        u8 stopIndex = mStopIndex;
        if (stopIndex == 0) {
            stopIndex = mTable->mCount;
        }
        mStopIndex = stopIndex - 1;
    } else if (step == FUNC_STEP_EXIT) {
        mTileFollower.SetSpeedWithDirection(0);
    } else {
        BOOL isFlagOff = FALSE;
        if (mIsFlagControlled != 0) {
            isFlagOff = !(gFlags & mFlagMask);
        }
        if (isFlagOff != 0) {
            SetCurrentFunc(&Lift::AdvanceHiddenBeforePauseBackward, 0);
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ + mAnglePerCall;
            const StopRecord *stopRecord = mTable->mRecords + mStopIndex;
            u16 stopAngle = stopRecord->mAngle;
            s16 angleRemaining = stopAngle - mRotation.mAngleZ;
            if (angleRemaining >= 0) {
                mRotation.mAngleZ = stopAngle;
                SetCurrentFunc(&Lift::AdvancePauseBackward, 0);
            } else {
                UpdateFollowerSpeed();
            }
        }
    }
    return TRUE;
}

BOOL Lift::AdvanceHiddenBeforeBalance(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        StartHide();
    } else if (step != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            ResetToHomeAndStartScaleWave();
            SetCurrentFunc(&Lift::AdvanceBalance, 0);
        }
    }
    return TRUE;
}

BOOL Lift::AdvanceBalance(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mAnglePerCall = 0;
    } else if (step != FUNC_STEP_EXIT) {
        BOOL isFlagOff = FALSE;
        if (mIsFlagControlled != 0) {
            isFlagOff = !(gFlags & mFlagMask);
        }
        if (isFlagOff != 0) {
            SetCurrentFunc(&Lift::AdvanceHiddenBeforeBalance, 0);
        } else {
            mAnglePerCall += (s16) GetSideBalance();
            s16 *angleSpeedPtr = &mAnglePerCall;
            if (mAnglePerCall < 0) {
                *angleSpeedPtr += 2;
                if (mAnglePerCall > 0) {
                    mAnglePerCall = 0;
                }
            } else {
                *angleSpeedPtr -= 2;
                if (mAnglePerCall < 0) {
                    mAnglePerCall = 0;
                }
            }
            if (mAnglePerCall < -0xa0) {
                mAnglePerCall = -0xa0;
            } else if (mAnglePerCall > 0xa0) {
                mAnglePerCall = 0xa0;
            }
            mRotation.mAngleZ = mRotation.mAngleZ + mAnglePerCall;
        }
    }
    UpdateFollowerSpeed();
    return TRUE;
}

const s16 gLiftStepAnglePerCall[2][2] = {{0x180, -0x180}, {0x300, -0x300}};
const u8 gLiftPauseFrameCounts[4] = {0x80, 0x40, 0, 0};
const s16 gLiftSpinAnglePerCall[2][2] = {{0x80, -0x80}, {0x100, -0x100}};

s32 Lift::TryInitOnCreate() {
    if (LiftLineSet::TryInitOnCreate() == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    InitScale();
    u32 param = mCreationParam;
    mPos.y = mPos.y - (((param & 0x10000000) >> 28) << 15);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mRotation.mAngleZ = 0;
    u8 isFlagControlled = gCreationFlagMask != 0;
    mIsFlagControlled = isFlagControlled;
    u32 startOnLeftTile = (param & 0x100000) >> 20;
    mStartOnLeftTile = startOnLeftTile;
    TileFollower *follower = &mTileFollower;
    if (startOnLeftTile != 0) {
        follower->StartOnLeftTileOrFall();
    }
    mCurrentFunc = 0;
    u32 liftKind = (param & 0x300) >> 8;
    u32 tableIndex = (param & 0x1000000) >> 24;
    switch (liftKind) {
        case LIFT_KIND_PAUSE: {  // PORT: braces, a jump may not skip an initializer
            mStopIndex = 0;
            mPauseMax = gLiftPauseFrameCounts[tableIndex];
            u32 directionBit = (param & 0x10000) >> 16;
            mAnglePerCall = gLiftStepAnglePerCall[tableIndex][directionBit];
            if (directionBit != 0) {
                if (isFlagControlled != 0) {
                    if ((gCreationFlagMask & gFlags) != 0) {
                        ResetToHomeAndStartScaleWave();
                        SetFullScale();
                        SetCurrentFunc(&Lift::AdvancePauseBackward, 0);
                    } else {
                        SetCurrentFunc(&Lift::AdvanceHiddenBeforePauseBackward, 0);
                    }
                } else {
                    ResetToHomeAndStartScaleWave();
                    SetFullScale();
                    SetCurrentFunc(&Lift::AdvancePauseBackward, 0);
                }
            } else {
                if (isFlagControlled != 0) {
                    if ((gCreationFlagMask & gFlags) != 0) {
                        ResetToHomeAndStartScaleWave();
                        SetFullScale();
                        SetCurrentFunc(&Lift::AdvancePauseForward, 0);
                    } else {
                        SetCurrentFunc(&Lift::AdvanceHiddenBeforePauseForward, 0);
                    }
                } else {
                    ResetToHomeAndStartScaleWave();
                    SetFullScale();
                    SetCurrentFunc(&Lift::AdvancePauseForward, 0);
                }
            }
            break;
        }
        case LIFT_KIND_BALANCE:
            if (isFlagControlled != 0) {
                if ((gCreationFlagMask & gFlags) != 0) {
                    ResetToHomeAndStartScaleWave();
                    SetFullScale();
                    SetCurrentFunc(&Lift::AdvanceBalance, 0);
                } else {
                    SetCurrentFunc(&Lift::AdvanceHiddenBeforeBalance, 0);
                }
            } else {
                ResetToHomeAndStartScaleWave();
                SetFullScale();
                SetCurrentFunc(&Lift::AdvanceBalance, 0);
            }
            break;
        default:
            mAnglePerCall = gLiftSpinAnglePerCall[tableIndex][(param & 0x10000) >> 16];
            if (isFlagControlled != 0) {
                if ((gCreationFlagMask & gFlags) != 0) {
                    ResetToHomeAndStartScaleWave();
                    SetFullScale();
                    SetCurrentFunc(&Lift::AdvanceSpin, 0);
                } else {
                    SetCurrentFunc(&Lift::AdvanceHiddenBeforeSpin, 0);
                }
            } else {
                ResetToHomeAndStartScaleWave();
                SetFullScale();
                SetCurrentFunc(&Lift::AdvanceSpin, 0);
            }
            break;
    }
    return TRUE;
}

BOOL Lift::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    TileFollower *follower = &mTileFollower;
    follower->AdvanceUnlessStopped();
    {
        PlaneVector followerPos = follower->GetPos();
        mPos.x = followerPos.mX;
        mPos.y = followerPos.mY;
    }
    AdvanceScale();
    return LiftLineSet::AdvanceNormalState();
}
