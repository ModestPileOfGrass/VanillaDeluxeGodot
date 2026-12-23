#include "ov058/togepuku_creator.h"
#include "ov058/common.h"
#include "ov058/togepuku.h"
#include "ov000/reactive_object.h"
#include "autoload_2/process_create_delete.h"
#include "main/slot_players.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "func_step.h"

Process *CreateTogepukuCreator(void) {
    return new TogepukuCreator;
}

BOOL LoadTogepukuFilesWrapper(void) {
    LoadTogepukuFiles();
    return TRUE;
}

BOOL TogepukuCreator::SetCurrentFunc(TogepukuCreatorFn newFunc) {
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

void TogepukuCreator::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

s32 TogepukuCreator::CreateChildAtViewEdge(SlotPlayer *slotObject) {
    Vector createPos;
    s8 slotIndex = slotObject->mOwnerSlot;
    Vector *slotViewVelocity = &gSlotViewVelocity[slotIndex];
    u8 signBit = (slotViewVelocity->x & 0x80000000) >> 31;
    s32 viewWidth = gViewWidth[slotIndex];
    s32 viewCenter = gViewLeft[slotIndex] + (viewWidth >> 1);
    createPos.x = viewCenter;
    createPos.x = viewCenter + gSignByDirection[signBit] * ((viewWidth >> 1) + 0x20000);
    createPos.y = mPos.y;
    createPos.z = 0x80000;
    Togepuku *createdObject = (Togepuku *) CreateObjectByKind(0x102, 0x10, &createPos);
    if (createdObject != NULL) {
        createdObject->mCreatorId = mId;
        return createdObject->mId;
    }
    return 0;
}

BOOL TogepukuCreator::AdvanceCreateWhileInRect() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mFirstTimer = 0;
        mChildId = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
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
                } else if (mFirstTimer == 0) {
                    mChildId = CreateChildAtViewEdge(slotObject);
                }
            } else if (FindObjectById(mChildId) == NULL) {
                mChildId = 0;
                mCreateTimer = 0x80;
            }
        } else if (mChildId != 0) {
            ReactiveObject *childObject = FindObjectById<ReactiveObject>(mChildId);
            if (childObject != NULL) {
                childObject->mUnk_2ca = 1;
            } else {
                mChildId = 0;
                mCreateTimer = 0x80;
            }
        }
    }
    return TRUE;
}

s32 TogepukuCreator::TryInitOnCreate() {
    mRectId = mCreationParam >> 8;
    mVisible = 0;
    mPendingReactions = 1;
    SetCurrentFunc(&TogepukuCreator::AdvanceCreateWhileInRect);
    return TRUE;
}

s32 TogepukuCreator::AdvanceOnExecute() {
    AdvanceCurrentFunc();
    return TRUE;
}

ProcessKindRecord gTogepukuCreatorRecord = {{CreateTogepukuCreator, 0x9d, 0xb7}, LoadTogepukuFilesWrapper};
