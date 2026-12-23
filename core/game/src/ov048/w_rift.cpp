#include "ov048/w_rift.h"
#include "fixed12.h"
#include "ov048/common.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "types.h"
#include "main/plane_vector.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

Process *CreateWRift(void) {
    return new WRift();
}

BOOL LoadWRiftFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_KUSARI_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_RIFT_NSBMD, 0);
    return TRUE;
}

BOOL WRift::TryCreateModelsOrLocateTexture() {
    if (mModels[0].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_KUSARI_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    return mModels[1].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_RIFT_NSBMD), 0, 0) != 0;
}

BOOL WRift::SetCurrentFunc(WRiftFn newFunc, s32 funcArgument) {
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

void WRift::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

s32 WRift::ComputeRestoringAcceleration() {
    s32 acceleration = -mTiltAngle >> 8;
    if (acceleration < -64) {
        acceleration = -64;
    } else if (acceleration > 64) {
        acceleration = 64;
    }
    return acceleration;
}

void WRift::UpdateAccelerationsFromRiders() {
    LineAttachment *attachment = mLine.mFirstRider;
    s32 offsetAccelerationDelta = 0;
    s32 angleAccelerationDelta = 0;
    while (attachment != NULL) {
        ColliderObject *owner = attachment->mOwner;
        if (owner->mGroup == 1) {
            s32 horizontalDelta = mPos.x - owner->mPos.x >> 12;
            angleAccelerationDelta = angleAccelerationDelta + (192 * horizontalDelta >> 8);
            offsetAccelerationDelta = offsetAccelerationDelta - 0x155;
        }
        attachment = attachment->mNextObject;
    }

    s32 acceleration = mAngleAcceleration + angleAccelerationDelta;
    if (acceleration < -64) {
        acceleration = -64;
    } else if (acceleration > 64) {
        acceleration = 64;
    }
    mAngleAcceleration = acceleration;
    s32 newOffsetAcceleration = mOffsetAccelerationY + offsetAccelerationDelta;
    if (newOffsetAcceleration < -0x2000) {
        newOffsetAcceleration = -0x2000;
    } else if (newOffsetAcceleration > 0x2000) {
        newOffsetAcceleration = 0x2000;
    }
    mOffsetAccelerationY = newOffsetAcceleration;
}

void WRift::DecayAngleSpeedAndTiltTowardZero() {
    s32 newSpeed = mAngleSpeed - (mAngleSpeed >> 5);
    mAngleSpeed = newSpeed;
    if (newSpeed <= -8) {
        return;
    }
    if (newSpeed >= 8) {
        return;
    }
    s32 angle = mTiltAngle;
    if (angle < 0) {
        mTiltAngle = angle + 8;
        if (mTiltAngle > 0) {
            mTiltAngle = 0;
        }
    } else if (angle > 0) {
        mTiltAngle = angle - 8;
        if (mTiltAngle < 0) {
            mTiltAngle = 0;
        }
    }
}

void WRift::DecayOffsetSpeedAndOffsetTowardZero() {
    s32 newSpeed = mOffsetSpeedY - (mOffsetSpeedY >> 5);
    mOffsetSpeedY = newSpeed;
    if (newSpeed <= -256) {
        return;
    }
    if (newSpeed >= 256) {
        return;
    }
    if (mOffsetY < 0) {
        mOffsetY = mOffsetY + 256;
        if (mOffsetY > 0) {
            mOffsetY = 0;
        }
    } else if (mOffsetY > 0) {
        mOffsetY = mOffsetY - 256;
        if (mOffsetY < 0) {
            mOffsetY = 0;
        }
    }
}

void WRift::UpdateOffsetAndPosY() {
    s32 newSpeed = mOffsetSpeedY + mOffsetAccelerationY;
    if (newSpeed < -0x2000) {
        newSpeed = -0x2000;
    } else if (newSpeed > 0x2000) {
        newSpeed = 0x2000;
    }
    mOffsetSpeedY = newSpeed;
    DecayOffsetSpeedAndOffsetTowardZero();
    s32 newOffset = mOffsetY + newSpeed;
    if (newOffset < -0x20000) {
        newOffset = -0x20000;
    } else if (newOffset > 0x20000) {
        newOffset = 0x20000;
    }
    mOffsetY = newOffset;
    mPos.y = newOffset + mHomeY;
    s32 acceleration = -mOffsetY >> 5;
    if (acceleration < -0x2000) {
        acceleration = -0x2000;
    } else if (acceleration > 0x2000) {
        acceleration = 0x2000;
    }
    mOffsetAccelerationY = acceleration;
}

BOOL WRift::AdvanceTiltState(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        s32 newSpeed = mAngleSpeed + mAngleAcceleration;
        if (newSpeed < -127) {
            newSpeed = -127;
        } else if (newSpeed > 127) {
            newSpeed = 127;
        }
        mAngleSpeed = newSpeed;
        DecayAngleSpeedAndTiltTowardZero();
        mTiltAngle = mTiltAngle + mAngleSpeed;
        s32 limit = mTiltAngleLimit;
        if (mTiltAngle > limit) {
            mTiltAngle = limit;
        } else if (mTiltAngle < -limit) {
            mTiltAngle = -limit;
        }
        mAngleAcceleration = ComputeRestoringAcceleration();
        mRotation.mAngleZ = mTiltAngle;
        UpdateOffsetAndPosY();
        UpdateAccelerationsFromRiders();
    }
    return TRUE;
}

s32 WRift::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mHomeY = mPos.y;
    mOffsetY = 0;
    mOffsetSpeedY = 0;
    mOffsetAccelerationY = 0;
    mTiltAngleLimit = gWRiftTiltAngleLimits[mCreationParam & 3];
    mAngleSpeed = 0;
    mTiltAngle = 0;
    mAngleAcceleration = ComputeRestoringAcceleration();
    mCurrentFunc = 0;
    SetCurrentFunc(&WRift::AdvanceTiltState, 0);
    mLine.SetupFromArgs(this, 0, 0, 0, 0x64000, -0x64000, 0, 0, NULL);
    mLine.AddToList();
    return TRUE;
}

BOOL WRift::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mLine.mAngle = mTiltAngle;
    mLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 WRift::DrawObject() {
    {
        Vector modelOnePosition(mPos);
        modelOnePosition.z = modelOnePosition.z + 0x1000;
        WriteTranslationMatrix(&gScratchMatrix, modelOnePosition.x, modelOnePosition.y, modelOnePosition.z);
        ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
        mModels[1].mDrawMatrix = gScratchMatrix;
        mModels[1].DrawWithScale(&mScale);
    }
    Vector modelZeroPosition(mPos);
    modelZeroPosition.y = modelZeroPosition.y - 0x4000;
    WriteTranslationMatrix(&gScratchMatrix, modelZeroPosition.x, modelZeroPosition.y, modelZeroPosition.z);
    mModels[0].mDrawMatrix = gScratchMatrix;
    mModels[0].DrawWithScale(&mScale);
    return TRUE;
}

s32 WRift::Release() {
    mLine.RemoveFromList();
    return TRUE;
}

void WRift::WriteLeftAndRightX(s32 *leftX, s32 *rightX) {
    s32 halfWidth = MUL_FIXED12_ROUNDED(FX_SinCosTable_[(((u16) mTiltAngle >> 4) << 1) + 1], 0x60000);
    *rightX = mPos.x + halfWidth;
    *leftX = mPos.x - halfWidth;
}

ProcessKindRecord gWRiftRecord = {{CreateWRift, 0xa9, 0xd0}, LoadWRiftFiles};

const u16 gWRiftTiltAngleLimits[4] = {0x2a00, 0x1500, 0xa80, 0x540};
