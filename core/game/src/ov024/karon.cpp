#include "ov024/karon.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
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
#include "ov011/slot_player_facing_power_acceleration.h"
#include "ov024/dossun.h"
#include "ov024/firebar_1.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "ov000/tile_contact_find.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "ov000/world_object.h"
#include "angle.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL IsSameFuncEntry(KaronFn *funcEntry, KaronFn *otherFuncEntry) {
    if (funcEntry == otherFuncEntry) {
        return TRUE;
    }
    return FALSE;
}

Process *CreateKaron(void) {
    return new Karon;
}

Process *CreateLargeKaron(void) {
    return new LargeKaron;
}

BOOL LoadKaronFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KARON_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KARON_HEAD_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KARON_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KARON_HEAD_NSBCA, 0);
    return TRUE;
}

BOOL Karon::SetCurrentFunc(KaronFn *newFuncEntry) {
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

void Karon::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gKaronDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Karon::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {
    s32 halfOverlapColumn = mCollider.mHalfOverlapColumns[4];
    u8 facing = mFacing;
    if ((facing == 1 && halfOverlapColumn > 0) || (facing == 0 && halfOverlapColumn < 0)) {
        if (IsSameFuncEntry(mCurrentFuncEntry, &gKaronDefaultFuncEntry)) {
            SetCurrentFunc(&gKaronFlipFacingFuncEntry);
        }
    }
}

void Karon::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (!IsSameFuncEntry(mCurrentFuncEntry, &gKaronDefaultFuncEntry) &&
        !IsSameFuncEntry(mCurrentFuncEntry, &gKaronNodeAngleOscillationFuncEntry) &&
        !IsSameFuncEntry(mCurrentFuncEntry, &gKaronFlipFacingFuncEntry)) {
        return;
    }
    u8 notStomped = 0;
    if (mIsLarge != 0) {
        s32 stompResult = ResolveStompContact(collider, 0x480, 1, 1);
        if (stompResult != 0) {
            if (stompResult != 2) {
                KaronFn *funcEntry = mCurrentFuncEntry;
                if (IsSameFuncEntry(funcEntry, &gKaronNodeAngleOscillationFuncEntry)) {
                    mNodeAngleIndex = 0;
                } else {
                    mSavedFuncEntry = funcEntry;
                    SetCurrentFunc(&gKaronNodeAngleOscillationFuncEntry);
                }
            }
        } else {
            notStomped += 1;
        }
    } else {
        s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
        if (stompResult != 0) {
            if (stompResult != 2) {
                mSavedFuncEntry = mCurrentFuncEntry;
                SetCurrentFunc(&gKaronDetachAnimationFuncEntry);
                mHoldTimerSelector = 0;
                StartSoundId(SE_EMY_KALON, &mPos);
            }
        } else {
            notStomped += 1;
        }
    }
    if (notStomped == 0) {
        return;
    }
    if (ResolveBlueShellSlideContact(collider, reactiveObject) != 0) {
        SetCurrentFunc(&gKaronFlipFacingFuncEntry);
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    mFacing = IsRightOfOther(reactiveObject);
    if (IsSameFuncEntry(mCurrentFuncEntry, &gKaronFlipFacingFuncEntry)) {
        SetCurrentFunc(&gKaronDefaultFuncEntry);
    }
    mRotation.mAngleY = gKaronAngleYByFacing[mFacing];
    mVelocity.x = gKaronVelocityXByFacing[mFacing];
}

void Karon::ReactToGroundPoundDive() {
    if (!IsSameFuncEntry(mCurrentFuncEntry, &gKaronDefaultFuncEntry) &&
        !IsSameFuncEntry(mCurrentFuncEntry, &gKaronNodeAngleOscillationFuncEntry) &&
        !IsSameFuncEntry(mCurrentFuncEntry, &gKaronFlipFacingFuncEntry)) {
        return;
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    Vector centerPos = mPos;
    Vector &centerOffset = mCenterOffset;
    if (slotPlayer->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
        slotPlayer->mStompChainCount = slotPlayer->mStompChainCount + 1;
    }
    slotPlayer->mStompJumpKind = slotPlayer->mStompJumpKind + 1;
    slotPlayer->mStompJumpKind = slotPlayer->mStompJumpKind % 4;
    if (slotPlayer->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
        slotPlayer->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mStompChainCount, 0, 0x18000, slotPlayer->mOwnerSlot);
    centerPos += centerOffset;
    StartSoundId(SE_EMY_KAME_KERU, &centerPos);
    mSavedFuncEntry = mCurrentFuncEntry;
    if (mIsLarge == 0) {
        mHoldTimerSelector = 1;
    }
    SetCurrentFunc(&gKaronDetachAnimationFuncEntry);
    StartSoundId(SE_EMY_KALON, &centerPos);
}

void Karon::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
}

void Karon::ReactToStomp() {}

u32 Karon::RefreshContactBits() {
    u32 contactBits = 0;
    if (RefreshSurfaceVelocity() != 0) {
        mVelocity.y = 0;
        contactBits |= 1;
    }
    if (mMainTileContact.RefreshContactFlags(0) != 0) {
        contactBits |= 2;
    }
    s32 velocityIfMovingLeft = 0;
    s32 velocityIfNotMovingLeft = 0;
    if (mPos.x < mPrevPos.x) {
        velocityIfMovingLeft = -1;
    } else {
        velocityIfNotMovingLeft = -1;
    }
    if (mMainTileContact.RefreshSideContactFlags(&velocityIfMovingLeft, 0) != 0) {
        contactBits |= 4;
    }
    mMainTileContact.RefreshSideContactFlags(&velocityIfNotMovingLeft, 0);
    return contactBits;
}

BOOL Karon::AdvanceMoveByFacing() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(2, 0, 0x800, 0);
        mKaronHeadNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        mVelocity.x = gKaronVelocityXByFacing[mFacing];
        mLastSurfaceVelocityX = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 contactBits = RefreshContactBits();
        if (contactBits & 1) {
            mWasOnSurface = 1;
            mWasOnMovingSurface = 0;
            mVelocity.x = gKaronVelocityXByFacing[mFacing];
            if (mSurfaceVelocity.x != 0) {
                mWasOnMovingSurface = 1;
                mLastSurfaceVelocityX = mSurfaceVelocity.x;
            }
        } else if (mWasOnSurface != 0) {
            mWasOnSurface = 0;
            if (mWasOnMovingSurface != 0) {
                mVelocity.x = mLastSurfaceVelocityX;
            } else {
                mPos.x = mPrevPos.x;
                mMainTileContact.RefreshTopContactWithLine();
                SetCurrentFunc(&gKaronFlipFacingFuncEntry);
            }
            mWasOnMovingSurface = 0;
        }
        if (contactBits & 4) {
            if (mVelocity.x != 0) {
                SetCurrentFunc(&gKaronFlipFacingFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Karon::AdvanceFlipFacingAndRotateYaw() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mRotation.mAngleY = gFacingByHorizontalBits[mFacing];
        mFacing = mFacing ^ 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshContactBits();
        if (AdvanceRotationToLimit(gKaronAngleYByFacing, gKaronRotateYawPerCallByFacing) != 0) {
            SetCurrentFunc(&gKaronDefaultFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Karon::AdvanceNodeAngleOscillation() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mIsNodeAngleActive = 1;
        mNodeAngleIndex = 0;
    } else if (step != FUNC_STEP_EXIT) {
        mVelocity.x = 0;
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshContactBits();
        mNodeAngle = mNodeAngle + gKaronNodeAngleStepsPerCall[mNodeAngleIndex];
        u8 reachedLimit = 0;
        if ((mNodeAngleIndex & 1) == 0) {
            s16 limit = gKaronNodeAngleLimits[mNodeAngleIndex];
            if (mNodeAngle <= limit) {
                reachedLimit++;
                mNodeAngle = limit;
            }
        } else {
            s16 limit = gKaronNodeAngleLimits[mNodeAngleIndex];
            if (mNodeAngle >= limit) {
                reachedLimit++;
                mNodeAngle = limit;
            }
        }
        if (reachedLimit != 0) {
            mNodeAngleIndex = mNodeAngleIndex + 1;
            if (mNodeAngleIndex >= 0xc) {
                SetCurrentFunc(mSavedFuncEntry);
            }
        }
    }
    return TRUE;
}

void Karon::AdvanceHeadFall() {
    mHeadVelocity.y = mHeadVelocity.y - 0x300;
    if (mHeadVelocity.y <= -0x4000) {
        mHeadVelocity.y = -0x4000;
    }
    {
        Vector posAfterVelocity = ComputeVectorSum(mHeadPos, mHeadVelocity);
        Vector newPos = ComputeVectorSum(posAfterVelocity, mHeadSurfaceVelocity);
        mHeadPos.x = newPos.x;
        mHeadPos.y = newPos.y;
        mHeadPos.z = newPos.z;
    }
    mHeadTileContact.RefreshTopContactWithLine();
    if ((mHeadTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
        mHeadVelocity.y = 0;
        if (mHeadContactCount >= 2) {
            mHeadVelocity.x = 0;
            mHeadAnglePerCall = 0;
        } else {
            mHeadVelocity.y = 0x1000;
            mHeadContactCount = mHeadContactCount + 1;
            mHeadAnglePerCall = mHeadAnglePerCall - 0x100;
        }
        Vector *surfaceVelocity = &mHeadTileContact.mSurfaceVelocity;
        mHeadSurfaceVelocity.x = surfaceVelocity->x;
        mHeadSurfaceVelocity.y = surfaceVelocity->y;
        mHeadSurfaceVelocity.z = surfaceVelocity->z;
    } else {
        mHeadSurfaceVelocity.x = 0;
        mHeadSurfaceVelocity.y = 0;
        mHeadSurfaceVelocity.z = 0;
    }
    mHeadTileContact.RefreshContactFlags(0);
    if (mHeadTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
        mHeadVelocity.x = -mHeadVelocity.x;
    }
}

void Karon::AdvanceHeadDetachAndFall() {
    mHeadTileContact.mContactFlags = 0;
    if (mHasStartedDetach == 0) {
        return;
    }
    u32 frameIndex = (u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16;
    if (frameIndex == 7) {
        mIsHeadDetached = 1;
        mHeadPos.x = mHeadNodePos.x;
        mHeadPos.y = mHeadNodePos.y;
        mHeadPos.z = mHeadNodePos.z;
        mHeadPos.x = mHeadPos.x + gKaronHeadStartOffsetXByFacing[mFacing];
        mHeadPos.y = mHeadPos.y - 0x8000;
        mHeadVelocity.x = gKaronHeadVelocityXByFacing[mFacing];
        mHeadVelocity.y = 0x2000;
        mHeadRotation.mAngleY = mRotation.mAngleY;
        mHeadContactCount = 0;
        mHeadAnglePerCall = gKaronHeadAnglePerCall[0];
    } else if (frameIndex > 7) {
        AdvanceHeadFall();
        mHeadRotation.mAngleX = mHeadRotation.mAngleX + mHeadAnglePerCall;
    }
}

BOOL Karon::AdvanceDetachAnimation() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mModel.StartAnimation(0, 0x40000000, 0x800, 0);
        mAlwaysInView = 1;
        mHasStartedDetach = 1;
        mCollider.mParams.mSecondCategoryMask =
            mCollider.mParams.mSecondCategoryMask & ~COLLIDER_SECOND_BIT_CARRIED_SLIDING;
        mCollider.mParams.mFlags = mCollider.mParams.mFlags | COLLIDER_FLAG_IGNORED_BY_REACTIVE;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshContactBits();
        AdvanceHeadDetachAndFall();
        if (mModel.mFrameIndexCounter.IsAtEnd() == 1) {
            SetCurrentFunc(&gKaronHoldDetachedFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Karon::AdvanceHoldDetached() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        if (mHoldTimerSelector != 0) {
            mDetachedHoldTimer = 0xc0;
        } else {
            mDetachedHoldTimer = 0x80;
        }
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshContactBits();
        AdvanceHeadDetachAndFall();
        if (mDetachedHoldTimer != 0) {
            mDetachedHoldTimer = mDetachedHoldTimer - 1;
        } else {
            SetCurrentFunc(&gKaronHeadReattachFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Karon::AdvanceHeadReattach() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mIsHeadAtNode = 0;
        mUnk_6bf = 0;
        mIsHeadAnimationPaused = 1;
        mFirstTimer = 0x20;
        mHeadAngleToggleFrames = 0;
        mHasStartedReattachAnimation = 0;
    } else if (step == FUNC_STEP_EXIT) {
        mHoldTimerSelector = 0;
        mCollider.mParams.mSecondCategoryMask =
            mCollider.mParams.mSecondCategoryMask | COLLIDER_SECOND_BIT_CARRIED_SLIDING;
        mCollider.mParams.mFlags = mCollider.mParams.mFlags & ~COLLIDER_FLAG_IGNORED_BY_REACTIVE;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshContactBits();
        if (mFirstTimer == 0) {
            mIsHeadAnimationPaused = 0;
            if (mIsHeadAtNode != 0) {
                mHeadPos.x = mHeadNodePos.x;
                mHeadPos.y = mHeadNodePos.y;
                mHeadPos.z = mHeadNodePos.z;
            } else {
                Vector headDelta = ComputeVectorDifference(mHeadNodePos, mHeadPos);
                headDelta.z = 0;
                {
                    Vector normalized = NormalizeUnlessZero(headDelta);
                    headDelta.x = normalized.x;
                    headDelta.y = normalized.y;
                    headDelta.z = normalized.z;
                }
                headDelta.MultiplyInPlace(0x2000);
                mHeadPos.x = mHeadPos.x + headDelta.x;
                mHeadPos.y = mHeadPos.y + headDelta.y;
                s32 distanceX = mHeadNodePos.x - mHeadPos.x;
                if (distanceX < 0) {
                    distanceX = -distanceX;
                }
                s32 distanceY = mHeadNodePos.y - mHeadPos.y;
                if (distanceY < 0) {
                    distanceY = -distanceY;
                }
                if (distanceX < 0x4000 && distanceY < 0x4000) {
                    mIsHeadAtNode = 1;
                }
            }
            if (mHeadRotation.mAngleX != 0) {
                mHeadRotation.mAngleX = mHeadRotation.mAngleX + 0x800;
                if (mHeadRotation.mAngleX >= -0x400 && mHeadRotation.mAngleX < 0x400) {
                    mHeadRotation.mAngleX = 0;
                }
            }
        } else if (mFirstTimer != 0) {
            mHeadAngleToggleFrames = mHeadAngleToggleFrames + 1;
            AdvanceHeadFall();
            mHeadRotation.mAngleX = mHeadRotation.mAngleX + gKaronHeadAnglePerCall[(mHeadAngleToggleFrames >> 2) & 1];
        }
        BOOL isBodyAnimationHeld;
        if (mPos.y - mHeadPos.y < 0x10000) {
            isBodyAnimationHeld = FALSE;
            if (mIsHeadAtNode == 0) {
                if (((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16) == 0x37) {
                    isBodyAnimationHeld = TRUE;
                }
            }
        } else {
            isBodyAnimationHeld = TRUE;
        }
        if (isBodyAnimationHeld == 0 && mHasStartedReattachAnimation == 0) {
            mHasStartedReattachAnimation = 1;
            StartSoundId(SE_EMY_KALON_REVIVAL, &mPos);
            mModel.StartAnimation(1, 0x40000000, 0x800, 0);
        }
        if (((u32) (mModel.mFrameIndexCounter.mFramePosition << 4) >> 16) >= 0x38) {
            mIsHeadDetached = 0;
        }
        if (mHasStartedReattachAnimation != 0 && mModel.mFrameIndexCounter.IsAtEnd() == 1) {
            if (mSavedFuncEntry == &gKaronFlipFacingFuncEntry) {
                SetCurrentFunc(mSavedFuncEntry);
            } else if (mSavedFuncEntry == &gKaronNodeAngleOscillationFuncEntry) {
                if (mFacing == GetNearestHorizontalSignBit(this, &mPos)) {
                    SetCurrentFunc(&gKaronDefaultFuncEntry);
                } else {
                    SetCurrentFunc(&gKaronFlipFacingFuncEntry);
                }
            } else if (mFacing == GetNearestHorizontalSignBit(this, &mPos)) {
                SetCurrentFunc(mSavedFuncEntry);
            } else {
                SetCurrentFunc(&gKaronFlipFacingFuncEntry);
            }
            mAlwaysInView = 0;
        }
        if (isBodyAnimationHeld == 0 && mHasStartedReattachAnimation != 0) {
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
        if (mIsHeadAnimationPaused == 0) {
            mKaronHeadNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Karon::IsHeadOutsideViewsWithoutContact() {
    if (gCourseSetupFlags & 2) {
        return FALSE;
    }
    if (GetTileContactMaskedFlags(&mHeadTileContact) != 0) {
        return FALSE;
    }
    BoundsRect headBounds;
    headBounds.mOffsetX = 0;
    headBounds.mOffsetY = 0x8000;
    headBounds.mHalfWidth = 0x10000;
    headBounds.mHalfHeight = 0x10000;
    if (IsBoundsOutsideEverySlotView(&mHeadPos, &headBounds, mContainingRectId) != 0 ||
        IsBoundsOutsideRectById(&mHeadPos, &headBounds, mContainingRectId) != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL Karon::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *bodyModelFileData = FindSlotFileData(FILE_ENEMY_KARON_BODY_NSBMD);
    NNSG3dResFileHeader *bodyAnimationFileData = FindSlotFileData(FILE_ENEMY_KARON_NSBCA);
    if (mModel.TryInitModelAndAnm(bodyModelFileData, bodyAnimationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *headModelFileData = FindSlotFileData(FILE_ENEMY_KARON_HEAD_NSBMD);
    NNSG3dResFileHeader *headAnimationFileData = FindSlotFileData(FILE_ENEMY_KARON_HEAD_NSBCA);
    if (mKaronHeadNsbmdAndNsbca.TryInitModelAndAnm(headModelFileData, headAnimationFileData, 0, 0, 0) != 0) {
        return TRUE;
    }
    return FALSE;
}

void Karon::SetRenderObjectUser(void *user) {
    mModel.mRenderObject.mPtrUser = user;
}

void WriteKaronNodeRotationZ(NNSG3dRS *nodeCallbackState) {
    if (nodeCallbackState->mC[1] != 3) {
        return;
    }
    Karon *karon = (Karon *) nodeCallbackState->mRenderObj->mPtrUser;
    if (karon == NULL) {
        return;
    }
    if (karon->mIsNodeAngleActive == 0) {
        return;
    }
    nodeCallbackState->mJntAnmResult->mFlag = nodeCallbackState->mJntAnmResult->mFlag & ~2;
    WriteRotationMatrixZ(&gScratchMatrix, karon->mNodeAngle);
    CopyMatrix(gScratchMatrix.mAxes.mElements, nodeCallbackState->mJntAnmResult->mRot.mElements);
}

void Karon::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mModel.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}

s32 Karon::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    if (mKindNumber == PROCESS_KIND_KARON) {
        mScale.x = 0x1e00;
        mScale.y = 0x1e00;
        mScale.z = 0x1e00;
        mCollider.SetupCollider(this, &gKaronColliderParams, 0);
        mMainTileContact.SetBoundsFromObject(this, &gKaronMainTopBounds, NULL, &gKaronSmallSideBounds, NULL);
        mHeadRotationOffsetY = ANGLE_HALF_TURN;
        mIsLarge = 0;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x8000;
        mCenterOffset.z = 0;
        mEndBoundsSize.mX = 0x30;
        mEndBoundsSize.mY = 0x30;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 8;
        mViewBoundsSize.mX = 0x30;
        mViewBoundsSize.mY = 0x30;
    } else {
        SetRenderObjectCallback(WriteKaronNodeRotationZ);
        SetRenderObjectUser(this);
        mScale.x = 0x3000;
        mScale.y = 0x3000;
        mScale.z = 0x3000;
        mCollider.SetupCollider(this, &gLargeKaronColliderParams, 0);
        mMainTileContact.SetBoundsFromObject(this, &gKaronMainTopBounds, NULL, &gKaronLargeSideBounds, NULL);
        mHeadRotationOffsetY = 0xa000;
        mIsLarge = 1;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0xc000;
        mCenterOffset.z = 0;
        mEndBoundsSize.mX = 0x30;
        mEndBoundsSize.mY = 0x40;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0xc;
        mViewBoundsSize.mX = 0x30;
        mViewBoundsSize.mY = 0x40;
    }
    mMainTileContact.mPrevPos.mX = mPos.x;
    mCollider.AddToColliderList();
    mHeadTileContact.SetBoundsFromPointers(&mHeadPos, &mHeadVelocity, &mOwnerSlot, &gKaronHeadTopBounds,
                                           &gKaronHeadUndersideBounds, &gKaronHeadSideBounds, NULL);
    mHeadTileContact.mOwner = this;
    mHeadTileContact.mLineAttachment = &mHeadLineAttachment;
    mHeadLineAttachment.SetupPosition(&mHeadPos, 0);
    mHeadLineAttachment.mTileContact = &mHeadTileContact;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gKaronAngleYByFacing[mFacing];
    mRotationOffset.mX = 0;
    mRotationOffset.mY = ANGLE_HALF_TURN;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mVerticalAcceleration = -0x300;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mIsHeadDetached = 0;
    mWasOnMovingSurface = 0;
    mHoldTimerSelector = 0;
    mHeadSurfaceVelocity.x = 0;
    mHeadSurfaceVelocity.y = 0;
    mHeadSurfaceVelocity.z = 0;
    mVelocity.x = gKaronVelocityXByFacing[mFacing];
    mVelocity.y = 0;
    mVelocity.z = 0;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    SetCurrentFunc(&gKaronDefaultFuncEntry);
    return TRUE;
}

BOOL Karon::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    KaronFn *funcEntry = mCurrentFuncEntry;
    if (IsSameFuncEntry(funcEntry, &gKaronDefaultFuncEntry) || IsSameFuncEntry(funcEntry, &gKaronFlipFacingFuncEntry)) {
        RequestEndIfOutOfBounds(0);
    } else if (IsHeadOutsideViewsWithoutContact() != 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

void Karon::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(3, &mHeadNodePos);
    if (mIsHeadDetached == 0) {
        return;
    }
    Vector drawPos = mHeadPos;
    Rotation drawRotation = mHeadRotation;
    drawPos.y = drawPos.y - 0x2000;
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, mHeadRotationOffsetY, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -mHeadRotationOffsetY, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mKaronHeadNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mKaronHeadNsbmdAndNsbca.DrawWithScale(&mScale);
}

s32 Karon::Release() {
    return TRUE;
}

BOOL Karon::TryPassExecuteGate() {
    if (ReactiveObject::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    ClearAttachCandidates(&mHeadTileContact);
    return TRUE;
}

ProcessKindRecord gKaronRecord = {{CreateKaron, 0x37, 0x45}, LoadKaronFiles};

const s32 gKaronHeadStartOffsetXByFacing[2] = {0x4000, -0x4000};

const ColliderParams gLargeKaronColliderParams = {0, 0xe000, 0xc000, 0xe000, 4,
                                                  0, 0xd3,   0xfffc, 0,      ResolveEnemyOrPlayerContact};

const s32 gKaronHeadVelocityXByFacing[2] = {0xc00, -0xc00};

const s16 gKaronRotateYawPerCallByFacing[2] = {0x400, -0x400};

KaronFn gKaronDefaultFuncEntry = &Karon::AdvanceMoveByFacing;

const s16 gKaronNodeAngleStepsPerCall[18] = {-0x800, 0x800, -0x600, 0x600, -0x400, 0x400, -0x200, 0x200, -0x100,
                                             0x100,  -0x80, 0x80,   -0x40, 0x40,   -0x20, 0x20,   -0x10, 0x10};

const s32 gKaronVelocityXByFacing[2] = {0x800, -0x800};

KaronFn gKaronFlipFacingFuncEntry = &Karon::AdvanceFlipFacingAndRotateYaw;

const ColliderParams gKaronColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                             0, 0xd3,   0xfffc, 0,      ResolveEnemyOrPlayerContact};

const TileBoundsRecord gKaronHeadTopBounds = {0, 0, 0};

const TileBoundsRecord gKaronHeadUndersideBounds = {-0x40000000, 0, 0x8000};

const TileBoundsRecord gKaronHeadSideBounds = {0, 0x2000, 0x3000};

KaronFn gKaronNodeAngleOscillationFuncEntry = &Karon::AdvanceNodeAngleOscillation;

ProcessKindRecord gLargeKaronRecord = {{CreateLargeKaron, 0x38, 0x46}, LoadKaronFiles};

KaronFn gKaronDetachAnimationFuncEntry = &Karon::AdvanceDetachAnimation;

const TileBoundsRecord gKaronSmallSideBounds = {0, 0x4000, 0x6000};

const TileBoundsRecord gKaronLargeSideBounds = {0, 0x6000, 0x6000};

const s16 gKaronNodeAngleLimits[12] = {-0x1000, 0x1000, -0xc00, 0xc00, -0x800, 0x800,
                                       -0x400,  0x400,  -0x200, 0x200, -0x100, 0x100};

KaronFn gKaronHoldDetachedFuncEntry = &Karon::AdvanceHoldDetached;

const TileBoundsRecord gKaronMainTopBounds = {0, 0, 0};

const s16 gKaronHeadAnglePerCall[2] = {0x400, -0x400};

KaronFn gKaronHeadReattachFuncEntry = &Karon::AdvanceHeadReattach;

const s16 gKaronAngleYByFacing[2] = {0x2000, -0x2000};

void Karon::ProcessExecuteResult(s32 result) {
    u8 blockedBits = gExecuteBlockedMask & mGroupMask;
    if (blockedBits == 0 && mEndRequested == 0) {
        TryAddToParentLists(&mHeadTileContact);
    }
    ReactiveObject::ProcessExecuteResult(result);
}
