#include "ov089/seesaw.h"
#include "main/smoothed_value.h"
#include "ov000/reactive_object.h"
#include "main/sub_screen_animation.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov089/w_cannon.h"
#include "ov089/falling_quad_platform.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov010/common.h"
#include "ov010/tile_follower_platform_scale.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "autoload_3/scratch_matrix.h"
#include "main/line_attachment.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "func_step.h"

Process *CreateSeesaw(void) {
    return new Seesaw;
}

BOOL LoadSeesawNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SEESAW_NSBMD, 0);
    return TRUE;
}

ProcessKindRecord gSeesawRecord = {{CreateSeesaw, 0xab, 0xd2}, LoadSeesawNsbmd};

BOOL Seesaw::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_SEESAW_NSBMD);
    return mSeesawNsbmd.InitModelRenderObject(modelFileData, 0, 0) != 0;
}

BOOL Seesaw::SetCurrentFunc(SeesawCurrentFn newFunc, s32 funcArgument) {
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

void Seesaw::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Seesaw::TrySetAngleAccelerationFromRiders() {
    s32 result = 0;
    s32 acceleration = 0;
    LineAttachment *attachment = mLine.mFirstRider;
    while (attachment != NULL) {
        ColliderObject *rider = attachment->mOwner;
        if (rider->mGroup == 1) {
            if (rider->mPos.x < mPos.x) {
                acceleration = acceleration + 2;
            } else {
                acceleration = acceleration - 2;
            }
            result = 1;
        }
        attachment = attachment->mNextObject;
    }

    if (result != 0) {
        mAngleAcceleration = acceleration;
    }
    return result;
}

BOOL Seesaw::AdvanceHiddenState(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mDrawFunc = &Seesaw::NopDraw;
        mLine.RemoveFromList();
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            SetCurrentFunc(&Seesaw::AdvanceShownState, 0);
        }
    }
    return TRUE;
}

BOOL Seesaw::AdvanceShownState(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mDrawFunc = &Seesaw::DrawModelWithAngleZ;
        mLine.AddToList();
        mAnglePerCall = 0;
        mAngleAcceleration = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 anglePerCall = mAnglePerCall + mAngleAcceleration;
        if (anglePerCall < -0x7f) {
            anglePerCall = -0x7f;
        } else if (anglePerCall > 0x7f) {
            anglePerCall = 0x7f;
        }
        s32 newAngle = mRotation.mAngleZ + anglePerCall;
        if (newAngle > 0x2000) {
            anglePerCall = -(anglePerCall >> 1);
            newAngle = ANGLE_EIGHTH_TURN;
        } else if (newAngle < -0x2000) {
            anglePerCall = -(anglePerCall >> 1);
            newAngle = -ANGLE_EIGHTH_TURN;
        }
        if (TrySetAngleAccelerationFromRiders() == 0) {
            s32 acceleration;
            if (newAngle > -0x400 && newAngle < 0x400) {
                acceleration = 0;
                if (anglePerCall < 0 && anglePerCall > -0x10) {
                    anglePerCall = -0x10;
                } else if (anglePerCall >= 0 && anglePerCall < 0x10) {
                    anglePerCall = 0x10;
                }
            } else if (newAngle < 0) {
                acceleration = anglePerCall < 0 ? 2 : 1;
            } else {
                acceleration = anglePerCall > 0 ? -2 : -1;
            }
            mAngleAcceleration = acceleration;
        }
        mAnglePerCall = anglePerCall;
        mRotation.mAngleZ = newAngle;
        if (mFlagGated != 0) {
            if ((gFlags & mFlagMask) == 0) {
                SetCurrentFunc(&Seesaw::AdvanceHiddenState, 0);
            }
        }
    }
    return TRUE;
}

void Seesaw::NopDraw() {}

void Seesaw::DrawModelWithAngleZ() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
    mSeesawNsbmd.mDrawMatrix = gScratchMatrix;
    mSeesawNsbmd.DrawWithScale(&mScale);
}

s32 Seesaw::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    u32 creationParam = mCreationParam;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleZ = 0;
    mLine.SetupFromArgs(this, 0, 0, 0x8000, 0x84000, -0x84000, 0, 0, NULL);
    mLine.mLineKind = 1;
    mCurrentFunc = 0;
    u32 flagGatedBit = creationParam & 0x10000000;
    mFlagGated = flagGatedBit;
    if (flagGatedBit != 0) {
        SetCurrentFunc(&Seesaw::AdvanceHiddenState, 0);
    } else {
        SetCurrentFunc(&Seesaw::AdvanceShownState, 0);
    }
    return TRUE;
}

BOOL Seesaw::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    mLine.mAngle = mRotation.mAngleZ;
    mLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Seesaw::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 Seesaw::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
