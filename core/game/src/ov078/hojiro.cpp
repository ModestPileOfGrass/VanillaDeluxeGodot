#include "ov078/hojiro.h"
#include "fixed12.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/model_render.h"
#include "main/slot_players.h"
#include "autoload_2/approach_target_values.h"
#include "ov078/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "func_step.h"

// mMoveKind: how the body turns around its z axis while it moves.
#define HOJIRO_MOVE_KIND_ANGLE_Z_SWING 0
#define HOJIRO_MOVE_KIND_ANGLE_Z_UNCHANGED 1
#define HOJIRO_MOVE_KIND_TILT 2

// mStep during AdvanceStopThenAccelerate.
#define HOJIRO_STOP_STEP_SLOW_DOWN 0
#define HOJIRO_STOP_STEP_HOLD 1
#define HOJIRO_STOP_STEP_ACCELERATE 2

Process *CreateHojiro() {
    return new Hojiro;
}

BOOL LoadHojiroFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HOJIRO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HOJIRO_NSBCA, 0);
    return TRUE;
}

BOOL Hojiro::SetCurrentFunc(GasagosoFn *newFuncEntry) {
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

void Hojiro::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gMoveBackAndForthFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Hojiro::RemoveSecondColliderIfAny() {
    if (mSizeKind == 0) {
        mSecondCollider.RemoveFromColliderList();
    }
}

void Hojiro::StartDefeatedFlight() {
    mContactSide = mFacing;
    ReactiveObject::ReactToPlayerAttack();
    mVerticalAcceleration = -0x100;
    mTargetVelocity.y = -0x1000;
    mVelocity.x = gDefeatedVelocityXByOppositeFacing[mFacing ^ 1];
    RemoveSecondColliderIfAny();
}

void Hojiro::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    SlotPlayer *player = otherObject;
    BOOL isInvulnerable = player->mInvulnerableTimer != 0 || player->mSecondInvulnerableTimer != 0;
    if (isInvulnerable) {
        return;
    }
    if (GetBlueShellSlideKind(otherObject) == 1) {
        return;
    }
    otherObject->TryTakeDamage(this, 0, 0x4000, 0);
}

void Hojiro::ReactToProjectile() {
    mContactSide = mFacing;
    ReactiveObject::ReactToProjectile();
    mVerticalAcceleration = -0x100;
    mTargetVelocity.y = -0x1000;
    mVelocity.x = gDefeatedVelocityXByOppositeFacing[mFacing ^ 1];
    RemoveSecondColliderIfAny();
}

void Hojiro::ReactToPlayerAttack() {
    StartDefeatedFlight();
}

void Hojiro::ReactToGiantContact() {
    AddGaugeValueClamped(mOwnerSlot, 10);
    StartDefeatedFlight();
}

void Hojiro::ReactToRecordedContact() {
    StartDefeatedFlight();
}

void Hojiro::ReactToEnemyContact() {
    StartDefeatedFlight();
}

void Hojiro::ReactToMovingPlayer() {
    StartDefeatedFlight();
}

void Hojiro::ReactToGroundPoundDive() {
    StartDefeatedFlight();
}

void Hojiro::ReactToBlueShellSlide() {
    StartDefeatedFlight();
}

void Hojiro::UpdateCollidersFromAngleZ() {
    u16 angle = mRotation.mAngleZ;
    if (angle > 0x8000) {
        angle = 0x10000 - angle;
    }
    mColliderOffsetVertical = 0x8000 - MUL_FIXED12_ROUNDED(angle, 0x2000);
    mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
    mCollider.mParams.mOffsetY = mColliderOffsetVertical;
    mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
    mCollider.mParams.mHalfHeight = mColliderSizeVertical;
    mSecondColliderOffsetVertical = 0xa000 - MUL_FIXED12_ROUNDED(angle, 0x3000);
    mSecondCollider.mParams.mOffsetX = mSecondColliderOffsetHorizontal;
    mSecondCollider.mParams.mOffsetY = mSecondColliderOffsetVertical;
    mSecondCollider.mParams.mHalfWidth = mSecondColliderSizeHorizontal;
    mSecondCollider.mParams.mHalfHeight = mSecondColliderSizeVertical;
}

BOOL Hojiro::AdvanceVelocityAndTryReverse() {
    s32 speedLimit = gReverseMoveParams[mMoveDirection];
    if (mMoveDirection != 0) {
        if (mStartPosX - gReverseMoveParams[3] < mPos.x) {
            mVelocity.x -= gReverseMoveParams[2];
            if (mVelocity.x < speedLimit) {
                mVelocity.x = speedLimit;
            }
        } else {
            mVelocity.x += gReverseMoveParams[2];
            if (mVelocity.x >= 0) {
                mVelocity.x = 0;
                mMoveDirection ^= 1;
                return TRUE;
            }
        }
    } else if (mStartPosX + gReverseMoveParams[3] > mPos.x) {
        mVelocity.x += gReverseMoveParams[2];
        if (mVelocity.x > speedLimit) {
            mVelocity.x = speedLimit;
        }
    } else {
        mVelocity.x -= gReverseMoveParams[2];
        if (mVelocity.x <= 0) {
            mVelocity.x = 0;
            mMoveDirection ^= 1;
            return TRUE;
        }
    }
    return FALSE;
}

void Hojiro::ReduceAnimationSpeed(s32 speedReduction) {
    mAnimationSpeed -= speedReduction;
    if (mAnimationSpeed <= 0x1000) {
        mAnimationSpeed = 0x1000;
    }
    mModel.mFrameIndexCounter.mSpeedPerCall = mAnimationSpeed;
}

BOOL Hojiro::AdvanceMoveBackAndForth() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mIsReversingFacing = 0;
    } else if (step != FUNC_STEP_EXIT) {
        if (AdvanceVelocityAndTryReverse() != 0) {
            mFacing ^= 1;
            mIsReversingFacing = 1;
        }
        AdvancePosByVelocity();
        if (mIsReversingFacing != 0) {
            if (AdvanceRotationToLimit(gAngleYLimitByFacing, gAngleYPerCallByFacing) != 0) {
                mIsReversingFacing = 0;
            }
            s32 centerOffsetHorizontal = MUL_FIXED12_ROUNDED(mRotation.mAngleY, mCenterOffsetHorizontalFactor);
            mCollider.mParams.mOffsetX = -centerOffsetHorizontal;
            s32 centerOffsetVertical = mCenterOffsetVertical;
            mCenterOffset.x = centerOffsetHorizontal;
            mCenterOffset.y = centerOffsetVertical;
            mCenterOffset.z = 0;
            if (mSizeKind == 0) {
                mSecondColliderOffsetHorizontal = MUL_FIXED12_ROUNDED(mRotation.mAngleY, 0x7800);
                mSecondCollider.mParams.mOffsetX = mSecondColliderOffsetHorizontal;
                mSecondCollider.mParams.mOffsetY = mSecondColliderOffsetVertical;
                mSecondCollider.mParams.mHalfWidth = mSecondColliderSizeHorizontal;
                mSecondCollider.mParams.mHalfHeight = mSecondColliderSizeVertical;
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Hojiro::AdvanceStopThenAccelerate() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_SWING) {
            mVelocity.x = gHojiroStartVelocityXKind0ByFacing[mFacing];
        } else if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_UNCHANGED) {
            mVelocity.x = gHojiroStartVelocityXKind1ByFacing[mFacing];
        } else {
            mVelocity.x = gHojiroStartVelocityXKind2ByFacing[mFacing];
        }
        mIsAngleZDecreasing = 0;
        mTargetVelocity.x = 0;
        mSpeedPerCall = gHojiroSpeedPerCallByMoveKind[mMoveKind];
        mStep = HOJIRO_STOP_STEP_SLOW_DOWN;
        mUnk_5b2 = 0;
    } else if (step != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
        if (mStep == HOJIRO_STOP_STEP_SLOW_DOWN) {
            if (mTargetVelocity.x == mVelocity.x) {
                mStep = HOJIRO_STOP_STEP_HOLD;
                mStopTimer = 16;
                mVelocity.x = 0;
                mSpeedPerCall = 0;
                mIsTilting = 0;
                mTiltDelayTimer = 0;
                if (mMoveKind == HOJIRO_MOVE_KIND_TILT) {
                    mIsTilting = 1;
                    mTiltAngleZ = 0;
                    mTiltDelayTimer = FRAMES_PER_SECOND;
                } else if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_SWING || mMoveKind == HOJIRO_MOVE_KIND_TILT) {
                    mStopTimer = 24;
                }
            }
        } else if (mStep == HOJIRO_STOP_STEP_HOLD) {
            if (mStopTimer != 0) {
                mStopTimer--;
            }
            if (mStopTimer == 6) {
                mAnimationSpeed = 0x3000;
                mModel.mFrameIndexCounter.mSpeedPerCall = mAnimationSpeed;
            }
            if (mStopTimer == 0) {
                mRotation.mAngleZ = 0;
                mStep = HOJIRO_STOP_STEP_ACCELERATE;
                mSpeedPerCall = gAccelerateSpeedPerCallByKind[mMoveKind];
                if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_SWING) {
                    mVelocity.x = gAccelerateStartVelocityXKind0[mFacing];
                } else if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_UNCHANGED) {
                    mVelocity.x = gAccelerateStartVelocityXKind1[mFacing];
                } else {
                    mVelocity.x = gAccelerateStartVelocityXOtherKind[mFacing];
                }
                mTargetVelocity.x = mVelocity.x;
            }
        } else {
            ReduceAnimationSpeed(0x100);
            if (mTiltDelayTimer != 0) {
                mTiltDelayTimer--;
            }
            if (mIsTilting != 0) {
                if (mTiltDelayTimer == 0) {
                    mTiltAngleZ += 0x100;
                    if (mTiltAngleZ >= 0x4000) {
                        mTiltAngleZ = ANGLE_QUARTER_TURN;
                        mStopTimer = 0;
                        mIsTilting = 0;
                    }
                    mRotation.mAngleZ = mTiltAngleZ;
                }
                UpdateCollidersFromAngleZ();
            } else if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_SWING) {
                if (mIsAngleZDecreasing == 0) {
                    mRotation.mAngleZ += gAngleZPerCallByMoveKind[mMoveKind];
                    if (mRotation.mAngleZ >= gAngleZLimitByMoveKind[mMoveKind]) {
                        mRotation.mAngleZ = gAngleZLimitByMoveKind[mMoveKind];
                        mIsAngleZDecreasing = 1;
                    }
                } else {
                    mRotation.mAngleZ -= gAngleZPerCallByMoveKind[mMoveKind];
                    if (mRotation.mAngleZ <= (s16) -gAngleZLimitByMoveKind[mMoveKind]) {
                        mRotation.mAngleZ = -gAngleZLimitByMoveKind[mMoveKind];
                        mIsAngleZDecreasing = 0;
                    }
                }
            } else if (mMoveKind == HOJIRO_MOVE_KIND_TILT) {
                if (mIsAngleZDecreasing == 0) {
                    mRotation.mAngleZ += gAngleZPerCallByMoveKind[mMoveKind];
                    if (mRotation.mAngleZ >= 0x5800) {
                        mRotation.mAngleZ = 0x5800;
                        mIsAngleZDecreasing = 1;
                    }
                } else {
                    mRotation.mAngleZ -= gAngleZPerCallByMoveKind[mMoveKind];
                    if (mRotation.mAngleZ <= 0x2800) {
                        mRotation.mAngleZ = 0x2800;
                        mIsAngleZDecreasing = 0;
                    }
                }
                UpdateCollidersFromAngleZ();
            }
            if (mFacing != FACING_RIGHT) {
                u8 isAtAngleCap = 0;
                if (mTiltAngleZ == ANGLE_QUARTER_TURN) {
                    isAtAngleCap++;
                }
                mTargetVelocity.x += mSpeedPerCall;
                if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_SWING) {
                    if (isAtAngleCap != 0) {
                        if (mTargetVelocity.x >= gHojiroStartVelocityXKind1ByFacing[mFacing]) {
                            mTargetVelocity.x = gHojiroStartVelocityXKind1ByFacing[mFacing];
                        }
                    } else if (mTargetVelocity.x >= gHojiroStartVelocityXKind0ByFacing[mFacing]) {
                        mTargetVelocity.x = gHojiroStartVelocityXKind0ByFacing[mFacing];
                    }
                } else if (mMoveKind == HOJIRO_MOVE_KIND_ANGLE_Z_UNCHANGED) {
                    if (isAtAngleCap != 0) {
                        if (mTargetVelocity.x >= gHojiroCapVelocityXUnchangedByFacing[mFacing]) {
                            mTargetVelocity.x = gHojiroCapVelocityXUnchangedByFacing[mFacing];
                        }
                    } else if (mTargetVelocity.x >= gHojiroStartVelocityXKind1ByFacing[mFacing]) {
                        mTargetVelocity.x = gHojiroStartVelocityXKind1ByFacing[mFacing];
                    }
                } else if (isAtAngleCap != 0) {
                    if (mTargetVelocity.x >= gHojiroStartVelocityXKind0ByFacing[mFacing]) {
                        mTargetVelocity.x = gHojiroStartVelocityXKind0ByFacing[mFacing];
                    }
                } else if (mTargetVelocity.x >= gHojiroStartVelocityXKind2ByFacing[mFacing]) {
                    mTargetVelocity.x = gHojiroStartVelocityXKind2ByFacing[mFacing];
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Hojiro::AdvanceDefeatedFlightState() {
    ApproachTargetAngle(&mRotation.mAngleZ, -0x8000, 0x400);
    if (mVelocity.y < 0) {
        ApproachTargetAngle(&mRotation.mAngleX, -0x1000, 0x2a);
    }
    AdvanceVelocityY();
    AdvancePosByVelocity();
    mModel.mFrameIndexCounter.AdvanceFrame();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL Hojiro::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_HOJIRO_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_HOJIRO_NSBCA);
    return mModel.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) != 0;
}

void Hojiro::PlaceLeftOfViewByPlayerHeight() {
    SlotPlayer *currentPlayer = GetCurrentSlotObject();
    Vector playerPos = currentPlayer->mPos;
    Vector playerCenterOffset = currentPlayer->mCenterOffset;
    s32 slotIndex = currentPlayer->mOwnerSlot;
    mPos.x = gViewLeft[slotIndex] - 0x20000;
    s32 distanceBelowViewTop = -(playerPos.y + playerCenterOffset.y + gViewTop[slotIndex]);
    if (distanceBelowViewTop >= 0x60000) {
        mPos.y = -0x30000 - gViewTop[slotIndex];
    } else {
        mPos.y = -0xb0000 - gViewTop[slotIndex];
    }
}

s32 Hojiro::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    u32 creationWord = mCreationParam;
    mKind = creationWord & 0xf;
    mSizeKind = (creationWord >> 8) & 0xf;
    mMoveKind = (creationWord >> 12) & 0xf;
    if (mSizeKind == 0) {
        mScale.x = 0x1666;
        mScale.y = 0x1666;
        mScale.z = 0x1666;
        mCollider.SetupCollider(this, &gHojiroLargeColliderParams, 0);
        mCenterOffsetHorizontalFactor = 0;
        mCenterOffsetVertical = 0x8000;
        mColliderOffsetHorizontal = 0;
        mColliderOffsetVertical = 0x6000;
        mColliderSizeHorizontal = 0x1a000;
        mColliderSizeVertical = 0x8000;
        mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
        mCollider.mParams.mOffsetY = mColliderOffsetVertical;
        mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
        mCollider.mParams.mHalfHeight = mColliderSizeVertical;
        mSecondCollider.SetupCollider(this, &gHojiroLargeColliderParams, 0);
        mSecondCollider.AddToColliderList();
        mSecondColliderOffsetHorizontal = 0;
        mSecondColliderOffsetVertical = 0xa000;
        mSecondColliderSizeHorizontal = 0x5000;
        mSecondColliderSizeVertical = 0x5000;
        mSecondCollider.mParams.mOffsetX = mSecondColliderOffsetHorizontal;
        mSecondCollider.mParams.mOffsetY = mSecondColliderOffsetVertical;
        mSecondCollider.mParams.mHalfWidth = mSecondColliderSizeHorizontal;
        mSecondCollider.mParams.mHalfHeight = mSecondColliderSizeVertical;
    } else {
        mScale.x = 0xb33;
        mScale.y = 0xb33;
        mScale.z = 0xb33;
        mCollider.SetupCollider(this, &gHojiroSmallColliderParams, 0);
        mCenterOffsetHorizontalFactor = 0x1000;
        mCenterOffsetVertical = 0x4000;
    }
    mCollider.AddToColliderList();
    mRotationOffset.mX = 0;
    mRotationOffset.mY = ANGLE_HALF_TURN;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mPos.z = 0xc0000;
    if (mKind == 2) {
        mFacing = (creationWord >> 4) & 0xf;
        mEndBoundsSize.mX = 0x80;
        mEndBoundsSize.mY = 0x80;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0;
        mViewBoundsSize.mX = 0x80;
        mViewBoundsSize.mY = 0x100;
    } else if (mKind == 3) {
        mFacing = FACING_RIGHT;
        PlaceLeftOfViewByPlayerHeight();
        mEndBoundsSize.mX = 0x80;
        mEndBoundsSize.mY = 0x80;
        mBoundsOffset.mX = 0;
        mBoundsOffset.mY = 0;
        mViewBoundsSize.mX = 0x80;
        mViewBoundsSize.mY = 0x100;
    } else {
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
    }
    mRotation.mAngleY = gAngleYLimitByFacing[mFacing];
    mModel.StartAnimation(0, 0, 0x1000, 0);
    mVelocity.x = gInitialVelocityXByFacing[mFacing];
    mVelocity.y = 0;
    mVelocity.z = 0;
    mStartPosX = mPos.x;
    mMoveDirection = mFacing;
    s32 centerOffsetHorizontal = MUL_FIXED12_ROUNDED(mRotation.mAngleY, mCenterOffsetHorizontalFactor);
    mCollider.mParams.mOffsetX = -centerOffsetHorizontal;
    s32 centerOffsetVertical = mCenterOffsetVertical;
    mCenterOffset.x = centerOffsetHorizontal;
    mCenterOffset.y = centerOffsetVertical;
    mCenterOffset.z = 0;
    if (mSizeKind == 0) {
        mSecondColliderOffsetHorizontal = MUL_FIXED12_ROUNDED(mRotation.mAngleY, 0x7800);
        mSecondCollider.mParams.mOffsetX = mSecondColliderOffsetHorizontal;
        mSecondCollider.mParams.mOffsetY = mSecondColliderOffsetVertical;
        mSecondCollider.mParams.mHalfWidth = mSecondColliderSizeHorizontal;
        mSecondCollider.mParams.mHalfHeight = mSecondColliderSizeVertical;
    }
    if (mKind == 0) {
        SetCurrentFunc(&gMoveBackAndForthFuncEntry);
    } else {
        if (mKind == 3) {
            mMoveKind = HOJIRO_MOVE_KIND_ANGLE_Z_SWING;
            SetCurrentFunc(&gStopThenAccelerateFuncEntry);
        } else {
            SetCurrentFunc(&gStopThenAccelerateFuncEntry);
        }
        mModel.mFrameIndexCounter.mSpeedPerCall = 0x2000;
    }
    return TRUE;
}

BOOL Hojiro::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    RequestEndIfOutOfBounds(0);
    if (mSizeKind == 0) {
        mSecondCollider.ResetContactsKeepPrevBits();
    }
    return TRUE;
}

s32 Hojiro::DrawObject() {
    AnimatedModelObject::DrawObject();
    return TRUE;
}

void Hojiro::NotifyEndRequested() {}

s32 Hojiro::Release() {
    RemoveSecondColliderIfAny();
    return TRUE;
}

GasagosoFn gMoveBackAndForthFuncEntry = &Hojiro::AdvanceMoveBackAndForth;
GasagosoFn gStopThenAccelerateFuncEntry = &Hojiro::AdvanceStopThenAccelerate;

ProcessKindRecord gHojiroRecord = {{CreateHojiro, 0x4a, 0x56}, LoadHojiroFiles};
const s16 gAngleYLimitByFacing[2] = {0x4000, -0x4000};
const s16 gAngleYPerCallByFacing[2] = {0x200, -0x200};
const s32 gHojiroCapVelocityXUnchangedByFacing[2] = {0x3000, -0x3000};
const s32 gHojiroStartVelocityXKind0ByFacing[2] = {0x2800, -0x1000};
const s32 gHojiroStartVelocityXKind2ByFacing[2] = {0xc00, -0xc00};
const s32 gHojiroStartVelocityXKind1ByFacing[2] = {0x2000, -0x2000};
const s32 gInitialVelocityXByFacing[2] = {0x800, -0x800};
const s32 gAccelerateStartVelocityXOtherKind[2] = {0x1c00, -0x1c00};
const s32 gAccelerateStartVelocityXKind0[2] = {0x1800, -0x2000};
// PORT: as gHojiroSpeedPerCallByMoveKind: the third number is the first of gReverseMoveParams.
const s32 gAccelerateSpeedPerCallByKind[3] = {0x80, 0x80, 0x1000};
// PORT: two numbers in the original. The third move kind reads the one behind them, the first cap velocity.
const s32 gHojiroSpeedPerCallByMoveKind[3] = {0x80, 0x80, 0x3000};
const s32 gDefeatedVelocityXByOppositeFacing[2] = {0x800, -0x800};
const s16 gAngleZLimitByMoveKind[4] = {0x600, 0x400, 0x400, 0};
const s16 gAngleZPerCallByMoveKind[4] = {0x80, 0x100, 0x100, 0};
const s32 gAccelerateStartVelocityXKind1[2] = {0x3000, -0x3000};
const s32 gReverseMoveParams[4] = {0x1000, -0x1000, 0x20, 0x20000};
const ColliderParams gHojiroLargeColliderParams = {0, 0x8000, 0x1c000, 0xa000, 4,
                                                   0, 0x83,   6,       0,      ResolveEnemyOrPlayerContact};
const ColliderParams gHojiroSmallColliderParams = {0, 0x4000, 0x12000, 0x5000, 4,
                                                   0, 0x83,   6,       0,      ResolveEnemyOrPlayerContact};
