#include "ov054/falling_block.h"
#include "main/save_blocks.h"
#include "ov054/common.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/main_oam_entries.h"
#include "ov000/tile_map_view_ov000.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "timing.h"
#include "func_step.h"

BoundsRecord gFallingBlockBoundsRecord = {-0x8000, 0x10000, 0x8000, 0x8000, FallingBlock::RecordPlayerContactSlot,
                                          NULL,    NULL};

ProcessKindRecord gFallingBlockRecord = {{CreateFallingBlock, 0x47, 0x53}, NULL};

FallingBlockFn gFallingBlockDefaultFuncEntry = &FallingBlock::AdvanceJitterThenFall;

Process *CreateFallingBlock(void) {
    return new FallingBlock;
}

BOOL FallingBlock::SetCurrentFunc(FallingBlockFn *newFuncEntry) {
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

void FallingBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gFallingBlockDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void FallingBlock::RecordPlayerContactSlot(FallingBlock *block, ReactiveObject *contactObject) {
    BOOL isPlayerGroup = contactObject->mGroup == 1;
    if (isPlayerGroup == 0) {
        return;
    }
    s8 slot = contactObject->mOwnerSlot;
    block->mContactSlots[slot] = slot;
    block->mContactTimer = 4;
}

void FallingBlock::UpdateContactTimerAndEnd() {
    if (mContactSlots[0] >= 0 || mContactSlots[1] >= 0) {
        mContactTimer = 4;
    }
    if (mContactSlots[0] != -1) {
        return;
    }
    if (mContactSlots[1] != -1) {
        return;
    }
    if (mVerticalAcceleration != 0) {
        return;
    }
    if (mContactTimer != 0) {
        mContactTimer -= 1;
        return;
    }
    gTileMapView->WriteTileValueFromTable((mPos.x - 0x8000) >> 12, -((mPos.y + 0x10000) >> 12), 9, 0);
    this->RequestEnd();
}

BOOL FallingBlock::AdvanceJitterThenFall() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mFallTimer = 0x70;
        mOffsetX = 0;
    } else if (step != FUNC_STEP_EXIT) {
        UpdateContactTimerAndEnd();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mFallTimer < 0x50) {
            if (mFallTimer == 0x40) {
                mVerticalAcceleration = -0x300;
                mOffsetX = 0;
            }
            if (mVerticalAcceleration == 0) {
                if ((gCourseFrames & 2) != 0) {
                    mOffsetX ^= 0x1000;
                }
            } else {
                if (RefreshFallSlowdown(&mPos, -0x300) == 0) {
                    mTargetVelocity.y = -0x2000;
                }
                AddCrossingRippleAndEmitters(mPos, &mPrevPos, mRippleAmplitudeIndex, 1);
            }
        }
    }
    return TRUE;
}

s32 FallingBlock::TryInitOnCreate() {
    mPos.x += 0x8000;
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
    mBounds.InitFromRecord(this, &gFallingBlockBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.mScanFlags = BOUNDS_SCAN_FLAG_SKIP_AFTER_TILE_TOP_HIT | BOUNDS_SCAN_FLAG_NO_UNDERSIDE_CONTACT |
                         BOUNDS_SCAN_FLAG_NO_SIDE_CONTACT;
    mBounds.AddToList();
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x2000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = 0;
    mContactTimer = 4;
    mEndBoundsSize.mX = 0x10;
    mEndBoundsSize.mY = 0x10;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 8;
    mViewBoundsSize.mX = 0x10;
    mViewBoundsSize.mY = 0x10;
    SetCurrentFunc(&gFallingBlockDefaultFuncEntry);
    FallingBlock::DrawObject();
    return 1;
}

BOOL FallingBlock::AdvanceNormalState() {
    if (mFallTimer != 0) {
        mFallTimer -= 1;
    }
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 FallingBlock::DrawObject() {
    AddMainOamEntriesScrolled(gFallingBlockEntryList, mPos.x + mOffsetX, mPos.y + 0x8000, 0x10, 0, 0, NULL, 0, NULL, 0);
    return 1;
}

void FallingBlock::AdvanceVisualsAfterMove() {}

s32 FallingBlock::Release() {
    mBounds.RemoveFromList();
    return 1;
}
