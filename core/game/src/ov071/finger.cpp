#include "ov071/finger.h"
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
#include "autoload_3/scratch_matrix.h"
#include "ov000/course_scene.h"
#include "main/screen_transition_process.h"
#include "main/frame_counter.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "model_material_set.h"
#include "angle.h"
#include "func_step.h"

ProcessKindRecord gFingerRecord = {{CreateFinger, 0x98, 0xb0}, LoadFingerFiles};

Process *CreateFinger(void) {
    return new Finger;
}

BOOL LoadFingerFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_FINGER_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_FINGER_NSBCA, 0);
    return TRUE;
}

Finger::Finger() {
    FingerFn nullFunc = 0;
    mCurrentFunc = nullFunc;
    mPrevFunc = nullFunc;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
}

Finger::~Finger() {}

BOOL Finger::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_FINGER_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_FINGER_NSBCA);
    if (mFingerNsbmdAndNsbca.TryInitModelAndAnmEntries(modelFileData, animationFileData, 0, 1, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 Finger::TryInitOnCreate() {
    u32 blockedBitIndex = mCreationParam & 0xf;
    if (blockedBitIndex != 0) {
        if (((1 << blockedBitIndex) & gFingerBlockedBits) != 0) {
            return 0;
        }
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    CombineOrClearAllMaterialFlags(mFingerNsbmdAndNsbca.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mFingerNsbmdAndNsbca.mModelResource, 1, 0x400);
    mRotation.mAngleX = ANGLE_EIGHTH_TURN;
    mPos.z = -0x100000;
    return 1;
}

s32 Finger::DrawObject() {
    Vector drawPos;
    Rotation drawRotation;
    drawPos.x = mPos.x;
    drawPos.y = mPos.y;
    drawPos.z = mPos.z;
    drawRotation.mAngleX = mRotation.mAngleX;
    drawRotation.mAngleY = mRotation.mAngleY;
    drawRotation.mAngleZ = mRotation.mAngleZ;
    CallWrapPositionFunc(&drawPos, &drawRotation, 0);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mFingerNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mFingerNsbmdAndNsbca.DrawWithScale(&mScale);
    return 1;
}

BOOL Finger::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    mFingerNsbmdAndNsbca.AdvanceAnimationBlend();
    RequestEndIfOutOfBounds(2);
    return TRUE;
}

BOOL Finger::SetCurrentFunc(FingerFn newFunc, s32 funcArgument) {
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

void Finger::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Finger::AdvanceApproachAngleAndAnimation, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Finger::AdvanceApproachAngleAndAnimation(s32 funcArgument) {
    Vector targetPos = gFingerTargetPos;
    PlaneVector toTarget;
    s8 currentStep = mCurrentFuncStep;
    if (currentStep != FUNC_STEP_EXIT) {
        switch (currentStep) {
            case FUNC_STEP_ENTER:
                mCurrentFuncStep = currentStep + 1;
                break;
            default:
                toTarget.mX = targetPos.x - mPos.x;
                toTarget.mY = targetPos.y - mPos.y;
                s16 targetAngle = ComputeAngleFromComponents(-toTarget.mY, -toTarget.mX) - 0x4000;
                ApproachTargetAngleByDivisor(&mRotation.mAngleY, targetAngle, 16, 0x2000, 0x100);
                if (gFingerTargetActive != 0 && (toTarget.mX < 0 ? -toTarget.mX : toTarget.mX) < 0x20000) {
                    if (mFingerNsbmdAndNsbca.mAnimationIndex != 0) {
                        mFingerNsbmdAndNsbca.StartAnimationBlend(0, 10, 0, 0x1000, 0);
                    }
                } else {
                    if (mFingerNsbmdAndNsbca.mAnimationIndex != 1) {
                        mFingerNsbmdAndNsbca.StartAnimationBlend(1, 10, 0, 0x1000, 0);
                    }
                }
                break;
        }
    }
    return TRUE;
}
