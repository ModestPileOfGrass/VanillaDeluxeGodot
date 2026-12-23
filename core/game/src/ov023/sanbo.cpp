#include "ov023/sanbo.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/coin.h"
#include "ov010/cross_watcher.h"
#include "ov010/slot_zoom.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "main/sound_requests.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov023/f_snake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/emitter_managers.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline BOOL AreValuesEqual(s32 firstValue, s32 secondValue) {
    if (firstValue == secondValue) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsInvincibleTimerSet(s32 value) {
    if (value != 0) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsSlotPlayerSpinJumpInSpinTwoStep(SlotPlayer *slotPlayer) {
    if ((slotPlayer->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) &&
        (slotPlayer->mActionFlags & PLAYER_FLAG_SPIN_JUMP_DIVING)) {
        return TRUE;
    }
    return FALSE;
}

Process *CreateSanbo() {
    return new Sanbo;
}

BOOL LoadSanboFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SANBO_HEAD_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SANBO_BODY_NSBMD, 0);
    return TRUE;
}

const ColliderParams gSanboColliderParams = {0, 0, 0x8000, 0x6000, 4, 0, 0x93, -0x22, 0, ResolveSegmentContact};
const s16 gSanboVelocityXBySegmentCount[9][2] = {{0, 0},          {0x700, -0x700}, {0x600, -0x600},
                                                 {0x500, -0x500}, {0x400, -0x400}, {0x300, -0x300},
                                                 {0x200, -0x200}, {0x100, -0x100}, {0x80, -0x80}};
const s16 gSanboAngleYTargetBySign[2] = {0x1000, -0x1000};
const TileBoundsRecord gSanboSideBounds = {0, 0x8000, 0x8000};
const s32 gSegmentVelocityOffsets[9][2] = {{0x400, 0x1800},  {-0x800, 0x1e00}, {0x1200, 0x2a00},
                                           {-0xc00, 0x2400}, {0x1400, 0x3000}, {-0x1200, 0x3600},
                                           {0x800, 0x4200},  {-0x400, 0x3c00}, {0x200, 0x4800}};

BOOL Sanbo::TryCreateModelsOrLocateTexture() {
    if (mSegmentModels[0].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_SANBO_HEAD_NSBMD), 0, 0) == 0) {
        return FALSE;
    }
    for (s32 i = 1; i < mSegmentCount; i++) {
        if (mSegmentModels[i].InitModelRenderObject(FindSlotFileData(FILE_ENEMY_SANBO_BODY_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL Sanbo::SetCurrentFunc(SanboFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mPrevFunc = mCurrentFunc;
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Sanbo::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&Sanbo::AdvanceMoveSwayAndFall, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

BOOL Sanbo::AdvanceMoveSwayAndFall(s32 funcArgument) {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        s32 i;
        s32 previousFallingIndex = 0;
        if ((mFallingMask ^ mRemovedSegmentBits) == 0) {
            AdvancePositionByAngle();
            AdvanceVelocityY();
        }
        for (i = 0; i < mSegmentCount; i++) {
            mSegmentSwayFrames[i] = mSegmentSwayFrames[i] + 1;
            s32 sideStep;
            s32 angleStep;
            if (mSegmentSwayFrames[i] & 16) {
                sideStep = -0x400;
                angleStep = -0x2a0;
            } else {
                sideStep = 0x400;
                angleStep = 0x2a0;
            }
            mSegmentOffsets[i].x = mSegmentOffsets[i].x + sideStep;
            if (!(mRemovedSegmentBits & (1 << i))) {
                mSegmentAngleY[i] += angleStep;
            }
            if (mFallingMask != 0 && (mFallingMask & (1 << i))) {
                mSegmentLandingY[i] = mSegmentLandingY[i] + (this)->mMoveDelta.y;
                Vector savedPos(mPos);
                Vector savedVelocity(mVelocity);
                mPos = ComputeVectorSum(mPos, mSegmentOffsets[i]);
                mVelocity.SetComponents(mSegmentVelocities[i].mX, mSegmentVelocities[i].mY, 0);
                AdvancePosByVelocity();
                AdvanceVelocityY();
                if (!(mRemovedSegmentBits & (1 << i))) {
                    s32 landingY = mSegmentLandingY[i];
                    s32 currentY = mPos.y;
                    if (currentY <= landingY) {
                        mPos.y = landingY;
                        mFallingMask &= ~(1 << i);
                    } else if (i != 0) {
                        s32 upperPartY = savedPos.y + mSegmentOffsets[previousFallingIndex].y;
                        if (currentY + 0x10000 > upperPartY) {
                            mPos.y = upperPartY - 0x10000;
                            mSegmentVelocities[i].mY = 0;
                            mSegmentVelocities[previousFallingIndex].mY = 0x1000;
                            mFallingMask |= (u16) (1 << previousFallingIndex);
                        }
                    }
                    previousFallingIndex = i;
                }
                mSegmentVelocities[i].mX = mVelocity.x;
                mSegmentVelocities[i].mY = mVelocity.y;
                mSegmentOffsets[i] = ComputeVectorDifference(mPos, savedPos);
                mVelocity.x = savedVelocity.x;
                mVelocity.y = savedVelocity.y;
                mVelocity.z = savedVelocity.z;
                mPos.x = savedPos.x;
                mPos.y = savedPos.y;
                mPos.z = savedPos.z;
            }
        }
        if (mMainTileContact.RefreshTopContactWithLine()) {
            Vector partPos;
            for (i = mSegmentCount - 1; i > 0; i--) {
                if (!(mRemovedSegmentBits & (1 << i)) && !(mFallingMask & (1 << i))) {
                    partPos = ComputeVectorSum(mPos, mSegmentOffsets[i]);
                    KeepEmitter235At(partPos.x, partPos.y, partPos.z);
                    break;
                }
            }
            mWasOnGround = 1;
            mVelocity.y = 0;
        } else if (mWasOnGround != 0) {
            mWasOnGround = 0;
            mPos.x = mPrevPos.x;
            mPos.y = mPrevPos.y;
            mPos.z = mPrevPos.z;
            mFacing = mFacing ^ 1;
            mVelocity.x = -mVelocity.x;
        }
        if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mFacing = mFacing ^ 1;
            mVelocity.x = -mVelocity.x;
        }
        u8 nearestSign = GetNearestHorizontalSignBit(this, &mPos);
        ApproachTargetAngle(&mRotation.mAngleY, gSanboAngleYTargetBySign[nearestSign], 0x100);
    }
    return TRUE;
}

const TileBoundsRecord gSanboTopBounds = {0, 0, 0};
ProcessKindRecord gSanboRecord = {{CreateSanbo, 0x62, 0xe8}, LoadSanboFiles};

s32 Sanbo::TryInitOnCreate() {
    u32 centerOffsetY;
    mSegmentCount = (mCreationParam & 7) + 2;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    centerOffsetY = mSegmentCount * 2 << 1 << 1;
    mCenterOffset.x = 0;
    mCenterOffset.y = centerOffsetY;
    mCenterOffset.z = 0;
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mVelocity.x = gSanboVelocityXBySegmentCount[mSegmentCount - 1][mFacing];
    mMainTileContact.SetBoundsFromObject(this, &gSanboTopBounds, NULL, &gSanboSideBounds, NULL);
    for (s32 i = 0; i < mSegmentCount; i++) {
        s32 segmentOffsetY = mSegmentCount - 1 - i << 16;
        mSegmentOffsets[i].x = 0;
        mSegmentOffsets[i].y = segmentOffsetY;
        mSegmentOffsets[i].z = 0;
        mColliderParams = gSanboColliderParams;
        mColliderParams.mOffsetY = segmentOffsetY;
        mSegmentColliders[i].SetupCollider(this, &mColliderParams, 0);
        if (i == 0) {
            mSegmentColliders[0].mParams.mHalfWidth = 0x4000;
            mSegmentColliders[0].mParams.mHalfHeight = 0x4000;
        }
        mSegmentColliders[i].AddToColliderList();
        mRemovedSegmentBits = 0;
        mOutOfBoundsMask = 0;
        mAllSegmentsMask |= (u16) (1 << i);
        mSegmentSwayFrames[i] = 8 + i * 4;
    }

    SetCurrentFunc(&Sanbo::AdvanceMoveSwayAndFall, 0);
    return 1;
}

void Sanbo::StartDefeatedFlight() {
    mDefeated = 1;
    mPos.z = 0x180000;
    mBehaviorState = BEHAVIOR_STATE_DEFEATED_FLIGHT;
    mVelocity.x = gSideVelocityX[mFacing] / 2;
    mVelocity.y = 0x3000;
    mVelocity.z = 0;
    for (s32 i = 0; i < mSegmentCount; i++) {
        s32 segmentBit = 1 << i;
        if (!(mRemovedSegmentBits & segmentBit)) {
            mRemovedSegmentBits |= (u16) segmentBit;
            mSegmentColliders[i].RemoveFromColliderList();
            mSegmentVelocities[i].mX = mVelocity.x + gSegmentVelocityOffsets[i][0];
            mSegmentVelocities[i].mY = mVelocity.y + gSegmentVelocityOffsets[i][1];
        }
    }
}

void Sanbo::StartSoundStartedFlight() {
    mDefeated = 1;
    mRotation.mAngleY = gSignByDirection[mFacing] << 14;
    mVelocity.x = gSideVelocityX[mFacing];
    mVelocity.y = 0x2000;
    mVelocity.z = 0;
    for (s32 i = 0; i < mSegmentCount; i++) {
        s32 segmentBit = 1 << i;
        if (!(mRemovedSegmentBits & segmentBit)) {
            mRemovedSegmentBits |= (u16) segmentBit;
            mSegmentColliders[i].RemoveFromColliderList();
            mSegmentVelocities[i].mX = mVelocity.x + gSegmentVelocityOffsets[i][0];
            mSegmentVelocities[i].mY = mVelocity.y + gSegmentVelocityOffsets[i][1];
        }
    }
    mMainTileContact.mContactFlags = 0;
    mBehaviorState = BEHAVIOR_STATE_SOUND_STARTED_FLIGHT;
    StartSoundId(SE_PLY_STAR_ATTACK, &mPos);
    mPos.z = 0x180000;
}

BOOL Sanbo::AdvanceDefeatedFlightState() {
    Vector savedPos;
    Vector savedVelocity;
    mRotation.mAngleY = mRotation.mAngleY + 0x300;
    AdvancePosByVelocity();
    AdvanceVelocityY();
    for (s32 i = 0; i < mSegmentCount; i++) {
        savedPos = mPos;
        savedVelocity.x = mVelocity.x;
        savedVelocity.y = mVelocity.y;
        savedVelocity.z = mVelocity.z;
        mPos = ComputeVectorSum(mPos, mSegmentOffsets[i]);
        mVelocity.SetComponents(mSegmentVelocities[i].mX, mSegmentVelocities[i].mY, 0);
        AdvancePosByVelocity();
        AdvanceVelocityY();
        mSegmentVelocities[i].mX = mVelocity.x;
        mSegmentVelocities[i].mY = mVelocity.y;
        mSegmentOffsets[i] = ComputeVectorDifference(mPos, savedPos);
        mVelocity.x = savedVelocity.x;
        mVelocity.y = savedVelocity.y;
        mVelocity.z = savedVelocity.z;
        mPos = savedPos;
        if (mRemovedSegmentBits & (1 << i)) {
            mOutOfBoundsMask &= ~(1 << i);
        }
        if (IsSegmentOutOfBounds(i) != 0) {
            mOutOfBoundsMask |= (u16) (1 << i);
        }
    }
    if (mOutOfBoundsMask == mAllSegmentsMask) {
        RequestEndAndAdjustEntry(mDefeated);
    }
    return TRUE;
}

BOOL Sanbo::AdvanceSoundStartedFlightState() {
    Vector savedPos;
    Vector savedVelocity;
    mRotation.mAngleY = mRotation.mAngleY + 0x300;
    AdvancePosByVelocity();
    AdvanceVelocityY();
    for (s32 i = 0; i < mSegmentCount; i++) {
        savedPos = mPos;
        savedVelocity.x = mVelocity.x;
        savedVelocity.y = mVelocity.y;
        savedVelocity.z = mVelocity.z;
        mPos = ComputeVectorSum(mPos, mSegmentOffsets[i]);
        mVelocity.SetComponents(mSegmentVelocities[i].mX, mSegmentVelocities[i].mY, 0);
        AdvancePosByVelocity();
        AdvanceVelocityY();
        mSegmentVelocities[i].mX = mVelocity.x;
        mSegmentVelocities[i].mY = mVelocity.y;
        mSegmentOffsets[i] = ComputeVectorDifference(mPos, savedPos);
        mVelocity.x = savedVelocity.x;
        mVelocity.y = savedVelocity.y;
        mVelocity.z = savedVelocity.z;
        mPos = savedPos;
        if (mRemovedSegmentBits & (1 << i)) {
            mOutOfBoundsMask &= ~(1 << i);
        }
        if (IsSegmentOutOfBounds(i) != 0) {
            mOutOfBoundsMask |= (u16) (1 << i);
        }
    }
    if (mOutOfBoundsMask == mAllSegmentsMask) {
        RequestEndAndAdjustEntry(mDefeated);
    }
    return TRUE;
}

BOOL Sanbo::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    for (s32 i = 0; i < mSegmentCount; i++) {
        s32 offsetY = mSegmentOffsets[i].y;
        s32 offsetX = mSegmentOffsets[i].x;
        mSegmentColliders[i].mParams.mOffsetX = offsetX;
        mSegmentColliders[i].mParams.mOffsetY = offsetY + 0x8000;
        mSegmentColliders[i].ResetContactsKeepPrevBits();
        if (!(mRemovedSegmentBits & (1 << i))) {
            mOutOfBoundsMask &= ~(1 << i);
            mOutOfBoundsMask &= mAllSegmentsMask;
        }
        if (IsSegmentOutOfBounds(i) != 0) {
            mOutOfBoundsMask |= (u16) (1 << i);
        }
    }
    if (mOutOfBoundsMask == mAllSegmentsMask) {
        RequestEndAndAdjustEntry(mDefeated);
    }
    return TRUE;
}

void Sanbo::UpdateScalePulse() {
    for (s32 i = 0; i < mSegmentCount; i++) {
        if ((u16) (mSegmentColliders[i].mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE)) {
            mScalePulseRemaining = 24;
            mScalePulse = 0x1000;
            break;
        }
    }
    if (mScalePulseRemaining != 0) {
        mScalePulseRemaining = mScalePulseRemaining - 1;
        if (mScalePulseRemaining & 4) {
            mScalePulse = mScalePulse + 0x100;
        } else {
            mScalePulse = mScalePulse - 0x100;
        }
    }
}

void Sanbo::RemoveContactSegmentOrDefeat() {
    if (mContactSegmentIndex == 0) {
        mFacing = mContactSide;
        StartDefeatedFlight();
        return;
    }
    s32 stackPlace;
    s32 remainingAbove = 0;
    s32 i;
    s32 remainingCount = 0;
    for (i = 0; i < mSegmentCount; i++) {
        if (i == mContactSegmentIndex) {
            mSegmentColliders[i].RemoveFromColliderList();
            u16 segmentBit = 1 << i;
            mRemovedSegmentBits |= segmentBit;
            mSegmentVelocities[i].mX = gSideVelocityX[mContactSide];
            mSegmentVelocities[i].mY = 0x3000;
            mFallingMask |= segmentBit;
        } else if (!(mRemovedSegmentBits & (1 << i))) {
            remainingCount++;
            if (i < mContactSegmentIndex) {
                remainingAbove++;
            }
        }
    }
    mVelocity.x = gSanboVelocityXBySegmentCount[remainingCount - 1][mFacing];
    remainingCount = 0;
    for (i = 0; i < mSegmentCount; i++) {
        if (!(mRemovedSegmentBits & (1 << i))) {
            remainingCount++;
            if (i < mContactSegmentIndex) {
                if (!(mFallingMask & (1 << i))) {
                    mSegmentVelocities[i].mX = 0;
                    mSegmentVelocities[i].mY = ((remainingAbove - 1 - i) << 10) + 0x3400;
                }
            } else {
                mSegmentVelocities[i].mX = 0;
                mSegmentVelocities[i].mY = 0;
            }
            mFallingMask |= (u16) (1 << i);
        }
    }
    stackPlace = 0;
    for (s32 i = 0; i < mSegmentCount; i++) {
        if (!(mRemovedSegmentBits & (1 << i))) {
            stackPlace++;
            mSegmentLandingY[i] = mPos.y + ((remainingCount - stackPlace) << 16);
        }
    }
}

void Sanbo::ReactToEnemyContact() {
    RemoveContactSegmentOrDefeat();
}

void Sanbo::ReactToProjectile() {
    if (mContactSegmentIndex == 0) {
        Vector spawnPos = ComputeVectorSum(mPos, mSegmentOffsets[mContactSegmentIndex]);
        spawnPos.x = spawnPos.x & gWrapMask;
        Coin *coin = CreateWithStartValuesAs<Coin>(PROCESS_KIND_COIN, 5, &spawnPos, NULL, NULL, NULL);
        if (coin != NULL) {
            coin->mPos.x = coin->mPos.x - 0x8000;
        }
    }
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    RemoveContactSegmentOrDefeat();
}

void Sanbo::ReactToSpinJumpContact() {
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    RemoveContactSegmentOrDefeat();
}

void Sanbo::ReactToPlayerAttack() {
    SlotPlayer *slotPlayer = GetObjectBySlot(mOwnerSlot);
    mFacing = mContactSide;
    if (slotPlayer->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_LIMIT) {
        slotPlayer->mAttackChainCount = slotPlayer->mAttackChainCount + 1;
    }
    if (slotPlayer->mAttackChainCount > SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        slotPlayer->mAttackChainCount = SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(slotPlayer->mAttackChainCount, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    StartDefeatedFlight();
}

void Sanbo::ReactToGiantContact() {
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    AddGaugeValueClamped(mOwnerSlot, 10);
    mFacing = mContactSide;
    StartSoundStartedFlight();
}

void Sanbo::ReactToBlueShellSlide() {
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    RemoveContactSegmentOrDefeat();
}

s32 Sanbo::DrawObject() {
    Vector segmentPos;
    Rotation segmentRotation;
    RefreshDrawScale();
    for (s32 i = 0; i < mSegmentCount; i++) {
        if (!(mOutOfBoundsMask & (1 << i))) {
            segmentPos = ComputeVectorSum(mPos, mSegmentOffsets[i]);
            segmentPos.y = segmentPos.y + 0x8000;
            segmentRotation.mAngleX = mRotation.mAngleX;
            segmentRotation.mAngleY = mRotation.mAngleY;
            segmentRotation.mAngleZ = mRotation.mAngleZ;
            if (i != 0) {
                segmentRotation.mAngleY = mSegmentAngleY[i];
            } else {
                segmentRotation.mAngleY = segmentRotation.mAngleY + (mSegmentAngleY[i] >> 1);
            }
            CallWrapPositionFunc(&segmentPos, &segmentRotation, 1);
            WriteTranslationMatrix(&gScratchMatrix, segmentPos.x, segmentPos.y, segmentPos.z);
            ConcatRotationsYXZ(&gScratchMatrix, segmentRotation.mAngleX, segmentRotation.mAngleY,
                               segmentRotation.mAngleZ);
            mSegmentModels[i].mDrawMatrix = gScratchMatrix;
            mSegmentModels[i].DrawWithScale(&mDrawScale);
        }
    }
    return TRUE;
}

void Sanbo::NotifyEndRequested() {}

s32 Sanbo::Release() {
    for (s32 i = 0; i < mSegmentCount; i++) {
        mSegmentColliders[i].RemoveFromColliderList();
    }
    return TRUE;
}

s8 Sanbo::ComputeSegmentIndexOfCollider(Collider *collider) {
    s32 i;
    for (i = mSegmentCount - 1; i >= 0; i--) {
        if (collider == &mSegmentColliders[i]) {
            break;
        }
    }
    return i;
}

void ResolveSegmentContact(Collider *ownCollider, Collider *otherCollider) {
    Sanbo *sanbo = (Sanbo *) ownCollider->mOwner;
    WorldObject *otherObject = otherCollider->mOwner;
    ownCollider->mDisabledBits |= COLLIDER_DISABLED_UNTIL_CONTACTS_CLEARED;
    if (otherObject->mGroup == 0) {
        if (otherCollider->mParams.mSecondCategory != 1) {
            return;
        }
        sanbo->TrySetContactSegment(ownCollider);
    } else if (otherObject->mGroup == 1) {
        SlotPlayer *player = (SlotPlayer *) otherObject;
        if (IsColliderOffViewTop(sanbo->mPos.y, ownCollider, player->mOwnerSlot) != 0) {
            return;
        }
        if (AreValuesEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            if (sanbo->TryRequestGiantContact(player) != 0) {
                return;
            }
        }
        if (IsInvincibleTimerSet(gInvincibleTimers[player->mOwnerSlot])) {
            if (sanbo->TryRequestPlayerAttack(player) != 0) {
                return;
            }
        }
        if (GetBlueShellSlideKind(player) == 2) {
            if (sanbo->TryRequestBlueShellSlide(player) != 0) {
                sanbo->TrySetContactSegment(ownCollider);
                return;
            }
        } else if (GetBlueShellSlideKind(player) == 1) {
            s32 halfOverlapColumn = ownCollider->mHalfOverlapColumns[0];
            u8 facing = sanbo->mFacing;
            if ((halfOverlapColumn > 0 && player->mMoveSpeed > 0) ||
                (halfOverlapColumn < 0 && player->mMoveSpeed < 0)) {
                player->mMoveSpeed = 0;
            }
            if ((facing == 1 && halfOverlapColumn > 0) || (facing == 0 && halfOverlapColumn < 0)) {
                u8 overlapSignBit = (halfOverlapColumn & 0x80000000) >> 31;
                sanbo->mFacing = overlapSignBit;
                s32 velocityX = sanbo->mVelocity.x;
                if (overlapSignBit != ((velocityX & 0x80000000) >> 31)) {
                    sanbo->mVelocity.x = -velocityX;
                }
            }
            return;
        }
        if (IsSlotPlayerSpinJumpInSpinTwoStep(player)) {
            if (sanbo->TryRequestSpinJumpContact(player) != 0) {
                sanbo->TrySetContactSegment(ownCollider);
                return;
            }
        }
        if (otherCollider->mParams.mCategory == 1) {
            sanbo->TrySetContactSegment(ownCollider);
            return;
        }
        player->TryTakeDamage(sanbo, 0, 0x4000, 0);
    } else if (otherObject->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if (otherCollider->mParams.mSecondCategory == COLLIDER_SECOND_CATEGORY_CARRIED_SLIDING) {
            sanbo->TrySetContactSegment(ownCollider);
            return;
        }
        s32 halfOverlapColumn = ownCollider->mHalfOverlapColumns[4];
        u8 facing = sanbo->mFacing;
        if ((facing == 1 && halfOverlapColumn > 0) || (facing == 0 && halfOverlapColumn < 0)) {
            u8 overlapSignBit = (halfOverlapColumn & 0x80000000) >> 31;
            sanbo->mFacing = overlapSignBit;
            s32 velocityX = sanbo->mVelocity.x;
            if (overlapSignBit != ((velocityX & 0x80000000) >> 31)) {
                sanbo->mVelocity.x = -velocityX;
            }
        }
    }
}

BOOL Sanbo::TrySetContactSegment(Collider *collider) {
    s8 i = ComputeSegmentIndexOfCollider(collider);
    if (i != -1) {
        mContactSegmentIndex = i;
        mUnk_108c[i] = 1;
        return TRUE;
    }
    return FALSE;
}

BOOL Sanbo::IsSegmentOutOfBounds(s32 segmentIndex) {
    BoundsRect boundsRect;
    Vector segmentPos;
    segmentPos = ComputeVectorSum(mPos, mSegmentOffsets[segmentIndex]);
    segmentPos.y = segmentPos.y + 0x8000;
    boundsRect.mOffsetX = 0;
    boundsRect.mOffsetY = 0;
    boundsRect.mHalfWidth = 0x8000;
    boundsRect.mHalfHeight = 0x8000;
    if (IsBoundsOutsideEverySlotView(&segmentPos, &boundsRect, mContainingRectId) != 0 ||
        IsBoundsOutsideRectById(&segmentPos, &boundsRect, mContainingRectId) != 0) {
        return TRUE;
    }
    return FALSE;
}
