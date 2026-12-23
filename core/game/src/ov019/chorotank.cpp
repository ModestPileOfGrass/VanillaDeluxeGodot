#include "coop.h"  // PORT: coop
#include "ov019/chorotank.h"
#include "fixed12.h"
#include "main/save_blocks.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "main/smoothed_value.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "itcm/tile_contact_itcm.h"
#include "main/sub_screen_animation.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/collider.h"
#include "ov000/tile_contact_find.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/sub_screen.h"
#include "ov010/slot_player_value_tables.h"
#include "ov019/common.h"
#include "ov042/killer.h"
#include "ov042/killer_cannon.h"
#include "main/model_render.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov042/obj_rot_cannon.h"
#include "ov042/bombhei.h"
#include "registers.h"
#include "matrix_3x3_basic_3.h"
#include "matrix_4x3_basic_2.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"

#define CHOROTANK_FOG_STATE_NONE 0
#define CHOROTANK_FOG_STATE_PULSE_RAISE 1
#define CHOROTANK_FOG_STATE_PULSE_LOWER 2
#define CHOROTANK_FOG_STATE_RAISE_TO_FULL 3
#define CHOROTANK_FOG_STATE_HOLD_AFTER_FULL 4

#define CHOROTANK_FOG_PULSE_RAISE_FRAMES 6
#define CHOROTANK_FOG_PULSE_LOWER_FRAMES 4
#define CHOROTANK_FOG_START_FRAMES 0x60
#define CHOROTANK_DEFEAT_HOLD_FRAMES 0x50
#define CHOROTANK_HURT_FRAMES 0x28

enum {
    HANDLER_ADVANCE_CHOROPU_JUMP_LAND,
    HANDLER_ADVANCE_ATTACK,
    HANDLER_ADVANCE_CHOROPU_DUCK_AFTER_CONTACT,
    HANDLER_ADVANCE_CHOROPU_BLOWN_OFF,
    HANDLER_ADVANCE_CHOROPU_AIM,
    HANDLER_ADVANCE_UNTIL_FLAG,
    HANDLER_ADVANCE_CHOROPU_DEFEAT_FALL,
    HANDLER_ADVANCE_INTRO_DRIVE,
    HANDLER_ADVANCE_CHOROPU_READY,
    HANDLER_ADVANCE_DEFEAT_FOG,
    HANDLER_ADVANCE_CHOROPU_JUMP_RISE,
    HANDLER_ADVANCE_ATTACK2,
    HANDLER_ADVANCE_CHOROPU_READY2,
    HANDLER_ADVANCE_CHOROPU_DUCK_AFTER_CONTACT2,
    HANDLER_ADVANCE_CHOROPU_AIM2,
};

enum {
    HANDLER_ADVANCE_BODY_ACTIVATE,
    HANDLER_ADVANCE_BODY_READY,
    HANDLER_ADVANCE_BODY_FLIP_SIDE,
    HANDLER_ADVANCE_BODY_FIRE,
    HANDLER_ADVANCE_BODY_SWEEP_FIRE,
    HANDLER_ADVANCE_BODY_REQUEST_NEXT,
};

static inline BOOL IsValueEqual(s32 firstValue, s32 secondValue) {
    if (firstValue == secondValue) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsCurrentFuncEqualForChoropu(ChorotankVoidNoArgFn *firstFunc, ChorotankVoidNoArgFn *secondFunc) {
    return *firstFunc == *secondFunc;
}

static inline BOOL IsCurrentFuncEqualForChoropuReady(ChorotankVoidNoArgFn *firstFunc,
                                                     ChorotankVoidNoArgFn *secondFunc) {
    return *firstFunc == *secondFunc;
}

static inline BOOL IsCurrentFuncEqualForTires(ChorotankVoidNoArgFn *firstFunc, ChorotankVoidNoArgFn *secondFunc) {
    return *firstFunc == *secondFunc;
}

static inline BOOL func_ov019_02135ff4_inline(s32 firstValue, s32 secondValue) {
    if (firstValue == secondValue) {
        return TRUE;
    }
    return FALSE;
}

static inline s32 ComputeAbsoluteInt(s32 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

Process *CreateChorotank() {
    return new Chorotank();
}

ScrollLimitTracker::ScrollLimitTracker() {}

void ScrollLimitTracker::Reset(ReactiveObject *owner, s32 targetOffsetX, s32 speedX, s32 maxSpeed, s32 speedPerCall,
                               s8 limitIndex) {
    if (owner == NULL) {
        return;
    }
    mOwner = owner;
    mLimitIndex = limitIndex;
    mLimitX = gViewLeft[limitIndex];
    mTargetX = targetOffsetX + owner->mPos.x;
    mTargetOffsetX = targetOffsetX;
    mSpeedX = speedX;
    mMaxSpeed = maxSpeed;
    mSpeedPerCall = speedPerCall;
    mReachedTarget = 0;
    gTileMapView->StoreScrollLimit((s16) (mLimitX >> 12), SCROLL_LIMIT_KIND_LEFT);
    gTileMapView->StoreScrollLimit((s16) ((mLimitX + gViewWidth[limitIndex]) >> 12), SCROLL_LIMIT_KIND_RIGHT);
}

void ScrollLimitTracker::SetTargetOffsetX(s32 targetOffsetX) {
    mTargetOffsetX = targetOffsetX;
    mTargetX = targetOffsetX + mOwner->mPos.x;
    mReachedTarget = 0;
}

void ScrollLimitTracker::SetMaxSpeedAndSpeedPerCall(s32 maxSpeed, s32 speedPerCall) {
    mMaxSpeed = maxSpeed;
    mSpeedPerCall = speedPerCall;
}

void ScrollLimitTracker::Halt() {
    mFrozen = 1;
    mSpeedX = 0;
}

void ScrollLimitTracker::Resume() {
    mFrozen = 0;
}

void ScrollLimitTracker::UpdateSpeed() {
    if (mTargetX > mLimitX) {
        if (mMaxSpeed < 0) {
            mMaxSpeed = -mMaxSpeed;
        }
    } else if (mTargetX < mLimitX) {
        if (mMaxSpeed > 0) {
            mMaxSpeed = -mMaxSpeed;
        }
    }
    if (mSpeedX < mMaxSpeed) {
        mSpeedX += mSpeedPerCall;
        if (mSpeedX > mMaxSpeed) {
            mSpeedX = mMaxSpeed;
        }
    } else if (mSpeedX > mMaxSpeed) {
        mSpeedX -= mSpeedPerCall;
        if (mSpeedX < mMaxSpeed) {
            mSpeedX = mMaxSpeed;
        }
    }
}

BOOL ScrollLimitTracker::Update() {
    if (mOwner == NULL) {
        return FALSE;
    }
    if (mFrozen != 0) {
        return mReachedTarget;
    }
    mTargetX = mTargetOffsetX + mOwner->mPos.x;
    if (mReachedTarget == 0) {
        s32 speedMagnitude = mSpeedX;
        s32 targetX = mTargetX;
        s32 limitX = mLimitX;
        s32 distanceToTarget = targetX - limitX;
        if (distanceToTarget < 0) {
            distanceToTarget = -distanceToTarget;
        }
        if (speedMagnitude < 0) {
            speedMagnitude = -speedMagnitude;
        }
        if (distanceToTarget < speedMagnitude) {
            mLimitX = targetX;
            mSpeedX = 0;
            mReachedTarget = 1;
        } else {
            UpdateSpeed();
        }
    }
    mLimitX += mSpeedX + mOwner->mVelocity.x;
    gTileMapView->StoreScrollLimit((s16) (mLimitX >> 12), SCROLL_LIMIT_KIND_LEFT);
    gTileMapView->StoreScrollLimit((s16) ((mLimitX + gViewWidth[mLimitIndex]) >> 12), SCROLL_LIMIT_KIND_RIGHT);
    return mReachedTarget;
}

Chorotank::Chorotank() {}

Chorotank::~Chorotank() {}

void Chorotank::SetCurrentFunc(ChorotankVoidNoArgFn newFunc) {
    if (mCurrentFunc == newFunc) {
        return;
    }
    if (mCurrentFunc != 0) {
        mCurrentFuncStep = -1;
        (this->*mCurrentFunc)();
    }
    mPrevFunc = mCurrentFunc;
    mCurrentFunc = newFunc;
    mCurrentFuncStep = 0;
    (this->*mCurrentFunc)();
}

void Chorotank::SetBodyState(s32 bodyIndex, s32 newState) {
    if (newState == mBodyStates[bodyIndex]) {
        return;
    }
    mBodyStateSteps[bodyIndex] = -1;
    (this->*gChorotankBodyStateFuncs[mBodyStates[bodyIndex]])(bodyIndex);
    mBodyStates[bodyIndex] = newState;
    mBodyStateSteps[bodyIndex] = 0;
    (this->*gChorotankBodyStateFuncs[mBodyStates[bodyIndex]])(bodyIndex);
}

void Chorotank::SetChoropuCurrentFunc(ChorotankVoidNoArgFn newFunc) {
    if (mChoropuCurrentFunc == newFunc) {
        return;
    }
    if (mChoropuCurrentFunc != 0) {
        mChoropuCurrentFuncStep = -1;
        (this->*mChoropuCurrentFunc)();
    }
    mChoropuPrevFunc = mChoropuCurrentFunc;
    mChoropuCurrentFunc = newFunc;
    mChoropuCurrentFuncStep = 0;
    (this->*mChoropuCurrentFunc)();
}

void Chorotank::AdvanceCurrentFunc() {
    (this->*mCurrentFunc)();
}

void Chorotank::AdvanceUntilFlag() {
    if (mCurrentFuncStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        if (IsNodeKindWorldFlagSet() != 0) {
            mIntroStartTimer = 0x1c;
        } else {
            mIntroStartTimer = 0;
        }
        mCurrentFuncStep++;
        mVisible = 0;
    } else if (mCurrentFuncStep == -1) {
        mVisible = 1;
    } else {
        if ((gFlags & ((u64) 1 << (mFirstFlagHandle - 1))) == 0) {
            return;
        }
        if (mIntroStartTimer != 0) {
            if (mIntroStartTimer == 0x1c && IsNodeKindWorldFlagSet() != 0) {
                StartSeqRememberingId(BGM_BOSS);
            }
            mIntroStartTimer--;
        } else {
            SetCurrentFunc(&Chorotank::AdvanceIntroDrive);
        }
    }
}

const s32 gChorotankScoreIndices[4] = {0x4, 0x5, 0x6, 0x6};
void Chorotank::AdvanceIntroDrive() {
    SlotPlayer *slotPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    if (mCurrentFuncStep == 0) {
        mSpeedPerCall = 0x10;
        mVelocity.x = 0x2000;
        mTargetVelocity.x = 0x2000;
        s32 scrollTargetOffsetX;
        if (func_ov019_02135ff4_inline(slotPlayer->mPower, 0)) {
            scrollTargetOffsetX = -0x34000;
        } else if (func_ov019_02135ff4_inline(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_TINY)) {
            scrollTargetOffsetX = -0x36000;
        } else if (func_ov019_02135ff4_inline(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            scrollTargetOffsetX = -0x24000;
        } else {
            scrollTargetOffsetX = -0x34000;
        }
        mScrollLimitTracker.Reset(this, scrollTargetOffsetX, -0x2000, 0x2000, 0x10, 0);
        mRotation.mAngleX = 0;
        mIntroTimer = 0x70;
        gIsChorotankIntroActive = 1;
        mBodyRotations[0].mAngleX = 0;
        mIntroStep = 0;
        StartSoundId(SE_AMB_CHORO_MOVE, &mPos);
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep == -1) {
        mSpeedPerCall = 0;
    } else {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        mTireCollider.RefreshBounds();
        for (s32 i = 0; i <= mLastBodyIndex; i++) {
            mBodyColliders[i].RefreshBounds();
            mShotColliders[i].RefreshBounds();
        }
        mMainTileContact.RefreshTopContactFlags(0);
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        if (mScrollLimitTracker.mReachedTarget != 0) {
            if (mIntroStep != 0) {
                SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_ATTACK));
            } else {
                Vector effectPosition;
                PlaneVector knockBack;
                StartDefaultActionWithGroundMove(slotPlayer);
                gCourseGateFlags &= ~1;
                gTimeRemainingGateFlags &= ~0x10;
                mScrollLimitTracker.Reset(this, gChorotankScrollOffsetsX[0], 0, 0x400, 0x10, 0);
                knockBack.mX = 0x4800;
                knockBack.mY = 0;
                StartKnockBackLightGrounded(slotPlayer, (s32) (&knockBack));
                mVelocity.x = 0;
                mTargetVelocity.x = 0x400;
                mVelocity.y = 0x3800;
                StartSoundId(SE_PLY_CLASH_2, &mPos);
                effectPosition.x = mPos.x + mShotNodeOffsets[0].x + mShotColliderHalfSizes[0].mX;
                effectPosition.y = mPos.y + mShotNodeOffsets[0].y;
                effectPosition.z = 0x200000;
                CreateSecondEmitterAt(0x13, effectPosition);
                CreateSecondEmitterAt(0x14, effectPosition);
                CreateSecondEmitterAt(0x15, effectPosition);
                if (func_ov019_02135ff4_inline(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                    StartShakeOnMatchingSlots(9, mContainingRectId);
                } else {
                    StartShakeOnMatchingSlots(2, mContainingRectId);
                }
                mIntroStep++;
            }
        }
        if (mIntroStep != 0) {
            ApproachTargetAngle(&mRotation.mAngleX, 0, 0xc0);
            mBodyRotations[0].mAngleX = mRotation.mAngleX;
        } else {
            s32 deltaX = slotPlayer->mPos.x - mPos.x;
            s32 distanceLimit =
                func_ov019_02135ff4_inline(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ? 0x58000 : 0x48000;
            if ((deltaX < 0 ? -deltaX : deltaX) >= distanceLimit) {
                return;
            }
            ApproachTargetAngle(&mRotation.mAngleX, 0x1000, 0x100);
            mBodyRotations[0].mAngleX = mRotation.mAngleX;
        }
    }
}

void Chorotank::AdvanceAttack() {
    if (mCurrentFuncStep == 0) {
        mPlayerOnTopTooLong = 0;
        mTargetVelocity.x = 0x400;
        mSpeedPerCall = 0x20;
        mScrollLimitTracker.SetMaxSpeedAndSpeedPerCall(0x400, 0x10);
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep == -1) {
        mSpeedPerCall = 0;
    } else {
        if (mFirstTimer == 0 && mSecondTimer == 0) {
            mFirstTimer = 0x60;
            mScrollLimitTracker.SetTargetOffsetX(gChorotankScrollOffsetsX[GetNearestHorizontalSignBit(this, &mPos)]);
        }
        if (mPlayerOnTop != 0) {
            if (mPlayerOnTopFrames < 0x5a) {
                mPlayerOnTopFrames++;
            } else {
                mPlayerOnTopTooLong = 1;
            }
        } else {
            mPlayerOnTopFrames = 0;
        }
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        mTireCollider.RefreshBounds();
        for (s32 i = 0; i <= mLastBodyIndex; i++) {
            mBodyColliders[i].RefreshBounds();
            mShotColliders[i].RefreshBounds();
        }
        mMainTileContact.RefreshTopContactFlags(0);
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        AdvanceBodyStates();
        if (mLastBodyIndex != 0) {
            if (mReadyBodyBits == gChorotankAllReadyBits[mLastBodyIndex]) {
                FindNearestSlotObject(&mPlayerOffsetX, NULL);
                if (mSecondTimer != 0 || ComputeAbsoluteInt(mPlayerOffsetX) < 0x48) {
                    mPlayerFar = 0;
                } else {
                    mPlayerFar = 1;
                }
                mAttackCounter++;
                if (mAttackCounter > 0x40) {
                    mAttackCounter = 0;
                    if (mPlayerFar != 0 && mFireNext != 0) {
                        mFireNext = 0;
                        for (s32 i = 0; i <= mLastBodyIndex; i++) {
                            mFireTimers[i] = (AdvanceRandomAndSetCaller() & 0x7fff) * 5 >> 15 << 5;
                            SetBodyState(i, CHOROTANK_BODY_STATE_FIRE);
                        }
                    } else {
                        mFireNext = 1;
                        for (s32 i = 0; i <= mLastBodyIndex; i++) {
                            if ((i == 1 && mSecondTimer == 0) ||
                                ((AdvanceRandomAndSetCaller() & 0x7fff) * 2 >> 15) != 0) {
                                SetBodyState(i, CHOROTANK_BODY_STATE_FLIP_SIDE);
                            }
                        }
                    }
                }
            }
        } else {
            if (mBodySides[0] == (u8) ((mPlayerOffsetX & 0x80000000) >> 31)) {
                mAttackCounter = 0x60;
            } else if (mAttackCounter != 0) {
                mAttackCounter--;
            }
            if (mReadyBodyBits == gChorotankAllReadyBits[mLastBodyIndex]) {
                FindNearestSlotObject(&mPlayerOffsetX, NULL);
                if (mSecondTimer != 0 || ComputeAbsoluteInt(mPlayerOffsetX) < 0x48) {
                    mPlayerFar = 0;
                } else {
                    mPlayerFar = 1;
                }
                if (mAttackCounter != 0) {
                    if (mPlayerFar != 0) {
                        mFireTimers[0] = 0x80;
                        SetBodyState(0, CHOROTANK_BODY_STATE_FIRE);
                    }
                } else {
                    SetBodyState(0, CHOROTANK_BODY_STATE_FLIP_SIDE);
                }
            }
        }
        if (ComputeAbsoluteInt(mPlayerOffsetX) > 0x30) {
            mSecondTimer = 0;
        }
        if (mPendingActivations != 0 || mPlayerOnTopTooLong != 0) {
            SetCurrentFunc(&Chorotank::AdvanceStopForSweep);
        }
    }
}

void Chorotank::AdvanceStopForSweep() {
    if (mCurrentFuncStep == 0) {
        mScrollLimitTracker.Halt();
        mTargetVelocity.x = 0;
        mStopTimer = 0x40;
        mSpeedPerCall = 0x20;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep == -1) {
        mSpeedPerCall = 0;
    } else {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        mTireCollider.RefreshBounds();
        for (s32 i = 0; i <= mLastBodyIndex; i++) {
            mBodyColliders[i].RefreshBounds();
            mShotColliders[i].RefreshBounds();
        }
        mMainTileContact.RefreshTopContactFlags(0);
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        AdvanceBodyStates();
        if (mReadyBodyBits != gChorotankAllReadyBits[mLastBodyIndex]) {
            return;
        }
        if (mStopTimer != 0) {
            mStopTimer--;
            return;
        }
        SetCurrentFunc(&Chorotank::AdvanceSweepAcross);
    }
}

const s32 gChorotankShotNodeOffsetsX[3] = {0x18000, 0x14000, 0x12000};
void Chorotank::AdvanceSweepAcross() {
    if (mCurrentFuncStep == 0) {
        mSweepTimer = 0xf0;
        mVelocity.x = gChorotankVelocityXBySide[GetNearestHorizontalSignBit(this, &mPos)];
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        mTireCollider.RefreshBounds();
        for (s32 i = 0; i <= mLastBodyIndex; i++) {
            mBodyColliders[i].RefreshBounds();
            mShotColliders[i].RefreshBounds();
        }
        mMainTileContact.RefreshTopContactFlags(0);
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        AdvanceBodyStates();
        s32 offsetFromViewCenterX = mPos.x - ComputeViewCenterX(0);
        if (mSweepTimer != 0) {
            mSweepTimer--;
        } else {
            s32 distanceFromViewCenterX = offsetFromViewCenterX < 0 ? -offsetFromViewCenterX : offsetFromViewCenterX;
            if (distanceFromViewCenterX < 0x20000) {
                SetCurrentFunc(&Chorotank::AdvanceStopSweep);
                return;
            }
        }
        if (offsetFromViewCenterX >= 0x30000) {
            mVelocity.x = gChorotankVelocityXBySide[1];
            return;
        }
        if (offsetFromViewCenterX <= -0x30000) {
            mVelocity.x = gChorotankVelocityXBySide[0];
        }
    }
}

ChorotankSideContactFn gChorotankShotSideContactFuncs[3] = {
    ResolveFirstShotColliderContact, ResolveSecondShotColliderContact, ResolveThirdShotColliderContact};
inline ChorotankVoidNoArgFn Chorotank::HandlerForGroup1(s32 use) {
    return use == HANDLER_ADVANCE_CHOROPU_AIM2                  ? &Chorotank::AdvanceChoropuAim
           : use == HANDLER_ADVANCE_CHOROPU_DUCK_AFTER_CONTACT2 ? &Chorotank::AdvanceChoropuDuckAfterContact
           : use == HANDLER_ADVANCE_CHOROPU_READY2              ? &Chorotank::AdvanceChoropuReady
           : use == HANDLER_ADVANCE_ATTACK2                     ? &Chorotank::AdvanceAttack
           : use == HANDLER_ADVANCE_CHOROPU_JUMP_RISE           ? &Chorotank::AdvanceChoropuJumpRise
           : use == HANDLER_ADVANCE_DEFEAT_FOG                  ? &Chorotank::AdvanceDefeatFog
           : use == HANDLER_ADVANCE_CHOROPU_READY               ? &Chorotank::AdvanceChoropuReady
           : use == HANDLER_ADVANCE_INTRO_DRIVE                 ? &Chorotank::AdvanceIntroDrive
           : use == HANDLER_ADVANCE_CHOROPU_DEFEAT_FALL         ? &Chorotank::AdvanceChoropuDefeatFall
           : use == HANDLER_ADVANCE_UNTIL_FLAG                  ? &Chorotank::AdvanceUntilFlag
           : use == HANDLER_ADVANCE_CHOROPU_AIM                 ? &Chorotank::AdvanceChoropuAim
           : use == HANDLER_ADVANCE_CHOROPU_BLOWN_OFF           ? &Chorotank::AdvanceChoropuBlownOff
           : use == HANDLER_ADVANCE_CHOROPU_DUCK_AFTER_CONTACT  ? &Chorotank::AdvanceChoropuDuckAfterContact
           : use == HANDLER_ADVANCE_CHOROPU_JUMP_LAND           ? &Chorotank::AdvanceChoropuJumpLand
                                                                : &Chorotank::AdvanceAttack;
}
const s32 gChorotankBodyAnimationIndices[3] = {0x2, 0x3, 0x4};
const u8 gChorotankAllReadyBits[4] = {0x1, 0x3, 0x7, 0x0};
const s32 gChorotankActivateAnimationIndices[3] = {0x2, 0x0, 0x1};
const ColliderParams gChorotankColliderParams = {0, 0x9000, 0x8000, 0x8000, 4,
                                                 0, 0x93,   0xffde, 0,      ResolveEnemyOrPlayerContact};
void Chorotank::AdvanceStopSweep() {
    if (mCurrentFuncStep == 0) {
        mTargetVelocity.x = 0;
        mSpeedPerCall = 0x80;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep == -1) {
        mSpeedPerCall = 0;
        mScrollLimitTracker.Resume();
    } else {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        mTireCollider.RefreshBounds();
        for (s32 i = 0; i <= mLastBodyIndex; i++) {
            mBodyColliders[i].RefreshBounds();
            mShotColliders[i].RefreshBounds();
        }
        mMainTileContact.RefreshTopContactFlags(0);
        DecayVelocityOnGround(0x300, 0x1000, 0x800);
        AdvanceBodyStates();
        if (mVelocity.x != 0) {
            return;
        }
        if (mReadyBodyBits != gChorotankAllReadyBits[mLastBodyIndex]) {
            return;
        }
        if (mPendingActivations != 0) {
            SetCurrentFunc(&Chorotank::AdvanceStopForSweep);
        } else {
            SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_ATTACK2));
        }
    }
}

const s32 gChorotankBodyColliderHalfSizes[4] = {0x10000, 0xd800, 0xc000, 0xd800};
const s32 gChorotankChoropuOffsetsY[3] = {0xe800, 0x26000, 0x3d800};
void Chorotank::AdvanceDefeatFog() {
    if (mCurrentFuncStep == 0) {
        mDefeatActive = 1;
        mDefeatFogRunning = 1;
        mDefeatEndTimer = CHOROTANK_DEFEAT_HOLD_FRAMES;
        mVelocity.x = 0;
        mFogStartTimer = CHOROTANK_FOG_START_FRAMES;
        StopSoundId(SE_EMY_CHORO_BOUSOU);
        StopSoundId(SE_AMB_CHORO_MOVE);
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep == -1) {
        mDefeatFogRunning = 0;
        mScrollLimitTracker.Halt();
        ClearSecondManagerPolygonAttrBits();
        mFogState = CHOROTANK_FOG_STATE_NONE;
    } else {
        mTireCollider.RefreshBounds();
        for (s32 i = 0; i <= mLastBodyIndex; i++) {
            mBodyColliders[i].RefreshBounds();
            mShotColliders[i].RefreshBounds();
        }
        if (mHurtTimer != 0) {
            return;
        }
        if (mFogState == CHOROTANK_FOG_STATE_NONE) {
            ResetFogTable();
        }
        if (mFogStartTimer != 0) {
            mFogStartTimer--;
            if (mFogStartTimer == 0) {
                mFogPulseStarted = 1;
                mFogPulseTimer = CHOROTANK_FOG_PULSE_RAISE_FRAMES;
                SetSecondManagerPolygonAttrBits(0x8000);
                StartSoundId(SE_EMY_BOSS_DEATH, &mPos);
            }
        } else if (mFogState == CHOROTANK_FOG_STATE_PULSE_RAISE) {
            mFogTableByte += 12;
            mFogPulseTimer--;
            if (mFogPulseTimer == 0) {
                mFogPulseTimer = CHOROTANK_FOG_PULSE_LOWER_FRAMES;
                mFogState = CHOROTANK_FOG_STATE_PULSE_LOWER;
            }
            u32 fogTableByte = mFogTableByte;
            u32 fogWord = fogTableByte << 24 | fogTableByte << 16 | fogTableByte << 8 | fogTableByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = fogWord;
            }
            G3X_SetFogTable(&mFogTable);
        } else if (mFogState == CHOROTANK_FOG_STATE_PULSE_LOWER) {
            mFogTableByte -= 12;
            mFogPulseTimer--;
            if (mFogPulseTimer == 0) {
                mFogPulseTimer = CHOROTANK_FOG_PULSE_RAISE_FRAMES;
                mFogState = CHOROTANK_FOG_STATE_PULSE_RAISE;
                mFogPulseCount++;
                if (mFogPulseCount == 2) {
                    mFogState = CHOROTANK_FOG_STATE_RAISE_TO_FULL;
                }
            }
            u32 fogTableByte = mFogTableByte;
            u32 fogWord = fogTableByte << 24 | fogTableByte << 16 | fogTableByte << 8 | fogTableByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = fogWord;
            }
            G3X_SetFogTable(&mFogTable);
        } else if (mFogState == CHOROTANK_FOG_STATE_RAISE_TO_FULL) {
            if (mFogTableByte < 0xff) {
                if (mFogTableByte >= 0xf8) {
                    mFogTableByte = 0xff;
                    mFogState = CHOROTANK_FOG_STATE_HOLD_AFTER_FULL;
                } else {
                    mFogTableByte += 8;
                }
                u32 fogTableByte = mFogTableByte;
                u32 fogWord = fogTableByte << 24 | fogTableByte << 16 | fogTableByte << 8 | fogTableByte;
                for (s32 i = 0; i < 8; i++) {
                    mFogTable[i] = fogWord;
                }
                G3X_SetFogTable(&mFogTable);
            }
        } else {
            if (mDefeatEndTimer != 0) {
                mDefeatEndTimer--;
            } else {
                SetCurrentFunc(&Chorotank::AdvanceDefeatFinish);
            }
        }
        if (mFogPulseStarted != 0) {
            Vector emitterPosition(mPos);
            emitterPosition.y += gChorotankBodyOffsetsY[mLastBodyIndex];
            mFirstDefeatEmitterEntry = KeepOrCreateSecondEmitterEntry(mFirstDefeatEmitterEntry, 6, emitterPosition,
                                                                      NULL, NULL, NULL, GetEmitterKeeper());
            mSecondDefeatEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondDefeatEmitterEntry, 7, emitterPosition,
                                                                       NULL, NULL, NULL, GetEmitterKeeper());
        }
    }
}

const s32 gChorotankChoropuFacingOffsetX[2] = {0x0, 0x400};
const s32 gChorotankSmallShotVelocityX[2] = {0xe00, -0xe00};
ChorotankSideContactFn gChorotankBodySideContactFuncs[3] = {ResolveFirstBodyContact, ResolveSecondBodyContact,
                                                            ResolveThirdBodyContact};
const s32 gChorotankChoropuVelocitiesY[3] = {0x3200, 0x4600, 0x5600};
const s32 gChorotankFallVelocitiesX[3] = {0x2000, 0xc00, -0x1800};
const s32 gChorotankVelocityXBySide[2] = {0x1800, -0x1800};
const s32 gChorotankChoropuVelocityX[2] = {0x3000, -0x3000};
const s32 gChorotankGiantFallVelocitiesX[3] = {0x1400, 0x2000, 0x2800};
void Chorotank::AdvanceDefeatFinish() {
    if (mCurrentFuncStep == 0) {
        SlotPlayer *slotPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
        Vector offsetPosition(mPos);
        offsetPosition.y += gChorotankBodyOffsetsY[mLastBodyIndex];
        CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 1, &offsetPosition, NULL, NULL, NULL);
        slotPlayer->mStompChainCount = 0;
        gSharedSlotIndex = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(0x3c);
        mIsExecuteHoldSkipped = 1;
        CreateSecondEmitterAt(0, offsetPosition);
        CreateSecondEmitterAt(1, offsetPosition);
        CreateSecondEmitterAt(2, offsetPosition);
        CreateSecondEmitterAt(3, offsetPosition);
        CreateSecondEmitterAt(4, offsetPosition);
        CreateSecondEmitterAt(5, offsetPosition);
        CreateSecondEmitterAt(0x10, offsetPosition);
        CreateSecondEmitterAt(0x11, offsetPosition);
        CreateSecondEmitterAt(0x12, offsetPosition);
        for (s32 i = 0; i < 3; i++) {
            SetBodyState(i, CHOROTANK_BODY_STATE_FALL_AWAY);
        }
        mTireCollider.RemoveFromList();
        mTirePos.x = mPos.x;
        mTirePos.y = mPos.y;
        mTirePos.z = mPos.z;
        mTireVelocity.x = -0x800;
        mTireVelocity.y = 0x1800;
        mTireVelocity.z = 0;
        StartShakeOnMatchingSlots(9, mContainingRectId);
        StartSoundId(SE_EMY_CHORO_DOWN, &offsetPosition);
        AddGaugeValueClamped(slotPlayer->mOwnerSlot, 10);
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        AdvanceBodyStates();
        if (mDefeated == 0x1f) {
            RequestEndAndAdjustEntry(1);
        }
    }
}

BOOL LoadChorotankFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TIRE_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BODY_1_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BODY_2_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BODY_3_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CHOROTANK_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CHOROPU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_CHOROPU_NSBCA, 0);
    LoadKoopaKeyNsbmd();
    LoadKillerNsbmd();
    LoadBombheiFiles();
    return TRUE;
}

BOOL Chorotank::TryCreateModelsOrLocateTexture() {
    if (mTireModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_TIRE_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (mBodyModels[0].TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_BODY_1_NSBMD),
                                          FindSlotFileData(FILE_ENEMY_CHOROTANK_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mBodyModels[1].TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_BODY_2_NSBMD),
                                          FindSlotFileData(FILE_ENEMY_CHOROTANK_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mBodyModels[2].TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_BODY_3_NSBMD),
                                          FindSlotFileData(FILE_ENEMY_CHOROTANK_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    return mChoropuModel.TryInitModelAndAnm(FindSlotFileData(FILE_ENEMY_CHOROPU_NSBMD),
                                            FindSlotFileData(FILE_ENEMY_CHOROPU_NSBCA), 0, 0, 0) != 0;
}

s32 Chorotank::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xe0, gProcessHeap) == 0) {
        return 0;
    }
    mIntroTimer = 0;
    mDamage = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = FACING_RIGHT;
    mAlwaysInView = 1;
    mCarriedBombheiId = 0;
    mVerticalAcceleration = -0x500;
    mRotation.mAngleY = gChorotankFacingAngleY[mFacing];
    mLastBodyIndex = 0;
    mCreationPosY = mPos.y;
    mTireOffsetAngle = 0;
    mDriveSoundOn = 0;
    mTireOffsets[0] = gChorotankTireOffsets[0];
    mTireOffsets[1] = gChorotankTireOffsets[1];
    mTireOffsets[2] = gChorotankTireOffsets[2];
    mTireModel.SetRenderObjectCallback(WriteTireNodeOffsetsAndRotations, NULL, 6, 2);
    mTireModel.mRenderObject.mPtrUser = this;
    mBodySides[0] = 0;
    mBodyRotations[0].mAngleX = 0;
    mBodyRotations[0].mAngleY = gChorotankFacingAngleY[0];
    mBodyRotations[0].mAngleZ = 0;
    mBodyStates[0] = 0;
    mBodyStateSteps[0] = 0;
    (this->*gChorotankBodyStateFuncs[mBodyStates[0]])(0);
    mBodyStates[1] = CHOROTANK_BODY_STATE_UNTIL_ACTIVATED;
    mBodyStateSteps[1] = 0;
    (this->*gChorotankBodyStateFuncs[mBodyStates[1]])(1);
    mBodyStates[2] = CHOROTANK_BODY_STATE_UNTIL_ACTIVATED;
    mBodyStateSteps[2] = 0;
    (this->*gChorotankBodyStateFuncs[mBodyStates[2]])(2);
    mChoropuPos.x = mPos.x;
    mChoropuPos.y = mPos.y;
    mChoropuPos.z = mPos.z;
    mChoropuFacing = 0;
    mChoropuGravity = -0x300;
    mChoropuMinVelocity.y = -0x4000;
    mStompReachIndex = 2;
    mChoropuRotation.mAngleX = 0;
    mChoropuRotation.mAngleY = gChorotankChoropuAngleY[0];
    mChoropuRotation.mAngleZ = 0;
    mChoropuCurrentFunc = 0;
    SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_READY));
    mMainTileContact.SetBoundsFromObject(this, &gChorotankTileBounds, NULL, NULL, NULL);
    mTireHalfSize.mX = 0x12000;
    mTireHalfSize.mY = 0x6000;
    mTireBounds.mLeft = mTirePos.x - mTireHalfSize.mX;
    mTireBounds.mTop = mTirePos.y + mTireHalfSize.mY;
    mTireBounds.mRight = mTirePos.x + mTireHalfSize.mX;
    mTireBounds.mBottom = mTirePos.y - mTireHalfSize.mY;
    mTireBounds.mTopContactFunc = NULL;
    mTireBounds.mUndersideContactFunc = NULL;
    mTireBounds.mSideContactFunc = (BoundsContactFn) ResolveTireContact;
    mTireCollider.InitFromRecord(this, &mTireBounds, 0, 0, &mScale);
    mTireCollider.AddToList();
    mBodyColliderHalfSizes[0].mX = 0x12000;
    mBodyColliderHalfSizes[0].mY = 0x10000;
    mBodyColliderBounds[0].mLeft = mBodyPos[0].x - mBodyColliderHalfSizes[0].mX;
    mBodyColliderBounds[0].mTop = mBodyPos[0].y + mBodyColliderHalfSizes[0].mY;
    mBodyColliderBounds[0].mRight = mBodyPos[0].x + mBodyColliderHalfSizes[0].mX;
    mBodyColliderBounds[0].mBottom = mBodyPos[0].y - mBodyColliderHalfSizes[0].mY;
    mBodyColliderBounds[0].mTopContactFunc = ResolveBodyTopContact;
    mBodyColliderBounds[0].mUndersideContactFunc = (BoundsContactFn) ExplodeBombheiOnContact;
    mBodyColliderBounds[0].mSideContactFunc = (BoundsContactFn) ResolveFirstBodyContact;
    mBodyColliders[0].InitFromRecord(this, &mBodyColliderBounds[0], 0, 0, &mScale);
    mBodyColliders[0].AddToList();
    mShotColliderHalfSizes[0].mX = 0x10000;
    mShotColliderHalfSizes[0].mY = 0x10000;
    mShotColliderBounds[0].mLeft = mShotNodeOffsets[0].x - mShotColliderHalfSizes[0].mX;
    mShotColliderBounds[0].mTop = mShotNodeOffsets[0].y + mShotColliderHalfSizes[0].mY;
    mShotColliderBounds[0].mRight = mShotNodeOffsets[0].x + mShotColliderHalfSizes[0].mX;
    mShotColliderBounds[0].mBottom = mShotNodeOffsets[0].y - mShotColliderHalfSizes[0].mY;
    mShotColliderBounds[0].mTopContactFunc = ResolveBodyTopContact;
    mShotColliderBounds[0].mUndersideContactFunc = (BoundsContactFn) ExplodeBombheiOnContact;
    mShotColliderBounds[0].mSideContactFunc = (BoundsContactFn) ResolveFirstShotColliderContact;
    mShotColliders[0].InitFromRecord(this, &mShotColliderBounds[0], 0, 0, &mScale);
    mShotColliders[0].AddToList();
    mRightwardEmitterEntries[0] = 0;
    mRightwardEmitterEntries[1] = 0;
    mRightwardEmitterEntries[2] = 0;
    mRightwardEmitterEntries[3] = 0;
    mLeftwardEmitterEntries[0] = 0;
    mLeftwardEmitterEntries[1] = 0;
    mLeftwardEmitterEntries[2] = 0;
    mLeftwardEmitterEntries[3] = 0;
    for (s32 i = 0; i < 3; i++) {
        mFirstRightShotEmitterEntries[i] = 0;
        mSecondRightShotEmitterEntries[i] = 0;
        mRightTrailEmitterEntries[i] = 0;
        mFirstLeftShotEmitterEntries[i] = 0;
        mSecondLeftShotEmitterEntries[i] = 0;
        mLeftTrailEmitterEntries[i] = 0;
    }
    mPlayerOnTopFrames = 0;
    mDefeatedByGiant = 0;
    mFogState = CHOROTANK_FOG_STATE_NONE;
    mScoreKind = REACTIVE_OBJECT_SCORE_KIND_NO_SCORE;
    SetCurrentFunc(&Chorotank::AdvanceUntilFlag);
    mPendingReactions = 1;
    return 1;
}

const s32 gChorotankShotColliderHalfSizes[4] = {0xc000, 0xa000, 0xb000, 0xa000};
const s32 gChorotankFallSpinStepsX[3] = {0x1c0, -0x180, 0x200};
const TileBoundsRecord gChorotankTileBounds = {1, -0x18000, 0x17000, {0}};
const s32 gChorotankFallSpinStepsZ[3] = {0x380, -0x300, -0x400};
inline ChorotankIndexFn Chorotank::HandlerForGroup2(s32 use) {
    return use == HANDLER_ADVANCE_BODY_REQUEST_NEXT ? &Chorotank::AdvanceBodyRequestNext
           : use == HANDLER_ADVANCE_BODY_SWEEP_FIRE ? &Chorotank::AdvanceBodySweepFire
           : use == HANDLER_ADVANCE_BODY_FIRE       ? &Chorotank::AdvanceBodyFire
           : use == HANDLER_ADVANCE_BODY_FLIP_SIDE  ? &Chorotank::AdvanceBodyFlipSide
           : use == HANDLER_ADVANCE_BODY_ACTIVATE   ? &Chorotank::AdvanceBodyActivate
                                                    : &Chorotank::AdvanceBodyReady;
}
ProcessKindRecord gChorotankRecord = {{CreateChorotank, 0x2b, 0x39}, LoadChorotankFiles};
ChorotankIndexFn gChorotankBodyStateFuncs[8] = {
    Chorotank::HandlerForGroup2(HANDLER_ADVANCE_BODY_READY),
    &Chorotank::AdvanceBodyUntilActivated,
    Chorotank::HandlerForGroup2(HANDLER_ADVANCE_BODY_FLIP_SIDE),
    Chorotank::HandlerForGroup2(HANDLER_ADVANCE_BODY_FIRE),
    Chorotank::HandlerForGroup2(HANDLER_ADVANCE_BODY_SWEEP_FIRE),
    Chorotank::HandlerForGroup2(HANDLER_ADVANCE_BODY_REQUEST_NEXT),
    Chorotank::HandlerForGroup2(HANDLER_ADVANCE_BODY_ACTIVATE),
    &Chorotank::AdvanceBodyFallAway,
};
void Chorotank::UpdateTires() {
    if (mDefeatActive != 0) {
        if ((mDefeated & 0x10) != 0) {
            return;
        }
        if (mDefeatFogRunning != 0) {
            return;
        }
        mTireVelocity.y -= 0x300;
        mTirePos += mTireVelocity;
        mRotation.mAngleX -= 0x200;
        mRotation.mAngleZ += 0x400;
        s32 fallLimitY = -0x40000 - (gViewTop[0] + gViewHeight[0]);
        if (mTirePos.y < fallLimitY) {
            mTirePos.y = fallLimitY;
            mDefeated |= 0x10;
        }
        return;
    }
    if (mVelocity.x == 0) {
        if (mDriveSoundOn != 0) {
            mDriveSoundOn = 0;
            StopSoundId(SE_EMY_CHORO_BOUSOU);
            StopSoundId(SE_AMB_CHORO_MOVE);
        }
        return;
    }
    mTireOffsets[0].mY += MUL_FIXED12_ROUNDED(FX_SinIdx(mTireOffsetAngle), 0x800);
    mTireOffsets[1].mY += MUL_FIXED12_ROUNDED(FX_SinIdx((u16) (mTireOffsetAngle + 0x2000)), 0x800);
    mTireOffsets[2].mY += MUL_FIXED12_ROUNDED(FX_SinIdx((u16) (mTireOffsetAngle + 0x4000)), 0x800);
    mTireOffsetAngle -= 0x2000;
    mTireRotations[0].mAngleX += mVelocity.x >> 1;
    mTireRotations[1].mAngleX += mVelocity.x >> 1;
    mTireRotations[2].mAngleX += mVelocity.x >> 1;
    if (mDriveSoundOn == 0) {
        mDriveSoundOn = 1;
        ChorotankVoidNoArgFn sweepAcrossFunc = &Chorotank::AdvanceSweepAcross;
        if (IsCurrentFuncEqualForTires(&mCurrentFunc, &sweepAcrossFunc)) {
            StartSoundId(SE_EMY_CHORO_BOUSOU, &mPos);
        }
        StartSoundId(SE_AMB_CHORO_MOVE, &mPos);
    }
    if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
        return;
    }
    if (mVelocity.x > 0) {
        mRightwardEmitterEntries[0] =
            KeepOrCreateSecondEmitterEntry(mRightwardEmitterEntries[0], 0xc, mPos, NULL, NULL, NULL, NULL);
        mRightwardEmitterEntries[1] =
            KeepOrCreateSecondEmitterEntry(mRightwardEmitterEntries[1], 0xd, mPos, NULL, NULL, NULL, NULL);
        mRightwardEmitterEntries[2] =
            KeepOrCreateSecondEmitterEntry(mRightwardEmitterEntries[2], 0xe, mPos, NULL, NULL, NULL, NULL);
        mRightwardEmitterEntries[3] =
            KeepOrCreateSecondEmitterEntry(mRightwardEmitterEntries[3], 0xf, mPos, NULL, &mCreationPosY, NULL, NULL);
    } else {
        mLeftwardEmitterEntries[0] =
            KeepOrCreateSecondEmitterEntry(mLeftwardEmitterEntries[0], 8, mPos, NULL, NULL, NULL, NULL);
        mLeftwardEmitterEntries[1] =
            KeepOrCreateSecondEmitterEntry(mLeftwardEmitterEntries[1], 9, mPos, NULL, NULL, NULL, NULL);
        mLeftwardEmitterEntries[2] =
            KeepOrCreateSecondEmitterEntry(mLeftwardEmitterEntries[2], 10, mPos, NULL, NULL, NULL, NULL);
        mLeftwardEmitterEntries[3] =
            KeepOrCreateSecondEmitterEntry(mLeftwardEmitterEntries[3], 11, mPos, NULL, &mCreationPosY, NULL, NULL);
    }
}

void Chorotank::AdvanceBodyReady(s32 bodyIndex) {
    if (mBodyStateSteps[bodyIndex] == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankBodyAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        mReadyBodyBits |= (u8) (1 << bodyIndex);
        mBodyStateSteps[bodyIndex]++;
    } else if (mBodyStateSteps[bodyIndex] == -1) {
        mReadyBodyBits &= (u8) ~(1 << bodyIndex);
    } else if (mPendingActivations != 0 || mPlayerOnTopTooLong != 0) {
        ChorotankVoidNoArgFn sweepAcrossFunc = &Chorotank::AdvanceSweepAcross;
        if (IsCurrentFuncEqualForTires(&mCurrentFunc, &sweepAcrossFunc)) {
            SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_SWEEP_FIRE);
        }
    }
}

const s32 gChorotankMoveSpeedBySide[2] = {0x2000, -0x2000};
const s32 gChorotankFireAnimationIndices[3] = {0x5, 0x6, 0x7};
const s16 gChorotankChoropuAngleY[2] = {0x800, -0x800};
const s16 gChorotankAngleSpeedsBySide[3][2] = {{0x280, -0x280}, {0x200, -0x200}, {0x180, -0x180}};
const s32 gChorotankFallVelocitiesY[3] = {0x4000, 0x8000, 0x5000};
void Chorotank::AdvanceBodyUntilActivated(s32 bodyIndex) {
    if (mBodyStateSteps[bodyIndex] == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankActivateAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        mBodyStateSteps[bodyIndex]++;
    } else if (mBodyStateSteps[bodyIndex] != -1) {
        if (mActivateNextBody != 0) {
            mActivateNextBody = 0;
            mLastBodyIndex++;
            if (bodyIndex == mLastBodyIndex) {
                SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_ACTIVATE);
            }
        }
    }
}

void Chorotank::AdvanceBodyFlipSide(s32 bodyIndex) {
    if (mBodyStateSteps[bodyIndex] == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankBodyAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        mBodySides[bodyIndex] ^= 1;
        StartSoundId(SE_OBJ_CHORO_HOUDAI_TURN, &mPos);
        mBodyStateSteps[bodyIndex]++;
    } else if (mBodyStateSteps[bodyIndex] != -1) {
        mBodyRotations[bodyIndex].mAngleY +=
            gChorotankBodyYawStepsBySide[mLastBodyIndex + bodyIndex][mBodySides[bodyIndex]];
        u8 bodySide = mBodySides[bodyIndex];
        if ((bodySide != 0 && mBodyRotations[bodyIndex].mAngleY < gChorotankFacingAngleY[bodySide]) ||
            (bodySide == 0 && mBodyRotations[bodyIndex].mAngleY > gChorotankFacingAngleY[bodySide])) {
            mBodyRotations[bodyIndex].mAngleY = gChorotankFacingAngleY[bodySide];
            SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_READY);
        }
    }
}

void Chorotank::CreateBodyShotEmitters(s32 bodyIndex) {
    Vector emitterPosition;
    {
        Vector vectorSum = ComputeVectorSum(mPos, mBodyPos[bodyIndex]);
        emitterPosition = vectorSum;
    }
    emitterPosition.z += 0x5000;
    if ((mBodyRotations[bodyIndex].mAngleY & 0x8000) != 0) {
        emitterPosition.x -= gChorotankBodyEmitterOffsetsX[bodyIndex] << 12;
        CreateSecondEmitterAt(0x16, emitterPosition);
        CreateSecondEmitterAt(0x19, emitterPosition);
    } else {
        emitterPosition.x += gChorotankBodyEmitterOffsetsX[bodyIndex] << 12;
        CreateSecondEmitterAt(0x1b, emitterPosition);
        CreateSecondEmitterAt(0x1e, emitterPosition);
    }
}

void Chorotank::KeepBodyShotEmitters(s32 bodyIndex) {
    Vector emitterPosition;
    if (mShotEmitterTimers[bodyIndex] != 0) {
        mShotEmitterTimers[bodyIndex]--;
        {
            Vector vectorSum = ComputeVectorSum(mPos, mBodyPos[bodyIndex]);
            emitterPosition = vectorSum;
        }
        emitterPosition.z += 0x5000;
        if ((mBodyRotations[bodyIndex].mAngleY & 0x8000) != 0) {
            emitterPosition.x -= gChorotankBodyEmitterOffsetsX[bodyIndex] << 12;
            mFirstLeftShotEmitterEntries[bodyIndex] = KeepOrCreateSecondEmitterEntry(
                mFirstLeftShotEmitterEntries[bodyIndex], 0x17, emitterPosition, NULL, NULL, NULL, NULL);
            mSecondLeftShotEmitterEntries[bodyIndex] = KeepOrCreateSecondEmitterEntry(
                mSecondLeftShotEmitterEntries[bodyIndex], 0x18, emitterPosition, NULL, NULL, NULL, NULL);
        } else {
            emitterPosition.x += gChorotankBodyEmitterOffsetsX[bodyIndex] << 12;
            mFirstRightShotEmitterEntries[bodyIndex] = KeepOrCreateSecondEmitterEntry(
                mFirstRightShotEmitterEntries[bodyIndex], 0x1c, emitterPosition, NULL, NULL, NULL, NULL);
            mSecondRightShotEmitterEntries[bodyIndex] = KeepOrCreateSecondEmitterEntry(
                mSecondRightShotEmitterEntries[bodyIndex], 0x1d, emitterPosition, NULL, NULL, NULL, NULL);
        }
    }
}

void Chorotank::KeepBodyTrailEmitters(s32 bodyIndex) {
    Vector emitterPosition;
    if (mTrailEmitterTimers[bodyIndex] != 0) {
        mTrailEmitterTimers[bodyIndex]--;
        {
            Vector vectorSum = ComputeVectorSum(mPos, mBodyPos[bodyIndex]);
            emitterPosition = vectorSum;
        }
        emitterPosition.z += 0x5000;
        if ((mBodyRotations[bodyIndex].mAngleY & 0x8000) != 0) {
            emitterPosition.x -= gChorotankBodyEmitterOffsetsX[bodyIndex] << 12;
            mLeftTrailEmitterEntries[bodyIndex] = KeepOrCreateSecondEmitterEntry(
                mLeftTrailEmitterEntries[bodyIndex], 0x1a, emitterPosition, NULL, NULL, NULL, NULL);
        } else {
            emitterPosition.x += gChorotankBodyEmitterOffsetsX[bodyIndex] << 12;
            mRightTrailEmitterEntries[bodyIndex] = KeepOrCreateSecondEmitterEntry(
                mRightTrailEmitterEntries[bodyIndex], 0x1f, emitterPosition, NULL, NULL, NULL, NULL);
        }
    }
}

void Chorotank::AdvanceBodyFire(s32 bodyIndex) {
    Vector shotPosition;
    if (mBodyStateSteps[bodyIndex] == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankFireAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        mShotEmitterTimers[bodyIndex] = 0;
        mTrailEmitterTimers[bodyIndex] = 0;
        mBodyStateSteps[bodyIndex]++;
    } else if (mBodyStateSteps[bodyIndex] != -1) {
        u8 *fireTimer = &mFireTimers[bodyIndex];
        if (*fireTimer != 0) {
            (*fireTimer)--;
            if (mPendingActivations != 0 || mPlayerOnTopTooLong != 0) {
                SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_READY);
            }
            return;
        } else {
            mBodyModels[bodyIndex].mFrameIndexCounter.AdvanceFrame();
            if (gChorotankFireAnimationIndices[bodyIndex] == mBodyModels[bodyIndex].mAnimationIndex) {
                if (mBodyModels[bodyIndex].mFrameIndexCounter.IsAtEnd() != 0) {
                    mBodyModels[bodyIndex].StartAnimation(gChorotankBodyAnimationIndices[bodyIndex], 0x40000000, 0x800,
                                                          0);
                    mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
                    shotPosition.x =
                        mPos.x + mShotNodeOffsets[bodyIndex].x + gSignByDirection[mBodySides[bodyIndex]] * 0xd000;
                    shotPosition.y = mPos.y + mShotNodeOffsets[bodyIndex].y;
                    shotPosition.z = 0;
                    StartSoundId(SE_EMY_CHORO_SHOT, &shotPosition);
                }
            } else {
                if (mBodyModels[bodyIndex].mFrameIndexCounter.IsAtEnd() != 0) {
                    SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_READY);
                } else {
                    if (mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition == 0x7000) {
                        shotPosition.x = mPos.x + mShotNodeOffsets[bodyIndex].x +
                                         gSignByDirection[(s64) mBodySides[bodyIndex]] * 0xd000;
                        shotPosition.y = mPos.y + mShotNodeOffsets[bodyIndex].y;
                        shotPosition.z = 0;
                        WorldObject *smallShot =
                            TryCreateSmallShotBelowCount(&shotPosition, mBodySides[bodyIndex] << 4 | 0x10000001, 0);
                        smallShot->mVelocity.x = gChorotankSmallShotVelocityX[mBodySides[bodyIndex]];
                        StartShakeOnMatchingSlots(4, mContainingRectId);
                        CreateBodyShotEmitters(bodyIndex);
                        mShotEmitterTimers[bodyIndex] = 6;
                        mTrailEmitterTimers[bodyIndex] = 0x41;
                        StartShakeOnMatchingSlots(4, mContainingRectId);
                    }
                    KeepBodyShotEmitters(bodyIndex);
                }
            }
        }
    }
}

void Chorotank::AdvanceBodySweepFire(s32 bodyIndex) {
    Vector position;
    if (mBodyStateSteps[bodyIndex] == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankBodyAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        mShotEmitterTimers[bodyIndex] = 0;
        mBodyAngleSpeeds[bodyIndex] = gChorotankAngleSpeedsBySide[bodyIndex][mBodySides[bodyIndex]];
        mBodyColliders[bodyIndex].mOptionFlags = BOUNDS_OPTION_FLAG_NO_ATTACHED_X_SHIFT;
        mSweepShotTimers[bodyIndex] = 0;
        mSweepShotTimer = 0;
        mBodyStateSteps[bodyIndex]++;
    } else if (mBodyStateSteps[bodyIndex] == -1) {
        mBodyColliders[bodyIndex].mOptionFlags = 0;
    } else {
        mBodyRotations[bodyIndex].mAngleY += mBodyAngleSpeeds[bodyIndex];
        if (mSweepTimer != 0) {
            if (mSweepShotTimer != 0) {
                mSweepShotTimer--;
            } else if (mSweepShotTimers[bodyIndex] != 0) {
                mSweepShotTimers[bodyIndex]--;
            } else {
                s16 angleY = mBodyRotations[bodyIndex].mAngleY;
                if (gChorotankFacingAngleY[1] - 0x280 < angleY && angleY < gChorotankFacingAngleY[1] + 0x280) {
                    position.x = mPos.x + mShotNodeOffsets[bodyIndex].x - 0xd000;
                    position.z = 0;
                    position.y = mPos.y + mShotNodeOffsets[bodyIndex].y;
                    WorldObject *smallShot = TryCreateSmallShotBelowCount(&position, 0x20000011, 0);
                    smallShot->mVelocity.x = -0x2800;
                    mSweepShotTimers[bodyIndex] = 6;
                    CreateBodyShotEmitters(bodyIndex);
                    mShotEmitterTimers[bodyIndex] = 6;
                    StartShakeOnMatchingSlots(4, mContainingRectId);
                    mSweepShotTimer = 0x10;
                } else if (gChorotankFacingAngleY[0] - 0x280 < angleY && angleY < gChorotankFacingAngleY[0] + 0x280) {
                    position.x = mPos.x + mShotNodeOffsets[bodyIndex].x + 0xd000;
                    position.z = 0;
                    position.y = mPos.y + mShotNodeOffsets[bodyIndex].y;
                    WorldObject *smallShot = TryCreateSmallShotBelowCount(&position, 0x20000001, 0);
                    smallShot->mVelocity.x = 0x2000;
                    mSweepShotTimers[bodyIndex] = 6;
                    CreateBodyShotEmitters(bodyIndex);
                    mShotEmitterTimers[bodyIndex] = 6;
                    StartShakeOnMatchingSlots(4, mContainingRectId);
                    mSweepShotTimer = 0x10;
                }
            }
            KeepBodyShotEmitters(bodyIndex);
        } else {
            u8 angleSpeedSign = (mBodyAngleSpeeds[bodyIndex] & 0x8000) >> 15;
            mBodyAngleSpeeds[bodyIndex] += gChorotankAngleSpeedSteps[bodyIndex][angleSpeedSign];
            s16 bodyAngleSpeed = mBodyAngleSpeeds[bodyIndex];
            if ((bodyAngleSpeed > 0 && bodyAngleSpeed < gChorotankAngleSpeedLimits[angleSpeedSign]) ||
                (bodyAngleSpeed < 0 && bodyAngleSpeed > gChorotankAngleSpeedLimits[angleSpeedSign])) {
                mBodyAngleSpeeds[bodyIndex] = gChorotankAngleSpeedLimits[angleSpeedSign];
            }
            s32 angleOffsetFromFacing =
                mBodyRotations[bodyIndex].mAngleY - gChorotankFacingAngleY[mBodySides[bodyIndex]];
            if (angleOffsetFromFacing < 0) {
                angleOffsetFromFacing = -angleOffsetFromFacing;
            }
            if (angleOffsetFromFacing <= 0x280) {
                mBodyRotations[bodyIndex].mAngleY = gChorotankFacingAngleY[mBodySides[bodyIndex]];
                if (mPlayerOnTopTooLong != 0) {
                    mBodyActivating = 0;
                    SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_READY);
                } else {
                    SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_REQUEST_NEXT);
                }
            }
        }
    }
}

void Chorotank::AdvanceBodyRequestNext(s32 bodyIndex) {
    s8 *bodyStateStep = &mBodyStateSteps[bodyIndex];
    if (*bodyStateStep == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankBodyAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        if (mLastBodyIndex < 2) {
            mActivateNextBody = 1;
        }
        (*bodyStateStep)++;
    } else if (*bodyStateStep != -1) {
        if (mBodyActivating == 0) {
            SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_READY);
        }
    }
}

void Chorotank::AdvanceBodyActivate(s32 bodyIndex) {
    s8 *bodyStateStep = &mBodyStateSteps[bodyIndex];
    s16 facingAngleY;
    if (*bodyStateStep == 0) {
        mBodyModels[bodyIndex].StartAnimation(gChorotankActivateAnimationIndices[bodyIndex], 0x40000000, 0x800, 0);
        mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition = 0;
        mBodySides[bodyIndex] = mBodySides[bodyIndex - 1] ^ 1;
        facingAngleY = gChorotankFacingAngleY[mBodySides[bodyIndex]];
        mBodyRotations[bodyIndex].mAngleX = 0;
        mBodyRotations[bodyIndex].mAngleY = facingAngleY;
        mBodyRotations[bodyIndex].mAngleZ = 0;
        mBodyActivating = 1;
        mBodyColliderHalfSizes[bodyIndex].mX = gChorotankBodyColliderHalfSizes[(bodyIndex - 1) * 2];
        mBodyColliderHalfSizes[bodyIndex].mY = gChorotankBodyColliderHalfSizes[(bodyIndex - 1) * 2 + 1];
        mBodyColliderBounds[bodyIndex].mLeft = mBodyPos[bodyIndex].x - mBodyColliderHalfSizes[bodyIndex].mX;
        mBodyColliderBounds[bodyIndex].mTop = mBodyPos[bodyIndex].y + mBodyColliderHalfSizes[bodyIndex].mY;
        mBodyColliderBounds[bodyIndex].mRight = mBodyPos[bodyIndex].x + mBodyColliderHalfSizes[bodyIndex].mX;
        mBodyColliderBounds[bodyIndex].mBottom = mBodyPos[bodyIndex].y - mBodyColliderHalfSizes[bodyIndex].mY;
        mBodyColliderBounds[bodyIndex].mTopContactFunc = ResolveBodyTopContact;
        mBodyColliderBounds[bodyIndex].mUndersideContactFunc = (BoundsContactFn) ExplodeBombheiOnContact;
        mBodyColliderBounds[bodyIndex].mSideContactFunc = (BoundsContactFn) gChorotankBodySideContactFuncs[bodyIndex];
        mBodyColliders[bodyIndex].InitFromRecord(this, &mBodyColliderBounds[bodyIndex], 0, 0, &mScale);
        mBodyColliders[bodyIndex].AddToList();
        mShotColliderHalfSizes[bodyIndex].mX = gChorotankShotColliderHalfSizes[(bodyIndex - 1) * 2];
        mShotColliderHalfSizes[bodyIndex].mY = gChorotankShotColliderHalfSizes[(bodyIndex - 1) * 2 + 1];
        mShotColliderBounds[bodyIndex].mLeft = mShotNodeOffsets[bodyIndex].x - mShotColliderHalfSizes[bodyIndex].mX;
        mShotColliderBounds[bodyIndex].mTop = mShotNodeOffsets[bodyIndex].y + mShotColliderHalfSizes[bodyIndex].mY;
        mShotColliderBounds[bodyIndex].mRight = mShotNodeOffsets[bodyIndex].x + mShotColliderHalfSizes[bodyIndex].mX;
        mShotColliderBounds[bodyIndex].mBottom = mShotNodeOffsets[bodyIndex].y - mShotColliderHalfSizes[bodyIndex].mY;
        mShotColliderBounds[bodyIndex].mTopContactFunc = ResolveBodyTopContact;
        mShotColliderBounds[bodyIndex].mUndersideContactFunc = (BoundsContactFn) ExplodeBombheiOnContact;
        mShotColliderBounds[bodyIndex].mSideContactFunc = (BoundsContactFn) gChorotankShotSideContactFuncs[bodyIndex];
        mShotColliders[bodyIndex].InitFromRecord(this, &mShotColliderBounds[bodyIndex], 0, 0, &mScale);
        mShotColliders[bodyIndex].AddToList();
        (*bodyStateStep)++;
    } else if (*bodyStateStep == -1) {
        mBodyActivating = 0;
        mPendingActivations--;
    } else {
        FrameCounter *frameIndexCounter = &mBodyModels[bodyIndex].mFrameIndexCounter;
        frameIndexCounter->AdvanceFrame();
        if (mBodyModels[bodyIndex].mFrameIndexCounter.IsAtEnd() != 0) {
            SetBodyState(bodyIndex, CHOROTANK_BODY_STATE_READY);
            return;
        }
        if (mBodyModels[bodyIndex].mFrameIndexCounter.mFramePosition == 0x5000) {
            StartShakeOnMatchingSlots(2, mContainingRectId);
            StartSoundId(SE_OBJ_CHORO_HOUDAI_GROW, &mPos);
        }
    }
}

void Chorotank::AdvanceBodyFallAway(s32 bodyIndex) {
    if (mBodyStateSteps[bodyIndex] == 0) {
        if (mDefeatedByGiant != 0) {
            mBodyVelocities[bodyIndex].x = gSignByDirection[mContactSide] * gChorotankGiantFallVelocitiesX[bodyIndex];
            mBodyVelocities[bodyIndex].y = gChorotankGiantFallVelocitiesY[bodyIndex];
        } else {
            mBodyVelocities[bodyIndex].x = gChorotankFallVelocitiesX[bodyIndex];
            mBodyVelocities[bodyIndex].y = gChorotankFallVelocitiesY[bodyIndex];
        }
        mBodyVelocities[bodyIndex].z = 0;
        mBodyColliders[bodyIndex].RemoveFromList();
        mShotColliders[bodyIndex].RemoveFromList();
        mBodyPos[bodyIndex].x = mPos.x;
        mBodyPos[bodyIndex].y = mPos.y;
        mBodyPos[bodyIndex].z = mPos.z;
        mBodyPos[bodyIndex].y += gChorotankBodyOffsetsY[bodyIndex];
        mBodyStateSteps[bodyIndex]++;
    } else if (mBodyStateSteps[bodyIndex] != -1) {
        if ((mDefeated & (1 << bodyIndex)) == 0) {
            mBodyVelocities[bodyIndex].y -= 0x300;
            mBodyPos[bodyIndex] += mBodyVelocities[bodyIndex];
            mBodyRotations[bodyIndex].mAngleX += gChorotankFallSpinStepsX[bodyIndex];
            mBodyRotations[bodyIndex].mAngleZ += gChorotankFallSpinStepsZ[bodyIndex];
            s32 fallLimitY = -0x40000 - (gViewTop[0] + gViewHeight[0]);
            if (mBodyPos[bodyIndex].y < fallLimitY) {
                mBodyPos[bodyIndex].y = fallLimitY;
                mDefeated |= 1 << bodyIndex;
            }
        }
    }
}

void Chorotank::AdvanceBodyStates() {
    for (s32 i = 0; i < 3; i++) {
        (this->*gChorotankBodyStateFuncs[mBodyStates[i]])(i);
        KeepBodyTrailEmitters(i);
    }
}

void Chorotank::UpdateChoropuFallSpeed() {
    s32 newVelocityY = mChoropuVelocity.y + mChoropuGravity;
    if (newVelocityY < mChoropuMinVelocity.y) {
        newVelocityY = mChoropuMinVelocity.y;
    }
    mChoropuVelocity.y = newVelocityY;
}

void Chorotank::AdvanceChoropuReady() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(5, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        if (mCarriedBombheiId != 0) {
            Bombhei *carriedBombhei = (Bombhei *) FindObjectById(mCarriedBombheiId);
            if (carriedBombhei != NULL) {
                carriedBombhei->mIsCarried = 0;
                carriedBombhei->ResetStateValueAndStartExplode();
                mCarriedBombheiId = 0;
            }
        }
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        mChoropuFacing = GetNearestHorizontalSignBit(this, &mPos);
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y - 0xa000;
        mChoropuPos.z += mBodyPos[0].z;
        ApproachTargetAngle(&mChoropuRotation.mAngleY, gChorotankChoropuAngleY[mChoropuFacing], 0x100);
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
            ChorotankVoidNoArgFn untilFlagFunc = HandlerForGroup1(HANDLER_ADVANCE_UNTIL_FLAG);
            if (!IsCurrentFuncEqualForChoropuReady(&mCurrentFunc, &untilFlagFunc)) {
                ChorotankVoidNoArgFn introDriveFunc = HandlerForGroup1(HANDLER_ADVANCE_INTRO_DRIVE);
                if (!IsCurrentFuncEqualForChoropuReady(&mCurrentFunc, &introDriveFunc) && mSecondTimer == 0 &&
                    mPendingActivations == 0 && mPlayerOnTopTooLong == 0) {
                    SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuJumpStart);
                    return;
                }
            }
            mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        }
    }
}

const s32 gChorotankGiantFallVelocitiesY[3] = {0x5000, 0x5000, 0x5000};
void Chorotank::AdvanceChoropuJumpStart() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(0, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        ApproachTargetAngle(&mChoropuRotation.mAngleY, gFacingAngleY[mChoropuFacing], 0x100);
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y - 0xa000;
        mChoropuPos.z += mBodyPos[0].z;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.mFramePosition > 0xa000) {
            SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_JUMP_RISE));
        }
    }
}

void Chorotank::AdvanceChoropuJumpRise() {
    if (mChoropuCurrentFuncStep == 0) {
        mCollider.SetupCollider(this, &gChorotankColliderParams, 0);
        mCollider.AddToColliderList();
        mChoropuVelocity.y = gChorotankChoropuVelocitiesY[mLastBodyIndex];
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        ApproachTargetAngle(&mChoropuRotation.mAngleY, gFacingAngleY[mChoropuFacing], 0x100);
        mChoropuPos.x = mPos.x + mBodyPos[0].x;
        mChoropuPos.z = mPos.z + mBodyPos[0].z;
        UpdateChoropuFallSpeed();
        mChoropuPos.y = mChoropuPos.y + mChoropuVelocity.y;
        if (mChoropuVelocity.y < 0) {
            s32 lowestY = mPos.y + mBodyPos[0].y + gChorotankChoropuOffsetsY[mLastBodyIndex];
            if (mChoropuPos.y <= lowestY) {
                mChoropuPos.y = lowestY;
                mChoropuVelocity.y = 0;
                if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_JUMP_LAND));
                }
            }
        }
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
    }
}

void Chorotank::AdvanceChoropuJumpLand() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(1, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        ApproachTargetAngle(&mChoropuRotation.mAngleY, gFacingAngleY[mChoropuFacing], 0x100);
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y + gChorotankChoropuOffsetsY[mLastBodyIndex];
        mChoropuPos.z += mBodyPos[0].z;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
            if (mSecondTimer != 0) {
                SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_DUCK_AFTER_CONTACT2));
            } else {
                mBombThrowTimer = 0;
                SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_AIM));
            }
        }
    }
}

void Chorotank::AdvanceChoropuAim() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(4, 0, 0x800, 0);
        mChoropuFacingTimer = 0;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        if (mChoropuFacingTimer != 0) {
            mChoropuFacingTimer--;
        } else {
            u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
            if (ApproachTargetAngle(&mChoropuRotation.mAngleY, gFacingAngleY[nearestHorizontalSignBit], 0x800) != 0) {
                mChoropuFacing = nearestHorizontalSignBit;
                mChoropuFacingTimer = 0x60;
            }
        }
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y + gChorotankChoropuOffsetsY[mLastBodyIndex];
        mChoropuPos.z += mBodyPos[0].z;
        if (mSecondTimer != 0) {
            SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuDuckAfterContact);
            return;
        }
        if (mBombThrowTimer != 0) {
            mBombThrowTimer--;
        } else if (mChoropuRotation.mAngleY == gFacingAngleY[mChoropuFacing] &&
                   CountByRegisteredId(this, PROCESS_KIND_BOMBHEI) < 4) {
            SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuThrowBomb);
            return;
        }
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
    }
}

const s32 gChorotankScrollOffsetsX[2] = {-0x60000, -0xa0000};
const s16 gChorotankAngleSpeedLimits[2] = {0x200, -0x200};
void Chorotank::ThrowBombhei(Bombhei *bombhei) {
    ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    PlaneVector throwVelocity;
    u32 randomMultiplier = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5 >> 15) + 5;
    s32 signedMultiplier = randomMultiplier * gSignByDirection[mChoropuFacing];
    throwVelocity.mX = signedMultiplier * 0x500 + gChorotankChoropuFacingOffsetX[mChoropuFacing];
    throwVelocity.mY = 0x3800;
    bombhei->mFacing = mChoropuFacing;
    bombhei->mRotation.mAngleY = mChoropuRotation.mAngleY;
    s32 throwSpeedY = throwVelocity.mY;
    s32 throwSpeedX = throwVelocity.mX;
    bombhei->mVelocity.x = throwSpeedX;
    bombhei->mVelocity.y = throwSpeedY;
    bombhei->mVelocity.z = 0;
}

void Chorotank::AdvanceChoropuThrowBomb() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(6, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        if (mCarriedBombheiId == 0) {
            Bombhei *newBombhei = CreateBombheiByKind(&mPos, 0);
            if (newBombhei != NULL) {
                newBombhei->mCarrierObjectId = mId;
                newBombhei->mIsCarried = 1;
                newBombhei->mFacing = mChoropuFacing;
                newBombhei->mRotation.mAngleY = mChoropuRotation.mAngleY;
                newBombhei->mFuseTimer = gChorotankFuseTimers[((AdvanceRandomAndSetCaller() & 0x7fff) << 2) >> 15];
                mCarriedBombheiId = newBombhei->mId;
            }
        }
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y + gChorotankChoropuOffsetsY[mLastBodyIndex];
        mChoropuPos.z += mBodyPos[0].z;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
            if (mSecondTimer != 0) {
                SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_DUCK_AFTER_CONTACT));
            } else {
                mBombThrowTimer = 0x1a0;
                SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_AIM2));
            }
        } else if (mChoropuModel.mFrameIndexCounter.mFramePosition == 0x18000 && mCarriedBombheiId != 0) {
            Bombhei *carriedBombhei = (Bombhei *) FindObjectById(mCarriedBombheiId);
            if (carriedBombhei != NULL) {
                carriedBombhei->mIsCarried = 0;
                ThrowBombhei(carriedBombhei);
                StartSoundId(SE_EMY_CHORO_THROW, &mChoropuPos);
            }
            mCarriedBombheiId = 0;
        }
    }
}

void Chorotank::AdvanceChoropuDuckAfterContact() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mChoropuVelocity.y = 0;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        ApproachTargetAngle(&mChoropuRotation.mAngleY, gChorotankChoropuAngleY[mChoropuFacing], 0x100);
        mChoropuPos.x = mPos.x + mBodyPos[0].x;
        mChoropuPos.z = mPos.z + mBodyPos[0].z;
        UpdateChoropuFallSpeed();
        mChoropuPos.y = mChoropuPos.y + mChoropuVelocity.y;
        s32 lowestY = mPos.y + mBodyPos[0].y - 0xa000;
        if (mChoropuPos.y <= lowestY) {
            mChoropuPos.y = lowestY;
            mChoropuVelocity.y = 0;
            if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuHideAfterContact);
                return;
            }
        }
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
    }
}

void Chorotank::AdvanceChoropuHideAfterContact() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(3, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mCollider.RemoveFromColliderList();
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        ApproachTargetAngle(&mChoropuRotation.mAngleY, gChorotankChoropuAngleY[mChoropuFacing], 0x100);
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y - 0xa000;
        mChoropuPos.z += mBodyPos[0].z;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_READY2));
        }
    }
}

void Chorotank::AdvanceChoropuHurtNewLevel() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(7, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mHurtTimer = CHOROTANK_HURT_FRAMES;
        mPendingActivations = (mDamage >> 12) - mLastBodyIndex;
        mCollider.RemoveFromColliderList();
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        mChoropuPos.x = mPos.x + mBodyPos[0].x;
        mChoropuPos.z = mPos.z + mBodyPos[0].z;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuDuckAfterHurt);
        }
    }
}

const Vec3 gChorotankNodeOffset = {0, 0, -0x3000};
void Chorotank::AdvanceChoropuHurtSameLevel() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(7, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mHurtTimer = CHOROTANK_HURT_FRAMES;
        mCollider.mParams.mSecondCategoryMask = 0;
        mChoropuVelocity.y = 0x2000;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep == -1) {
        mCollider.mParams.mSecondCategoryMask = 0xffde;
    } else {
        mChoropuPos.x = mPos.x + mBodyPos[0].x;
        mChoropuPos.z = mPos.z + mBodyPos[0].z;
        UpdateChoropuFallSpeed();
        mChoropuPos.y = mChoropuPos.y + mChoropuVelocity.y;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        s32 lowestY = mPos.y + mBodyPos[0].y + gChorotankChoropuOffsetsY[mLastBodyIndex];
        if (mChoropuPos.y <= lowestY) {
            mChoropuPos.y = lowestY;
            mChoropuVelocity.y = 0;
            if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
                if (mSecondTimer != 0) {
                    SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuDuckAfterHurt);
                } else {
                    SetChoropuCurrentFunc(mChoropuPrevFunc);
                }
            }
        }
    }
}

const s32 gChorotankBodyEmitterOffsetsX[3] = {0x28, 0x22, 0x1f};
void Chorotank::AdvanceChoropuBlownOff() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuVelocity.x = gChorotankChoropuVelocityX[mContactSide];
        mChoropuVelocity.y = 0x5000;
        mChoropuVelocity.z = 0;
        mCollider.RemoveFromColliderList();
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1 && (mDefeated & 8) == 0) {
        UpdateChoropuFallSpeed();
        mChoropuPos += mChoropuVelocity;
        s32 fallLimitY = -0x40000 - (gViewTop[0] + gViewHeight[0]);
        if (mChoropuPos.y < fallLimitY) {
            mChoropuPos.y = fallLimitY;
            mChoropuVelocity.y = 0;
            mDefeated |= 8;
        }
    }
}

void Chorotank::AdvanceChoropuDuckAfterHurt() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mChoropuVelocity.y = 0;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        mChoropuPos.x = mPos.x + mBodyPos[0].x;
        mChoropuPos.z = mPos.z + mBodyPos[0].z;
        UpdateChoropuFallSpeed();
        mChoropuPos.y = mChoropuPos.y + mChoropuVelocity.y;
        s32 lowestY = mPos.y + mBodyPos[0].y - 0xa000;
        if (mChoropuPos.y <= lowestY) {
            mChoropuPos.y = lowestY;
            mChoropuVelocity.y = 0;
            if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuHideAfterHurt);
            }
        }
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
    }
}

void Chorotank::AdvanceChoropuHideAfterHurt() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(3, 0x40000000, 0x800, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        mChoropuPos.x = mPos.x;
        mChoropuPos.y = mPos.y;
        mChoropuPos.z = mPos.z;
        mChoropuPos.x += mBodyPos[0].x;
        mChoropuPos.y += mBodyPos[0].y - 0xa000;
        mChoropuPos.z += mBodyPos[0].z;
        mChoropuModel.mFrameIndexCounter.AdvanceFrame();
        if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuReady);
        }
    }
}

void Chorotank::AdvanceChoropuDefeatFall() {
    if (mChoropuCurrentFuncStep == 0) {
        mChoropuModel.StartAnimation(7, 0x40000000, 0x400, 0);
        mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
        mCollider.RemoveFromColliderList();
        mChoropuVelocity.x = 0;
        mChoropuVelocity.y = 0x3000;
        mChoropuVelocity.z = 0;
        mChoropuGravity = -0x200;
        mChoropuSpinSpeed = 0;
        mHurtTimer = CHOROTANK_HURT_FRAMES;
        mChoropuCurrentFuncStep++;
    } else if (mChoropuCurrentFuncStep != -1) {
        if (mChoropuModel.mAnimationIndex == 7) {
            mChoropuModel.mFrameIndexCounter.AdvanceFrame();
            ApproachTargetAngle(&mChoropuRotation.mAngleY, 0, 0x100);
            if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mChoropuModel.StartAnimation(8, 0x40000000, 0x800, 0);
                mChoropuModel.mFrameIndexCounter.mFramePosition = 0;
                mChoropuRotation.mAngleY = 0;
                mFirstTimer = 0x18;
            }
        } else if (mDefeatFogRunning == 0 && (mDefeated & 8) == 0) {
            UpdateChoropuFallSpeed();
            if (mChoropuVelocity.y < 0) {
                mChoropuPos.z = 0x1c0000;
            }
            mChoropuPos += mChoropuVelocity;
            s32 fallLimitY = -0x40000 - (gViewTop[0] + gViewHeight[0]);
            if (mChoropuPos.y < fallLimitY) {
                mChoropuPos.y = fallLimitY;
                mChoropuVelocity.y = 0;
                mDefeated |= 8;
            }
            mChoropuModel.mFrameIndexCounter.AdvanceFrame();
            if (mChoropuModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mChoropuSpinSpeed += 0x60;
                if (mChoropuSpinSpeed > 0x800) {
                    mChoropuSpinSpeed = 0x800;
                }
                mChoropuRotation.mAngleY += mChoropuSpinSpeed;
            }
        }
    }
}

void Chorotank::UpdateChoropu() {
    Vector aimPosition;
    if (mHurtTimer != 0) {
        mHurtTimer--;
    }
    (this->*mChoropuCurrentFunc)();
    ChorotankVoidNoArgFn untilFlagFunc = &Chorotank::AdvanceUntilFlag;
    if (!IsCurrentFuncEqualForChoropu(&mCurrentFunc, &untilFlagFunc)) {
        aimPosition.x = mChoropuPos.x;
        aimPosition.y = mChoropuPos.y;
        aimPosition.z = mChoropuPos.z;
        aimPosition.y += 0x6000;
        {
            Vector b(aimPosition);
            SetAimPosFromVector(&b);
        }
        SetAimRequested(1);
    }
    s32 offsetX = mChoropuPos.x - mPos.x;
    aimPosition.x = offsetX;
    s32 offsetY = mChoropuPos.y - mPos.y;
    aimPosition.y = offsetY;
    mCollider.mParams.mOffsetX = offsetX;
    mCollider.mParams.mOffsetY = offsetY;
}

const ChorotankTireOffset gChorotankTireOffsets[3] = {{0, -0x9000, 0xe000}, {0, -0x9000, 0}, {0, -0x9000, -0xe000}};
const s32 gChorotankBodyOffsetsY[3] = {0xd000, 0x25000, 0x3d000};
const s16 gChorotankFacingAngleY[2] = {0x4000, -0x4000};
const s16 gChorotankAngleSpeedSteps[3][2] = {{-0x6, 0x6}, {-0x5, 0x5}, {-0x4, 0x4}};
BOOL Chorotank::AdvanceNormalState() {
    mScrollLimitTracker.Update();
    if (mIntroTimer != 0) {
        SlotPlayer *slotPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
        slotPlayer->mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;
        mIntroTimer--;
        if (mIntroTimer == 0) {
            gIsChorotankIntroActive = 0;
        }
    }
    UpdateTires();
    AdvanceCurrentFunc();
    UpdateChoropu();
    mPlayerOnTop = 0;
    return TRUE;
}

void Chorotank::RefreshNodeOffset(s32 bodyIndex) {
    MtxFx43 nodeMatrix;
    mBodyModels[bodyIndex].TryGetNodeMatrix(0, &nodeMatrix);
    Vec3 nodeOffset;
    nodeOffset.x = gChorotankShotNodeOffsetsX[bodyIndex];
    nodeOffset.y = 0;
    nodeOffset.z = 0;
    MTX_MultVec43(&nodeOffset, &nodeMatrix, &mShotNodeOffsets[bodyIndex]);
    mShotNodeOffsets[bodyIndex] -= mPos;
}

void Chorotank::RefreshNodeOffsetPosition() {
    MtxFx43 nodeMatrix;
    mChoropuModel.TryGetNodeMatrix(5, &nodeMatrix);
    Vec3 chorotankNodeOffset = gChorotankNodeOffset;
    MTX_MultVec43(&chorotankNodeOffset, &nodeMatrix, &mNodeOffsetPos);
}

s32 Chorotank::DrawObject() {
    Vector position;
    Rotation rotation;
    s32 i;
    if (mDefeatActive != 0 && mDefeatFogRunning == 0) {
        position.x = mTirePos.x;
        position.y = mTirePos.y;
        position.z = mTirePos.z;
        position.z = 0x180000;
        rotation.mAngleX = mRotation.mAngleX;
        rotation.mAngleY = mRotation.mAngleY;
        rotation.mAngleZ = mRotation.mAngleZ;
        CallWrapPositionFunc(&position, &rotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
        ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
        mTireModel.mDrawMatrix = gScratchMatrix;
        if (mFogState != CHOROTANK_FOG_STATE_NONE) {
            NNS_G3dMdlSetMdlFogEnableFlagAll(mTireModel.mModelResource, 1);
            mTireModel.DrawWithScale(&mScale);
            NNS_G3dMdlSetMdlFogEnableFlagAll(mTireModel.mModelResource, 0);
        } else {
            mTireModel.DrawWithScale(&mScale);
        }
        for (i = 0; i <= mLastBodyIndex; i++) {
            position.x = mBodyPos[i].x;
            position.y = mBodyPos[i].y;
            position.z = mBodyPos[i].z;
            position.z = 0x180000;
            rotation.mAngleX = mBodyRotations[i].mAngleX;
            rotation.mAngleY = mBodyRotations[i].mAngleY;
            rotation.mAngleZ = mBodyRotations[i].mAngleZ;
            CallWrapPositionFunc(&position, &rotation, 1);
            WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
            ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
            mBodyModels[i].mDrawMatrix = gScratchMatrix;
            if (mFogState != CHOROTANK_FOG_STATE_NONE) {
                NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModels[i].mModelResource, 1);
                mBodyModels[i].DrawWithScale(&mScale);
                NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModels[i].mModelResource, 0);
            } else {
                mBodyModels[i].DrawWithScale(&mScale);
            }
        }
        position.x = mChoropuPos.x;
        position.y = mChoropuPos.y;
        position.z = mChoropuPos.z;
        rotation.mAngleX = mChoropuRotation.mAngleX;
        rotation.mAngleY = mChoropuRotation.mAngleY;
        rotation.mAngleZ = mChoropuRotation.mAngleZ;
        CallWrapPositionFunc(&position, &rotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
        ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
        mChoropuModel.mDrawMatrix = gScratchMatrix;
        if (mFogState != CHOROTANK_FOG_STATE_NONE) {
            NNS_G3dMdlSetMdlFogEnableFlagAll(mChoropuModel.mModelResource, 1);
            mChoropuModel.DrawWithScale(&mDrawScale);
            NNS_G3dMdlSetMdlFogEnableFlagAll(mChoropuModel.mModelResource, 0);
        } else {
            mChoropuModel.DrawWithScale(&mDrawScale);
        }
        RefreshNodeOffsetPosition();
        return 1;
    }
    position.x = mPos.x;
    position.y = mPos.y;
    position.z = mPos.z;
    rotation.mAngleX = mRotation.mAngleX;
    rotation.mAngleY = mRotation.mAngleY;
    rotation.mAngleZ = mRotation.mAngleZ;
    CallWrapPositionFunc(&position, &rotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
    ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
    mTireModel.mDrawMatrix = gScratchMatrix;
    if (mFogState != CHOROTANK_FOG_STATE_NONE) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mTireModel.mModelResource, 1);
        mTireModel.DrawWithScale(&mScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mTireModel.mModelResource, 0);
    } else {
        mTireModel.DrawWithScale(&mScale);
    }
    mTireModel.TryGetNodePosition(2, &mTirePos);
    mTirePos -= mPos;
    mTireBounds.mLeft = mTirePos.x - mTireHalfSize.mX;
    mTireBounds.mTop = mTirePos.y + mTireHalfSize.mY;
    mTireBounds.mRight = mTirePos.x + mTireHalfSize.mX;
    mTireBounds.mBottom = mTirePos.y - mTireHalfSize.mY;
    mTireCollider.SetBoundsFromRecord(&mTireBounds, &mScale);
    for (i = 0; i < 3; i++) {
        if (i <= mLastBodyIndex) {
            position.x = mPos.x;
            position.y = mPos.y;
            position.z = mPos.z;
            position.y += gChorotankBodyOffsetsY[i];
            rotation.mAngleX = mBodyRotations[i].mAngleX;
            rotation.mAngleY = mBodyRotations[i].mAngleY;
            rotation.mAngleZ = mBodyRotations[i].mAngleZ;
            CallWrapPositionFunc(&position, &rotation, 1);
            WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
            ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
            mBodyModels[i].mDrawMatrix = gScratchMatrix;
            if (mFogState != CHOROTANK_FOG_STATE_NONE) {
                NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModels[i].mModelResource, 1);
                mBodyModels[i].DrawWithScale(&mScale);
                NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModels[i].mModelResource, 0);
            } else {
                mBodyModels[i].DrawWithScale(&mScale);
            }
            mBodyModels[i].TryGetNodePosition(0, mBodyPos + i);
            mBodyPos[i] -= mPos;
            mBodyColliderBounds[i].mLeft = mBodyPos[i].x - mBodyColliderHalfSizes[i].mX;
            mBodyColliderBounds[i].mTop = mBodyPos[i].y + mBodyColliderHalfSizes[i].mY;
            mBodyColliderBounds[i].mRight = mBodyPos[i].x + mBodyColliderHalfSizes[i].mX;
            mBodyColliderBounds[i].mBottom = mBodyPos[i].y - mBodyColliderHalfSizes[i].mY;
            mBodyColliders[i].SetBoundsFromRecord(&mBodyColliderBounds[i], &mScale);
            if (mBodyStates[i] != CHOROTANK_BODY_STATE_ACTIVATE) {
                RefreshNodeOffset(i);
                s32 shotColliderY = (i != 0) ? mShotNodeOffsets[i].y : mShotNodeOffsets[i].y - 0x6000;
                mShotColliderBounds[i].mLeft = mShotNodeOffsets[i].x - mShotColliderHalfSizes[i].mX;
                mShotColliderBounds[i].mTop = shotColliderY + mShotColliderHalfSizes[i].mY;
                mShotColliderBounds[i].mRight = mShotNodeOffsets[i].x + mShotColliderHalfSizes[i].mX;
                mShotColliderBounds[i].mBottom = shotColliderY - mShotColliderHalfSizes[i].mY;
                mShotColliders[i].SetBoundsFromRecord(&mShotColliderBounds[i], &mScale);
            }
        }
    }
    RefreshDrawScale();
    position.x = mChoropuPos.x;
    position.y = mChoropuPos.y;
    position.z = mChoropuPos.z;
    rotation.mAngleX = mChoropuRotation.mAngleX;
    rotation.mAngleY = mChoropuRotation.mAngleY;
    rotation.mAngleZ = mChoropuRotation.mAngleZ;
    CallWrapPositionFunc(&position, &rotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
    ConcatRotationsYXZ(&gScratchMatrix, rotation.mAngleX, rotation.mAngleY, rotation.mAngleZ);
    mChoropuModel.mDrawMatrix = gScratchMatrix;
    if (mFogState != CHOROTANK_FOG_STATE_NONE || (mHurtTimer & 4) != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mChoropuModel.mModelResource, 1);
        mChoropuModel.DrawWithScale(&mDrawScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mChoropuModel.mModelResource, 0);
    } else {
        mChoropuModel.DrawWithScale(&mDrawScale);
    }
    RefreshNodeOffsetPosition();
    return 1;
}

void SetJointTranslation(NNSG3dJntAnmResult *jointResult, ChorotankTireOffset *tireOffset) {
    jointResult->mTrans.x = tireOffset->mX;
    jointResult->mTrans.y = tireOffset->mY;
    jointResult->mTrans.z = tireOffset->mZ;
}

void ConcatJointRotation(NNSG3dJntAnmResult *jointResult, Rotation *rotation) {
    jointResult->mFlag &= ~2;
    WriteRotationsYXZ(&gScratchMatrix, rotation->mAngleX, rotation->mAngleY, rotation->mAngleZ);
    MTX_Concat33(&jointResult->mRot, &gScratchMatrix.mAxes, &jointResult->mRot);
}

void WriteTireNodeOffsetsAndRotations(NNSG3dRS *nodeCallbackState) {
    NNSG3dJntAnmResult *jointAnimResult;
    s32 currentNodeDesc = (nodeCallbackState->mFlag & 0x10) ? (nodeCallbackState->mCurrentNodeDesc) : (-1);
    Chorotank *chorotank = (Chorotank *) nodeCallbackState->mRenderObj->mPtrUser;
    jointAnimResult = nodeCallbackState->mJntAnmResult;
    switch (currentNodeDesc) {
        case 1:
            SetJointTranslation(jointAnimResult, &chorotank->mTireOffsets[0]);
            ConcatJointRotation(jointAnimResult, &chorotank->mTireRotations[0]);
            break;

        case 2:
            SetJointTranslation(jointAnimResult, (ChorotankTireOffset *) chorotank->mTireOffsets + 1);
            ConcatJointRotation(jointAnimResult, (Rotation *) chorotank->mTireRotations + 1);
            break;

        case 3:
            SetJointTranslation(jointAnimResult, (ChorotankTireOffset *) chorotank->mTireOffsets + 2);
            ConcatJointRotation(jointAnimResult, (Rotation *) chorotank->mTireRotations + 2);
            break;
    }
}

void Chorotank::NotifyEndRequested() {}

s32 Chorotank::Release() {
    if (mCarriedBombheiId != 0) {
        ReactiveObject *carriedBombhei = (ReactiveObject *) FindObjectById(mCarriedBombheiId);
        if (carriedBombhei != NULL) {
            carriedBombhei->RequestEndAndAdjustEntry(0);
        }
    }
    mTireCollider.RemoveFromList();
    s32 i;
    Bounds *bodyColliderCursor = mBodyColliders;
    Bounds *shotColliderCursor = mShotColliders;
    for (i = 0; i < 3; i++) {
        bodyColliderCursor->RemoveFromList();
        shotColliderCursor->RemoveFromList();
        bodyColliderCursor++;
        shotColliderCursor++;
    }
    return 1;
}

void Chorotank::AddDamageAndStartHurtOrDefeat(s32 damageAdded) {
    s32 damage = mDamage;
    mDamage = damage + damageAdded;
    s32 damageLevel = mDamage >> 12;
    if (damageLevel == (damage >> 12)) {
        SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuHurtSameLevel);
        return;
    }
    if (mDamage >= 0x3000) {
        SetCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_DEFEAT_FOG));
        SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_DEFEAT_FALL));
        return;
    }
    SetChoropuCurrentFunc(&Chorotank::AdvanceChoropuHurtNewLevel);
}

const s16 gChorotankBodyYawStepsBySide[5][2] = {
    {0x380, -0x380}, {0x300, -0x300}, {0x280, -0x280}, {0x200, -0x200}, {0x180, -0x180}};
void Chorotank::StartPlayerStompJump(SlotPlayer *slotPlayer, s32 extraJumpSpeed) {
    s32 jumpSpeed = extraJumpSpeed + slotPlayer->mPowerRecord->mJumpSpeed;
    if (slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        jumpSpeed = MUL_FIXED12_ROUNDED(jumpSpeed, 0xd00);
    } else if (IsSpeedTableIndexOne(slotPlayer)) {
        jumpSpeed = MUL_FIXED12_ROUNDED(jumpSpeed, 0xd80);
    }
    slotPlayer->TryJumpWithSpeedAlwaysRiseBands(jumpSpeed, 0, 0, 1, slotPlayer->mStompJumpKind);
    gPostStompTimer = 4;
}

void Chorotank::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    u8 flippedOverlapSign;
    PlaneVector scoreOffset;
    flippedOverlapSign = (collider->mHalfOverlapColumns[0] & 0x80000000) >> 31 ^ 1;
    s32 stompContactResult = ResolveStompContact(collider, 0x480, 1, 1);
    if (stompContactResult != 0) {
        reactiveObject->mMoveSpeed = gChorotankMoveSpeedBySide[flippedOverlapSign];
        if (stompContactResult == 1) {
            s32 damage = (s64) mDamage;
            AddDamageAndStartHurtOrDefeat(0x1000);
            s32 damageLevel = mDamage >> 12;
            if (damageLevel > damage >> 12) {
                s32 offsetY = mChoropuPos.y - mPos.y + 0x18000;
                s32 offsetX = mChoropuPos.x - mPos.x;
                scoreOffset.mX = offsetX;
                scoreOffset.mY = offsetY;
                (this)->AddScoreAtOffsetUnlessTwoSlots(gChorotankScoreIndices[damageLevel - 1], scoreOffset.mX,
                                                       scoreOffset.mY, reactiveObject->mOwnerSlot);
            }
        }
    } else {
        reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void Chorotank::ReactToProjectile() {
    PlaneVector scoreOffset;
    s32 damage = mDamage;
    AddDamageAndStartHurtOrDefeat(0x600);
    s32 damageLevel = mDamage >> 12;
    if (damageLevel > (damage >> 12)) {
        s32 offsetY = mChoropuPos.y - mPos.y + 0x18000;
        s32 offsetX = mChoropuPos.x - mPos.x;
        scoreOffset.mX = offsetX;
        scoreOffset.mY = offsetY;
        AddScoreAtOffsetUnlessTwoSlots(gChorotankScoreIndices[damageLevel - 1], scoreOffset.mX, scoreOffset.mY,
                                       mOwnerSlot);
    }
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
}

void Chorotank::ReactToPlayerAttack() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    PlaneVector scoreOffset;
    slotPlayer->mMoveSpeed = gChorotankMoveSpeedBySide[mContactSide ^ 1];
    slotPlayer->TryJumpWithSpeedAlwaysRiseBands(0x4000, 0, 0, 1, 0);
    s32 damageBefore = (s64) mDamage;
    AddDamageAndStartHurtOrDefeat(0x1000);
    s32 damageLevel = mDamage >> 12;
    if (damageLevel > damageBefore >> 12) {
        s32 offsetY = mChoropuPos.y - mPos.y + 0x18000;
        s32 offsetX = mChoropuPos.x - mPos.x;
        scoreOffset.mX = offsetX;
        scoreOffset.mY = offsetY;
        AddScoreAtOffsetUnlessTwoSlots(gChorotankScoreIndices[damageLevel - 1], scoreOffset.mX, scoreOffset.mY,
                                       mOwnerSlot);
    }
}

void Chorotank::ReactToGroundPoundDive() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    PlaneVector scoreOffset;
    if (slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
    }
    slotPlayer->mMoveSpeed = gChorotankMoveSpeedBySide[mContactSide ^ 1];
    slotPlayer->TryJumpWithSpeedAlwaysRiseBands(0x4000, 0, 0, 1, 0);
    s32 damageBefore = mDamage;
    AddDamageAndStartHurtOrDefeat(0x2000);
    s32 damageLevel = mDamage >> 12;
    if (damageLevel > (damageBefore >> 12)) {
        s32 offsetY = mChoropuPos.y - mPos.y + 0x18000;
        s32 offsetX = mChoropuPos.x - mPos.x;
        scoreOffset.mX = offsetX;
        scoreOffset.mY = offsetY;
        AddScoreAtOffsetUnlessTwoSlots(gChorotankScoreIndices[damageLevel - 1], scoreOffset.mX, scoreOffset.mY,
                                       mOwnerSlot);
    }
    s8 power = slotPlayer->mPower;
    if (IsValueEqual(power, 4) || IsValueEqual(power, 0)) {
        CreateEmitterAt(0xe2, &mPos);
    } else {
        CreateEmitterAt(0xe1, &mPos);
    }
    Vector contactMidpoint;
    s32 midpointY = (mOwnContactPoint.mY + mOtherContactPoint.mY) >> 1;
    s32 midpointX = (mOwnContactPoint.mX + mOtherContactPoint.mX) >> 1;
    contactMidpoint.x = midpointX;
    contactMidpoint.y = midpointY;
    contactMidpoint.z = 0x200000;
    CreateEmitterAt(0xba, &contactMidpoint);
    CreateEmitterAt(0xbb, &contactMidpoint);
    CreateEmitterAt(0xbc, &contactMidpoint);
}

void Chorotank::StartDefeatByGiant() {
    SlotPlayer *slotPlayer = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    s32 deltaX = mPos.x - slotPlayer->mPos.x;
    mScrollLimitTracker.Halt();
    StopSoundId(SE_EMY_CHORO_BOUSOU);
    StopSoundId(SE_AMB_CHORO_MOVE);
    mDefeatActive = 1;
    mDefeatedByGiant = 1;
    mFirstTimer = 0;
    mContactSide = (deltaX & 0x80000000) >> 31;
    AddScoreAtOffsetUnlessTwoSlots(6, mBodyPos[mLastBodyIndex].x, mBodyPos[mLastBodyIndex].y + 0x18000, 0);
    mTireCollider.RemoveFromList();
    mTirePos.x = mPos.x;
    mTirePos.y = mPos.y;
    mTirePos.z = mPos.z;
    mTireVelocity.x = gSignByDirection[mContactSide] * 0xe00;
    mTireVelocity.y = 0x5000;
    mTireVelocity.z = 0;
    SetCurrentFunc(&Chorotank::AdvanceDefeatFinish);
    SetChoropuCurrentFunc(HandlerForGroup1(HANDLER_ADVANCE_CHOROPU_BLOWN_OFF));
    StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
    if (slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
    }
}

const u16 gChorotankFuseTimers[4] = {0xb0, 0xd0, 0xf0, 0x110};
void Chorotank::ReactToGiantContact() {
    StartDefeatByGiant();
}

void Chorotank::ReactToEnemyContact() {
    PlaneVector scoreOffset;
    s32 damage = mDamage;
    AddDamageAndStartHurtOrDefeat(0x800);
    s32 damageLevel = mDamage >> 12;
    if (damageLevel > (damage >> 12)) {
        s32 offsetY = mChoropuPos.y - mPos.y + 0x18000;
        s32 offsetX = mChoropuPos.x - mPos.x;
        scoreOffset.mX = offsetX;
        scoreOffset.mY = offsetY;
        AddScoreAtOffsetUnlessTwoSlots(gChorotankScoreIndices[damageLevel - 1], scoreOffset.mX, scoreOffset.mY,
                                       mOwnerSlot);
    }
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
}

void Chorotank::ReactToBlueShellSlide() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    PlaneVector scoreOffset;
    slotPlayer->mMoveSpeed = gChorotankMoveSpeedBySide[mContactSide ^ 1];
    slotPlayer->TryJumpWithSpeedAlwaysRiseBands(0x4000, 0, 0, 1, 0);
    s32 damageBefore = mDamage;
    AddDamageAndStartHurtOrDefeat(0x1000);
    s32 damageLevel = mDamage >> 12;
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    if (damageLevel > (damageBefore >> 12)) {
        s32 offsetY = mChoropuPos.y - mPos.y + 0x18000;
        s32 offsetX = mChoropuPos.x - mPos.x;
        scoreOffset.mX = offsetX;
        scoreOffset.mY = offsetY;
        AddScoreAtOffsetUnlessTwoSlots(gChorotankScoreIndices[damageLevel - 1], scoreOffset.mX, scoreOffset.mY,
                                       mOwnerSlot);
    }
}

void ResolveBodyTopContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(contactObject->mGroup, 1)) {
        return;
    }
    SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
    if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        if (slotPlayer->mVelocity.y >= 0) {
            return;
        }
        if (slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
            Vector effectPosition;
            s32 chorotankY = chorotank->mPos.y;
            s32 chorotankX = chorotank->mPos.x;
            s32 effectY = chorotankY + 0x4c000;
            effectPosition.x = chorotankX;
            effectPosition.y = effectY;
            effectPosition.z = 0x200000;
            CreateSecondEmitterAt(0x20, effectPosition);
            CreateSecondEmitterAt(0x21, effectPosition);
            CreateSecondEmitterAt(0x22, effectPosition);
            CreateSecondEmitterAt(0x23, effectPosition);
            CreateSecondEmitterAt(0x24, effectPosition);
        }
        chorotank->StartDefeatByGiant();
    } else {
        chorotank->mPlayerOnTop = 1;
        chorotank->mSecondTimer = 0xc0;
    }
}

void ExplodeBombheiOnContact(Chorotank *chorotank, ReactiveObject *other) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(other->mGroup, 2)) {
        return;
    }
    if (other->mKindNumber != PROCESS_KIND_BOMBHEI) {
        return;
    }
    if (other->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return;
    }
    Bombhei *bomb = (Bombhei *) other;
    bomb->ResetStateValueAndStartExplode();
}

void ResolveTireContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (IsValueEqual(contactObject->mGroup, 1)) {
        SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
        PlaneVector speedVector;
        u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
            GetBlueShellSlideKind(slotPlayer) == 1) {
            speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
            if (deltaXSignBit != slotPlayer->mFacing) {
                speedVector.mX = speedVector.mX << 1;
            }
            speedVector.mY = 0x2000;
            StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
        } else {
            if (chorotank->mIntroTimer == 0) {
                speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
                slotPlayer->mMoveSpeed = speedVector.mX;
            }
        }
    } else if (IsValueEqual(contactObject->mGroup, 2)) {
        ReactiveObject *object = (ReactiveObject *) contactObject;
        if (object->mKindNumber != PROCESS_KIND_BOMBHEI) {
            return;
        }
        if (object->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
            return;
        }
        if ((object->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
            return;
        }
        Bombhei *bomb = (Bombhei *) object;
        bomb->ResetStateValueAndStartExplode();
    }
}

void ResolveFirstBodyContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(contactObject->mGroup, 1)) {
        return;
    }
    SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
    PlaneVector speedVector;
    u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
    if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
        GetBlueShellSlideKind(slotPlayer) == 1) {
        Vector effectPosition;
        speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
        if (deltaXSignBit != slotPlayer->mFacing) {
            speedVector.mX = speedVector.mX << 1;
        }
        speedVector.mY = 0x2000;
        StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
        if (deltaXSignBit != 0) {
            effectPosition.x = chorotank->mPos.x + chorotank->mBodyPos[0].x - chorotank->mBodyColliderHalfSizes[0].mX;
        } else {
            effectPosition.x = chorotank->mPos.x + chorotank->mBodyPos[0].x + chorotank->mBodyColliderHalfSizes[0].mX;
        }
        effectPosition.y = chorotank->mPos.y + chorotank->mBodyPos[0].y;
        effectPosition.z = 0x200000;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            CreateSecondEmitterAt(0x13, effectPosition);
        }
        CreateSecondEmitterAt(0x14, effectPosition);
        CreateSecondEmitterAt(0x15, effectPosition);
        StartSoundId(SE_PLY_CLASH_2, &effectPosition);
    } else {
        if (chorotank->mIntroTimer == 0) {
            speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
            slotPlayer->mMoveSpeed = speedVector.mX;
        }
    }
}

void ResolveSecondBodyContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(contactObject->mGroup, 1)) {
        return;
    }
    SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
    PlaneVector speedVector;
    u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
    if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
        GetBlueShellSlideKind(slotPlayer) == 1) {
        Vector effectPosition;
        speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
        if (deltaXSignBit != slotPlayer->mFacing) {
            speedVector.mX = speedVector.mX << 1;
        }
        speedVector.mY = 0x2000;
        StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
        if (deltaXSignBit != 0) {
            effectPosition.x = chorotank->mPos.x + chorotank->mBodyPos[1].x - chorotank->mBodyColliderHalfSizes[1].mX;
        } else {
            effectPosition.x = chorotank->mPos.x + chorotank->mBodyPos[1].x + chorotank->mBodyColliderHalfSizes[1].mX;
        }
        effectPosition.y = chorotank->mPos.y + chorotank->mBodyPos[1].y;
        effectPosition.z = 0x200000;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            CreateSecondEmitterAt(0x13, effectPosition);
        }
        CreateSecondEmitterAt(0x14, effectPosition);
        CreateSecondEmitterAt(0x15, effectPosition);
        StartSoundId(SE_PLY_CLASH_2, &effectPosition);
    } else {
        if (chorotank->mIntroTimer == 0) {
            speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
            slotPlayer->mMoveSpeed = speedVector.mX;
        }
    }
}

void ResolveThirdBodyContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(contactObject->mGroup, 1)) {
        return;
    }
    SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
    PlaneVector speedVector;
    u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
    if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
        GetBlueShellSlideKind(slotPlayer) == 1) {
        Vector effectPosition;
        speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
        if (deltaXSignBit != slotPlayer->mFacing) {
            speedVector.mX = speedVector.mX << 1;
        }
        speedVector.mY = 0x2000;
        StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
        if (deltaXSignBit != 0) {
            effectPosition.x = chorotank->mPos.x + chorotank->mBodyPos[2].x - chorotank->mBodyColliderHalfSizes[2].mX;
        } else {
            effectPosition.x = chorotank->mPos.x + chorotank->mBodyPos[2].x + chorotank->mBodyColliderHalfSizes[2].mX;
        }
        effectPosition.y = chorotank->mPos.y + chorotank->mBodyPos[2].y;
        effectPosition.z = 0x200000;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            CreateSecondEmitterAt(0x13, effectPosition);
        }
        CreateSecondEmitterAt(0x14, effectPosition);
        CreateSecondEmitterAt(0x15, effectPosition);
        StartSoundId(SE_PLY_CLASH_2, &effectPosition);
    } else {
        if (chorotank->mIntroTimer == 0) {
            speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
            slotPlayer->mMoveSpeed = speedVector.mX;
        }
    }
}

void ResolveFirstShotColliderContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (IsValueEqual(contactObject->mGroup, 1)) {
        SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
        PlaneVector speedVector;
        u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
            GetBlueShellSlideKind(slotPlayer) == 1) {
            Vector effectPosition;
            speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
            if (deltaXSignBit != slotPlayer->mFacing) {
                speedVector.mX = speedVector.mX << 1;
            }
            speedVector.mY = 0x2000;
            StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
            if (deltaXSignBit != 0) {
                effectPosition.x =
                    chorotank->mPos.x + chorotank->mShotNodeOffsets[0].x - chorotank->mShotColliderHalfSizes[0].mX;
            } else {
                effectPosition.x =
                    chorotank->mPos.x + chorotank->mShotNodeOffsets[0].x + chorotank->mShotColliderHalfSizes[0].mX;
            }
            effectPosition.y = chorotank->mPos.y + chorotank->mShotNodeOffsets[0].y;
            effectPosition.z = 0x200000;
            if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                CreateSecondEmitterAt(0x13, effectPosition);
            }
            CreateSecondEmitterAt(0x14, effectPosition);
            CreateSecondEmitterAt(0x15, effectPosition);
            StartSoundId(SE_PLY_CLASH_2, &effectPosition);
        } else {
            if (chorotank->mIntroTimer == 0) {
                speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
                slotPlayer->mMoveSpeed = speedVector.mX;
            }
        }
    } else if (IsValueEqual(contactObject->mGroup, 2)) {
        ReactiveObject *object = (ReactiveObject *) contactObject;
        if (object->mKindNumber != PROCESS_KIND_BOMBHEI) {
            return;
        }
        if (object->mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
            return;
        }
        if ((object->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
            return;
        }
        Bombhei *bomb = (Bombhei *) object;
        bomb->ResetStateValueAndStartExplode();
    }
}

void ResolveSecondShotColliderContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(contactObject->mGroup, 1)) {
        return;
    }
    SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
    PlaneVector speedVector;
    u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
    if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
        GetBlueShellSlideKind(slotPlayer) == 1) {
        Vector effectPosition;
        speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
        if (deltaXSignBit != slotPlayer->mFacing) {
            speedVector.mX = speedVector.mX << 1;
        }
        speedVector.mY = 0x2000;
        StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
        if (deltaXSignBit != 0) {
            effectPosition.x =
                chorotank->mPos.x + chorotank->mShotNodeOffsets[1].x - chorotank->mShotColliderHalfSizes[1].mX;
        } else {
            effectPosition.x =
                chorotank->mPos.x + chorotank->mShotNodeOffsets[1].x + chorotank->mShotColliderHalfSizes[1].mX;
        }
        effectPosition.y = chorotank->mPos.y + chorotank->mShotNodeOffsets[1].y;
        effectPosition.z = 0x200000;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            CreateSecondEmitterAt(0x13, effectPosition);
        }
        CreateSecondEmitterAt(0x14, effectPosition);
        CreateSecondEmitterAt(0x15, effectPosition);
        StartSoundId(SE_PLY_CLASH_2, &effectPosition);
    } else {
        if (chorotank->mIntroTimer == 0) {
            speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
            slotPlayer->mMoveSpeed = speedVector.mX;
        }
    }
}

void ResolveThirdShotColliderContact(Chorotank *chorotank, ColliderObject *contactObject) {
    if ((u8) (gExecuteBlockedMask & 4)) {
        return;
    }
    if (gCourseSceneFlags & 1) {
        return;
    }
    if (!IsValueEqual(contactObject->mGroup, 1)) {
        return;
    }
    SlotPlayer *slotPlayer = (SlotPlayer *) contactObject;
    PlaneVector speedVector;
    u8 deltaXSignBit = ((slotPlayer->mPos.x - chorotank->mPos.x) & 0x80000000) >> 31;
    if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT) ||
        GetBlueShellSlideKind(slotPlayer) == 1) {
        Vector effectPosition;
        speedVector.mX = gChorotankMoveSpeedBySide[deltaXSignBit];
        if (deltaXSignBit != slotPlayer->mFacing) {
            speedVector.mX = speedVector.mX << 1;
        }
        speedVector.mY = 0x2000;
        StartKnockBackLightGrounded(slotPlayer, (s32) (&speedVector));
        if (deltaXSignBit != 0) {
            effectPosition.x =
                chorotank->mPos.x + chorotank->mShotNodeOffsets[2].x - chorotank->mShotColliderHalfSizes[2].mX;
        } else {
            effectPosition.x =
                chorotank->mPos.x + chorotank->mShotNodeOffsets[2].x + chorotank->mShotColliderHalfSizes[2].mX;
        }
        effectPosition.y = chorotank->mPos.y + chorotank->mShotNodeOffsets[2].y;
        effectPosition.z = 0x200000;
        if (IsValueEqual(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            CreateSecondEmitterAt(0x13, effectPosition);
        }
        CreateSecondEmitterAt(0x14, effectPosition);
        CreateSecondEmitterAt(0x15, effectPosition);
        StartSoundId(SE_PLY_CLASH_2, &effectPosition);
    } else {
        if (chorotank->mIntroTimer == 0) {
            speedVector.mX = gSignByDirection[deltaXSignBit] * 0x1800;
            slotPlayer->mMoveSpeed = speedVector.mX;
        }
    }
}

void Chorotank::ResetFogTable() {
    G3X_SetFog(1, 0, 2, 0x1800);
    mFogTableByte = 0x80;
    mFogPulseStarted = 0;
    u32 fogTableByte = mFogTableByte;
    u32 fogWord = fogTableByte << 24 | fogTableByte << 16 | fogTableByte << 8 | fogTableByte;
    for (s32 i = 0; i < 8; i++) {
        mFogTable[i] = fogWord;
    }
    G3X_SetFogTable(&mFogTable);
    reg_G3X_FOG_COLOR = 0x1f7fff;
    mFogState = CHOROTANK_FOG_STATE_PULSE_RAISE;
}

void Chorotank::NudgeUpLight() {
    mVelocity.y = 0x2000;
}

void Chorotank::NudgeUpHeavy() {
    mVelocity.y = 0x4000;
}
