#include "ov082/gabon.h"
#include "autoload_2/process_kinds.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/view_bounds_checks.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "matrix_4x3_basic_2.h"
#include "neighbor_slope_rules.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "model_material_set.h"
#include "ov082/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/process_create_delete.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"
#include "ov010/slot_player.h"

Process *CreateGabon(void) {
    return new Gabon;
}

static inline BOOL IsGabonFuncEqual(GabonFn *currentFuncPtr, GabonFn expectedFunc) {
    return *currentFuncPtr == expectedFunc;
}

BOOL Gabon::SetCurrentFunc(GabonFn newFunc) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = FUNC_STEP_EXIT;
        (this->*mCurrentFunc)();
    }
    mPrevFunc = mCurrentFunc;
    mCurrentFunc = newFunc;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    (this->*mCurrentFunc)();
    return TRUE;
}

void Gabon::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

const s16 gGabonYawByFacing[2] = {0x4000, -0x4000};
const Vec3 gGabonCarriedNodeOffset = {0x10000, 0, 0};
const TileBoundsRecord gGabonUndersideBounds = {0, 0, 0x18000};
const TileBoundsRecord gGabonTopBounds = {0, 0, 0};
const s32 gGabonCarriedNodeByFacing[2] = {2, 1};
const s32 gGabonFlightVelocityXByFacing[2] = {-0x480, 0x480};

BOOL Gabon::AdvanceHoldThenProjectileFlight() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0, 0, 0x800, 0);
        mProjectileScale.x = 0x400;
        mProjectileScale.y = 0x400;
        mProjectileScale.z = 0x400;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mFirstTimer != 0) {
            u32 horizontalOffset;
            FindNearestSlotObject(&horizontalOffset, NULL);
            if (((horizontalOffset & 0x80000000) >> 31) != mFacing) {
                SetCurrentFunc(&Gabon::AdvanceTurnState);
                return TRUE;
            }
        } else {
            SetCurrentFunc(&Gabon::AdvanceProjectileFlightState);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gabon::AdvanceTurnState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0, 0, 0x800, 0);
        mFacing = mFacing ^ 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mRotation.mAngleY = mRotation.mAngleY + gRotateYawPerCallByFacing[mFacing];
        if (mRotation.mAngleY == gGabonYawByFacing[mFacing]) {
            SetCurrentFunc(&Gabon::AdvanceHoldThenProjectileFlight);
            return TRUE;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

const ColliderParams gGabonColliderParams = {0, 0xc000, 0xc000, 0xc000, 4,
                                             0, 0x93,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
const s32 gGabonThrowVelocityXByFacing[2] = {0x2000, -0x2000};

BOOL Gabon::AdvanceProjectileFlightState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
        StartSoundId(SE_EMY_YUKIDAMA_APP, &mPos);
        mIsProjectileShown = 1;
        mProjectilePos.x = mThrowNodePos.x;
        mProjectilePos.y = mThrowNodePos.y;
        mProjectilePos.z = mThrowNodePos.z;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        s32 frame = mModel.mFrameIndexCounter.mFramePosition;
        if (frame < 0xc000) {
            mProjectilePos.x = mThrowNodePos.x;
            mProjectilePos.y = mThrowNodePos.y;
            mProjectilePos.z = mThrowNodePos.z;
        } else if (frame == 0xc000) {
            mProjectileVelocity.mX = gGabonFlightVelocityXByFacing[mFacing];
            mProjectileVelocity.mY = 0x3000;
        } else if (frame > 0xc000) {
            mProjectilePos.x = mProjectilePos.x + mProjectileVelocity.mX;
            mProjectilePos.y = mProjectilePos.y + mProjectileVelocity.mY;
            mProjectileVelocity.mY = mProjectileVelocity.mY - 0x300;
            if (mProjectileVelocity.mY < 0 && mProjectilePos.y < mCarriedNodePos.y) {
                SetCurrentFunc(&Gabon::AdvanceCarryProjectileState);
            }
        }
    }
    return TRUE;
}

BOOL Gabon::AdvanceCarryProjectileState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mProjectilePos.x = mCarriedNodePos.x;
        mProjectilePos.y = mCarriedNodePos.y;
        mProjectilePos.z = mCarriedNodePos.z;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mProjectilePos.x = mCarriedNodePos.x;
        mProjectilePos.y = mCarriedNodePos.y;
        mProjectilePos.z = mCarriedNodePos.z;
        mModel.mFrameIndexCounter.AdvanceFrame();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&Gabon::AdvanceThrowProjectileState);
            return TRUE;
        }
    }
    return TRUE;
}

const TileBoundsRecord gGabonSideBounds = {0, 0xc000, 0xc000};
ProcessKindRecord gGabonRecord = {{CreateGabon, 0x9b, 0xb4}, LoadGabonFilesAndIYukidamaNsbmd};

BOOL Gabon::AdvanceThrowProjectileState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        mProjectilePos.x = mCarriedNodePos.x;
        mProjectilePos.y = mCarriedNodePos.y;
        mProjectilePos.z = mCarriedNodePos.z;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            mFirstTimer = 0x80;
            SetCurrentFunc(&Gabon::AdvanceHoldThenProjectileFlight);
            return TRUE;
        }
        mProjectilePos.x = mCarriedNodePos.x;
        mProjectilePos.y = mCarriedNodePos.y;
        mProjectilePos.z = mCarriedNodePos.z;
        if (mModel.mFrameIndexCounter.mFramePosition == 0xc000) {
            mIsProjectileShown = 0;
            Vector startPos = mProjectilePos;
            startPos.y = startPos.y - 0x8000;
            ReactiveObject *createdObject =
                CreateWithStartValuesAs<ReactiveObject>(PROCESS_KIND_I_YUKIDAMA, 0, &startPos, NULL, NULL, NULL);
            if (createdObject != NULL) {
                createdObject->mVelocity.x = gGabonThrowVelocityXByFacing[mFacing];
                createdObject->mVelocity.y = 0;
                createdObject->mVelocity.z = 0;
                StartSoundId(SE_EMY_GABON_THROW, &mPos);
            }
        }
    }
    return TRUE;
}

BOOL LoadGabonFilesAndIYukidamaNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GABON_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GABON_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_YUKIDAMA_NSBMD, 0);
    return TRUE;
}

BOOL Gabon::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_GABON_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_GABON_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    return mProjectileModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_I_YUKIDAMA_NSBMD), 0, 0) != 0;
}

s32 Gabon::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x400);
    CombineOrClearAllMaterialFlags(mProjectileModel.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mProjectileModel.mModelResource, 1, 0x400);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gGabonYawByFacing[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x10000;
    mCenterOffset.z = 0;
    mStompSoundId = 0x6f;
    mMainTileContact.SetBoundsFromObject(this, &gGabonTopBounds, &gGabonUndersideBounds, &gGabonSideBounds, NULL);
    mCollider.SetupCollider(this, &gGabonColliderParams, 0);
    mCollider.AddToColliderList();
    SetCurrentFunc(&Gabon::AdvanceHoldThenProjectileFlight);
    return TRUE;
}

BOOL Gabon::AdvanceNormalState() {
    AdvanceCurrentFunc();
    RequestEndIfEveryPartOutside();
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

void Gabon::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    u8 contactSide = (collider->mHalfOverlapColumns[0] & 0x80000000) >> 31;
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    switch (stompResult) {
        case 1:
            mOwnerSlot = otherObject->mOwnerSlot;
            mContactSide = contactSide;
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
            return;
        case 0:
            if (GetBlueShellSlideKind(otherObject) == 1) {
                return;
            }
            TryResolveContactAndReflect(otherObject);
            return;
    }
}

BOOL Gabon::TryResolveContactAndReflect(SlotPlayer *other) {
    if (other->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
        u8 side = IsRightOfOther(other);
        mReflectTimer = 2;
        mReflectAngleY = mRotation.mAngleY;
        if (mFacing != side) {
            mReflectAngleY = gGabonYawByFacing[side];
        }
        return TRUE;
    }
    return FALSE;
}

void Gabon::ReactToStomp() {
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(0, 0xc00, -0x300, 0);
}

s32 Gabon::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    if (mReflectTimer != 0) {
        drawRotation.mAngleY = mReflectAngleY;
    }
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0x10000, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -0x10000, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    RefreshDrawScale();
    mModel.mDrawMatrix = gScratchMatrix;
    if (mIsOutsideView != 0) {
        mModel.mRenderObject.mFlag |= 4;
    } else {
        mModel.mRenderObject.mFlag &= ~4;
    }
    mModel.DrawWithScale(&mDrawScale);
    mModel.TryGetNodePosition(7, &mThrowNodePos);
    MtxFx43 nodeMatrix;
    Vec3 carriedNodeOffset = gGabonCarriedNodeOffset;
    mModel.TryGetNodeMatrix(gGabonCarriedNodeByFacing[mFacing], &nodeMatrix);
    MTX_MultVec43(&carriedNodeOffset, &nodeMatrix, &mCarriedNodePos);
    if (mIsProjectileShown != 0 && mIsOutsideView == 0) {
        drawPos.x = mProjectilePos.x;
        drawPos.y = mProjectilePos.y;
        drawPos.z = mProjectilePos.z;
        drawRotation.mAngleX = 0;
        drawRotation.mAngleY = 0;
        drawRotation.mAngleZ = 0;
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
        mProjectileModel.mDrawMatrix = gScratchMatrix;
        mProjectileModel.DrawWithScale(&mProjectileScale);
    }
    return TRUE;
}

void Gabon::NotifyEndRequested() {}

s32 Gabon::Release() {
    return TRUE;
}

BOOL Gabon::IsOutsideView() {
    mIsOutsideView = 0;
    if (ReactiveObject::IsOutsideView() != 0) {
        mIsOutsideView = 1;
    }
    return FALSE;
}

void Gabon::AdvanceVisualsAfterMove() {
    if (IsGabonFuncEqual(&mCurrentFunc, &Gabon::AdvanceProjectileFlightState)) {
        if (mModel.mFrameIndexCounter.mFramePosition < 0xc000) {
            mProjectilePos.x = mThrowNodePos.x;
            mProjectilePos.y = mThrowNodePos.y;
            mProjectilePos.z = mThrowNodePos.z;
            return;
        }
        mProjectilePos.x = mProjectilePos.x + mProjectileVelocity.mX;
        mProjectilePos.y = mProjectilePos.y + mProjectileVelocity.mY;
        mProjectileVelocity.mY = mProjectileVelocity.mY - 0x300;
        return;
    }
    if (IsGabonFuncEqual(&mCurrentFunc, &Gabon::AdvanceCarryProjectileState)) {
        mProjectilePos.x = mCarriedNodePos.x;
        mProjectilePos.y = mCarriedNodePos.y;
        mProjectilePos.z = mCarriedNodePos.z;
        return;
    }
    if (IsGabonFuncEqual(&mCurrentFunc, &Gabon::AdvanceThrowProjectileState)) {
        if (mModel.mFrameIndexCounter.mFramePosition < 0xc000) {
            mProjectilePos.x = mCarriedNodePos.x;
            mProjectilePos.y = mCarriedNodePos.y;
            mProjectilePos.z = mCarriedNodePos.z;
        }
    }
}

BOOL Gabon::RequestEndIfEveryPartOutside() {
    s32 outsideCount = 0;
    if (IsGabonFuncEqual(&mCurrentFunc, &Gabon::AdvanceHoldThenProjectileFlight) ||
        IsGabonFuncEqual(&mCurrentFunc, &Gabon::AdvanceTurnState)) {
        return RequestEndIfOutOfBounds(0);
    }
    if ((gCourseSetupFlags & 2) != 0) {
        return FALSE;
    }
    if (GetTileContactMaskedFlags(&mMainTileContact) != 0) {
        return FALSE;
    }
    BoundsRect bounds;
    bounds.mOffsetX = mBoundsOffset.mX << 12;
    bounds.mOffsetY = mBoundsOffset.mY << 12;
    bounds.mHalfWidth = mEndBoundsSize.mX << 11;
    bounds.mHalfHeight = mEndBoundsSize.mY << 11;
    if (IsBoundsOutsideEverySlotView(&mPos, &bounds, mContainingRectId) != 0 ||
        IsBoundsOutsideRectById(&mPos, &bounds, mContainingRectId) != 0) {
        outsideCount = outsideCount + 1;
    }
    bounds.mOffsetX = mBoundsOffset.mX << 12;
    bounds.mOffsetY = mBoundsOffset.mY << 12;
    bounds.mHalfWidth = 0x18000;
    bounds.mHalfHeight = 0x18000;
    if (IsBoundsOutsideEverySlotView(&mProjectilePos, &bounds, mContainingRectId) != 0 ||
        IsBoundsOutsideRectById(&mProjectilePos, &bounds, mContainingRectId) != 0) {
        outsideCount = outsideCount + 1;
    }
    if (outsideCount != 2) {
        return FALSE;
    }
    RequestEndAndAdjustEntry(mDefeated);
    return TRUE;
}
