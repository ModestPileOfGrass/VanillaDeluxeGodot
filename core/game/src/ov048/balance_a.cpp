#include "ov048/balance_a.h"
#include "main/sound_requests.h"
#include "ov048/common.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "types.h"
#include "main/plane_vector.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gBalanceARecord = {{CreateBalanceA, 0xaa, 0xd1}, LoadBalanceANsbmd};

Process *CreateBalanceA(void) {
    return new BalanceA();
}

BOOL LoadBalanceANsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BALANCEA_NSBMD, 0);
    return TRUE;
}

BOOL BalanceA::TryCreateModelsOrLocateTexture() {
    return mBalanceANsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_BALANCEA_NSBMD), 0, 0) != 0;
}

BOOL BalanceA::SetCurrentFunc(BalanceAFn newFunc, s32 funcArgument) {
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

void BalanceA::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void BalanceA::UpdateTiltSpeed() {
    s32 tiltSpeedDelta = 0;
    LineAttachment *riderAttachment = mRiderLine.mFirstRider;
    while (riderAttachment != NULL) {
        ColliderObject *riderObject = riderAttachment->mOwner;
        LineAttachment *nextRiderAttachment = riderAttachment->mNextObject;
        if (riderObject->mGroup == 1) {
            tiltSpeedDelta = tiltSpeedDelta + ((mPos.x - riderObject->mPos.x) >> 13);
        }
        riderAttachment = nextRiderAttachment;
    }
    if (tiltSpeedDelta < -64) {
        tiltSpeedDelta = -64;
    } else if (tiltSpeedDelta > 64) {
        tiltSpeedDelta = 64;
    }
    s32 newTiltSpeed = mTiltSpeed + tiltSpeedDelta;
    if (newTiltSpeed < -96) {
        newTiltSpeed = -96;
    } else if (newTiltSpeed > 96) {
        newTiltSpeed = 96;
    }
    mTiltSpeed = newTiltSpeed;
}

BOOL BalanceA::AdvanceTiltState(s32 funcArgument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentStep + 1;
    } else if (currentStep != FUNC_STEP_EXIT) {
        mTiltAngle = mTiltAngle + mTiltSpeed;
        if (mTiltAngle <= -0x2a00) {
            mTiltAngle = -0x2a00;
            SetCurrentFunc(&BalanceA::AdvanceFallState, 0);
        } else if (mTiltAngle >= 0x2a00) {
            mTiltAngle = 0x2a00;
            SetCurrentFunc(&BalanceA::AdvanceFallState, 0);
        }
        mRotation.mAngleZ = mTiltAngle;
        UpdateTiltSpeed();
        s32 previousTiltAngle = mPrevTiltAngle;
        s32 currentTiltAngle = mTiltAngle;
        if ((previousTiltAngle >= 0 && currentTiltAngle < 0) || (previousTiltAngle <= 0 && currentTiltAngle > 0)) {
            StartSoundId(SE_OBJ_UKISHIMA_S, &mPos);
        }
        mPrevTiltAngle = mTiltAngle;
    }
    return TRUE;
}

BOOL BalanceA::AdvanceFallState(s32 funcArgument) {
    s8 currentStep = mCurrentFuncStep;
    if (currentStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentStep + 1;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x2000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
    } else if (currentStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
    }
    return TRUE;
}

s32 BalanceA::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mPendingReactions = 1;
    mScale.x = 0x2000;
    mScale.y = 0x2000;
    mScale.z = 0x2000;
    mPos.z = 0;
    mTiltSpeed = 0;
    mTiltAngle = 0;
    mPrevTiltAngle = mTiltAngle;
    mCurrentFunc = 0;
    SetCurrentFunc(&BalanceA::AdvanceTiltState, 0);
    mRiderLine.SetupFromArgs(this, 0, 0, 0x26000, 0x24000, -0x24000, 0, 0, NULL);
    mRiderLine.AddToList();
    return 1;
}

BOOL BalanceA::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mRiderLine.mAngle = mTiltAngle;
    mRiderLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 BalanceA::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mBalanceANsbmd.mDrawMatrix = gScratchMatrix;
    mBalanceANsbmd.DrawWithScale(&mScale);
    return 1;
}

s32 BalanceA::Release() {
    mRiderLine.RemoveFromList();
    return 1;
}
