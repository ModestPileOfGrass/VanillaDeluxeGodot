#include "ov100/r_lift.h"
#include "autoload_2/process_create_delete.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov100/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "ov100/rect_lift.h"
#include "heap_block_free_and_resize.h"
#include "main/file_ids.h"
#include "func_step.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateRLift(void) {
    return new RLift();
}

BOOL LoadRLiftFilesAndResetNextZIndex(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_R_LIFT_S_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_R_LIFT_L_NSBMD, 0);
    return ResetNextZIndex();
}

BOOL RLift::TryCreateModelsOrLocateTexture() {
    return mRLiftNsbmd.InitModelRenderObject(FindSlotFileData(gRLiftFileIds[mKind & 1]), 0, 0) != 0;
}

BOOL RLift::SetCurrentFunc(RLiftFn newFunc, s32 funcArgument) {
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

const u32 gRLiftFileIds[2] = {FILE_ENEMY_R_LIFT_S_NSBMD, FILE_ENEMY_R_LIFT_L_NSBMD};

void RLift::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL RLift::AdvanceHoldThenSpin(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mHoldTimer--;
        if (mHoldTimer == 0) {
            SetCurrentFunc(&RLift::AdvanceSpinThenHold, 0);
        }
    }
    return TRUE;
}

BOOL RLift::AdvanceSpinThenHold(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mSpinTimer = 0x40;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mRotation.mAngleZ = mRotation.mAngleZ & -0x8000;
    } else {
        mRotation.mAngleZ = mRotation.mAngleZ + 0x200;
        mSpinTimer--;
        if (mSpinTimer == 0) {
            mHoldTimer = 0x60;
            SetCurrentFunc(&RLift::AdvanceHoldThenSpin, 0);
        }
    }
    return TRUE;
}

s32 RLift::TryInitOnCreate() {
    u32 kind = mCreationParam & 1;
    mKind = kind;
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    s32 negativeDistance = -((kind + 1) * 4) << 15;
    mLines[0].SetupFromArgs(this, 0, 0, 0x8000, -(negativeDistance - 0x4000), negativeDistance - 0x4000, 0, 0, NULL);
    mLines[0].AddToList();
    mLines[1].SetupFromArgs(this, 0, 0, 0x8000, -(negativeDistance - 0x4000), negativeDistance - 0x4000, -0x8000, 0,
                            NULL);
    mLines[1].AddToList();
    mRotation.mAngleZ = 0;
    mHoldTimer = 0x40;
    mCurrentFunc = 0;
    SetCurrentFunc(&RLift::AdvanceHoldThenSpin, 0);
    return TRUE;
}

BOOL RLift::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    u16 angle = mRotation.mAngleZ;
    mLines[0].mAngle = angle;
    mLines[1].mAngle = angle + 0x8000;
    mLines[0].RefreshPointsFromOwner();
    mLines[1].RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 RLift::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mRLiftNsbmd.mDrawMatrix = gScratchMatrix;
    mRLiftNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

s32 RLift::Release() {
    mLines[0].RemoveFromList();
    mLines[1].RemoveFromList();
    return TRUE;
}

ProcessKindRecord gRLiftRecord = {{CreateRLift, 0xa4, 0xcb}, LoadRLiftFilesAndResetNextZIndex};
