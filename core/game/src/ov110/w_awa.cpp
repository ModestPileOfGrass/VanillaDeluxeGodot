#include "ov110/w_awa.h"
#include "main/smoothed_value.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/course_scene.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "autoload_2/process_create_delete.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "neighbor_slope_rules.h"
#include "ov110/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mScaleCycleStep: the four steps of the scale cycle, which stretch and relax the scale along y and then x.
#define W_AWA_SCALE_CYCLE_STEP_GROW_Y 0
#define W_AWA_SCALE_CYCLE_STEP_SHRINK_Y 1
#define W_AWA_SCALE_CYCLE_STEP_GROW_X 2
#define W_AWA_SCALE_CYCLE_STEP_SHRINK_X 3

typedef Vector (*ComputeVectorFn)(const Vector &, const Vec3 &);

inline ModelObject::~ModelObject() {}

WAwaFn gWAwaDefaultFuncEntry = &WAwa::AdvanceScaleCycleThenShrink;
WAwaFn gWAwaShrinkFuncEntry = &WAwa::AdvanceShrinkState;
WAwaFn gWAwaHiddenFuncEntry = &WAwa::AdvanceHiddenState;
WAwaFn gWAwaGrowFuncEntry = &WAwa::AdvanceGrowState;

Process *CreateWAwa(void) {
    return new WAwa();
}

BOOL LoadWAwaNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_AWA_NSBMD, 0);
    return TRUE;
}

BOOL WAwa::SetCurrentFunc(WAwaFn *newFuncEntry) {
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

void WAwa::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gWAwaDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void WAwa::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    WorldObject *owner = collider->mOwner;
    Vector *ownerPosPtr = &owner->mPos;
    Vector ownerPos = *ownerPosPtr;
    Vector *reactivePosPtr = &reactiveObject->mPos;
    Vector reactivePos = *reactivePosPtr;
    Vector *reactiveCenterOffsetPtr = &reactiveObject->mCenterOffset;
    Vector reactiveCenterOffset = *reactiveCenterOffsetPtr;
    Vector *ownerCenterOffsetPtr = &owner->mCenterOffset;
    Vector ownerCenterOffset = *ownerCenterOffsetPtr;
    Vector pushVector = ((ComputeVectorFn) ComputeVectorDifference)(
        ((ComputeVectorFn) ComputeVectorSum)(ownerPos, ownerCenterOffset),
        ((ComputeVectorFn) ComputeVectorSum)(reactivePos, reactiveCenterOffset));
    pushVector.z = 0;
    pushVector = NormalizeUnlessZero(pushVector);
    pushVector.MultiplyInPlace(0x1700);
    s32 slot = reactiveObject->mOwnerSlot;
    mPushedSlot[slot] = slot;
    mPushTimer[slot] = 4;
    mPushVelocity[slot].mX = -pushVector.x;
    mPushVelocity[slot].mY = -pushVector.y;
    mIsTimerRunning = 1;
    mUnk_4d0 = 0;
    mTimer = 0x40;
    mScaleLimit = 0x1300;
    mUnk_4c4 = 0x100;
}

void WAwa::ReactToGiantContact() {
    Vector emitterPosition(mPos);
    CreateEmitters118To120At(emitterPosition);
    ReactiveObject::ReactToGiantContact();
}

void WAwa::ReactToStomp() {}

s32 WAwa::ReactToHazard() {}

void WAwa::ReactToProjectile() {}

void WAwa::ReactToPlayerAttack() {}

void WAwa::AdvanceSlotPush(s32 slot) {
    if (mPushTimer[slot] != 0) {
        u16 *pushTimers = mPushTimer;
        pushTimers[slot] = pushTimers[slot] - 1;
    }
    if (mPushTimer[slot] != 0) {
        SlotPlayer *slotPlayer = GetObjectBySlot(mPushedSlot[slot]);
        slotPlayer->mMoveSpeed = mPushVelocity[slot].mX;
        slotPlayer->mVelocity.y = mPushVelocity[slot].mY;
        mPushedSlotsDuringTimer[slot] = slot;
        StartSoundId(SE_OBJ_TRAMPOLINE_JUMP2, &mPos);
    } else {
        mPushedSlot[slot] = -1;
        mPushTimer[slot] = 0;
    }
}

void WAwa::AdvanceSlotPushes() {
    if (mPushedSlot[0] >= 0) {
        AdvanceSlotPush(0);
    }
    if (mPushedSlot[1] < 0) {
        return;
    }
    AdvanceSlotPush(1);
}

void WAwa::AdvanceScaleCycle(s32 isTimerRunning) {
    s32 scaleLimit;
    if (isTimerRunning != 0) {
        mScalePerCall = 0x100;
        scaleLimit = mScaleLimit;
    } else {
        if (mScaleLimit > 0x1200) {
            mScaleLimit = mScaleLimit - 8;
        } else {
            mScaleLimit = 0x1200;
        }
        if (mScalePerCall > 0x20) {
            mScalePerCall = mScalePerCall - 4;
        } else {
            mScalePerCall = 0x20;
        }
        scaleLimit = mScaleLimit;
    }
    if (mScaleCycleStep == W_AWA_SCALE_CYCLE_STEP_GROW_Y) {
        mScale.y = mScale.y + mScalePerCall;
        mScale.x = mScale.x - (mScalePerCall >> 1);
        if (mScale.y >= scaleLimit) {
            mScaleCycleStep = (mScaleCycleStep + 1) & 3;
        }
        return;
    }
    if (mScaleCycleStep == W_AWA_SCALE_CYCLE_STEP_SHRINK_Y) {
        mScale.y = mScale.y - mScalePerCall;
        mScale.x = mScale.x + (mScalePerCall >> 1);
        if (mScale.y <= 0x1000) {
            mScaleCycleStep = (mScaleCycleStep + 1) & 3;
        }
        return;
    }
    if (mScaleCycleStep == W_AWA_SCALE_CYCLE_STEP_GROW_X) {
        mScale.x = mScale.x + mScalePerCall;
        mScale.y = mScale.y - (mScalePerCall >> 1);
        if (mScale.x >= scaleLimit) {
            mScaleCycleStep = (mScaleCycleStep + 1) & 3;
        }
        return;
    }
    mScale.x = mScale.x - mScalePerCall;
    mScale.y = mScale.y + (mScalePerCall >> 1);
    if (mScale.x > 0x1000) {
        return;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScaleCycleStep = (mScaleCycleStep + 1) & 3;
}

BOOL WAwa::AdvanceScaleCycleThenShrink() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mIsTimerRunning = 0;
        mTimer = 0;
        mPushedSlot[0] = -1;
        mPushedSlot[1] = -1;
        mPushTimer[0] = 0;
        mPushTimer[1] = 0;
        mScaleCycleStep = ((AdvanceRandomAndSetCaller() & 0x7fff) << 2) >> 15;
        if (mScaleCycleStep == W_AWA_SCALE_CYCLE_STEP_SHRINK_Y) {
            mScale.y = 0x1100;
            mScale.x = 0xf80;
        }
        if (mScaleCycleStep == W_AWA_SCALE_CYCLE_STEP_SHRINK_X) {
            mScale.y = 0xf80;
            mScale.x = 0x1100;
        }
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceSlotPushes();
        if (mIsTimerRunning != 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            }
            if (mTimer == 0) {
                mIsTimerRunning = 0;
                mPushedSlotsDuringTimer[0] = -1;
                mPushedSlotsDuringTimer[1] = -1;
                AdvanceScaleCycle(0);
            } else {
                AdvanceScaleCycle(1);
                if (mTimer >= 16) {
                    if (mPushedSlotsDuringTimer[0] >= 0) {
                        SlotPlayer *firstSlotPlayer = GetObjectBySlot(0);
                        firstSlotPlayer->mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
                    }
                    if (mPushedSlotsDuringTimer[1] >= 0) {
                        SlotPlayer *secondSlotPlayer = GetObjectBySlot(1);
                        secondSlotPlayer->mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
                    }
                }
            }
        } else {
            AdvanceScaleCycle(0);
        }
        if (mFlagHandles != 0 && (mFlagMask & gFlags) != 0) {
            SetCurrentFunc(&gWAwaShrinkFuncEntry);
        }
    }
    return TRUE;
}

BOOL WAwa::AdvanceShrinkState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mCollider.RemoveFromColliderList();
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    } else if (step == FUNC_STEP_EXIT) {
        mVisible = 0;
    } else {
        mScale.x -= 0x400;
        if (mScale.x <= 0) {
            mScale.x = 0;
            SetCurrentFunc(&gWAwaHiddenFuncEntry);
        }
        mScale.y = mScale.x;
        mScale.z = mScale.x;
    }
    return TRUE;
}

BOOL WAwa::AdvanceHiddenState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
    } else if (step != FUNC_STEP_EXIT && mFlagHandles != 0 && (mFlagMask & gFlags) == 0) {
        SetCurrentFunc(&gWAwaGrowFuncEntry);
    }
    return TRUE;
}

BOOL WAwa::AdvanceGrowState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVisible = 1;
        mScale.x = 0;
        mScale.y = 0;
        mScale.z = 0;
    } else if (step == FUNC_STEP_EXIT) {
        mCollider.AddToColliderList();
    } else {
        mScale.x += 0x400;
        if (mScale.x >= 0x1000) {
            mScale.x = 0x1000;
            SetCurrentFunc(&gWAwaDefaultFuncEntry);
        }
        mScale.y = mScale.x;
        mScale.z = mScale.x;
    }
    return TRUE;
}

BOOL WAwa::TryCreateModelsOrLocateTexture() {
    return mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_AWA_NSBMD), 0, 0) != 0;
}

s32 WAwa::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    u32 createParams = mCreationParam;
    u32 bits4To7 = createParams >> 4;
    mPos.z = 0x80000;
    u32 bits0To3 = createParams & 0xf;
    bits4To7 &= 0xf;
    if (bits4To7 != 0) {
        if (bits0To3 != 0) {
            mPos.x += bits4To7 << 13;
        } else {
            mPos.x -= bits4To7 << 13;
        }
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCollider.SetupCollider(this, &gWAwaColliderParams, 0);
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.AddToColliderList();
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mUnk_49c = 0;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0;
    mCenterOffset.z = 0;
    mPushedSlotsDuringTimer[0] = -1;
    mPushedSlotsDuringTimer[1] = -1;
    if (gCreationFlagHandles.mFlagHandles != 0 && (gCreationFlagMask & gFlags) != 0) {
        SetCurrentFunc(&gWAwaHiddenFuncEntry);
        return 1;
    }
    SetCurrentFunc(&gWAwaDefaultFuncEntry);
    return 1;
}

BOOL WAwa::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 WAwa::DrawObject() {
    Vector drawPos(mPos);
    Rotation drawRotation = mRotation;
    mDrawScale.x = mScale.x;
    mDrawScale.y = mScale.y;
    mDrawScale.z = mScale.z;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mModel.mDrawMatrix = gScratchMatrix;
    ModelRender *model = &mModel;
    model->DrawWithScale(&mDrawScale);
    return 1;
}

ProcessKindRecord gWAwaRecord = {{CreateWAwa, 0x7c, 0x8f}, LoadWAwaNsbmd};
const ColliderParams gWAwaColliderParams = {0, -0x2000, 0x1c000, 0x1c000, 4,
                                            0, 0x83,    0x406,   0,       ResolveEnemyOrPlayerContact};
