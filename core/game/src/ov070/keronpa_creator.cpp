#include "ov070/keronpa_creator.h"
#include "main/sound_requests.h"
#include "ov070/keronpa_body.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed_arctangent.h"
#include "neighbor_slope_rules.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov070/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "func_step.h"

Process *CreateKeronpaCreator(void) {
    return new KeronpaCreator;
}

BOOL LoadKeronpaFilesWrapper(void) {
    return LoadKeronpaAndKeronpaBodyFiles();
}

BOOL KeronpaCreator::SetCurrentFunc(KeronpaCreatorFn newFunc, s32 funcArgument) {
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

void KeronpaCreator::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

s32 KeronpaCreator::CreateChildAtRightEdge(SlotPlayer *slotObject) {
    Vector createPos;
    s8 slotIndex = slotObject->mOwnerSlot;
    createPos.x = gViewLeft[slotIndex];
    createPos.x = createPos.x + gViewWidth[slotIndex];
    createPos.x = createPos.x + 0x10000;
    createPos.y = mPos.y;
    createPos.z = 0x80000;
    Process *createdObject = CreateWithStartValues(PROCESS_KIND_KERONPA, 0, &createPos, NULL, NULL, NULL);
    if (createdObject != NULL) {
        return createdObject->mId;
    }
    return 0;
}

BOOL KeronpaCreator::AdvanceCreateWhileInRect(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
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
                } else {
                    mChildId = CreateChildAtRightEdge(slotObject);
                    mCreateTimer = 0x10e;
                }
            } else if (FindObjectById(mChildId) == NULL) {
                mChildId = 0;
            }
        } else if (mChildId != 0) {
            ReactiveObject *childObject = FindObjectById<ReactiveObject>(mChildId);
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

s32 KeronpaCreator::TryInitOnCreate() {
    mRectId = (mCreationParam & 0xff00) >> 8;
    mVisible = 0;
    mPendingReactions = 1;
    mCurrentFunc = 0;
    SetCurrentFunc(&KeronpaCreator::AdvanceCreateWhileInRect, 0);
    return TRUE;
}

s32 KeronpaCreator::AdvanceOnExecute() {
    AdvanceCurrentFunc(0);
    return TRUE;
}

ProcessKindRecord gKeronpaCreatorRecord = {{CreateKeronpaCreator, 0x6b, 0x7b}, LoadKeronpaFilesWrapper};
