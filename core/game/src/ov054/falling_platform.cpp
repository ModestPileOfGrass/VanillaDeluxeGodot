#include "ov054/falling_platform.h"
#include "main/save_blocks.h"
#include "ov054/common.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/main_oam_entries.h"
#include "timing.h"
#include "func_step.h"

BoundsRecord gFallingPlatformBoundsRecord = {-0x10000, 0x10000, 0x10000, 0x8000, NULL, NULL, NULL};

ProcessKindRecord gFallingPlatformRecord = {{CreateFallingPlatform, 0x48, 0x54}, NULL};

FallingPlatformFn gFallingPlatformDefaultFuncEntry = &FallingPlatform::AdvanceJitterThenFall;

Process *CreateFallingPlatform(void) {
    return new FallingPlatform;
}

BOOL FallingPlatform::SetCurrentFunc(FallingPlatformFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void FallingPlatform::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gFallingPlatformDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL FallingPlatform::AdvanceJitterThenFall() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mOffsetX = 0;
        mFallTimer = 11;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u16 timer = mFallTimer;
        if (timer != 0) {
            if (timer == 1) {
                mVerticalAcceleration = -0x300;
                mOffsetX = 0;
            } else if (mVerticalAcceleration == 0) {
                if ((gCourseFrames & 2) != 0) {
                    mOffsetX ^= 0x1000;
                }
            }
        } else {
            if (RefreshFallSlowdown(&mPos, -0x300) == 0) {
                mTargetVelocity.y = -0x2000;
            }
            AddCrossingRippleAndEmitters(mPos, &mPrevPos, mRippleAmplitudeIndex, 1);
        }
    }
    return TRUE;
}

s32 FallingPlatform::TryInitOnCreate() {
    mPos.x += 0x10000;
    mPos.y -= 0x10000;
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBounds.InitFromRecord(this, &gFallingPlatformBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mScanFlags = BOUNDS_SCAN_FLAG_NO_UNDERSIDE_CONTACT | BOUNDS_SCAN_FLAG_NO_SIDE_CONTACT;
    mBounds.AddToList();
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x10;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 0x20;
    mViewBoundsSize.mY = 0x10;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x2000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = 0;
    mUnk_47c[0] = -1;
    mUnk_47c[1] = -1;
    SetCurrentFunc(&gFallingPlatformDefaultFuncEntry);
    FallingPlatform::DrawObject();
    return 1;
}

BOOL FallingPlatform::AdvanceNormalState() {
    if (mFallTimer != 0) {
        mFallTimer -= 1;
    }
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mUnk_47c[0] = -1;
    mUnk_47c[1] = -1;
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 FallingPlatform::DrawObject() {
    AddMainOamEntriesScrolled(gFallingPlatformEntryList, mPos.x + mOffsetX, mPos.y + 0x10000, 0x10, 0, 0, NULL, 0, NULL,
                              0);
    return 1;
}

s32 FallingPlatform::Release() {
    mBounds.RemoveFromList();
    return 1;
}
