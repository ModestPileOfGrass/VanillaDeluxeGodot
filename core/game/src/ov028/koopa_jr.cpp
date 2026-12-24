#include "coop.h"  // PORT: coop
#include "ov028/koopa_jr.h"
#include "fixed12.h"
#include "main/smoothed_value.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/screen_transition.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/world_object.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/horizontal_mover.h"
#include "ov010/vertical_mover.h"
#include "ov010/koopa_troopa.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov000/tile_contact.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov020/common.h"
#include "ov020/damaging_edge_mover.h"
#include "ov048/common.h"
#include "ov048/w_rift.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"
#include "func_step.h"

#define KOOPA_JR_FLASH_INTERVAL_FRAMES 8
#define KOOPA_JR_GUARD_FRAMES 0x40
#define KOOPA_JR_FACING_LOCK_FRAMES 0x60
#define KOOPA_JR_PLAYER_RELEASE_FRAMES 4

#define KOOPA_JR_DEFEAT_STEP_FULL_SPIN 0
#define KOOPA_JR_DEFEAT_STEP_BOUNCE 1
#define KOOPA_JR_DEFEAT_STEP_UNTIL_ANIMATION_END 2
#define KOOPA_JR_DEFEAT_STEP_HOLD_THEN_END 3
#define KOOPA_JR_DEFEAT_HOLD_FRAMES 0xb4

#define KOOPA_JR_AFTER_SIGNAL_STEP_WAIT 0
#define KOOPA_JR_AFTER_SIGNAL_STEP_ANIMATION_END 1
#define KOOPA_JR_AFTER_SIGNAL_WAIT_FRAMES 4

#define KOOPA_JR_RUN_OFF_STEP_FIRST_WAIT 0
#define KOOPA_JR_RUN_OFF_STEP_SECOND_WAIT 1
#define KOOPA_JR_RUN_OFF_STEP_MOVE 2
#define KOOPA_JR_RUN_OFF_FIRST_WAIT_FRAMES 0x20
#define KOOPA_JR_RUN_OFF_SECOND_WAIT_FRAMES 0x28

template <class T> static inline BOOL IsFuncEntryEqual(T *firstEntry, T *secondEntry) {
    return firstEntry == secondEntry;
}

const u16 gKoopaJrAttackKind2Level1[2] = {1, 0};
const u16 gKoopaJrAttackKind0Level1[2] = {1, 2};
const u16 gKoopaJrAttackKindOtherLevel2[2] = {3, 1};
const s16 gKoopaJrRotateYawPerCallByFacing[2] = {0x800, -0x800};
const u16 gKoopaJrAttackKind2Level2[2] = {1, 0};
const u16 gKoopaJrAttackKindOtherLevel1[2] = {1, 0};
const u16 gKoopaJrAttackKind3Level1[2] = {1, 2};
const s16 gKoopaJrOscillationAngleSteps[2] = {0x400, -0x400};
const u16 gKoopaJrAttackKind3Level0[2] = {1, 2};
const u16 gKoopaJrAttackKind2Level0[2] = {1, 0};
const u16 gKoopaJrAttackKind0Level0[2] = {1, 2};
const u16 gKoopaJrAttackKindOtherLevel0[2] = {1, 0};
const u16 gKoopaJrAttackCountKind2[4] = {1, 1, 1, 0};
const u16 gKoopaJrGuardTimerStarts[4] = {0x80, 0x80, 0, 0};
const u16 gKoopaJrAttackKind3Level2[4] = {3, 1, 2, 0};
const u16 gKoopaJrAttackCountKind0[4] = {2, 2, 3, 0};
const u16 gKoopaJrGuardEnabledByKind[4] = {1, 0, 0, 1};
const s32 gKoopaJrTileProbeOffsetX[2] = {0x58800, -0x58800};
const s32 gKoopaJrKnockBackEmitterOffsetX[2] = {0x8000, -0x8000};
const s32 gKoopaJrStompEmitterOffsetX[2] = {0xe000, -0xe000};
const s32 gKoopaJrKnockBackVelocityX[2] = {0x2000, -0x2000};
const u16 gKoopaJrUnreadMemberValueByKind[4] = {1, 0, 0, 1};
const s32 gKoopaJrRunVelocityXOtherMid[2] = {0x2000, -0x2000};
const s32 gKoopaJrRunVelocityXKind03Level0[2] = {0x2000, -0x2000};
const s32 gKoopaJrRunVelocityXKind03Level2[2] = {0x2800, -0x2800};
const s32 gKoopaJrJumpVelocityXOther[2] = {0x1800, -0x1800};
const s32 gKoopaJrJumpVelocityXKind03[2] = {0x1800, -0x1800};
const s32 gKoopaJrRunVelocityXKind03Level1[2] = {0x2000, -0x2000};
const s32 gKoopaJrRunVelocityXOtherHigh[2] = {0x2800, -0x2800};
const s32 gKoopaJrRunVelocityXOtherLow[2] = {0x1000, -0x1000};
const s32 gKoopaJrFixedRunVelocityX[2] = {0x1000, -0x1000};
const u16 gKoopaJrAttackCountKindOther[4] = {1, 1, 2, 0};
const u16 gKoopaJrAttackKind0Level2[4] = {1, 1, 2, 0};
const u16 gKoopaJrAttackCountKind3[4] = {2, 2, 3, 0};
const s32 gKoopaJrSlowSpeedPerCallOther[3] = {0x40, 0x60, 0x80};
const s32 gKoopaJrGuardAnimationSpeeds[3] = {0x800, 0x800, 0x1000};
const TileBoundsRecord gKoopaJrBoundsRecord = {0, 0, 0};
const TileBoundsRecord gKoopaJrSideBounds = {0, 0x4000, 0x6000};
const s32 gKoopaJrGuardSpeedPerCallKind03[3] = {0x60, 0x60, 0xc0};
const s32 gKoopaJrStompScoreIndices[3] = {4, 5, 6};
const s32 gKoopaJrJumpRunFrameSpeeds[3] = {0x1000, 0x1000, 0x2000};
const s32 gKoopaJrThrowFrameSpeeds[3] = {0x800, 0x1000, 0x1800};
const s32 gKoopaJrRunSpeedPerCallKind03[3] = {0x180, 0x180, 0x200};
const s32 gKoopaJrRunSpeedPerCallOther[3] = {0x200, 0x200, 0x200};
const s32 gKoopaJrSlowSpeedPerCallKind03[3] = {0x40, 0x60, 0x80};
const s32 gKoopaJrDefaultVisibilityFrames[4] = {0x1000, 0, 0, 0x1000};
const s32 gKoopaJrJumpVelocityY[4] = {0x5000, 0x5800, 0x5800, 0x5000};
const s32 gKoopaJrGuardEndFrameSpeeds[4] = {-0x800, -0x1000, -0x1000, -0x800};
const ColliderParams gKoopaJrColliderParams = {0,   0x10000, 0x10000, 0xe000, 4,
                                               0xa, 0x93,    -2,      0,      ResolveEnemyOrPlayerContact};

ProcessKindRecord gKoopaJrRecord = {{CreateKoopaJr, 0x71, 0x83}, LoadKoopaJrFilesAndObjVramFiles};

Process *CreateKoopaJr(void) {
    return new KoopaJr;
}

BOOL LoadKoopaJrFilesAndObjVramFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_JR_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_JR_NSBVA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPAJR_NSBCA, 0);
    LoadFileTableToObjVramOnce(0x11);
    return TRUE;
}

BOOL KoopaJr::SetCurrentFunc(KoopaJrFn *newFuncEntry) {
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

void KoopaJr::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gKoopaJrRunTowardPlayerEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

u32 KoopaJr::GetDamageLevel() {
    u16 damage = mDamage;
    if (damage < 0x30) {
        return 0;
    }
    if (damage < 0x60) {
        return 1;
    }
    return 2;
}

void KoopaJr::UpdateFlash() {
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
    mFlashIntervalTimer = KOOPA_JR_FLASH_INTERVAL_FRAMES;
}

void KoopaJr::DamageOrKnockBackPlayer(SlotPlayer *reactiveObject) {
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        if (mKnockBackTimer != 0) {
            return;
        }
        u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        PlaneVector knockBackVector;
        knockBackVector.mX = gKoopaJrKnockBackVelocityX[nearestHorizontalSignBit];
        knockBackVector.mY = 0x2000;
        reactiveObject->KnockBackOrNudgeLight(&knockBackVector);
        Vector emitterPos = mPos;
        emitterPos.x = emitterPos.x + gKoopaJrKnockBackEmitterOffsetX[nearestHorizontalSignBit];
        emitterPos.y = emitterPos.y + 0x8000;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0x56, &emitterPos);
        CreateEmitterAt(0x57, &emitterPos);
        mKnockBackTimer = 10;
        return;
    }
    BOOL isInvulnerable = reactiveObject->IsAnyInvulnerableTimerRunning();
    if (isInvulnerable != 0) {
        return;
    }
    reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
}

BOOL KoopaJr::StartHurtOrDefeat(s32 skipStompSetup) {
    mIsFogEnabled = 1;
    mFlashToggle = 0;
    mFlashIntervalTimer = 0;
    mFlashRemaining = 0x40;
    if (mDamage >= 0x90) {
        mAlwaysInView = 0;
        StartSoundId(SE_EMY_KPJR_CRY_V, &mPos);
        SetCurrentFunc(&gKoopaJrDefeatGroundContactsEntry);
        mCollider.RemoveFromColliderList();
        mVelocity.x = 0;
        mFlashRemaining = 0x10;
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, mOwnerSlot);
        return TRUE;
    }
    StartSoundId(SE_EMY_KPJR_DAMAGE_V, &mPos);
    if (skipStompSetup == 0) {
        mCollider.RemoveFromColliderList();
        SlotPlayer *ownerObject = GetObjectBySlot(mOwnerSlot);
        mStomperSlot = mOwnerSlot;
        mStomperSpeed = ownerObject->mMoveSpeed;
        ownerObject->TryEnterInertAction(1);
        SetCurrentFunc(&gKoopaJrHurtAfterStompEntry);
        mJumpBeforeRun = 1;
        mVelocity.x = 0;
        mAttackTableIndex = 0;
    }
    return FALSE;
}

void KoopaJr::CreateEmittersAtMidpoint() {
    SlotPlayer *ownerObject = GetObjectBySlot(mOwnerSlot);
    Vector midpoint;
    Vector ownerCenter;
    Vector selfCenter = ComputeVectorSum(mPos, mCenterOffset);
    ownerCenter = ComputeVectorSum(ownerObject->mPos, ownerObject->mCenterOffset);
    midpoint.x = (ownerCenter.x + selfCenter.x) >> 1;
    midpoint.y = (ownerCenter.y + selfCenter.y) >> 1;
    midpoint.z = 0x200000;
    CreateEmitterAt(0xb6, &midpoint);
    CreateEmitterAt(0xb7, &midpoint);
    CreateEmitterAt(0xb8, &midpoint);
    CreateEmitterAt(0xb9, &midpoint);
}

void KoopaJr::ResolveContactKindZeroOrThree(Collider *collider, SlotPlayer *reactiveObject) {
    s32 checkStomp = 0;
    KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
    s32 shouldDamage = 1;
    s32 skipPushBack = 0;
    BOOL isCurrentGuardEntry = IsFuncEntryEqual(currentFuncEntry, &gKoopaJrGuardEntry);
    if (isCurrentGuardEntry != 0 || IsFuncEntryEqual(currentFuncEntry, &gKoopaJrGuardEndEntry) != 0) {
        if (mAnimationFrame <= 0x5000) {
            checkStomp = 1;
        }
    }
    BOOL isCurrentStunnedEntry = IsFuncEntryEqual(currentFuncEntry, &gKoopaJrStunnedEntry);
    if (isCurrentStunnedEntry != 0 || IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpThenRunEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpStartEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpAirborneEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpLandingEntry) != 0) {
        checkStomp = 1;
        skipPushBack = 1;
    }
    if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrKnockedUpEntry) != 0 || isCurrentStunnedEntry != 0) {
        shouldDamage = 0;
        if (isCurrentStunnedEntry != 0) {
            skipPushBack = shouldDamage;
        }
    }
    if (checkStomp != 0) {
        BOOL isTiny = reactiveObject->mPower == SLOT_PLAYER_STATE_POWER_TINY;
        if (isTiny != 0) {
            mStompSoundId = -1;
        }
        s32 stompResult = ResolveStompContact(collider, 0x580, 0, 1);
        if (stompResult != 0) {
            if (stompResult != 2) {
                mOwnerSlot = reactiveObject->mOwnerSlot;
                RequestStomp(reactiveObject);
            } else {
                StartSoundId(SE_PLY_JUMP_3, &mPos);
            }
            shouldDamage = 0;
        } else if (skipPushBack == 0) {
            TryAddClampedPosX(reactiveObject, -collider->mHalfOverlapColumns[0] << 1);
            shouldDamage = 0;
            reactiveObject->mMoveSpeed = shouldDamage;
        }
    }
    if (shouldDamage == 0) {
        return;
    }
    DamageOrKnockBackPlayer(reactiveObject);
}

void KoopaJr::ResolveContactKindOneOrTwo(Collider *collider, SlotPlayer *reactiveObject) {
    KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
    s32 checkStomp = 1;
    BOOL isCurrentGuardEntry = IsFuncEntryEqual(currentFuncEntry, &gKoopaJrGuardEntry);
    if (isCurrentGuardEntry != 0 || IsFuncEntryEqual(currentFuncEntry, &gKoopaJrGuardEndEntry) != 0) {
        if (mAnimationFrame > 0x5000) {
            checkStomp = 0;
        }
    }
    if (checkStomp != 0) {
        BOOL isTiny = reactiveObject->mPower == SLOT_PLAYER_STATE_POWER_TINY;
        if (isTiny != 0) {
            mStompSoundId = -1;
        }
        s32 stompResult = ResolveStompContact(collider, 0x580, 0, 1);
        if (stompResult != 0) {
            if (stompResult != 2) {
                mOwnerSlot = reactiveObject->mOwnerSlot;
                RequestStomp(reactiveObject);
                return;
            }
            StartSoundId(SE_PLY_JUMP_3, &mPos);
            return;
        }
        DamageOrKnockBackPlayer(reactiveObject);
        return;
    }
    DamageOrKnockBackPlayer(reactiveObject);
}

void KoopaJr::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    BOOL isGiant = reactiveObject->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant != 0) {
        mOwnerSlot = reactiveObject->mOwnerSlot;
        RequestStomp(reactiveObject);
        if (ResolveStompContact(collider, 0x580, 0, 1) != 0) {
            mGiantContactResult = 1;
        } else {
            mGiantContactResult = 2;
        }
        return;
    }
    mStompSoundId = 0x6e;
    if (mKind == 0 || mKind == 3) {
        ResolveContactKindZeroOrThree(collider, reactiveObject);
    } else {
        ResolveContactKindOneOrTwo(collider, reactiveObject);
    }
}

BOOL KoopaJr::StartHurtWithSound() {
    StartHurtOrDefeat(0);
    if (mDamage >= 0x90) {
        return TRUE;
    }
    StartSoundId(SE_EMY_KPJR_DAMAGE, &mPos);
    return FALSE;
}

void KoopaJr::ReactToStomp() {
    u8 giantContactResult = mGiantContactResult;
    if (giantContactResult == 1) {
        AddGaugeValueClamped(mOwnerSlot, 10);
        mDamage = 0x90;
        StartHurtWithSound();
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        CreateEmittersAtMidpoint();
        return;
    }
    if (giantContactResult == 2) {
        KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
        if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrKnockedUpEntry) != 0) {
            return;
        }
        if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrStunnedEntry) != 0) {
            return;
        }
        SetCurrentFunc(&gKoopaJrKnockedUpEntry);
        StartSoundId(SE_PLY_CLASH_2, &mPos);
        u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        Vector emitterPos;
        s32 emitterY = mPos.y + 0x10000;
        emitterPos.x = mPos.x + gKoopaJrStompEmitterOffsetX[nearestHorizontalSignBit];
        emitterPos.y = emitterY;
        emitterPos.z = 0x200000;
        CreateEmitterAt(0x55, &emitterPos);
        CreateEmitterAt(0x56, &emitterPos);
        CreateEmitterAt(0x57, &emitterPos);
        return;
    }
    u32 damageLevel = GetDamageLevel();
    mGiantContactResult = 0;
    if (mGroundPoundCount != 0) {
        mDamage = 0x90;
    }
    mDamage = mDamage + 0x30;
    if (StartHurtWithSound() == 0) {
        AddScoreAtOffsetUnlessTwoSlots(gKoopaJrStompScoreIndices[damageLevel], 0, 0x18000, mOwnerSlot);
    } else {
        StartSoundId(SE_EMY_KPJR_DAMAGE, &mPos);
    }
    mStompCount = mStompCount + 1;
}

void KoopaJr::ReactToProjectile() {
    KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
    BOOL isCurrentGuardEntry = IsFuncEntryEqual(currentFuncEntry, &gKoopaJrGuardEntry);
    if (isCurrentGuardEntry == 0 &&
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrAnimationThenReadyEntry) == 0) {
        mDamage = mDamage + 0x10;
        StartHurtOrDefeat(1);
        mIsFogEnabled = 1;
        mFlashRemaining = 5;
        mFlashIntervalTimer = 0;
        mFlashToggle = 1;
        StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
        if (mDamage >= 0x90) {
            mCollider.RemoveFromColliderList();
            SetCurrentFunc(&gKoopaJrDefeatGroundContactsEntry);
            StartSoundId(SE_EMY_KAME_KERU, &mPos);
        }
    } else if (isCurrentGuardEntry != 0) {
        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
    }
}

void KoopaJr::ReactToPlayerAttack() {}

void KoopaJr::ReactToGiantContact() {}

void KoopaJr::ReactToRecordedContact() {}

void KoopaJr::ReactToEnemyContact() {
    KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
    if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrKnockedUpEntry) != 0) {
        return;
    }
    if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrStunnedEntry) != 0) {
        return;
    }
    SetCurrentFunc(&gKoopaJrKnockedUpEntry);
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
}

void KoopaJr::ReactToMovingPlayer() {}

void KoopaJr::ReactToGroundPoundDive() {
    BOOL isGiant = GetObjectBySlot(gCurrentSlot)->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
    if (isGiant != 0) {
        AddGaugeValueClamped(mOwnerSlot, 10);
        mDamage = 0x90;
        StartHurtWithSound();
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        StartSoundId(SE_PLY_HIP_ATTACK_H, &mPos);
        CreateEmittersAtMidpoint();
        return;
    }
    u8 damageApplied = 0;
    GetDamageLevel();
    if (mKind == 0 || mKind == 3) {
        if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrStunnedEntry) != 0) {
            if (mStompCount != 0) {
                mDamage = 0x90;
            } else {
                mDamage = mDamage + 0x48;
            }
            damageApplied = 1;
        }
    } else {
        if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrGuardEntry) == 0 && damageApplied == 0) {
            if (mStompCount != 0) {
                mDamage = 0x90;
            } else {
                mDamage = mDamage + 0x48;
            }
            damageApplied = 1;
        }
    }
    if (damageApplied == 0) {
        return;
    }
    if (StartHurtWithSound() == 0) {
        AddScoreAtOffsetUnlessTwoSlots(5, 0, 0x18000, mOwnerSlot);
    }
    CreateEmittersAtMidpoint();
    mGroundPoundCount = mGroundPoundCount + 1;
}

void KoopaJr::ReactToBlueShellSlide() {
    KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
    if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrKnockedUpEntry) != 0) {
        return;
    }
    if (IsFuncEntryEqual(currentFuncEntry, &gKoopaJrStunnedEntry) != 0) {
        return;
    }
    SetCurrentFunc(&gKoopaJrKnockedUpEntry);
    PlaneVector knockBackVector;
    knockBackVector.mX = gKoopaJrKnockBackVelocityX[GetNearestHorizontalSignBit(this, &mPos)];
    knockBackVector.mY = 0x2000;
    GetObjectBySlot(gCurrentSlot)->KnockBackOrNudgeLight(&knockBackVector);
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
}

void KoopaJr::NudgeUpLight() {}

BOOL KoopaJr::TryFinishRotation(s32 rotateTableSelector) {
    if (mRotating != 0) {
        u8 finished = 0;
        if (rotateTableSelector == 0) {
            if (AdvanceRotationToLimit(gFacingAngleY, gRotateYawPerCallByFacing) != 0) {
                finished++;
            }
        } else {
            if (AdvanceRotationToLimit(gFacingAngleY, gKoopaJrRotateYawPerCallByFacing) != 0) {
                finished++;
            }
        }
        if (finished != 0) {
            mRotating = 0;
            return TRUE;
        }
        s32 scaledAngleY = MUL_FIXED12_ROUNDED(mRotation.mAngleY, 0x800);
        mColliderOffsetX = MUL_FIXED12_ROUNDED(scaledAngleY, mScale.y);
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    }
    return FALSE;
}

void KoopaJr::ClampPosXToObjectBounds() {
    s32 xBounds[2];
    u8 boundsCount = 0;
    if (mSkipBoundsClamp != 0) {
        return;
    }
    if (mFirstBoundsObjectId != 0) {
        DamagingEdgeMover *edgeMover = (DamagingEdgeMover *) FindObjectById(mFirstBoundsObjectId);
        if (edgeMover != NULL) {
            xBounds[0] = edgeMover->ComputeBodyLeftX() + 0x1000;
            xBounds[1] = edgeMover->ComputeBodyRightX() - 0x1000;
            boundsCount++;
        }
    }
    if (mSecondBoundsObjectId != 0) {
        WRift *rift = (WRift *) FindObjectById(mSecondBoundsObjectId);
        if (rift != NULL) {
            rift->WriteLeftAndRightX(&xBounds[0], &xBounds[1]);
            boundsCount++;
        }
    }
    if (boundsCount == 0) {
        return;
    }
    if (mPos.x <= xBounds[0]) {
        mPos.x = xBounds[0];
    }
    if (mPos.x >= xBounds[1]) {
        mPos.x = xBounds[1];
    }
}

void KoopaJr::ClampPosXToFixedBounds() {
    if (mPos.x <= 0x1e8000) {
        mPos.x = 0x1e8000;
    }
    if (mPos.x >= 0x338000) {
        mPos.x = 0x338000;
    }
}

BOOL KoopaJr::RaiseAnimationSpeed(s32 speedIncrease, s32 speedLimit) {
    mAnimationSpeed = mAnimationSpeed + speedIncrease;
    if (mAnimationSpeed >= speedLimit) {
        mAnimationSpeed = speedLimit;
    }
    mModel.mFrameIndexCounter.mSpeedPerCall = mAnimationSpeed;
    return TRUE;
}

BOOL KoopaJr::LowerAnimationSpeed(s32 speedDecrease) {
    mAnimationSpeed = mAnimationSpeed - speedDecrease;
    if (mAnimationSpeed <= 0) {
        mAnimationSpeed = 0;
    }
    mModel.mFrameIndexCounter.mSpeedPerCall = mAnimationSpeed;
    return TRUE;
}

BOOL KoopaJr::IsFirstProbeZeroOrSecondNonzero(const TileBoundsRecord *tileBoundsRecord) {
    s32 probeX = mPos.x + tileBoundsRecord->mFirst + gKoopaJrTileProbeOffsetX[mFacing];
    if (GetTileValueAtFixedPos(probeX, mPos.y + tileBoundsRecord->mSecond - 0x4000) == 0) {
        return TRUE;
    }
    return GetTileValueAtFixedPos(probeX, mPos.y + tileBoundsRecord->mSecond + 0x8000) != 0;
}

void KoopaJr::StartRunSoundAtFrame() {
    s32 roundedFramePosition = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
    if (roundedFramePosition != 0x3000 && roundedFramePosition != 0xd000) {
        return;
    }
    if (mLastSoundFrame == roundedFramePosition) {
        return;
    }
    StartSoundId(SE_EMY_KPJR_FOOTNOTE, &mPos);
    mLastSoundFrame = roundedFramePosition;
}

void KoopaJr::RefreshAimRotation() {
    SlotPlayer *nearestObject = FindNearestSlotObject(NULL, NULL);
    Vector *nearestPosPtr = &nearestObject->mPos;
    Vector nearestPos(*nearestPosPtr);
    Vector *nearestCenterOffsetPtr = &nearestObject->mCenterOffset;
    Vector nearestCenterOffset(*nearestCenterOffsetPtr);
    Vector offsetFromNearest = ComputeVectorDifference(mPos, ComputeVectorSum(nearestPos, nearestCenterOffset));
    offsetFromNearest.y = mPos.y - nearestPos.y;
    offsetFromNearest.z = 0;
    if (mFacing == GetNearestHorizontalSignBit(this, &mPos)) {
        s32 absHorizontalOffset = offsetFromNearest.x;
        if (absHorizontalOffset < 0) {
            absHorizontalOffset = -absHorizontalOffset;
        }
        s32 aimAngle = ComputeAngleFromComponents(absHorizontalOffset, -offsetFromNearest.y);
        if (aimAngle <= 0x2000) {
            aimAngle = 0x2000;
        } else if (aimAngle >= 0x5000) {
            aimAngle = 0x5000;
        }
        mAimRotation = -(s16) (aimAngle - 0x1000);
    } else {
        ApproachTargetAngle(&mAimRotation, -0x3000, 0xc0);
    }
}

u32 KoopaJr::AdvanceAttackIndex() {
    u32 damageLevel = GetDamageLevel();
    u16 attackValue;
    if (mKind == 0) {
        if (damageLevel == 0) {
            attackValue = gKoopaJrAttackKind0Level0[mAttackTableIndex];
        } else if (damageLevel == 1) {
            attackValue = gKoopaJrAttackKind0Level1[mAttackTableIndex];
        } else {
            attackValue = gKoopaJrAttackKind0Level2[mAttackTableIndex];
        }
        mAttackTableIndex += 1;
        if (mAttackTableIndex >= gKoopaJrAttackCountKind0[damageLevel]) {
            mAttackTableIndex = 0;
        }
    } else if (mKind == 3) {
        if (damageLevel == 0) {
            attackValue = gKoopaJrAttackKind3Level0[mAttackTableIndex];
        } else if (damageLevel == 1) {
            attackValue = gKoopaJrAttackKind3Level1[mAttackTableIndex];
        } else {
            attackValue = gKoopaJrAttackKind3Level2[mAttackTableIndex];
        }
        mAttackTableIndex += 1;
        if (mAttackTableIndex >= gKoopaJrAttackCountKind3[damageLevel]) {
            mAttackTableIndex = 0;
        }
    } else if (mKind == 2) {
        if (damageLevel == 0) {
            attackValue = gKoopaJrAttackKind2Level0[mAttackTableIndex];
        } else if (damageLevel == 1) {
            attackValue = gKoopaJrAttackKind2Level1[mAttackTableIndex];
        } else {
            attackValue = gKoopaJrAttackKind2Level2[mAttackTableIndex];
        }
        mAttackTableIndex += 1;
        if (mAttackTableIndex >= gKoopaJrAttackCountKind2[damageLevel]) {
            mAttackTableIndex = 0;
        }
    } else {
        if (damageLevel == 0) {
            attackValue = gKoopaJrAttackKindOtherLevel0[mAttackTableIndex];
        } else if (damageLevel == 1) {
            attackValue = gKoopaJrAttackKindOtherLevel1[mAttackTableIndex];
        } else {
            attackValue = gKoopaJrAttackKindOtherLevel2[mAttackTableIndex];
        }
        mAttackTableIndex++;
        if (mAttackTableIndex >= gKoopaJrAttackCountKindOther[damageLevel]) {
            mAttackTableIndex = 0;
        }
    }
    if (damageLevel >= 2) {
        damageLevel = 2;
    }
    mDamageLevel = damageLevel;
    return attackValue;
}

BOOL KoopaJr::TryStartAttack() {
    s32 nearestOffsets[2];
    SlotPlayer *nearestObject = FindNearestSlotObject(&nearestOffsets[0], &nearestOffsets[1]);
    mUnk_57c = mUnk_57c + 1;
    if (gKoopaJrGuardEnabledByKind[mKind] != 0) {
        s32 absFirstOffset = nearestOffsets[0];
        if (absFirstOffset < 0) {
            absFirstOffset = -absFirstOffset;
        }
        if (absFirstOffset <= 0x20 && (nearestObject->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
            u8 isSurfaceHigher = 0;
            s32 currentSlot = gCurrentSlot;
            if (gSurfaceInitValueBySlot[currentSlot] == 1) {
                if (gSurfaceHeights[currentSlot] > nearestObject->mPos.y) {
                    isSurfaceHigher++;
                }
            }
            if (isSurfaceHigher == 0) {
                SetCurrentFunc(&gKoopaJrGuardEntry);
                if (mDamageLevel != 2) {
                    mGuardTimer = KOOPA_JR_GUARD_FRAMES;
                }
                return TRUE;
            }
        }
    }
    if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrReadyEntry) != 0) {
        if (mAttackTimer == 0 && mRotating == 0) {
            u32 attackValue = AdvanceAttackIndex();
            if (attackValue == 2) {
                if (CountByRegisteredId(this, PROCESS_KIND_KOOPA_TROOPA) >= 11) {
                    attackValue = 1;
                }
            }
            if (attackValue <= 1) {
                mUnk_5a4 = attackValue;
                if ((u32) (mKind - 1) <= 1) {
                    if (mJumpBeforeRun != 0) {
                        SetCurrentFunc(&gKoopaJrJumpThenRunEntry);
                    } else {
                        SetCurrentFunc(&gKoopaJrRunTowardPlayerEntry);
                    }
                } else {
                    SetCurrentFunc(&gKoopaJrJumpThenRunEntry);
                }
                return TRUE;
            }
            if (attackValue == 2) {
                mUnk_5a4 = attackValue;
                SetCurrentFunc(&gKoopaJrProjectileBeginEntry);
                return TRUE;
            }
            if (attackValue == 3) {
                if (IsFirstProbeZeroOrSecondNonzero(&gKoopaJrBoundsRecord) == 0) {
                    mUnk_5a4 = attackValue;
                    SetCurrentFunc(&gKoopaJrJumpStartEntry);
                    return TRUE;
                }
            }
        }
    }
    return FALSE;
}

BOOL KoopaJr::AdvanceIntro() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0xe, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIntroStep = 0;
        mIntroSoundStarted = 0;
        StopSeqAndClearRequest(0x1e);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mEndIntroOnFlag != 0 && mFlagHandles != 0) {
            if ((mFlagMask & gFlags) != 0) {
                SetCurrentFunc(&gKoopaJrReadyEntry);
            }
            mModel.mFrameIndexCounter.AdvanceFrame();
            return TRUE;
        }
        s32 nearestOffsets[2];
        SlotPlayer *nearestObject = FindNearestSlotObject(&nearestOffsets[0], &nearestOffsets[1]);
        if (mAttackTimer != 0) {
            mAttackTimer = mAttackTimer - 1;
        }
        s32 roundedFramePosition = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (mIntroSoundStarted == 0 && roundedFramePosition >= 0x8000) {
            StartSoundId(SE_EMY_KPJR_LAUGH, &mPos);
            mIntroSoundStarted = 1;
        }
        if (mIntroStep == 0) {
            nearestObject->mActionFlags = nearestObject->mActionFlags | PLAYER_FLAG_INPUT_CLEARED;
            nearestObject->mMoveSpeed = 0;
            if ((nearestObject->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                nearestObject->StartGoalJumpSurpriseOrFacingZero(0);
                gCourseGateFlags = gCourseGateFlags | 1;
                gTimeRemainingGateFlags = gTimeRemainingGateFlags | 0x10;
                mIntroStep = 1;
                gIsExecuteHoldActive = 1;
            }
        } else if (mIntroStep == 1) {
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mModel.StartAnimation(0, 0, 0x800, 0);
                mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask | 0x80;
                mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask | 2;
                SetCurrentFunc(&gKoopaJrReadyEntry);
                StartDefaultActionWithGroundMove(nearestObject);
                StartSeqRememberingId(BGM_KUPPAJR);
                gCourseGateFlags = gCourseGateFlags & ~1;
                gTimeRemainingGateFlags = gTimeRemainingGateFlags & ~0x10;
                mAttackTimer = 0;
                gIsExecuteHoldActive = 0;
                mJumpBeforeRun = 1;
                Process *edgeMoverObject = FindNextObjectOfKind(PROCESS_KIND_DAMAGING_EDGE_MOVER, 0);
                if (edgeMoverObject != NULL) {
                    mFirstBoundsObjectId = edgeMoverObject->mId;
                }
                Process *riftObject = FindNextObjectOfKind(PROCESS_KIND_W_RIFT, 0);
                if (riftObject != NULL) {
                    mSecondBoundsObjectId = riftObject->mId;
                }
                if (mEdgeZoomOff == 0) {
                    ResetFollowXAndHoldTimer();
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceReady() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        if ((u32) (mKind - 1) <= 1) {
            mAttackTimer = 1;
        } else {
            mAttackTimer = 0x20;
        }
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mJumpBeforeRun = 0;
    } else {
        if (mAttackTimer != 0) {
            mAttackTimer = mAttackTimer - 1;
        }
        if (mFacingLockTimer == 0) {
            u8 previousFacing = mFacing;
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
            if (previousFacing != mFacing) {
                mRotating = 1;
            }
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if ((RefreshTileContactsClearVelocityY() & 1) == 0) {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        TryStartAttack();
        if (mKind == 0 || mKind == 3) {
            TryFinishRotation(0);
        } else {
            TryFinishRotation(1);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceJumpThenRun() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(7, 0, 0x1000, 0);
        mModel.mFrameIndexCounter.mSpeedPerCall = gKoopaJrJumpRunFrameSpeeds[mDamageLevel];
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
        mVelocity.z = 0;
        CreateEmitterAt(0xa0, &mPos);
        StartSoundId(SE_EMY_KPJR_JUMP, &mPos);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
            StartSoundId(SE_EMY_KPJR_LAND, &mPos);
            CreateEmitterAt(0xa0, &mPos);
            SetCurrentFunc(&gKoopaJrRunTowardPlayerEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceRunAtFixedSpeed() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(7, 0, 0, 0);
        mRunTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x7f) + 0xc0;
        mSpeedPerCall = 0x180;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        u8 previousFacing = mFacing;
        mFacing = GetNearestHorizontalSignBit(this, &mPos);
        if (previousFacing != mFacing) {
            mRotating = 1;
        }
        RaiseAnimationSpeed(0x200, 0x800);
        mTargetVelocity.x = gKoopaJrFixedRunVelocityX[mFacing];
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 tileContactFlags = RefreshTileContactsClearVelocityY();
        if ((tileContactFlags & 1) == 0) {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        if ((tileContactFlags & 4) != 0) {
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        if (TryStartAttack() == 0) {
            if (TryFinishRotation(0) != 0) {
                SetCurrentFunc(&gKoopaJrReadyEntry);
            } else {
                if (mRunTimer != 0) {
                    mRunTimer = mRunTimer - 1;
                }
                if (mRunTimer == 0) {
                    SetCurrentFunc(&gKoopaJrReadyEntry);
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceRunTowardPlayer() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(7, 0, 0, 0);
        if (mKind == 0 || mKind == 3) {
            if (mScripted != 0) {
                mSpeedPerCall = gKoopaJrRunSpeedPerCallKind03[0];
            } else {
                mSpeedPerCall = gKoopaJrRunSpeedPerCallKind03[mDamageLevel];
            }
        } else {
            mSpeedPerCall = gKoopaJrRunSpeedPerCallOther[mDamageLevel];
        }
        mRunTimer = ((AdvanceRandomAndSetCallerWrapper() >> 16) & 0x7f) + 0xc0;
        mLastSoundFrame = 0;
        mSkidding = 0;
        mSecondBoundsObjectFound = 0;
        if (FindNextObjectOfKind(PROCESS_KIND_W_RIFT, NULL) != NULL) {
            mSecondBoundsObjectFound = 1;
        }
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mFacingLockTimer != 0) {
            mFacingLockTimer = mFacingLockTimer - 1;
        }
        if (mFacingLockTimer == 0) {
            u8 previousFacing = mFacing;
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
            if (previousFacing != mFacing) {
                mRotating = 1;
            }
        }
        if (mKind == 0 || mKind == 3) {
            if (mScripted != 0) {
                mTargetVelocity.x = gKoopaJrRunVelocityXKind03Level0[mFacing];
            } else if (mDamageLevel == 0) {
                mTargetVelocity.x = gKoopaJrRunVelocityXKind03Level0[mFacing];
            } else if (mDamageLevel == 1) {
                mTargetVelocity.x = gKoopaJrRunVelocityXKind03Level1[mFacing];
            } else {
                mTargetVelocity.x = gKoopaJrRunVelocityXKind03Level2[mFacing];
            }
        } else if (mRunSpeedKind == 0) {
            if (mDamageLevel == 0) {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherLow[mFacing];
            } else if (mDamageLevel == 1) {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherLow[mFacing];
            } else {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherMid[mFacing];
            }
        } else if (mRunSpeedKind == 1) {
            if (mDamageLevel == 0) {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherLow[mFacing];
            } else {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherMid[mFacing];
            }
        } else {
            if (mDamageLevel == 0) {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherLow[mFacing];
            } else if (mDamageLevel == 1) {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherMid[mFacing];
            } else {
                mTargetVelocity.x = gKoopaJrRunVelocityXOtherHigh[mFacing];
            }
        }
        RaiseAnimationSpeed(0x200, 0x1000);
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        StartRunSoundAtFrame();
        u32 tileContactFlags = RefreshTileContactsClearVelocityY();
        if ((tileContactFlags & 1) == 0) {
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
            if (mSecondBoundsObjectFound == 0) {
                s32 heightDifference = mPos.y - ((SlotPlayer *) coop_near_player())->mPos.y;  // PORT: coop, was GetObjectBySlot(0)
                if (heightDifference > 0) {
                    mFacingLockTimer = KOOPA_JR_FACING_LOCK_FRAMES;
                } else {
                    mFacingLockTimer = 0;
                }
            }
        }
        if ((tileContactFlags & 4) != 0) {
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        if (TryStartAttack() == 0) {
            if (mKind == 0 || mKind == 3) {
                if (mTargetVelocity.x == mVelocity.x) {
                    SetCurrentFunc(&gKoopaJrGuardEntry);
                    if (mDamageLevel != 2) {
                        mGuardTimer = KOOPA_JR_GUARD_FRAMES;
                    }
                }
            }
            if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrRunTowardPlayerEntry) != 0) {
                if (mRotating != 0) {
                    mSkidding = 1;
                    SetCurrentFunc(&gKoopaJrSlowToStopEntry);
                } else {
                    if (mRunTimer != 0) {
                        mRunTimer = mRunTimer - 1;
                    }
                    if (mRunTimer == 0) {
                        SetCurrentFunc(&gKoopaJrSlowToStopEntry);
                    }
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceSlowToStop() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mTargetVelocity.x = 0;
        if (mKind == 0 || mKind == 3) {
            mSpeedPerCall = gKoopaJrSlowSpeedPerCallKind03[mDamageLevel];
        } else {
            mSpeedPerCall = gKoopaJrSlowSpeedPerCallOther[mDamageLevel];
        }
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        StartRunSoundAtFrame();
        if (mSkidding == 0) {
            LowerAnimationSpeed(0x40);
        }
        u32 tileContactFlags = RefreshTileContactsClearVelocityY();
        if ((tileContactFlags & 1) != 0) {
            if (mSkidding != 0) {
                KeepEmitter227At(mPos.x, mPos.y, mPos.z + 0x10000);
            }
        } else {
            mVelocity.x = 0;
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
        }
        if ((tileContactFlags & 4) != 0) {
            mVelocity.x = 0;
        }
        if (mKind == 0 || mKind == 3) {
            TryFinishRotation(0);
        } else {
            TryFinishRotation(1);
        }
        if (mVelocity.x == 0 && mRotating == 0) {
            SetCurrentFunc(&gKoopaJrReadyEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceJumpStart() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0xf, 0x40000000, 0x800, 0);
        mHoldTimer = 1;
        mVelocity.y = 0;
        mVelocity.x = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gKoopaJrJumpAirborneEntry);
        }
        if (mHoldTimer != 0) {
            mHoldTimer = mHoldTimer - 1;
        } else {
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceJumpAirborne() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0x10, 0x40000000, 0x800, 0);
        mVelocity.y = gKoopaJrJumpVelocityY[mKind];
        if (mKind == 0 || mKind == 3) {
            mVelocity.x = gKoopaJrJumpVelocityXKind03[mFacing];
        } else {
            mVelocity.x = gKoopaJrJumpVelocityXOther[mFacing];
        }
        StartSoundId(SE_EMY_KPJR_JUMP, &mPos);
        mFallAnimationStarted = 0;
        CreateEmitterAt(0xa0, &mPos);
        mPos.x = mPos.x & -0x1000;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        if (mVelocity.y <= -0x2000 && mFallAnimationStarted == 0) {
            mFallAnimationStarted = 1;
            mModel.StartAnimation(0x11, 0x40000000, 0x800, 0);
        }
        AdvancePositionByAngle();
        if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
            SetCurrentFunc(&gKoopaJrJumpLandingEntry);
            StartSoundId(SE_EMY_KPJR_LAND, &mPos);
            CreateEmitterAt(0xa0, &mPos);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceJumpLanding() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0x12, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gKoopaJrReadyEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceProjectileBegin() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        if (mFacing != FACING_RIGHT) {
            mModel.StartAnimation(5, 0x40000000, 0x800, 0);
        } else {
            mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        }
        mThrowEntryActive = 0;
        mVelocity.x = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (TryStartAttack() == 0) {
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetCurrentFunc(&gKoopaJrProjectileHoldEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void KoopaJr::CreateProjectile() {
    if (mProjectileCreated != 0) {
        return;
    }
    KoopaTroopa *koopaTroopa =
        (KoopaTroopa *) CreateWithStartValues(PROCESS_KIND_KOOPA_TROOPA, 0x10000010, &mThrowNodePos, NULL, NULL, NULL);
    if (koopaTroopa != NULL) {
        if (mScripted != 0) {
            koopaTroopa->SetupDirectionAndKind(mFacing, 0);
        } else {
            koopaTroopa->SetupDirectionAndKind(mFacing, mDamageLevel);
        }
        mProjectileId = koopaTroopa->mId;
    }
    mThrowEntryActive = 0;
    mProjectileCreated = 2;
}

BOOL KoopaJr::AdvanceProjectileHold() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        if (mFacing != FACING_RIGHT) {
            mModel.StartAnimation(6, 0, 0x800, 0);
        } else {
            mModel.StartAnimation(3, 0, 0x800, 0);
        }
        mThrowEntryTable.SetupEntryTable(gKoopaEntryTables, 1, 1, 0x1000, 3);
        mProjectileHoldTimer = 0x40;
        mThrowEntryActive = 1;
        mProjectileCreated = 0;
        StartSoundId(SE_EMY_KPJR_CHARGE_V, &mPos);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (TryStartAttack() == 0) {
            if (mProjectileHoldTimer != 0) {
                mProjectileHoldTimer = mProjectileHoldTimer - 1;
            } else {
                SetCurrentFunc(&gKoopaJrProjectileThrowEntry);
            }
        } else if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrGuardEntry) != 0) {
            CreateProjectile();
            mProjectileColliderTimer = 0x1c;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceProjectileThrow() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        if (mFacing != FACING_RIGHT) {
            mModel.StartAnimation(4, 0x40000000, 0x800, 0);
        } else {
            mModel.StartAnimation(1, 0x40000000, 0x800, 0);
        }
        mModel.mFrameIndexCounter.mSpeedPerCall = gKoopaJrThrowFrameSpeeds[mDamageLevel];
        mProjectileId = 0;
        StartSoundId(SE_EMY_KPJR_THROW_V, &mPos);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (TryStartAttack() == 0) {
            if (mProjectileCreated == 0 && ((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) >= 0x4000) {
                CreateProjectile();
                mProjectileColliderTimer = 0x10;
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetCurrentFunc(&gKoopaJrReadyEntry);
                mAttackTimer = 0x40;
            }
        } else if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrGuardEntry) != 0) {
            CreateProjectile();
            mProjectileColliderTimer = 0x1c;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceGuard() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0x13, 0x40000000, gKoopaJrGuardAnimationSpeeds[mDamageLevel], 0);
        mGuardTimer = gKoopaJrGuardTimerStarts[mDamageLevel];
        if (mKind == 0 || mKind == 3) {
            mSpeedPerCall = gKoopaJrGuardSpeedPerCallKind03[mDamageLevel];
            mTargetVelocity.x = 0;
        } else {
            mVelocity.x = 0;
            mTargetVelocity.x = 0;
        }
        mVelocity.y = 0;
        mThrowEntryActive = 0;
        mColliderOffsetX = 0;
        mColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0x7500);
        mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.y, 0xb600);
        mColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0x7500);
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        StartSoundId(SE_EMY_KPJR_GUARD_ON, &mPos);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mKind == 0 || mKind == 3) {
            ApproachTargetVelocityX();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 tileContactFlags = RefreshTileContactsClearVelocityY();
        if ((tileContactFlags & 1) == 0) {
            mVelocity.x = 0;
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        if ((tileContactFlags & 4) != 0) {
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        if (mKind == 0 || mKind == 3) {
            if (mVelocity.x != 0) {
                KeepEmitter227At(mPos.x, mPos.y, mPos.z + 0x10000);
            }
        }
        if (mGuardTimer != 0) {
            mGuardTimer = mGuardTimer - 1;
        }
        s32 roundedFramePosition = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (roundedFramePosition >= 0x3000 && roundedFramePosition <= 0x16000) {
            mFirstGuardEmitterEntry =
                KeepOrAddEmitterEntry(mFirstGuardEmitterEntry, 0x52, mPos, NULL, NULL, NULL, NULL);
            mSecondGuardEmitterEntry =
                KeepOrAddEmitterEntry(mSecondGuardEmitterEntry, 0x53, mPos, NULL, NULL, NULL, NULL);
        }
        mAnimationFrame = roundedFramePosition;
        if (roundedFramePosition >= 0x7000) {
            mKoopaJrNsbva.mAnimationObject->mFrame = 0x2000;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            if (mGuardTimer == 0) {
                SetCurrentFunc(&gKoopaJrGuardEndEntry);
            } else {
                StartSoundIdUnlessRunning(SE_EMY_KPJR_GUARDING, &mPos);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceGuardEnd() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.mFrameIndexCounter.mSpeedPerCall = gKoopaJrGuardEndFrameSpeeds[mKind];
        mModel.mFrameIndexCounter.mFramePosition = mModel.mFrameIndexCounter.GetFrameCount() << 12;
        mGuardRepeatFrame = mModel.mFrameIndexCounter.GetFrameCount() - 0x5000;
        StartSoundId(SE_EMY_KPJR_GUARD_OFF, &mPos);
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        s32 scaledAngleY = MUL_FIXED12_ROUNDED(mRotation.mAngleY, 0x800);
        mColliderOffsetX = MUL_FIXED12_ROUNDED(scaledAngleY, mScale.y);
        mColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0xd000);
        mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.x, 0xb600);
        mColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0xd000);
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    } else {
        if (mKind == 0 || mKind == 3) {
            ApproachTargetVelocityX();
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 tileContactFlags = RefreshTileContactsClearVelocityY();
        if ((tileContactFlags & 1) == 0) {
            mVelocity.x = 0;
            mVelocity.y = 0;
            mPos.x = mPrevPos.x;
            mMainTileContact.RefreshTopContactWithLine();
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        if ((tileContactFlags & 4) != 0) {
            if (mRotating == 0) {
                mFacing = mFacing ^ 1;
                mRotating = 1;
            }
        }
        s32 roundedFramePosition = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        mAnimationFrame = roundedFramePosition;
        BOOL shouldCheckNearest = TRUE;
        if (mDamageLevel == 2) {
            if (mGuardRepeatFrame < roundedFramePosition) {
                shouldCheckNearest = FALSE;
            }
        }
        if (shouldCheckNearest != 0) {
            s32 nearestOffsets[2];
            SlotPlayer *nearestObject = FindNearestSlotObject(&nearestOffsets[0], &nearestOffsets[1]);
            s32 absFirstOffset = nearestOffsets[0];
            if (absFirstOffset < 0) {
                absFirstOffset = -absFirstOffset;
            }
            if (absFirstOffset <= 0x18 &&
                (nearestObject->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) == 0) {
                SetCurrentFunc(&gKoopaJrGuardEntry);
                mModel.mFrameIndexCounter.mFramePosition = mModel.mFrameIndexCounter.GetFrameCount() << 12;
            }
        }
        if (roundedFramePosition < 0x7000) {
            mKoopaJrNsbva.mAnimationObject->mFrame = mDefaultVisibilityFrame;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrGuardEndEntry) != 0) {
                SetCurrentFunc(&gKoopaJrReadyEntry);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceKnockedUp() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mModel.StartAnimation(0xa, 0x40000000, 0x800, 0);
        mCollider.mParams.mSecondCategoryMask =
            mCollider.mParams.mSecondCategoryMask & ~COLLIDER_SECOND_BIT_CARRIED_SLIDING;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mThrowEntryActive = 0;
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gKoopaJrStunnedEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceStunned() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mColliderOffsetX = 0;
        mColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0x7500);
        mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.y, 0xb600);
        mColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0x7500);
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        mStunTimer = 0x100;
        mModel.StartAnimation(9, 0, 0x800, 0);
        mOscillationFrames = 0;
    } else if (mCurrentFuncStep == FUNC_STEP_EXIT) {
        mRotation.mAngleX = 0;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mStunTimer != 0) {
            mStunTimer = mStunTimer - 1;
        }
        if (mStunTimer < 0x40) {
            mOscillationFrames = mOscillationFrames + 1;
            mRotation.mAngleX = mRotation.mAngleX + gKoopaJrOscillationAngleSteps[(mOscillationFrames >> 2) & 1];
        }
        StartSoundIdUnlessRunning(SE_EMY_KPJR_JITABATA, &mPos);
        if (mStunTimer == 0) {
            mCollider.mParams.mSecondCategoryMask =
                mCollider.mParams.mSecondCategoryMask | COLLIDER_SECOND_BIT_CARRIED_SLIDING;
            s32 scaledAngleY = MUL_FIXED12_ROUNDED(mRotation.mAngleY, 0x800);
            mColliderOffsetX = MUL_FIXED12_ROUNDED(scaledAngleY, mScale.y);
            mColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0xd000);
            mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.x, 0xb600);
            mColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0xd000);
            mCollider.mParams.mOffsetX = mColliderOffsetX;
            mCollider.mParams.mOffsetY = mColliderOffsetY;
            mCollider.mParams.mHalfWidth = mColliderHalfWidth;
            mCollider.mParams.mHalfHeight = mColliderHalfHeight;
            SetCurrentFunc(&gKoopaJrGuardEntry);
        }
        mStunnedEmitterEntry = KeepOrAddEmitterEntry(mStunnedEmitterEntry, 0x54, mPos, NULL, NULL, NULL, NULL);
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceHurtAfterStomp() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(8, 0, 0x800, 0);
        mAnimationSpeed = 0x800;
        mPlayerReleaseTimer = KOOPA_JR_PLAYER_RELEASE_FRAMES;
        if (mKind == 0 || mKind == 3) {
            mHurtTimer = 0x60;
        } else {
            mHurtTimer = 0x40;
        }
        mIsFogEnabled = 1;
        mFlashIntervalTimer = 0x20;
        mFlashToggle = 0;
        mOscillationFrames = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mPlayerReleaseTimer != 0) {
            mPlayerReleaseTimer = mPlayerReleaseTimer - 1;
            if (mPlayerReleaseTimer == 1) {
                SlotPlayer *stomperObject = GetObjectBySlot(mStomperSlot);
                stomperObject->EnterDefaultAction();
                stomperObject->TryJumpWithSpeed(stomperObject->mPowerRecord->mJumpSpeed + 0x580, 0, 1, 1, 0);
                Vector *stomperPosPtr = &stomperObject->mPos;
                Vector stomperPos(*stomperPosPtr);
                s32 heightOffset = MUL_FIXED12_ROUNDED(mScale.y, 0xea00);
                s32 stomperX = stomperPos.x;
                s32 newMoveSpeed = mStomperSpeed >> 2;
                s32 stomperZ = stomperPos.z;
                s32 absStomperSpeed = newMoveSpeed < 0 ? -newMoveSpeed : newMoveSpeed;
                if (absStomperSpeed < 0x1000) {
                    if (stomperX < mPos.x) {
                        newMoveSpeed = -0x1000;
                    } else {
                        newMoveSpeed = 0x1000;
                    }
                }
                stomperObject->mMoveSpeed = newMoveSpeed;
                stomperObject->mVelocity.x = newMoveSpeed;
                stomperObject->mPos.SetComponents(stomperX, mPos.y + heightOffset, stomperZ);
            }
        }
        if (mHurtTimer != 0) {
            mHurtTimer = mHurtTimer - 1;
            u16 oscillationThreshold = 0x40;
            if ((u32) (mKind - 1) <= 1) {
                oscillationThreshold = 0x30;
            }
            if (mHurtTimer < oscillationThreshold) {
                mOscillationFrames = mOscillationFrames + 1;
                mRotation.mAngleX = mRotation.mAngleX + gKoopaJrOscillationAngleSteps[(mOscillationFrames >> 2) & 1];
                LowerAnimationSpeed(0x40);
            }
        } else {
            if (mDamage >= 0x90) {
                mRotation.mAngleX = 0;
                SetCurrentFunc(&gKoopaJrDefeatGroundContactsEntry);
            } else {
                mRotation.mAngleX = 0;
                mCollider.mParams.mSecondCategoryMask =
                    mCollider.mParams.mSecondCategoryMask | COLLIDER_SECOND_BIT_CARRIED_SLIDING;
                mCollider.AddToColliderList();
                SetCurrentFunc(&gKoopaJrGuardEntry);
            }
            if (mDamageLevel != 2) {
                mGuardTimer = KOOPA_JR_GUARD_FRAMES;
            }
        }
        if (mPlayerReleaseTimer <= 1) {
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceAnimationThenReady() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0xb, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mCollider.mParams.mSecondCategoryMask =
            mCollider.mParams.mSecondCategoryMask | COLLIDER_SECOND_BIT_CARRIED_SLIDING;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gKoopaJrReadyEntry);
            mAttackTimer = 0x20;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceDefeatGroundContacts() {
    u8 finished;
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0x6000;
        mCollider.RemoveFromColliderList();
        mSpinAngle = 0;
        mEndStep = KOOPA_JR_DEFEAT_STEP_FULL_SPIN;
        mUnk_5b8 = 0;
        mGroundContactCount = 0;
        mThrowEntryActive = 0;
        if (mKoopaJrNsbva.mAnimationObject->mFrame == 0x2000) {
            mKoopaJrNsbva.mAnimationObject->mFrame = mDefaultVisibilityFrame;
        }
        if (mScripted == 0) {
            gSharedSlotIndex = GetObjectBySlot(gCurrentSlot)->mOwnerSlot;
            gCourseEndFlags = gCourseEndFlags | (1 << gSharedSlotIndex);
        }
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        mSpinAngle = mSpinAngle + 0x1000;
        finished = 0;
        if (mSpinAngle >= 0x10000) {
            mSpinAngle = 0x10000;
        }
        if (mEndStep == KOOPA_JR_DEFEAT_STEP_FULL_SPIN) {
            if (mSpinAngle >= 0x10000) {
                mEndStep = KOOPA_JR_DEFEAT_STEP_BOUNCE;
                mModel.StartAnimation(0xc, 0x40000000, 0x800, 0);
            }
        } else if (mEndStep == KOOPA_JR_DEFEAT_STEP_BOUNCE) {
            if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
                if (mGroundContactCount == 0) {
                    mVelocity.y = 0x3000;
                } else if (mGroundContactCount == 1) {
                    mVelocity.y = 0x1000;
                } else {
                    mVelocity.y = 0x800;
                    mEndStep = KOOPA_JR_DEFEAT_STEP_UNTIL_ANIMATION_END;
                    mModel.mFrameIndexCounter.ReplaceClampBits(0x40000000);
                }
                if (mScripted != 0) {
                    mEndStep = KOOPA_JR_DEFEAT_STEP_HOLD_THEN_END;
                    SetAttackRaised(1);
                    mHoldTimer = KOOPA_JR_DEFEAT_HOLD_FRAMES;
                    mRotationOffset.mY = 0xe000;
                }
                StartSoundId(SE_EMY_KPJR_LAND, &mPos);
                CreateEmitterAt(0x51, &mPos);
                mGroundContactCount = mGroundContactCount + 1;
            }
        } else if (mEndStep == KOOPA_JR_DEFEAT_STEP_UNTIL_ANIMATION_END) {
            if ((RefreshTileContactsClearVelocityY() & 1) != 0) {
                if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                    finished = 1;
                }
            }
        } else {
            if (mFacing == FACING_RIGHT) {
                mRotation.mAngleX = mRotation.mAngleX + 0x1000;
            } else {
                mRotation.mAngleX = mRotation.mAngleX - 0x1000;
            }
            if (mHoldTimer != 0) {
                mHoldTimer = mHoldTimer - 1;
            }
            if (mHoldTimer == 0) {
                mVisible = 0;
                RequestEnd();
                StartShakeOnMatchingSlots(6, mContainingRectId);
            }
        }
        if (finished != 0) {
            SetCurrentFunc(&gKoopaJrUntilPlayerSignalEntry);
        }
        if (mEndStep != KOOPA_JR_DEFEAT_STEP_HOLD_THEN_END) {
            mRotation.mAngleX = mSpinAngle;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceUntilPlayerSignal() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mSkipBoundsClamp = 1;
        gIsExecuteHoldActive = 1;
        if (mScripted == 0) {
            SlotPlayer *currentSlotObject = GetCurrentSlotObject();
            currentSlotObject->mMotionFlags = currentSlotObject->mMotionFlags | PLAYER_FLAG_POWER_CHANGE_SURPRISE;
            gCourseEndFlags = gCourseEndFlags | COURSE_END_SLOT_BITS;
        }
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mScripted != 0) {
            return TRUE;
        }
        if ((gCourseEndFlags & 0x80000) != 0) {
            SetCurrentFunc(&gKoopaJrAnimationAfterSignalEntry);
        }
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceAnimationAfterSignal() {
    {
        Vector aimNodePos = mAimNodePos;
        SetAimPosFromVector(&aimNodePos);
    }
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mAttackTimer = KOOPA_JR_AFTER_SIGNAL_WAIT_FRAMES;
        mEndStep = KOOPA_JR_AFTER_SIGNAL_STEP_WAIT;
        gCourseSceneFlags = gCourseSceneFlags | COURSE_SCENE_FLAG_COUNTER_OFFSET;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mAttackTimer != 0) {
            mAttackTimer = mAttackTimer - 1;
        }
        if (mEndStep == KOOPA_JR_AFTER_SIGNAL_STEP_WAIT) {
            if (mAttackTimer == 0) {
                mModel.StartAnimation(0xd, 0x40000000, 0x1000, 0);
                mEndStep = KOOPA_JR_AFTER_SIGNAL_STEP_ANIMATION_END;
                StartSoundId(SE_EMY_KPJR_UH, &mPos);
            }
        } else {
            if (((mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000) == 0x34000) {
                StartSoundId(SE_EMY_KPJR_PURUPURU, &mPos);
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                BOOL angleDiffers = FALSE;
                if (mRotation.mAngleY != gFacingAngleY[0]) {
                    angleDiffers = 1;
                }
                if (angleDiffers == 0) {
                    SetCurrentFunc(&gKoopaJrExitJumpStartEntry);
                } else {
                    SetCurrentFunc(&gKoopaJrRotateToFaceRightEntry);
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceRotateToFaceRight() {
    {
        Vector aimNodePos = mAimNodePos;
        SetAimPosFromVector(&aimNodePos);
    }
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mFacing = FACING_RIGHT;
        mRotating = 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (TryFinishRotation(1) != 0) {
            SetCurrentFunc(&gKoopaJrExitJumpStartEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceExitJumpStart() {
    {
        Vector aimNodePos = mAimNodePos;
        SetAimPosFromVector(&aimNodePos);
    }
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(0xf, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mEdgeZoomOff = 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(&gKoopaJrJumpOutOfViewEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceJumpOutOfView() {
    BoundsRect bounds;
    {
        Vector aimNodePos = mAimNodePos;
        SetAimPosFromVector(&aimNodePos);
    }
    SetAimRequested(1);
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0x4000;
        mVelocity.y = 0x7000;
        mModel.StartAnimation(0x10, 0x40000000, 0x800, 0);
        mFallAnimationStarted = 0;
        StartSoundId(SE_EMY_KPJR_JUMP, &mPos);
        StartSoundId(SE_EMY_KPJR_THROW_V, &mPos);
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        if (mVelocity.y <= -0x2000 && mFallAnimationStarted == 0) {
            mFallAnimationStarted = 1;
            mModel.StartAnimation(0x11, 0x40000000, 0x800, 0);
        }
        AdvancePositionByAngle();
        bounds.mOffsetX = 0;
        bounds.mOffsetY = mBoundsOffset.mY << 12;
        bounds.mHalfWidth = 0x10000;
        bounds.mHalfHeight = mViewBoundsSize.mY << 11;
        if (IsBoundsOutsideView(&mPos, &bounds, gCurrentSlot) != 0) {
            mVisible = 0;
            SetCurrentFunc(&gKoopaJrEndAfterTimerEntry);
            gIsExecuteHoldActive = 0;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceEndAfterTimer() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mFirstTimer = 0x10;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mFirstTimer == 0) {
            gSharedSlotIndex = GetObjectBySlot(gCurrentSlot)->mOwnerSlot;
            RequestEnd();
            gScreenTransitionHolder.mScreenTransition.mPlacementKind =
                TRANSITION_PLACEMENT_SLOT_TILE_ALIGNED;
            RequestFadeOutByFlags(1);
        }
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceRunOffAndEnd() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mEndStep = KOOPA_JR_RUN_OFF_STEP_FIRST_WAIT;
        mModel.StartAnimation(7, 0, 0x2000, 0);
        mAttackTimer = KOOPA_JR_RUN_OFF_FIRST_WAIT_FRAMES;
        mKoopaJrNsbva.mAnimationObject->mFrame = 0x1000;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mEndStep == KOOPA_JR_RUN_OFF_STEP_FIRST_WAIT) {
            if (mAttackTimer != 0) {
                mAttackTimer = mAttackTimer - 1;
            }
            if (mAttackTimer == 0) {
                mEndStep = KOOPA_JR_RUN_OFF_STEP_SECOND_WAIT;
                mAttackTimer = KOOPA_JR_RUN_OFF_SECOND_WAIT_FRAMES;
            }
        } else if (mEndStep == KOOPA_JR_RUN_OFF_STEP_SECOND_WAIT) {
            if (mAttackTimer != 0) {
                mAttackTimer = mAttackTimer - 1;
            }
            if (mAttackTimer == 0) {
                mEndStep = KOOPA_JR_RUN_OFF_STEP_MOVE;
            }
        } else {
            AdvanceVelocityY();
            AdvancePositionByAngle();
            BoundsRect bounds;
            bounds.mOffsetX = 0;
            bounds.mOffsetY = mBoundsOffset.mY << 12;
            bounds.mHalfWidth = 0x10000;
            bounds.mHalfHeight = mViewBoundsSize.mY << 11;
            if (IsBoundsOutsideView(&mPos, &bounds, gCurrentSlot) != 0) {
                mVisible = 0;
                RequestEnd();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL KoopaJr::AdvanceDefeatedFlightState() {
    mRotation.mAngleX = mRotation.mAngleX + 0x300;
    AdvanceVelocityY();
    AdvancePosByVelocity();
    mModel.mFrameIndexCounter.AdvanceFrame();
    if (IsOutsideView() != 0) {
        mVisible = 0;
        mBehaviorState = 0;
        SetCurrentFunc(&gKoopaJrEndAfterTimerEntry);
    }
    return TRUE;
}

void KoopaJr::SetRenderObjectUser(void *user) {
    mModel.mRenderObject.mPtrUser = user;
}

void WriteKoopaJrNodeRotationY(NNSG3dRS *renderState) {
    if (renderState->mC[1] != 7) {
        return;
    }
    KoopaJr *koopaJr = (KoopaJr *) renderState->mRenderObj->mPtrUser;
    if (koopaJr == NULL) {
        return;
    }
    if (koopaJr->mAimActive == 0) {
        return;
    }
    renderState->mJntAnmResult->mFlag = renderState->mJntAnmResult->mFlag & ~2;
    WriteRotationMatrixY(&gScratchMatrix, koopaJr->mAimRotation);
    CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
}

void KoopaJr::SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback) {
    mModel.SetRenderObjectCallback(renderCallback, NULL, 6, 2);
}

BOOL KoopaJr::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *nsbmdData = FindSlotFileData(FILE_ENEMY_KOOPA_JR_NSBMD);
    NNSG3dResFileHeader *nsbcaData = FindSlotFileData(FILE_ENEMY_KOOPAJR_NSBCA);
    if (mModel.TryInitModelAndAnm(nsbmdData, nsbcaData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *nsbvaData = FindSlotFileData(FILE_ENEMY_KOOPA_JR_NSBVA);
    return ((AnimationHolder *) &mKoopaJrNsbva)->InitAnimationObject(&mModel.mRenderObject, nsbvaData, 0, NULL) != 0;
}

s32 KoopaJr::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xc0, gProcessHeap) == 0) {
        return FALSE;
    }
    SetRenderObjectCallback(WriteKoopaJrNodeRotationY);
    SetRenderObjectUser(this);
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    u32 parameterBits = mCreationParam;
    mEdgeZoomOff = parameterBits & 0xf;
    mKind = (parameterBits >> 4) & 0xf;
    mEndIntroOnFlag = (parameterBits >> 28) & 0xf;
    mScripted = (parameterBits >> 24) & 0xf;
    mRunSpeedKind = (parameterBits >> 8) & 0xf;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mUnk_58c = gKoopaJrUnreadMemberValueByKind[mKind];
    mDefaultVisibilityFrame = gKoopaJrDefaultVisibilityFrames[mKind];
    mKoopaJrNsbva.mAnimationObject->mFrame = mDefaultVisibilityFrame;
    mMainTileContact.SetBoundsFromObject(this, &gKoopaJrBoundsRecord, NULL, &gKoopaJrSideBounds, NULL);
    mCollider.SetupCollider(this, &gKoopaJrColliderParams, 0);
    s32 scaledAngleY = MUL_FIXED12_ROUNDED(mRotation.mAngleY, 0x800);
    mColliderOffsetX = MUL_FIXED12_ROUNDED(scaledAngleY, mScale.x);
    mColliderOffsetY = MUL_FIXED12_ROUNDED(mScale.y, 0xd000);
    mColliderHalfWidth = MUL_FIXED12_ROUNDED(mScale.x, 0xb600);
    mColliderHalfHeight = MUL_FIXED12_ROUNDED(mScale.y, 0xd000);
    mCollider.AddToColliderList();
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
    mEndBoundsSize.mX = 0x20;
    mEndBoundsSize.mY = 0x20;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x20;
    mViewBoundsSize.mX = 0x40;
    mViewBoundsSize.mY = 0x40;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x12000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = -0x1000;
    mCenterOffset.x = 0;
    mCenterOffset.y = 0x10000;
    mCenterOffset.z = 0;
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = 0x2000;
    mTargetVelocity.y = -0x4000;
    mTargetVelocity.z = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mAlwaysInView = 1;
    mUnk_57e = 0;
    mProjectileColliderTimer = 0;
    mUnk_57c = 0;
    mDamage = 0;
    mUnk_568 = 0;
    mAttackTableIndex = 0;
    mSecondBoundsObjectFound = 0;
    mFacingLockTimer = 0;
    mGroundPoundCount = 0;
    mStompCount = 0;
    mAnimationFrame = 0;
    mGiantContactResult = 0;
    mJumpBeforeRun = 0;
    mAimActive = 0;
    mAimRotation = -0x3000;
    mStunnedEmitterEntry = 0;
    mFirstGuardEmitterEntry = 0;
    mSecondGuardEmitterEntry = 0;
    mSkipBoundsClamp = 0;
    mFirstBoundsObjectId = 0;
    mSecondBoundsObjectId = 0;
    if (mScripted == 0) {
        mCollider.mParams.mCategoryMask = mCollider.mParams.mCategoryMask & ~0x80;
        mCollider.mParams.mSecondCategoryMask = mCollider.mParams.mSecondCategoryMask & ~2;
        SetCurrentFunc(&gKoopaJrIntroEntry);
    } else {
        mFlags = 0x80;
        mUnk_2c8 = 0;
        mPos.z = 0xc0000;
        mFirstFlagHandle = 0;
        mSecondFlagHandle = 0;
        SetCurrentFunc(&gKoopaJrReadyEntry);
    }
    mAttackTimer = 0;
    mIsExecuteHoldSkipped = 1;
    mPendingReactions = 1;
    return TRUE;
}

BOOL KoopaJr::AdvanceNormalState() {
    if (mUnk_57e != 0) {
        mUnk_57e = mUnk_57e - 1;
    }
    if (mKnockBackTimer != 0) {
        mKnockBackTimer = mKnockBackTimer - 1;
    }
    if (mFlashIntervalTimer != 0) {
        mFlashIntervalTimer = mFlashIntervalTimer - 1;
    }
    if (mFlashRemaining != 0) {
        mFlashRemaining = mFlashRemaining - 1;
        if (mFlashRemaining == 1) {
            mIsFogEnabled = 0;
        }
        UpdateFlash();
    }
    if (mProjectileColliderTimer != 0) {
        mProjectileColliderTimer = mProjectileColliderTimer - 1;
        if (mProjectileColliderTimer == 1) {
            mProjectileColliderTimer = 0;
            KoopaTroopa *projectileObject = (KoopaTroopa *) FindObjectById(mProjectileId);
            if (projectileObject != NULL) {
                projectileObject->SetColliderFlag();
            }
        }
    }
    if (mScripted != 0 && mFirstFlagHandle != 0) {
        u32 flagIndex = mFirstFlagHandle - 1;
        u64 flags = gFlags;
        if ((flags & (1ULL << flagIndex)) != 0) {
            mEdgeZoomOff = 1;
            SetCurrentFunc(&gKoopaJrRunOffAndEndEntry);
        }
    }
    AdvanceCurrentFuncOrDefault();
    if (mScripted != 0) {
        ClampPosXToFixedBounds();
    } else {
        ClampPosXToObjectBounds();
    }
    KoopaJrFn *currentFuncEntry = mCurrentFuncEntry;
    BOOL isCurrentReadyEntry = IsFuncEntryEqual(currentFuncEntry, &gKoopaJrReadyEntry);
    if (isCurrentReadyEntry != 0 || IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpThenRunEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrRunAtFixedSpeedEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrRunTowardPlayerEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrSlowToStopEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpStartEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpAirborneEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrJumpLandingEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrProjectileBeginEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrProjectileHoldEntry) != 0 ||
        IsFuncEntryEqual(currentFuncEntry, &gKoopaJrProjectileThrowEntry) != 0 || isCurrentReadyEntry != 0) {
        mAimActive = 1;
        RefreshAimRotation();
    } else {
        mAimActive = 0;
        mAimRotation = -0x3000;
    }
    if (IsFuncEntryEqual(mCurrentFuncEntry, &gKoopaJrIntroEntry) == 0 && mEdgeZoomOff == 0) {
        RequestEdgeZoom(mPos.x);
        mUnk_568 = mUnk_568 & ~4;
    }
    return TRUE;
}

void KoopaJr::RefreshNodePositionsAfterDraw() {
    Vector nodePos;
    if (mFacing != FACING_RIGHT) {
        mModel.TryGetNodePosition(3, &nodePos);
    } else {
        mModel.TryGetNodePosition(6, &nodePos);
    }
    mModel.TryGetNodePosition(7, &mAimNodePos);
    u16 shouldAddThrowEntry = mThrowEntryActive;
    if (shouldAddThrowEntry == 0) {
        if (mProjectileCreated == 2) {
            mProjectileCreated -= 1;
            shouldAddThrowEntry = 1;
        }
    }
    if (shouldAddThrowEntry != 0) {
        RotationCenter rotationCenter;
        rotationCenter.mCenterX = 0;
        rotationCenter.mCenterY = -0x16;
        PlaneVector entryScale;
        entryScale.mX = 0x1000;
        entryScale.mY = 0x1000;
        mThrowEntryTable.AddCurrentRowMainOamEntries(mThrowNodePos.x, mThrowNodePos.y, mFacing, 0, 3, &entryScale,
                                                     mRotation.mAngleX, &rotationCenter, 0);
    }
    mThrowNodePos.x = nodePos.x;
    mThrowNodePos.y = nodePos.y;
    mThrowNodePos.z = nodePos.z;
}

void KoopaJr::NotifyEndRequested() {}

s32 KoopaJr::Release() {
    return TRUE;
}

Process *CreateKoopaJrObject(Vector &pos) {
    return CreateWithStartValues(PROCESS_KIND_KOOPA_JR, 0x1000000, &pos, NULL, NULL, NULL);
}

KoopaJrFn gKoopaJrGuardEndEntry;
KoopaJrFn gKoopaJrKnockedUpEntry;
KoopaJrFn gKoopaJrDefeatGroundContactsEntry;
KoopaJrFn gKoopaJrStunnedEntry;
KoopaJrFn gKoopaJrHurtAfterStompEntry;
KoopaJrFn gKoopaJrAnimationThenReadyEntry;
KoopaJrFn gKoopaJrUntilPlayerSignalEntry;
KoopaJrFn gKoopaJrRotateToFaceRightEntry;
KoopaJrFn gKoopaJrExitJumpStartEntry;
KoopaJrFn gKoopaJrEndAfterTimerEntry;
KoopaJrFn gKoopaJrJumpThenRunEntry;
KoopaJrFn gKoopaJrRunOffAndEndEntry;
KoopaJrFn gKoopaJrProjectileBeginEntry;
KoopaJrFn gKoopaJrProjectileThrowEntry;
KoopaJrFn gKoopaJrJumpStartEntry;
KoopaJrFn gKoopaJrIntroEntry;
KoopaJrFn gKoopaJrJumpOutOfViewEntry;
KoopaJrFn gKoopaJrRunTowardPlayerEntry;
KoopaJrFn gKoopaJrGuardEntry;
KoopaJrFn gKoopaJrAnimationAfterSignalEntry;
KoopaJrFn gKoopaJrReadyEntry;
KoopaJrFn gKoopaJrJumpLandingEntry;
KoopaJrFn gKoopaJrRunAtFixedSpeedEntry;
KoopaJrFn gKoopaJrJumpAirborneEntry;
KoopaJrFn gKoopaJrProjectileHoldEntry;
KoopaJrFn gKoopaJrSlowToStopEntry;

struct Init {
    Init() {
        const KoopaJrFn &advanceJumpStart = &KoopaJr::AdvanceJumpStart;
        const KoopaJrFn &advanceJumpLanding = &KoopaJr::AdvanceJumpLanding;
        const KoopaJrFn &advanceGuard = &KoopaJr::AdvanceGuard;
        const KoopaJrFn &advanceProjectileHold = &KoopaJr::AdvanceProjectileHold;
        const KoopaJrFn &advanceSlowToStop = &KoopaJr::AdvanceSlowToStop;
        const KoopaJrFn &advanceRotateToFaceRight = &KoopaJr::AdvanceRotateToFaceRight;
        const KoopaJrFn &advanceExitJumpStart = &KoopaJr::AdvanceExitJumpStart;
        const KoopaJrFn &advanceRunTowardPlayer = &KoopaJr::AdvanceRunTowardPlayer;
        const KoopaJrFn &advanceJumpThenRun = &KoopaJr::AdvanceJumpThenRun;
        const KoopaJrFn &advanceKnockedUp = &KoopaJr::AdvanceKnockedUp;
        const KoopaJrFn &advanceAnimationThenReady = &KoopaJr::AdvanceAnimationThenReady;
        const KoopaJrFn &advanceHurtAfterStomp = &KoopaJr::AdvanceHurtAfterStomp;
        const KoopaJrFn &advanceUntilPlayerSignal = &KoopaJr::AdvanceUntilPlayerSignal;
        const KoopaJrFn &advanceProjectileBegin = &KoopaJr::AdvanceProjectileBegin;
        const KoopaJrFn &advanceAnimationAfterSignal = &KoopaJr::AdvanceAnimationAfterSignal;
        const KoopaJrFn &advanceEndAfterTimer = &KoopaJr::AdvanceEndAfterTimer;
        const KoopaJrFn &advanceIntro = &KoopaJr::AdvanceIntro;
        const KoopaJrFn &advanceRunOffAndEnd = &KoopaJr::AdvanceRunOffAndEnd;
        const KoopaJrFn &advanceRunAtFixedSpeed = &KoopaJr::AdvanceRunAtFixedSpeed;
        const KoopaJrFn &advanceStunned = &KoopaJr::AdvanceStunned;
        const KoopaJrFn &advanceGuardEnd = &KoopaJr::AdvanceGuardEnd;
        const KoopaJrFn &advanceJumpAirborne = &KoopaJr::AdvanceJumpAirborne;
        const KoopaJrFn &advanceDefeatGroundContacts = &KoopaJr::AdvanceDefeatGroundContacts;
        const KoopaJrFn &advanceJumpOutOfView = &KoopaJr::AdvanceJumpOutOfView;
        const KoopaJrFn &advanceReady = &KoopaJr::AdvanceReady;
        const KoopaJrFn &advanceProjectileThrow = &KoopaJr::AdvanceProjectileThrow;
        gKoopaJrIntroEntry = advanceIntro;
        gKoopaJrReadyEntry = advanceReady;
        gKoopaJrJumpThenRunEntry = advanceJumpThenRun;
        gKoopaJrRunAtFixedSpeedEntry = advanceRunAtFixedSpeed;
        gKoopaJrRunTowardPlayerEntry = advanceRunTowardPlayer;
        gKoopaJrSlowToStopEntry = advanceSlowToStop;
        gKoopaJrJumpStartEntry = advanceJumpStart;
        gKoopaJrJumpAirborneEntry = advanceJumpAirborne;
        gKoopaJrJumpLandingEntry = advanceJumpLanding;
        gKoopaJrProjectileBeginEntry = advanceProjectileBegin;
        gKoopaJrProjectileHoldEntry = advanceProjectileHold;
        gKoopaJrProjectileThrowEntry = advanceProjectileThrow;
        gKoopaJrGuardEntry = advanceGuard;
        gKoopaJrGuardEndEntry = advanceGuardEnd;
        gKoopaJrKnockedUpEntry = advanceKnockedUp;
        gKoopaJrStunnedEntry = advanceStunned;
        gKoopaJrHurtAfterStompEntry = advanceHurtAfterStomp;
        gKoopaJrAnimationThenReadyEntry = advanceAnimationThenReady;
        gKoopaJrDefeatGroundContactsEntry = advanceDefeatGroundContacts;
        gKoopaJrAnimationAfterSignalEntry = advanceAnimationAfterSignal;
        gKoopaJrUntilPlayerSignalEntry = advanceUntilPlayerSignal;
        gKoopaJrRotateToFaceRightEntry = advanceRotateToFaceRight;
        gKoopaJrExitJumpStartEntry = advanceExitJumpStart;
        gKoopaJrJumpOutOfViewEntry = advanceJumpOutOfView;
        gKoopaJrEndAfterTimerEntry = advanceEndAfterTimer;
        gKoopaJrRunOffAndEndEntry = advanceRunOffAndEnd;
    }
};

static Init sInit;

static u8 sUnreadByte;
