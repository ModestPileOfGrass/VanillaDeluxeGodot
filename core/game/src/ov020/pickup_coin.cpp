#include "ov020/pickup_coin.h"
#include "main/smoothed_value.h"
#include "main/common.h"
#include "ov020/common.h"
#include "autoload_2/process_create_delete.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "main/display_and_geometry_init.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "main/course_table.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/tile_contact.h"
#include "ov000/sub_screen_panel.h"
#include "main/frame_counter.h"
#include "ov052/slot_value_digit_oam_entries.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "ov010/frame_cycles.h"
#include "func_step.h"

static inline BOOL IsLinkSessionKindDifferent(s32 value, s32 comparedValue) {
    if (value != comparedValue) {
        return TRUE;
    }
    return FALSE;
}

Process *CreateFirstPickupCoin() {
    return new PickupCoin;
}

Process *CreatePickupCoin() {
    return new PickupCoin;
}

#define PICKUP_COIN_PULSE_STAGE_SHRINK_SLOW 0
#define PICKUP_COIN_PULSE_STAGE_SHRINK_FAST 1
#define PICKUP_COIN_PULSE_STAGE_GROW_FAST 2
#define PICKUP_COIN_PULSE_STAGE_GROW_SLOW 3

#define PICKUP_COIN_GROW_STAGE_OVERSHOOT 0
#define PICKUP_COIN_GROW_STAGE_SETTLE 1
#define PICKUP_COIN_GROW_STAGE_PULSE 2

BOOL PickupCoin::SetCurrentFunc(const PickupCoinFn *newFuncEntry) {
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

void PickupCoin::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gCreatePlacedCoinsFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void PickupCoin::AddCoinAndRequestEnd(SlotPlayer *player, s32 slotIndex) {
    if (mKind == PICKUP_COIN_KIND_DROPPED || mKind == PICKUP_COIN_KIND_DROPPED_EXTRA) {
        if (player->mActionFlags & PLAYER_FLAG_HEAVY_KNOCK_BACK) {
            return;
        }
    }
    if (slotIndex == GetCurrentSlotObject()->mOwnerSlot) {
        StartSoundId(SE_SYS_VS_STAR_GET, NULL);
    } else {
        StartSoundId(SE_SYS_VS_STAR_DENIED, NULL);
    }
    AddCollectedCoin(slotIndex);
    s32 coinCount = GetCollectedCoinCount(slotIndex);
    if (coinCount >= GetGoalCount()) {
        RequestEnd();
    } else {
        if (mKind != PICKUP_COIN_KIND_DROPPED && mKind != PICKUP_COIN_KIND_DROPPED_EXTRA) {
            gIsTilePageRestoreRequested = 1;
        }
        RequestEnd();
    }
    Vector emitterPos(mPos);
    emitterPos.y = emitterPos.y + 0x10000;
    CreateEmitterAt(0xf8, &emitterPos);
    CreateEmitterAt(0xfa, &emitterPos);
}

void PickupCoin::ResolveContactWithPlayer(Collider *collider, SlotPlayer *other) {
    PickupCoin *owner = (PickupCoin *) collider->mOwner;
    if (owner->mContactHandled != 0) {
        return;
    }
    owner->mContactHandled = 1;
    AddCoinAndRequestEnd(other, other->mOwnerSlot);
}

void PickupCoin::ReactToPlayerAttack() {
    s32 ownerSlot = mOwnerSlot;
    AddCoinAndRequestEnd(GetObjectBySlot(ownerSlot), ownerSlot);
}

void PickupCoin::ReactToGiantContact() {
    PickupCoin::ReactToPlayerAttack();
}

void PickupCoin::ReactToRecordedContact() {
    PickupCoin::ReactToPlayerAttack();
}

void PickupCoin::ReactToGroundPoundDive() {
    PickupCoin::ReactToPlayerAttack();
}

void PickupCoin::ReactToMovingPlayer() {
    PickupCoin::ReactToPlayerAttack();
}

void PickupCoin::ReactToBlueShellSlide() {
    PickupCoin::ReactToPlayerAttack();
}

s32 PickupCoin::ReactToHazard() {}

void PickupCoin::AdvancePulseScale() {
    if (mPulseStage == PICKUP_COIN_PULSE_STAGE_SHRINK_SLOW) {
        mScale.x = mScale.x - 0x52;
        if (mScale.x <= 0xe66) {
            mScale.x = 0xe66;
            mPulseStage = PICKUP_COIN_PULSE_STAGE_SHRINK_FAST;
        }
    } else if (mPulseStage == PICKUP_COIN_PULSE_STAGE_SHRINK_FAST) {
        mScale.x = mScale.x - 0x82;
        if (mScale.x <= 0xccc) {
            mScale.x = 0xccc;
            mPulseStage = PICKUP_COIN_PULSE_STAGE_GROW_FAST;
        }
    } else if (mPulseStage == PICKUP_COIN_PULSE_STAGE_GROW_FAST) {
        mScale.x = mScale.x + 0x82;
        if (mScale.x >= 0xe66) {
            mScale.x = 0xe66;
            mPulseStage = PICKUP_COIN_PULSE_STAGE_GROW_SLOW;
        }
    } else {
        mScale.x = mScale.x + 0x52;
        if (mScale.x >= 0x1000) {
            mScale.x = 0x1000;
            mPulseStage = PICKUP_COIN_PULSE_STAGE_SHRINK_SLOW;
        }
    }
    mScale.y = mScale.x;
}

BOOL PickupCoin::TryCountAndSortPositions() {
    s32 i;
    s32 j;
    s32 counter = 0;
    for (i = 0; i < 32; i++) {
        if (gCoinPositions[i].mSortKey != 0) {
            counter++;
        }
    }
    if (counter == 0) {
        return FALSE;
    }
    mPositionCount = counter;
    i = counter - 1;
    if (i > 0) {
        for (counter = 0; counter < i; counter++) {
            s32 compareCount = i - counter;
            for (j = 0; j < compareCount; j++) {
                CoinPosition *current = &gCoinPositions[j];
                CoinPosition *following = &gCoinPositions[j + 1];
                if (current->mSortKey > following->mSortKey) {
                    s32 tempFirst = current->mPosX;
                    s32 tempSecond = current->mPosY;
                    u16 tempThird = (*(volatile CoinPosition *) current).mSortKey;
                    current->mPosX = following->mPosX;
                    current->mPosY = following->mPosY;
                    current->mSortKey = following->mSortKey;
                    following->mPosX = tempFirst;
                    following->mPosY = tempSecond;
                    following->mSortKey = tempThird;
                }
            }
        }
    }
    return TRUE;
}

void PickupCoin::CreatePlacedCoin(s32 withSound) {
    s32 coinIndex = 0;
    s32 i;
    s32 j;
    if (mPlacedCoinObjectIds[0] != 0) {
        coinIndex++;
    }
    if (coinIndex == 1) {
        return;
    }
    u32 positionIndex = 0;
    u16 positionCount = mPositionCount;
    if (positionCount > 1) {
        positionIndex = positionCount * (AdvanceRandomAndSetCaller() & 0x7fff) * 2 >> 16;
        if (mUsedPositionMask & 1 << positionIndex) {
            positionCount = mPositionCount;
            i = positionCount * (AdvanceRandomAndSetCaller() & 0x7fff) * 2;
            positionIndex = i;
            positionIndex >>= 16;
            s32 triedCount = 0;
            u16 positionLimit = mPositionCount;
            j = (s32) positionLimit;
            if (j > 0) {
                u32 usedMask = mUsedPositionMask;
                s32 firstIndex = 0;
                while (1) {
                    if (!(usedMask & 1 << positionIndex)) {
                        break;
                    }
                    positionIndex = (u16) (positionIndex + 1);
                    if (positionIndex >= positionLimit) {
                        positionIndex = firstIndex;
                    }
                    triedCount++;
                    if (triedCount >= positionLimit) {
                        break;
                    }
                }
            }
            if (triedCount == positionLimit) {
                return;
            }
            if (positionIndex >= positionLimit) {
                return;
            }
        }
        mUsedPositionMask = mUsedPositionMask | 1 << positionIndex;
    }
    mUsedPositionMask = mUsedPositionMask & (-1 ^ 1 << mPlacedCoinPositionIndices[coinIndex]);
    Vector coinPos;
    coinPos.x = gCoinPositions[positionIndex].mPosX + 0x10000;
    coinPos.y = gCoinPositions[positionIndex].mPosY - 0x20000;
    coinPos.z = 0x180000;
    Process *createdCoin = CreateWithStartValues(PROCESS_KIND_SECOND_PICKUP_COIN, 1, &coinPos, NULL, NULL, NULL);
    if (createdCoin != NULL) {
        mPlacedCoinObjectIds[coinIndex] = createdCoin->mId;
        mPlacedCoinPositionIndices[coinIndex] = positionIndex;
        if (withSound != 0) {
            StartSoundId(SE_SYS_VS_STAR_APP, NULL);
        }
    }
}

BOOL PickupCoin::AdvanceCreatePlacedCoinsState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mTimer = 10 * FRAMES_PER_SECOND;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mTimer != 0) {
            mTimer--;
        }
        if (mTimer == 0) {
            CreatePlacedCoin(1);
        }
        if (mPlacedCoinObjectIds[0] != 0) {
            if (FindObjectById(mPlacedCoinObjectIds[0]) == NULL) {
                mTimer = 10 * FRAMES_PER_SECOND;
                mPlacedCoinObjectIds[0] = 0;
            }
        }
        gProgressMarkerCount = 0;
    }
    return TRUE;
}

BOOL PickupCoin::AdvancePlacedCoinState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        mGrowStage = PICKUP_COIN_GROW_STAGE_OVERSHOOT;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mGrowStage == PICKUP_COIN_GROW_STAGE_OVERSHOOT) {
            mScale.x = mScale.x + 0x200;
            if (mScale.x >= 0x1800) {
                mScale.x = 0x1800;
                mGrowStage = PICKUP_COIN_GROW_STAGE_SETTLE;
                mCollider.AddToColliderList();
            }
            mScale.y = mScale.x;
        } else if (mGrowStage == PICKUP_COIN_GROW_STAGE_SETTLE) {
            mScale.x = mScale.x - 0x200;
            if (mScale.x <= 0x1000) {
                mScale.x = 0x1000;
                mGrowStage = PICKUP_COIN_GROW_STAGE_PULSE;
            }
            mScale.y = mScale.x;
        } else {
            AdvancePulseScale();
        }
    }
    return TRUE;
}

BOOL PickupCoin::AdvanceDroppedCoinState() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep++;
        if (mKind == PICKUP_COIN_KIND_DROPPED_EXTRA) {
            mVelocity.x = gExtraVelocityXByFacing[mFacing];
            mVelocity.y = 0x6000;
        } else {
            if (mIsLaunched != 0) {
                mVelocity.x = gLaunchedVelocityXByFacing[mFacing];
            } else {
                mVelocity.x = gUnlaunchedVelocityXByFacing[mFacing];
            }
            mVelocity.y = 0x7000;
        }
        mColliderTimer = 0x28;
        mTimer = 10 * FRAMES_PER_SECOND;
        mNoTileContactSeen = 0;
        mSolidProbeTimer = 0;
        mTopBounds.mFlags = TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
        mTopBounds.mFirst = 0;
        mTopBounds.mSecond = 0;
        mUndersideBounds.mFlags = TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
        mUndersideBounds.mFirst = 0;
        mUndersideBounds.mSecond = 0x20000;
        mSideBounds.mFlags = TILE_BOUNDS_RECORD_FLAGS_BOTH_HIGH_BITS;
        mSideBounds.mFirst = 0x10000;
        mSideBounds.mSecond = 0x10000;
        mMainTileContact.SetBoundsFromObject(this, &mTopBounds, &mUndersideBounds, &mSideBounds, NULL);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        mUnk_4ec = 0;
        if (mSolidProbeTimer != 0) {
            mSolidProbeTimer--;
        }
        if (mColliderTimer != 0) {
            mColliderTimer--;
        }
        if (mColliderTimer == 0) {
            mCollider.AddToColliderList();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mIsLaunched != 0) {
            if (mVelocity.y < 0) {
                mIsLaunched = 0;
            }
        }
        if (mIsLaunched == 0) {
            if (mNoTileContactSeen == 0) {
                if (mVelocity.y < 0) {
                    s32 hasContact = 0;
                    if (mMainTileContact.RefreshTopContactWithLine()) {
                        hasContact = 1;
                    }
                    if (mMainTileContact.RefreshContactFlags(0)) {
                        hasContact = 1;
                    }
                    if (mMainTileContact.RefreshSideContactFlags(NULL, 0)) {
                        hasContact = 1;
                    }
                    if (hasContact == 0) {
                        mNoTileContactSeen = 1;
                        mTopBounds.mFlags = 0;
                        mUndersideBounds.mFlags = 0;
                        mSideBounds.mFlags = 0;
                    }
                }
                mSolidProbeTimer = 0;
            } else {
                u32 contactBits = RefreshTileContactsClearVelocityY();
                if (contactBits & 1) {
                    mVelocity.y = 0x4000;
                    mUnk_4ec = 1;
                }
                if (mSolidProbeTimer == 0) {
                    if (contactBits & 2) {
                        mVelocity.y = -0x2000;
                        mUnk_4ec = 1;
                    }
                    if (contactBits & 4) {
                        mFacing = mFacing ^ 1;
                        mVelocity.x = -mVelocity.x;
                        mUnk_4ec = 1;
                    }
                }
            }
        }
        RefreshFallSlowdownAndAddRipple(-0x300);
        if (mTimer != 0) {
            mTimer--;
        }
        if (mTimer < 0x78) {
            if (mTimer == 0) {
                RequestEnd();
            } else {
                if (mBlinkTimer != 0) {
                    mBlinkTimer--;
                } else {
                    mBlinkTimer = 4;
                    mBlinkHidden = mBlinkHidden ^ 1;
                }
            }
        }
        mPathProgressTracker.AddProgressMarker(1);
    }
    return TRUE;
}

void PickupCoin::CreateExtraCoin() {
    if (mExtraCoinsLeft == 0) {
        return;
    }
    mExtraCoinsLeft--;
    u8 facing = mFacing;
    u8 coinFacing = facing ^ 1;
    if ((mExtraCoinsLeft & 1) == 0) {
        coinFacing = facing;
    }
    SlotPlayer *player = GetObjectBySlot(mPlayerSlot);
    Vector coinPos;
    Vector *playerPos = &player->mPos;
    coinPos.x = playerPos->x;
    coinPos.y = playerPos->y;
    coinPos.z = playerPos->z;
    CreateWithStartValues(PROCESS_KIND_SECOND_PICKUP_COIN, (coinFacing << 31) | 3, &coinPos, NULL, NULL, NULL);
}

s32 PickupCoin::TryInitOnCreate() {
    u32 creationValue = mCreationParam;
    mKind = creationValue & 0xf;
    mExtraCoinsLeft = (creationValue >> 12) & 0xf;
    mUsedPositionMask = 0;
    mIsLaunched = 0;
    mBlinkTimer = 0;
    mBlinkHidden = 0;
    mNoTileContactSeen = 0;
    mContactHandled = 0;
    mColliderTimer = 0;
    mPendingReactions = mPendingReactions & ~6;
    if (mKind == PICKUP_COIN_KIND_CREATOR) {
        if (TryCountAndSortPositions() == FALSE) {
            return FALSE;
        }
        mVisible = 0;
        mPlacedCoinObjectIds[0] = 0;
        mPlacedCoinPositionIndices[0] = 0;
        gProgressMarkerCount = 0;
        CreatePlacedCoin(0);
        SetCurrentFunc(&gCreatePlacedCoinsFuncEntry);
    } else if (mKind == PICKUP_COIN_KIND_PLACED) {
        SetCurrentFunc(&gPlacedCoinFuncEntry);
    } else {
        mFacing = ((mCreationParam >> 31) & 0xff) ^ 1;
        mVerticalAcceleration = -0x300;
        mTargetVelocity.x = 0x1000;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = 0;
        StartSoundId(SE_SYS_VS_STAR_APP, &mPos);
        SetCurrentFunc(&gDroppedCoinFuncEntry);
    }
    if (mKind != PICKUP_COIN_KIND_CREATOR) {
        if (mKind == PICKUP_COIN_KIND_PLACED) {
            mScale.x = 0x100;
            mScale.y = 0x100;
            mScale.z = 0x100;
        } else {
            mScale.x = 0x1000;
            mScale.y = 0x1000;
            mScale.z = 0x1000;
        }
        mCollider.SetupCollider(this, &gPickupCoinColliderParams, 0);
        mCenterOffset.x = 0;
        mCenterOffset.y = 0x10000;
        mCenterOffset.z = 0;
        mRotation.mAngleY = gSpinRotation.mAngleY;
        mPos.z = 0x180000;
        mPulseStage = PICKUP_COIN_PULSE_STAGE_SHRINK_SLOW;
        mUnk_4d0 = 5;
        mEndBoundsSize.mX = 0x20;
        mEndBoundsSize.mY = 0x20;
        mViewBoundsSize.mX = 0x20;
        mViewBoundsSize.mY = 0x20;
        mBoundsOffset.mX = 0x20;
        mBoundsOffset.mY = 0x10;
        mPathProgressTracker.InitForOwner(this);
        mAlwaysInView = 1;
        if (mKind == PICKUP_COIN_KIND_PLACED) {
            mPathProgressTracker.RefreshProgressMarker(1);
        } else {
            mPathProgressTracker.AddProgressMarker(1);
        }
        if (mExtraCoinsLeft >= 3) {
            mExtraCoinsLeft = 3;
        }
        if (mExtraCoinsLeft != 0) {
            mExtraCoinsLeft--;
        }
        mPlayerSlot = (creationValue >> 8) & 0xf;
        if (creationValue & 0xf0) {
            mIsLaunched = 1;
            Vector probePos(mPos);
            probePos.y = probePos.y + 0x80000;
            probePos.x = probePos.x & gWrapMask;
            mContainingRectId = GetContainingRectId(&probePos);
            mPos.y = mPos.y + 0x20000;
            mVelocity.y = 0x8000;
        }
    }
    return TRUE;
}

BOOL PickupCoin::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault();
    CreateExtraCoin();
    if (mKind != PICKUP_COIN_KIND_CREATOR) {
        mRotation.mAngleY = gSpinRotation.mAngleY;
    }
    if (mKind == PICKUP_COIN_KIND_DROPPED || mKind == PICKUP_COIN_KIND_DROPPED_EXTRA) {
        if (mVelocity.x < 0) {
            mRotation.mAngleX = mRotation.mAngleX - 0x100;
        } else {
            mRotation.mAngleX = mRotation.mAngleX + 0x100;
        }
        if (mColliderTimer == 0) {
            Vector probePos(mPos);
            if (IsSolidAtWrappedPosition(probePos.x, probePos.y + 0x10000)) {
                mSolidProbeTimer = 8;
            }
        }
        BoundsRect boundsRect;
        boundsRect.mOffsetX = mBoundsOffset.mX << 12;
        boundsRect.mOffsetY = mBoundsOffset.mY << 12;
        boundsRect.mHalfWidth = mEndBoundsSize.mX << 11;
        boundsRect.mHalfHeight = mEndBoundsSize.mY << 11;
        if (IsBoundsOutsideRectById(&mPos, &boundsRect, mContainingRectId)) {
            if (mVelocity.y < 0) {
                RequestEnd();
            }
        }
    }
    mUnk_4ec = 0;
    mContactHandled = 0;
    return TRUE;
}

s32 PickupCoin::DrawObject() {
    if (IsLinkSessionKindDifferent(gLinkSessionKind, 0)) {
        if (mBlinkHidden != 0) {
            return TRUE;
        }
        s32 oamFlags = 0;
        if (mUnk_3ea != 0) {
            oamFlags = 32;
        }
        PlaneVector drawScale;
        drawScale.mX = mScale.x;
        drawScale.mY = mScale.y;
        Vector drawPos(mPos);
        Rotation rotation(mRotation);
        CallWrapPositionFunc(&drawPos, &rotation, 1);
        AddMainOamEntriesScrolled(gFileTableSlot11Tables3[0], drawPos.x, drawPos.y + 0x10000, oamFlags, 0, 3,
                                  &drawScale, rotation.mAngleX, NULL, 0);
    }
    return TRUE;
}

s32 PickupCoin::Release() {
    if (mKind == PICKUP_COIN_KIND_PLACED) {
        mPathProgressTracker.ClearProgressMarker();
    }
    return TRUE;
}

ProcessKindRecord gSecondPickupCoinRecord = {{CreatePickupCoin, 0x22, 0x2f}, 0};
const ColliderParams gPickupCoinColliderParams = {0, 0xd000, 0xc000, 0xf000, 6,
                                                  0, 0x13,   0x1f8,  0x8000, ResolveEnemyOrPlayerContact};
PickupCoinFn gCreatePlacedCoinsFuncEntry = &PickupCoin::AdvanceCreatePlacedCoinsState;
const s32 gUnlaunchedVelocityXByFacing[] = {0x1000, -0x1000};
PickupCoinFn gPlacedCoinFuncEntry = &PickupCoin::AdvancePlacedCoinState;
ProcessKindRecord gFirstPickupCoinRecord = {{CreateFirstPickupCoin, 0x21, 0x2e}, 0};
PickupCoinFn gDroppedCoinFuncEntry = &PickupCoin::AdvanceDroppedCoinState;
const s32 gExtraVelocityXByFacing[] = {0x1c00, -0x1c00};
const s32 gLaunchedVelocityXByFacing[] = {0x1400, -0x1400};
