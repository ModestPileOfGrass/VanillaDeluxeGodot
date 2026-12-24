#include "coop.h"  // PORT: coop
#include "ov042/killer.h"
#include "ov042/killer_cannon.h"
#include "main/second_startup_screen.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "ov000/common.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/sound_requests.h"
#include "ov042/obj_rot_cannon.h"
#include "ov011/slot_player_state.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Start delay frames of a shot (mStartTimer) and of its rear emitter (mEmitterStartTimer), and frames the emitter keeps
// its first depth (mEmitterDepthTimer).
#define KILLER_BIG_START_FRAMES 0x40
#define KILLER_BIG_EMITTER_DEPTH_FRAMES 0x40
#define KILLER_SMALL_START_FRAMES 8
#define KILLER_SMALL_EMITTER_DEPTH_FRAMES 16

KillerFn gAdvanceFlyAndCreateEmitterFunc = &Killer::AdvanceFlyAndCreateEmitter;

const u16 gTiltSpeedPerCallByKind[2] = {0x100, 0x200};
const s16 gShotYawByFacing[2] = {0x4000, -0x4000};
const u16 gTiltLimitByKind[2] = {0x1400, 0x1400};
const s32 gSmallRearOffsetXByFacing[2] = {-0x8000, 0x8000};
const s32 gBigRearOffsetXByFacing[2] = {-0x21000, 0x21000};
const s32 gVelocityXByFacing[2] = {0x1000, -0x1000};
const s32 gShotTargetVelocityXByFacing[2] = {0x1000, -0x1000};
// PORT: 12 numbers in the original, but the index runs to 15. The last four are the bytes of gPitchByFixedHeading behind it.
const u8 gTiltSpeedKindPattern[16] = {0, 0, 1, 1, 1, 0, 0, 0, 0, 0, 1, 1, 1, 0, 0, 0};
const s16 gPitchByFixedHeading[10] = {1, 0, -0x8000, 0, 0x4000, -0x4000, 0x2000, 0x6000, -0x6000, -0x2000};
const ColliderParams gSmallShotColliderParams = {0, 0,    0x8000, 0x7000, 8,
                                                 0, 0x93, 0xfffc, 0,      ResolveEnemyOrPlayerContact};
const ColliderParams gBigShotColliderParams = {0, 0,    0x15000, 0x1c000, 8,
                                               0, 0x93, 0xfffc,  0,       ResolveEnemyOrPlayerContact};
const s32 gVelocityYByFixedHeading[8] = {0, 0, -0x1000, 0x1000, -0xaaa, -0xaaa, 0xaaa, 0xaaa};
const s32 gSlopeLineByFacing[8] = {0x20000, 0xc000, 0xc000, 0x1c000, -0xc000, 0x1c000, -0x20000, 0xc000};
const s32 gVelocityXByFixedHeading[8] = {0x1000, -0x1000, 0, 0, -0xaaa, 0xaaa, 0xaaa, -0xaaa};

ProcessKindRecord gKillerRecord = {{CreateKiller, 0x1b, 0x26}, LoadKillerNsbmd};
ProcessKindRecord gMagKillerRecord = {{CreateMagKiller, 0xee, 0x27}, LoadMagKillerNsbmd};

Process *CreateKiller() {
    return new Killer();
}

Process *CreateMagKiller() {
    return new MagKiller();
}

BOOL LoadKillerNsbmd() {
    AcquireHeapFileInActiveSlots(0xc70a056f, 0);
    return TRUE;
}

BOOL LoadMagKillerNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_MAG_KILLER_NSBMD, 0);
    return TRUE;
}

BOOL Killer::SetCurrentFunc(KillerFn *newFuncEntry) {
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

void Killer::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gAdvanceFlyAndCreateEmitterFunc);
    }
    (this->*(*mCurrentFuncEntry))();
}

void Killer::StartPlayerStompJump(SlotPlayer *player, s32 inputAmount) {
    s32 scaledAmount = inputAmount + player->mPowerRecord->mJumpSpeed;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        scaledAmount = ((s64) scaledAmount * 0xd00 + 0x800) >> 12;
    } else if (IsSpeedTableIndexOne(player)) {
        scaledAmount = ((s64) scaledAmount * 0xd80 + 0x800) >> 12;
    }
    if (player->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) {
        Vector burstPosition(player->mPos.x, player->mPos.y, 0x200000);
        CreateEmitterAt(0xf5, &burstPosition);
        CreateEmitterAt(0xf6, &burstPosition);
        CreateEmitterAt(0xf7, &burstPosition);
    }
    if (mHighParamNibble != 0) {
        player->TryJumpWithSpeedAlwaysRiseBands(scaledAmount, 0, 0, 1, player->mStompJumpKind);
    } else {
        player->TryJumpWithSpeed(scaledAmount, 0, 0, 1, player->mStompJumpKind);
    }
    gPostStompTimer = 4;
}

void Killer::RequestEndOnEvent(SlotPlayer *touchingObject) {
    Vector burstPosition;
    burstPosition.x = mPos.x;
    burstPosition.y = mPos.y;
    Vector &centerOffset = mCenterOffset;
    burstPosition.z = mPos.z;
    SlotPlayer *playerPtr = touchingObject;
    if ((mFlags & REACTIVE_FLAG_BLOCK_END_ON_EVENT) == 0) {
        if (playerPtr->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
            playerPtr->mStompChainCount = playerPtr->mStompChainCount + 1;
        }
        playerPtr->mStompJumpKind = playerPtr->mStompJumpKind + 1;
        playerPtr->mStompJumpKind = playerPtr->mStompJumpKind % 4;
        if (playerPtr->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
            playerPtr->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
        }
        AddStompChainScoreAtOffset(playerPtr->mStompChainCount, 0, 0x18000, playerPtr->mOwnerSlot);
        burstPosition += centerOffset;
        burstPosition.y = burstPosition.y + 0x4000;
        if (mIsSmall != 0) {
            CreateEmitters121And122At(burstPosition);
        } else {
            CreateEmitters118To120At(burstPosition);
        }
        StartSoundId(SE_EMY_KAME_KERU, &burstPosition);
        RequestEndAndAdjustEntry(1);
    }
}

void Killer::ResolveContactWithPlayer(Collider *collider, SlotPlayer *other) {
    BOOL isDefaultFunc = mCurrentFuncEntry == &gAdvanceFlyAndCreateEmitterFunc;
    if (isDefaultFunc == 0) {
        return;
    }
    BOOL proceed = FALSE;
    if (collider == &mCollider) {
        s32 contactResult = ResolveStompContact(collider, 0x480, 1, 0);
        if (contactResult != 0) {
            if (contactResult != 2) {
                RequestStomp(other);
            }
        } else {
            proceed = 1;
        }
    } else {
        proceed = 1;
    }
    if (proceed == 0) {
        return;
    }
    if (GetBlueShellSlideKind(other) == 1) {
        return;
    }
    if (other->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    if (mIsSmall != 0) {
        return;
    }
    mSlopeLineOffTimer = 0x18;
    mSlopeLine.RemoveFromList();
}

void Killer::ReactToStomp() {
    mTargetVelocity.y = -0x4000;
    StartDefeatedFlight(0, 0, -0x300, 0);
    mCollider.RemoveFromColliderList();
    if (mHasSlopeLineAndCollider != 0) {
        mSlopeLine.RemoveFromList();
        mSecondCollider.RemoveFromColliderList();
    }
    if (mIsSmall != 0) {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    }
}

void Killer::ReactToGiantContact() {
    ReactiveObject::ReactToGiantContact();
    if (mHasSlopeLineAndCollider != 0) {
        mSlopeLine.RemoveFromList();
        mSecondCollider.RemoveFromColliderList();
    }
    if (mIsSmall != 0) {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    }
}

void Killer::ReactToEnemyContact() {
    Killer::ReactToStomp();
}

void Killer::ReactToGroundPoundDive() {
    u32 verticalPosition;
    if (mIsSmall != 0) {
        ReactiveObject::ReactToGroundPoundDive();
        return;
    }
    SlotPlayer *slotObject = GetObjectBySlot(mOwnerSlot);
    Vector centerPosition = ComputeVectorSum(mPos, mCenterOffset);
    mDefeated = 1;
    mCollider.RemoveFromColliderList();
    mSlopeLine.RemoveFromList();
    mSecondCollider.RemoveFromColliderList();
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < GetSlotCount(); slotIndex++) {
        SlotPlayer *otherSlotObject = GetObjectBySlot(slotIndex);
        if (otherSlotObject != NULL && otherSlotObject->mLinkedObject == this) {
            TryUnlinkObject(otherSlotObject, this);
        }
    }

    if (slotObject->mStompChainCount < SLOT_PLAYER_STATE_STOMP_CHAIN_LIMIT) {
        slotObject->mStompChainCount = slotObject->mStompChainCount + 1;
    }
    slotObject->mStompJumpKind = slotObject->mStompJumpKind + 1;
    slotObject->mStompJumpKind = slotObject->mStompJumpKind % 4;
    if (slotObject->mStompChainCount > SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP) {
        slotObject->mStompChainCount = SLOT_PLAYER_STATE_STOMP_CHAIN_CLAMP;
    }
    if (mScoreKind == 0) {
        AddScoreAtOffsetUnlessTwoSlots(slotObject->mStompChainCount, 0, 0x18000, mOwnerSlot);
    } else if (mScoreKind == 1) {
        AddScoreAtOffset(slotObject->mStompChainCount, 0, 0x18000, mOwnerSlot);
    }
    Vector burstPosition;
    verticalPosition = mPos.y;
    burstPosition.x = mPos.x;
    burstPosition.y = verticalPosition;
    burstPosition.z = 0x200000;
    CreateEmitterAt(0x76, &burstPosition);
    CreateEmitterAt(0x77, &burstPosition);
    CreateEmitterAt(0x78, &burstPosition);
    StartSoundId(SE_EMY_KAME_KERU, &centerPosition);
    RequestEndAndAdjustEntry(1);
}

BOOL Killer::TryResolveSlopeLineContacts() {
    SlotPlayer *kindOneObject;
    SlotPlayer *kindTwoObject = NULL;  // PORT
    s32 seen = 0;
    LineAttachment *node = mSlopeLine.mFirstRider;
    while (node != NULL) {
        SlotPlayer *touchingObject = (SlotPlayer *) node->mOwner;
        u8 kind = touchingObject->mGroup;
        if (kind == 1) {
            seen = 1;
            kindOneObject = touchingObject;
        } else if (kind == 2) {
            seen = 2;
            kindTwoObject = touchingObject;
        } else if (kind == 0) {
            seen = 3;
        }
        node = node->mNextObject;
    }
    if ((u32) (seen - 1) <= 1) {
        if (seen == 1) {
            if (kindOneObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
                if (kindOneObject->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                    ResolvePlayerStomp(kindOneObject, 0x480, 0);
                    Killer::ReactToStomp();
                } else {
                    mOwnerSlot = kindOneObject->mOwnerSlot;
                    Killer::ReactToGroundPoundDive();
                }
                return TRUE;
            }
            if (kindOneObject->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                s32 scaledAmount = kindOneObject->mPowerRecord->mJumpSpeed + 0x480;
                if (kindOneObject->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
                    scaledAmount = ((s64) scaledAmount * 0xd00 + 0x800) >> 12;
                } else if (IsSpeedTableIndexOne(kindOneObject)) {
                    scaledAmount = ((s64) scaledAmount * 0xd80 + 0x800) >> 12;
                }
                if (kindOneObject->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) {
                    Vector burstPosition(kindOneObject->mPos.x, kindOneObject->mPos.y, 0x200000);
                    CreateEmitterAt(0xf5, &burstPosition);
                    CreateEmitterAt(0xf6, &burstPosition);
                    CreateEmitterAt(0xf7, &burstPosition);
                }
                kindOneObject->TryJumpWithSpeed(scaledAmount, 0, 0, 1, kindOneObject->mStompJumpKind);
                StartSoundId(mStompSoundId, &mPos);
                gPostStompTimer = 4;
                return TRUE;
            }
            ResolvePlayerStomp(kindOneObject, 0x480, 0);
        }
        if (kindTwoObject != NULL && kindTwoObject->mKindNumber == PROCESS_KIND_CONTENT_OBJECT) {  // PORT: only a player: none
            return FALSE;
        }
        Killer::ReactToStomp();
        return TRUE;
    }
    if (seen == 3) {
        mScalePulseRemaining = 0x18;
        mScalePulse = 0x1000;
    }
    return FALSE;
}

void Killer::InitSlopeLine() {
    u32 tableIndex = mFacing * 4;
    mSlopeLine.SetupFromArgs(this, gSlopeLineByFacing[tableIndex], gSlopeLineByFacing[tableIndex + 1],
                             gSlopeLineByFacing[tableIndex + 2], gSlopeLineByFacing[tableIndex + 3]);
    mSlopeLine.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mSlopeLine.AddToList();
    mHasSlopeLineAndCollider = 1;
}

void Killer::GrowScaleDepthToHeight() {
    mScale.z = mScale.z + 32;
    s32 heightScale = mScale.y;
    if (mScale.z >= heightScale) {
        mScale.z = heightScale;
    }
}

void Killer::AdvanceTiltBetweenLimits() {
    if (mIsSmall == 0) {
        return;
    }
    u8 speedKind = gTiltSpeedKindPattern[mSpeedPatternIndex];
    if (mIsTiltDecreasing == 0) {
        mRotation.mAngleZ = mRotation.mAngleZ + (s16) gTiltSpeedPerCallByKind[speedKind];
        s16 limit = gTiltLimitByKind[speedKind];
        if (mRotation.mAngleZ < limit) {
            return;
        }
        mRotation.mAngleZ = limit;
        mIsTiltDecreasing = 1;
        mPos.z = 0xc0000;
        mSpeedPatternIndex = (mSpeedPatternIndex + 1) & 15;
    } else {
        mRotation.mAngleZ = mRotation.mAngleZ - (s16) gTiltSpeedPerCallByKind[speedKind];
        s16 negativeLimit = -gTiltLimitByKind[speedKind];
        if (mRotation.mAngleZ > negativeLimit) {
            return;
        }
        mRotation.mAngleZ = negativeLimit;
        mIsTiltDecreasing = 0;
        mPos.z = 0xc0000;
        mSpeedPatternIndex = (mSpeedPatternIndex + 1) & 15;
    }
}

BOOL Killer::AdvanceFlyAndCreateEmitter() {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCurrentFuncStep = step + 1;
        mUnk_5e0 = 0;
        mSpeedPatternIndex = 0;
    } else if (step != FUNC_STEP_EXIT) {
        AdvancePosByVelocity();
        if (mHighParamNibble != 0) {
            mPos.x = mPos.x + gSlotViewVelocity[0].x;
        }
        if (mEmitterStartTimer != 0) {
            mEmitterStartTimer = mEmitterStartTimer - 1;
        }
        if (mStartTimer != 0) {
            mStartTimer = mStartTimer - 1;
        }
        if (mIsSmall == 0) {
            if (mStartTimer < 40) {
                GrowScaleDepthToHeight();
            }
            if (mStartTimer == 0) {
                mPos.z = 0xc0000;
            }
            if (mFacing != FACING_RIGHT) {
                mRotation.mAngleZ = mRotation.mAngleZ - 0x200;
            } else {
                mRotation.mAngleZ = mRotation.mAngleZ + 0x200;
            }
        } else {
            if (mStartTimer == 0) {
                AdvanceTiltBetweenLimits();
            }
        }
        if (mEmitterStartTimer == 0) {
            if (mEmitterDepthTimer != 0) {
                mEmitterDepthTimer = mEmitterDepthTimer - 1;
            }
            Vector emitterOrigin(mPos);
            if (mEmitterDepthTimer != 0) {
                emitterOrigin.z = 0x40000;
            } else {
                emitterOrigin.z = 0x80000;
            }
            if (mIsSmall == 0) {
                emitterOrigin.x = emitterOrigin.x + gBigRearOffsetXByFacing[mFacing];
                mEmitterHandle = KeepOrAddEmitterEntry(mEmitterHandle, 0xdd, emitterOrigin, NULL, NULL, NULL, NULL);
            } else {
                emitterOrigin.x = emitterOrigin.x + gSmallRearOffsetXByFacing[mFacing];
                mEmitterHandle = KeepEmitter207At(emitterOrigin.x, emitterOrigin.y, emitterOrigin.z);
                u8 shotCount = gSmallShotCount;
                if (coop_rules_slots() != 2) {
                    if (shotCount < 8) {
                        SetEmitterWordByHandle(mEmitterHandle, 0x13b);
                        SetEmitterHalfwordByHandle(mEmitterHandle, 0x16);
                    } else {
                        SetEmitterWordByHandle(mEmitterHandle, 0xee);
                        SetEmitterHalfwordByHandle(mEmitterHandle, 0x11);
                    }
                } else {
                    SetEmitterWordByHandle(mEmitterHandle, 0xee);
                    SetEmitterHalfwordByHandle(mEmitterHandle, 0x11);
                }
            }
        }
        if (mIsSmall == 0) {
            TryResolveSlopeLineContacts();
        }
    }
    return TRUE;
}

BOOL Killer::TryCreateModelsOrLocateTexture() {
    if (mIsSmall != 0) {
        if (!mModel.InitModelRenderObject(FindSlotFileData(0xc70a056f), 0, 0)) {
            return FALSE;
        }
    } else {
        if (!mModel.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_MAG_KILLER_NSBMD), 0, 0)) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 Killer::TryInitOnCreate() {
    u32 heading;
    u32 direction;
    if (mKindNumber == PROCESS_KIND_KILLER) {
        mIsSmall = 1;
        gSmallShotCount++;
    } else {
        mIsSmall = 0;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    u32 parameter = mCreationParam;
    mHighParamNibble = parameter >> 28 & 15;
    mIsTiltDecreasing = 0;
    mHasSlopeLineAndCollider = 0;
    mEmitterHandle = 0;
    mSlopeLineOffTimer = 0;
    mPendingReactions = mPendingReactions & ~6;
    heading = parameter & 15;
    direction = parameter >> 4 & 15;
    if (mIsSmall == 0) {
        mScale.x = 0x5000;
        mScale.y = 0x5000;
        mScale.z = 0x5000;
        mCollider.SetupCollider(this, &gBigShotColliderParams, 0);
        mCenterOffset.x = 0;
        mCenterOffset.y = 0;
        mCenterOffset.z = 0;
        mEndBoundsSize.mX = 0x40;
        mEndBoundsSize.mY = 0x30;
        mViewBoundsSize.mX = 0x40;
        mViewBoundsSize.mY = 0x30;
    } else {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        mCollider.SetupCollider(this, &gSmallShotColliderParams, 0);
        mCenterOffset.x = 0;
        mCenterOffset.y = 0;
        mCenterOffset.z = 0;
        mEndBoundsSize.mX = 0x20;
        mEndBoundsSize.mY = 0x10;
        mViewBoundsSize.mX = 0x20;
        mViewBoundsSize.mY = 0x10;
    }
    mCollider.AddToColliderList();
    if (heading <= 1) {
        if (heading == 1) {
            mFacing = direction;
        } else {
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
        }
        mVelocity.x = gVelocityXByFacing[mFacing];
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = gShotTargetVelocityXByFacing[mFacing];
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mRotation.mAngleY = gShotYawByFacing[mFacing];
        if (mIsSmall == 0) {
            mStartTimer = KILLER_BIG_START_FRAMES;
            mEmitterStartTimer = KILLER_BIG_START_FRAMES;
            mEmitterDepthTimer = KILLER_BIG_EMITTER_DEPTH_FRAMES;
        } else {
            mStartTimer = KILLER_SMALL_START_FRAMES;
            mEmitterStartTimer = KILLER_SMALL_START_FRAMES;
            mEmitterDepthTimer = KILLER_SMALL_EMITTER_DEPTH_FRAMES;
        }
        SetCurrentFunc(&gAdvanceFlyAndCreateEmitterFunc);
    } else if (heading < 10) {
        if (heading - 2 <= 1) {
            mFacing = heading - 2;
        }
        mVelocity.x = (gVelocityXByFixedHeading - 2)[heading];
        mVelocity.y = (gVelocityYByFixedHeading - 2)[heading];
        mVelocity.z = 0;
        mTargetVelocity.x = (gVelocityXByFixedHeading - 2)[heading];
        mTargetVelocity.y = (gVelocityYByFixedHeading - 2)[heading];
        mTargetVelocity.z = 0;
        mRotation.mAngleY = -ANGLE_QUARTER_TURN;
        mRotation.mAngleX = gPitchByFixedHeading[heading];
        mStartTimer = 0;
        mScale.z = mScale.y;
        SetCurrentFunc(&gAdvanceFlyAndCreateEmitterFunc);
    }
    if (mIsSmall == 0) {
        InitSlopeLine();
        mSecondCollider.SetupCollider(this, &gBigShotColliderParams, 0);
        mSecondCollider.mShapeKind = COLLIDER_SHAPE_KIND_X_SLOPE;
        mColliderOffsetY = 0;
        mColliderHalfWidth = 0x15000;
        mColliderHalfHeight = 0x1c000;
        mHasSlopeLineAndCollider = 1;
        s32 leftTopOffset;
        s32 leftBottomOffset;
        s32 rightTopOffset;
        s32 rightBottomOffset;
        s32 colliderOffset = 0xa000;
        s32 deepBottomOffset = 0x18000;
        if (mFacing != FACING_RIGHT) {
            mColliderOffsetX = colliderOffset;
            mSecondCollider.mParams.mOffsetX = -0x16000;
            mSecondCollider.mParams.mOffsetY = 0;
            mSecondCollider.mParams.mHalfWidth = 0xb000;
            mSecondCollider.mParams.mHalfHeight = 0;
            leftBottomOffset = -colliderOffset;
            rightBottomOffset = -deepBottomOffset;
            leftTopOffset = 0x3000;
            rightTopOffset = 0x14000;
        } else {
            mColliderOffsetX = -colliderOffset;
            mSecondCollider.mParams.mOffsetX = 0x16000;
            mSecondCollider.mParams.mOffsetY = 0;
            mSecondCollider.mParams.mHalfWidth = 0xb000;
            mSecondCollider.mParams.mHalfHeight = 0;
            leftBottomOffset = -deepBottomOffset;
            leftTopOffset = 0x14000;
            rightTopOffset = 0x3000;
            rightBottomOffset = -colliderOffset;
        }
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        mSecondCollider.mFirstEdgeStartOffset = leftTopOffset;
        mSecondCollider.mSecondEdgeStartOffset = leftBottomOffset;
        mSecondCollider.mFirstEdgeEndOffset = rightTopOffset;
        mSecondCollider.mSecondEdgeEndOffset = rightBottomOffset;
        mSecondCollider.AddToColliderList();
    } else {
        if (mFacing != FACING_RIGHT) {
            mCollider.mParams.mOffsetX = -0x2000;
        } else {
            mCollider.mParams.mOffsetX = 0x2000;
        }
        mCollider.mParams.mHalfWidth = 0xc000;
    }
    return 1;
}

BOOL Killer::AdvanceNormalState() {
    if (mIsSmall == 0) {
        if (mSlopeLineOffTimer != 0) {
            mSlopeLineOffTimer = mSlopeLineOffTimer - 1;
        }
        if (mSlopeLineOffTimer == 1) {
            mSlopeLine.AddToList();
        }
    }
    AdvanceCurrentFuncOrDefault();
    if (mHasSlopeLineAndCollider != 0) {
        PointLine *lineObject = &mSlopeLine;
        lineObject->RefreshPointsFromOwner();
        mSecondCollider.ResetContactsKeepPrevBits();
    }
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

s32 Killer::DrawObject() {
    Vector drawPosition(mPos);
    Rotation drawAngles = mRotation;
    RefreshDrawScale();
    CallWrapPositionFunc(&drawPosition, &drawAngles, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawAngles.mAngleX, drawAngles.mAngleY, drawAngles.mAngleZ);
    mModel.mDrawMatrix = gScratchMatrix;
    ModelRender *modelPtr = &mModel;
    modelPtr->DrawWithScale(&mDrawScale);
    return 1;
}

void Killer::NotifyEndRequested() {}

s32 Killer::Release() {
    if (mIsSmall != 0) {
        gSmallShotCount = gSmallShotCount - 1;
    }
    if (mHasSlopeLineAndCollider != 0) {
        mSlopeLine.RemoveFromList();
        mSecondCollider.RemoveFromColliderList();
    }
    return 1;
}

Killer *TryCreateSmallShotBelowCount(Vector *position, u32 parameter, u32 maxCount) {
    if (maxCount != 0 && gSmallShotCount >= maxCount) {
        return NULL;
    }
    if (parameter & 0xf0000000) {
        if (parameter & 0x20000000) {
            StartSoundId(SE_EMY_KILLER_SHOT, position);
        }
    } else {
        StartSoundId(SE_EMY_KILLER_SHOT, position);
    }
    return CreateWithStartValuesAs<Killer>(PROCESS_KIND_KILLER, parameter, position, NULL, NULL, NULL);
}

Process *CreateBigShot(Vector *position, u32 parameter) {
    StartSoundId(SE_EMY_KILLER_SHOT, position);
    return CreateWithStartValues(PROCESS_KIND_MAG_KILLER, parameter, position, NULL, NULL, NULL);
}
