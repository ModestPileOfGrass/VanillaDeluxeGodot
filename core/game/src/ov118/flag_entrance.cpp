#include "ov118/flag_entrance.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/view_bounds_checks.h"
#include "main/main_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/rect_records.h"
#include "main/course_entries.h"
#include "main/smoothed_value.h"
#include "main/emitter_managers.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "autoload_2/process_create_delete.h"
#include "ov118/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "heap_block_free_and_resize.h"
#include "func_step.h"

ProcessKindRecord gFlagEntranceRecord = {{CreateFlagEntrance, 0x107, 0x106}, FlagEntrance::LoadFlagEntranceFiles};
const ColliderParams gFlagEntranceColliderParams = {0, 0x14000, 0xa000, 0x14000, 4,
                                                    0, 3,       0xfffe, 0,       ResolveFlagEntranceContact};

static inline BOOL IsPlayerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

Process *CreateFlagEntrance(void) {
    return new FlagEntrance;
}

void ResolveFlagEntranceContact(Collider *collider, Collider *otherCollider) {
    FlagEntrance *owner = (FlagEntrance *) collider->mOwner;
    if (owner->mEnabled == 0) {
        return;
    }
    if (otherCollider->mOwner->mGroup != 1) {
        return;
    }
    if (GetSlotCount() == 1) {
        SlotPlayer *slotPlayer = GetCurrentSlotObject();
        if (IsPlayerGiant(slotPlayer)) {
            return;
        }
        if (slotPlayer->IsUpKeyDownInGroundMove() == 0) {
            return;
        }
        slotPlayer->TryEnterInertAction(1);
        owner->StartEntranceFromContact();
        return;
    }
    SlotPlayer *firstPlayer = GetObjectBySlot(0);
    SlotPlayer *secondPlayer = GetObjectBySlot(1);
    if (!IsPlayerGiant(firstPlayer)) {
        if (firstPlayer->IsUpKeyDownInGroundMove() != 0) {
            firstPlayer->TryEnterInertAction(1);
            owner->StartEntranceFromContact();
        }
    }
    if (IsPlayerGiant(secondPlayer)) {
        return;
    }
    if (secondPlayer->IsUpKeyDownInGroundMove() == 0) {
        return;
    }
    secondPlayer->TryEnterInertAction(1);
    owner->StartEntranceFromContact();
}

BOOL FlagEntrance::SetCurrentFunc(FlagEntranceFn newFunc, s32 argument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(argument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(argument);
    }
    return TRUE;
}

void FlagEntrance::AdvanceCurrentFuncOrDefault(s32 argument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&FlagEntrance::AdvanceFirstStepOnly, 0);
    }
    (this->*mCurrentFunc)(argument);
}

BOOL FlagEntrance::AdvanceFirstStepOnly(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    }
    return TRUE;
}

BOOL FlagEntrance::EnableOnSecondStep(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        Vector burstPosition;
        burstPosition.x = mPos.x;
        burstPosition.y = mPos.y + 0x18000;
        burstPosition.z = mPos.z;
        CreateEmitters118To120At(burstPosition);
        SetCurrentFunc(&FlagEntrance::AdvanceFirstStepOnly, 0);
        mEnabled = 1;
    }
    return TRUE;
}

BOOL FlagEntrance::DisableOnSecondStep(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT) {
        Vector burstPosition;
        burstPosition.x = mPos.x;
        burstPosition.y = mPos.y + 0x18000;
        burstPosition.z = mPos.z;
        CreateEmitters118To120At(burstPosition);
        SetCurrentFunc(&FlagEntrance::AdvanceFirstStepOnly, 0);
        mEnabled = 0;
    }
    return TRUE;
}

void FlagEntrance::StartEntranceFromContact() {
    u32 creationValue = mCreationParam;
    SlotPlayer *slotPlayer = GetContactSlotPlayer(&mCollider);
    SetFlatItemIndexAndEntryId(creationValue & 0xff, (creationValue >> 8) & 0xff);
    SetSlotEntryById(gEntryId, slotPlayer->mOwnerSlot);
    slotPlayer->StartApproachTargetPosAndColor(&mPos);
}

s32 FlagEntrance::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mCollider.SetupCollider(this, &gFlagEntranceColliderParams, 0);
    mCollider.AddToColliderList();
    if ((gCreationFlagMask & gFlags) != 0) {
        mBitSet = 1;
        mPrevBitSet = 1;
        mEnabled = 1;
    } else {
        mBitSet = 0;
        mPrevBitSet = 0;
        mEnabled = 0;
    }
    SetCurrentFunc(&FlagEntrance::AdvanceFirstStepOnly, 0);
    return TRUE;
}

BOOL FlagEntrance::AdvanceNormalState() {
    UpdateMaskBit();
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL FlagEntrance::UpdateMaskBit() {
    if ((mFlagMask & gFlags) != 0) {
        mBitSet = 1;
    } else {
        mBitSet = 0;
    }
    s8 currentBitSet = mBitSet;
    if (currentBitSet != mPrevBitSet) {
        if (currentBitSet == 1 && mEnabled == 0) {
            SetCurrentFunc(&FlagEntrance::EnableOnSecondStep, 0);
        } else if (currentBitSet == 0 && mEnabled == 1) {
            SetCurrentFunc(&FlagEntrance::DisableOnSecondStep, 0);
        }
    }
    mPrevBitSet = currentBitSet;
    return TRUE;
}

s32 FlagEntrance::DrawObject() {
    if (mEnabled == 1) {
        PlaneVector scale;
        scale.mX = 0x1000;
        scale.mY = 0x1000;
        AddMainOamEntriesScrolled(gFlagEntranceEntryList, mPos.x, mPos.y, 0x10, 0, 5, &scale, 0, NULL, 0);
    }
    return TRUE;
}

BOOL FlagEntrance::LoadFlagEntranceFiles() {
    LoadFileTableToObjVramOnce(0x19);
    return TRUE;
}

void FlagEntrance::NotifyEndRequested() {}

s32 FlagEntrance::Release() {
    return TRUE;
}
