#include "ov027/basabasa.h"
#include "main/sound_requests.h"
#include "ov027/common.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "ov000/tile_contact.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL IsBasabasaFuncEqual(BasabasaFn *funcPtr, BasabasaFn otherFunc) {
    return *funcPtr == otherFunc;
}

ProcessKindRecord gBasabasaRecord = {{CreateBasabasa, 0x5a, 0x7e}, LoadBasabasaFiles};
const ColliderParams gBasabasaDefaultScaleColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                                         0, 0x83,   -2,     0,      ResolveEnemyOrPlayerContact};
const ColliderParams gBasabasaDoubleScaleColliderParams = {0, 0xc000, 0xc000, 0xc000, 4,
                                                       0, 0x83,   -2,     0,      ResolveEnemyOrPlayerContact};
const s32 gBasabasaTargetVelocityXByFacing[2] = {0x1000, -0x1000};

Process *CreateBasabasa(void) {
    return new Basabasa;
}

BOOL LoadBasabasaFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BASABASA_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BASABASA_WAIT_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BASABASA_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BASABASA2_NSBCA, 0);
    return TRUE;
}

BOOL Basabasa::SetCurrentFunc(BasabasaFn newFunc) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = FUNC_STEP_EXIT;
        (this->*mCurrentFunc)();
    }
    mCurrentFunc = newFunc;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    (this->*mCurrentFunc)();
    return TRUE;
}

void Basabasa::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

void Basabasa::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 1) {
            mOwnerSlot = reactiveObject->mOwnerSlot;
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
        }
    } else {
        if (GetBlueShellSlideKind(reactiveObject) != 1) {
            TryResolveContactAndReflect(reactiveObject);
        }
    }
}

void Basabasa::ReactToStomp() {
    mCollider.RemoveFromColliderList();
    StartDefeatedFlight(0, 0, -0x300, 0);
}

BOOL Basabasa::AdvanceInitialState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mModels[mModelIndex].StartAnimation(0, 0, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 nearestOffsetX;
        s32 nearestOffsetY;
        SlotPlayer *nearestSlotObject = FindNearestSlotObject(&nearestOffsetX, &nearestOffsetY);
        if (IsSolidAtWrappedPosition(mPos.x, mPos.y + 0x11000) == 0) {
            mFacing = (((nearestOffsetX & 0x80000000) >> 31)) ^ 1;
            AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, nearestSlotObject->mOwnerSlot);
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
            mTargetVelocity.y = -0x4000;
            StartDefeatedFlight(gSideVelocityX[mFacing], 0, -0x300, 0);
            return TRUE;
        }
        u32 globalReactionFlags = gGlobalReactionFlags;
        if (((globalReactionFlags & 0xa) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[0]) != 0) ||
            ((globalReactionFlags & 0x14) != 0 && ((1 << mContainingRectId) & gKnockUpRectMasks[1]) != 0)) {
            mFacing = (nearestOffsetX & 0x80000000) >> 31;
            mNearestOwnerSlot = nearestSlotObject->mOwnerSlot;
            SetCurrentFunc(&Basabasa::AdvanceDiveState);
            return TRUE;
        }
        if (nearestSlotObject != NULL && nearestOffsetY < 0) {
            s32 distanceX;
            if (nearestOffsetX < 0) {
                distanceX = -nearestOffsetX;
            } else {
                distanceX = nearestOffsetX;
            }
            if (distanceX < 0x50) {
                mFacing = (nearestOffsetX & 0x80000000) >> 31;
                mNearestOwnerSlot = nearestSlotObject->mOwnerSlot;
                SetCurrentFunc(&Basabasa::AdvanceDiveState);
            }
        }
        mModels[mModelIndex].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Basabasa::AdvanceDiveState() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mNearestOwnerSlot);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        StartSoundId(SE_EMY_BASABASA, &mPos);
        mVerticalTarget = -0x2000;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityY();
        AdvancePosByVelocity();
        if (slotPlayer != NULL) {
            if (slotPlayer->mPos.y - mPos.y > -0x20000) {
                SetCurrentFunc(&Basabasa::AdvanceTurnAndReduceAngleXState);
            }
        }
        mRotation.mAngleY = mRotation.mAngleY + (gRotateYawPerCallByFacing[mFacing] << 2);
    }
    return TRUE;
}

BOOL Basabasa::AdvanceTurnAndReduceAngleXState() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mNearestOwnerSlot);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mModelIndex = 1;
        mModels[mModelIndex].StartAnimation(0, 0, 0xc00, 0);
        mTargetVelocity.x = gBasabasaTargetVelocityXByFacing[mFacing];
        mVelocity.y = -0x2000;
        mVerticalTarget = 0;
        mVerticalAcceleration = -0x100;
        mSpeedPerCall = 0x100;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        ApproachTargetVelocityY();
        AdvancePosByVelocity();
        s32 angleY = mRotation.mAngleY;
        if (angleY != gFacingAngleY[mFacing]) {
            mRotation.mAngleY = angleY + (gRotateYawPerCallByFacing[mFacing] << 2);
        } else {
            u16 nextAngleX = (u16) mRotation.mAngleX - 0x800;
            if (nextAngleX > 0x8000) {
                nextAngleX = 0;
            }
            mRotation.mAngleX = nextAngleX;
            if (mRotation.mAngleX == 0 && mVelocity.y == 0) {
                s32 offsetToSlotPlayerX =
                    (slotPlayer->mPos.x + slotPlayer->mCenterOffset.x) - (mPos.x + mCenterOffset.x);
                if ((((offsetToSlotPlayerX & 0x80000000) >> 31) ^ mFacing) != 0) {
                    SetCurrentFunc(&Basabasa::AdvanceRiseState);
                }
            }
        }
        mModels[mModelIndex].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Basabasa::AdvanceRiseState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mModels[mModelIndex].StartAnimation(0, 0, 0x1000, 0);
        mVerticalTarget = 0x1000;
        mVerticalAcceleration = -0x40;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityY();
        AdvancePosByVelocity();
        mModels[mModelIndex].mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Basabasa::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData0 = FindSlotFileData(FILE_ENEMY_BASABASA_WAIT_NSBMD);
    NNSG3dResFileHeader *animationFileData0 = FindSlotFileData(FILE_ENEMY_BASABASA2_NSBCA);
    if (mModels[0].TryInitModelAndAnm(modelFileData0, animationFileData0, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *modelFileData1 = FindSlotFileData(FILE_ENEMY_BASABASA_NSBMD);
    NNSG3dResFileHeader *animationFileData1 = FindSlotFileData(FILE_ENEMY_BASABASA_NSBCA);
    if (mModels[1].TryInitModelAndAnm(modelFileData1, animationFileData1, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

s32 Basabasa::TryInitOnCreate() {
    if (IsSolidAtWrappedPosition(mPos.x, mPos.y + 0x11000) == 0) {
        return FALSE;
    }
    mModelIndex = 0;
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    if ((mCreationParam & 1) != 0) {
        mScale.x = 0x2000;
        mScale.y = 0x2000;
        mScale.z = 0x2000;
        mCollider.SetupCollider(this, &gBasabasaDoubleScaleColliderParams, 0);
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x10000;
        mCenterOffset.z = 0;
    } else {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mCollider.SetupCollider(this, &gBasabasaDefaultScaleColliderParams, 0);
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x8000;
        mCenterOffset.z = 0;
    }
    mCollider.AddToColliderList();
    mRotation.mAngleX = -ANGLE_HALF_TURN;
    mRotation.mAngleY = -ANGLE_HALF_TURN;
    mRotation.mAngleZ = 0;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    SetCurrentFunc(&Basabasa::AdvanceInitialState);
    return TRUE;
}

BOOL Basabasa::AdvanceNormalState() {
    AdvanceCurrentFunc();
    RequestEndIfOutOfBounds(0);
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

s32 Basabasa::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    Vector pivotOffset;
    u32 offsetShift = mCreationParam;
    if (mReflectTimer != 0) {
        drawRotation.mAngleY = mReflectAngleY;
    }
    RefreshDrawScale();
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    pivotOffset.x = 0;
    pivotOffset.y = 0x8000 << offsetShift;
    pivotOffset.z = -0x4000 << offsetShift;
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0, pivotOffset.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0, -pivotOffset.z);
    ConcatTranslationMatrix(&gScratchMatrix, 0, pivotOffset.y, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -pivotOffset.y, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mModels[mModelIndex].mDrawMatrix = gScratchMatrix;
    mModels[mModelIndex].DrawWithScale(&mDrawScale);
    return TRUE;
}

BOOL Basabasa::TryResolveContactAndReflect(SlotPlayer *reactiveObject) {
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
        u8 isRightOfOther = IsRightOfOther(reactiveObject);
        mReflectTimer = 2;
        mReflectAngleY = mRotation.mAngleY;
        if (IsBasabasaFuncEqual(&mCurrentFunc, &Basabasa::AdvanceTurnAndReduceAngleXState) ||
            IsBasabasaFuncEqual(&mCurrentFunc, &Basabasa::AdvanceRiseState)) {
            if (mFacing != isRightOfOther) {
                mReflectAngleY = gFacingAngleY[isRightOfOther];
            }
        }
        return TRUE;
    }
    return FALSE;
}
