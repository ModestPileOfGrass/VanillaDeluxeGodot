#include "ov056/sledge_bros.h"
#include "main/sound_requests.h"
#include "autoload_2/process_create_delete.h"
#include "ov056/common.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "ov010/segment_chain.h"
#include "ov010/rotated_strip.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "main/model_render.h"
#include "ov010/common.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"

// Values of mThrowStep; AdvanceThrowThenJump starts the jump once the step reaches GROW_PROJECTILE.
#define SLEDGE_BROS_THROW_STEP_NONE 0
#define SLEDGE_BROS_THROW_STEP_START_ANIMATION 1
#define SLEDGE_BROS_THROW_STEP_ANIMATION_END 2
#define SLEDGE_BROS_THROW_STEP_GROW_PROJECTILE 3
#define SLEDGE_BROS_THROW_STEP_WAIT_THEN_RELEASE 4
#define SLEDGE_BROS_THROW_STEP_RELEASE_END 5

// Values of mJumpKind, named after the handler that starts the jump.
#define SLEDGE_BROS_JUMP_KIND_NONE 0
#define SLEDGE_BROS_JUMP_KIND_THROW_JUMP 1
#define SLEDGE_BROS_JUMP_KIND_ANIMATION_JUMP 2

// Frames mCycleTimer runs in the walking and in the pausing steps of the back-and-forth cycle.
#define SLEDGE_BROS_CYCLE_WALK_FRAMES 0x20
#define SLEDGE_BROS_CYCLE_PAUSE_FRAMES 0x40

// Frames mCaptureTimer keeps a slot captured after a landing.
#define SLEDGE_BROS_CAPTURE_FRAMES 0x2d

// Frames mProjectileHoldTimer holds the projectile before it is released.
#define SLEDGE_BROS_PROJECTILE_HOLD_FRAMES 3

// Value mFirstTimer is reloaded with when it reaches zero.
#define SLEDGE_BROS_FIRST_TIMER_RELOAD 0x91

enum {
    HANDLER_ADVANCE_THROW_THEN_JUMP,
    HANDLER_ADVANCE_BACK_AND_FORTH,
};

ProcessKindRecord gSledgeBrosRecord = {{CreateSledgeBros, 0x46, 0x52}, LoadSledgeBrosFiles};
SledgeBrosFn gBackAndForthFuncEntry = SledgeBros::HandlerFor(HANDLER_ADVANCE_BACK_AND_FORTH);
SledgeBrosFn gThrowThenJumpFuncEntry = SledgeBros::HandlerFor(HANDLER_ADVANCE_THROW_THEN_JUMP);
const ColliderParams gMainColliderParams = {0, 0x14000, 0x8000, 0x4000, 4,
                                            0, 0x93,    0xfffe, 0,      ResolveEnemyOrPlayerContact};
SledgeBrosFn gAnimationThenJumpFuncEntry = &SledgeBros::AdvanceAnimationThenJump;
SledgeBrosFn gSledgeBrosJumpFuncEntry = &SledgeBros::AdvanceJump;
inline SledgeBrosFn SledgeBros::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_THROW_THEN_JUMP ? &SledgeBros::AdvanceThrowThenJump
           : &SledgeBros::AdvanceBackAndForth;
}
const ColliderParams gSecondColliderParams = {0, 0x8000, 0xc000, 0x8000, 4,
                                              0, 0x93,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
SledgeBrosFn gLandingAnimationFuncEntry = &SledgeBros::AdvanceLandingAnimation;
Process *CreateSledgeBros(void) {
    return new SledgeBros;
}

BOOL LoadSledgeBrosFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HIMAN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_HIMAN_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_M_HAMMER_NSBMD, 0);
    return TRUE;
}

BOOL SledgeBros::SetCurrentFunc(SledgeBrosFn *newFuncEntry) {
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

void SledgeBros::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gBackAndForthFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void SledgeBros::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (mBehaviorState == BEHAVIOR_STATE_DEFEATED_FLIGHT) {
        return;
    }
    s32 stompContactResult = ResolveStompContact(collider, 0x480, 1, 0);
    if (stompContactResult != 0) {
        if (stompContactResult == 2) {
            return;
        }
        StartDefeatedFlight(0, 0, -0x300, 1);
        RequestStomp(reactiveObject);
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    mFacing = IsRightOfOther(reactiveObject);
    mRotation.mAngleY = gFacingAngleY[mFacing];
}

void SledgeBros::ReactToStomp() {
    mCollider.RemoveFromColliderList();
    mSecondCollider.RemoveFromColliderList();
}

void SledgeBros::ReactToEnemyContact() {
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToEnemyContact();
}

void SledgeBros::ReactToProjectile() {
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToProjectile();
}

void SledgeBros::ReactToGiantContact() {
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToGiantContact();
}

void SledgeBros::ReactToSpinJumpContact() {
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToSpinJumpContact();
}

void SledgeBros::ReactToGroundPoundDive() {
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToGroundPoundDive();
}

void SledgeBros::ReactToBlueShellSlide() {
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToBlueShellSlide();
}

void SledgeBros::CreateProjectile() {
    Vector projectilePos(mProjectilePos);
    Vector projectileScale;
    projectileScale.x = 0x1000;
    projectileScale.y = 0x1000;
    projectileScale.z = 0x1000;
    AddModelProjectileWithDirection(2, &projectilePos, 0, mFacing, &projectileScale);
    StartSoundId(SE_EMY_HAMMER, &mPos);
}

void SledgeBros::AdvanceRotationToFacing() {
    if (mIsRotatingToFacing == 0) {
        return;
    }
    if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
        mIsRotatingToFacing = 0;
    }
}

void SledgeBros::CaptureSlot(s32 slotIndex) {
    SlotPlayer *slotObject = GetObjectBySlot(slotIndex);
    if ((slotObject->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0 &&
        slotObject->mContainingRectId == mContainingRectId) {
        mCapturedSlots[slotIndex] = slotIndex;
        slotObject->mMoveSpeed = 0;
        slotObject->TryEnterCapturedState();
        return;
    }
    mCapturedSlots[slotIndex] = -1;
}

void SledgeBros::ClearCapturedSlots() {
    if (mCapturedSlots[0] >= 0) {
        (GetObjectBySlot(mCapturedSlots[0]))->ClearEShockFlag();
        mCapturedSlots[0] = -1;
    }
    if (mCapturedSlots[1] < 0) {
        return;
    }
    (GetObjectBySlot(mCapturedSlots[1]))->ClearEShockFlag();
    mCapturedSlots[1] = -1;
}

void SledgeBros::AdvanceThrow() {
    if (mIsThrowing == 0) {
        return;
    }
    if (mThrowStep == SLEDGE_BROS_THROW_STEP_START_ANIMATION) {
        mModel.mFrameIndexCounter.ReplaceClampBits(0x40000000);
        mThrowStep = SLEDGE_BROS_THROW_STEP_ANIMATION_END;
        return;
    }
    if (mThrowStep == SLEDGE_BROS_THROW_STEP_ANIMATION_END) {
        if (mModel.mFrameIndexCounter.IsAtEnd() == 0) {
            return;
        }
        mThrowStep = SLEDGE_BROS_THROW_STEP_GROW_PROJECTILE;
        if (mFacing != FACING_RIGHT) {
            mModel.StartAnimation(4, 0x40000000, 0x800, 0);
        } else {
            mModel.StartAnimation(5, 0x40000000, 0x800, 0);
        }
        mProjectileUniformScale = 0;
        s32 initialScale = mProjectileUniformScale;
        mProjectileScale.x = initialScale;
        mProjectileScale.y = initialScale;
        mProjectileScale.z = initialScale;
        mProjectileHoldTimer = SLEDGE_BROS_PROJECTILE_HOLD_FRAMES;
        mProjectileRotation.mAngleZ = 0;
        return;
    }
    if (mThrowStep == SLEDGE_BROS_THROW_STEP_GROW_PROJECTILE) {
        mProjectileHoldTimer = SLEDGE_BROS_PROJECTILE_HOLD_FRAMES;
        mProjectileUniformScale += 0x200;
        if (mProjectileUniformScale >= 0x1000) {
            mProjectileUniformScale = 0x1000;
        }
        s32 grownScale = mProjectileUniformScale;
        mProjectileScale.x = grownScale;
        mProjectileScale.y = grownScale;
        mProjectileScale.z = grownScale;
        if (mFacing != FACING_RIGHT) {
            mProjectileRotation.mAngleZ -= 0x400;
            if (mProjectileRotation.mAngleZ <= -0x2000) {
                mProjectileRotation.mAngleZ = -ANGLE_EIGHTH_TURN;
            }
        } else {
            mProjectileRotation.mAngleZ += 0x400;
            if (mProjectileRotation.mAngleZ >= 0x2000) {
                mProjectileRotation.mAngleZ = ANGLE_EIGHTH_TURN;
            }
        }
        if (((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) != 0xa000) {
            return;
        }
        mProjectileHoldTimer = SLEDGE_BROS_PROJECTILE_HOLD_FRAMES;
        mThrowStep = SLEDGE_BROS_THROW_STEP_WAIT_THEN_RELEASE;
        return;
    }
    if (mThrowStep == SLEDGE_BROS_THROW_STEP_WAIT_THEN_RELEASE) {
        if (mProjectileHoldTimer == 0) {
            return;
        }
        mProjectileHoldTimer--;
        if (mProjectileHoldTimer != 0) {
            return;
        }
        CreateProjectile();
        mModel.mFrameIndexCounter.mSpeedPerCall = 0x1000;
        mThrowStep = SLEDGE_BROS_THROW_STEP_RELEASE_END;
        return;
    }
    if (mThrowStep != SLEDGE_BROS_THROW_STEP_RELEASE_END) {
        return;
    }
    if (mModel.mFrameIndexCounter.IsAtEnd() == 0) {
        return;
    }
    mThrowStep = SLEDGE_BROS_THROW_STEP_NONE;
    mIsThrowing = 0;
    if (mModel.mAnimationIndex == 0) {
        return;
    }
    mModel.StartAnimation(0, 0, 0x1000, 0);
}

void SledgeBros::UpdateThrow() {
    if (mFirstTimer == 0x7c || mFirstTimer == 0x34) {
        if (mIsRotatingToFacing == 0 && mIsThrowing == 0) {
            if (mModel.mAnimationIndex != 0) {
                mModel.StartAnimation(0, 0, 0x1000, 0);
            }
            mIsThrowing = 1;
            mThrowStep = SLEDGE_BROS_THROW_STEP_START_ANIMATION;
        }
    }
    AdvanceThrow();
}

BOOL SledgeBros::AdvanceBackAndForth() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep++;
        mIsActionPending = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mCaptureTimer != 0) {
            mCaptureTimer--;
            if (mCaptureTimer == 1) {
                ClearCapturedSlots();
            }
        }
        UpdateThrow();
        if (mFirstTimer == 0 || mIsActionPending != 0) {
            if (mFirstTimer == 0) {
                mFirstTimer = SLEDGE_BROS_FIRST_TIMER_RELOAD;
            }
            if (mCaptureTimer == 0) {
                s32 isReady = 0;
                if (mIsThrowing == 0) {
                    isReady = 1;
                } else if (mThrowStep == SLEDGE_BROS_THROW_STEP_START_ANIMATION) {
                    isReady = 1;
                }
                if (isReady != 0) {
                    mIsActionPending = 0;
                    u8 randomBits = (AdvanceRandomAndSetCaller() & 0x7fff) * 4 >> 15;
                    if ((randomBits & 3) != 0) {
                        if (randomBits == 1) {
                            SetCurrentFunc(&gAnimationThenJumpFuncEntry);
                            mJumpKind = SLEDGE_BROS_JUMP_KIND_ANIMATION_JUMP;
                        } else {
                            SetCurrentFunc(&gThrowThenJumpFuncEntry);
                            mIsThrowing = 1;
                            mThrowStep = SLEDGE_BROS_THROW_STEP_START_ANIMATION;
                            mJumpKind = SLEDGE_BROS_JUMP_KIND_THROW_JUMP;
                        }
                        AdvanceRotationToFacing();
                        mModel.mFrameIndexCounter.AdvanceFrame();
                        return TRUE;
                    }
                } else {
                    mIsActionPending = 1;
                }
            }
        }
        if (mCycleTimer != 0) {
            mCycleTimer--;
        }
        if (mCycleIndex == 0) {
            if (mCycleTimer == 0) {
                mCycleIndex++;
                mCycleTimer = SLEDGE_BROS_CYCLE_WALK_FRAMES;
            }
            mVelocity.x = -0x400;
        } else if (mCycleIndex == 1 || mCycleIndex == 3) {
            if (mCycleTimer == 0) {
                mCycleIndex++;
                mCycleTimer = SLEDGE_BROS_CYCLE_PAUSE_FRAMES;
                if (mIsThrowing == 0 && mModel.mAnimationIndex != 0) {
                    mModel.StartAnimation(0, 0, 0x1000, 0);
                }
            }
            mVelocity.x = 0;
        } else {
            if (mCycleTimer == 0) {
                mCycleIndex++;
                mCycleTimer = SLEDGE_BROS_CYCLE_WALK_FRAMES;
            }
            mVelocity.x = 0x400;
        }
        mCycleIndex &= 3;
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SledgeBros::AdvanceThrowThenJump() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep++;
        mVelocity.x = 0;
    } else if (mCurrentFuncStep != -1) {
        UpdateThrow();
        if (mFirstTimer == 0) {
            mFirstTimer = SLEDGE_BROS_FIRST_TIMER_RELOAD;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mThrowStep >= SLEDGE_BROS_THROW_STEP_GROW_PROJECTILE) {
            SetCurrentFunc(&gSledgeBrosJumpFuncEntry);
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SledgeBros::AdvanceAnimationThenJump() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep++;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mFirstTimer == 0) {
            mFirstTimer = SLEDGE_BROS_FIRST_TIMER_RELOAD;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gSledgeBrosJumpFuncEntry);
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SledgeBros::AdvanceJump() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep++;
        mVelocity.x = 0;
        mVelocity.y = 0x5800;
        CreateEmitterAt(0xa0, &mPos);
    } else if (mCurrentFuncStep == -1) {
        mTileBoundsRecord.mFlags = 1;
    } else {
        if (mJumpKind != SLEDGE_BROS_JUMP_KIND_ANIMATION_JUMP) {
            UpdateThrow();
        }
        if (mFirstTimer == 0) {
            mFirstTimer = SLEDGE_BROS_FIRST_TIMER_RELOAD;
        }
        AdvancePositionByAngle();
        s32 velocityY = mVelocity.y;
        s32 pullDown = velocityY;
        if (velocityY > -0x7000) {
            if (velocityY > 0) {
                pullDown = -velocityY;
            }
            pullDown >>= 2;
            if (velocityY > 0) {
                pullDown >>= 2;
            }
            mVelocity.y = mVelocity.y + (pullDown - 0x100);
        }
        if (mJumpKind == SLEDGE_BROS_JUMP_KIND_ANIMATION_JUMP) {
            if (mVelocity.y < 0) {
                mTileBoundsRecord.mFlags = 0x16002001;
            } else {
                mTileBoundsRecord.mFlags = 1;
            }
        }
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateEmitterAt(0xa0, &mPos);
            if (mJumpKind == SLEDGE_BROS_JUMP_KIND_ANIMATION_JUMP) {
                mCaptureTimer = SLEDGE_BROS_CAPTURE_FRAMES;
                SetCurrentFunc(&gLandingAnimationFuncEntry);
                StartShakeOnMatchingSlots(3, mContainingRectId);
                StartSoundId(SE_EMY_BATTAN_FALLDOWN, &mPos);
                CaptureSlot(GetCurrentSlotObject()->mOwnerSlot);
            } else {
                mJumpKind = SLEDGE_BROS_JUMP_KIND_NONE;
                SetCurrentFunc(&gBackAndForthFuncEntry);
            }
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SledgeBros::AdvanceLandingAnimation() {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep++;
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mFirstTimer == 0) {
            mFirstTimer = SLEDGE_BROS_FIRST_TIMER_RELOAD;
        }
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gBackAndForthFuncEntry);
            if (mModel.mAnimationIndex != 0) {
                mModel.StartAnimation(0, 0, 0x1000, 0);
            }
            mJumpKind = SLEDGE_BROS_JUMP_KIND_NONE;
        }
        AdvanceRotationToFacing();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SledgeBros::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_HIMAN_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_HIMAN_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *hammerModelFileData = FindSlotFileData(FILE_ENEMY_M_HAMMER_NSBMD);
    return mProjectileModel.InitModelRenderObject(hammerModelFileData, 0, 0) != 0;
}

s32 SledgeBros::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mProjectileScale.x = 0x1000;
    mProjectileScale.y = 0x1000;
    mProjectileScale.z = 0x1000;
    mTileBoundsRecord.mFlags = 1;
    mTileBoundsRecord.mFirst = -0x8000;
    mTileBoundsRecord.mSecond = 0x8000;
    mTileBoundsRecord.mThird = 0;
    mMainTileContact.SetBoundsFromObject(this, (TileBoundsRecord *) &mTileBoundsRecord, NULL, NULL, NULL);
    mCollider.SetupCollider(this, &gMainColliderParams, 0);
    mSecondCollider.SetupCollider(this, &gSecondColliderParams, 0);
    mCollider.AddToColliderList();
    mSecondCollider.AddToColliderList();
    mColliderOffsetX = 0;
    mColliderOffsetY = 0;
    mColliderHalfWidth = 0x6000;
    mColliderHalfHeight = 0x4000;
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x1e000;
    mCenterOffset.z = 0;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x14000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = -0x1000;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mTargetVelocity.x = 0x2000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mVerticalAcceleration = -0x300;
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mCycleIndex = 0;
    mFirstTimer = ((AdvanceRandomAndSetCaller() >> 16) & 0x3f) + 0x50;
    mProjectileRotation.mAngleX = 0;
    mProjectileRotation.mAngleY = 0;
    mProjectileRotation.mAngleZ = 0;
    mUnk_66c.mAngleY = 0;
    mUnk_66c.mAngleZ = 0;
    mUnk_688 = 0;
    mIsThrowing = 0;
    mIsRotatingToFacing = 0;
    mCapturedSlots[0] = -1;
    mCapturedSlots[1] = -1;
    mCaptureTimer = 0;
    mProjectileHoldTimer = 0;
    mThrowStep = SLEDGE_BROS_THROW_STEP_NONE;
    mJumpKind = SLEDGE_BROS_JUMP_KIND_NONE;
    mIsActionPending = 0;
    mScoreKind = 1;
    mModel.StartAnimation(0, 0, 0x1000, 0);
    SetCurrentFunc(&gBackAndForthFuncEntry);
    return TRUE;
}

BOOL SledgeBros::AdvanceNormalState() {
    mColliderOffsetX = mColliderNodePos.x - mPos.x;
    mColliderOffsetY = mColliderNodePos.y - mPos.y;
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    if (mIsThrowing == 0) {
        u8 previousFacing = mFacing;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        if (previousFacing != mFacing) {
            mIsRotatingToFacing = 1;
        }
    }
    AdvanceCurrentFuncOrDefault();
    if (mCapturedSlots[0] == -1 && mCapturedSlots[1] == -1) {
        RequestEndIfOutOfBounds(0);
    }
    return TRUE;
}

void SledgeBros::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(5, &mColliderNodePos);
    if (mFacing != FACING_RIGHT) {
        mModel.TryGetNodePosition(4, &mThrowNodePos);
    } else {
        mModel.TryGetNodePosition(2, &mThrowNodePos);
    }
    if (mProjectileHoldTimer == 0) {
        return;
    }
    mProjectilePos.x = mThrowNodePos.x;
    mProjectilePos.y = mThrowNodePos.y;
    mProjectilePos.z = mThrowNodePos.z;
    Rotation rotation = mProjectileRotation;
    WriteTranslationMatrix(&gScratchMatrix, mProjectilePos.x, mProjectilePos.y, mProjectilePos.z);
    ConcatRotationMatrixY(&gScratchMatrix, rotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, rotation.mAngleX);
    ConcatRotationMatrixZ(&gScratchMatrix, rotation.mAngleZ);
    mProjectileModel.mDrawMatrix = gScratchMatrix;
    mProjectileModel.DrawWithScale(&mProjectileScale);
}

s32 SledgeBros::Release() {
    if (mCaptureTimer != 0) {
        ClearCapturedSlots();
    }
    mSecondCollider.RemoveFromColliderList();
    return TRUE;
}
