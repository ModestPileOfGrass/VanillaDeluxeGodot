#include "ov032/v_pakkun.h"
#include "main/sound_requests.h"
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
#include "main/view_bounds_checks.h"
#include "matrix_4x3_basic_2.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

const s32 gVPakkunMoveVelocities[2] = {0x1000, -0x1000};
const s16 gVPakkunTimerFrameCounts[2] = {0x30, 0x60};
ProcessKindRecord gKindRecord25 = {{CreateVPakkun, 0x19, 0x21}, LoadVPakkunFiles};
const s16 gVPakkunAngleYPerCall[2] = {0x600, -0x600};
const s16 gVPakkunAngleZByKindIndex[4] = {0, -0x8000, -0x4000, 0x4000};
const Vec3 gVPakkunLocalPoint = {0, 0xc000, 0};
const s32 gVPakkunAnimationIndices[2] = {1, 3};
const s32 gVPakkunCoinOffsetsX[4] = {0, 0, 0x28000, -0x28000};
const s32 gVPakkunCoinOffsetsY[4] = {0x20000, -0x30000, -0x8000, -0x8000};
const s32 gVPakkunSecondColliderOffsetsX[4] = {0, 0, 0x8000, -0x8000};
const s32 gVPakkunCoinVelocityXByKind[4] = {0, 0, 0x1000, -0x1000};
const s32 gVPakkunSecondColliderOffsetsY[4] = {0, -0x10000, -0x8000, -0x8000};
ProcessKindRecord gKindRecord23 = {{CreateVPakkunKind23, 0x17, 0x1f}, LoadVPakkunFiles};
const s32 gVPakkunCenterOffsetsY[4] = {0x10000, -0x10000, 0, 0};
const s32 gVPakkunTileCheckOffsetsX[4] = {0, 0, 0x18000, -0x18000};
const s32 gVPakkunTileCheckOffsetsY[4] = {0x18000, -0x18000, 0, 0};
const s32 gVPakkunCenterOffsetsX[4] = {0, 0, 0x10000, -0x10000};
const s32 gVPakkunCoinVelocityYByKind[4] = {0x1800, 0, 0, 0};
ProcessKindRecord gKindRecord24 = {{CreateVPakkunKind24, 0x18, 0x20}, LoadVPakkunFiles};
const ColliderParams gVPakkunColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                               0, 0x93,   -2,     2,      ResolveEnemyOrPlayerContact};

Process *CreateVPakkunKind23(void) {
    return new VPakkun;
}

Process *CreateVPakkunKind24(void) {
    return new VPakkun;
}

Process *CreateVPakkun(void) {
    return new VPakkun;
}

Process *CreateVPakkunKind26(void) {
    return new VPakkun;
}

BOOL LoadVPakkunFiles(void) {
    AcquireHeapFileInActiveSlots(0xc71205f1, 0);
    AcquireHeapFileInActiveSlots(0xc71105f0, 0);
    return TRUE;
}

BOOL VPakkun::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(0xc71205f1);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(0xc71105f0);
    return mVPakkunNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

BOOL VPakkun::SetCurrentFunc(VPakkunFn newFunc, s32 funcArgument) {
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

void VPakkun::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&VPakkun::AdvanceHoldThenForwardMove, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

ProcessKindRecord gKindRecord26 = {{CreateVPakkunKind26, 0x1a, 0x22}, LoadVPakkunFiles};

void VPakkun::RefreshFacingAndYaw() {
    if ((mKindIndex & 2) != 0) {
        mFacing = GetNearestVerticalSignBit(this, &mPos) ^ 1;
    } else {
        mFacing = GetNearestHorizontalSignBit(this, &mPos) ^ 1;
    }
    u8 angleIndex = mFacing;
    if ((u8) (mKindIndex + 0xff) <= 1) {
        angleIndex = (angleIndex ^ 1) & 0xff;
    }
    mRotation.mAngleY = gVPakkunAngleYTargets[angleIndex];
}

BOOL VPakkun::AdvanceRotateToFacing() {
    u8 kindIndex = mKindIndex;
    u8 angleIndex = mTargetFacing;
    if ((u8) (kindIndex + 0xff) <= 1) {
        angleIndex = (angleIndex ^ 1) & 0xff;
    }
    s16 targetAngle = gVPakkunAngleYTargets[angleIndex];
    mRotation.mAngleY = mRotation.mAngleY + gVPakkunAngleYPerCall[angleIndex];
    if (angleIndex != 0) {
        if (mRotation.mAngleY <= targetAngle) {
            mFacing = mTargetFacing;
            mRotation.mAngleY = targetAngle;
            return TRUE;
        }
    } else if (mRotation.mAngleY >= targetAngle) {
        mFacing = mTargetFacing;
        mRotation.mAngleY = targetAngle;
        return TRUE;
    }
    return FALSE;
}

void VPakkun::AddProjectile() {
    Vector projectilePos(mProjectilePos);
    u8 packedBits;
    u8 highBits;
    if ((mKindIndex & 2) != 0) {
        packedBits = mKindIndex & 1;
        highBits = mFacing << 1;
        packedBits |= highBits;
    } else {
        packedBits = mFacing;
        highBits = mNearestSide << 1;
        packedBits |= highBits;
    }
    Vector unusedPos(0x1e99, 0x1e99, 0x1e99);
    AddDiagonalProjectile(projectilePos, packedBits, &unusedPos);
}

void VPakkun::RefreshNodeOffsetPositions() {
    MtxFx43 nodeMatrix;
    mVPakkunNsbmdAndNsbca.TryGetNodeMatrix(6, &nodeMatrix);
    Vec3 localPoint = gVPakkunLocalPoint;
    MTX_MultVec43(&localPoint, &nodeMatrix, &mProjectilePos);
    localPoint.y = 0x6000;
    localPoint.x = 0;
    localPoint.z = 0;
    MTX_MultVec43(&localPoint, &nodeMatrix, &mColliderNodePos);
}

BOOL VPakkun::AdvanceHoldThenForwardMove(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mVPakkunNsbmdAndNsbca.StartAnimation(gVPakkunAnimationIndices[mVariant], 0x40000000, 0x1000, 0);
        if ((mKindIndex & 2) != 0) {
            mHomeCoord = mPos.x;
        } else {
            mHomeCoord = mPos.y;
        }
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = 0;
        mTargetVelocity.z = 0;
        mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask & ~2;
        mCollider.mParams.mContactCallback = NULL;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask | 2;
        mCollider.mParams.mContactCallback = ResolveEnemyOrPlayerContact;
    } else {
        PlaneVector nearestOffset;
        SlotPlayer *nearestSlotObject = FindNearestSlotObject(&nearestOffset.mX, NULL);
        if (nearestSlotObject->mActionsBlocked != 0) {
            mTimer = 0x38;
            return TRUE;
        }
        if (mTimer != 0) {
            mTimer = mTimer - 1;
            return TRUE;
        }
        nearestOffset.mY = nearestSlotObject->mPos.y - (mPos.y + mCenterOffset.y);
        GetSlotPlayerNodePosRaised(nearestSlotObject);
        s32 distanceX = nearestOffset.mX;
        if (distanceX < 0) {
            distanceX = -distanceX;
        }
        if (distanceX < 0x1c && (mKindIndex & 2) == 0 && mKindIndex == 0) {
            return TRUE;
        }
        SetCurrentFunc(&VPakkun::AdvanceForwardMoveAndAnimation, 0);
    }
    return TRUE;
}

BOOL VPakkun::AdvanceForwardMoveAndAnimation(s32 funcArgument) {
    PlaneVector unusedVector;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mVPakkunNsbmdAndNsbca.StartAnimation(gVPakkunAnimationIndices[mVariant], 0x40000000, 0x1000, 0);
        u8 kindIndex = mKindIndex;
        if ((kindIndex & 2) != 0) {
            mVelocity.x = gVPakkunMoveVelocities[kindIndex & 1];
            mVelocity.y = 0;
            mVelocity.z = 0;
            mTargetVelocity.x = gVPakkunMoveVelocities[mKindIndex & 1];
            mTargetVelocity.y = 0;
            mTargetVelocity.z = 0;
        } else {
            mVelocity.x = 0;
            mVelocity.y = gVPakkunMoveVelocities[kindIndex & 1];
            mVelocity.z = 0;
            s32 targetVelocityY = gVPakkunMoveVelocities[mKindIndex & 1];
            mTargetVelocity.x = 0;
            mTargetVelocity.y = targetVelocityY;
            mTargetVelocity.z = 0;
        }
        mTimer = 0x20;
        RefreshFacingAndYaw();
        RefreshTargetFacing();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
            AdvancePosByVelocity();
        }
        AdvanceRotateToFacing();
        if (mVariant != 0 && (((u32) mVPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition << 4) >> 16) > 8) {
            UpdateNodeAngleToNearest();
        }
        mVPakkunNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        s32 framePosition = mVPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
        if (framePosition == 0x2e000 || framePosition == 0x3b000 || framePosition == 0x49000) {
            StartSoundId(SE_EMY_PAKKUN_MOUTH, &mPos);
        }
        if (mVPakkunNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
            if ((mKindIndex & 2) != 0 && mVariant == 0) {
                mTimer = 0x38;
            } else {
                mTimer = gVPakkunTimerFrameCounts[mVariant];
            }
            SetCurrentFunc(&VPakkun::AdvanceRotateAndAddProjectiles, 0);
            return TRUE;
        }
    }
    return TRUE;
}

void VPakkun::RefreshTargetFacing() {
    if ((mKindIndex & 2) != 0) {
        mTargetFacing = GetNearestVerticalSignBit(this, &mPos);
    } else {
        mTargetFacing = GetNearestHorizontalSignBit(this, &mPos);
    }
}

void VPakkun::UpdateNodeAngleToNearest() {
    s32 nearestOffsetX;
    s32 nearestOffsetY;
    FindNearestSlotObject(&nearestOffsetX, &nearestOffsetY);
    s32 outsideRange;
    if (nearestOffsetX > -0x50 && nearestOffsetX < 0x50) {
        outsideRange = 0;
    } else {
        outsideRange = 1;
    }
    if ((mKindIndex & 2) != 0) {
        mNearestSide = mFacing;
    } else {
        mNearestSide = (nearestOffsetY & 0x80000000) >> 31;
    }
    ApproachTargetAngleByDivisorNoMin(
        &mNodeAngleX, gVPakkunNodeAngleXTargets[(mKindIndex << 2) + (outsideRange << 1) + mNearestSide], 8, 0x400);
}

BOOL VPakkun::AdvanceRotateAndAddProjectiles(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if (mVariant == 0) {
            mVPakkunNsbmdAndNsbca.StartAnimation(0, 0, 0x1000, 0);
        }
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = 0;
        mTargetVelocity.z = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        u8 rotationFinished = AdvanceRotateToFacing();
        if (rotationFinished != 0) {
            mHasAddedProjectile = 0;
            RefreshTargetFacing();
        }
        if (mVariant != 0) {
            UpdateNodeAngleToNearest();
        }
        if (mTimer != 0) {
            if (mHasAddedProjectile == 0) {
                mTimer = mTimer - 1;
            }
            if (mVariant != 0) {
                u8 patternIndex = (mCreationParam & 0x30) >> 4;
                if (patternIndex == 0 && mTimer == 0x28 || patternIndex == 1 && (mTimer == 0x10 || mTimer == 0x40) ||
                    patternIndex == 2 && (mTimer == 8 || mTimer == 0x30 || mTimer == 0x58) ||
                    patternIndex == 3 && (mTimer == 0x10 || mTimer == 0x1b || mTimer == 0x26 || mTimer == 0x31 ||
                                          mTimer == 0x3c || mTimer == 0x47)) {
                    if (rotationFinished != 0) {
                        AddProjectile();
                        mHasAddedProjectile = 1;
                    } else if (mHasAddedProjectile == 0) {
                        mTimer += 1;
                    }
                }
            }
        } else if (rotationFinished != 0) {
            SetCurrentFunc(&VPakkun::AdvanceReverseMoveAndAnimation, 0);
            return TRUE;
        }
        mVPakkunNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        s32 framePosition = mVPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
        if (framePosition == 0x6000 || framePosition == 0x13000 || framePosition == 0x21000) {
            StartSoundId(SE_EMY_PAKKUN_MOUTH, &mPos);
        }
    }
    return TRUE;
}

BOOL VPakkun::AdvanceReverseMoveAndAnimation(s32 funcArgument) {
    PlaneVector unusedVector;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mVPakkunNsbmdAndNsbca.StartAnimation(gVPakkunAnimationIndices[mVariant], 0x40000000, -0x1000, 0);
        mVPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition =
            (u16) (mVPakkunNsbmdAndNsbca.mFrameIndexCounter.GetFrameCount() - 1) << 12;
        u8 kindIndex = mKindIndex;
        if ((kindIndex & 2) != 0) {
            mVelocity.x = -gVPakkunMoveVelocities[kindIndex & 1];
            mVelocity.y = 0;
            mVelocity.z = 0;
            mTargetVelocity.x = -gVPakkunMoveVelocities[mKindIndex & 1];
            mTargetVelocity.y = 0;
            mTargetVelocity.z = 0;
        } else {
            mVelocity.x = 0;
            mVelocity.y = -gVPakkunMoveVelocities[kindIndex & 1];
            mVelocity.z = 0;
            s32 targetVelocityY = -gVPakkunMoveVelocities[mKindIndex & 1];
            mTargetVelocity.x = 0;
            mTargetVelocity.y = targetVelocityY;
            mTargetVelocity.z = 0;
        }
        mTimer = 0x20;
        mTargetFacing = mTargetFacing ^ 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
            AdvancePosByVelocity();
        }
        AdvanceRotateToFacing();
        if (mVariant != 0) {
            ApproachTargetAngleByDivisorNoMin(&mNodeAngleX, 0, 6, 0x1800);
        }
        mVPakkunNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        s32 framePosition = mVPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
        if (framePosition == 0x2e000 || framePosition == 0x3b000 || framePosition == 0x49000) {
            StartSoundId(SE_EMY_PAKKUN_MOUTH, &mPos);
        }
        if (mVPakkunNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
            if ((mKindIndex & 2) != 0) {
                mPos.x = mHomeCoord;
                mTimer = gVPakkunTimerFrameCounts[mVariant];
                SetCurrentFunc(&VPakkun::AdvanceHoldThenForwardMove, 0);
                return TRUE;
            } else {
                mPos.y = mHomeCoord;
                mTimer = gVPakkunTimerFrameCounts[mVariant];
                SetCurrentFunc(&VPakkun::AdvanceHoldThenForwardMove, 0);
                return TRUE;
            }
        }
    }
    return TRUE;
}

BOOL VPakkun::AdvanceBurstAndRequestEnd(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        Vector burstPos(mPos);
        Vector *centerOffset = &mCenterOffset;
        burstPos.x = burstPos.x + centerOffset->x;
        burstPos.y = burstPos.y + centerOffset->y;
        CreateEmitters121And122At(burstPos);
        mCollider.RemoveFromColliderList();
        mSecondCollider.RemoveFromColliderList();
        RequestEndAndAdjustEntry(1);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    }
    return TRUE;
}

s32 VPakkun::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    if (mKindNumber == 0x17) {
        mKindIndex = 0;
    } else if (mKindNumber == 0x18) {
        mKindIndex = 1;
    } else if (mKindNumber == 0x19) {
        mKindIndex = 2;
    } else if (mKindNumber == 0x1a) {
        mKindIndex = 3;
    }
    u8 centerTableIndex = mKindIndex;
    mCenterOffset.x = gVPakkunCenterOffsetsX[centerTableIndex];
    mCenterOffset.y = gVPakkunCenterOffsetsY[centerTableIndex];
    mCenterOffset.z = 0;
    mCoinPos.mX = mPos.x + gVPakkunCoinOffsetsX[mKindIndex];
    mCoinPos.mY = mPos.y + gVPakkunCoinOffsetsY[mKindIndex];
    mTileCheckPos.mX = mPos.x + gVPakkunTileCheckOffsetsX[mKindIndex];
    mTileCheckPos.mY = mPos.y + gVPakkunTileCheckOffsetsY[mKindIndex];
    mVariant = mCreationParam & 1;
    mNodeAngleX = 0;
    mVPakkunNsbmdAndNsbca.SetRenderObjectCallback(WriteVPakkunNodeRotationX, NULL, 6, 2);
    mVPakkunNsbmdAndNsbca.mRenderObject.mPtrUser = this;
    mPos.z = -0x100000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCollider.SetupCollider(this, &gVPakkunColliderParams, 0);
    mCollider.AddToColliderList();
    mSecondCollider.SetupCollider(this, &gVPakkunColliderParams, 0);
    u8 colliderTableIndex = mKindIndex;
    mSecondCollider.mParams.mOffsetX =
        gVPakkunColliderParams.mOffsetX + gVPakkunSecondColliderOffsetsX[colliderTableIndex];
    mSecondCollider.mParams.mOffsetY =
        gVPakkunColliderParams.mOffsetY + gVPakkunSecondColliderOffsetsY[colliderTableIndex];
    mSecondCollider.AddToColliderList();
    RefreshFacingAndYaw();
    mRotation.mAngleZ = gVPakkunAngleZByKindIndex[mKindIndex];
    mVerticalAcceleration = 0;
    SetCurrentFunc(&VPakkun::AdvanceHoldThenForwardMove, 0);
    mPendingReactions = mPendingReactions & ~6;
    return TRUE;
}

BOOL VPakkun::AdvanceNormalState() {
    if (GetTileValueAtFixedPos(mTileCheckPos.mX, mTileCheckPos.mY) == 0) {
        RequestEndAndAdjustEntry(1);
        return TRUE;
    }
    AdvanceCurrentFuncOrDefault(0);
    RequestEndIfOutOfBounds(0);
    s32 nodeX = mColliderNodePos.x;
    s32 posX = mPos.x;
    s32 nodeY = mColliderNodePos.y;
    s32 posY = mPos.y;
    mCollider.mParams.mOffsetX = nodeX - posX;
    mCollider.mParams.mOffsetY = nodeY - posY;
    mSecondCollider.ResetContactsKeepPrevBits();
    return TRUE;
}

void WriteVPakkunNodeRotationX(NNSG3dRS *renderState) {
    s32 currentNode;
    if ((renderState->mFlag & 0x10) != 0) {
        currentNode = renderState->mCurrentNodeDesc;
    } else {
        currentNode = -1;
    }
    NNSG3dJntAnmResult *jointAnmResult = renderState->mJntAnmResult;
    VPakkun *vPakkun = (VPakkun *) renderState->mRenderObj->mPtrUser;
    if (currentNode != 6) {
        return;
    }
    jointAnmResult->mFlag = jointAnmResult->mFlag & ~2;
    WriteRotationMatrixX(&gScratchMatrix, vPakkun->mNodeAngleX);
    CopyMatrix(gScratchMatrix.mAxes.mElements, jointAnmResult->mRot.mElements);
}

s32 VPakkun::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    mVPakkunNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    if (mIsOutsideView != 0) {
        mVPakkunNsbmdAndNsbca.mRenderObject.mFlag = mVPakkunNsbmdAndNsbca.mRenderObject.mFlag | 4;
    } else {
        mVPakkunNsbmdAndNsbca.mRenderObject.mFlag = mVPakkunNsbmdAndNsbca.mRenderObject.mFlag & ~4;
    }
    mVPakkunNsbmdAndNsbca.DrawWithScale(&mScale);
    RefreshNodeOffsetPositions();
    return TRUE;
}

void VPakkun::NotifyEndRequested() {}

s32 VPakkun::Release() {
    mSecondCollider.RemoveFromColliderList();
    return TRUE;
}

void VPakkun::ReactToProjectile() {
    Vector *centerOffset = &mCenterOffset;
    Vector centerPos(mPos);
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    CreateCoinWithTableVelocity();
    AddScoreAtOffsetUnlessTwoSlots(1, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &centerPos);
    SetCurrentFunc(&VPakkun::AdvanceBurstAndRequestEnd, 0);
}

const s16 gVPakkunNodeAngleXTargets[16] = {0x2000, 0x6000, 0x3000, 0x5000, 0x6000, 0x2000, 0x5000, 0x3000,
                                           0x2000, 0x2000, 0x1000, 0x1000, 0x2000, 0x2000, 0x1000, 0x1000};

void VPakkun::ReactToSpinJumpContact() {
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    AddScoreAtOffsetUnlessTwoSlots(1, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &centerPos);
    SetCurrentFunc(&VPakkun::AdvanceBurstAndRequestEnd, 0);
}

void VPakkun::ReactToEnemyContact() {
    SetCurrentFunc(&VPakkun::AdvanceBurstAndRequestEnd, 0);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
}

const s16 gVPakkunAngleYTargets[2] = {0x4000, -0x4000};

void VPakkun::ReactToPlayerAttack() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector *centerOffset = &mCenterOffset;
    Vector centerPos(mPos);
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    if (slotPlayer->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_LIMIT) {
        slotPlayer->mAttackChainCount = slotPlayer->mAttackChainCount + 1;
    }
    if (slotPlayer->mAttackChainCount > SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        slotPlayer->mAttackChainCount = SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mAttackChainCount, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &centerPos);
    SetCurrentFunc(&VPakkun::AdvanceBurstAndRequestEnd, 0);
}

void VPakkun::ReactToRecordedContact() {
    ReactToGiantContact();
}

void VPakkun::ReactToGiantContact() {
    GetObjectBySlot(mOwnerSlot);
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    AddScoreAtOffsetUnlessTwoSlots(1, centerOffset->x, centerOffset->y, mOwnerSlot);
    AddGaugeValueClamped(mOwnerSlot, 10);
    StartSoundId(SE_PLY_STAR_ATTACK, &centerPos);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &centerPos);
    SetCurrentFunc(&VPakkun::AdvanceBurstAndRequestEnd, 0);
}

void VPakkun::ReactToBlueShellSlide() {
    GetObjectBySlot(mOwnerSlot);
    Vector centerPos(mPos);
    Vector *centerOffset = &mCenterOffset;
    centerPos.x = centerPos.x + centerOffset->x;
    centerPos.y = centerPos.y + centerOffset->y;
    AddScoreAtOffsetUnlessTwoSlots(1, centerOffset->x, centerOffset->y, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &centerPos);
    SetCurrentFunc(&VPakkun::AdvanceBurstAndRequestEnd, 0);
}

void VPakkun::CreateCoinWithTableVelocity() {
    Vector coinPos;
    coinPos.x = mCoinPos.mX;
    coinPos.y = mCoinPos.mY;
    coinPos.z = 0x80000;
    ReactiveObject *coin = (ReactiveObject *) CreateWithStartValues(PROCESS_KIND_COIN, 5, &coinPos, 0, 0, 0);
    if (coin != NULL) {
        coin->mPos.x = coin->mPos.x - 0x8000;
        coin->mVelocity.x = gVPakkunCoinVelocityXByKind[mKindIndex];
        coin->mVelocity.y = gVPakkunCoinVelocityYByKind[mKindIndex];
    }
}

BOOL VPakkun::IsOutsideView() {
    mIsOutsideView = 0;
    if (ReactiveObject::IsOutsideView() != 0) {
        mIsOutsideView = 1;
    }
    return FALSE;
}

s32 VPakkun::ReactToHazard() {}
