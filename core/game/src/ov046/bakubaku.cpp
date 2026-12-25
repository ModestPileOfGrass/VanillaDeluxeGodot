#include "coop.h"  // PORT: coop
#include "ov046/bakubaku.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "types.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/save_blocks.h"
#include "main/view_bounds_checks.h"
#include "neighbor_slope_rules.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/display_and_geometry_init.h"
#include "ov046/common.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL IsEitherInvulnerableTimerSet(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

BakubakuFn gBakubakuDefaultFuncEntry = &Bakubaku::AdvancePatrolUntilPlayerNear;
ProcessKindRecord gBakubakuRecord = {{CreateBakubaku, 0x70, 0x82}, LoadBakubakuFiles};
BakubakuFn gBakubakuTowardNearestFuncEntry = &Bakubaku::AdvanceTowardNearestUntilNear;
const s32 gBakubakuTargetVelocityXByPatrol[2] = {0x800, -0x800};
const s32 gBakubakuVelocityXByFacing[2] = {0x800, -0x800};
BakubakuFn gBakubakuSuckThenBiteFuncEntry = &Bakubaku::AdvanceSuckThenBite;
const s16 gBakubakuAngleYTable[2] = {0x4000, -0x4000};
BakubakuFn gBakubakuTowardOffsetFuncEntry = &Bakubaku::AdvanceTowardOffsetUntilTimerEnds;

const s16 gBakubakuRotateYawPerCallByFacing[2] = {0x200, -0x200};

static inline BOOL IsInvincibleTimerSet(s32 timer) {
    return timer != 0;
}

Process *CreateBakubaku(void) {
    return new Bakubaku();
}

BOOL LoadBakubakuFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BAKUBAKU_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BAKUBAKU_NSBCA, 0);
    return TRUE;
}

BOOL Bakubaku::SetCurrentFunc(BakubakuFn *newFuncEntry) {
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

void Bakubaku::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gBakubakuDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Bakubaku::UpdateScalePulse() {
    if (mScalePulseRemaining == 0) {
        mDrawScale.x = mScale.x;
        mDrawScale.y = mScale.y;
        mDrawScale.z = mScale.z;
        mScalePulse = 0x1000;
        return;
    }
    mScalePulseRemaining--;
    if (mScalePulseRemaining & 4) {
        mScalePulse += 0x100;
    } else {
        mScalePulse -= 0x100;
    }
}

void Bakubaku::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    if (mIsPlayerContactIgnored != 0) {
        return;
    }
    if (IsEitherInvulnerableTimerSet(otherObject)) {
        return;
    }
    if (GetBlueShellSlideKind(otherObject) == 1) {
        return;
    }
    otherObject->TryTakeDamage(this, 0, 0x4000, 0);
}

void Bakubaku::ReactToStomp() {}

s32 Bakubaku::ReactToHazard() {}

void Bakubaku::ReactToProjectile() {
    if (mIsPlayerAtNode != 0) {
        return;
    }
    if (mHasCaughtPlayer != 0) coop_let_out(mContactSlot);  // PORT: coop, the other one hit it
    mModel.StartAnimation(0, 0, 0x800, 0);
    mSecondCollider.RemoveFromColliderList();
    ReactiveObject::ReactToProjectile();
    mScalePulseRemaining = 0x18;
    mScalePulse = 0x1000;
}

void Bakubaku::AdvanceSlotMoveEntry(s32 entryIndex) {
    if (mMoveEntryTimer[entryIndex] != 0) {
        mMoveEntryTimer[entryIndex]--;
    }
    if (mMoveEntryTimer[entryIndex] != 0) {
        SlotPlayer *slotObject = GetObjectBySlot(mMoveEntrySlot[entryIndex]);
        slotObject->mMoveSpeed = mMoveEntrySpeedAndVelocityY[entryIndex].mX;
        slotObject->mVelocity.y = slotObject->mVelocity.y + mMoveEntrySpeedAndVelocityY[entryIndex].mY;
        return;
    }
    mMoveEntrySlot[entryIndex] = -1;
    mMoveEntryTimer[entryIndex] = 0;
}

void Bakubaku::AdvanceSlotMoveEntries() {
    if (mMoveEntrySlot[0] >= 0) {
        AdvanceSlotMoveEntry(0);
    }
    if (mMoveEntrySlot[1] >= 0) {
        AdvanceSlotMoveEntry(1);
    }
}

BOOL Bakubaku::IsSecondColliderInContact() {
    return (u16) (mSecondCollider.mContactCategoryBits & 1) != 0;
}

void Bakubaku::UpdateSecondColliderOffset() {
    s32 angleXTableIndex = (u16) mRotation.mAngleX >> 4;
    s32 angleYTableIndex = (u16) mRotation.mAngleY >> 4;
    s32 angleXCosineScaled = MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleXTableIndex * 2 + 1], 0x10000);
    mSecondCollider.mParams.mOffsetX = MUL_FIXED12_ROUNDED(angleXCosineScaled, FX_SinCosTable_[angleYTableIndex * 2]);
    s32 angleXSineScaled = MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleXTableIndex * 2], 0x10000);
    mSecondCollider.mParams.mOffsetY = -angleXSineScaled;
}

void Bakubaku::UpdateColliderFromNodePos() {
    mColliderOffsetX = mNodePos.x - mPos.x;
    mColliderOffsetY = mNodePos.y - mPos.y;
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
}

void Bakubaku::StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                   u8 unreadValue) {
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < GetSlotCount(); slotIndex++) {
        SlotPlayer *slotObject = GetObjectBySlot(slotIndex);
        if (slotObject != NULL && slotObject->mLinkedObject == this) {
            TryUnlinkObject(slotObject, this);
        }
    }
    if (mDepthIndex != 0) {
        mPos.z = -0x180000;
    } else {
        mPos.z = 0x180000;
    }
    mUnk_3e3 = unreadValue;
    mDefeated = 1;
    mVerticalAcceleration = verticalAcceleration;
    mVelocity.x = horizontalVelocity;
    mVelocity.y = verticalVelocity;
    mVelocity.z = 0;
    mMainTileContact.mContactFlags = 0;
    mBehaviorState = BEHAVIOR_STATE_DEFEATED_FLIGHT;
}

BOOL Bakubaku::AdvancePatrolDirection() {
    s32 zone;
    if (mPatrolDirection != 0) {
        zone = (mPatrolCenterX - 0x60000 < mPos.x) ? 1 : 2;
    } else {
        zone = (mPatrolCenterX + 0x60000 > mPos.x) ? 1 : 2;
    }
    if (zone == 1) {
        mHasFlippedFacing = 0;
        mSpeedPerCall = 0x80;
        mTargetVelocity.x = gBakubakuTargetVelocityXByPatrol[mPatrolDirection];
    } else if (zone == 2) {
        if (mHasFlippedFacing == 0 && mIsRotatingYaw == 0) {
            mFacing ^= 1;
            mIsRotatingYaw = 1;
            mHasFlippedFacing = 1;
            mModel.mFrameIndexCounter.mSpeedPerCall = 0x1800;
        }
        mSpeedPerCall = 0x40;
        mTargetVelocity.x = 0;
        if (mVelocity.x == 0) {
            mPatrolDirection ^= 1;
            return TRUE;
        }
    }
    return FALSE;
}

BOOL Bakubaku::AdvanceRotateYawIfFlipped() {
    if (mIsRotatingYaw != 0) {
        if (AdvanceRotationToLimit(gBakubakuAngleYTable, gBakubakuRotateYawPerCallByFacing)) {
            mIsRotatingYaw = 0;
        }
        if (mIsRotatingYaw == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

void Bakubaku::AdvancePatrolMovement() {
    if ((gCourseFrames & 7) == 0) {
        u8 tableIndex = (mVerticalReversalCount & 1) & 0xff;
        mVelocity.y += gBakubakuVelocityYIncrements[tableIndex];
        if (mVelocity.y == gBakubakuVelocityYLimits[tableIndex]) {
            mVerticalReversalCount++;
        }
    }
    Vector direction(mVelocity);
    direction.z = 0;
    direction = NormalizeUnlessZero(direction);
    s16 angle;
    if (mFacing != FACING_RIGHT) {
        angle = ComputeAngleFromComponents(direction.x, -direction.y) + 0x4000;
    } else {
        angle = ComputeAngleFromComponents(direction.x, direction.y) - 0x4000;
    }
    ApproachTargetAngle(&mRotation.mAngleX, angle, 0x40);
    AdvancePatrolDirection();
    ApproachTargetVelocityX();
    AdvancePosByVelocity();
}

BOOL Bakubaku::AdvancePatrolUntilPlayerNear() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = gBakubakuVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mModel.StartAnimation(0, 0, 0x800, 0);
        mSpeedPerCall = 16;
        mHasFlippedFacing = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvancePatrolMovement();
        if (AdvanceRotateYawIfFlipped()) {
            mModel.mFrameIndexCounter.mSpeedPerCall = 0x800;
        }
        if (mIsRotatingYaw == 0) {
            SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
            Vector *nearestPosPtr = &nearestSlotObject->mPos;
            Vector nearestPos;
            nearestPos.x = nearestPosPtr->x;
            nearestPos.y = nearestPosPtr->y;
            nearestPos.z = nearestPosPtr->z;
            Vector *centerOffsetPtr = &mCenterOffset;
            Vector centerOffset;
            centerOffset.x = centerOffsetPtr->x;
            centerOffset.y = centerOffsetPtr->y;
            centerOffset.z = centerOffsetPtr->z;
            Vector offsetToNearest = ComputeVectorSum(ComputeVectorDifference(nearestPos, mPos), centerOffset);
            s32 horizontalAbs = offsetToNearest.x < 0 ? -offsetToNearest.x : offsetToNearest.x;
            s32 horizontalAbsCopy = offsetToNearest.x < 0 ? -offsetToNearest.x : offsetToNearest.x;
            s32 horizontalSquared = MUL_FIXED12_ROUNDED(horizontalAbs, horizontalAbsCopy);
            s32 verticalAbs = offsetToNearest.y < 0 ? -offsetToNearest.y : offsetToNearest.y;
            s32 verticalAbsCopy = offsetToNearest.y < 0 ? -offsetToNearest.y : offsetToNearest.y;
            s32 verticalSquared = MUL_FIXED12_ROUNDED(verticalAbs, verticalAbsCopy);
            BOOL isInvincible = FALSE;
            if (horizontalSquared + verticalSquared <= 0x3840000) {
                if (gInvincibleTimers[nearestSlotObject->mOwnerSlot] != 0) {
                    isInvincible = TRUE;
                }
                if (!isInvincible) {
                    SetCurrentFunc(&gBakubakuTowardNearestFuncEntry);
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Bakubaku::AdvanceTowardNearestSlotObject(s32 speed) {
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    Vector *nearestPosPtr = &nearestSlotObject->mPos;
    Vector nearestPos;
    nearestPos.x = nearestPosPtr->x;
    nearestPos.y = nearestPosPtr->y;
    nearestPos.z = nearestPosPtr->z;
    Vector *centerOffsetPtr = &mCenterOffset;
    Vector centerOffset;
    centerOffset.x = centerOffsetPtr->x;
    centerOffset.y = centerOffsetPtr->y;
    centerOffset.z = centerOffsetPtr->z;
    Vector offsetVector = ComputeVectorSum(ComputeVectorDifference(nearestPos, mPos), centerOffset);
    mOffsetToNearest.x = offsetVector.x;
    mOffsetToNearest.y = offsetVector.y;
    mOffsetToNearest.z = offsetVector.z;
    offsetVector.z = 0;
    u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
    if (mFacing == nearestHorizontalSignBit) {
        s16 targetAngle;
        if (mFacing != FACING_RIGHT) {
            targetAngle = ComputeAngleFromComponents(offsetVector.x, -offsetVector.y) + 0x4000;
        } else {
            targetAngle = ComputeAngleFromComponents(offsetVector.x, offsetVector.y) - 0x4000;
        }
        ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x200);
    } else {
        mFacing = nearestHorizontalSignBit;
        mIsRotatingYaw = 1;
    }
    offsetVector = NormalizeUnlessZero(offsetVector);
    offsetVector.MultiplyInPlace(speed);
    s32 velocityY = offsetVector.y;
    mVelocity.x = offsetVector.x;
    mVelocity.y = velocityY;
    mVelocity.z = 0;
    AdvancePosByVelocity();
}

void Bakubaku::AdvanceTowardOffsetToNearest(s32 speed) {
    Vector b(mOffsetToNearest);
    b.z = 0;
    s16 targetAngle;
    if (mFacing != FACING_RIGHT) {
        targetAngle = ComputeAngleFromComponents(b.x, -b.y) + 0x4000;
    } else {
        targetAngle = ComputeAngleFromComponents(b.x, b.y) - 0x4000;
    }
    ApproachTargetAngle(&mRotation.mAngleX, targetAngle, 0x200);
    b = NormalizeUnlessZero(b);
    b.MultiplyInPlace(speed);
    s32 velocityY = b.y;
    mVelocity.x = b.x;
    mVelocity.y = velocityY;
    mVelocity.z = 0;
    AdvancePosByVelocity();
}

BOOL Bakubaku::AdvanceTowardNearestUntilNear() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceTowardNearestSlotObject(0x1400);
        AdvanceRotateYawIfFlipped();
        if (mIsRotatingYaw == 0) {
            s32 horizontalAbs = mOffsetToNearest.x;
            s32 verticalAbs = mOffsetToNearest.y;
            if (horizontalAbs < 0) {
                horizontalAbs = -horizontalAbs;
            }
            if (verticalAbs < 0) {
                verticalAbs = -verticalAbs;
            }
            if (MUL_FIXED12_ROUNDED(horizontalAbs, horizontalAbs) + MUL_FIXED12_ROUNDED(verticalAbs, verticalAbs) <=
                0x1900000) {
                FindNearestSlotObject(NULL, NULL);
                SetCurrentFunc(&gBakubakuSuckThenBiteFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Bakubaku::AdvanceSuckThenBite() {
    s32 frame;
    SlotPlayer *contactPlayer = NULL;  // PORT: not set in the original when only the mouth touches; it then wrote to low addresses
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        s32 zero = 0;
        mModel.StartAnimation(1, 0x40000000, 0x800, zero);
        mPos.z = 0x100000;
        mApproachSpeed = 0xc00;
        if (coop_campaign()) mHasCaughtPlayer = 0;  // PORT: coop, the level goes on after a meal
        mHasSecondColliderContact = zero;
        mIsPlayerAtNode = zero;
        mAnimationHoldTimer = zero;
        mHasStartedAnimationHold = zero;
    } else if (step == FUNC_STEP_EXIT) {
        mPos.z = 0x80000;
    } else {
        frame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (frame == 0x10000 && mPrevAnimationFrame != frame) {
            StartSoundId(SE_EMY_BAKU_SUCK, &mPos);
        }
        if (frame == 0x2a000 && mPrevAnimationFrame != frame) {
            StartSoundId(SE_EMY_BAKU_PAKU, &mPos);
        }
        mPrevAnimationFrame = frame;
        if (frame == 0x21000 && mHasStartedAnimationHold == 0) {
            mAnimationHoldTimer = 16;
            mHasStartedAnimationHold = 1;
        }
        if (frame >= 0x21000 && frame <= 0x25000) {
            mApproachSpeed += 0x800;
            if (mApproachSpeed >= 0x2000) {
                mApproachSpeed = 0x2000;
            }
        } else {
            mApproachSpeed -= 0x1000;
            if (mApproachSpeed <= 0x800) {
                mApproachSpeed = 0x800;
            }
        }
        if (frame < 0x14000) {
            AdvanceTowardNearestSlotObject(mApproachSpeed);
        } else {
            AdvanceTowardOffsetToNearest(mApproachSpeed);
        }
        AdvanceRotateYawIfFlipped();
        if (frame >= 0x12000 && frame <= 0x2c000) {
            mIsPlayerContactIgnored = 1;
            if (IsSecondColliderInContact() && (!coop_campaign() || mHasCaughtPlayer == 0)) {  // PORT: coop, not another one
                mContactSlot = mSecondCollider.mContactSlot;
                mHasSecondColliderContact = 1;
            }
        } else {
            mHasSecondColliderContact = 0;
            mIsPlayerContactIgnored = 0;
        }
        if (mHasSecondColliderContact != 0) {
            if ((u16) (mCollider.mContactCategoryBits & 1) != 0 && mHasCaughtPlayer == 0) {
                contactPlayer = GetObjectBySlot(mContactSlot);
                if (!IsInvincibleTimerSet(gInvincibleTimers[contactPlayer->mOwnerSlot]) &&
                    contactPlayer->TryEnterInertAction(1)) {
                    mHasCaughtPlayer = 1;
                }
            }
            if (frame >= 0x2a000 && frame <= 0x2c000) {
                mPos.z = 0x80000;
                SlotPlayer *caughtPlayer = GetObjectBySlot(mContactSlot);
                if (mHasCaughtPlayer != 0) {
                    caughtPlayer->mActionFlags |= PLAYER_FLAG_HIDDEN;
                    SetCurrentFunc(&gBakubakuEatenFuncEntry);
                }
            } else {
                if (mIsPlayerAtNode == 0 && mHasCaughtPlayer != 0) {
                    contactPlayer = GetObjectBySlot(mContactSlot);
                    Vector *playerPosPtr = &contactPlayer->mPos;
                    Vector playerPos;
                    playerPos.x = playerPosPtr->x;
                    playerPos.y = playerPosPtr->y;
                    playerPos.z = playerPosPtr->z;
                    Vector offsetToNode = ComputeVectorDifference(mNodePos, playerPos);
                    s32 horizontalDistance = offsetToNode.x;
                    offsetToNode.z = 0;
                    if (horizontalDistance < 0) {
                        horizontalDistance = -horizontalDistance;
                    }
                    if (horizontalDistance <= 0xc000) {
                        s32 verticalDistance = offsetToNode.y;
                        if (verticalDistance < 0) {
                            verticalDistance = -verticalDistance;
                        }
                        if (verticalDistance <= 0xc000) {
                            contactPlayer->mActionFlags |= PLAYER_FLAG_HIDDEN;
                            mIsPlayerAtNode = 1;
                        }
                    }
                    offsetToNode = NormalizeUnlessZero(offsetToNode);
                    offsetToNode.MultiplyInPlace(0x2000);
                    s32 movedX = playerPos.x + offsetToNode.x;
                    s32 movedY = playerPos.y + offsetToNode.y;
                    s32 playerZ = playerPos.z;
                    playerPos.x = movedX;
                    playerPos.y = movedY;
                    contactPlayer->mPos.x = movedX;
                    contactPlayer->mPos.y = movedY;
                    contactPlayer->mPos.z = playerZ;
                }
                if (contactPlayer != NULL) {  // PORT
                    contactPlayer->mMoveSpeed = 0;
                    contactPlayer->mVelocity.x = 0;
                    contactPlayer->mVelocity.y = 0;
                    contactPlayer->mVelocity.z = 0;
                } else {  // PORT: only the mouth touches. The original's unset pointer is the chomp itself there (seen in a recording)
                    mVelocity.x = 0;
                    mVelocity.y = 0;
                    mVelocity.z = 0;
                }
            }
        }
        if (frame >= 0x40000) {
            if (mHasCaughtPlayer == 0) {
                SetCurrentFunc(&gBakubakuTowardOffsetFuncEntry);
            } else {
                SetCurrentFunc(&gBakubakuEatenFuncEntry);
            }
        }
        if (mAnimationHoldTimer == 0) {
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL Bakubaku::AdvanceTowardOffsetUntilTimerEnds() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mFirstTimer = 0x5a;
        mModel.StartAnimation(0, 0, 0x800, 0);
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceTowardOffsetToNearest(mApproachSpeed);
        AdvanceRotateYawIfFlipped();
        if (mFirstTimer == 0) {
            SetCurrentFunc(&gBakubakuTowardNearestFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Bakubaku::AdvanceEatenUntilTimerEnds() {
    s32 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mEatenTimer = 0x40;
        StartSoundId(SE_VOC_BAKU_EATEN, &mPos);
    } else if (step != FUNC_STEP_EXIT) {
        s32 frame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (frame == 0x2a000 && mPrevAnimationFrame != frame) {
            StartSoundId(SE_EMY_BAKU_PAKU, &mPos);
        }
        mPrevAnimationFrame = frame;
        mApproachSpeed -= 0x200;
        if (mApproachSpeed <= 0x800) {
            mApproachSpeed = 0x800;
        }
        AdvanceTowardNearestSlotObject(mApproachSpeed);
        AdvanceRotateYawIfFlipped();
        if (mEatenTimer != 0) {
            mEatenTimer--;
        } else {
            SlotPlayer *caughtPlayer = GetObjectBySlot(mContactSlot);
            caughtPlayer->TryStartDamageReaction(this, 0, 0, 6);
            SetCurrentFunc(&gBakubakuDefaultFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Bakubaku::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_BAKUBAKU_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_BAKUBAKU_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0)) {
        return TRUE;
    }
    return FALSE;
}

BOOL Bakubaku::TryInitOnCreate() {
    if (CountByRegisteredId(this, 0x70) >= 2) {
        return FALSE;
    }
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1400;
    mScale.y = 0x1400;
    mScale.z = 0x1400;
    mIsPlayerContactIgnored = 0;
    mAnimationHoldTimer = 0;
    mColliderOffsetX = 0;
    mColliderOffsetY = 0;
    mColliderHalfWidth = 0x10000;
    mColliderHalfHeight = 0x10000;
    mCollider.SetupCollider(this, &gBakubakuMainColliderParams, 0);
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mCollider.AddToColliderList();
    mSecondCollider.SetupCollider(this, &gBakubakuSecondColliderParams, 0);
    mSecondCollider.AddToColliderList();
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mMoveEntrySlot[0] = -1;
    mMoveEntrySlot[1] = -1;
    mMoveEntryTimer[0] = 0;
    mMoveEntryTimer[1] = 0;
    mIsPlayerAtNode = 0;
    mFirstTimer = 0;
    mVelocity.x = gBakubakuVelocityXByFacing[mFacing];
    mVelocity.y = 0;
    mVelocity.z = 0;
    mRotation.mAngleY = gBakubakuAngleYTable[mFacing];
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x6000;
    mCenterOffset.z = 0;
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x80;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0;
    mViewBoundsSize.mX = 0;
    mViewBoundsSize.mY = 0;
    mPatrolCenterX = mPos.x;
    mPatrolDirection = mFacing;
    SetCurrentFunc(&gBakubakuDefaultFuncEntry);
    return TRUE;
}

BOOL Bakubaku::AdvanceNormalState() {
    if (mAnimationHoldTimer != 0) {
        mAnimationHoldTimer--;
    }
    AdvanceCurrentFuncOrDefault();
    AdvanceSlotMoveEntries();
    UpdateSecondColliderOffset();
    RequestEndIfOutOfBounds(0);
    UpdateColliderFromNodePos();
    mSecondCollider.ResetContactsKeepPrevBits();
    return TRUE;
}

void Bakubaku::NotifyBeforeDraw() {
    if (mIsOutsideEndBounds & 1) {
        mModel.mRenderObject.mFlag |= 4;
    } else {
        mModel.mRenderObject.mFlag &= ~4;
    }
}

void Bakubaku::RefreshNodePositionsAfterDraw() {
    Vector unusedVector;
    mModel.TryGetNodePosition(0, &mNodePos);
}

s32 Bakubaku::Release() {
    if (mHasCaughtPlayer != 0) coop_let_out(mContactSlot);  // PORT: coop
    mSecondCollider.RemoveFromColliderList();
    return TRUE;
}

BOOL Bakubaku::IsOutsideView() {
    mIsOutsideEndBounds = 0;
    BoundsRect endBoundsRect;
    endBoundsRect.mOffsetX = mBoundsOffset.mX << 12;
    endBoundsRect.mOffsetY = mBoundsOffset.mY << 12;
    endBoundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
    endBoundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
    if (IsBoundsOutsideView(&mPos, &endBoundsRect, gCurrentSlot)) {
        mIsOutsideEndBounds = 1;
    }
    return FALSE;
}

const s32 gBakubakuVelocityYLimits[2] = {-0x400, 0x400};
const s32 gBakubakuVelocityYIncrements[2] = {-0x100, 0x100};
const ColliderParams gBakubakuSecondColliderParams = {0, 0, 0xc000, 0xc000, 4, 0, 0x93, -2, 0, NULL};
BakubakuFn gBakubakuEatenFuncEntry = &Bakubaku::AdvanceEatenUntilTimerEnds;
const ColliderParams gBakubakuMainColliderParams = {0, 0x6000, 0xc000, 0xc000, 4,
                                                    0, 0x83,   0x406,  0,      ResolveEnemyOrPlayerContact};
