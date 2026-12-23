#include "ov017/thunder_jugem.h"
#include "fixed12.h"
#include "main/smoothed_value.h"
#include "types.h"
#include "main/sound_requests.h"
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
#include "ov017/common.h"
#include "ov017/thunder_jugem_lightning.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov015/boss_packun.h"
#include "ov015/koopa_key_loader.h"
#include "ov042/togezo.h"
#include "registers.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"

#define THUNDER_JUGEM_HURT_FRAMES 0x20
#define THUNDER_JUGEM_FOG_PULSE_FRAMES 12
#define THUNDER_JUGEM_CHARGE_FRAMES 0x40
#define THUNDER_JUGEM_CHARGE_EMITTER_FRAMES 0x4f
#define THUNDER_JUGEM_STRIKE_EMITTER_FRAMES 15
#define THUNDER_JUGEM_CHARGE_STRIKE_START_TIMER 15
#define THUNDER_JUGEM_CHARGE_STRIKE_STOP_TIMER 14
#define THUNDER_JUGEM_CHARGE_RELEASE_TIMER 1
#define THUNDER_JUGEM_DEFEAT_FRAMES 0x60
#define THUNDER_JUGEM_DEFEAT_FOG_START_TIMER 0x51
#define THUNDER_JUGEM_DEFEAT_EMITTER_START_TIMER 0x50

#define THUNDER_JUGEM_DEFEAT_STEP_FALL 0
#define THUNDER_JUGEM_DEFEAT_STEP_BOUNCE 1
#define THUNDER_JUGEM_DEFEAT_STEP_COUNT_DOWN 2

enum {
    HANDLER_ADVANCE_SPIN_TO_HOME_HEIGHT,
    HANDLER_ADVANCE_INTRO_END,
    HANDLER_ADVANCE_CIRCLE_AND_SWOOP,
    HANDLER_ADVANCE_INTRO_GROW,
    HANDLER_ADVANCE_INTRO_LIGHTNING,
    HANDLER_ADVANCE_SQUASH,
};

template <class T> static inline BOOL IsFuncEntryEqual(T *firstEntry, T *secondEntry) {
    return firstEntry == secondEntry;
}

static inline BOOL func_ov017_021325a4_inline(s32 first, s32 second) {
    return first == second;
}

const s32 gThrowEndTargetVelocityX[2] = {0x3000, -0x3000};
ThunderJugemFn gThunderJugemDefaultFuncEntry = &ThunderJugem::AdvanceUntilFlag;
const s32 gSwoopKind0TargetVelocityX[2] = {0x3000, -0x3000};
ThunderJugemFn gIntroGrowFuncEntry = ThunderJugem::HandlerFor(HANDLER_ADVANCE_INTRO_GROW);
ThunderJugemFn gIntroLightningFuncEntry = ThunderJugem::HandlerFor(HANDLER_ADVANCE_INTRO_LIGHTNING);
ProcessKindRecord gThunderJugemRecord = {{CreateThunderJugem, 0x81, 0x93}, LoadThunderJugemFiles};
const s32 gTargetVelocityXByFacing[2] = {0x400, -0x400};
const s32 gKnockBackVelocityXBySignBit[2] = {0x2000, -0x2000};
const s32 gCircleCenterOffsetXBySide[2] = {0x10000, -0x10000};
const s32 gOutsideViewBoxHalfWidthByIndex[3] = {8, 0x20, 0x10};
ThunderJugemFn gIntroEndFuncEntry = ThunderJugem::HandlerFor(HANDLER_ADVANCE_INTRO_END);
const s32 gTargetVelocityXByRightOfCenter[2] = {0x2800, -0x2800};
ThunderJugemFn gCircleAndSwoopFuncEntry = ThunderJugem::HandlerFor(HANDLER_ADVANCE_CIRCLE_AND_SWOOP);
ThunderJugemFn gFlipFacingFuncEntry = &ThunderJugem::AdvanceFlipFacing;
ThunderJugemFn gFlyThenThrowFuncEntry = &ThunderJugem::AdvanceFlyThenThrow;
const s32 gDefeatVelocityXByIndex[2] = {0x2000, -0x2000};
const s32 gSpinTargetVelocityXByFacing[2] = {0x1800, -0x1800};
ThunderJugemFn gCreateAndThrowFuncEntry = &ThunderJugem::AdvanceCreateAndThrow;
ThunderJugemFn gFlyAndCreateLightningFuncEntry = &ThunderJugem::AdvanceFlyAndCreateLightning;
ThunderJugemFn gHurtAfterStompFuncEntry = &ThunderJugem::AdvanceHurtAfterStomp;
ThunderJugemFn gKnockBackSpinFuncEntry = &ThunderJugem::AdvanceKnockBackSpin;
ThunderJugemFn gSquashFuncEntry = ThunderJugem::HandlerFor(HANDLER_ADVANCE_SQUASH);
const ColliderParams gThunderJugemColliderParams = {0, 0x6000, 0xe000, 0xa000, 4,
                                                    0, 0x93,   0xfffe, 0,      ResolveEnemyOrPlayerContact};
const s32 gScoreIndexByDamageLevel[3] = {4, 5, 6};
const s32 gOwnVelocityXByFlippedSignBit[2] = {0x5000, -0x5000};
const s16 gAngleYBySide[2] = {0x4000, -0x4000};
const u8 gAttackKindByTableIndex[12] = {0, 0, 2, 0, 0, 1, 0, 1, 0, 2, 0, 1};
const s32 gEmitterOffsetXBySignBit[2] = {0xe000, -0xe000};
const s32 gSwoopKind1TargetVelocityX[2] = {0x2800, -0x2800};
const TileBoundsRecord gThunderJugemTopBounds = {1, -0xe000, 0xe000, {-0x8000}};
inline ThunderJugemFn ThunderJugem::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_SQUASH                ? &ThunderJugem::AdvanceSquash
           : use == HANDLER_ADVANCE_INTRO_LIGHTNING     ? &ThunderJugem::AdvanceIntroLightning
           : use == HANDLER_ADVANCE_INTRO_GROW          ? &ThunderJugem::AdvanceIntroGrow
           : use == HANDLER_ADVANCE_CIRCLE_AND_SWOOP    ? &ThunderJugem::AdvanceCircleAndSwoop
           : use == HANDLER_ADVANCE_SPIN_TO_HOME_HEIGHT ? &ThunderJugem::AdvanceSpinToHomeHeight
                                                        : &ThunderJugem::AdvanceIntroEnd;
}
const s32 gOutsideViewVelocityXBySide[2] = {0x4800, -0x4800};
const TileBoundsRecord gThunderJugemSideBounds = {1, 0x8000, 0, {0x10000}};
const u8 gDefeatBounceVolumeByCount[4] = {0x7f, 0x46, 0x28, 0};
ThunderJugemFn gSpinToHomeHeightFuncEntry = ThunderJugem::HandlerFor(HANDLER_ADVANCE_SPIN_TO_HOME_HEIGHT);
const s32 gSwoopKind2TargetVelocityX[2] = {0x3c00, -0x3c00};
ThunderJugemFn gDefeatFuncEntry = &ThunderJugem::AdvanceDefeat;
Process *CreateThunderJugem(void) {
    return new ThunderJugem();
}

BOOL LoadThunderJugemFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_THUNDER_JUGEM_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_THUNDER_JUGEM_NSBCA, 0);
    LoadTogezoPaipoAndShellFiles();
    LoadKoopaKeyNsbmd();
    return TRUE;
}

BOOL ThunderJugem::SetCurrentFunc(ThunderJugemFn *newFuncEntry) {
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

void ThunderJugem::SetCurrentFuncOnly(ThunderJugemFn *newFuncEntry) {
    mCurrentFuncEntry = newFuncEntry;
}

void ThunderJugem::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gThunderJugemDefaultFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void ThunderJugem::UpdateFlash() {
    if (mFlashIntervalTimer != 0) {
        return;
    }
    if (mFlashRemaining <= 1) {
        return;
    }
    mFlashToggle = (mFlashToggle + 1) & 1;
    if (mFlashToggle == 0) {
        mIsFogEnabled = 1;
    } else {
        mIsFogEnabled = 0;
    }
    mFlashIntervalTimer = 8;
}

BOOL ThunderJugem::StartHurtOrDefeat() {
    BOOL isDefeated = FALSE;
    if (mDamage < 150) {
        mFlashRemaining = 0x40;
    } else {
        SetCurrentFunc(&gDefeatFuncEntry);
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, mOwnerSlot);
        mFlashRemaining = 16;
        isDefeated = TRUE;
    }
    mIsFogEnabled = 1;
    mFlashToggle = 0;
    mFlashIntervalTimer = 0;
    mCollider.RemoveFromColliderList();
    return isDefeated;
}

void ThunderJugem::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {}

void ThunderJugem::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    s8 power = reactiveObject->mPower;
    if (func_ov017_021325a4_inline(power, 3)) {
        mStomperSlot = reactiveObject->mOwnerSlot;
        mOwnerSlot = reactiveObject->mOwnerSlot;
        RequestStomp(reactiveObject);
        if (ResolveStompContact(collider, 0x480, 1, 1) != 0) {
            mGiantContactResult = THUNDER_JUGEM_GIANT_CONTACT_SQUASH;
        } else {
            mGiantContactResult = THUNDER_JUGEM_GIANT_CONTACT_KNOCK_BACK;
        }
        return;
    }
    s32 isGroundPoundDive = 0;
    if (func_ov017_021325a4_inline(power, 4)) {
        if ((reactiveObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
            isGroundPoundDive = 1;
        }
    }
    s32 stompResult = ResolveStompContact(collider, 0x480, 1, 1);
    if (stompResult != 0) {
        if (stompResult == 2) {
            return;
        }
        if (isGroundPoundDive != 0) {
            Vector *objectPosPtr = &reactiveObject->mPos;
            Vector objectPos;
            objectPos.x = objectPosPtr->x;
            objectPos.y = objectPosPtr->y;
            objectPos.z = objectPosPtr->z;
            CreateEmitterAt(0xe2, &Vector(objectPos.x, objectPos.y, objectPos.z + 0x40000));
        }
        RequestStomp(reactiveObject);
        mStomperSlot = reactiveObject->mOwnerSlot;
        return;
    }
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        if (mKnockBackTimer != 0) {
            return;
        }
        s32 signBit = GetNearestHorizontalSignBit(this, &mPos);
        PlaneVector knockBackVector;
        knockBackVector.mX = gKnockBackVelocityXBySignBit[signBit];
        knockBackVector.mY = 0x2000;
        reactiveObject->KnockBackOrNudgeLight(&knockBackVector);
        mKnockBackTimer = 10;
        return;
    }
    if (reactiveObject->TryTakeDamage(this, 0, 0x4000, 0) == 0) {
        return;
    }
    s32 isRightOfOther = IsRightOfOther(reactiveObject);
    mReflectTimer = 2;
    mDrawAngleY = gAngleYBySide[isRightOfOther];
}

void ThunderJugem::ReactToStomp() {
    if (IsFuncEntryEqual(mCurrentFuncEntry, &gHurtAfterStompFuncEntry)) {
        return;
    }
    if (IsFuncEntryEqual(mCurrentFuncEntry, &gSpinToHomeHeightFuncEntry)) {
        return;
    }
    SlotPlayer *objectBySlot = GetObjectBySlot(mStomperSlot);
    if (mGiantContactResult == THUNDER_JUGEM_GIANT_CONTACT_SQUASH) {
        mGiantContactResult = THUNDER_JUGEM_GIANT_CONTACT_NONE;
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, mOwnerSlot);
        AddGaugeValueClamped(mOwnerSlot, 10);
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        SetCurrentFunc(&gSquashFuncEntry);
        return;
    } else if (mGiantContactResult == THUNDER_JUGEM_GIANT_CONTACT_KNOCK_BACK) {
        mGiantContactResult = THUNDER_JUGEM_GIANT_CONTACT_NONE;
        mSavedFuncEntry = mCurrentFuncEntry;
        SetCurrentFunc(&gKnockBackSpinFuncEntry);
        s32 signBit = GetNearestHorizontalSignBit(this, &mPos);
        Vector emitterPos;
        s32 ownX = mPos.x;
        s32 ownY = mPos.y;
        emitterPos.x = ownX + gEmitterOffsetXBySignBit[signBit];
        emitterPos.y = ownY;
        emitterPos.z = 0x200000;
        CreateSecondEmitterAt(8, emitterPos);
        CreateSecondEmitterAt(9, emitterPos);
        CreateSecondEmitterAt(10, emitterPos);
        PlaneVector knockBackVector;
        knockBackVector.mX = gKnockBackVelocityXBySignBit[signBit];
        knockBackVector.mY = 0x2000;
        GetObjectBySlot(gCurrentSlot)->KnockBackOrNudgeLight(&knockBackVector);
        mVelocity.x = gOwnVelocityXByFlippedSignBit[signBit ^ 1];
        return;
    }
    objectBySlot->TryJumpWithSpeed(objectBySlot->mPowerRecord->mJumpSpeed + 0x580, 0, 1, 1, 0);
    Vector *slotObjectPosPtr = &objectBySlot->mPos;
    Vector slotObjectPos;
    slotObjectPos.x = slotObjectPosPtr->x;
    slotObjectPos.y = slotObjectPosPtr->y;
    slotObjectPos.z = slotObjectPosPtr->z;
    s32 y = objectBySlot->mMoveSpeed;
    s32 x = mPos.x;
    s32 newMoveSpeed = y >> 2;
    s32 absSpeed;
    if (newMoveSpeed < 0) {
        absSpeed = -newMoveSpeed;
    } else {
        absSpeed = newMoveSpeed;
    }
    if (absSpeed < 0x1000) {
        s32 horizontalDistance = slotObjectPos.x - x;
        s32 wrapMask = gWrapMask;
        s32 halfWrap = wrapMask + 1 >> 1;
        if (horizontalDistance < 0) {
            horizontalDistance = -horizontalDistance;
        }
        if (horizontalDistance > halfWrap) {
            if (x < halfWrap) {
                x += wrapMask + 0x1000;
            } else if (slotObjectPos.x < halfWrap) {
                slotObjectPos.x = slotObjectPos.x + (wrapMask + 0x1000);
            }
        }
        if (slotObjectPos.x < x) {
            newMoveSpeed = -0x1000;
        } else {
            newMoveSpeed = 0x1000;
        }
    }
    objectBySlot->mMoveSpeed = newMoveSpeed;
    objectBySlot->mVelocity.x = newMoveSpeed;
    s32 damageLevel = GetDamageLevel();
    mSavedFuncEntry = mCurrentFuncEntry;
    SetCurrentFunc(&gHurtAfterStompFuncEntry);
    if (mGroundPoundCount != 0) {
        mDamage = 150;
    } else {
        mDamage += 0x32;
    }
    mAttackTableIndex = 0;
    if (StartHurtOrDefeat() == 0) {
        AddScoreAtOffsetUnlessTwoSlots(gScoreIndexByDamageLevel[damageLevel], 0, 0x18000, mOwnerSlot);
    }
    mHurtTimer = THUNDER_JUGEM_HURT_FRAMES;
    mStompCount++;
}

void ThunderJugem::ReactToRecordedContact() {}

void ThunderJugem::ReactToGiantContact() {}

void ThunderJugem::ReactToGroundPoundDive() {
    if (IsFuncEntryEqual(mCurrentFuncEntry, &gHurtAfterStompFuncEntry)) {
        return;
    }
    if (IsFuncEntryEqual(mCurrentFuncEntry, &gSpinToHomeHeightFuncEntry)) {
        return;
    }
    SlotPlayer *objectBySlot = GetObjectBySlot(gCurrentSlot);
    Vector *slotObjectPosPtr = &objectBySlot->mPos;
    Vector slotObjectPos;
    slotObjectPos.x = slotObjectPosPtr->x;
    slotObjectPos.y = slotObjectPosPtr->y;
    slotObjectPos.z = slotObjectPosPtr->z;
    s8 power = objectBySlot->mPower;
    if (func_ov017_021325a4_inline(power, 3)) {
        StartSoundId(SE_PLY_HIP_ATTACK, &slotObjectPos);
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        AddGaugeValueClamped(mOwnerSlot, 10);
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, mOwnerSlot);
        SetCurrentFunc(&gSquashFuncEntry);
        return;
    }
    if (func_ov017_021325a4_inline(power, 4) || func_ov017_021325a4_inline(power, 0)) {
        {
            Vector emitterPos;
            emitterPos.x = slotObjectPos.x;
            emitterPos.y = slotObjectPos.y;
            emitterPos.z = slotObjectPos.z + 0x40000;
            CreateEmitterAt(0xe2, &emitterPos);
        }
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
    } else {
        {
            Vector emitterPos;
            emitterPos.x = slotObjectPos.x;
            emitterPos.y = slotObjectPos.y;
            emitterPos.z = slotObjectPos.z + 0x40000;
            CreateEmitterAt(0xe1, &emitterPos);
        }
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
    }
    if (mStompCount != 0) {
        mDamage = 150;
    } else {
        mDamage += 75;
    }
    mAttackTableIndex = 0;
    if (mDamage >= 150) {
        SetCurrentFunc(&gDefeatFuncEntry);
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, mOwnerSlot);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 16;
        mCollider.RemoveFromColliderList();
    } else {
        mSavedFuncEntry = mCurrentFuncEntry;
        SetCurrentFunc(&gSpinToHomeHeightFuncEntry);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x40;
        mCollider.RemoveFromColliderList();
        AddScoreAtOffsetUnlessTwoSlots(5, 0, 0x18000, mOwnerSlot);
    }
    mGroundPoundCount++;
}

void ThunderJugem::ReactToProjectile() {
    if (mFlashRemaining != 0) {
        return;
    }
    mUnk_530 = mModel.mAnimationIndex;
    mUnk_572 = 1;
    mModel.StartAnimation(2, 0x40000000, 0x800, 0);
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    mDamage += 10;
    if (StartHurtOrDefeat() != 0) {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
    }
    mFlashRemaining = 5;
    mFlashToggle = 1;
}

void ThunderJugem::ReactToMovingPlayer() {}

void ThunderJugem::ReactToPlayerAttack() {}

void ThunderJugem::ReactToEnemyContact() {}

void ThunderJugem::ReactToBlueShellSlide() {
    mSavedFuncEntry = mCurrentFuncEntry;
    SetCurrentFunc(&gKnockBackSpinFuncEntry);
    PlaneVector knockBackVector;
    s32 signBit = GetNearestHorizontalSignBit(this, &mPos);
    knockBackVector.mX = gKnockBackVelocityXBySignBit[signBit];
    knockBackVector.mY = 0x2000;
    GetObjectBySlot(gCurrentSlot)->KnockBackOrNudgeLight(&knockBackVector);
    mVelocity.x = gOwnVelocityXByFlippedSignBit[signBit ^ 1];
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    s32 damageLevel = GetDamageLevel();
    mDamage += 0x32;
    if (StartHurtOrDefeat() == 0) {
        AddScoreAtOffsetUnlessTwoSlots(gScoreIndexByDamageLevel[damageLevel], 0, 0x18000, mOwnerSlot);
    } else {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
    }
}

BOOL ThunderJugem::GetDamageLevel() {
    u16 damage = mDamage;
    BOOL damageLevel = FALSE;
    if (damage >= 100) {
        damageLevel = 2;
    } else if (damage >= 50) {
        damageLevel = 1;
    }
    return damageLevel;
}

void ThunderJugem::AdvanceFogTable() {
    u32 fogByte;
    u32 packedFogEntry;
    switch (mFogState) {
        case THUNDER_JUGEM_FOG_STATE_START_FOG:
            mFogDirection = THUNDER_JUGEM_FOG_PULSE_RAISE;
            mUnk_5ab = 0;
            G3X_SetFog(1, 0, 2, 0x1800);
            mFogTableByte = 0x80;
            fogByte = mFogTableByte;
            packedFogEntry = (fogByte << 24) | (fogByte << 16) | (fogByte << 8) | fogByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = packedFogEntry;
            }
            G3X_SetFogTable(mFogTable);
            reg_G3X_FOG_COLOR = 0x1f7fff;
            mFogState = THUNDER_JUGEM_FOG_STATE_PULSE_START;
            mFogPulseCount = 0;
            mIsFogEnabled = 1;
            break;
        case THUNDER_JUGEM_FOG_STATE_PULSE_START:
            mUnk_5ab = 1;
            mFogPulseTimer = THUNDER_JUGEM_FOG_PULSE_FRAMES;
            mFogState = THUNDER_JUGEM_FOG_STATE_PULSE;
            mUnk_5a9 = 0;
            SetSecondManagerPolygonAttrBits(0x8000);
            break;
        case THUNDER_JUGEM_FOG_STATE_PULSE:
            if (mFogDirection == THUNDER_JUGEM_FOG_PULSE_RAISE) {
                mFogTableByte += 0x20;
                mFogPulseTimer--;
                if (mFogPulseTimer == 0) {
                    mFogPulseTimer = THUNDER_JUGEM_FOG_PULSE_FRAMES;
                    mFogDirection = THUNDER_JUGEM_FOG_PULSE_LOWER;
                }
            } else if (mFogDirection == THUNDER_JUGEM_FOG_PULSE_LOWER) {
                mFogTableByte -= 0x20;
                mFogPulseTimer--;
                if (mFogPulseTimer == 0) {
                    mFogPulseTimer = THUNDER_JUGEM_FOG_PULSE_FRAMES;
                    mFogDirection = THUNDER_JUGEM_FOG_PULSE_RAISE;
                    mFogPulseCount++;
                    if (mFogPulseCount == 2) {
                        mFogState = THUNDER_JUGEM_FOG_STATE_RAMP;
                    }
                }
            }
            fogByte = mFogTableByte;
            packedFogEntry = (fogByte << 24) | (fogByte << 16) | (fogByte << 8) | fogByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = packedFogEntry;
            }
            G3X_SetFogTable(mFogTable);
            break;
        case THUNDER_JUGEM_FOG_STATE_RAMP:
            if (mFogTableByte < 0xff) {
                if (mFogTableByte >= 0xf8) {
                    mFogTableByte = 0xff;
                } else {
                    mFogTableByte += 8;
                }
            } else {
                mFogPulseTimer = 20;
                mFogState = THUNDER_JUGEM_FOG_STATE_HOLD_AFTER_RAMP;
            }
            fogByte = mFogTableByte;
            packedFogEntry = (fogByte << 24) | (fogByte << 16) | (fogByte << 8) | fogByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = packedFogEntry;
            }
            G3X_SetFogTable(mFogTable);
            break;
        case THUNDER_JUGEM_FOG_STATE_HOLD_AFTER_RAMP:
            if (mUnk_5a9 >= 0x50) {
                mFogState = THUNDER_JUGEM_FOG_STATE_DONE;
            }
            break;
    }
}

BOOL ThunderJugem::IsOutsideViewBox(s32 halfWidthIndex) {
    BoundsRect boundsRect;
    boundsRect.mOffsetX = 0;
    boundsRect.mOffsetY = mBoundsOffset.mY << 12;
    boundsRect.mHalfWidth = gOutsideViewBoxHalfWidthByIndex[halfWidthIndex] << 11;
    boundsRect.mHalfHeight = mViewBoundsSize.mY << 11;
    if (IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot)) {
        return TRUE;
    }
    return FALSE;
}

void ThunderJugem::KeepFlightEmitter() {
    mFlightEmitterEntry = KeepOrCreateSecondEmitterEntry(mFlightEmitterEntry, 15, mPos, NULL, NULL, NULL, NULL);
}

void ThunderJugem::KeepChargeEmitters() {
    mFirstChargeEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mFirstChargeEmitterEntry, 11, mPos, NULL, NULL, NULL, NULL);
    mSecondChargeEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mSecondChargeEmitterEntry, 12, mPos, NULL, NULL, NULL, NULL);
}

void ThunderJugem::StopChargeEmitters() {
    TryStopEmitInSecondManager(mFirstChargeEmitterEntry);
    TryStopEmitInSecondManager(mSecondChargeEmitterEntry);
}

void ThunderJugem::KeepStrikeEmitters() {
    mFirstStrikeEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mFirstStrikeEmitterEntry, 13, mPos, NULL, NULL, NULL, NULL);
    mSecondStrikeEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mSecondStrikeEmitterEntry, 14, mPos, NULL, NULL, NULL, NULL);
}

void ThunderJugem::StopStrikeEmitters() {
    TryStopEmitInSecondManager(mFirstStrikeEmitterEntry);
    TryStopEmitInSecondManager(mSecondStrikeEmitterEntry);
}

void ThunderJugem::StartNextAttack() {
    BOOL damageLevel = GetDamageLevel();
    mAttackTableIndex = (mAttackTableIndex + 1) & 3;
    if (damageLevel == 0) {
        if (mAttackTableIndex >= 3) {
            mAttackTableIndex = 0;
        }
    }
    u8 attackKind = gAttackKindByTableIndex[mAttackTableIndex + damageLevel * 4];
    if (attackKind == 0) {
        SetCurrentFunc(&gFlipFacingFuncEntry);
    } else if (attackKind == 1) {
        mThrowCount = 0;
        SetCurrentFunc(&gFlyThenThrowFuncEntry);
    } else {
        mThrowCount = 0;
        mLightningCount = 0;
        SetCurrentFunc(&gFlyAndCreateLightningFuncEntry);
    }
}

BOOL ThunderJugem::IsRightOfBoundsCenter(s32 pointX, s32 slotIndex) {
    s32 viewCenterX;
    s32 viewLeft = gViewLeft[slotIndex];
    viewCenterX = gViewWidth[slotIndex];
    viewCenterX = viewLeft + (viewCenterX >> 1);
    u32 wrapMask = gWrapMask;
    s32 horizontalDistance = viewCenterX - pointX;
    s32 halfWrap = (s32) (wrapMask + 1) >> 1;
    if (horizontalDistance < 0) {
        horizontalDistance = -horizontalDistance;
    }
    if (horizontalDistance > halfWrap) {
        viewCenterX = gViewWidth[slotIndex];
        viewCenterX = viewLeft + (viewCenterX >> 1);
        if (pointX < halfWrap) {
            pointX += wrapMask + 0x1000;
        } else if (viewCenterX < halfWrap) {
            viewCenterX = viewCenterX + (wrapMask + 0x1000);
            viewCenterX = (u32) viewCenterX;
        }
    }
    return pointX > viewCenterX;
}

s32 ThunderJugem::AddSlotOffsetAndWrap(s32 pointX, s32 slotIndex) {
    pointX += ((Vector *) &gSlotViewVelocity[slotIndex])->x;
    return pointX & gWrapMask;
}

void ThunderJugem::AdvanceSidewaysFlight(s32 flightMode) {
    s32 x;
    s32 y;
    u8 isOutsideView = 0;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&x, &y);
    s8 ownerSlot = nearestSlotObject->mOwnerSlot;
    if (flightMode == 2) {
        if (IsOutsideViewBox(1) != 0) {
            isOutsideView++;
        }
    }
    if (isOutsideView != 0) {
        s32 isRightOfCenter = IsRightOfBoundsCenter(mPos.x, ownerSlot);
        s32 savedVelocityX = mVelocity.x;
        mVelocity.x = gOutsideViewVelocityXBySide[isRightOfCenter];
        AdvancePosByVelocity();
        mVelocity.x = savedVelocityX;
    } else {
        ApproachTargetVelocityX();
        AdvancePosByVelocity();
    }
    if (flightMode == 2) {
        mPos.x &= gWrapMask;
    } else {
        mPos.x = AddSlotOffsetAndWrap(mPos.x, ownerSlot);
    }
    if (mVelocity.x == mTargetVelocity.x) {
        if (flightMode == 0 || flightMode == 2) {
            mTargetVelocity.x = gTargetVelocityXByRightOfCenter[IsRightOfBoundsCenter(mPos.x, ownerSlot)];
        } else {
            mFacing ^= 1;
            mTargetVelocity.x = gTargetVelocityXByFacing[mFacing];
        }
    }
    if (flightMode == 2 && mAtBoundsEdge == 0) {
        s32 viewLeft = gViewLeft[ownerSlot];
        s32 viewRight = viewLeft + gViewWidth[ownerSlot];
        s32 ownX = mPos.x;
        if (ownX - 0x8000 <= viewLeft) {
            mPos.x = viewLeft + 0x8000;
        } else if (ownX + 0x8000 >= viewRight) {
            mPos.x = viewRight - 0x8000;
        }
    }
    if (y > 0) {
        y = -y;
    }
    ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, ComputeAngleFromComponents(x, -y), 0x10, 0x200);
    KeepFlightEmitter();
}

void ThunderJugem::AdvanceSwoop() {
    s32 horizontalDelta;
    s32 verticalDelta;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    s8 ownerSlot = nearestSlotObject->mOwnerSlot;
    if (mSwoopKind == 0) {
        if (mVelocity.y > 0) {
            mSwoopSpeedPerCall = 0xc0;
            mSpeedPerCall = mSwoopSpeedPerCall;
        }
    } else if (mSwoopKind == 2) {
        if (mVelocity.y > 0) {
            mSwoopSpeedPerCall = 0xc0;
            mSpeedPerCall = mSwoopSpeedPerCall;
        }
    }
    mVelocity.y += 0x100;
    if (mVelocity.y >= 0x2000) {
        mVelocity.y = 0x2000;
    }
    ApproachTargetVelocityX();
    AdvancePosByVelocity();
    if (mVelocity.x == mTargetVelocity.x) {
        s32 isRightOfCenter = IsRightOfBoundsCenter(mPos.x, ownerSlot);
        if (mSwoopKind == 0) {
            mTargetVelocity.x = gSwoopKind0TargetVelocityX[isRightOfCenter];
        } else if (mSwoopKind == 1) {
            mTargetVelocity.x = gSwoopKind1TargetVelocityX[isRightOfCenter];
        } else if (mSwoopKind == 2) {
            mTargetVelocity.x = gSwoopKind2TargetVelocityX[isRightOfCenter];
        }
    }
    if (verticalDelta > 0) {
        verticalDelta = -verticalDelta;
    }
    ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY, ComputeAngleFromComponents(horizontalDelta, -verticalDelta),
                                      0x10, 0x200);
    KeepFlightEmitter();
}

void ThunderJugem::AdvanceCirclePosition() {
    s32 horizontalDelta;
    s32 verticalDelta;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    mCircleCenter.x = AddSlotOffsetAndWrap(mCircleCenter.x, nearestSlotObject->mOwnerSlot);
    if (mFacing == FACING_RIGHT) {
        mCircleAngle -= 0x800;
    } else {
        mCircleAngle += 0x800;
    }
    mAngleProgress += 0x800;
    s32 i = ((u16) mCircleAngle) >> 4;
    mPos.x = mCircleCenter.x + MUL_FIXED12_ROUNDED(FX_SinCosTable_[i * 2 + 1], 0x10000);
    mPos.y = mCircleCenter.y + MUL_FIXED12_ROUNDED(FX_SinCosTable_[i * 2], 0x10000);
}

BOOL ThunderJugem::AdvanceUntilFlag() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
    } else if (step != -1) {
        if ((gFlags & ((u64) 1 << (mFirstFlagHandle - 1))) != 0) {
            mCollider.AddToColliderList();
            mSlotIndex = 0;
            mVisible = 1;
            mPos.x = gViewLeft[mSlotIndex] + gViewWidth[mSlotIndex] - 0x40000;
            SetCurrentFunc(&gIntroGrowFuncEntry);
            mUnk_534 |= 0x80000001;
            gViewScrollMode = 1;
        }
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceIntroGrow() {
    s32 horizontalDelta;
    s32 verticalDelta;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    s8 step = mCurrentFuncStep;
    s8 ownerSlot = nearestSlotObject->mOwnerSlot;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(8, 0, 0x800, 0);
        mScale.x = 0;
        mScale.y = 0;
        mScale.z = 0;
        mAngleProgress = 0;
        mIntroSwayAmplitude = 0x20000;
        mPos.x = gViewLeft[ownerSlot] + gViewWidth[ownerSlot] - 0x40000;
        mIntroSwayCenter = mPos.x;
        StartSoundId(SE_EMY_ELCJ_APP, &mPos);
        mAimPosShared = 1;
    } else if (step != -1) {
        mAngleProgress += 0x400;
        mIntroSwayAmplitude -= 0x303;
        if (mIntroSwayAmplitude <= 0) {
            mIntroSwayAmplitude = 0;
        }
        mPos.x = mIntroSwayCenter +
                 MUL_FIXED12_ROUNDED(mIntroSwayAmplitude, FX_CosIdx((u16) mAngleProgress));
        s32 newScale = mScale.x + 24;
        if (newScale >= 0x1000) {
            newScale = 0x1000;
        }
        mScale.x = newScale;
        mScale.y = newScale;
        mScale.z = newScale;
        if (verticalDelta > 0) {
            verticalDelta = -verticalDelta;
        }
        ApproachTargetAngleByDivisorNoMin(&mRotation.mAngleY,
                                          ComputeAngleFromComponents(horizontalDelta, -verticalDelta), 0x10, 0x200);
        if (newScale == 0x1000 && mIntroSwayAmplitude == 0) {
            StartSeqRememberingId(BGM_BOSS);
            SetCurrentFunc(&gIntroLightningFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceIntroLightning() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mChargeTimer = THUNDER_JUGEM_CHARGE_FRAMES;
        mChargeEmitterTimer = THUNDER_JUGEM_CHARGE_EMITTER_FRAMES;
        mStrikeEmitterTimer = 0;
        mModel.StartAnimation(4, 0x40000000, 0x800, 0);
        KeepChargeEmitters();
        StartSoundId(SE_EMY_ELCJ_CHARGE, &mPos);
    } else if (step != -1) {
        if (mChargeTimer != 0) {
            mChargeTimer--;
        }
        if (mChargeEmitterTimer != 0) {
            mChargeEmitterTimer--;
        }
        if (mStrikeEmitterTimer != 0) {
            mStrikeEmitterTimer--;
        }
        if (mChargeEmitterTimer != 0) {
            KeepChargeEmitters();
        }
        if (mChargeTimer == THUNDER_JUGEM_CHARGE_STRIKE_START_TIMER) {
            mStrikeEmitterTimer = THUNDER_JUGEM_STRIKE_EMITTER_FRAMES;
        }
        if (mChargeTimer == THUNDER_JUGEM_CHARGE_STRIKE_STOP_TIMER) {
            StopStrikeEmitters();
        }
        if (mStrikeEmitterTimer != 0) {
            KeepStrikeEmitters();
        }
        if (mChargeTimer == THUNDER_JUGEM_CHARGE_RELEASE_TIMER) {
            mModel.StartAnimation(5, 0x40000000, 0x800, 0);
            StopChargeEmitters();
            Vector lightningPosition(mPos);
            ThunderJugemLightning *thunderJugemLightningObject = CreateThunderJugemLightningObject(&lightningPosition);
            if (thunderJugemLightningObject != NULL) {
                thunderJugemLightningObject->SetOwner(this);
                StartSoundId(SE_AMB_THUNDER, &mPos);
                SetSurpriseRequested(1);
            }
            mFirstTimer = 0x20;
            mSecondTimer = 0x40;
            mLightningCount++;
        }
        if (mModel.mAnimationIndex == 5 && mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            mModel.StartAnimation(8, 0, 0x800, 0);
            SetCurrentFunc(&gIntroEndFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceIntroEnd() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mFirstTimer = 0x20;
        mFacing = FACING_RIGHT;
        mVelocity.x = 0;
        mTargetVelocity.x = gTargetVelocityXByFacing[mFacing];
        mSpeedPerCall = 0x80;
    } else if (step != -1) {
        AdvanceSidewaysFlight(1);
        if (mFirstTimer == 0) {
            StartDefaultActionWithGroundMove(GetObjectBySlot(mSlotIndex));
            gCourseGateFlags &= ~1;
            gTimeRemainingGateFlags &= ~0x10;
            SetCurrentFunc(&gCircleAndSwoopFuncEntry);
            mEdgeZoomActive = 1;
            mUnk_534 &= ~1;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void ThunderJugem::StartSwoop() {
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    s32 ownerSlot = (s64) nearestSlotObject->mOwnerSlot;
    Vector *nearestPosPtr = &nearestSlotObject->mPos;
    Vector nearestPos;
    nearestPos.x = nearestPosPtr->x;
    nearestPos.y = nearestPosPtr->y;
    nearestPos.z = nearestPosPtr->z;
    s32 isRightOfCenter = IsRightOfBoundsCenter(mPos.x, ownerSlot);
    s32 isNearestRightOfCenter = IsRightOfBoundsCenter(nearestPos.x, ownerSlot);
    s32 distanceFromViewLeft = nearestPos.x - gViewLeft[ownerSlot];
    if (distanceFromViewLeft <= 0x30000) {
        if (isRightOfCenter != 0) {
            mSwoopKind = 2;
        } else {
            mSwoopKind = 1;
        }
    } else if (distanceFromViewLeft >= 0xc0000) {
        if (isRightOfCenter == 0) {
            mSwoopKind = 2;
        } else {
            mSwoopKind = 1;
        }
    } else if ((isRightOfCenter ^ isNearestRightOfCenter) == 0) {
        mSwoopKind = 1;
    }
    if (mSwoopKind == 0) {
        mSwoopSpeedPerCall = 0x100;
        mTargetVelocity.x = gSwoopKind0TargetVelocityX[isRightOfCenter];
    }
    if (mSwoopKind == 1) {
        mSwoopSpeedPerCall = 0xa0;
        mTargetVelocity.x = gSwoopKind1TargetVelocityX[isRightOfCenter];
    }
    if (mSwoopKind == 2) {
        mSwoopSpeedPerCall = 0x100;
        mTargetVelocity.x = gSwoopKind2TargetVelocityX[isRightOfCenter];
    }
    mVelocity.x = 0;
    mVelocity.y = -0x3800;
    mSpeedPerCall = mSwoopSpeedPerCall;
    mModel.StartAnimation(0, 0, 0x800, 0);
}

BOOL ThunderJugem::AdvanceCircleAndSwoop() {
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(NULL, NULL);
    s8 step = mCurrentFuncStep;
    s8 ownerSlot = nearestSlotObject->mOwnerSlot;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        s32 isRightOfCenter = IsRightOfBoundsCenter(mPos.x, ownerSlot);
        mCircleCenter.x = mPos.x;
        mCircleCenter.y = mPos.y;
        mCircleCenter.z = mPos.z;
        mCircleCenter.x += gCircleCenterOffsetXBySide[isRightOfCenter];
        mSwoopStarted = 0;
        mAngleProgress = 0;
        mSwoopKind = 0;
        if (isRightOfCenter == 0) {
            mCircleAngle = -0x8000;
        } else {
            mCircleAngle = 0;
        }
        mFacing = isRightOfCenter;
        StartSoundId(SE_EMY_ELCJ_PRE_DIVE, &mPos);
    } else if (step != -1) {
        if (mSwoopStarted == 0) {
            AdvanceCirclePosition();
            if (mAngleProgress >= 0x10000) {
                mCircleCenter.x -= gCircleCenterOffsetXBySide[mFacing];
                mPos.x = mCircleCenter.x;
                mPos.y = mCircleCenter.y;
                mPos.z = mCircleCenter.z;
                mSwoopStarted++;
                StartSwoop();
            }
        } else {
            AdvanceSwoop();
            StartSoundIdUnlessRunning(SE_EMY_ELCJ_DIVE, &mPos);
            if (mPos.y >= mHomeHeight) {
                mPos.y = mHomeHeight;
                StartNextAttack();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceFlipFacing() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.y = 0;
        mFirstTimer = 2;
        mFacing ^= 1;
        mTargetVelocity.x = gTargetVelocityXByFacing[mFacing];
        mSpeedPerCall = 0x80;
        mModel.StartAnimation(8, 0, 0x800, 0);
    } else if (step != -1) {
        AdvanceSidewaysFlight(1);
        if (mFirstTimer == 0) {
            SetCurrentFunc(&gCircleAndSwoopFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceFlyThenThrow() {
    s32 horizontalDelta;
    s32 verticalDelta;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTargetVelocity.x =
            gTargetVelocityXByRightOfCenter[IsRightOfBoundsCenter(mPos.x, nearestSlotObject->mOwnerSlot)];
        mVelocity.y = 0;
        mSpeedPerCall = 0x80;
        mThrowTimer = 0x20;
        mModel.StartAnimation(8, 0, 0x800, 0);
    } else if (step != -1) {
        AdvanceSidewaysFlight(0);
        if (mThrowCount < 2) {
            if (mThrowTimer != 0) {
                mThrowTimer--;
            }
            if (mThrowTimer == 0) {
                SetCurrentFunc(&gCreateAndThrowFuncEntry);
            }
        } else {
            s32 absVelocityX = mVelocity.x;
            if (absVelocityX < 0) {
                absVelocityX = -absVelocityX;
            }
            if (absVelocityX < 0x800) {
                StartNextAttack();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void ThunderJugem::SetThrownVelocity(Togezo *togezo) {
    s32 baseVelocityX = FindNearestSlotObject(NULL, NULL)->mVelocity.x;
    if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
        baseVelocityX -= 0x1000;
    } else {
        baseVelocityX += 0x1000;
    }
    s32 thrownVelocityX = baseVelocityX + mVelocity.x;
    togezo->mFacing = (thrownVelocityX & 0x80000000) >> 31;
    togezo->mVelocity.x = thrownVelocityX;
    togezo->mVelocity.y = -0x2000;
    togezo->mVelocity.z = 0;
}

BOOL ThunderJugem::AdvanceCreateAndThrow() {
    s32 horizontalDelta;
    s32 verticalDelta;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        Togezo *createdTogezo = CreateWithMaskedParam(&mPos, 0x1001);
        if (createdTogezo != NULL) {
            createdTogezo->mSecondCarrierObjectId = mId;
            createdTogezo->mIsCarried = 1;
            mCarriedObjectId = createdTogezo->mId;
        }
        mModel.StartAnimation(3, 0x40000000, 0x1000, 0);
    } else if (step == -1) {
        mModel.StartAnimation(8, 0, 0x800, 0);
    } else {
        AdvanceSidewaysFlight(0);
        if ((((u32) mModel.mFrameIndexCounter.mFramePosition << 4) >> 16) == 0x37 && mCarriedObjectId != 0) {
            Togezo *carriedTogezo = FindObjectById<Togezo>(mCarriedObjectId);
            if (carriedTogezo != NULL) {
                carriedTogezo->mIsCarried = 0;
                SetThrownVelocity(carriedTogezo);
                s32 y = mThrowNodePos.y;
                carriedTogezo->mPos.x = mThrowNodePos.x;
                carriedTogezo->mPos.y = y;
                carriedTogezo->mPos.z = 0xc0000;
                StartSoundId(SE_EMY_ELCJ_THROW, &mPos);
            }
            mCarriedObjectId = 0;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            mThrowCount++;
            SetCurrentFunc(&gFlyThenThrowFuncEntry);
            if (mThrowCount > 2) {
                mTargetVelocity.x =
                    gThrowEndTargetVelocityX[IsRightOfBoundsCenter(mPos.x, nearestSlotObject->mOwnerSlot)];
                mVelocity.y = 0;
                mSpeedPerCall = 0x100;
            }
            mThrowTimer = 10;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void ThunderJugem::CreateEmitterAtBoundsCenter() {
    s8 ownerSlot = FindNearestSlotObject(NULL, NULL)->mOwnerSlot;
    Vector emitterPos;
    s32 z = mPos.z;
    s32 x = gViewTop[ownerSlot] + (gViewHeight[ownerSlot] >> 1);
    s32 y = gViewLeft[ownerSlot] + (gViewWidth[ownerSlot] >> 1);
    emitterPos.x = y;
    emitterPos.y = -x;
    emitterPos.z = z;
    CreateSecondEmitterAt(16, emitterPos);
}

void ThunderJugem::RefreshEdgeAndClearContact() {
    s8 ownerSlot = FindNearestSlotObject(NULL, NULL)->mOwnerSlot;
    mAtBoundsEdge = 0;
    mLightningContact = 0;
    s32 viewLeft = gViewLeft[ownerSlot];
    s32 viewRight = viewLeft + gViewWidth[ownerSlot];
    s32 x = mPos.x;
    if (x - 0x8000 <= viewLeft) {
        mAtBoundsEdge = 1;
        return;
    }
    if (x + 0x8000 >= viewRight) {
        mAtBoundsEdge = 1;
    }
}

BOOL ThunderJugem::AdvanceFlyAndCreateLightning() {
    s32 horizontalDelta;
    s32 verticalDelta;
    SlotPlayer *nearestSlotObject = FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    s8 step = mCurrentFuncStep;
    s8 ownerSlot = nearestSlotObject->mOwnerSlot;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTargetVelocity.x = gTargetVelocityXByRightOfCenter[IsRightOfBoundsCenter(mPos.x, ownerSlot)];
        mVelocity.y = 0;
        mSpeedPerCall = 0x80;
        mFirstTimer = 0x40;
        mChargeTimer = 0;
        RefreshEdgeAndClearContact();
        mModel.StartAnimation(8, 0, 0x800, 0);
    } else if (step == -1) {
        mVisible = 1;
    } else {
        if (mLightningContact == 0) {
            if (mAtBoundsEdge != 0) {
                s32 viewLeft = gViewLeft[ownerSlot];
                s32 viewWidth = gViewWidth[ownerSlot];
                s32 x = mPos.x;
                s32 viewRight = viewLeft + viewWidth;
                if (x - 0x8000 > viewLeft && x + 0x8000 < viewRight) {
                    mAtBoundsEdge = 0;
                }
            }
            if (mAtBoundsEdge != 0) {
                AdvanceSidewaysFlight(0);
                mFirstTimer++;
            } else {
                AdvanceSidewaysFlight(2);
            }
        }
        BOOL damageLevel = GetDamageLevel();
        u32 lightningLimit = 2;
        if (damageLevel != 0) {
            lightningLimit = 3;
        }
        if (mLightningCount >= lightningLimit) {
            if (mSecondTimer == 0) {
                s32 absVelocityX = mVelocity.x;
                if (absVelocityX < 0) {
                    absVelocityX = -absVelocityX;
                }
                if (absVelocityX < 0x800) {
                    StartNextAttack();
                } else if (mLightningContact != 0) {
                    AdvanceSidewaysFlight(2);
                }
            }
        } else if (mFirstTimer == 0) {
            if (mChargeTimer == 0) {
                mChargeTimer = THUNDER_JUGEM_CHARGE_FRAMES;
                mChargeEmitterTimer = THUNDER_JUGEM_CHARGE_EMITTER_FRAMES;
                mStrikeEmitterTimer = 0;
                mModel.StartAnimation(4, 0x40000000, 0x800, 0);
                KeepChargeEmitters();
                StartSoundId(SE_EMY_ELCJ_CHARGE, &mPos);
            }
        }
        if (mChargeTimer != 0) {
            mChargeTimer--;
        }
        if (mChargeEmitterTimer != 0) {
            mChargeEmitterTimer--;
        }
        if (mStrikeEmitterTimer != 0) {
            mStrikeEmitterTimer--;
        }
        if (mChargeEmitterTimer != 0) {
            KeepChargeEmitters();
        }
        if (mChargeTimer == THUNDER_JUGEM_CHARGE_STRIKE_START_TIMER) {
            mStrikeEmitterTimer = THUNDER_JUGEM_STRIKE_EMITTER_FRAMES;
        }
        if (mChargeTimer == THUNDER_JUGEM_CHARGE_STRIKE_STOP_TIMER) {
            StopStrikeEmitters();
        }
        if (mStrikeEmitterTimer != 0) {
            KeepStrikeEmitters();
        }
        if (mChargeTimer == THUNDER_JUGEM_CHARGE_RELEASE_TIMER) {
            mModel.StartAnimation(5, 0x40000000, 0x800, 0);
            StopChargeEmitters();
            Vector lightningPosition(mPos);
            ThunderJugemLightning *thunderJugemLightningObject = CreateThunderJugemLightningObject(&lightningPosition);
            if (thunderJugemLightningObject != NULL) {
                thunderJugemLightningObject->SetOwner(this);
                StartSoundId(SE_AMB_THUNDER, &mPos);
            }
            CreateEmitterAtBoundsCenter();
            mFirstTimer = 0x20;
            mSecondTimer = 0x40;
            mLightningCount++;
        }
        if (mModel.mAnimationIndex == 5) {
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mModel.StartAnimation(8, 0, 0x800, 0);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceHurtAfterStomp() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
    } else if (step != -1) {
        s32 horizontalDelta;
        s32 verticalDelta;
        s8 ownerSlot = FindNearestSlotObject(&horizontalDelta, &verticalDelta)->mOwnerSlot;
        mPos.x = AddSlotOffsetAndWrap(mPos.x, ownerSlot);
        if (mHurtTimer != 0) {
            mHurtTimer--;
        }
        if (mHurtTimer == 0) {
            SetCurrentFuncOnly(mSavedFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceKnockBackSpin() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mSpeedPerCall = 0x300;
        mVelocity.y = 0;
        mTargetVelocity.x = 0;
        mSavedRotation = mRotation.mAngleY;
        mKnockBackSpinPerCall = 0x1000;
        mSubStep = 0;
        mCollider.RemoveFromColliderList();
    } else if (step != -1) {
        ApproachTargetVelocityX();
        AdvancePositionByAngle();
        u8 hasReachedSavedAngle = 0;
        if (mSubStep == 0) {
            if (mFacing != FACING_RIGHT) {
                mRotation.mAngleY += mKnockBackSpinPerCall;
            } else {
                mRotation.mAngleY -= mKnockBackSpinPerCall;
            }
        } else {
            s32 spinPerCall = mKnockBackSpinPerCall;
            if (spinPerCall == 0x200) {
                if (ApproachTargetAngle(&mRotation.mAngleY, mSavedRotation, spinPerCall) != 0) {
                    hasReachedSavedAngle = 1;
                }
            } else if (mFacing != FACING_RIGHT) {
                mRotation.mAngleY += spinPerCall;
            } else {
                mRotation.mAngleY -= spinPerCall;
            }
        }
        if (mTargetVelocity.x == mVelocity.x) {
            mSubStep = 1;
            mKnockBackSpinPerCall -= 0x80;
            if (mKnockBackSpinPerCall <= 0x200) {
                mKnockBackSpinPerCall = 0x200;
                if (hasReachedSavedAngle != 0) {
                    RefreshEdgeAndClearContact();
                    if (mSavedFuncEntry == &gCircleAndSwoopFuncEntry && mSwoopStarted == 0) {
                        mSwoopStarted = 1;
                        StartSwoop();
                    }
                    SetCurrentFuncOnly(mSavedFuncEntry);
                    mCollider.AddToColliderList();
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceSquash() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
        GetObjectBySlot(mStomperSlot)->TryEnterInertAction(1);
        mSubStep = 0;
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x20;
        mMainTileContact.SetBoundsFromObject(this, &gThunderJugemTopBounds, NULL, &gThunderJugemSideBounds, NULL);
        mCollider.RemoveFromColliderList();
        mVelocity.x = 0;
        mVelocity.y = -0x4000;
        Vector emitterPos(mPos);
        emitterPos.SetComponents(mPos.x, mPos.y + 0x18000, mPos.z);
        CreateSecondEmitterAt(23, emitterPos);
        CreateSecondEmitterAt(24, emitterPos);
        CreateSecondEmitterAt(25, emitterPos);
        CreateSecondEmitterAt(26, emitterPos);
        CreateSecondEmitterAt(27, emitterPos);
    } else if (step == -1) {
        GetObjectBySlot(mSlotIndex)->EnterDefaultAction();
    } else {
        AdvancePositionByAngle();
        SlotPlayer *objectBySlot = GetObjectBySlot(mSlotIndex);
        Vector *slotObjectPosPtr = &objectBySlot->mPos;
        Vector carryPos(*slotObjectPosPtr);
        carryPos.y = mCarryNodePos.y;
        objectBySlot->mPos.SetComponents(carryPos.x, carryPos.y, carryPos.z);
        u32 topContactResult = mMainTileContact.RefreshTopContactWithLine();
        if (topContactResult != 0) {
            mVelocity.y = 0;
        }
        u8 subStep = mSubStep;
        if (subStep == 0) {
            if (topContactResult != 0) {
                mSubStep = subStep + 1;
            }
        } else if (subStep == 1) {
            mScale.y -= 0x100;
            mScale.x += 0x100;
            if (mScale.x >= 0x1800) {
                mScale.x = 0x1800;
                mSquashHoldTimer = 0x20;
                mSubStep++;
            }
        } else if (subStep == 2) {
            if (mSquashHoldTimer == 0) {
                mSubStep = subStep + 1;
            }
        } else {
            mScale.y += 0x200;
            mScale.x -= 0x200;
            if (mScale.x <= 0x1000) {
                mScale.x = 0x1000;
                mScale.y = 0x1000;
                mScale.z = 0x1000;
                SetCurrentFunc(&gDefeatFuncEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::AdvanceSpinToHomeHeight() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mSpinProgress = 0;
        mSpinPerCall = 0x1000;
        mUnk_54a = 0;
        mSwoopSpeedPerCall = 0xa0;
        mTargetVelocity.x = gSpinTargetVelocityXByFacing[mFacing];
        mVelocity.x = 0;
        mVelocity.y = -0x2000;
        mSpeedPerCall = mSwoopSpeedPerCall;
    } else if (step != -1) {
        AdvanceSwoop();
        u8 finishedCount = 0;
        s8 ownerSlot = FindNearestSlotObject(NULL, NULL)->mOwnerSlot;
        mPos.x = AddSlotOffsetAndWrap(mPos.x, ownerSlot);
        if (mSpinProgress >= 0x14000) {
            mSpinPerCall -= 0x200;
            if (mSpinPerCall <= 0x200) {
                mSpinPerCall = 0x200;
            }
        }
        mRotation.mAngleX += mSpinPerCall;
        mSpinProgress += mSpinPerCall;
        if (mSpinProgress >= 0x20000) {
            mSpinProgress = 0x20000;
            mRotation.mAngleX = 0;
            finishedCount++;
        }
        if (mPos.y >= mHomeHeight) {
            mPos.y = mHomeHeight;
            mSwoopSpeedPerCall = 0;
            mTargetVelocity.x = 0;
            mVelocity.x = 0;
            mSpeedPerCall = mSwoopSpeedPerCall;
            finishedCount++;
        }
        if (finishedCount == 2) {
            mColliderEnableTimer = 0x10;
            SetCurrentFuncOnly(mSavedFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void ThunderJugem::WriteDefeatTiles() {
    s32 i = 0;
    s32 y = mGroundContactHeight + 0x10000;
    for (; i < 11; i++) {
        s32 negatedHeight = -y >> 12;
        gTileMapView->WriteTileValueFromTable(0x210, negatedHeight, 0, 0);
        gTileMapView->WriteTileValueFromTable(0x360, negatedHeight, 0, 0);
        y += 0x10000;
    }
}

BOOL ThunderJugem::AdvanceDefeat() {
    s8 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mDefeatTimer = THUNDER_JUGEM_DEFEAT_FRAMES;
        mUnk_564 = 0x10;
        mUnk_566 = 0;
        mModel.StartAnimation(6, 0x40000000, 0x800, 0);
        gSharedSlotIndex = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(0x3c);
        mIsExecuteHoldSkipped = 1;
        GetObjectBySlot(gSharedSlotIndex)->mStompChainCount = 0;
        mMainTileContact.SetBoundsFromObject(this, &gThunderJugemTopBounds, NULL, &gThunderJugemSideBounds, NULL);
        mDefeatStep = THUNDER_JUGEM_DEFEAT_STEP_FALL;
        mDefeatStartHeight = mPos.y;
        mVerticalAcceleration = 0;
        mVelocity.y = -0x3000;
        mVelocity.x = 0;
        mFogState = THUNDER_JUGEM_FOG_STATE_START_FOG;
        mGroundContactHeight = 0;
        mEdgeZoomActive = 0;
        mUnk_534 |= 8;
        StartSoundId(SE_EMY_ELCJ_DOWN, &mPos);
        gScrollLockBits |= 1;
    } else if (step != -1) {
        this->AdvanceVelocityY();
        this->AdvancePositionByAngle();
        if (mDefeatStep == THUNDER_JUGEM_DEFEAT_STEP_FALL) {
            s32 targetHeight = mDefeatStartHeight - 0x18000;
            if (mPos.y <= targetHeight) {
                mPos.y = targetHeight;
                mDefeatStep = THUNDER_JUGEM_DEFEAT_STEP_BOUNCE;
                s32 distanceFromViewLeft = mPos.x - gViewLeft[0];
                s32 i = 1;
                if (distanceFromViewLeft <= 0x40000) {
                    i = 0;
                } else if (distanceFromViewLeft < 0xb0000) {
                    i = mFacing;
                }
                mVelocity.x = gDefeatVelocityXByIndex[i];
                mVelocity.y = 0x6000;
                mGroundCheckTimer = 5;
                mGroundContactCount = 0;
                mVerticalAcceleration = -0x300;
            }
        } else if (mDefeatStep == THUNDER_JUGEM_DEFEAT_STEP_BOUNCE) {
            if (mPos.x <= 0x200000) {
                mPos.x = 0x200000;
                mVelocity.x = -mVelocity.x;
            }
            if (mGroundCheckTimer != 0) {
                mGroundCheckTimer--;
            }
            if (mGroundCheckTimer == 0) {
                if (mMainTileContact.RefreshTopContactWithLine() != 0) {
                    mGroundContactHeight = mPos.y;
                    mGroundContactCount++;
                    mVerticalAcceleration = -0x500;
                    mVelocity.x >>= 1;
                    StartSoundIdWithVolume(SE_EMY_ELCJ_DOWN_2, &mPos,
                                           gDefeatBounceVolumeByCount[mGroundContactCount - 1]);
                    if (mVelocity.y < 0) {
                        mVelocity.y = -mVelocity.y;
                        if (mVelocity.y <= 0x500) {
                            mVelocity.y = 0;
                            mVelocity.x = 0;
                        }
                        mVelocity.y = MUL_FIXED12_ROUNDED(mVelocity.y, 0xe00);
                    }
                }
                if (mMainTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
                    mVelocity.x = -mVelocity.x;
                }
                if (mGroundContactCount >= 3) {
                    mVelocity.x = 0;
                    mVelocity.y = 0;
                    mDefeatStep = THUNDER_JUGEM_DEFEAT_STEP_COUNT_DOWN;
                    mModel.StartAnimation(7, 0x40000000, 0x800, 0);
                }
            }
        } else {
            mMainTileContact.RefreshTopContactWithLine();
            s32 newDrawOffset = mDrawOffset.mY - 0x1000;
            if (newDrawOffset <= -0x8000) {
                newDrawOffset = -0x8000;
            }
            mDrawOffset.mY = newDrawOffset;
            Vector emitterPos(mPos);
            emitterPos.y += 0x8000;
            if (mDefeatTimer != 0) {
                mDefeatTimer--;
            }
            if (mDefeatTimer == 0) {
                WriteDefeatTiles();
                gViewScrollMode = 0;
                CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 0, &emitterPos, NULL, NULL, NULL);
                CreateSecondEmitterAt(0, emitterPos);
                CreateSecondEmitterAt(1, emitterPos);
                CreateSecondEmitterAt(2, emitterPos);
                CreateSecondEmitterAt(3, emitterPos);
                CreateSecondEmitterAt(4, emitterPos);
                CreateSecondEmitterAt(5, emitterPos);
                RequestEndAndAdjustEntry(1);
            } else if (mDefeatTimer == THUNDER_JUGEM_DEFEAT_FOG_START_TIMER) {
                AdvanceFogTable();
            } else if (mDefeatTimer <= THUNDER_JUGEM_DEFEAT_EMITTER_START_TIMER) {
                if (mFirstDefeatEmitterEntry == 0) {
                    StartSoundId(SE_EMY_BOSS_DEATH, &emitterPos);
                }
                mFirstDefeatEmitterEntry = KeepOrCreateSecondEmitterEntry(mFirstDefeatEmitterEntry, 6, emitterPos, NULL,
                                                                          NULL, NULL, GetEmitterKeeper());
                mSecondDefeatEmitterEntry = KeepOrCreateSecondEmitterEntry(mSecondDefeatEmitterEntry, 7, emitterPos,
                                                                           NULL, NULL, NULL, GetEmitterKeeper());
                AdvanceFogTable();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL ThunderJugem::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_THUNDER_JUGEM_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_THUNDER_JUGEM_NSBCA);
    return mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) != 0;
}

s32 ThunderJugem::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    s32 horizontalDelta;
    s32 verticalDelta;
    FindNearestSlotObject(&horizontalDelta, &verticalDelta);
    mFacing = (horizontalDelta & 0x80000000) >> 31;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mCollider.SetupCollider(this, &gThunderJugemColliderParams, 0);
    mVisible = 0;
    mAlwaysInView = 1;
    mAttackTableIndex = 0;
    mLightningContact = 0;
    mThrowCount = 0;
    mSavedFuncEntry = NULL;
    mColliderEnableTimer = 0;
    mUnk_572 = 0;
    mUnk_530 = 0;
    mGroundContactHeight = 0;
    mEdgeZoomActive = 0;
    mGroundPoundCount = 0;
    mStompCount = 0;
    mGiantContactResult = THUNDER_JUGEM_GIANT_CONTACT_NONE;
    mAimPosShared = 0;
    mFlightEmitterEntry = 0;
    mFirstChargeEmitterEntry = 0;
    mSecondChargeEmitterEntry = 0;
    mFirstStrikeEmitterEntry = 0;
    mSecondStrikeEmitterEntry = 0;
    mFirstDefeatEmitterEntry = 0;
    mSecondDefeatEmitterEntry = 0;
    mRotation.mAngleY = gAngleYBySide[mFacing];
    mEndBoundsSize.mX = 0x30;
    mEndBoundsSize.mY = 0x30;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x18;
    mViewBoundsSize.mX = 0x30;
    mViewBoundsSize.mY = 0x30;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x8000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mVerticalAcceleration = -0x300;
    mHomeHeight = mPos.y;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mPendingReactions = 1;
    mTargetVelocity.x = 0;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    SetCurrentFunc(&gThunderJugemDefaultFuncEntry);
    return 1;
}

BOOL ThunderJugem::AdvanceNormalState() {
    if (mSquashHoldTimer != 0) {
        mSquashHoldTimer--;
    }
    if (mKnockBackTimer != 0) {
        mKnockBackTimer--;
    }
    if (mColliderEnableTimer != 0) {
        mColliderEnableTimer--;
    }
    if (mFlashIntervalTimer != 0) {
        mFlashIntervalTimer--;
    }
    if (mFlashRemaining != 0) {
        mFlashRemaining--;
        if (mFlashRemaining == 1) {
            mUnk_572 = 0;
            mIsFogEnabled = 0;
            if (!IsFuncEntryEqual(mCurrentFuncEntry, &gSpinToHomeHeightFuncEntry) &&
                !IsFuncEntryEqual(mCurrentFuncEntry, &gDefeatFuncEntry)) {
                mCollider.AddToColliderList();
            }
        }
        UpdateFlash();
    }
    if (mColliderEnableTimer == 1) {
        mCollider.AddToColliderList();
    }
    AdvanceCurrentFuncOrDefault();
    if (mAimPosShared != 0) {
        {
            Vector aimPosition(mPos);
            SetAimPosFromVector(&aimPosition);
        }
        SetAimRequested(1);
    }
    if (mEdgeZoomActive != 0) {
        RequestEdgeZoom(mPos.x);
        mUnk_534 &= ~4;
    }
    if (mReflectTimer != 0) {
        mReflectTimer--;
    }
    return TRUE;
}

void ThunderJugem::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(5, &mThrowNodePos);
    mThrowNodePos.y -= 0x4000;
    mModel.TryGetNodePosition(6, &mCarryNodePos);
}
