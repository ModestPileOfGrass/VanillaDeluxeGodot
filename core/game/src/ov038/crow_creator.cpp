#include "ov038/crow.h"
#include "ov038/common.h"
#include "ov038/crow_creator.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "func_step.h"

ProcessKindRecord gCrowCreatorRecord = {{CreateCrowCreator, 0x9a, 0xb3}, LoadCrowFilesWrapper};

Process *CreateCrowCreator(void) {
    return new CrowCreator;
}

BOOL LoadCrowFilesWrapper(void) {
    LoadCrowFiles();
    return TRUE;
}

BOOL CrowCreator::SetCurrentFunc(CrowCreatorFn newFunc) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)();
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)();
    }
    return TRUE;
}

void CrowCreator::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

s32 CrowCreator::CreateChildAtViewEdgeAndSetBounds(SlotPlayer *slotObject) {
    Vector createPos;
    s8 slotIndex = slotObject->mOwnerSlot;
    Vector *slotViewVelocity = &gSlotViewVelocity[slotIndex];
    s32 viewVelocityX = slotViewVelocity->x;
    u8 signBit = (viewVelocityX & 0x80000000) >> 31;
    s32 viewWidth = gViewWidth[slotIndex];
    s32 viewLeft = gViewLeft[slotIndex];
    s32 halfWidth = viewWidth >> 1;
    createPos.x = viewLeft + halfWidth;
    createPos.x = createPos.x + gSignByDirection[signBit] * (halfWidth + 0x20000);
    createPos.y = mPos.y;
    createPos.z = 0x80000;
    ReactiveObject *createdObject =
        (ReactiveObject *) CreateWithStartValues(PROCESS_KIND_CROW, 0, &createPos, NULL, NULL, NULL);
    if (createdObject == NULL) {
        return 0;
    }
    createdObject->mEndBoundsSize.mX = 0x30;
    createdObject->mEndBoundsSize.mY = 0x30;
    createdObject->mBoundsOffset.mX = 0;
    createdObject->mBoundsOffset.mY = 0;
    createdObject->mViewBoundsSize.mX = 0x30;
    createdObject->mViewBoundsSize.mY = 0x30;
    return createdObject->mId;
}

BOOL CrowCreator::AdvanceCreateWhileInRect() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mChildId = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        SlotPlayer *slotObject = GetCurrentSlotObject();
        if (slotObject == NULL) {
            RequestEndAndAdjustEntry(0);
            return TRUE;
        }
        if (mContainingRectId != slotObject->mContainingRectId) {
            RequestEndAndAdjustEntry(0);
            return TRUE;
        }
        if (IsObjectInRect(slotObject, mRectId) != 0) {
            if (mChildId == 0) {
                if (mCreateTimer != 0) {
                    mCreateTimer = mCreateTimer - 1;
                } else {
                    mChildId = CreateChildAtViewEdgeAndSetBounds(slotObject);
                    mCreateTimer = 0x80;
                }
            } else if (FindObjectById(mChildId) == NULL) {
                mChildId = 0;
            }
        } else if (mChildId != 0) {
            ReactiveObject *childObject = (ReactiveObject *) FindObjectById(mChildId);
            if (childObject != NULL) {
                childObject->mUnk_2ca = 1;
            } else {
                mChildId = 0;
                mCreateTimer = 0;
            }
        }
    }
    return TRUE;
}

s32 CrowCreator::TryInitOnCreate() {
    mRectId = mCreationParam >> 8;
    mVisible = 0;
    mPendingReactions = 1;
    SetCurrentFunc(&CrowCreator::AdvanceCreateWhileInRect);
    return TRUE;
}

s32 CrowCreator::AdvanceOnExecute() {
    AdvanceCurrentFunc();
    return TRUE;
}
