#include "ov071/finger_target.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "autoload_2/process_create_delete.h"
#include "neighbor_slope_rules.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "main/main_oam_entries.h"
#include "main/view_bounds_checks.h"
#include "main/emitter_managers.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/file_slot.h"
#include "main/sub_screen_animation.h"
#include "ov071/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov000/course_scene.h"
#include "main/screen_transition_process.h"
#include "main/frame_counter.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "func_step.h"

const ColliderParams gFingerTargetColliderParams = {0, 0,    0x8000, 0x8000, 4,
                                                    0, 0x83, 0,      0,      ResolveEnemyOrPlayerContact};

ProcessKindRecord gFingerTargetRecord = {{CreateFingerTarget, 0x99, 0xb1}, LoadFingerTargetObjVramFiles};
const s32 gFingerTargetVelocityX[] = {0x1000, -0x1000};

Process *CreateFingerTarget(void) {
    return new FingerTarget;
}

BOOL LoadFingerTargetObjVramFiles(void) {
    LoadFileTableToObjVramOnce(21);
    return TRUE;
}

FingerTarget::FingerTarget() {
    Vector slotObjectCenter = FindNearestSlotObject(NULL, NULL)->ComputeCenterPos();
    mFacing = mPos.x < slotObjectCenter.x ? FACING_RIGHT : FACING_LEFT;
    FingerTargetFn nullFunc = 0;
    mCurrentFunc = nullFunc;
    mPrevFunc = nullFunc;
    mUnk_3f4.x = mPos.x;
    mUnk_3f4.y = mPos.y;
    mUnk_3f4.z = mPos.z;
    mUnk_42c = 1;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
}

FingerTarget::~FingerTarget() {
    gFingerTargetActive = 0;
}

BOOL FingerTarget::TryCreateModelsOrLocateTexture() {
    return TRUE;
}

s32 FingerTarget::TryInitOnCreate() {
    mLimitMin = mPos.x - 0x60000;
    mLimitMax = mPos.x + 0x60000;
    mUnk_41c = mPos.y + 0x8000;
    mUnk_420 = mPos.y - 0x8000;
    mSpeedPerCall = 0x100;
    mTargetVelocity.x = gFingerTargetVelocityX[mFacing];
    mVerticalAcceleration = 0;
    mVerticalTarget = 0;
    gFingerTargetPos.x = mPos.x;
    gFingerTargetPos.y = mPos.y;
    gFingerTargetPos.z = mPos.z;
    mCollider.SetupCollider(this, &gFingerTargetColliderParams, 0);
    mCollider.AddToColliderList();
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0xc0;
    SetCurrentFunc(&FingerTarget::AdvancePatrolHidden, 0);
    return 1;
}

s32 FingerTarget::DrawObject() {
    Vector drawPos(mPos.x, mPos.y, 0);
    AddMainOamEntriesScrolled(gFileTableSlot21Tables0[0], drawPos.x, drawPos.y, 0, 0, 3, NULL, 0, NULL, 0);
    return 1;
}

void FingerTarget::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    SetCurrentFunc(&FingerTarget::AdvanceHoldShownThenPatrol, 0);
}

BOOL FingerTarget::AdvanceNormalState() {
    ApproachTargetVelocityX();
    ApproachTargetVelocityY();
    AdvancePositionByAngle();
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    gFingerTargetPos.x = mPos.x;
    gFingerTargetPos.y = mPos.y;
    gFingerTargetPos.z = mPos.z;
    gFingerTargetActive = 1;
    return TRUE;
}

BOOL FingerTarget::SetCurrentFunc(FingerTargetFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void FingerTarget::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&FingerTarget::AdvancePatrolHidden, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL FingerTarget::AdvancePatrolHidden(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step != FUNC_STEP_EXIT) {
        if (step == FUNC_STEP_ENTER) {
            mCurrentFuncStep = step + 1;
            mTargetVelocity.x = gFingerTargetVelocityX[mFacing];
            mSpeedPerCall = 0x100;
            mVerticalAcceleration = -0x100;
            mVisible = 0;
        } else if (mFacing != FACING_RIGHT && mFacing == FACING_LEFT) {
            if (mLimitMin > mPos.x) {
                mFacing = FACING_RIGHT;
                mTargetVelocity.x = gFingerTargetVelocityX[mFacing];
            }
        } else {
            if (mLimitMax < mPos.x) {
                mFacing = FACING_LEFT;
                mTargetVelocity.x = gFingerTargetVelocityX[mFacing];
            }
        }
    }
    return TRUE;
}

BOOL FingerTarget::AdvanceHoldShownThenPatrol(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step != FUNC_STEP_EXIT) {
        if (step == FUNC_STEP_ENTER) {
            mCurrentFuncStep = step + 1;
            mVelocity.x = 0;
            mVelocity.y = 0;
            mSpeedPerCall = 0;
            mVerticalAcceleration = 0;
            mHoldTimer = 0x3c;
            mVisible = 1;
        } else {
            if (DecrementSignedHalfwordUnlessZero(&mHoldTimer) == 0) {
                SetCurrentFunc(&FingerTarget::AdvancePatrolHidden, 0);
                return TRUE;
            }
        }
    }
    return TRUE;
}
