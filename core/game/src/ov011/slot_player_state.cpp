#include "coop.h"  // PORT: coop
#include "ov011/slot_player_state.h"
#include "main/save_blocks.h"
#include "fixed12.h"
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
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov011/slot_player_facing_power_acceleration.h"
#include "main/slot_input.h"
#include "autoload_3/slot_and_material_texture_state.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/screen_transition.h"
#include "main/sound_requests.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "main/view_bounds_checks.h"
#include "main/screen_transition_process.h"
#include "ov000/world_object.h"
#include "main/sound_ids.h"
#include "sequence_archive_slot_control.h"

const TexturePatternRow *gTexturePatternRowsByCharacter[2] = {gTexturePatternRowsByCharacter0,
                                                              gTexturePatternRowsByCharacter1};

static inline BOOL IsSlotPlayerGroupObject(ColliderObject *reactiveObject) {
    return reactiveObject->mGroup == 1;
}

static inline BOOL IsLinkSessionKindSet() {
    return gLinkSessionKind != 0;
}

static inline BOOL IsKindEqual(u8 kind, s32 expectedKind) {
    return kind == expectedKind;
}

static inline BOOL IsSameReactiveObject(ColliderObject *firstObject, ColliderObject *secondObject) {
    return firstObject == secondObject;
}

void SlotPlayerState::RefreshInputBits() {
    mDownBits = gSlotDownBits[mOwnerSlot];
    mPressedBits = gSlotPressedBits[mOwnerSlot];
}

void SlotPlayerState::ClearInputBits() {
    mDownBits = 0;
    mPressedBits = 0;
}

void SlotPlayerState::ClearHorizontalInputBits() {
    mDownBits &= ~0x30;
    mPressedBits &= ~0x30;
}

s32 SlotPlayerState::GetDirectionDownBits() {
    return mDownBits & 0xf0;
}

BOOL SlotPlayerState::IsAnyDirectionPressed() {
    return mPressedBits & 0xf0;
}

BOOL SlotPlayerState::IsUpKeyDown() {
    return mDownBits & SLOT_PLAYER_STATE_KEY_UP;
}

BOOL SlotPlayerState::IsDownKeyDown() {
    return mDownBits & SLOT_PLAYER_STATE_KEY_DOWN;
}

BOOL SlotPlayerState::IsLeftKeyDown() {
    return mDownBits & SLOT_PLAYER_STATE_KEY_LEFT;
}

BOOL SlotPlayerState::IsRightKeyDown() {
    return mDownBits & SLOT_PLAYER_STATE_KEY_RIGHT;
}

BOOL SlotPlayerState::IsDownKeyPressed() {
    return mPressedBits & SLOT_PLAYER_STATE_KEY_DOWN;
}

BOOL SlotPlayerState::IsProjectileMaskPressed() {
    return mPressedBits & gSlotActionMasks[mOwnerSlot].mProjectileMask;
}

BOOL SlotPlayerState::IsProjectileMaskDown() {
    return mDownBits & gSlotActionMasks[mOwnerSlot].mProjectileMask;
}

BOOL SlotPlayerState::IsJumpMaskPressed() {
    return mPressedBits & gSlotActionMasks[mOwnerSlot].mJumpMask;
}

BOOL SlotPlayerState::IsJumpMaskDown() {
    return mDownBits & gSlotActionMasks[mOwnerSlot].mJumpMask;
}

BOOL SlotPlayerState::IsRunMaskPressed() {
    return mPressedBits & gSlotActionMasks[mOwnerSlot].mRunMask;
}

BOOL SlotPlayerState::IsRunMaskDown() {
    return mDownBits & gSlotActionMasks[mOwnerSlot].mRunMask;
}

BOOL SlotPlayerState::IsOnlyUpKeyDown() {
    if (mDownBits & 0xb0) {
        return FALSE;
    }
    return mDownBits & SLOT_PLAYER_STATE_KEY_UP;
}

BOOL SlotPlayerState::IsOnlyDownKeyDown() {
    if (mDownBits & 0x70) {
        return FALSE;
    }
    return mDownBits & SLOT_PLAYER_STATE_KEY_DOWN;
}

BOOL SlotPlayerState::IsRunKeyDown() {
    return IsRunMaskDown();
}

BOOL SlotPlayerState::IsRunKeyPressed() {
    return IsRunMaskPressed();
}

BOOL SlotPlayerState::IsCarryKeyDownSettingOneOrTwo() {
    if ((u32) ((gKeySetting + 0xff) & 0xff) <= 1) {
        return IsProjectileMaskDown();
    }
    return IsRunMaskDown();
}

BOOL SlotPlayerState::IsCarryKeyPressedSettingOneOrTwo() {
    if ((u32) ((gKeySetting + 0xff) & 0xff) <= 1) {
        return IsProjectileMaskPressed();
    }
    return IsRunMaskPressed();
}

BOOL SlotPlayerState::IsCarryKeyDownSettingTwo() {
    if (gKeySetting == 2) {
        return IsProjectileMaskDown();
    }
    return IsRunMaskDown();
}

BOOL SlotPlayerState::IsCarryKeyPressedSettingTwo() {
    if (gKeySetting == 2) {
        return IsProjectileMaskPressed();
    }
    return IsRunMaskPressed();
}

BOOL SlotPlayerState::IsProjectileKeyPressed() {
    if (gKeySetting == 2) {
        return IsProjectileMaskPressed();
    }
    return IsRunMaskPressed();
}

BOOL SlotPlayerState::IsJumpKeyPressed() {
    return IsJumpMaskPressed();
}

BOOL SlotPlayerState::IsJumpKeyDown() {
    return IsJumpMaskDown();
}

s32 SlotPlayerState::GetHorizontalDownBits() {
    return (mDownBits & 0x30) >> 4;
}

BOOL SlotPlayerState::IsDownKeyDownWrapper() {
    return IsDownKeyDown();
}

BOOL SlotPlayerState::IsOnlyDownKeyPressed() {
    if (GetDirectionDownBits() & 0x70) {
        return FALSE;
    }
    return IsDownKeyPressed();
}

BOOL SlotPlayerState::IsOnlyDownKeyDownViaDirectionBits() {
    if (GetDirectionDownBits() & 0x70) {
        return FALSE;
    }
    return IsDownKeyDown();
}

BOOL SlotPlayerState::IsDownKeyDownForApproachWrapper() {
    return IsDownKeyDown();
}

BOOL SlotPlayerState::IsUpKeyDownWrapper() {
    return IsUpKeyDown();
}

BOOL SlotPlayerState::IsRightKeyDownWrapper() {
    return IsRightKeyDown();
}

BOOL SlotPlayerState::IsLeftKeyDownWrapper() {
    return IsLeftKeyDown();
}

BOOL SlotPlayerState::IsUpKeyDownWithoutHorizontal() {
    if (mDownBits & 0x30) {
        return FALSE;
    }
    return IsUpKeyDown();
}

s32 SlotPlayerState::GetPressedDirectionJumpRunBits() {
    s32 slot = mOwnerSlot;
    return mPressedBits & (gSlotActionMasks[slot].mJumpMask | 0xf0 | gSlotActionMasks[slot].mRunMask);
}

BOOL SlotPlayerState::IsJumpKeyPressedRecently() {
    s32 *entryPtr = gJumpPressedHistory[mOwnerSlot];
    s32 i;
    for (i = 0; i < 4; i++, entryPtr++) {
        if (*entryPtr != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

SlotPlayerState::SlotPlayerState() {
    mGroup = 1;
    mGroupMask = (1 << mGroup) | 0x80;
    mTableSetIndex = (mCreationParam & 0xf0) >> 4;
    mActionsBlocked = 0;
    s8 ownerSlot = mCreationParam & 0xf;
    SetOwnerSlot(ownerSlot);
    mInitialOwnerSlot = ownerSlot;
    mMainTileContact.mOwnerSlot = ownerSlot;
    mPaused = 0;
}

SlotPlayerState::~SlotPlayerState() {}

s16 SlotPlayerState::ComputeFacingAngle(s32 facingIndex) {
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            if (mActionFlags & PLAYER_FLAG_CARRYING) {
                return gDefaultFacingAngles[facingIndex];
            }
            return gBlueShellFacingAngles[facingIndex];
        case SLOT_PLAYER_STATE_POWER_GIANT:
            return gGiantFacingAngles[facingIndex];
        default:
            return gDefaultFacingAngles[facingIndex];
    }
}

void SlotPlayerState::RecordPowerForSlot() {
    s8 power = mPower;
    s32 slot = mOwnerSlot;
    switch (power) {
        case 0:
        case 1:
        case SLOT_PLAYER_STATE_POWER_PROJECTILE:
        case SLOT_PLAYER_STATE_POWER_TINY:
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            SetSlotPower(slot, power);
            return;
        case SLOT_PLAYER_STATE_POWER_GIANT:
            if ((u8) (gObjectRequestBits & 2) == 0) {
                SetSlotPower(slot, power);
                return;
            }
        default:
            SetSlotPower(slot, 1);
    }
}

void SlotPlayerState::PauseOtherSlotObjects() {
    s32 i;
    for (i = 0; i < 2; i++) {
        SlotPlayer *slotPlayer = gObjectBySlot[i];
        if (slotPlayer != NULL && mOwnerSlot != slotPlayer->mOwnerSlot) {
            slotPlayer->mPaused = 1;
        }
    }
}

void SlotPlayerState::ResumeOtherSlotObjects() {
    s32 i;
    for (i = 0; i < 2; i++) {
        SlotPlayer *slotPlayer = gObjectBySlot[i];
        if (slotPlayer != NULL && mOwnerSlot != slotPlayer->mOwnerSlot) {
            slotPlayer->mPaused = 0;
        }
    }
}

void SlotPlayerState::RequestPauseOtherSlotObjects() {
    if (gCourseSetupFlags & 0x10) {
        gCourseSceneFlags |= 1;
        PauseOtherSlotObjects();
    }
}

void SlotPlayerState::RequestResumeOtherSlotObjects() {
    gCourseSceneFlags |= 4;
    ResumeOtherSlotObjects();
}

BOOL SlotPlayerState::TryJumpWithSpeed(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain, s8 jumpKind) {
    return FALSE;
}

BOOL SlotPlayerState::TryJumpWithSpeedAndTimer(s32 jumpSpeed, s16 noGravityFrames, u8 inputLockFrames, u8 soundFlag,
                                               u8 refreshChain, s8 jumpKind) {
    return FALSE;
}

BOOL SlotPlayerState::TryForceJumpWithSpeed(s32 jumpSpeed) {
    return FALSE;
}

BOOL SlotPlayerState::TryEnterGuidedThenPrevFuncState() {
    return FALSE;
}

BOOL SlotPlayerState::TryEnterGuidedByObjectState() {
    return FALSE;
}

BOOL SlotPlayerState::TryTakeDamage(ColliderObject *other, s32 knockBackSpeedX, u32 knockBackSpeedY, s32 reactionKind) {
    return FALSE;
}

BOOL SlotPlayerState::StartSquatOrClearUpwardSpeed() {
    return FALSE;
}

BOOL SlotPlayerState::KnockBackOrNudgeLight(PlaneVector *knockBackVector) {
    return FALSE;
}

BOOL SlotPlayerState::KnockBackOrNudgeHeavy(PlaneVector *knockBackVector) {
    return FALSE;
}

BOOL SlotPlayerState::TryKnockBackHeavy(PlaneVector *knockBackVector, s32 losesUpToThreeCoins) {
    return FALSE;
}

BOOL SlotPlayerState::TryKnockBackLight(PlaneVector *knockBackVector) {
    return FALSE;
}

BOOL SlotPlayerState::TryCarryObject(ColliderObject *objectToCarry) {
    return FALSE;
}

BOOL SlotPlayerState::TryLinkObjectToZeroAnimation(ReactiveObject *objectToLink) {
    return FALSE;
}

BOOL SlotPlayerState::TryUnlinkFromZeroAnimation() {
    return FALSE;
}

BOOL SlotPlayerState::TryLinkObjectToMonkeyWait(ReactiveObject *objectToLink) {
    return FALSE;
}

BOOL SlotPlayerState::TryUnlinkFromMonkeyWait() {
    return FALSE;
}

BOOL SlotPlayerState::TryEnterCarriedStateAtPoint(ReactiveObject *objectToLink, Vector *anchorPoint,
                                                  s32 angleXComplement, s16 facingAngle) {
    return FALSE;
}

BOOL SlotPlayerState::TryLaunchFromCarriedState(ReactiveObject *reactiveObject, s32 speed, s32 angleXComplement,
                                                s16 facingAngle, s32 useShootFlight, s32 unusedWord,
                                                s16 verticalHoldFrameCount) {
    return FALSE;
}

BOOL SlotPlayerState::TryEnterAttachedState() {
    return FALSE;
}

BOOL SlotPlayerState::func_v39() {
    return FALSE;
}

BOOL SlotPlayerState::IsFreeOfPinnedStates() {
    return FALSE;
}

BOOL SlotPlayerState::TryEnterGroundedState() {
    return FALSE;
}

void SlotPlayerState::RefreshContactFlags(BOOL checkCrushAndDepth) {}

void SlotPlayerState::EaseTowardPointAndFace(Vector *targetPos, s16 angleY, u8 facing) {}

BOOL SlotPlayerState::TryShrinkScaleY() {
    return FALSE;
}

BOOL SlotPlayerState::TryEnterInertAction(s32 actionArgument) {
    return FALSE;
}

BOOL SlotPlayerState::EnterDefaultAction() {
    return TRUE;
}

void SlotPlayerState::SetFactorAnglesAndPosition(s32 drawScaleFactor, Rotation *rotation, Vector *pos) {}

s32 SlotPlayerState::RequestStopAndFaceToward(s32 facePosX) {
    return -1;
}

s32 SlotPlayerState::RequestStop() {
    return -1;
}

void SlotPlayerState::StartApproachPoint(s32 startWhenZero) {}

void SlotPlayerState::SetApproachPoint(s32 posX, s32 posY, s32 posZ) {}

Vector SlotPlayerState::GetAttachPosition() {
    Vector position;
    Vec3 *nodeTranslation = &mCharacterModel.mNodeMatrices[0].mRows[3];
    position.x = nodeTranslation->x;
    position.y = nodeTranslation->y;
    position.z = nodeTranslation->z;
    return position;
}

void SlotPlayerState::StartStopInPlaceAction() {}

void SlotPlayerState::StartApproachTargetPosAndColor(Vector *targetPos) {}

void SlotPlayerState::SetDrivenPosXAndAnglePerCall(s32 drivenPosX, s16 drivenAnglePerCall) {}

BOOL SlotPlayerState::IsUpKeyDownInGroundMove() {
    return FALSE;
}

BOOL SlotPlayerState::func_v57() {
    return FALSE;
}

BOOL SlotPlayerState::func_v58() {
    return FALSE;
}

BOOL SlotPlayerState::TryClaimForApproach() {
    return FALSE;
}

void SlotPlayerState::StartApproachTargetPosAndFlag(Vector *targetPos) {}

void SlotPlayerState::StartApproachTargetPosVerticalOnly(Vector *targetPos) {}

void SlotPlayerState::StartApproachTargetPosBelow(Vector *targetPos) {}

BOOL SlotPlayerState::func_v63() {
    return FALSE;
}

BOOL SlotPlayerState::AreActionsOpenForKind() {
    switch (mKind) {
        case 0:
        case SLOT_PLAYER_KIND_PUSH:
        case SLOT_PLAYER_KIND_TREE_CLIMB:
        case SLOT_PLAYER_KIND_GUIDED:
            if (mActionsBlocked == 0) {
                return TRUE;
            }
            break;
        case 3:
        case SLOT_PLAYER_KIND_KNOCK_BACK_OR_E_SHOCK:
        case SLOT_PLAYER_KIND_DEATH:
            break;
    }
    return FALSE;
}

BOOL SlotPlayerState::TryEnterCapturedState() {
    return FALSE;
}

void SlotPlayerState::RefreshSpeedTables(u8 speedTableIndex) {}

BOOL SlotPlayerState::TryEnterStruggleState() {
    return FALSE;
}

BOOL SlotPlayerState::TrySwitchPowerAtOnce(s32 power) {
    return FALSE;
}

Vector SlotPlayerState::GetPositionWithHeightOffset() {
    Vector position(mPos);
    return position;
}

void SlotPlayerState::StartEmitterTimer() {}

void SlotPlayerState::CreateEmitterPair() {
    CreateEmitterAt(0xaa, &mPos);
    CreateEmitterAt(0xab, &mPos);
}

BOOL SlotPlayerState::TryJumpWithSpeedIgnoreJumpKey(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain,
                                                    s8 jumpKind) {
    if (TryJumpWithSpeed(jumpSpeed, noGravityFrames, soundFlag, refreshChain, jumpKind)) {
        mStatusFlags |= PLAYER_FLAG_IGNORE_JUMP_KEY;
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayer::TryJumpWithSpeedAlwaysRiseBands(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain,
                                                 s8 jumpKind) {
    if (TryJumpWithSpeed(jumpSpeed, noGravityFrames, soundFlag, refreshChain, jumpKind)) {
        mStatusFlags |= PLAYER_FLAG_ALWAYS_RISE_BANDS;
        return TRUE;
    }
    return FALSE;
}

BOOL SlotPlayerState::TryJumpWithSpeedAndFlagFastRise(s32 jumpSpeed, s16 noGravityFrames, u8 soundFlag, u8 refreshChain,
                                                      s8 jumpKind) {
    if (TryJumpWithSpeed(jumpSpeed, noGravityFrames, soundFlag, refreshChain, jumpKind)) {
        mMotionFlags |= PLAYER_FLAG_FAST_RISE;
        return TRUE;
    }
    return FALSE;
}

BOOL TryUnlinkObject(SlotPlayer *slotPlayer, ColliderObject *reactiveObject) {
    slotPlayer->mActionFlags &= ~PLAYER_FLAG_CARRYING;
    if (IsSameReactiveObject(slotPlayer->mLinkedObject, reactiveObject)) {
        slotPlayer->LinkObject(NULL);
        return TRUE;
    }
    return FALSE;
}

void TryAddClampedPosX(SlotPlayer *slotPlayer, s32 delta) {
    if (delta < -0x4000) {
        delta = -0x4000;
    } else if (delta > 0x4000) {
        delta = 0x4000;
    }
    slotPlayer->TryAddPosX(delta);
}

BOOL TryAddPosXAndFlagDirection(SlotPlayer *slotPlayer, s32 delta) {
    if (delta < 0) {
        slotPlayer->mMotionFlags |= PLAYER_FLAG_ADDED_X_NEGATIVE;
        if (delta < -0xf000) {
            delta = -0xf000;
        }
    } else if (delta > 0) {
        slotPlayer->mMotionFlags |= PLAYER_FLAG_ADDED_X_POSITIVE;
        if (delta > 0xf000) {
            delta = 0xf000;
        }
    }
    return slotPlayer->TryAddPosX(delta);
}

BOOL SlotPlayerState::TryAddPosX(s32 delta, ...) {
    if (!IsKindEqual(mKind, SLOT_PLAYER_KIND_TREE_CLIMB)) {
        if (delta < 0) {
            if (!(mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_X_BLOCKED)) {
                mPos.x += delta;
                mMainTileContact.RefreshSideContactFlags(&delta, 0);
                return TRUE;
            }
        } else if (delta > 0) {
            if (!(mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_X_BLOCKED)) {
                mPos.x += delta;
                mMainTileContact.RefreshSideContactFlags(&delta, 0);
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL SlotPlayerState::TryAddPosY(s32 delta) {
    if (delta < 0) {
        if (!(mContactFlags & SLOT_PLAYER_CONTACT_NEGATIVE_Y_BLOCKED)) {
            mPos.y += delta;
            return TRUE;
        }
    } else if (delta > 0) {
        if (!(mContactFlags & SLOT_PLAYER_CONTACT_POSITIVE_Y_BLOCKED)) {
            mPos.y += delta;
            return TRUE;
        }
    }
    return FALSE;
}

Vector GetSlotPlayerNodePosRaised(SlotPlayer *slotPlayer) {
    Vector position;
    Vec3 *nodeTranslation = &slotPlayer->mCharacterModel.mNodeMatrices[4].mRows[3];
    position.x = nodeTranslation->x;
    position.y = nodeTranslation->y;
    position.z = nodeTranslation->z;
    position.y += MUL_FIXED12_ROUNDED(slotPlayer->mPowerScale, 0x8000);
    return position;
}

void SlotPlayerState::ClearEShockFlag() {
    mStatusFlags &= ~PLAYER_FLAG_E_SHOCK;
}

s32 GetBlueShellSlideKind(SlotPlayer *collider) {
    if (collider->mMotionFlags & PLAYER_FLAG_IN_BLUE_SHELL) {
        if (collider->mTargetSpeed != 0) {
            return 2;
        }
        return 1;
    }
    return 0;
}

BOOL IsSpeedTableIndexOne(SlotPlayer *slotPlayer) {
    return slotPlayer->mSpeedTableIndex == 1;
}

void SlotPlayerState::StartPowerTimerByPower() {
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            SetColorTimer(mOwnerSlot, 0x348);
            gUnreadSlotValues[mOwnerSlot] = 0;
            SetGaugeValue(mOwnerSlot, 0);
            break;
        case SLOT_PLAYER_STATE_POWER_TINY:
            SetColorTimer(mOwnerSlot, 0);
            gUnreadSlotValues[mOwnerSlot] = 0x168;
            StartSoundStacked(SE_PLY_CHANGE_MAME, &mPos);
            break;
        default:
            SetColorTimer(mOwnerSlot, 0);
            gUnreadSlotValues[mOwnerSlot] = 0;
            break;
    }
}

BOOL SlotPlayerState::TryRequestAllowedPower(s32 requestedPower) {
    s32 currentPower = mPower;
    if (currentPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        return FALSE;
    }
    switch (requestedPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            return TryRequestPower(requestedPower);
        case SLOT_PLAYER_STATE_POWER_PROJECTILE:
            if (currentPower == 0 || currentPower == 1 || currentPower == SLOT_PLAYER_STATE_POWER_TINY) {
                return TryRequestPower(requestedPower);
            }
            break;
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            if (currentPower != SLOT_PLAYER_STATE_POWER_BLUE_SHELL) {
                return TryRequestPower(requestedPower);
            }
            break;
        case SLOT_PLAYER_STATE_POWER_TINY:
            if (currentPower != SLOT_PLAYER_STATE_POWER_TINY) {
                return TryRequestPower(requestedPower);
            }
            break;
        case 1:
            if (currentPower == 0 || currentPower == SLOT_PLAYER_STATE_POWER_TINY) {
                return TryRequestPower(requestedPower);
            }
            break;
        default:
            return TryRequestPower(requestedPower);
    }
    return FALSE;
}

BOOL SlotPlayerState::TryRequestPower(s32 power) {
    if (IsKindEqual(mKind, SLOT_PLAYER_KIND_DEATH)) {
        return FALSE;
    }
    if (mRequestedPower == power) {
        return FALSE;
    }
    mRequestedPower = power;
    return mPower != mRequestedPower;
}

void SlotPlayerState::NopAfterTryRequestAllowedPower() {}

void SlotPlayerState::SetInvincibleDrawFlag() {
    mStatusFlags |= PLAYER_FLAG_INVINCIBLE_DRAW;
}

void SlotPlayerState::ClearInvincibleDrawFlag() {
    if (mStatusFlags & PLAYER_FLAG_INVINCIBLE_DRAW) {
        mStatusFlags &= ~PLAYER_FLAG_INVINCIBLE_DRAW;
    }
}

void SlotPlayerState::ApplyMaterialTextureIdsIfFlagSet() {
    if (mStatusFlags & PLAYER_FLAG_APPLY_MATERIAL_TEXTURE_IDS) {
        mStatusFlags &= ~PLAYER_FLAG_APPLY_MATERIAL_TEXTURE_IDS;
        mCharacterModel.ApplyMaterialTextureIds();
    }
}

void SlotPlayerState::BlockActions() {
    if (!coop_others_play(mOwnerSlot)) {  // PORT: coop, the time runs for the others
        gCourseGateFlags |= 0x10;
        gTimeRemainingGateFlags |= 0x40;
    }
    mActionsBlocked = 1;
    mCollider.mDisabledBits |= COLLIDER_DISABLED_ACTIONS_BLOCKED;
}

void SlotPlayerState::UnblockActions() {
    gCourseGateFlags &= ~0x10;
    gTimeRemainingGateFlags &= ~0x40;
    mActionsBlocked = 0;
    mCollider.mDisabledBits &= ~COLLIDER_DISABLED_ACTIONS_BLOCKED;
}

void SlotPlayerState::StartInvincibleTimer(s32 timerValue) {
    if (mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
        return;
    }
    gInvincibleTimers[mOwnerSlot] = timerValue;
    RequestSoundForCurrentSlot(2);
    SetInvincibleDrawFlag();
}

void SlotPlayerState::StartSoundUnlessRunning(u32 soundId, Vector *position) {
    StartSoundIdUnlessRunning(soundId, position);
}

void SlotPlayerState::StartSoundUnlessRunningWithVolume(u32 soundId, Vector *position, s32 volume) {
    StartSoundIdUnlessRunningWithVolume(soundId, position, volume);
}

void SlotPlayerState::StartSoundStacked(u32 soundId, Vector *position) {
    StartSoundIdStacked(soundId, position);
}

void SlotPlayerState::StartSoundStackedWithVolume(u32 soundId, Vector *position, s32 volume) {
    StartSoundIdStackedWithVolume(soundId, position, volume);
}

void SlotPlayerState::StopSoundById(u32 soundId) {
    StopSoundId(soundId);
}

void SlotPlayerState::StopSequence(s32 sequenceId) {
    ResumeCurrentSeqAndStopSecondSeq(sequenceId, 30);
    StopSeqAndClearRequest(sequenceId);
}

void SlotPlayerState::StopSequenceForCurrentSlot(s32 sequenceId) {
    if (mOwnerSlot != gCurrentSlot || coop_others_play(mOwnerSlot)) {  // PORT: coop
        return;
    }
    StopSequence(sequenceId);
}

void SlotPlayerState::RequestSoundForCurrentSlot(s32 request) {
    if (mOwnerSlot != gCurrentSlot) {
        return;
    }
    if (IsLinkSessionKindSet() && request == 3) {
        return;
    }
    mActionFlags |= PLAYER_FLAG_SOUND_REQUESTED;
    SetSoundRequest(request);
    mSoundRequest = request;
}

void SlotPlayerState::ClearOwnSoundRequest() {
    if (mActionFlags & PLAYER_FLAG_SOUND_REQUESTED) {
        mActionFlags &= ~PLAYER_FLAG_SOUND_REQUESTED;
        RequestSoundEndIfLastRequest(mSoundRequest);
    }
}

void RefreshSlotViewCenterAndVelocity(SlotPlayer *slotPlayer, s32 slotIndex) {
    Vector viewCenterPos;
    PlaneVector approachTarget;
    Vector currentPos;
    Vector *viewCenterEntry;

    currentPos.x = slotPlayer->mPos.x;
    currentPos.y = slotPlayer->mPos.y;
    currentPos.z = slotPlayer->mPos.z;
    Rotation h(slotPlayer->mRotation);
    switch (slotPlayer->mViewCenterKind) {
        case SLOT_PLAYER_VIEW_FOLLOW_PLAYER:
            viewCenterPos.x = currentPos.x;
            viewCenterPos.y = currentPos.y;
            viewCenterPos.z = currentPos.z;
            break;
        case SLOT_PLAYER_VIEW_APPROACH_ANCHOR_X:
            viewCenterEntry = &gSlotViewCenterPos[slotIndex];
            viewCenterPos.x = viewCenterEntry->x;
            viewCenterPos.y = viewCenterEntry->y;
            viewCenterPos.z = viewCenterEntry->z;
            viewCenterPos.y = currentPos.y;
            viewCenterPos.z = currentPos.z;
            approachTarget.mX = slotPlayer->mGuidedByObjectState.mAnchorPos.x;
            ApproachTargetValueByFraction(&viewCenterPos.x, approachTarget.mX, 0x200, 0x6000, 0x1000);
            break;
        case SLOT_PLAYER_VIEW_APPROACH_ANCHOR_XY:
            viewCenterEntry = &gSlotViewCenterPos[slotIndex];
            viewCenterPos.x = viewCenterEntry->x;
            viewCenterPos.y = viewCenterEntry->y;
            viewCenterPos.z = viewCenterEntry->z;
            viewCenterPos.z = currentPos.z;
            approachTarget.mX = slotPlayer->mGuidedByObjectState.mAnchorPos.x;
            approachTarget.mY = slotPlayer->mGuidedByObjectState.mAnchorPos.y;
            ApproachTargetValueByFraction(&viewCenterPos.x, approachTarget.mX, 0x200, 0x6000, 0x1000);
            ApproachTargetValueByFraction(&viewCenterPos.y, approachTarget.mY, 0x200, 0x6000, 0x1000);
            break;
        case SLOT_PLAYER_VIEW_HOLD_CENTER:
            viewCenterEntry = &gSlotViewCenterPos[slotIndex];
            viewCenterPos.x = viewCenterEntry->x;
            viewCenterPos.y = viewCenterEntry->y;
            viewCenterPos.z = viewCenterEntry->z;
            break;
        case SLOT_PLAYER_VIEW_APPROACH_PLAYER_Y:
            viewCenterEntry = &gSlotViewCenterPos[slotIndex];
            viewCenterPos.x = viewCenterEntry->x;
            viewCenterPos.y = viewCenterEntry->y;
            viewCenterPos.z = viewCenterEntry->z;
            approachTarget.mY = currentPos.y;
            viewCenterPos.x = currentPos.x;
            viewCenterPos.z = currentPos.z;
            if (ApproachTargetValueByFraction(&viewCenterPos.y, approachTarget.mY, 0x200, 0x8000, 0x1000) == 0) {
                slotPlayer->mViewCenterKind = SLOT_PLAYER_VIEW_FOLLOW_PLAYER;
            }
            break;
        case SLOT_PLAYER_VIEW_APPROACH_PLAYER_XY_FAST: {
            s32 xApproachResult;
            viewCenterEntry = &gSlotViewCenterPos[slotIndex];
            viewCenterPos.x = viewCenterEntry->x;
            viewCenterPos.y = viewCenterEntry->y;
            viewCenterPos.z = viewCenterEntry->z;
            viewCenterPos.z = currentPos.z;
            approachTarget.mX = currentPos.x;
            approachTarget.mY = currentPos.y;
            xApproachResult = ApproachTargetValueByFraction(&viewCenterPos.x, approachTarget.mX, 0x800, 0x8000, 0x2000);
            s32 yApproachResult =
                ApproachTargetValueByFraction(&viewCenterPos.y, approachTarget.mY, 0x800, 0x8000, 0x2000);
            if (xApproachResult == 0 && yApproachResult == 0) {
                slotPlayer->mViewCenterKind = SLOT_PLAYER_VIEW_FOLLOW_PLAYER;
            }
            break;
        }
        default: {
            s32 xApproachResult;
            viewCenterEntry = &gSlotViewCenterPos[slotIndex];
            viewCenterPos.x = viewCenterEntry->x;
            viewCenterPos.y = viewCenterEntry->y;
            viewCenterPos.z = viewCenterEntry->z;
            viewCenterPos.z = currentPos.z;
            approachTarget.mX = currentPos.x;
            approachTarget.mY = currentPos.y;
            xApproachResult = ApproachTargetValueByFraction(&viewCenterPos.x, approachTarget.mX, 0x200, 0x8000, 0x1000);
            s32 yApproachResult =
                ApproachTargetValueByFraction(&viewCenterPos.y, approachTarget.mY, 0x200, 0x8000, 0x1000);
            if (xApproachResult == 0 && yApproachResult == 0) {
                slotPlayer->mViewCenterKind = SLOT_PLAYER_VIEW_FOLLOW_PLAYER;
            }
            break;
        }
    }
    gSlotViewCenterPos[slotIndex].x = viewCenterPos.x;
    gSlotViewCenterPos[slotIndex].y = viewCenterPos.y;
    gSlotViewCenterPos[slotIndex].z = viewCenterPos.z;
    gSlotViewVelocity[slotIndex].x = slotPlayer->mVelocity.x;
    gSlotViewVelocity[slotIndex].y = slotPlayer->mVelocity.y;
    gSlotViewVelocity[slotIndex].z = slotPlayer->mVelocity.z;
    gUnreadSlotExecuteBlocked[slotIndex] = gExecuteBlockedMask & 4;
}

BOOL SlotPlayerState::RemoveLifeOnce() {
    if (mLifeRemoved == 0) {
        s32 slot = mOwnerSlot;
        u32 livesRemaining = RemoveLifeFromSlot(slot);
        mLifeRemoved = 1;
        AddLifeRemovalIfTimeRemaining(slot);
        if (coop_others_play(slot)) return livesRemaining != 0;  // PORT: coop, the level goes on
        if (gIsObjectRequestLocked == 0) {
            gScreenTransitionHolder.mScreenTransition.mShapeIndex[mOwnerSlot] = 2;
        }
        if (IsLinkSessionKindSet()) {
            if (livesRemaining != 0) {
                return TRUE;
            }
        } else if (livesRemaining != 0) {
            RequestFadeOutByFlags(0);
        } else {
            NopSlotSaveBlock(gSaveCache.mSlotIndexBlock.mSlotIndex, &gSaveCache);
            RequestFadeOutAndEnableSubScreen(14, 0);
        }
    }
    return FALSE;
}

void SlotPlayer::LinkObject(ColliderObject *object) {
    mLinkedObject = object;
    if (mLinkedObject == NULL) {
        return;
    }
    if (IsSlotPlayerGroupObject(mLinkedObject)) {
        return;
    }
    mLinkedObject->SetOwnerSlot(mOwnerSlot);
}

void SlotPlayerState::SetPosXY(Vector *point) {
    mPos.x = point->x;
    mPos.y = point->y;
}

s32 SlotPlayerState::ScaleForTinyPower(s32 value) {
    switch (mPower) {
        case SLOT_PLAYER_STATE_POWER_TINY:
            return MUL_FIXED12_ROUNDED(value, 0xd00);
    }
    return value;
}

s32 SlotPlayer::ComputeScaleLevel() {
    s32 scaleY = mScale.y;
    if (scaleY < 0xacc) {
        return 0;
    }
    if (scaleY < 0x1599) {
        return 1;
    }
    if (scaleY < 0x2000) {
        return 2;
    }
    return 3;
}

ApproachPoint::ApproachPoint() : mPos(0, 0, 0) {}

ApproachPoint::~ApproachPoint() {}
