#include "ov036/donketu.h"
#include "fixed12.h"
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
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"

// Values of mContactKind: whether the slide after a contact waits for landing, and after what contact.
#define DONKETU_CONTACT_KIND_NO_LANDING_SLIDE 0
#define DONKETU_CONTACT_KIND_JUMP_LANDING_SLIDE 1
#define DONKETU_CONTACT_KIND_DIVE_LANDING_SLIDE 2

// Frames mHoldTimer holds the timer-then-enter handler after it damages the player.
#define DONKETU_HOLD_FRAMES_AFTER_DAMAGE 0x38

static inline BOOL IsSameFuncEntryForEnemyContact(DonketuFn *funcEntry, DonketuFn *otherFuncEntry) {
    return funcEntry == otherFuncEntry;
}

static inline BOOL IsDonketuFuncEntryEqual(DonketuFn *funcEntry, DonketuFn *otherFuncEntry) {
    return funcEntry == otherFuncEntry;
}

DonketuFn gDonketuInitialFuncEntry = Donketu::AdvanceUntilFirstTimerEndsFunc();
DonketuFn gDonketuDefaultFuncEntry = &Donketu::AdvanceMoveUntilEdgeOrWall;
DonketuFn gDonketuHandler = &Donketu::AdvanceFlipFacingAndRotateYaw;
DonketuFn gDonketuJumpUntilGroundFuncEntry = &Donketu::AdvanceJumpUntilGround;
DonketuFn gDonketuAccelerateInFacingFuncEntry = &Donketu::AdvanceAccelerateInFacing;
DonketuFn gDonketuApproachZeroVelocityXFuncEntry = &Donketu::AdvanceApproachZeroVelocityX;
DonketuFn gDonketuFlipFacingAndBoxFuncEntry = &Donketu::AdvanceFlipFacingAndSetColliderBox;
const TileBoundsRecord gDonketuTopBounds = {0, 0, 0};
DonketuFn gDonketuSlideUntilZeroFuncEntry = &Donketu::AdvanceSlideUntilVelocityZero;
ProcessKindRecord gDonketuRecord = {{CreateDonketu, 0x5b, 0x7f}, LoadDonketuFiles};
DonketuFn gDonketuTimerThenEnterFuncEntry = &Donketu::AdvanceTimerThenEnterByPlayer;
DonketuFn gUnreadRemoveColliderRotateXThenEnd = &Donketu::AdvanceRemoveColliderRotateXThenEnd;
const ColliderParams gDonketuColliderParams = {0, 0xc000, 0xd000, 0xc000, 4,
                                               0, 0x93,   0x5f8,  0,      ResolveEnemyOrPlayerContact};
const s32 gDonketuMoveVelocityXByFacing[2] = {0xa00, -0xa00};
inline DonketuFn Donketu::AdvanceUntilFirstTimerEndsFunc() {
    return &Donketu::AdvanceUntilFirstTimerEnds;
}
const s32 gDonketuAccelTargetXByFacing[2] = {0x2000, -0x2000};
const s32 gDonketuSpeedPerCallBySurfaceFlag[2] = {0x200, 0x100};
const TileBoundsRecord gDonketuSideBounds = {0, 0x8000, 0x8000};
Process *CreateDonketu() {
    return new Donketu();
}

BOOL LoadDonketuFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_DONKETU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_DONKETU_NSBCA, 0);
    return TRUE;
}

BOOL Donketu::SetCurrentFunc(DonketuFn *newFuncEntry) {
    if (mCurrentFuncEntry != newFuncEntry) {
        if (mCurrentFuncEntry != NULL) {
            mCurrentFuncStep = -1;
            (this->*(*mCurrentFuncEntry))();
        }
        mCurrentFuncEntry = newFuncEntry;
        mCurrentFuncStep = 0;
        (this->*(*mCurrentFuncEntry))();
    }
    return TRUE;
}

void Donketu::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gDonketuDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Donketu::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {
    s32 halfOverlapColumn = mCollider.mHalfOverlapColumns[4];
    u8 facing = mFacing;
    if (!(facing == 1 && halfOverlapColumn > 0)) {
        if (facing != 0) {
            return;
        }
        if (halfOverlapColumn >= 0) {
            return;
        }
    }
    DonketuFn *funcEntry = mCurrentFuncEntry;
    if (IsSameFuncEntryForEnemyContact(funcEntry, &gDonketuFlipFacingAndBoxFuncEntry)) {
        return;
    }
    if (IsSameFuncEntryForEnemyContact(funcEntry, &gDonketuSlideUntilZeroFuncEntry)) {
        return;
    }
    if (IsSameFuncEntryForEnemyContact(funcEntry, &gDonketuTimerThenEnterFuncEntry)) {
        return;
    }
    SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
}

void Donketu::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    u32 isGroundPoundDive = 0;
    s32 jumpSpeed = 0x480;
    if ((reactiveObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
        jumpSpeed = isGroundPoundDive;
        isGroundPoundDive = 1;
    }
    s32 stompResult = ResolveStompContact(collider, jumpSpeed, 1, 1);
    if (stompResult != 0) {
        if (stompResult == 2) {
            return;
        }
        mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~3;
        mContactKind = DONKETU_CONTACT_KIND_NO_LANDING_SLIDE;
        if (IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuJumpUntilGroundFuncEntry)) {
            mContactKind = DONKETU_CONTACT_KIND_JUMP_LANDING_SLIDE;
        }
        if (isGroundPoundDive != 0) {
            mContactKind = DONKETU_CONTACT_KIND_DIVE_LANDING_SLIDE;
        }
        mSavedFuncEntry = mCurrentFuncEntry;
        SetCurrentFunc(&gDonketuSlideUntilZeroFuncEntry);
        s32 velocityMagnitude = 0x5000;
        s32 largeVelocityMagnitude = 0x7000;
        if (mUnk_3eb != 0) {
            velocityMagnitude = 0x5800;
            largeVelocityMagnitude = 0x7000;
        }
        if (mUnk_3eb != 0) {
            if (isGroundPoundDive != 0) {
                mSlideSpeedPerCall = 0x7a0;
            } else {
                mSlideSpeedPerCall = 0x850;
            }
        } else {
            mSlideSpeedPerCall = 0x500;
        }
        if (isGroundPoundDive != 0) {
            Vector emitterPos;
            s32 midpointY = (reactiveObject->mCollider.mBoxCenter.mY + collider->mBoxCenter.mY) >> 1;
            s32 midpointX = (reactiveObject->mCollider.mBoxCenter.mX + collider->mBoxCenter.mX) >> 1;
            emitterPos.x = midpointX;
            emitterPos.y = midpointY;
            emitterPos.z = 0x200000;
            CreateEmitterAt(0xb6, &emitterPos);
            CreateEmitterAt(0xb7, &emitterPos);
            CreateEmitterAt(0xb8, &emitterPos);
            CreateEmitterAt(0xb9, &emitterPos);
        }
        if (mContactKind == DONKETU_CONTACT_KIND_NO_LANDING_SLIDE) {
            if (reactiveObject->mPos.x >= mPos.x) {
                mVelocity.x = -velocityMagnitude;
            } else {
                mVelocity.x = velocityMagnitude;
            }
            mSpeedPerCall = mSlideSpeedPerCall;
        } else {
            if (mContactKind == DONKETU_CONTACT_KIND_JUMP_LANDING_SLIDE) {
                if (reactiveObject->mPos.x >= mPos.x) {
                    mLandVelocityX = -velocityMagnitude;
                } else {
                    mLandVelocityX = velocityMagnitude;
                }
            } else {
                if (reactiveObject->mPos.x >= mPos.x) {
                    mLandVelocityX = -largeVelocityMagnitude;
                } else {
                    mLandVelocityX = largeVelocityMagnitude;
                }
            }
            mLandSpeedPerCall = mSlideSpeedPerCall;
            mVelocity.x = 0;
            mSpeedPerCall = 0;
        }
        Vector *velocityPtr = &reactiveObject->mVelocity;
        s32 velocityZ = velocityPtr->z;
        s32 velocityY = velocityPtr->y;
        reactiveObject->mVelocity.x = 0;
        reactiveObject->mVelocity.y = velocityY;
        reactiveObject->mVelocity.z = velocityZ;
        reactiveObject->mMoveSpeed = 0;
    } else {
        u8 columnSignBit = (collider->mHalfOverlapColumns[0] & 0x80000000) >> 31;
        if (ResolveBlueShellSlideContact(collider, reactiveObject) != 0) {
            if (mFacing == columnSignBit) {
                return;
            }
            if (IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuFlipFacingAndBoxFuncEntry)) {
                return;
            }
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            return;
        }
        if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
            return;
        }
        mFacing = IsRightOfOther(reactiveObject);
        mRotation.mAngleY = gFacingAngleY[mFacing];
        if (IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuTimerThenEnterFuncEntry)) {
            return;
        }
        mHoldTimer = DONKETU_HOLD_FRAMES_AFTER_DAMAGE;
        SetCurrentFunc(&gDonketuTimerThenEnterFuncEntry);
        mTimer = 0x40;
        mVelocity.x = 0;
        mNearDistanceX = 0xc0000;
        return;
    }
}

void Donketu::ReactToRecordedContact() {}

void Donketu::ReactToGroundPoundDive() {}

void Donketu::ReactToMovingPlayer() {}

void Donketu::NopDonketu() {}

BOOL Donketu::RequestEndIfOutsideEndBounds() {
    BoundsRect endBoundsRect;
    endBoundsRect.mOffsetX = mBoundsOffset.mX << 12;
    endBoundsRect.mOffsetY = mBoundsOffset.mY << 12;
    endBoundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
    endBoundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
    if (IsBoundsOutsideRectById(&mPos, &endBoundsRect, mContainingRectId) == 0) {
        return FALSE;
    }
    RequestEndAndAdjustEntry(1);
    return TRUE;
}

BOOL Donketu::IsNearestInRangeWithTopContact() {
    if ((FindNearestSlotObject(NULL, NULL)->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
        if (IsPlayerWithinXYDistance(mNearDistanceX, 0x1f000) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Donketu::AdvanceUntilFirstTimerEnds() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mFirstTimer = 0x40;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
            NopDonketu();
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mFirstTimer == 0) {
            SetCurrentFunc(&gDonketuDefaultFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceMoveUntilEdgeOrWall() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mNearDistanceX = 0x90000;
        mModel.StartAnimation(0, 0, 0x800, 0);
        if (mUnk_3eb != 0) {
            mModel.mFrameIndexCounter.mSpeedPerCall = 0x1000;
            mVelocity.x = 0;
            mTargetVelocity.x = gDonketuMoveVelocityXByFacing[mFacing];
            mTargetVelocity.y = -0x4000;
            mTargetVelocity.z = 0;
            mSpeedPerCall = 0x100;
        } else {
            mVelocity.x = gDonketuMoveVelocityXByFacing[mFacing];
            mVelocity.y = 0;
            mVelocity.z = 0;
        }
    } else if (mCurrentFuncStep != -1) {
        if (mUnk_3eb != 0) {
            ApproachTargetVelocityX();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
            NopDonketu();
        } else {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            mUnk_3eb = mSavedSurfaceFlag;
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            mVelocity.x = 0;
            mIsBlocked = 1;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mUnk_3eb = mSavedSurfaceFlag;
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            mVelocity.x = 0;
            mIsBlocked = 1;
        }
        if (mFlipDelayTimer == 0 && mStopDelayTimer == 0 && IsNearestInRangeWithTopContact() != 0 &&
            IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuDefaultFuncEntry)) {
            if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                SetCurrentFunc(&gDonketuHandler);
            } else {
                SetCurrentFunc(&gDonketuJumpUntilGroundFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceFlipFacingAndRotateYaw() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mFacing = mFacing ^ 1;
    } else if (mCurrentFuncStep != -1) {
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
        }
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            SetCurrentFunc(&gDonketuJumpUntilGroundFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceJumpUntilGround() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mTimer = 2;
        mModel.mFrameIndexCounter.mSpeedPerCall = 0x1000;
        mJumpSurfaceFlag = mUnk_3eb;
    } else if (mCurrentFuncStep != -1) {
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (mTimer == 1) {
            mVelocity.y = 0x2800;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            NopDonketu();
            mVelocity.y = 0;
            if (mTimer == 0) {
                SetCurrentFunc(&gDonketuAccelerateInFacingFuncEntry);
            }
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        mUnk_3eb = mJumpSurfaceFlag;
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceAccelerateInFacing() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTargetVelocity.x = gDonketuAccelTargetXByFacing[mFacing];
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mSpeedPerCall = gDonketuSpeedPerCallBySurfaceFlag[mUnk_3eb];
    } else if (mCurrentFuncStep != -1) {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
            NopDonketu();
        } else {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            mUnk_3eb = mSavedSurfaceFlag;
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            mVelocity.x = 0;
            mIsBlocked = 1;
            if (mStopDelayTimer == 0) {
                mStopDelayTimer = 0x1e;
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mUnk_3eb = mSavedSurfaceFlag;
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            mVelocity.x = 0;
            mIsBlocked = 1;
            if (mStopDelayTimer == 0) {
                mStopDelayTimer = 0x6d;
            }
        }
        if (IsPlayerWithinXYDistance(mNearDistanceX, 0x50000) == 0 &&
            IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuAccelerateInFacingFuncEntry)) {
            SetCurrentFunc(&gDonketuApproachZeroVelocityXFuncEntry);
        }
        if (mFacing != GetNearestHorizontalSignBit(this, &mPos) &&
            IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuAccelerateInFacingFuncEntry)) {
            SetCurrentFunc(&gDonketuApproachZeroVelocityXFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceApproachZeroVelocityX() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        if (mUnk_3eb != 0) {
            mSpeedPerCall = 0x80;
        } else {
            mAnimationSpeed = 0x1000;
        }
    } else if (mCurrentFuncStep != -1) {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
            NopDonketu();
        } else {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            mUnk_3eb = mSavedSurfaceFlag;
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            mVelocity.x = 0;
            mIsBlocked = 1;
            if (mStopDelayTimer == 0) {
                mStopDelayTimer = 0x1e;
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mUnk_3eb = mSavedSurfaceFlag;
            SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
            mVelocity.x = 0;
            mIsBlocked = 1;
            if (mStopDelayTimer == 0) {
                mStopDelayTimer = 0x6d;
            }
        }
        if (mUnk_3eb == 0) {
            mAnimationSpeed = mAnimationSpeed - 0x200;
            if (mAnimationSpeed < 0x800) {
                mAnimationSpeed = 0x800;
            }
            mModel.mFrameIndexCounter.mSpeedPerCall = mAnimationSpeed;
        }
        if (mVelocity.x == 0 &&
            IsDonketuFuncEntryEqual(mCurrentFuncEntry, &gDonketuApproachZeroVelocityXFuncEntry)) {
            mHoldTimer = 0;
            SetCurrentFunc(&gDonketuTimerThenEnterFuncEntry);
        }
        if (mUnk_3eb == 0) {
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Donketu::AdvanceFlipFacingAndSetColliderBox() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mFacing = mFacing ^ 1;
        mIsBlocked = 0;
        if (mUnk_3eb != 0) {
            mTargetVelocity.x = 0;
        } else {
            mVelocity.x = 0;
        }
    } else if (mCurrentFuncStep != -1) {
        if (mUnk_3eb != 0) {
            ApproachTargetVelocityX();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
            NopDonketu();
        } else if (mUnk_3eb != 0) {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            if (mIsBlocked != 0) {
                mFlipDelayTimer = 0x10;
            } else {
                mFlipDelayTimer = 0;
            }
            SetCurrentFunc(&gDonketuDefaultFuncEntry);
        }
        mColliderOffsetHorizontal = (0x800 - (s64) (mRotation.mAngleY << 12)) >> 12;
        mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
        mCollider.mParams.mOffsetY = mColliderOffsetVertical;
        mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
        mCollider.mParams.mHalfHeight = mColliderSizeVertical;
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceSlideUntilVelocityZero() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        mModel.StartAnimation(2, 0, 0x800, 0);
    } else if (mCurrentFuncStep != -1) {
        if (mContactKind == DONKETU_CONTACT_KIND_NO_LANDING_SLIDE && mUnk_3eb != 0) {
            mSlideSpeedPerCall = mSlideSpeedPerCall - 0x80;
            if (mSlideSpeedPerCall <= 0x80) {
                mSlideSpeedPerCall = 0x80;
            }
            mSpeedPerCall = mSlideSpeedPerCall;
        }
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u8 touchedGround = 0;
        if (RefreshSurfaceVelocity() != 0) {
            touchedGround = 1;
            if (mContactKind != DONKETU_CONTACT_KIND_NO_LANDING_SLIDE) {
                mVelocity.x = mLandVelocityX;
                mSpeedPerCall = mLandSpeedPerCall;
            }
            mContactKind = DONKETU_CONTACT_KIND_NO_LANDING_SLIDE;
            mVelocity.y = 0;
            NopDonketu();
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = -mVelocity.x;
        }
        if (mContactKind == DONKETU_CONTACT_KIND_NO_LANDING_SLIDE && mVelocity.x == 0) {
            mHoldTimer = 0;
            SetCurrentFunc(&gDonketuTimerThenEnterFuncEntry);
            mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 3;
        }
        if (touchedGround != 0) {
            KeepEmitter227At(mPos.x, mPos.y, mPos.z + 0x10000);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::AdvanceTimerThenEnterByPlayer() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTimer = 0x20;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
            NopDonketu();
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        if (mHoldTimer == 0) {
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            } else {
                if (mFacing != GetNearestHorizontalSignBit(this, &mPos) ||
                    mSavedFuncEntry == &gDonketuFlipFacingAndBoxFuncEntry) {
                    SetCurrentFunc(&gDonketuFlipFacingAndBoxFuncEntry);
                    mModel.StartAnimation(1, 0x40000000, 0x800, 0);
                } else if (IsPlayerWithinXYDistance(mNearDistanceX, 0x50000) != 0) {
                    mModel.StartAnimation(0, 0, 0x800, 0);
                    SetCurrentFunc(&gDonketuJumpUntilGroundFuncEntry);
                } else {
                    SetCurrentFunc(&gDonketuDefaultFuncEntry);
                }
            }
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Donketu::AdvanceRemoveColliderRotateXThenEnd() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mCollider.RemoveFromColliderList();
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
        }
        mMainTileContact.RefreshSideContactFlags(NULL, 0);
        mRotation.mAngleX = mRotation.mAngleX - 0x400;
        if (mRotation.mAngleX <= -0x4000) {
            mRotation.mAngleX = -ANGLE_QUARTER_TURN;
            RequestEndAndAdjustEntry(1);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Donketu::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_DONKETU_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_DONKETU_NSBCA);
    return mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

s32 Donketu::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    s32 centerOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0xc000);
    mCenterOffset.x = 0;
    mCenterOffset.y = centerOffsetY;
    mCenterOffset.z = 0;
    mCollider.SetupCollider(this, &gDonketuColliderParams, 0);
    mCollider.AddToColliderList();
    mColliderOffsetVertical = MUL_FIXED12_ROUNDED(mScale.y, 0xc000);
    mColliderSizeHorizontal = MUL_FIXED12_ROUNDED(mScale.x, 0xd000);
    mColliderSizeVertical = MUL_FIXED12_ROUNDED(mScale.y, 0xc000);
    mColliderOffsetHorizontal = (0x800 - (s64) (mRotation.mAngleY << 12)) >> 12;
    mCollider.mParams.mOffsetX = mColliderOffsetHorizontal;
    mCollider.mParams.mOffsetY = mColliderOffsetVertical;
    mCollider.mParams.mHalfWidth = mColliderSizeHorizontal;
    mCollider.mParams.mHalfHeight = mColliderSizeVertical;
    mMainTileContact.SetBoundsFromObject(this, &gDonketuTopBounds, NULL, &gDonketuSideBounds, NULL);
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x10000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = -0x1000;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mTargetVelocity.x = 0x2000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = -0x300;
    mEndBoundsSize.mX = 0x80;
    mEndBoundsSize.mY = 0x40;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x20;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mInitialY = mPos.y;
    mContactKind = DONKETU_CONTACT_KIND_NO_LANDING_SLIDE;
    mHoldTimer = 0;
    mIsBlocked = 0;
    mFlipDelayTimer = 0;
    mStopDelayTimer = 0;
    RefreshSurfaceVelocity();
    SetCurrentFunc(&gDonketuInitialFuncEntry);
    return TRUE;
}

BOOL Donketu::AdvanceNormalState() {
    if (mHoldTimer != 0) {
        mHoldTimer = mHoldTimer - 1;
    }
    if (mFlipDelayTimer != 0) {
        mFlipDelayTimer = mFlipDelayTimer - 1;
    }
    if (mStopDelayTimer != 0) {
        mStopDelayTimer = mStopDelayTimer - 1;
    }
    AdvanceCurrentFuncOrDefault();
    mSavedSurfaceFlag = mUnk_3eb;
    if (RequestEndIfOutsideEndBounds() == 0) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}
