#include "coop.h"  // PORT: coop
#include "ov108/crasher.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov108/common.h"
#include "ov000/reactive_object.h"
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
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// mStep during AdvanceOscillateThenJumpOrFlip.
#define CRASHER_OSCILLATE_STEP_ALIGN_ANGLE_Y 0
#define CRASHER_OSCILLATE_STEP_POSITIVE 1
#define CRASHER_OSCILLATE_STEP_NEGATIVE 2
#define CRASHER_OSCILLATE_STEP_JUMP 3
#define CRASHER_OSCILLATE_STEP_FLIP 4

inline BOOL Crasher::IsCurrentFuncEntry(PendulumChainFn *funcEntry) {
    return mCurrentFuncEntry == funcEntry;
}

Process *CreateCrasher(void) {
    return new Crasher;
}

BOOL LoadCrasherFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CRASHER_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CRASHER_NSBCA, 0);
    return TRUE;
}

BOOL Crasher::SetCurrentFunc(PendulumChainFn *newFuncEntry) {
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

void Crasher::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gCrasherDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Crasher::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompResult != 0) {
        if (stompResult == 2) {
            return;
        }
        RequestStomp(reactiveObject);
        return;
    }
    if (ResolveBlueShellSlideContact(collider, reactiveObject) != 0) {
        if (IsCurrentFuncEntry(&gCrasherFlipFacingFuncEntry)) {
            return;
        }
        SetCurrentFunc(&gCrasherFlipFacingFuncEntry);
        mPatrolCenterX = mPos.x;
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    if (IsCurrentFuncEntry(&gCrasherFlipFacingFuncEntry)) {
        SetCurrentFunc(&gCrasherDefaultFuncEntry);
    }
    mVelocity.x = 0;
    mFacing = IsRightOfOther(reactiveObject);
    mRotation.mAngleY = gFacingAngleY[mFacing];
}

void Crasher::StartAnimationAndClearAngleY() {
    mModel.StartAnimation(2, 0, 0x800, 0);
    mRotation.mAngleY = 0;
}

void Crasher::ReactToStomp() {
    mStompCount++;
    if (mStompCount >= 3) {
        mTargetVelocity.y = -0x4000;
        StartDefeatedFlight(0, 0, -0x300, 0);
        mCollider.RemoveFromColliderList();
        StartAnimationAndClearAngleY();
    } else {
        SetCurrentFunc(&gCrasherStompedFuncEntry);
        mIsFogEnabled = 1;
        mFogTimer = 0x11;
    }
    SlotPlayer *slotPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    slotPlayer->TryJumpWithSpeed((slotPlayer)->mPowerRecord->mJumpSpeed + 0x480, 0, 1, 1, 0);
    s32 horizontalSpeed;
    Vector slotPlayerPos(slotPlayer->mPos);
    if (slotPlayerPos.x < mPos.x) {
        horizontalSpeed = -0x1000;
    } else {
        horizontalSpeed = 0x1000;
    }
    slotPlayer->mMoveSpeed = horizontalSpeed;
    (slotPlayer)->mVelocity.x = horizontalSpeed;
}

void Crasher::ReactToProjectile() {
    ReactiveObject::ReactToProjectile();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToPlayerAttack() {
    ReactiveObject::ReactToPlayerAttack();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToGiantContact() {
    ReactiveObject::ReactToGiantContact();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToRecordedContact() {
    ReactiveObject::ReactToRecordedContact();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToEnemyContact() {
    ReactiveObject::ReactToEnemyContact();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToMovingPlayer() {
    ReactiveObject::ReactToMovingPlayer();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToGroundPoundDive() {
    ReactiveObject::ReactToGroundPoundDive();
    StartAnimationAndClearAngleY();
}

void Crasher::ReactToBlueShellSlide() {
    ReactiveObject::ReactToBlueShellSlide();
    StartAnimationAndClearAngleY();
}

void Crasher::NudgeUpLight() {}

void Crasher::UpdateSoundByAnimationFrame() {
    if (mSoundTimer != 0) {
        mSoundTimer--;
    }
    s32 frame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
    if (frame == 0x2000 && mSoundTimer == 0) {
        StartSoundId(SE_EMY_KNUCKLER, &mPos);
        mSoundTimer = 8;
    }
    if (frame == 0x19000 || frame == 0x1a000) {
        if (mSoundTimer == 0) {
            StartSoundId(SE_EMY_KNUCKLER, &mPos);
            mSoundTimer = 8;
        }
    }
}

BOOL Crasher::IsEndBoundsOutsideView() {
    BoundsRect boundsRect;
    boundsRect.mOffsetX = mBoundsOffset.mX << 12;
    boundsRect.mOffsetY = mBoundsOffset.mY << 12;
    boundsRect.mHalfWidth = 0x20000;
    boundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
    if (IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot) != 0) {
        return TRUE;
    }
    return FALSE;
}

BOOL Crasher::AdvanceAnimationSpeed(s32 speedAddend) {
    mAnimationSpeed += speedAddend;
    if (mAnimationSpeed >= 0x1800) {
        mAnimationSpeed = 0x1800;
    }
    mModel.mFrameIndexCounter.mSpeedPerCall = mAnimationSpeed;
    return TRUE;
}

BOOL Crasher::AdvancePendingRotation() {
    if (mIsRotationPending != 0) {
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            mIsRotationPending = 0;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Crasher::AdvanceMoveByFacingState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(0, 0, 0x1000, 0);
        mVelocity.x = gCrasherVelocityXByFacing[mFacing];
        mNextStateTimer = (AdvanceRandomAndSetCallerWrapper() & 0x3f) + 0x60;
        mUnk_51e = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            SetCurrentFunc(&gCrasherFlipFacingFuncEntry);
        }
        if (IsPlayerWithinXYDistance(0x80000, 0xa0000) != 0) {
            if (GetBlueShellSlideKind(GetCurrentSlotObject()) != 1 && IsCurrentFuncEntry(&gCrasherDefaultFuncEntry)) {
                SetCurrentFunc(&gCrasherJumpFuncEntry);
            }
        }
        s32 isAtPatrolLimit = 0;
        if (mPos.x <= mPatrolCenterX - 0x30000) {
            mPos.x = mPatrolCenterX - 0x30000;
            isAtPatrolLimit = 1;
        }
        if (mPos.x >= mPatrolCenterX + 0x30000) {
            mPos.x = mPatrolCenterX + 0x30000;
            isAtPatrolLimit = 1;
        }
        if (isAtPatrolLimit != 0) {
            if (IsCurrentFuncEntry(&gCrasherDefaultFuncEntry)) {
                SetCurrentFunc(&gCrasherFlipFacingFuncEntry);
            }
        }
        if (mNextStateTimer != 0) {
            mNextStateTimer--;
        } else if (IsCurrentFuncEntry(&gCrasherDefaultFuncEntry)) {
            mNextStateTimer = (AdvanceRandomAndSetCallerWrapper() & 0x3f) + 0x20;
            SetCurrentFunc(&gCrasherOscillateJumpFlipFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crasher::AdvanceFlipFacingState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mUnk_51e = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mFacing ^= 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            SetCurrentFunc(&gCrasherDefaultFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crasher::AdvanceOscillateThenJumpOrFlip() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mUnk_51e = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mModel.StartAnimation(1, 0, 0x800, 0);
        mStep = CRASHER_OSCILLATE_STEP_ALIGN_ANGLE_Y;
        mStepTimer = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mStepTimer != 0) {
            mStepTimer--;
        } else if (mStep == CRASHER_OSCILLATE_STEP_ALIGN_ANGLE_Y) {
            if (ApproachTargetAngle(&mRotation.mAngleY, 0, 0x400) != 0) {
                mStep = CRASHER_OSCILLATE_STEP_POSITIVE;
                mOscillateProgress = 0;
                mStepTimer = 8;
                mUnk_528 = 1;
            }
        } else if (mStep == CRASHER_OSCILLATE_STEP_POSITIVE) {
            mOscillateProgress += 0x400;
            if (mOscillateProgress >= 0x8000) {
                mUnk_508 = 0;
                mOscillateProgress = 0;
                mStepTimer = 0x10;
                mStep = CRASHER_OSCILLATE_STEP_NEGATIVE;
            } else if (mOscillateProgress > 0x4000) {
                if (IsPlayerWithinXYDistance(0x80000, 0xa0000) != 0) {
                    if (GetNearestHorizontalSignBit(this, &mPos) == 0) {
                        mStep = CRASHER_OSCILLATE_STEP_JUMP;
                        mStepTimer = 0x20;
                    }
                }
                mUnk_508 = 0x8000 - mOscillateProgress;
            } else {
                mUnk_508 = mOscillateProgress;
            }
        } else if (mStep == CRASHER_OSCILLATE_STEP_NEGATIVE) {
            mOscillateProgress += 0x400;
            if (mOscillateProgress >= 0x8000) {
                mUnk_508 = 0;
                mStepTimer = 0x10;
                mStep = CRASHER_OSCILLATE_STEP_FLIP;
            } else if (mOscillateProgress > 0x4000) {
                if (IsPlayerWithinXYDistance(0x80000, 0xa0000) != 0) {
                    if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
                        mStep = CRASHER_OSCILLATE_STEP_JUMP;
                        mStepTimer = 0x20;
                    }
                }
                mUnk_508 = -(0x8000 - mOscillateProgress);
            } else {
                mUnk_508 = -mOscillateProgress;
            }
        } else if (mStep == CRASHER_OSCILLATE_STEP_JUMP) {
            mIsRotationPending = 1;
            mUnk_528 = 0;
            mUnk_508 = 0;
            SetCurrentFunc(&gCrasherJumpFuncEntry);
        } else {
            mUnk_528 = 0;
            mUnk_508 = 0;
            u8 savedFacing = mFacing;
            SetCurrentFunc(&gCrasherFlipFacingFuncEntry);
            mFacing = savedFacing;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crasher::AdvanceJumpState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mUnk_51e = 1;
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        mModel.StartAnimation(3, 0, 0x1000, 0);
        mUndersideBounds.mFlags = 0x200;
        mSideBounds.mFlags = 0x201;
    } else if (step != FUNC_STEP_EXIT) {
        u8 previousFacing = mFacing;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        if (previousFacing != mFacing) {
            mIsRotationPending = 1;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 topContactResult = mMainTileContact.RefreshTopContactWithLine();
        if (topContactResult != 0) {
            mVelocity.y = 0;
            SetCurrentFunc(&gCrasherApproachVelocityFuncEntry);
        }
        if (mMainTileContact.RefreshContactFlags(topContactResult) != 0) {
            mVelocity.y = -0x2000;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        AdvancePendingRotation();
        UpdateSoundByAnimationFrame();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crasher::AdvanceApproachVelocityState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mUnk_51e = 1;
        mAnimationSpeed = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mSideContactPauseTimer = 0;
        mUnk_522 = 0x60;
        mSpeedPerCall = 0x80;
        mModel.StartAnimation(3, 0, 0, 0);
    } else if (step == FUNC_STEP_EXIT) {
        mSideBounds.mFlags = 1;
        mUndersideBounds.mFlags = 0;
    } else {
        mSideBounds.mFlags = 0x16002201;
        if (mFacing != GetNearestHorizontalSignBit(this, &mPos) && mFacingDelayTimer == 0) {
            if (IsEndBoundsOutsideView() != 0) {
                mFacingDelayTimer = 1;
            } else {
                mFacingDelayTimer = 0x20;
            }
        }
        if (mFacingDelayTimer != 0) {
            mFacingDelayTimer--;
            if (mFacingDelayTimer == 0) {
                u8 previousFacing = mFacing;
                mFacing = GetNearestHorizontalSignBit(this, &mPos);
                if (previousFacing != mFacing) {
                    mIsRotationPending = 1;
                }
            }
        }
        if (mSideContactPauseTimer != 0) {
            mSideContactPauseTimer--;
        }
        if (mUnk_522 != 0) {
            mUnk_522--;
        } else {
            mUnk_522 = 0x60;
        }
        if (mSideContactPauseTimer == 0) {
            AdvanceAnimationSpeed(0x300);
        }
        mTargetVelocity.x = gCrasherTargetVelocityXByFacing[mFacing];
        if (mSideContactPauseTimer == 0) {
            ApproachTargetVelocityX();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        u32 sideContactFlags = mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (sideContactFlags != 0) {
            if ((sideContactFlags & 0x10000000) != 0) {
                mSideContactPauseTimer = 8;
                mAnimationSpeed = 0;
            }
            mVelocity.x = 0;
            mUnk_522 = 0x30;
        }
        if (mIsRotationPending == 0 && IsPlayerWithinXYDistance(0x80000, 0xa0000) == 0 &&
            IsCurrentFuncEntry(&gCrasherApproachVelocityFuncEntry)) {
            SetCurrentFunc(&gCrasherDefaultFuncEntry);
            mPatrolCenterX = mPos.x;
        }
        AdvancePendingRotation();
        UpdateSoundByAnimationFrame();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crasher::AdvanceStompedState() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mStompedTimer = 0x40;
        mVelocity.x = 0;
        mVelocity.y = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mStompedTimer != 0) {
            mStompedTimer--;
        }
        if (mStompedTimer == 0) {
            mCollider.AddToColliderList();
            SetCurrentFunc(&gCrasherApproachVelocityFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Crasher::AdvanceDefeatedFlightState() {
    AdvanceVelocityY();
    AdvancePosByVelocity();
    mModel.mFrameIndexCounter.AdvanceFrame();
    RequestEndIfOutOfBounds((u32) ((mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL Crasher::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_CRASHER_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_CRASHER_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    return TRUE;
}

s32 Crasher::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0xc00;
    mScale.y = 0xc00;
    mScale.z = 0xc00;
    mPatrolCenterX = mPos.x;
    mPendingReactions &= ~6;
    mTopBounds.mFlags = 1;
    mTopBounds.mFirst = -0x8000;
    mTopBounds.mSecond = 0x8000;
    mTopBoundsThird = 0;
    mUndersideBounds.mFlags = 0;
    mUndersideBounds.mFirst = 0;
    mUndersideBounds.mSecond = 0x20000;
    mSideBounds.mFlags = 1;
    mSideBounds.mFirst = 0x2000;
    mSideBounds.mSecond = 0x1c000;
    mSideBoundsThird = 0xc000;
    mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    mCollider.SetupCollider(this, &gCrasherColliderParams, 0);
    mColliderOffsetX = 0;
    mColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0x16000);
    mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.x, 0xe000);
    mColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0x16000);
    mCollider.AddToColliderList();
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x10000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    s32 centerOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0x16000);
    mCenterOffset.x = 0;
    mCenterOffset.y = centerOffsetY;
    mCenterOffset.z = 0;
    mVerticalAcceleration = -0x300;
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x40;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mTargetVelocity.x = 0x2000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mUnk_528 = 0;
    mStompCount = 0;
    mFogTimer = 0;
    mSideContactPauseTimer = 0;
    mUnk_51e = 0;
    mSoundTimer = 0;
    mRotation.mAngleY = gFacingAngleY[mFacing];
    SetCurrentFunc(&gCrasherDefaultFuncEntry);
    return TRUE;
}

BOOL Crasher::AdvanceNormalState() {
    if (mFogTimer != 0) {
        mFogTimer--;
        if (mFogTimer == 1) {
            mIsFogEnabled = 0;
        }
    }
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

PendulumChainFn gCrasherDefaultFuncEntry = &Crasher::AdvanceMoveByFacingState;
PendulumChainFn gCrasherFlipFacingFuncEntry = &Crasher::AdvanceFlipFacingState;
PendulumChainFn gCrasherOscillateJumpFlipFuncEntry = &Crasher::AdvanceOscillateThenJumpOrFlip;
PendulumChainFn gCrasherJumpFuncEntry = &Crasher::AdvanceJumpState;
PendulumChainFn gCrasherApproachVelocityFuncEntry = &Crasher::AdvanceApproachVelocityState;
PendulumChainFn gCrasherStompedFuncEntry = &Crasher::AdvanceStompedState;

const s32 gCrasherVelocityXByFacing[2] = {0x800, -0x800};
const s32 gCrasherTargetVelocityXByFacing[2] = {0x1800, -0x1800};
const ColliderParams gCrasherColliderParams = {0, 0x16000, 0xe000, 0x16000, 4,
                                               0, 0x93,    0xfffe, 0,       ResolveEnemyOrPlayerContact};
ProcessKindRecord gCrasherRecord = {{CreateCrasher, 0x78, 0x8b}, LoadCrasherFiles};
