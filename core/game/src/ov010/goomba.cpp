#include "coop.h"  // PORT: coop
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
#include "ov011/file_table_slot_entry_tables.h"
#include "ov010/koopa_troopa.h"
#include "ov010/goomba.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/horizontal_mover.h"
#include "ov010/vertical_mover.h"
#include "ov010/carrying_segment_chain.h"
#include "main/sound_requests.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "main/frame_counter.h"
#include "ov010/projectile.h"
#include "ov010/frame_cycles.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/main_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"

// mSequenceKind: which draw sequence AdvanceDrawIndex plays; each value is set by the Advance handler of the same
// name (AdvanceFacingMove sets both facing values).
#define GOOMBA_SEQUENCE_KIND_DEFAULT_MOVE 0
#define GOOMBA_SEQUENCE_KIND_REMOVE_AFTER_TIMER 1
#define GOOMBA_SEQUENCE_KIND_STOP_FLIP 2
#define GOOMBA_SEQUENCE_KIND_FACING_MOVE 3
#define GOOMBA_SEQUENCE_KIND_FACING_MOVE_HOP 4
#define GOOMBA_SEQUENCE_KIND_REVERSE_FLIP 5

// mStep of AdvanceStepsToLanding.
#define GOOMBA_LANDING_STEP_WAIT_FOR_VIEW 0
#define GOOMBA_LANDING_STEP_CHECK_START_CONTACT 1
#define GOOMBA_LANDING_STEP_PASS_THROUGH 2
#define GOOMBA_LANDING_STEP_LAND 3

// mClearWingsTimer reloads with this many frames between wing-clearing steps.
#define GOOMBA_CLEAR_WINGS_INTERVAL_FRAMES 4

enum {
    HANDLER_ADVANCE_DEFAULT_MOVE,
    HANDLER_ADVANCE_TO_TARGET,
    HANDLER_ADVANCE_FACING_MOVE,
    HANDLER_ADVANCE_REVERSE_FLIP_SEQUENCE,
    HANDLER_ADVANCE_REVERSE_FLIP_SEQUENCE2,
    HANDLER_ADVANCE_REMOVE_AFTER_TIMER,
    HANDLER_ADVANCE_FACING_MOVE2,
    HANDLER_ADVANCE_DEFAULT_MOVE2,
    HANDLER_ADVANCE_STOP_FLIP_SEQUENCE,
    HANDLER_ADVANCE_DEFAULT_MOVE3,
    HANDLER_ADVANCE_FALL_UNTIL_GROUND,
    HANDLER_ADVANCE_STOP_FLIP_SEQUENCE2,
    HANDLER_ADVANCE_FACING_MOVE3,
    HANDLER_ADVANCE_DEFAULT_MOVE4,
    HANDLER_ADVANCE_DEFAULT_MOVE5,
};

extern "C" const s32 gSmallVelocityXByDirection[2] = {0x400, -0x400};
inline GoombaFn Goomba::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_DEFAULT_MOVE5            ? &Goomba::AdvanceDefaultMove
           : use == HANDLER_ADVANCE_DEFAULT_MOVE4          ? &Goomba::AdvanceDefaultMove
           : use == HANDLER_ADVANCE_FACING_MOVE3           ? &Goomba::AdvanceFacingMove
           : use == HANDLER_ADVANCE_STOP_FLIP_SEQUENCE2    ? &Goomba::AdvanceStopFlipSequence
           : use == HANDLER_ADVANCE_FALL_UNTIL_GROUND      ? &Goomba::AdvanceFallUntilGround
           : use == HANDLER_ADVANCE_DEFAULT_MOVE3          ? &Goomba::AdvanceDefaultMove
           : use == HANDLER_ADVANCE_STOP_FLIP_SEQUENCE     ? &Goomba::AdvanceStopFlipSequence
           : use == HANDLER_ADVANCE_DEFAULT_MOVE2          ? &Goomba::AdvanceDefaultMove
           : use == HANDLER_ADVANCE_FACING_MOVE2           ? &Goomba::AdvanceFacingMove
           : use == HANDLER_ADVANCE_REMOVE_AFTER_TIMER     ? &Goomba::AdvanceRemoveAfterTimer
           : use == HANDLER_ADVANCE_REVERSE_FLIP_SEQUENCE2 ? &Goomba::AdvanceReverseFlipSequence
           : use == HANDLER_ADVANCE_REVERSE_FLIP_SEQUENCE  ? &Goomba::AdvanceReverseFlipSequence
           : use == HANDLER_ADVANCE_FACING_MOVE            ? &Goomba::AdvanceFacingMove
           : use == HANDLER_ADVANCE_DEFAULT_MOVE           ? &Goomba::AdvanceDefaultMove
                                                           : &Goomba::AdvanceToTarget;
}
Process *CreateGoomba(void) {
    return new Goomba();
}

Process *CreateParagoomba(void) {
    return new Paragoomba();
}

Process *CreateSmallGoomba(void) {
    return new SmallGoomba();
}

BOOL Goomba::SetCurrentFunc(GoombaFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = 0;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Goomba::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Goomba::AdvanceDefaultMove, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Goomba::TrySetVelocityY(s32 velocityVertical) {
    if (mIsSetup != 0 && gSeqVariables[2] > 0) {
        if (velocityVertical == 0x3000) {
            mVelocity.y = velocityVertical;
            return TRUE;
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            mVelocity.y = velocityVertical;
            mStompReachIndex = 3;
            return TRUE;
        }
    }
    return FALSE;
}

void Goomba::StartPlayerStompJump(SlotPlayer *player, s32 inputAmount) {
    s32 jumpSpeed;

    jumpSpeed = inputAmount + player->mPowerRecord->mJumpSpeed;
    if (inputAmount == 1) {
        jumpSpeed = 0x1000;
    } else if (player->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        jumpSpeed = (s32) (((s64) jumpSpeed * 0xd00 + 0x800) >> 12);
    } else if (IsSpeedTableIndexOne(player)) {
        jumpSpeed = (s32) (((s64) jumpSpeed * 0xd80 + 0x800) >> 12);
    }
    if (player->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) {
        s32 y = player->mPos.y;
        s32 x = player->mPos.x;
        Vector emitterPos;
        emitterPos.x = x;
        emitterPos.y = y;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0xf5, &emitterPos);
        CreateEmitterAt(0xf6, &emitterPos);
        CreateEmitterAt(0xf7, &emitterPos);
    }
    player->TryJumpWithSpeed(jumpSpeed, 0, 0, 1, player->mStompJumpKind);
    gPostStompTimer = 4;
}

BOOL Goomba::TryClaimContactFromPlayer(Collider *collider, Collider *otherCollider) {
    SlotPlayer *other = (SlotPlayer *) otherCollider->mOwner;
    if (other->mGroup != 1) {
        return FALSE;
    }
    if (mIsSmall != 0 && other->mPower != SLOT_PLAYER_STATE_POWER_TINY) {
        if (otherCollider->mParams.mCategory == 1) {
            if (TryRecordContactFromPlayer(other) != 0) {
                return TRUE;
            }
        } else if (TryRequestGiantContact(other) != 0) {
            return TRUE;
        }
    }
    return ReactiveObject::TryClaimContactFromPlayer(collider, otherCollider);
}

void Goomba::ResolveEnemyContact(Collider *collider, ReactiveObject *other) {
    s32 halfOverlap = mCollider.mHalfOverlapColumns[4];
    u8 facing = mFacing;
    if ((facing == 1 && halfOverlap > 0) || (facing == 0 && halfOverlap < 0)) {
        if (mHasWings == 1) {
            if (IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceReverseFlipSequence) == 0) {
                SetCurrentFunc(&Goomba::AdvanceReverseFlipSequence, 0);
            }
        } else if (IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceStopFlipSequence) == 0 &&
                   IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceSpinFall) == 0 &&
                   IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceRemoveAfterTimer) == 0) {
            SetCurrentFunc(&Goomba::AdvanceStopFlipSequence, 0);
        }
    }
}

extern "C" const TileBoundsRecord gGoombaTopBounds = {0, 0, 0};
extern "C" const u16 gSequenceImagesKindOne[2] = {9, 9};
extern "C" const s32 gVelocityXByDirection[2] = {0x800, -0x800};
void Goomba::ResolveContactWithPlayer(Collider *collider, SlotPlayer *other) {
    if (IsGoombaFuncEqual(&mCurrentFunc, HandlerFor(HANDLER_ADVANCE_REMOVE_AFTER_TIMER)) != 0) {
        return;
    }
    s32 stompJumpSpeed = 0x480;
    if (mIsSmall != 0 && mFallSlowed != 0 && other->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        stompJumpSpeed = 1;
    }
    s32 contactResult = this->ResolveStompContact(collider, stompJumpSpeed, 1, 0);
    if (contactResult != 0) {
        if (mHasWings == 1) {
            if (contactResult == 2) {
                return;
            }
            mHasWings = 0;
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_DEFAULT_MOVE), 0);
            return;
        }
        if (mIsSmall != 0) {
            SetCurrentFunc(&Goomba::AdvanceRemoveAfterTimer, 0);
            if (contactResult != 2) {
                return;
            }
            RequestStomp(other);
            SlotPlayer *slotPlayer = other;
            if (slotPlayer->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
                slotPlayer->mStompChainCount = slotPlayer->mStompChainCount + 1;
            }
            slotPlayer->mStompJumpKind = slotPlayer->mStompJumpKind + 1;
            slotPlayer->mStompJumpKind = slotPlayer->mStompJumpKind % 4;
            if (slotPlayer->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
                slotPlayer->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
            }
            AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mStompChainCount, 0, 0x18000, slotPlayer->mOwnerSlot);
            return;
        }
        if (contactResult == 2) {
            return;
        }
        SetCurrentFunc(&Goomba::AdvanceRemoveAfterTimer, 0);
        RequestStomp(other);
        return;
    }
    u8 contactSide = (collider->mHalfOverlapColumns[0] & 0x80000000) >> 31;
    if (ResolveBlueShellSlideContact(collider, other) != 0) {
        if (mFacing == contactSide) {
            return;
        }
        if (IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceStopFlipSequence) != 0) {
            return;
        }
        SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_STOP_FLIP_SEQUENCE2), 0);
        return;
    }
    if (other->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    mFacing = IsRightOfOther(other);
    if (coop_rules_slots() == 1) {
        mReflectTimer = 2;
    }
    if (mHasWings == 1) {
        if (IsGoombaFuncEqual(&mCurrentFunc, HandlerFor(HANDLER_ADVANCE_REVERSE_FLIP_SEQUENCE)) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_FACING_MOVE), 0);
        }
        mVelocity.x = gVelocityXByDirection[mFacing];
    } else {
        if (IsGoombaFuncEqual(&mCurrentFunc, HandlerFor(HANDLER_ADVANCE_STOP_FLIP_SEQUENCE)) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_DEFAULT_MOVE2), 0);
            mDrawIndex = mSequenceIndex;
        }
        mVelocity.x = -mVelocity.x;
        if (mIsSmall != 0) {
            mVelocity.x = gSmallVelocityXByDirection[mFacing];
        } else {
            mVelocity.x = gVelocityXByDirection[mFacing];
        }
    }
}

extern "C" const TileBoundsRecord gParagoombaUndersideBounds = {0, 0, 0x10000};
ProcessKindRecord gGoombaRecord = {{CreateGoomba, 0x53, 0xa0}, 0};
extern "C" const TileBoundsRecord gGoombaSideBounds = {0, 0x7000, 0x9000};
extern "C" const s32 gTargetOffsetXByDirection[4] = {0, 0, -0x10000, 0x10000};
extern "C" const u16 gSequenceImagesKindThree[8] = {0xc, 0xd, 0xe, 0xf, 0x10, 0x11, 0x12, 0x13};
extern "C" const TileBoundsRecord gSmallGoombaTopBounds = {0x40000, 0, 0};
extern "C" const u16 gSequenceFrameCountsKindOne[2] = {6, 0x20};
extern "C" const s32 gTargetOffsetYByDirection[4] = {0x10000, -0x10000, 0, 0};
extern "C" const u16 gSequenceImagesKindTwo[4] = {0xa, 0xb, 0xa, 0};
extern "C" const ColliderParams gGoombaColliderParams = {0, 0x8000, 0x7000, 0x8000, 4,
                                                         0, 0xd3,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
void Goomba::ReactToStomp() {
    mFlags = mFlags | 0xff0;
    mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask & 0xfffffbfd;
    mCollider.mParams.mFlags = mCollider.mParams.mFlags | COLLIDER_FLAG_IGNORED_BY_REACTIVE;
}

void Goomba::NudgeUpLight() {
    if (IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceSpinFall) == 0) {
        mVelocity.y = 0x2000;
    }
}

extern "C" const TileBoundsRecord gSmallGoombaSideBounds = {0x40000, 0xed8, 0xed8};
extern "C" const s32 gDirectionVelocityX[4] = {0, 0, -0x800, 0x800};
extern "C" const u16 gSequenceImagesKindFive[4] = {9, 0xa, 9, 0};
extern "C" const s32 gDirectionVelocityY[4] = {0x800, -0x800, 0, 0};
ProcessKindRecord gParagoombaRecord = {{CreateParagoomba, 0x54, 0xa1}, 0};
ProcessKindRecord gSmallGoombaRecord = {{CreateSmallGoomba, 0x55, 0xa2}, 0};
void Goomba::AdvanceStepsToLanding() {
    if (mStep == GOOMBA_LANDING_STEP_WAIT_FOR_VIEW) {
        if (mPos.y - 0x10000 <= -gViewTop[GetObjectBySlot(gCurrentSlot)->mOwnerSlot]) {
            mStep = GOOMBA_LANDING_STEP_CHECK_START_CONTACT;
        }
    } else if (mStep == GOOMBA_LANDING_STEP_CHECK_START_CONTACT) {
        u32 contactBits = mMainTileContact.RefreshTopContactWithLine();
        RefreshFallSlowdown(&mPos, -0x300);
        BOOL isClear;
        if ((contactBits & 0x1440) != 0) {
            isClear = FALSE;
        } else if (contactBits != 0) {
            isClear = FALSE;
        } else {
            isClear = TRUE;
        }
        if (isClear != 0) {
            mStep = GOOMBA_LANDING_STEP_LAND;
            mFallingTopBounds.mFlags = 0;
        } else {
            mStep = GOOMBA_LANDING_STEP_PASS_THROUGH;
        }
    } else if (mStep == GOOMBA_LANDING_STEP_PASS_THROUGH) {
        u32 contactBits = mMainTileContact.RefreshTopContactWithLine();
        RefreshFallSlowdown(&mPos, -0x300);
        BOOL isClear = FALSE;
        if (contactBits == 0) {
            isClear = TRUE;
        }
        if (isClear != 0) {
            mStep = GOOMBA_LANDING_STEP_LAND;
            mFallingTopBounds.mFlags = 0;
        }
    } else {
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            mRotation.mAngleX = 0;
            SetCurrentFunc(&Goomba::AdvanceDefaultMove, 0);
        }
        RefreshFallSlowdown(&mPos, -0x300);
    }
}

BOOL Goomba::AdvanceDrawIndex() {
    if (mIsClearingWings != 0) {
        if (mClearWingsTimer != 0) {
            mClearWingsTimer = mClearWingsTimer - 1;
        } else {
            mClearWingsCount = mClearWingsCount + 1;
            mClearWingsTimer = GOOMBA_CLEAR_WINGS_INTERVAL_FRAMES;
            if (mClearWingsCount >= 13) {
                mIsClearingWings = 0;
                mSkipMove = 0;
                mHasWings = 0;
            }
        }
        if (mHasWings != 0) {
            mDrawIndex = 13;
            return FALSE;
        }
    }
    if (mSequenceKind == GOOMBA_SEQUENCE_KIND_DEFAULT_MOVE) {
        mSequenceFrames = mSequenceFrames + 1;
        if (mSequenceFrames >= 4) {
            mSequenceFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex >= 8) {
                mSequenceIndex = 0;
            }
        }
        mDrawIndex = mSequenceIndex;
    } else if (mSequenceKind == GOOMBA_SEQUENCE_KIND_REMOVE_AFTER_TIMER) {
        mSequenceFrames = mSequenceFrames + 1;
        if (mSequenceFrames >= gSequenceFrameCountsKindOne[mSequenceIndex]) {
            mSequenceFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex >= 3) {
                mSequenceIndex = 2;
                return TRUE;
            }
        }
        mDrawIndex = gSequenceImagesKindOne[mSequenceIndex];
    } else if (mSequenceKind == GOOMBA_SEQUENCE_KIND_STOP_FLIP) {
        mSequenceFrames = mSequenceFrames + 1;
        if (mSequenceFrames >= 2) {
            mSequenceFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex == 2) {
                mFacing = mFacing ^ 1;
            }
            if (mSequenceIndex >= 3) {
                mSequenceIndex = 2;
                return TRUE;
            }
        }
        mDrawIndex = gSequenceImagesKindTwo[mSequenceIndex];
    } else if (mSequenceKind == GOOMBA_SEQUENCE_KIND_FACING_MOVE) {
        mSequenceFrames = mSequenceFrames + 1;
        if (mSequenceFrames >= 4) {
            mSequenceFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex >= 8) {
                mSequenceIndex = 0;
            }
        }
        mDrawIndex = gSequenceImagesKindThree[mSequenceIndex];
    } else if (mSequenceKind == GOOMBA_SEQUENCE_KIND_FACING_MOVE_HOP) {
        mSequenceFrames = mSequenceFrames + 1;
        if (mSequenceFrames >= 2) {
            mSequenceFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex >= 8) {
                mSequenceIndex = 0;
            }
        }
        mDrawIndex = mSequenceIndex;
    } else if (mSequenceKind == GOOMBA_SEQUENCE_KIND_REVERSE_FLIP) {
        mSequenceFrames = mSequenceFrames + 1;
        if (mSequenceFrames >= 4) {
            mSequenceFrames = 0;
            mSequenceIndex = mSequenceIndex + 1;
            if (mSequenceIndex == 2) {
                mFacing = mFacing ^ 1;
            }
            if (mSequenceIndex >= 3) {
                mSequenceIndex = 2;
                return TRUE;
            }
        }
        mDrawIndex = gSequenceImagesKindFive[mSequenceIndex];
    }
    return FALSE;
}

BOOL Goomba::AdvanceDefeatedFlightState() {
    mRotation.mAngleX = mRotation.mAngleX + 0x800;
    AdvanceVelocityY();
    AdvancePosByVelocity();
    RefreshFallSlowdownAndAddRipple(-0x300);
    AdvanceDrawIndex();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL Goomba::AdvanceDefaultMove(s32 funcArgument) {
    u8 direction = mFacing;
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mSequenceKind = GOOMBA_SEQUENCE_KIND_DEFAULT_MOVE;
        mSequenceFrames = 0;
        mSequenceIndex = 0;
        mVerticalAcceleration = -0x300;
        if (mIsSmall != 0) {
            mVelocity.x = gSmallVelocityXByDirection[direction];
        } else {
            mVelocity.x = gVelocityXByDirection[direction];
        }
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mSkipMove == 0) {
            AdvanceVelocityY();
            AdvancePositionByAngle();
        }
        mRotation.mAngleX = 0;
        u32 contactBits = RefreshTileContactsClearVelocityY();
        if ((contactBits & 1) != 0) {
            mStompReachIndex = 0;
        }
        if ((contactBits & 4) != 0) {
            SetCurrentFunc(&Goomba::AdvanceStopFlipSequence, 0);
        }
        RefreshFallSlowdownAndAddRipple(-0x300);
        AdvanceDrawIndex();
        TrySetVelocityY(0x2000);
    }
    return TRUE;
}

BOOL Goomba::AdvanceStopFlipSequence(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mSequenceKind = GOOMBA_SEQUENCE_KIND_STOP_FLIP;
        mSequenceFrames = 0;
        mSequenceIndex = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mSkipMove == 0) {
            AdvanceVelocityY();
            AdvancePositionByAngle();
        }
        if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
            mStompReachIndex = 0;
        }
        RefreshFallSlowdownAndAddRipple(-0x300);
        if (AdvanceDrawIndex() != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_DEFAULT_MOVE5), 0);
        }
        TrySetVelocityY(0x2000);
    }
    return TRUE;
}

BOOL Goomba::AdvanceRemoveAfterTimer(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mSequenceKind = GOOMBA_SEQUENCE_KIND_REMOVE_AFTER_TIMER;
        mSequenceIndex = 0;
        mDrawIndex = gSequenceImagesKindOne[0];
        mSequenceFrames = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mRotation.mAngleY = 0;
        mEndTimer = 30;
        mDefeated = 1;
        mCollider.mParams.mSecondCategoryMask = 0;
    } else if (mCurrentFuncStep != -1) {
        if (mEndTimer != 0) {
            mEndTimer = mEndTimer - 1;
        } else {
            mCollider.RemoveFromColliderList();
            RequestEndAndAdjustEntry(1);
        }
        AdvanceDrawIndex();
    }
    return TRUE;
}

BOOL Goomba::AdvanceSpinFall(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVerticalAcceleration = -0x300;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mStep = GOOMBA_LANDING_STEP_WAIT_FOR_VIEW;
    } else if (mCurrentFuncStep != -1) {
        mRotation.mAngleX = mRotation.mAngleX + 0x800;
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (coop_rules_slots() == 1) {
            AdvanceStepsToLanding();
        }
        AdvanceDrawIndex();
    }
    return TRUE;
}

BOOL Goomba::AdvanceFallUntilGround(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVerticalAcceleration = -0x300;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
            SetCurrentFunc(&Goomba::AdvanceDefaultMove, 0);
        }
        RefreshFallSlowdownAndAddRipple(-0x300);
        AdvanceDrawIndex();
    }
    return TRUE;
}

BOOL Goomba::AdvanceFacingMove(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mSequenceKind = GOOMBA_SEQUENCE_KIND_FACING_MOVE;
        mSequenceIndex = 0;
        mDrawIndex = 0;
        mSequenceFrames = 0;
        mFirstTimer = 0;
        mVerticalAcceleration = -0x200;
        mVelocity.x = gVelocityXByDirection[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.y = -0x8000;
    } else if (mCurrentFuncStep != -1) {
        AdvancePositionByAngle();
        AdvanceVelocityY();
        mFacingFrames = mFacingFrames + 1;
        u32 contactBits = RefreshTileContactsClearVelocityY();
        if ((contactBits & 1) != 0) {
            mSequenceKind = GOOMBA_SEQUENCE_KIND_FACING_MOVE;
            if (mUnk_3ea == 0) {
                if ((mFacingFrames & 0x3f) == 0) {
                    if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                        SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_REVERSE_FLIP_SEQUENCE2), 0);
                    }
                }
                if (mFirstTimer == 0) {
                    mGroundContactCount = mGroundContactCount + 1;
                    if (mGroundContactCount < 4) {
                        mVelocity.y = 0x1000;
                    } else {
                        mFirstTimer = 0x50;
                        mGroundContactCount = 0;
                        mVelocity.y = 0x1000;
                    }
                    mSequenceKind = GOOMBA_SEQUENCE_KIND_FACING_MOVE_HOP;
                }
            }
        }
        if ((contactBits & 2) != 0) {
            mVelocity.y = -0x1000;
        }
        if ((contactBits & 4) != 0) {
            if (IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceFacingMove) != 0) {
                SetCurrentFunc(&Goomba::AdvanceReverseFlipSequence, 0);
            }
        }
        TrySetVelocityY(0x3000);
        RefreshFallSlowdownAndAddRipple(-0x300);
        AdvanceDrawIndex();
    }
    return TRUE;
}

BOOL Goomba::AdvanceReverseFlipSequence(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = -mVelocity.x;
        mTargetVelocity.x = 0x1000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
        mSequenceKind = GOOMBA_SEQUENCE_KIND_REVERSE_FLIP;
        mSequenceFrames = 0;
        mSequenceIndex = 0;
    } else if (mCurrentFuncStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        TrySetVelocityY(0x3000);
        RefreshFallSlowdownAndAddRipple(-0x300);
        if (mSequenceKind != GOOMBA_SEQUENCE_KIND_REVERSE_FLIP) {
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_FACING_MOVE2), 0);
        } else if (AdvanceDrawIndex() != 0) {
            SetCurrentFunc(&Goomba::AdvanceFacingMove, 0);
        }
    }
    return TRUE;
}

BOOL Goomba::AdvanceToTarget(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        u16 direction = mDirection;
        mVelocity.x = gDirectionVelocityX[direction];
        mVelocity.y = gDirectionVelocityY[direction];
        mVelocity.z = 0;
        mTargetX = mPos.x + gTargetOffsetXByDirection[mDirection];
        mTargetY = mPos.y + gTargetOffsetYByDirection[mDirection];
        if (mDirection == 2) {
            mFacing = FACING_LEFT;
        } else if (mDirection == 3) {
            mFacing = FACING_RIGHT;
        } else {
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
        }
    } else if (mCurrentFuncStep != -1) {
        AdvancePositionByAngle();
        u8 arrivedCount = 0;
        if (mDirection == 0) {
            if (mPos.y >= mTargetY) {
                mPos.y = mTargetY;
                arrivedCount++;
            }
        } else if (mDirection == 1) {
            if (mPos.y <= mTargetY) {
                mPos.y = mTargetY;
                arrivedCount++;
            }
        } else if (mDirection == 2) {
            if (mPos.x <= mTargetX) {
                mPos.x = mTargetX;
                arrivedCount++;
            }
        } else {
            if (mPos.x >= mTargetX) {
                mPos.x = mTargetX;
                arrivedCount++;
            }
        }
        AdvanceDrawIndex();
        if (arrivedCount != 0) {
            if (mDirection == 1) {
                SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_FALL_UNTIL_GROUND), 0);
            } else {
                SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_DEFAULT_MOVE3), 0);
            }
            mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 0x10;
        }
    }
    return TRUE;
}

s32 Goomba::TryInitOnCreate() {
    u32 initWord = mCreationParam;
    u16 kind = mKindNumber;
    mCollider.SetupCollider(this, &gGoombaColliderParams, 0);
    mIsSmall = 0;
    mIsSetup = 0;
    if (kind == 0x55) {
        if ((initWord & 1) != 0) {
            mPos.y = mPos.y - 0x8000;
        }
        if ((initWord & 0x10) != 0) {
            mPos.x = mPos.x + 0x8000;
        }
        mIsSmall = 1;
        mStompReachIndex = 1;
        mColliderX = 0;
        mColliderY = 0x4000;
        mColliderWidth = 0x5000;
        mColliderHeight = 0x4000;
        mCollider.mParams.mOffsetX = mColliderX;
        mCollider.mParams.mOffsetY = mColliderY;
        mCollider.mParams.mHalfWidth = mColliderWidth;
        mCollider.mParams.mHalfHeight = mColliderHeight;
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x4000;
        mCenterOffset.z = 0;
    } else {
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x8000;
        mCenterOffset.z = 0;
    }
    mCollider.AddToColliderList();
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mSequenceIndex = 0;
    mDrawIndex = 0;
    mHidden = 0;
    mSequenceFrames = 0;
    mIsClearingWings = 0;
    mSkipMove = 0;
    mHasWings = 0;
    mSpinByFacing = 1;
    mIsSetup = 1;
    if (kind == 0x54) {
        mMainTileContact.SetBoundsFromObject(this, &gGoombaTopBounds, &gParagoombaUndersideBounds, &gGoombaSideBounds,
                                             NULL);
        mFacingFrames = 0;
        mGroundContactCount = 0;
        SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_FACING_MOVE3), 0);
        mHasWings = 1;
    } else {
        if (mIsSmall != 0) {
            mMainTileContact.SetBoundsFromObject(this, &gSmallGoombaTopBounds, NULL, &gSmallGoombaSideBounds, NULL);
        } else {
            mMainTileContact.SetBoundsFromObject(this, &gGoombaTopBounds, NULL, &gGoombaSideBounds, NULL);
        }
        if (mIsSmall != 0) {
            SetCurrentFunc(&Goomba::AdvanceDefaultMove, 0);
        } else if ((initWord & 0xf) == 1) {
            if (coop_rules_slots() == 1) {
                mFallingTopBounds.mFlags = TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
                mFallingTopBounds.mFirst = 0;
                mFallingTopBounds.mSecond = 0;
                mMainTileContact.SetBoundsFromObject(this, &mFallingTopBounds, NULL, &gGoombaSideBounds, NULL);
            }
            SetCurrentFunc(&Goomba::AdvanceSpinFall, 0);
        } else if ((initWord & 0xf) == 2) {
            mDirection = (initWord >> 4) & 0xf;
            mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~0x10;
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_TO_TARGET), 0);
        } else {
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_DEFAULT_MOVE4), 0);
        }
    }
    return 1;
}

BOOL Goomba::AdvanceNormalState() {
    if (mUnk_43c != 0) {
        mUnk_43c = mUnk_43c - 1;
    }
    AdvanceCurrentFuncOrDefault(0);
    BOOL isLinkSession = gLinkSessionKind != 0;
    if (isLinkSession) {
        Vector centerPos = ComputeVectorSum(mPos, mCenterOffset);
        if (IsSolidAtWrappedPosition(centerPos.x, centerPos.y)) {
            BurstAndRequestEnd();
            return TRUE;
        }
    }
    RequestEndIfOutOfBounds(0);
    if (mReflectTimer != 0) {
        mReflectTimer = mReflectTimer - 1;
    }
    return TRUE;
}

s32 Goomba::DrawObject() {
    Vector position(mPos);
    Rotation rotation(mRotation);
    CallWrapPositionFunc(&position, &rotation, 1);
    u8 drawFlags = 0;
    if (mFacing != FACING_RIGHT) {
        drawFlags = 1;
    }
    u8 extraDrawFlags;
    if (IsGoombaFuncEqual(&mCurrentFunc, &Goomba::AdvanceToTarget) != 0 && mDefeated == 0) {
        extraDrawFlags = 0x20;
    } else {
        extraDrawFlags = ComputeStateDrawFlags(0);
    }
    s32 imageSetOffset;
    PlaneVector drawScale(0x1000, 0x1000);
    drawFlags |= extraDrawFlags;
    if (mIsSmall != 0) {
        drawScale.mX = 0x880;
        drawScale.mY = 0x880;
    }
    RotationCenter rotationCenter;
    rotationCenter.mCenterY = -8;
    rotationCenter.mCenterX = imageSetOffset = 0;
    if (mHasWings == 1) {
        imageSetOffset = 14;
    }
    if (mHidden != 0) {
        return 1;
    }
    AddMainOamEntriesScrolled(gGoombaDrawEntries[mDrawIndex + imageSetOffset], position.x, position.y, drawFlags, 0, 3,
                              &drawScale, rotation.mAngleX, &rotationCenter, 0);
    if (gWrapLevel == 1) {
        BOOL shifted = FALSE;
        if (position.x < 0x10000) {
            position.x = position.x + 0x100000;
            shifted = TRUE;
        } else if (position.x > 0xf0000) {
            position.x = position.x - 0x100000;
            shifted = TRUE;
        }
        if (shifted != 0) {
            AddMainOamEntriesScrolled(gGoombaDrawEntries[mDrawIndex + imageSetOffset], position.x, position.y,
                                      drawFlags, 0, 3, &drawScale, rotation.mAngleX, &rotationCenter, 2);
        }
    }
    return 1;
}

void Goomba::NotifyEndRequested() {}

s32 Goomba::Release() {
    return 1;
}
