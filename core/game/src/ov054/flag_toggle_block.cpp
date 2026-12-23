#include "ov054/flag_toggle_block.h"
#include "main/smoothed_value.h"
#include "ov011/file_table_slot_entry_tables.h"
#include "ov011/common.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/main_oam_entries.h"
#include "ov010/content_block.h"
#include "ov010/bumping_block.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "func_step.h"

FlagToggleBlockFn gFlagToggleBlockTrackFlagFuncEntry = &FlagToggleBlock::AdvanceTrackFlag;
FlagToggleBlockFn gFlagToggleBlockBumpUpFuncEntry = &FlagToggleBlock::AdvanceBumpUp;
FlagToggleBlockFn gFlagToggleBlockBumpDownFuncEntry = &FlagToggleBlock::AdvanceBumpDown;

ProcessKindRecord gFlagToggleBlockRecord = {{CreateFlagToggleBlock, 0x56, 0x6d}, 0};

BoundsRecord gFlagToggleBlockBoundsRecord = {-0x9000,
                                             0x10000,
                                             0x8000,
                                             0,
                                             BumpingBlock::RecordContactSlotAndStrikeObject,
                                             (BoundsContactFn) BumpingBlock::RecordStrikerSlotAndStartBump,
                                             0};

const u8 gFlagToggleBlockImageIndices[4] = {7, 6, 0, 0};

Process *CreateFlagToggleBlock(void) {
    return new FlagToggleBlock;
}

BOOL FlagToggleBlock::SetCurrentFunc(FlagToggleBlockFn *newFuncEntry) {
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

void FlagToggleBlock::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gFlagToggleBlockTrackFlagFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

BOOL FlagToggleBlock::TryStartBump() {
    if (mBumpActive != 0 && mCurrentFuncEntry == &gFlagToggleBlockTrackFlagFuncEntry) {
        SetCurrentFunc(&gFlagToggleBlockBumpUpFuncEntry);
        return TRUE;
    }
    u8 contactKind = mContactKind;
    if (contactKind == BUMPING_BLOCK_CONTACT_GROUND_POUND_DIVE &&
        mCurrentFuncEntry == &gFlagToggleBlockTrackFlagFuncEntry) {
        SetCurrentFunc(&gFlagToggleBlockBumpDownFuncEntry);
        return TRUE;
    }
    if (contactKind == 1) {
        KnockBackContactSlots();
    }
    return FALSE;
}

BOOL FlagToggleBlock::AdvanceTrackFlag() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        TryStartBump();
        if ((mFlagMask & gFlags) != 0) {
            mIsFlagSet = 1;
        } else {
            mIsFlagSet = 0;
        }
    }
    return TRUE;
}

void FlagToggleBlock::ToggleFlag() {
    mUnk_4aa = 0;
    mSequenceIndex = 1;
    if ((mFlagMask & gFlags) != 0) {
        mIsFlagSet = 1;
    } else {
        mIsFlagSet = 0;
    }
    mIsFlagSet = mIsFlagSet ^ 1;
    if (mIsFlagSet == 0) {
        if (mFirstFlagHandle != 0) {
            WriteFlagAndFlagTimer(mFlagIndex, 0, 0, 0, 0);
        }
    } else {
        if (mFirstFlagHandle != 0) {
            WriteFlagAndFlagTimer(mFlagIndex, 0, 1, 0, 0);
        }
    }
}

BOOL FlagToggleBlock::AdvanceBumpUp() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        ToggleFlag();
        mVelocity.y = 0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y - 0x400;
        if (mVelocity.y <= -0x2000) {
            mVelocity.y = -0x2000;
        }
        if (mVelocity.y > 0) {
            mBumpScale.mX = mBumpScale.mX + 0x80;
            if (mBumpScale.mX >= 0x1480) {
                mBumpScale.mX = 0x1480;
            }
        } else {
            mBumpScale.mX = mBumpScale.mX - 0x80;
            if (mBumpScale.mX <= 0x1000) {
                mBumpScale.mX = 0x1000;
            }
        }
        mBumpScale.mY = mBumpScale.mX;
        AdvancePosByVelocity();
        if (mHomePosY >= mPos.y) {
            mPos.y = mHomePosY;
            mSlotLaunched[0] = 0;
            mSlotLaunched[1] = 0;
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            SetCurrentFunc(&gFlagToggleBlockTrackFlagFuncEntry);
            mSequenceIndex = 0;
        }
    }
    return TRUE;
}

BOOL FlagToggleBlock::AdvanceBumpDown() {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        ToggleFlag();
        mVelocity.y = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        mVelocity.y = mVelocity.y + 0x480;
        if (mVelocity.y >= 0x2000) {
            mVelocity.y = 0x2000;
        }
        if (mVelocity.y < 0) {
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
        AdvancePosByVelocity();
        if (mHomePosY <= mPos.y) {
            mPos.y = mHomePosY;
            mSlotLaunched[0] = 0;
            mSlotLaunched[1] = 0;
            mBumpScale.mX = 0x1000;
            mBumpScale.mY = 0x1000;
            SetCurrentFunc(&gFlagToggleBlockTrackFlagFuncEntry);
            mSequenceIndex = 0;
        }
    }
    return TRUE;
}

s32 FlagToggleBlock::TryInitOnCreate() {
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mBoundsScale.x = mScale.x;
    mBoundsScale.y = mScale.y;
    mBoundsScale.z = mScale.z;
    mBounds.InitFromRecord(this, &gFlagToggleBlockBoundsRecord, 0, 0, &mBoundsScale);
    mBounds.AddToList();
    mChainCount = 1;
    mHomePosY = mPos.y;
    ResetBumpState();
    SetCurrentFunc(&gFlagToggleBlockTrackFlagFuncEntry);
    mFlagMask = 0;
    u8 flagHandle = gCreationFlagHandles.mFlagHandleBytes[0];
    if (flagHandle != 0) {
        mFlagIndex = flagHandle - 1;
        mFlagMask = (u64) 1 << mFlagIndex;
        if ((mFlagMask & gFlags) != 0) {
            mIsFlagSet = 1;
        } else {
            mIsFlagSet = 0;
        }
    } else {
        mIsFlagSet = 0;
    }
    mSequenceIndex = 0;
    FlagToggleBlock::DrawObject();
    return 1;
}

s32 FlagToggleBlock::AdvanceOnExecute() {
    AdvanceCurrentFuncOrDefault();
    mBounds.RefreshBounds();
    mBumpActive = 0;
    mContactKind = 0;
    mContactSlots[0] = -1;
    mContactSlots[1] = -1;
    mStrikerSlots[0] = -1;
    mStrikerSlots[1] = -1;
    return 1;
}

s32 FlagToggleBlock::DrawObject() {
    AddMainOamEntriesScrolled(gFileTableSlot9Tables5[gFlagToggleBlockImageIndices[mSequenceIndex & 1]], mPos.x,
                              mPos.y + mBumpScale.mY * 8, 0x20, 0, 0, &mBumpScale, 0, NULL, 0);
    return 1;
}

s32 FlagToggleBlock::Release() {
    mBounds.RemoveFromList();
    return 1;
}
