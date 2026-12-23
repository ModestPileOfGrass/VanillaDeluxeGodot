#include "ov069/gorem.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "signed_word_pair.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "autoload_2/approach_target_values.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov069/common.h"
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
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/line_attachment.h"
#include "main/frame_counter.h"
#include "autoload_3/sound_request_state_and_build_time_text.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "model_material_set.h"
#include "timing.h"
#include "main/sound_ids.h"

enum {
    HANDLER_ADVANCE_UNTIL_PLAYER_NEAR,
    HANDLER_ADVANCE_WHILE_PLAYER_NEAR,
    HANDLER_ADVANCE_CROUCH_THEN_LEAP,
};

GoremFn gUntilPlayerNearFuncEntry = Gorem::HandlerFor(HANDLER_ADVANCE_UNTIL_PLAYER_NEAR);
GoremFn gWhilePlayerNearFuncEntry = Gorem::HandlerFor(HANDLER_ADVANCE_WHILE_PLAYER_NEAR);
GoremFn gCrouchThenLeapFuncEntry = Gorem::HandlerFor(HANDLER_ADVANCE_CROUCH_THEN_LEAP);
GoremFn gLeapFuncEntry = &Gorem::AdvanceLeap;
GoremFn gLandAnimationFuncEntry = &Gorem::AdvanceLandAnimation;
GoremFn gHoldThenMatchFacingFuncEntry = &Gorem::AdvanceHoldThenMatchFacing;
const s32 gDropKindByIndex[5] = {0, 0, 1, 3, 0};
GoremFn gStrideFuncEntry = &Gorem::AdvanceStride;
GoremFn gFlipFacingAndRotateFuncEntry = &Gorem::AdvanceFlipFacingAndRotate;
GoremFn gRotateToZeroFuncEntry = &Gorem::AdvanceRotateToZero;
const s32 gMoveAwayRangeX[2] = {0x9000, 0xb000};
GoremFn gReverseAnimationFuncEntry = &Gorem::AdvanceReverseAnimation;
GoremFn gHoldAfterHeadRemovedFuncEntry = &Gorem::AdvanceHoldAfterHeadRemoved;
const s32 gGoremNodeHeadBoundsOffsetsY[5] = {0x6000, 0x14000, 0x24000, 0x34000, 0x44000};
const s32 gStrideSpeedX[2] = {0x1000, -0x1000};
const s32 gGoremFixedHeadBoundsOffsetsY[5] = {0x3000, 0x14000, 0x24000, 0x34000, 0x44000};
ProcessKindRecord gGoremRecord = {{CreateGorem, 0x103, 0x90}, LoadGoremFiles};
AngleLineRecord gGoremAngleLineRecord = {0, 0, 0x18000, 0xc000, -0xc000, 0, 0};
const ColliderParams gGoremColliderParams = {0, 0, 0, 0, 4, 0, 0x93, 0xfffe, 0, ResolveEnemyOrPlayerContact};
// PORT: two numbers in the original, but it is used as a TileBoundsRecord: the rest are those of gDropKindByIndex.
const s32 gGoremTopBounds[7] = {0, 0, 0, 0, 1, 3, 0};
inline GoremFn Gorem::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_CROUCH_THEN_LEAP ? &Gorem::AdvanceCrouchThenLeap
           : use == HANDLER_ADVANCE_UNTIL_PLAYER_NEAR ? &Gorem::AdvanceUntilPlayerNear
           : &Gorem::AdvanceWhilePlayerNear;
}
const s32 gLeapSpeedX[2] = {0x1200, -0x1200};
Process *CreateGorem() {
    return new Gorem;
}

BOOL LoadGoremFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GOREM_BODY_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GOREM_HEAD1_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GOREM_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GOREM_NSBTP, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_GOREM_HEAD_NSBTP, 0);
    return TRUE;
}

BOOL Gorem::SetCurrentFunc(GoremFn *newFuncEntry) {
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

void Gorem::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gUntilPlayerNearFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Gorem::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    Collider *contactCollider = collider;
    Gorem *gorem = (Gorem *) contactCollider->mOwner;
    u8 shouldAddClampedPosX;
    s32 halfOverlapRow = contactCollider->mHalfOverlapRows[0];
    s32 halfOverlapColumn = contactCollider->mHalfOverlapColumns[0];
    s32 absDoubledOverlapRow;
    if (gorem->mHeadsRemaining == 0 && halfOverlapRow < 0) {
        absDoubledOverlapRow = halfOverlapRow * 2;
        if (absDoubledOverlapRow < 0) {
            absDoubledOverlapRow = -absDoubledOverlapRow;
        }
        if (absDoubledOverlapRow < 0x8000) {
            if (reactiveObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
                RequestStomp(reactiveObject);
            }
            return;
        }
    }
    shouldAddClampedPosX = 0;
    absDoubledOverlapRow = halfOverlapRow * 2;
    if (absDoubledOverlapRow < 0) {
        absDoubledOverlapRow = -absDoubledOverlapRow;
    }
    if (absDoubledOverlapRow < 0x8000) {
        if (gorem->mVelocity.y < 0) {
            if (GetBlueShellSlideKind(reactiveObject) != 1) {
                reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
            }
        } else {
            shouldAddClampedPosX++;
        }
    } else {
        shouldAddClampedPosX++;
    }
    gorem->mPlayerContactResolved = 1;
    if (shouldAddClampedPosX == 0) {
        return;
    }
    SlotPlayer *slotPlayer = reactiveObject;
    slotPlayer->mMoveSpeed = 0;
    TryAddClampedPosX(slotPlayer, -halfOverlapColumn * 2);
}

void Gorem::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {
    s32 halfOverlapColumn = mCollider.mHalfOverlapColumns[4];
    u8 facing = mFacing;
    if ((facing == 1 && halfOverlapColumn > 0) || (facing == 0 && halfOverlapColumn < 0)) {
        GoremFn *currentFuncEntry = mCurrentFuncEntry;
        BOOL isStrideEntry = currentFuncEntry == &gStrideFuncEntry;
        if (isStrideEntry) {
            SetCurrentFunc(&gRotateToZeroFuncEntry);
        }
    }
}

void Gorem::ReactToStomp() {
    Vector raisedPos(mPos);
    raisedPos.y += 0x10000;
    CreateEmitters118To120At(raisedPos);
    CreateDropFromIndex();
    mAngleLine.RemoveFromList();
    mCollider.RemoveFromColliderList();
    RequestEndAndAdjustEntry(1);
}

void Gorem::ReactToGiantContact() {
    RemoveAllHeads();
    if (mHeadsRemaining == 0) {
        mAngleLine.RemoveFromList();
    } else {
        mHeadBounds.RemoveFromList();
    }
    AddGaugeValueClamped(mOwnerSlot, 10);
    ReactiveObject::ReactToBlueShellSlide();
}

void Gorem::ReactToGroundPoundDive() {}

void Gorem::ReactToProjectile() {}

void Gorem::ReactToBlueShellSlide() {
    if (mHeadsRemaining == 0) {
        mAngleLine.RemoveFromList();
    } else {
        mHeadBounds.RemoveFromList();
    }
    ReactiveObject::ReactToBlueShellSlide();
}

void Gorem::StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadValue) {
    mAngleLine.RemoveFromList();
    mHeadBounds.RemoveFromList();
    ReactiveObject::StartDefeatedFlight(velocityX, velocityY, verticalAcceleration, unreadValue);
}

void Gorem::RemoveAllHeads() {
    u16 headCount = mHeadsRemaining;
    if (headCount == 0) {
        return;
    }
    s32 baseHeight = mNodePos.y - 0x8000 + mHeadOffsetY;
    while (headCount != 0) {
        s32 stackOffset = headCount << 12;
        AddBreakTransientAndScore(mPos.x - 0x8000, baseHeight + MUL_FIXED12_ROUNDED(stackOffset, 0x10000), 2, 1, 0,
                                  mOwnerSlot, 0);
        headCount--;
    }
    mHeadsRemaining = 0;
    mHeadBounds.RemoveFromList();
    mAngleLine.SetupFromRecord(this, &gGoremAngleLineRecord, &mScale);
    mAngleLine.mCarryByMovement = 1;
    mAngleLine.AddToList();
    mHeadBounds.RemoveFromList();
}

void Gorem::CreateDropFromIndex() {
    if (mDropIndex == 0) {
        return;
    }
    Vector dropPos(mPos.x, mPos.y + 0x10000, 0);
    CreateContentObjectBySlotSide(&dropPos, gDropKindByIndex[mDropIndex], mOwnerSlot, 0x30000000, 1, 0);
}

void RequestRemoveHeadOnContact(Gorem *gorem, SlotPlayer *slotPlayer) {
    BOOL isGroupOne = slotPlayer->mGroup == 1;
    if (isGroupOne == 0) {
        return;
    }
    gorem->mPlayerContactTimer = 8;
    s8 power = slotPlayer->mPower;
    if (power == 4) {
        return;
    }
    if ((slotPlayer->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
        if (power == 0) {
            gorem->mRemoveHeadRequest = 0x10;
        } else {
            gorem->mRemoveHeadRequest = 1;
        }
        gorem->mOwnerSlot = slotPlayer->mOwnerSlot;
        GoremFn *currentFuncEntry = gorem->mCurrentFuncEntry;
        BOOL isLeapEntry = currentFuncEntry == &gLeapFuncEntry;
        if (isLeapEntry) {
            gorem->mVelocity.y = -0x2000;
        }
    } else if (power == 3) {
        gorem->mRemoveHeadRequest = 1;
        gorem->mOwnerSlot = slotPlayer->mOwnerSlot;
    }
}

void RequestRemoveAllHeadsOnContact(Gorem *gorem, SlotPlayer *slotPlayer) {
    BOOL isGroupOne = slotPlayer->mGroup == 1;
    if (isGroupOne == 0) {
        return;
    }
    s8 power = slotPlayer->mPower;
    if (power == 3) {
        gorem->mRemoveAllHeadsRequested = GOREM_REMOVE_ALL_HEADS_GIANT;
    } else if (power == 5) {
        if (GetBlueShellSlideKind(slotPlayer) != 0) {
            gorem->mRemoveAllHeadsRequested = GOREM_REMOVE_ALL_HEADS_BLUE_SHELL_SLIDE;
        }
    }
}

void Gorem::RemoveHeadOnRequest() {
    s32 headHeight;
    if (mRemoveAllHeadsRequested != 0) {
        RemoveAllHeads();
    }
    if (mRemoveHeadTimer != 0) {
        return;
    }
    if (mPlayerContactTimer != 0) {
        SlotPlayer *slotPlayer = GetObjectBySlot(gCurrentSlot);
        if ((slotPlayer->mMainTileContact.mContactFlags & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
            if (mVelocity.y > 0) {
                mVelocity.y = -0x2000;
            }
        }
    }
    if (mRemoveHeadRequest == 0) {
        return;
    }
    if (mHeadsRemaining == 0) {
        return;
    }
    mHeadsRemaining--;
    mRemoveHeadTimer = mRemoveHeadRequest;
    s32 countShifted = mHeadsRemaining << 12;
    s32 headOffset = mHeadOffsetY + (mNodePos.y - mPos.y);
    headOffset += MUL_FIXED12_ROUNDED(countShifted, 0x10000);
    headOffset -= 0x8000;
    headHeight = mPos.y;
    headHeight += headOffset;
    AddBreakTransientAndScore(mPos.x - 0x8000, headHeight, 2, 1, 0, mOwnerSlot, 0);
    GoremFn *entryBefore = mCurrentFuncEntry;
    BOOL isNearEntry = entryBefore == &gWhilePlayerNearFuncEntry;
    if (!isNearEntry) {
        BOOL isCrouchEntry = entryBefore == &gCrouchThenLeapFuncEntry;
        if (!isCrouchEntry) {
            BOOL isLeapEntry = entryBefore == &gLeapFuncEntry;
            if (!isLeapEntry) {
                SetCurrentFunc(&gHoldAfterHeadRemovedFuncEntry);
            }
        }
    }
    if (mHeadsRemaining == 0) {
        mHeadBounds.RemoveFromList();
        mAngleLine.SetupFromRecord(this, &gGoremAngleLineRecord, &mScale);
        mAngleLine.mCarryByMovement = 1;
        mAngleLine.AddToList();
    }
    GoremFn *entryAfter = mCurrentFuncEntry;
    BOOL isFirstEntry = entryAfter == &gUntilPlayerNearFuncEntry;
    if (isFirstEntry) {
        RefreshHeadBoundsFixed();
    } else {
        RefreshHeadBoundsFromNode();
    }
}

void Gorem::EndIfPlayerCrushes() {
    u8 crusherCount = 0;
    LineAttachment *contact = mAngleLine.mFirstRider;
    while (contact != NULL) {
        SlotPlayer *player = (SlotPlayer *) contact->mOwner;
        if (player->mGroup == 1) {
            mPlayerContactTimer = 8;
            s8 power = player->mPower;
            if (power != 4) {
                if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                    if (mRemoveHeadTimer == 0) {
                        crusherCount++;
                        mOwnerSlot = player->mOwnerSlot;
                    }
                } else if (power == 3) {
                    crusherCount++;
                    mOwnerSlot = player->mOwnerSlot;
                }
            }
        }
        contact = contact->mNextObject;
    }
    if (crusherCount == 0) {
        return;
    }
    if (mHeadsRemaining != 0) {
        return;
    }
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    Vector raisedPos(mPos);
    raisedPos.y += 0x10000;
    CreateEmitters118To120At(raisedPos);
    CreateDropFromIndex();
    mAngleLine.RemoveFromList();
    mCollider.RemoveFromColliderList();
    RequestEndAndAdjustEntry(1);
}

void Gorem::RefreshHeadBoundsFixed() {
    u16 headCount = mHeadsRemaining;
    if (headCount != 0) {
        mHeadBoundsRecord.mLeft = -0x8000;
        s32 countShifted = mHeadsRemaining << 12;
        mHeadBoundsRecord.mTop = MUL_FIXED12_ROUNDED(countShifted, 0x10000) + 0x10000;
        mHeadBoundsRecord.mRight = 0x8000;
        mHeadBoundsRecord.mBottom = 0x10000;
        mHeadBounds.InitFromRecord(this, &mHeadBoundsRecord, 0, 0, &mScale);
        s32 countShiftedSecond = mHeadsRemaining << 12;
        mSideBounds.mSecond = MUL_FIXED12_ROUNDED(countShiftedSecond, 0x10000) + 0xc000;
    } else {
        mAngleLine.SetScaledSideOffset(mNodePos.y - mPos.y + gGoremFixedHeadBoundsOffsetsY[headCount], mScale.y);
        mSideBounds.mSecond = 0x10000;
    }
}

void Gorem::RefreshHeadBoundsFromNode() {
    u16 headCount = mHeadsRemaining;
    if (headCount != 0) {
        s32 countShifted = headCount << 12;
        s32 boundsBase = mHeadOffsetY + (mNodePos.y - mPos.y);
        mHeadBoundsRecord.mTop = boundsBase + MUL_FIXED12_ROUNDED(countShifted, 0x10000);
        mHeadBoundsRecord.mBottom = boundsBase;
        mHeadBounds.InitFromRecord(this, &mHeadBoundsRecord, 0, 0, &mScale);
        s32 countShiftedSecond = mHeadsRemaining << 12;
        mSideBounds.mSecond = MUL_FIXED12_ROUNDED(countShiftedSecond, 0x10000) + 0xc000;
    } else {
        mAngleLine.SetScaledSideOffset(mNodePos.y - mPos.y + gGoremNodeHeadBoundsOffsetsY[headCount], mScale.y);
        mSideBounds.mSecond = 0x10000;
    }
}

BOOL Gorem::AdvanceRotationIfRotating() {
    if (mRotatingToLimit != 0) {
        if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
            mRotatingToLimit = 0;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Gorem::IsPlayerNear(s32 rangeHorizontal, s32 rangeVertical) {
    Vector *playerPos = &GetCurrentSlotObject()->mPos;
    s32 playerHorizontal = playerPos->x;
    s32 playerVertical = playerPos->y;
    s32 distanceHorizontal = playerHorizontal - mPos.x;
    distanceHorizontal = distanceHorizontal < 0 ? -distanceHorizontal : distanceHorizontal;
    s32 distanceVertical = playerVertical - mPos.y;
    Vector positionCopy = mPos;
    if (distanceHorizontal < rangeHorizontal) {
        if ((distanceVertical < 0 ? -distanceVertical : distanceVertical) < rangeVertical) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Gorem::IsPlayerContactRecent() {
    return mPlayerContactTimer != 0;
}

BOOL Gorem::TryBoostOnContact(s32 applyBoost) {
    if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
        if (gSeqVariables[2] > 0) {
            if (applyBoost != 0) {
                GoremFn *entry = mCurrentFuncEntry;
                BOOL isFirstEntry = entry == &gUntilPlayerNearFuncEntry;
                if (isFirstEntry && mPlayerContactTimer == 0) {
                    mVelocity.y = 0x4000;
                } else {
                    mVelocity.y = 0x6000;
                }
                if (mHeadsRemaining == 0) {
                    mAngleLine.mLineFlags |= POINT_LINE_FLAG_DEEP_SNAP;
                }
                CreateEmitterAt(0xa0, &mPos);
                mAirborne = 1;
            }
            return TRUE;
        }
    }
    return FALSE;
}

void Gorem::CreateLandingEmitterIfAirborne() {
    if (mAirborne == 0) {
        return;
    }
    CreateEmitterAt(0xa0, &mPos);
    mAirborne = 0;
    if (mHeadsRemaining == 0) {
        mAngleLine.mLineFlags &= ~POINT_LINE_FLAG_DEEP_SNAP;
    }
}

void Gorem::EnterCrouchStateOnContact() {
    if (mPlayerContactTimer == 0) {
        return;
    }
    SetCurrentFunc(&gCrouchThenLeapFuncEntry);
    mModel.mFrameIndexCounter.mFramePosition = 0;
}

void Gorem::StartMoveAwayFromPlayerOnContact() {
    SlotPlayer *playerObject;
    s32 distance;
    s32 playerCenter;
    s8 playerPower;
    s32 rangeIndex;
    Vector *playerPos;

    if (mHeadsRemaining == 0) {
        return;
    }
    if (mPlayerContactResolved == 0) {
        return;
    }
    playerObject = GetCurrentSlotObject();
    playerPos = &playerObject->mPos;
    playerCenter = playerPos->x + playerObject->mCollider.mParams.mOffsetX;
    playerPower = playerObject->mPower;
    rangeIndex = 0;
    if (playerPower == 3) {
        return;
    }
    if (playerPower != 4) {
        rangeIndex = 1;
    }
    if (mPos.y - 0x4000 >= playerPos->y) {
        return;
    }
    distance = playerCenter - mPos.x;
    if (distance < 0) {
        distance = -distance;
    }
    if (distance > gMoveAwayRangeX[rangeIndex]) {
        return;
    }
    if (playerCenter > mPos.x) {
        mVelocity.x = -0x4000;
    } else {
        mVelocity.x = 0x4000;
    }
    mSpeedPerCall = 0x200;
    mTargetVelocity.x = 0;
}

BOOL Gorem::AdvanceUntilPlayerNear() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
        mVelocity.x = 0;
    } else if (step != -1) {
        if (mNearSwitchTimer != 0) {
            mNearSwitchTimer--;
        }
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0 && mNearSwitchTimer == 0) {
            if (IsPlayerNear(0x50000, 0x60000) != 0) {
                SetCurrentFunc(&gWhilePlayerNearFuncEntry);
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        StartMoveAwayFromPlayerOnContact();
        RefreshHeadBoundsFixed();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceWhilePlayerNear() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(2, 0, 0x800, 0);
    } else if (step != -1) {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0 && mPlayerContactTimer == 0) {
            if (TryBoostOnContact(0) != 0) {
                SetCurrentFunc(&gCrouchThenLeapFuncEntry);
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        if (IsPlayerNear(0x50000, 0x60000) == 0) {
            GoremFn *entryForReturn = mCurrentFuncEntry;
            BOOL isNearEntry = entryForReturn == &gWhilePlayerNearFuncEntry;
            if (isNearEntry) {
                SetCurrentFunc(&gUntilPlayerNearFuncEntry);
            }
        }
        if (mPlayerContactTimer != 0) {
            GoremFn *entryForContact = mCurrentFuncEntry;
            BOOL isNearEntrySecond = entryForContact == &gWhilePlayerNearFuncEntry;
            if (isNearEntrySecond) {
                SetCurrentFunc(&gCrouchThenLeapFuncEntry);
            }
        }
        StartMoveAwayFromPlayerOnContact();
        StartSoundIdUnlessRunning(SE_EMY_GOREM_APP, &mPos);
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceCrouchThenLeap() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        mIsLeapForced = 0;
        if (mPlayerContactTimer == 0) {
            mModel.mFrameIndexCounter.mFramePosition = mModel.mFrameIndexCounter.GetFrameCount() << 12;
            mIsLeapForced = 1;
        }
        RefreshHeadBoundsFromNode();
    } else if (step == -1) {
        mIsLeapForced = 0;
    } else {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u8 airborneAtLanding = 0;
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            airborneAtLanding = mAirborne;
            CreateLandingEmitterIfAirborne();
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            TryBoostOnContact(1);
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mColliderBox.mFlags = 0;
                mColliderBox.mFirst = (((s64) mScale.y * 0xc000 + 0x800) >> 12);
                mColliderBox.mSecond = (((s64) mScale.x * 0x8000 + 0x800) >> 12);
                mColliderBox.mThird = (((s64) mScale.y * 0xc000 + 0x800) >> 12);
                mCollider.mParams.mOffsetX = mColliderBox.mFlags;
                mCollider.mParams.mOffsetY = mColliderBox.mFirst;
                mCollider.mParams.mHalfWidth = mColliderBox.mSecond;
                mCollider.mParams.mHalfHeight = mColliderBox.mThird;
                if (mIsLeapForced != 0) {
                    SetCurrentFunc(&gLeapFuncEntry);
                } else if (mPlayerContactTimer != 0 || airborneAtLanding != 0 || mAirborne == 0) {
                    SetCurrentFunc(&gHoldThenMatchFacingFuncEntry);
                    mHoldTimer = 4;
                } else {
                    SetCurrentFunc(&gLeapFuncEntry);
                }
            } else {
                StartSoundIdUnlessRunning(SE_EMY_GOREM_APP, &mPos);
            }
        }
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceLeap() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        mRotatingToLimit = 1;
        mVelocity.x = gLeapSpeedX[mFacing];
        mVelocity.y = 0x6000;
        CreateEmitterAt(0xa0, &mPos);
        StartSoundId(SE_EMY_GOREM_JUMP, &mPos);
        if (mHeadsRemaining == 0) {
            mAngleLine.mLineFlags |= POINT_LINE_FLAG_DEEP_SNAP;
        }
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.x = 0;
            mVelocity.y = 0;
            SetCurrentFunc(&gLandAnimationFuncEntry);
            CreateEmitterAt(0xa0, &mPos);
            if (mHeadsRemaining == 0) {
                mAngleLine.mLineFlags &= ~POINT_LINE_FLAG_DEEP_SNAP;
            }
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        AdvanceRotationIfRotating();
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceLandAnimation() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                if (mPlayerContactTimer != 0) {
                    SetCurrentFunc(&gHoldThenMatchFacingFuncEntry);
                    mHoldTimer = 0x80;
                } else {
                    SetCurrentFunc(&gReverseAnimationFuncEntry);
                }
            }
        }
        AdvanceRotationIfRotating();
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceHoldThenMatchFacing() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(4, 0, 0x800, 0);
        mVelocity.x = 0;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (mHoldTimer != 0) {
                mHoldTimer--;
            }
            if (mHoldTimer == 0) {
                SlotPlayer *nearestPlayer = FindNearestSlotObject(NULL, NULL);
                u8 playerFacing = nearestPlayer->mFacing;
                if (playerFacing == mFacing && mRotation.mAngleY != 0) {
                    SetCurrentFunc(&gStrideFuncEntry);
                } else {
                    SetCurrentFunc(&gFlipFacingAndRotateFuncEntry);
                    mFacing = playerFacing;
                }
            }
        }
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceStride() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(5, 0, 0x1000, 0);
        mVelocity.x = gStrideSpeedX[mFacing];
        mVelocity.y = 0;
        mLastFootstepFrame = 0;
        mStrideTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x1f) + 0x30;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        BOOL blocked = FALSE;
        if (mMainTileContact.RefreshTopContactWithLine() == 0) {
            blocked = TRUE;
            mPos.x = mPrevPos.x;
        } else {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            blocked = TRUE;
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (mStrideTimer != 0) {
                mStrideTimer--;
            }
            if (IsPlayerContactRecent() == 0) {
                SetCurrentFunc(&gRotateToZeroFuncEntry);
            }
            if (blocked != 0) {
                GoremFn *entryForWall = mCurrentFuncEntry;
                BOOL isStrideEntry = entryForWall == &gStrideFuncEntry;
                if (isStrideEntry) {
                    SetCurrentFunc(&gRotateToZeroFuncEntry);
                }
            } else if (mStrideTimer == 0) {
                GoremFn *entryForTimer = mCurrentFuncEntry;
                BOOL isStrideEntrySecond = entryForTimer == &gStrideFuncEntry;
                if (isStrideEntrySecond) {
                    SetCurrentFunc(&gHoldThenMatchFacingFuncEntry);
                    mHoldTimer = 0x10;
                }
            }
            s32 animationFrame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
            if (animationFrame == 0x1000 || animationFrame == 0xd000) {
                if (mLastFootstepFrame != animationFrame) {
                    StartSoundId(SE_EMY_GOREM_FOOT, &mPos);
                    mLastFootstepFrame = animationFrame;
                }
            }
        }
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceFlipFacingAndRotate() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mFacing = mFacing ^ 1;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if ((mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
                SetCurrentFunc(&gStrideFuncEntry);
                mStrideTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x1f) + 0x30;
            }
        }
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceRotateToZero() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if (ApproachTargetAngle(&mRotation.mAngleY, 0, 0x400) != 0 &&
            (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            SetCurrentFunc(&gReverseAnimationFuncEntry);
        }
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceReverseAnimation() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mModel.StartAnimation(3, 0x40000000, -0x800, mModel.mFrameIndexCounter.GetFrameCount());
        mColliderBox.mFlags = 0;
        mColliderBox.mFirst = (((s64) mScale.y * 0x8000 + 0x800) >> 12);
        mColliderBox.mSecond = (((s64) mScale.x * 0x8000 + 0x800) >> 12);
        mColliderBox.mThird = (((s64) mScale.y * 0x8000 + 0x800) >> 12);
        mCollider.mParams.mOffsetX = mColliderBox.mFlags;
        mCollider.mParams.mOffsetY = mColliderBox.mFirst;
        mCollider.mParams.mHalfWidth = mColliderBox.mSecond;
        mCollider.mParams.mHalfHeight = mColliderBox.mThird;
        StartSoundId(SE_EMY_GOREM_BLOCK, &mPos);
        mAnimationHoldTimer = 8;
    } else if (step != -1) {
        if (mAnimationHoldTimer != 0) {
            mAnimationHoldTimer--;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
            CreateLandingEmitterIfAirborne();
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && (mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
            GoremFn *entry = mCurrentFuncEntry;
            BOOL isReverseEntry = entry == &gReverseAnimationFuncEntry;
            if (isReverseEntry) {
                SetCurrentFunc(&gUntilPlayerNearFuncEntry);
                mNearSwitchTimer = 0x18;
            }
        }
        RefreshHeadBoundsFromNode();
        if (mAnimationHoldTimer == 0) {
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Gorem::AdvanceHoldAfterHeadRemoved() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        mHoldTimer = 0x30;
        mUnk_6fc = 0;
    } else if (step == -1) {
        mScale.y = 0x1000;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mMainTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mHoldTimer != 0) {
            mHoldTimer--;
        }
        if (mHoldTimer == 0) {
            if (mRotation.mAngleY == gFacingAngleY[0] || mRotation.mAngleY == gFacingAngleY[1]) {
                SlotPlayer *nearestPlayer = FindNearestSlotObject(NULL, NULL);
                if (nearestPlayer->mFacing == mFacing) {
                    SetCurrentFunc(&gStrideFuncEntry);
                } else {
                    SetCurrentFunc(&gFlipFacingAndRotateFuncEntry);
                }
            } else {
                u8 savedFacing = mFacing;
                SetCurrentFunc(&gFlipFacingAndRotateFuncEntry);
                mFacing = savedFacing;
            }
        }
        RefreshHeadBoundsFromNode();
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Gorem::AdvanceDefeatedFlightState() {
    AdvanceVelocityY();
    AdvancePosByVelocity();
    AdvanceVisualsAfterMove();
    RequestEndIfOutOfBounds(((u32) (mFlags & REACTIVE_FLAG_NO_BOUNDS_END) << 15) >> 16);
    return TRUE;
}

BOOL Gorem::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdData = FindSlotFileData(FILE_ENEMY_GOREM_BODY_NSBMD);
    NNSG3dResFileHeader *nsbcaData = FindSlotFileData(FILE_ENEMY_GOREM_NSBCA);
    if (mModel.TryInitModelAndAnm(nsbmdData, nsbcaData, 0, 0, 0) == 0) {
        return FALSE;
    }
    if (mGoremHead1Nsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_GOREM_HEAD1_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    if (mGoremNsbtp.InitAnimationObjectAndCounter(&mModel.mRenderObject, FindSlotFileData(FILE_ENEMY_GOREM_NSBTP), 0,
                                                  mModel.mTextureResource) == 0) {
        return FALSE;
    }
    return mGoremHeadNsbtp.InitAnimationObjectAndCounter(&mGoremHead1Nsbmd.mRenderObject,
                                                         FindSlotFileData(FILE_ENEMY_GOREM_HEAD_NSBTP), 0,
                                                         mGoremHead1Nsbmd.mTextureResource) != 0;
}

s32 Gorem::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xc0, gProcessHeap) == 0) {
        return FALSE;
    }
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mModel.mModelResource, 1, 0x400);
    CombineOrClearAllMaterialFlags(mGoremHead1Nsbmd.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mGoremHead1Nsbmd.mModelResource, 1, 0x400);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    u32 creationValue = mCreationParam;
    mDropIndex = (creationValue >> 8) & 0xf;
    u8 frameIndex = (creationValue >> 4) & 0xf;
    if (frameIndex >= 2) {
        frameIndex = 1;
    }
    mGoremNsbtp.SetFrameIndex(frameIndex);
    mGoremHeadNsbtp.SetFrameIndex(1);
    mHeadsRemaining = creationValue & 0xf;
    if (mHeadsRemaining == 0) {
        mHeadsRemaining = 1;
    }
    mHeadOffsetY = 0x4000;
    mHeadBoundsRecord.mLeft = -0x8000;
    s32 countShifted = mHeadsRemaining << 12;
    mHeadBoundsRecord.mTop = MUL_FIXED12_ROUNDED(countShifted, 0x10000) + 0x10000;
    mHeadBoundsRecord.mRight = 0x8000;
    mHeadBoundsRecord.mBottom = 0x10000;
    mHeadBoundsRecord.mTopContactFunc = RequestRemoveHeadOnContact;
    mHeadBoundsRecord.mUndersideContactFunc = NULL;
    mHeadBoundsRecord.mSideContactFunc = (BoundsContactFn) RequestRemoveAllHeadsOnContact;
    mHeadBounds.InitFromRecord(this, &mHeadBoundsRecord, 0, 0, &mScale);
    mHeadBounds.AddToList();
    mSideBounds.mFlags = 1;
    mSideBounds.mFirst = 0x8000;
    s32 countShiftedSecond = mHeadsRemaining << 12;
    mSideBounds.mSecond = MUL_FIXED12_ROUNDED(countShiftedSecond, 0x10000) + 0xc000;
    mSideBounds.mThird = 0xc000;
    mMainTileContact.SetBoundsFromObject(this, (const TileBoundsRecord *) gGoremTopBounds, NULL,
                                         (TileBoundsRecord *) &mSideBounds, NULL);
    mCollider.SetupCollider(this, &gGoremColliderParams, 0);
    mCollider.AddToColliderList();
    mColliderBox.mFlags = 0;
    mColliderBox.mFirst = (((s64) mScale.y * 0x8000 + 0x800) >> 12);
    mColliderBox.mSecond = (((s64) mScale.x * 0x8000 + 0x800) >> 12);
    mColliderBox.mThird = (((s64) mScale.y * 0x8000 + 0x800) >> 12);
    mCollider.mParams.mOffsetX = mColliderBox.mFlags;
    mCollider.mParams.mOffsetY = mColliderBox.mFirst;
    mCollider.mParams.mHalfWidth = mColliderBox.mSecond;
    mCollider.mParams.mHalfHeight = mColliderBox.mThird;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = -0x1000;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x10000;
    mCenterOffset.z = 0;
    mVerticalAcceleration = -0x400;
    mEndBoundsSize.mX = 0x80;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x40;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mRotatingToLimit = 0;
    mStrideTimer = 0;
    mHoldTimer = 0;
    mNearSwitchTimer = 0;
    mRemoveHeadTimer = 0;
    mRemoveHeadRequest = 0;
    mPlayerContactTimer = 0;
    mUnk_6e4 = 1;
    mAirborne = 0;
    mRemoveAllHeadsRequested = 0;
    mPlayerContactResolved = 0;
    mRotation.mAngleY = 0;
    SetCurrentFunc(&gUntilPlayerNearFuncEntry);
    return TRUE;
}

BOOL Gorem::AdvanceNormalState() {
    if (mRemoveHeadTimer != 0) {
        mRemoveHeadTimer--;
    }
    if (mPlayerContactTimer != 0) {
        mPlayerContactTimer--;
    }
    GoremFn *currentFuncEntry = mCurrentFuncEntry;
    BOOL isLeapEntry = currentFuncEntry == &gLeapFuncEntry;
    if (!isLeapEntry) {
        BOOL isNearEntry = currentFuncEntry == &gWhilePlayerNearFuncEntry;
        if (!isNearEntry) {
            BOOL isCrouchEntry = currentFuncEntry == &gCrouchThenLeapFuncEntry;
            if (!isCrouchEntry) {
                BOOL isLandEntry = currentFuncEntry == &gLandAnimationFuncEntry;
                if (!isLandEntry) {
                    BOOL isHoldAfterHeadRemovedEntry = currentFuncEntry == &gHoldAfterHeadRemovedFuncEntry;
                    if (!isHoldAfterHeadRemovedEntry) {
                        if (TryBoostOnContact(1) != 0) {
                            EnterCrouchStateOnContact();
                        }
                    }
                }
            }
        }
    }
    if (mHeadsRemaining == 0) {
        EndIfPlayerCrushes();
    } else {
        RemoveHeadOnRequest();
    }
    AdvanceCurrentFuncOrDefault();
    if (mHeadsRemaining == 0) {
        mAngleLine.RefreshPointsFromOwner();
    } else {
        mHeadBounds.RefreshBounds();
    }
    RequestEndIfOutOfBounds(0);
    mRemoveHeadRequest = 0;
    mRemoveAllHeadsRequested = 0;
    mPlayerContactResolved = 0;
    return TRUE;
}

s32 Gorem::Release() {
    if (mHeadsRemaining == 0) {
        mAngleLine.RemoveFromList();
    } else {
        mHeadBounds.RemoveFromList();
    }
    return TRUE;
}

void Gorem::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(5, &mNodePos);
    if (mHeadsRemaining != 0) {
        Vector headPos = mNodePos;
        s32 headBaseY = headPos.y + mHeadOffsetY;
        headPos.y = headBaseY + mDrawOffset.mY;
        s32 headIndex = 0;
        while (headIndex < mHeadsRemaining) {
            WriteTranslationMatrix(&gScratchMatrix, headPos.x, headPos.y, headPos.z);
            ConcatRotationMatrixY(&gScratchMatrix, mRotation.mAngleY);
            ConcatRotationMatrixX(&gScratchMatrix, mRotation.mAngleX);
            ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
            mGoremHead1Nsbmd.mDrawMatrix = gScratchMatrix;
            mGoremHead1Nsbmd.DrawWithScale(&mScale);
            headPos.y += 0x10000;
            headIndex++;
        }
    }
}

