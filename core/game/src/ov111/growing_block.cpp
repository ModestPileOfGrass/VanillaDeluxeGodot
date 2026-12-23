#include "ov111/growing_block.h"
#include "main/sound_requests.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/reactive_object.h"
#include "ov000/tile_contact_find.h"
#include "main/main_oam_entries.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "ov011/common.h"
#include "main/common.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/common.h"
#include "itcm/tile_contact_itcm.h"
#include "main/second_startup_screen.h"
#include "ov010/content_block.h"
#include "ov010/bumping_block.h"
#include "main/sound_ids.h"
#include "func_step.h"

inline BOOL GrowingBlock::IsCurrentFuncEntryEqual(GrowingBlockFn *funcEntry) {
    return mCurrentFuncEntry == funcEntry;
}

GrowingBlockFn gGrowingBlockUntilBumpFuncEntry = &GrowingBlock::AdvanceUntilBump;
GrowingBlockFn gGrowingBlockHandler = &GrowingBlock::AdvanceBumpUp;
GrowingBlockFn gGrowingBlockHoldFuncEntry = &GrowingBlock::AdvanceHoldThenShrink;

Process *CreateGrowingBlock(void) {
    return new GrowingBlock;
}

BOOL GrowingBlock::SetCurrentFunc(GrowingBlockFn *newFuncEntry) {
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

void GrowingBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gGrowingBlockHandler);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL GrowingBlock::StartBumpUpIfBumped() {
    if (mBumpActive != 0) {
        mUnk_4d7 = 0;
        s8 strikerSlot = mStrikerSlots[0];
        if (strikerSlot != -1) {
            mUnk_4d7 = strikerSlot;
        }
        strikerSlot = mStrikerSlots[1];
        if (strikerSlot != -1) {
            mUnk_4d7 = strikerSlot;
        }
        if (IsCurrentFuncEntryEqual(&gGrowingBlockHoldFuncEntry) ||
            IsCurrentFuncEntryEqual(&gGrowingBlockUntilBumpFuncEntry)) {
            if (mTimer == 0) {
                mUnk_4c0 = mScale.y & -0x1000;
            }
            SetCurrentFunc(&gGrowingBlockHandler);
        }
        StartSoundId(SE_PLY_HIT_BLOCK, &mPos);
    }
    KnockBackContactSlots();
    return FALSE;
}

void GrowingBlock::UpdateBoundsFromHeight() {
    mBoundsRecord.mTop = mHeight + 0x10000;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
}

BOOL GrowingBlock::AdvanceUntilBump() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        StartBumpUpIfBumped();
    }
    return TRUE;
}

BOOL GrowingBlock::AdvanceBumpUp() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mVelocity.y = 0x2800;
        mTimer = 0x100;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mHeightLevel = mHeight >> 16;
        mLevelBeforeBump = mHeightLevel;
        s32 volume = (u8) mHeightLevel;
        if (mHeightLevel >= 3) {
            volume = 2;
        }
        StartSoundIdWithVolume(SE_OBJ_BLOCK_EXTEND, &mPos, volume);
        mHeightLevel = mHeightLevel + 1;
        if (mHeightLevel >= 3) {
            mHeightLevel = 3;
        }
        mBumpingUp = 1;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y - 0x400;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        if (mLevelBeforeBump != mHeightLevel) {
            if (mVelocity.y > 0) {
                mBumpScale.mX = mBumpScale.mX + 0xe0;
                if (mBumpScale.mX >= 0x1480) {
                    mBumpScale.mX = 0x1480;
                }
            } else {
                mBumpActive = 0;
                mBumpScale.mX = mBumpScale.mX - 0xe0;
                if (mBumpScale.mX <= 0x1000) {
                    mBumpScale.mX = 0x1000;
                }
            }
            mBumpScale.mY = mBumpScale.mX;
        }
        AdvancePosByVelocity();
        StartBumpUpIfBumped();
        mHeight = mHeight + 0x2000;
        if (mHeight >= gHeightLimits[mHeightLevel]) {
            mHeight = gHeightLimits[mHeightLevel];
        }
        if (mHomeY >= mPos.y) {
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            mBumpingUp = 0;
            if (mKeepsHeight == 0) {
                mPos.y = mHomeY;
                SetCurrentFunc(&gGrowingBlockHoldFuncEntry);
            } else if (mHeightLevel == 3) {
                mPos.y = mHomeY;
                RequestEnd();
                PlaneVector tilePos;
                tilePos.mX = mPos.x - 0x8000;
                tilePos.mY = mPos.y + 0x10000;
                for (s32 tileIndex = 0; tileIndex < 4; tileIndex++) {
                    gTileMapView->WriteTileValueFromTable(tilePos.mX >> 12, -(tilePos.mY >> 12), 1, 0);
                    tilePos.mY = tilePos.mY + 0x10000;
                }
            } else {
                mPos.y = mHomeY;
                SetCurrentFunc(&gGrowingBlockHoldFuncEntry);
            }
        }
        UpdateBoundsFromHeight();
    }
    return TRUE;
}

BOOL GrowingBlock::AdvanceHoldThenShrink() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        if (mKeepsHeight == 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
                StartBumpUpIfBumped();
            } else {
                mHeight = mHeight - 0x2000;
                if (mHeight <= 0) {
                    mHeight = 0;
                    SetCurrentFunc(&gGrowingBlockUntilBumpFuncEntry);
                } else {
                    StartBumpUpIfBumped();
                }
            }
        } else {
            StartBumpUpIfBumped();
        }
        UpdateBoundsFromHeight();
    }
    return TRUE;
}

s32 GrowingBlock::TryInitOnCreate() {
    mKeepsHeight = mCreationParam & 0xf;
    mHomeY = mPos.y;
    mUnk_4c0 = 0x1000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBumpingUp = 0;
    mHeightLevel = 0;
    mHeight = 0;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBoundsRecord.mTopContactFunc = BumpingBlock::RecordContactSlotAndStrikeObject;
    mBoundsRecord.mUndersideContactFunc = (BoundsContactFn) BumpingBlock::RecordStrikerSlotAndStartBump;
    mBoundsRecord.mSideContactFunc = NULL;
    mBoundsRecord.mLeft = -0x8000;
    mBoundsRecord.mTop = 0x10000;
    mBoundsRecord.mRight = 0x8000;
    mBoundsRecord.mBottom = 0;
    mBounds.InitFromRecord(this, &mBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.AddToList();
    ResetBumpState();
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x40;
    mUnk_4c4 = 0x8000;
    mBumpScale.mX = 0x1000;
    mBumpScale.mY = 0x1000;
    SetCurrentFunc(&gGrowingBlockUntilBumpFuncEntry);
    return 1;
}

BOOL GrowingBlock::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mBumpActive = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    if (IsCurrentFuncEntryEqual(&gGrowingBlockUntilBumpFuncEntry)) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

s32 GrowingBlock::DrawObject() {
    Vector drawPos;
    Rotation rotation(mRotation);
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    CallWrapPositionFunc(&drawPos, &rotation, 1);
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[mBumpingUp + 19], drawPos.x, drawPos.y + 0x8000, 0x20, 0, 0,
                              &mBumpScale, 0, NULL, 0);
    for (s32 height = mHeight; height > 0; height -= 0x10000) {
        drawPos.x = mPos.x;
        drawPos.y = mPos.y + height;
        CallWrapPositionFunc(&drawPos, &rotation, 1);
        AddMainOamEntriesScrolled(gFileTableSlot9Tables5[19], drawPos.x, drawPos.y + 0x8000, 0x20, 0, 0, NULL, 0, NULL,
                                  0);
    }
    return 1;
}

s32 GrowingBlock::Release() {
    mBounds.RemoveFromList();
    return 1;
}

ProcessKindRecord gGrowingBlockRecord = {{CreateGrowingBlock, 0x52, 0x68}, 0};
const s32 gHeightLimits[4] = {0, 0x10000, 0x20000, 0x30000};
