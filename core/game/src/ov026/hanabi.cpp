#include "ov026/hanabi.h"
#include "main/save_blocks.h"
#include "main/sound_requests.h"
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
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "timing.h"
#include "func_step.h"

const TileBoundsRecord gHanabiTopBounds = {0, 0, 0};
const TileBoundsRecord gHanabiSideBounds = {0, 0x6000, 0x6000};
ProcessKindRecord gHanabiRecord = {{CreateHanabi, 0x95, 0xad}, LoadHanabiFiles};
const ColliderParams gHanabiColliderParams = {0, 0x8000, 0x8000, 0x8000, 4,
                                              0, 0x293,  -2,     0,      ResolveEnemyOrPlayerContact};
const s16 gHanabiMoveVelocityXByFacing[2] = {0x800, -0x800};
const s16 gHanabiIgnitedVelocityXByFacing[2] = {0x1800, -0x1800};

Process *CreateHanabi(void) {
    return new Hanabi;
}

void Hanabi::SetCurrentFunc(HanabiFn newFunc) {
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = FUNC_STEP_EXIT;
        (this->*mCurrentFunc)();
    }
    mPrevFunc = mCurrentFunc;
    mCurrentFunc = newFunc;
    mCurrentFuncStep = FUNC_STEP_ENTER;
    (this->*mCurrentFunc)();
}

void Hanabi::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

BOOL Hanabi::AdvanceMoveUntilTopLostOrSide() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mHanabiNsbmdAndNsbca.StartAnimation(0, 0, 0x1200, 0);
        mVelocity.x = gHanabiMoveVelocityXByFacing[mFacing];
        mUnk_4f1 = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mUnk_4f1 = 1;
            mVelocity.y = 0;
        } else if (mUnk_4f1 != 0) {
            mUnk_4f1 = 0;
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
            mMainTileContact.RefreshTopContactWithLine();
            SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
            return TRUE;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
            return TRUE;
        }
        mHanabiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Hanabi::AdvanceFlipFacingAndRotateYaw() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        if (IsFuncEqual(&mPrevFunc, &Hanabi::AdvanceMoveUntilTopLostOrSide)) {
            mHanabiNsbmdAndNsbca.StartAnimation(0, 0, 0x800, 0);
        } else {
            mHanabiNsbmdAndNsbca.StartAnimation(1, 0, 0x800, 0);
        }
        mFacing = mFacing ^ 1;
        mVelocity.x = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        s32 yawPerCall = gRotateYawPerCallByFacing[mFacing];
        if (mIsIgnited != 0) {
            mEmitter176Handle = KeepOrAddEmitterEntry(mEmitter176Handle, 0xb0, mNode2Position, NULL, NULL, NULL, NULL);
            mEmitter177Handle = KeepOrAddEmitterEntry(mEmitter177Handle, 0xb1, mNode2Position, NULL, NULL, NULL, NULL);
            if (mTimer < 0x30) {
                SetCurrentFunc(&Hanabi::AdvanceIgnitedStandUntilTimerEnds);
                return TRUE;
            }
            yawPerCall = yawPerCall << 2;
            StartSoundIdUnlessRunning(SE_EMY_HANABI_IGNITION, &mPos);
        }
        mRotation.mAngleY = mRotation.mAngleY + yawPerCall;
        if (mRotation.mAngleY == gFacingAngleY[mFacing]) {
            if (mIsIgnited != 0) {
                SetCurrentFunc(&Hanabi::AdvanceIgnitedMoveUntilFlipOrTimer);
            } else {
                SetCurrentFunc(&Hanabi::AdvanceMoveUntilTopLostOrSide);
            }
            return TRUE;
        }
        mHanabiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Hanabi::IgniteAndTryJump() {
    if (mIsIgnited != 0) {
        return FALSE;
    }
    mIsIgnited = 1;
    if (IsFuncEqual(&mCurrentFunc, &Hanabi::AdvanceMoveUntilTopLostOrSide) ||
        IsFuncEqual(&mCurrentFunc, &Hanabi::AdvanceFlipFacingAndRotateYaw)) {
        SetCurrentFunc(&Hanabi::AdvanceIgnitedJumpUntilLanded);
        return TRUE;
    }
    return FALSE;
}

BOOL Hanabi::AdvanceIgnitedJumpUntilLanded() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mHanabiNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        mVelocity.z = 0;
        mRotation.mAngleY = gFacingAngleY[mFacing];
        mTimer = 0x120;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mTimer > 0x116) {
            mEmitter175Handle = KeepOrAddEmitterEntry(mEmitter175Handle, 0xaf, mNode2Position, NULL, NULL, NULL, NULL);
        }
        mEmitter176Handle = KeepOrAddEmitterEntry(mEmitter176Handle, 0xb0, mNode2Position, NULL, NULL, NULL, NULL);
        mEmitter177Handle = KeepOrAddEmitterEntry(mEmitter177Handle, 0xb1, mNode2Position, NULL, NULL, NULL, NULL);
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            u8 nearestSignBit = GetNearestHorizontalSignBit(this, &mPos);
            mVelocity.y = 0;
            mUnk_4e8 = 0x18000;
            if ((nearestSignBit ^ mFacing) != 0) {
                SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
            } else {
                SetCurrentFunc(&Hanabi::AdvanceIgnitedMoveUntilFlipOrTimer);
            }
            return TRUE;
        }
        mHanabiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    StartSoundIdUnlessRunning(SE_EMY_HANABI_IGNITION, &mPos);
    return TRUE;
}

BOOL Hanabi::AdvanceIgnitedMoveUntilFlipOrTimer() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mHanabiNsbmdAndNsbca.StartAnimation(1, 0, 0xc00, 0);
        mVelocity.x = gHanabiIgnitedVelocityXByFacing[mFacing];
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mEmitter176Handle = KeepOrAddEmitterEntry(mEmitter176Handle, 0xb0, mNode2Position, NULL, NULL, NULL, NULL);
        mEmitter177Handle = KeepOrAddEmitterEntry(mEmitter177Handle, 0xb1, mNode2Position, NULL, NULL, NULL, NULL);
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTimer < 0x30) {
            SetCurrentFunc(&Hanabi::AdvanceIgnitedStandUntilTimerEnds);
            return TRUE;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mUnk_4f1 = 0x20;
            mUnk_4e8 = 0x30000;
            SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
            return TRUE;
        }
        if ((mCreationParam & 1) != 0) {
            s32 horizontalOffset;
            mTargetSlot = FindNearestSlotObject(&horizontalOffset, NULL)->mOwnerSlot;
            s32 absHorizontalOffset;
            if (horizontalOffset < 0) {
                absHorizontalOffset = -horizontalOffset;
            } else {
                absHorizontalOffset = horizontalOffset;
            }
            if (absHorizontalOffset >= 0x30) {
                if (mUnk_4f1 != 0) {
                    mUnk_4f1 = mUnk_4f1 - 1;
                } else if ((((horizontalOffset & 0x80000000) >> 31) ^ mFacing) != 0) {
                    SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
                    return TRUE;
                }
            }
        } else {
            s32 absVelocityX = mVelocity.x;
            if (absVelocityX < 0) {
                absVelocityX = -absVelocityX;
            }
            mUnk_4e8 = mUnk_4e8 - absVelocityX;
            if (mUnk_4e8 < 0) {
                mUnk_4e8 = 0x30000;
                SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
                return TRUE;
            }
        }
        mHanabiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    StartSoundIdUnlessRunning(SE_EMY_HANABI_IGNITION, &mPos);
    return TRUE;
}

BOOL Hanabi::AdvanceIgnitedStandUntilTimerEnds() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mHanabiNsbmdAndNsbca.StartAnimation(2, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mRotation.mAngleY = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mEmitter176Handle = KeepOrAddEmitterEntry(mEmitter176Handle, 0xb0, mNode2Position, NULL, NULL, NULL, NULL);
        mEmitter177Handle = KeepOrAddEmitterEntry(mEmitter177Handle, 0xb1, mNode2Position, NULL, NULL, NULL, NULL);
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTimer == 0) {
            SetCurrentFunc(&Hanabi::AdvanceRiseAndRotateYaw);
            return TRUE;
        }
        mHanabiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    StartSoundIdUnlessRunning(SE_EMY_HANABI_IGNITION, &mPos);
    StartSoundIdUnlessRunning(SE_EMY_HANABI_TAME, &mPos);
    return TRUE;
}

BOOL Hanabi::AdvanceRiseAndRotateYaw() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mVelocity.y = 0x4000;
        mTimer = ((AdvanceRandomAndSetCaller() & 0x7fff) * 3 >> 15) * 4 + 0x10;
        StartSoundId(SE_OBJ_HANABI_HYU, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvancePositionByAngle();
        mRotation.mAngleY = mRotation.mAngleY + (gRotateYawPerCallByFacing[mFacing] << 2);
        if (mTimer == 0) {
            SetCurrentFunc(&Hanabi::AdvanceBurstEnlargeColliderThenEnd);
            return TRUE;
        }
        mHanabiNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Hanabi::AdvanceBurstEnlargeColliderThenEnd() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        {
            Vector emitterPosition = ComputeVectorSum(mPos, mCenterOffset);
            CreateEmitterAt(0xb2, &emitterPosition);
            CreateEmitterAt(0xb3, &emitterPosition);
            CreateEmitterAt(0xb4, &emitterPosition);
        }
        StartSoundId(SE_OBJ_HANABI_DON, &mPos);
        mUnk_4f1 = 0;
        mCollider.mParams.mSecondCategory = COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING;
        mCollider.mParams.mCategoryMask = 0x13;
        mCollider.mParams.mSecondCategoryMask = 0;
        mCollider.mParams.mHalfWidth = 0x12000;
        mCollider.mParams.mHalfHeight = 0x12000;
        mCollider.mParams.mContactCallback = ResolveHanabiContact;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mUnk_4f1 = mUnk_4f1 + 1;
        if (mUnk_4f1 < 0x10) {
            return TRUE;
        }
        RequestEnd();
    }
    return TRUE;
}

BOOL LoadHanabiFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HANABI_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HANABI_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HANABI_NSBTP, 0);
    return TRUE;
}

BOOL Hanabi::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_HANABI_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_HANABI_NSBCA);
    if (mHanabiNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *patternFileData = FindSlotFileData(FILE_ENEMY_HANABI_NSBTP);
    if (((AnimationHolder *) &mHanabiNsbtp)
            ->InitAnimationObject(&mHanabiNsbmdAndNsbca.mRenderObject, patternFileData, 0,
                                  mHanabiNsbmdAndNsbca.mTextureResource) == 0) {
        return FALSE;
    }
    mHanabiNsbtp.mAnimationObject->mFrame = 0;
    return TRUE;
}

s32 Hanabi::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x8000;
    mCenterOffset.z = 0;
    mIsIgnited = 0;
    mStompSoundId = 0x6f;
    mCollider.SetupCollider(this, &gHanabiColliderParams, 0);
    mCollider.AddToColliderList();
    mMainTileContact.SetBoundsFromObject(this, &gHanabiTopBounds, NULL, &gHanabiSideBounds, NULL);
    mEmitter175Handle = 0;
    mEmitter176Handle = 0;
    mEmitter177Handle = 0;
    SetCurrentFunc(&Hanabi::AdvanceMoveUntilTopLostOrSide);
    return TRUE;
}

BOOL Hanabi::AdvanceNormalState() {
    if (mTimer != 0) {
        mTimer = mTimer - 1;
        if (mTimer > 0xe0) {
            if (gCourseFrames & 4) {
                mHanabiNsbtp.mAnimationObject->mFrame = 0x1000;
            } else {
                mHanabiNsbtp.mAnimationObject->mFrame = 0;
            }
        } else if (mTimer > 0x30) {
            mHanabiNsbtp.mAnimationObject->mFrame = 0x1000;
        } else {
            if (gCourseFrames & 2) {
                mHanabiNsbtp.mAnimationObject->mFrame = 0x1000;
            } else {
                mHanabiNsbtp.mAnimationObject->mFrame = 0;
            }
        }
    }
    AdvanceCurrentFunc();
    RequestEndIfOutOfBounds(0);
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

void Hanabi::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    u8 overlapSignBit = (collider->mHalfOverlapColumns[0] & 0x80000000) >> 31;
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 1) {
            mOwnerSlot = reactiveObject->mOwnerSlot;
            mContactSide = mFacing;
            mPendingReactions = mPendingReactions | PENDING_REACTION_STOMP;
        }
    } else {
        if (GetBlueShellSlideKind(reactiveObject) == 1) {
            if ((overlapSignBit == 0 && reactiveObject->mMoveSpeed > 0) ||
                (overlapSignBit != 0 && reactiveObject->mMoveSpeed < 0)) {
                reactiveObject->mMoveSpeed = 0;
            }
            if (mFacing == overlapSignBit) {
                return;
            }
            if (!IsFuncEqual(&mCurrentFunc, &Hanabi::AdvanceMoveUntilTopLostOrSide)) {
                return;
            }
            SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
        } else {
            TryResolveContactAndReflect(reactiveObject);
        }
    }
}

BOOL Hanabi::TryResolveContactAndReflect(SlotPlayer *reactiveObject) {
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) != 0) {
        u8 isRightOfOther = IsRightOfOther(reactiveObject);
        mReflectTimer = 2;
        mReflectAngleY = mRotation.mAngleY;
        if (mFacing != isRightOfOther) {
            mReflectAngleY = gFacingAngleY[isRightOfOther];
        }
        return TRUE;
    }
    return FALSE;
}

void Hanabi::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {
    if (reactiveObject->mKindNumber == PROCESS_KIND_W_YOUGAN) {
        IgniteAndTryJump();
        return;
    }
    s32 halfOverlapColumn = collider->mHalfOverlapColumns[4];
    if (!IsFuncEqual(&mCurrentFunc, &Hanabi::AdvanceMoveUntilTopLostOrSide)) {
        return;
    }
    if (reactiveObject->mKindNumber == PROCESS_KIND_HANABI) {
        Hanabi *otherHanabi = (Hanabi *) reactiveObject;
        if (otherHanabi->mIsIgnited != 0) {
            return;
        }
    }
    u8 facing = mFacing;
    if ((facing == 1 && halfOverlapColumn > 0) || (facing == 0 && halfOverlapColumn < 0)) {
        mUnk_4e8 = 0x30000;
        SetCurrentFunc(&Hanabi::AdvanceFlipFacingAndRotateYaw);
        return;
    }
}

void Hanabi::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                 u8 unreadValue) {
    ReactiveObject::StartDefeatedFlight(horizontalVelocity, verticalVelocity, verticalAcceleration, unreadValue);
    mRotation.mAngleY = gFacingAngleY[mFacing];
}

void Hanabi::ReactToStomp() {
    mCollider.RemoveFromColliderList();
    mFacing = mContactSide;
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(0, 0xc00, -0x300, 0);
}

BOOL Hanabi::AdvanceDefeatedFlightState() {
    AdvanceVelocityY();
    AdvancePosByVelocity();
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

void Hanabi::ReactToProjectile() {
    if (IgniteAndTryJump() != 0) {
        mVelocity.x = 0;
    }
}

s32 Hanabi::DrawObject() {
    Vector drawPosition = mPos;
    Rotation drawRotation = mRotation;
    if (IsFuncEqual(&mCurrentFunc, &Hanabi::AdvanceBurstEnlargeColliderThenEnd)) {
        return TRUE;
    }
    if (mReflectTimer != 0) {
        drawRotation.mAngleY = mReflectAngleY;
    }
    CallWrapPositionFunc(&drawPosition, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0x8000, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -0x8000, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    RefreshDrawScale();
    mHanabiNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    if (mIsOutsideView != 0) {
        mHanabiNsbmdAndNsbca.mRenderObject.mFlag |= 4;
    } else {
        mHanabiNsbmdAndNsbca.mRenderObject.mFlag &= ~4;
    }
    mHanabiNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    if (mIsIgnited != 0) {
        mHanabiNsbmdAndNsbca.TryGetNodePosition(2, &mNode2Position);
    }
    return TRUE;
}

void Hanabi::NotifyEndRequested() {}

s32 Hanabi::Release() {
    return TRUE;
}

void ResolveHanabiContact(Collider *ownCollider, Collider *otherCollider) {
    Hanabi *hanabi = (Hanabi *) ownCollider->mOwner;
    WorldObject *other = otherCollider->mOwner;
    u8 isLeftOfOther = hanabi->IsLeftOfOther(other);
    PlaneVector *ownBoxCenter = &ownCollider->mBoxCenter;
    PlaneVector *otherBoxCenter = &otherCollider->mBoxCenter;
    hanabi->mOwnContactPoint.mX = ownBoxCenter->mX;
    hanabi->mOwnContactPoint.mY = ownBoxCenter->mY;
    hanabi->mOtherContactPoint.mX = otherBoxCenter->mX;
    hanabi->mOtherContactPoint.mY = otherBoxCenter->mY;
    if (other->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        ReactiveObject *otherObject = (ReactiveObject *) other;
        if ((otherCollider->mParams.mSecondCategoryMask & COLLIDER_SECOND_BIT_CARRIED_SLIDING) == 0) {
            return;
        }
        otherObject->mContactSide = isLeftOfOther ^ 1;
        otherObject->SetOwnerSlot(hanabi->mTargetSlot);
        otherObject->mPendingReactions = otherObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
        ownCollider->mDisabledBits = ownCollider->mDisabledBits | COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
        if (otherObject->mScoreKind == REACTIVE_OBJECT_SCORE_KIND_NO_SCORE) {
            return;
        }
        u8 chainCount = hanabi->mChainCount;
        if (chainCount < 8) {
            chainCount = chainCount + 1;
        }
        hanabi->mChainCount = chainCount;
        if (otherObject->mScoreKind == 0) {
            otherObject->AddScoreAtOffsetUnlessTwoSlots(chainCount, 0, 0x18000, hanabi->mTargetSlot);
        } else if (otherObject->mScoreKind == 1) {
            otherObject->AddScoreAtOffset(chainCount, 0, 0x18000, hanabi->mTargetSlot);
        }
        if (chainCount < 8) {
            StartSoundId(SE_EMY_KAME_KERU + chainCount, &otherObject->mPos);
        } else {
            StartSoundId(SE_EMY_KAME_HIT_7, &otherObject->mPos);
        }
    } else if (other->mGroup == 1) {
        SlotPlayer *player = (SlotPlayer *) other;
        if (IsColliderOffViewTop(hanabi->mPos.y, ownCollider, player->mOwnerSlot) != 0) {
            return;
        }
        player->TryTakeDamage(hanabi, 0, 0x4000, 0);
    }
}

BOOL Hanabi::IsOutsideView() {
    mIsOutsideView = 0;
    if (ReactiveObject::IsOutsideView() != 0) {
        mIsOutsideView = 1;
    }
    return FALSE;
}
