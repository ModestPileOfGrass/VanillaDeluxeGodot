#include "ov016/sand_worm.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "main/smoothed_value.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "ov010/segment_chain.h"
#include "ov010/rotated_strip.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "main/model_render.h"
#include "ov010/common.h"
#include "ov015/boss_packun.h"
#include "ov015/koopa_key_loader.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/tile_contact_find.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "matrix_4x3_basic_2.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "model_material_set.h"
#include "main/sound_ids.h"
#include "func_step.h"

#define SAND_WORM_SQUASH_STEP_FLATTEN 0
#define SAND_WORM_SQUASH_STEP_HOLD 1
#define SAND_WORM_SQUASH_STEP_RESTORE 2

#define SAND_WORM_SQUASH_HOLD_FRAMES 0x20

const s16 gSandWormFlipLimitFacingZero[2] = {0, -20480};
const s16 gSandWormFlipPerCallFacingNonZero[2] = {-1024, 0x400};
const s16 gSandWormFlipLimitFacingNonZero[2] = {0, 0x5000};
const u8 gSandWormSoundVolumes[4] = {0x7f, 0x46, 0x28, 0};
const s16 gSandWormFlipPerCallFacingZero[2] = {0x400, -1024};
const u16 gSandWormPartialRiseHoldTimers[4] = {0x60, 0x30, 0x20, 0};
const u16 gSandWormPartialKindHoldTimers[4] = {0, 0x10, 8, 0};
const u16 gSandWormSubmergeHoldTimers[4] = {0x80, 0x60, 0x40, 0};
const s32 gSandWormBlueShellEmitterOffsetX[2] = {-32768, 0x8000};
const s32 gSandWormGiantEmitterOffsetX[2] = {0x8000, -32768};
const u8 gSandWormRiseChoiceAboveLevel1[8] = {2, 1, 0, 2, 1, 0, 2, 1};
const s32 gSandWormKnockBackX[2] = {0x2000, -8192};
const s32 gSandWormStopThenSubmergeVelocityX[2] = {0x4000, -16384};
const u8 gSandWormRiseChoiceLevel1[8] = {2, 1, 0, 2, 1, 0, 2, 1};
const Vec3 gSandWormFirstPartNodeOffset = {0xa000, 0x2000, 0};
const Vec3 gSandWormFourthPartNodeOffset = {0xa000, 0x2000, 0};
const Vec3 gSandWormSecondPartNodeOffset = {0xa000, 0x2000, 0};
const Vec3 gSandWormAimNodeOffset = {0xa000, 0x2000, 0};
const s32 gSandWormScoreByDamageLevel[3] = {4, 5, 6};
const Vec3 gSandWormThirdPartNodeOffset = {0xa000, 0x2000, 0};
const ColliderParams gSandWormColliderParams = {0, 0, 0, 0, 4, 0, 0x93, 0xfffe, 0, ResolveEnemyOrPlayerContact};

static inline BOOL IsValueEqual(s32 firstValue, s32 secondValue) {
    return firstValue == secondValue;
}

static inline BOOL func_ov016_02131b38_inline(s32 firstValue, s32 secondValue) {
    return firstValue == secondValue;
}

Process *CreateSandWorm() {
    return new SandWorm();
}

BOOL LoadSandWormFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAND_WORM_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAND_WORM_NSBVA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_SANDOBOSSJIMEN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_I_SANDOBOSS_ISHI_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SAND_WORM_NSBCA, 0);
    LoadKoopaKeyNsbmd();
    return TRUE;
}

BOOL SandWorm::SetCurrentFunc(SandWormFn *newFuncEntry) {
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

void SandWorm::AdvanceCurrentFuncOrDefault() {
    if (mCurrentFuncEntry == NULL) {
        SetCurrentFunc(&gSandWormUntilFlagFuncEntry);
    }
    (this->*(*mCurrentFuncEntry))();
}

void SandWorm::UpdateFlash() {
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

BOOL SandWorm::StartHurtOrDefeat(s32 isProjectileHit) {
    if (mDamage >= 0x96) {
        SetCurrentFunc(&gSandWormDefeatFuncEntry);
        s32 aimNodeHeight = mAimNodePos.y - mPos.y;
        if (aimNodeHeight < 0) {
            aimNodeHeight = -aimNodeHeight;
        }
        AddScoreAtOffsetUnlessTwoSlots(6, 0, aimNodeHeight + 0x18000, mOwnerSlot);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x10;
        RemovePartColliders();
        return TRUE;
    }
    if (isProjectileHit == 0) {
        SetCurrentFunc(&gSandWormFallToHiddenFuncEntry);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x20;
        RemovePartColliders();
    }
    return FALSE;
}

void SandWorm::ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject) {}

void SandWorm::DamageOrKnockBackPlayer(SlotPlayer *slotPlayer) {
    if (GetBlueShellSlideKind(slotPlayer) == 1) {
        if (mKnockBackTimer != 0) {
            return;
        }
        u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        PlaneVector knockBack;
        knockBack.mX = gSandWormKnockBackX[nearestHorizontalSignBit];
        knockBack.mY = 0x2000;
        slotPlayer->KnockBackOrNudgeLight(&knockBack);
        mKnockBackTimer = 10;
        Vector emitterPosition;
        Vector *pos = &slotPlayer->mPos;
        emitterPosition.x = pos->x;
        emitterPosition.y = pos->y;
        emitterPosition.z = pos->z;
        emitterPosition.x = emitterPosition.x + gSandWormBlueShellEmitterOffsetX[nearestHorizontalSignBit];
        emitterPosition.y = emitterPosition.y + 0x8000;
        emitterPosition.z = 0x200000;
        CreateEmitterAt(0x56, &emitterPosition);
        CreateEmitterAt(0x57, &emitterPosition);
    } else {
        slotPlayer->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void SandWorm::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (collider == &mCollider) {
        mStompSoundId = 0x6e;
        if (mRiseTimer != 0) {
            mStompSoundId = -1;
        }
        s8 playerPower = reactiveObject->mPower;
        if (IsValueEqual(playerPower, 3)) {
            mOwnerSlot = reactiveObject->mOwnerSlot;
            RequestStomp(reactiveObject);
            if (ResolveStompContact(collider, 0x480, 1, 1) != 0) {
                mGiantContactResult = 1;
            } else {
                mGiantContactResult = 2;
            }
            return;
        }
        u32 isPowerFourGroundPoundDive = 0;
        if (IsValueEqual(playerPower, 4)) {
            if ((reactiveObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                isPowerFourGroundPoundDive = 1;
            }
            mStompSoundId = -1;
        }
        s32 stompContactResult = ResolveStompContact(collider, 0x480, 1, 1);
        if (stompContactResult != 0) {
            if (stompContactResult != 2) {
                if (isPowerFourGroundPoundDive != 0) {
                    Vector reactiveObjectPosition;
                    Vector *pos = &reactiveObject->mPos;
                    reactiveObjectPosition.x = pos->x;
                    reactiveObjectPosition.y = pos->y;
                    reactiveObjectPosition.z = pos->z;
                    {
                        Vector emitterPosition;
                        emitterPosition.x = reactiveObjectPosition.x;
                        emitterPosition.y = reactiveObjectPosition.y;
                        emitterPosition.z = reactiveObjectPosition.z + 0x40000;
                        CreateEmitterAt(0xe2, &emitterPosition);
                    }
                    StartSoundId(SE_EMY_KURIBO_FUMU, &mPos);
                }
                RequestStomp(reactiveObject);
                mStomperSlot = reactiveObject->mOwnerSlot;
            } else {
                StartSoundId(SE_PLY_JUMP_3, &mPos);
            }
        } else {
            DamageOrKnockBackPlayer(reactiveObject);
        }
    } else {
        if (IsValueEqual(reactiveObject->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            RequestStomp(reactiveObject);
            mGiantContactResult = 2;
        } else {
            DamageOrKnockBackPlayer(reactiveObject);
        }
    }
}

void SandWorm::ReactToStomp() {
    if (mGiantContactResult == 1) {
        mGiantContactResult = 0;
        mGrabbedSlot = mOwnerSlot;
        s32 aimNodeHeight = mAimNodePos.y - mPos.y;
        if (aimNodeHeight < 0) {
            aimNodeHeight = -aimNodeHeight;
        }
        AddScoreAtOffsetUnlessTwoSlots(6, 0, aimNodeHeight + 0x18000, mOwnerSlot);
        SetCurrentFunc(&gSandWormSquashFuncEntry);
        AddGaugeValueClamped(mOwnerSlot, 10);
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        Vector emitterPosition(mPos);
        emitterPosition.SetComponents(mPos.x, mPos.y + 0x4c000, mPos.z);
        CreateSecondEmitterAt(0x16, emitterPosition);
        CreateSecondEmitterAt(0x17, emitterPosition);
        CreateSecondEmitterAt(0x18, emitterPosition);
        CreateSecondEmitterAt(0x19, emitterPosition);
        CreateSecondEmitterAt(0x1a, emitterPosition);
    } else if (mGiantContactResult == 2) {
        mGiantContactResult = 0;
        SetCurrentFunc(&gSandWormStopThenSubmergeFuncEntry);
        u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        Vector emitterPosition;
        s32 emitterY = mAimNodePos.y - 0x10000;
        emitterPosition.x = mAimNodePos.x + gSandWormGiantEmitterOffsetX[nearestHorizontalSignBit];
        emitterPosition.y = emitterY;
        emitterPosition.z = 0x200000;
        CreateSecondEmitterAt(0xe, emitterPosition);
        CreateSecondEmitterAt(0xf, emitterPosition);
        CreateSecondEmitterAt(0x10, emitterPosition);
        PlaneVector knockBack;
        knockBack.mX = gSandWormKnockBackX[nearestHorizontalSignBit];
        knockBack.mY = 0x2000;
        GetObjectBySlot(gCurrentSlot)->KnockBackOrNudgeLight(&knockBack);
        mVelocity.x = gSandWormStopThenSubmergeVelocityX[nearestHorizontalSignBit ^ 1];
    } else {
        SlotPlayer *slotPlayer = GetObjectBySlot(mStomperSlot);
        Vector *pos = &slotPlayer->mPos;
        Vector playerPosition((const Vec3 *) &pos->x);
        playerPosition = playerPosition;
        if (IsValueEqual((s32) mCurrentFuncEntry, (s32) &gSandWormRisePartialFuncEntry) &&
            mRiseTimer != 0) {
            slotPlayer->EnterDefaultAction();
            slotPlayer->TryJumpWithSpeed(slotPlayer->mPowerRecord->mJumpSpeed + 0x580, 0, 1, 1, 0);
            s32 x = slotPlayer->mMoveSpeed >> 2;
            s32 y = x < 0 ? -x : x;
            if (y < 0x2000) {
                if (playerPosition.x < mPos.x) {
                    x = -0x2000;
                } else {
                    x = 0x2000;
                }
            }
            slotPlayer->mMoveSpeed = x;
            slotPlayer->mVelocity.x = x;
            s32 playerPosZ = playerPosition.z;
            s32 playerPosY = playerPosition.y;
            s32 playerPosX = playerPosition.x;
            slotPlayer->mPos.x = playerPosX;
            slotPlayer->mPos.y = playerPosY;
            slotPlayer->mPos.z = playerPosZ;
            return;
        }
        s32 damageLevel = GetDamageLevel();
        if (mGroundPoundCount != 0) {
            mDamage = 0x96;
        } else {
            mDamage += 0x32;
        }
        if (StartHurtOrDefeat(0) == 0) {
            s32 aimNodeHeight = mAimNodePos.y - mPos.y;
            if (aimNodeHeight < 0) {
                aimNodeHeight = -aimNodeHeight;
            }
            AddScoreAtOffsetUnlessTwoSlots(gSandWormScoreByDamageLevel[damageLevel], 0, aimNodeHeight + 0x18000,
                                           mOwnerSlot);
        }
        mStompCount++;
    }
}

void SandWorm::ReactToRecordedContact() {}

void SandWorm::ReactToGiantContact() {}

void SandWorm::ReactToGroundPoundDive() {
    u32 emitterY;
    if (IsValueEqual((s32) mCurrentFuncEntry, (s32) (&gSandWormCarryPlayerDownFuncEntry))) {
        return;
    }
    SlotPlayer *slotPlayer = GetObjectBySlot(gCurrentSlot);
    Vector playerPosition;
    Vector *pos = &slotPlayer->mPos;
    playerPosition.x = pos->x;
    playerPosition.y = pos->y;
    playerPosition.z = pos->z;
    s8 power = slotPlayer->mPower;
    if (IsValueEqual(power, 3)) {
        StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
        StartSoundId(SE_PLY_HIP_ATTACK, &playerPosition);
        Vector emitterPosition(mPos);
        s32 y = mPos.y;
        s32 z = mPos.z;
        s32 x = mPos.x;
        emitterY = y + 0x4c000;
        emitterPosition.x = x;
        emitterPosition.y = emitterY;
        emitterPosition.z = z;
        CreateSecondEmitterAt(0x16, emitterPosition);
        CreateSecondEmitterAt(0x17, emitterPosition);
        CreateSecondEmitterAt(0x18, emitterPosition);
        CreateSecondEmitterAt(0x19, emitterPosition);
        CreateSecondEmitterAt(0x1a, emitterPosition);
        mGrabbedSlot = mOwnerSlot;
        AddGaugeValueClamped(mOwnerSlot, 10);
        s32 aimNodeHeight = mAimNodePos.y - mPos.y;
        if (aimNodeHeight < 0) {
            aimNodeHeight = -aimNodeHeight;
        }
        AddScoreAtOffsetUnlessTwoSlots(6, 0, aimNodeHeight + 0x18000, mOwnerSlot);
        SetCurrentFunc(&gSandWormSquashFuncEntry);
        return;
    }
    if (IsValueEqual(power, 4) || IsValueEqual(power, 0)) {
        {
            Vector emitterPosition;
            emitterPosition.x = playerPosition.x;
            emitterPosition.y = playerPosition.y;
            emitterPosition.z = playerPosition.z + 0x40000;
            CreateEmitterAt(0xe2, &emitterPosition);
        }
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
    } else {
        {
            Vector emitterPosition;
            emitterPosition.x = playerPosition.x;
            emitterPosition.y = playerPosition.y;
            emitterPosition.z = playerPosition.z + 0x40000;
            CreateEmitterAt(0xe1, &emitterPosition);
        }
        StartSoundId(SE_EMY_BOSS_HIP, &mPos);
    }
    if (mStompCount != 0) {
        mDamage = 0x96;
    } else {
        mDamage += 0x4b;
    }
    if (mDamage >= 0x96) {
        SetCurrentFunc(&gSandWormDefeatFuncEntry);
        s32 aimNodeHeight = mAimNodePos.y - mPos.y;
        if (aimNodeHeight < 0) {
            aimNodeHeight = -aimNodeHeight;
        }
        AddScoreAtOffsetUnlessTwoSlots(6, 0, aimNodeHeight + 0x18000, mOwnerSlot);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x10;
        RemovePartColliders();
    } else {
        mGrabbedSlot = mOwnerSlot;
        SlotPlayer *grabbedPlayer = GetObjectBySlot(mGrabbedSlot);
        mGrabbedVelocityY = grabbedPlayer->mVelocity.y;
        mGrabbedPosY = playerPosition.y;
        grabbedPlayer->TryEnterInertAction(1);
        SetCurrentFunc(&gSandWormCarryPlayerDownFuncEntry);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x10;
        RemovePartColliders();
        s32 aimNodeHeight = mAimNodePos.y - mPos.y;
        if (aimNodeHeight < 0) {
            aimNodeHeight = -aimNodeHeight;
        }
        AddScoreAtOffsetUnlessTwoSlots(5, 0, aimNodeHeight + 0x18000, mOwnerSlot);
    }
    mGroundPoundCount++;
}

void SandWorm::ReactToProjectile() {
    if (mFlashRemaining != 0) {
        return;
    }
    mIsFogEnabled = 1;
    mFlashIntervalTimer = 0;
    mFlashRemaining = 5;
    mFlashToggle = 1;
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    mDamage += 10;
    if (StartHurtOrDefeat(1) != 0) {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
    }
}

void SandWorm::ReactToMovingPlayer() {}

void SandWorm::ReactToPlayerAttack() {}

void SandWorm::ReactToEnemyContact() {}

void SandWorm::ReactToBlueShellSlide() {
    SetCurrentFunc(&gSandWormStopThenSubmergeFuncEntry);
    u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
    PlaneVector knockBack;
    knockBack.mX = gSandWormKnockBackX[nearestHorizontalSignBit];
    knockBack.mY = 0x2000;
    GetObjectBySlot(gCurrentSlot)->KnockBackOrNudgeLight(&knockBack);
    mVelocity.x = gSandWormStopThenSubmergeVelocityX[nearestHorizontalSignBit ^ 1];
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    s32 damageLevel = GetDamageLevel();
    mDamage += 0x32;
    if (StartHurtOrDefeat(0) == 0) {
        s32 aimNodeHeight = mAimNodePos.y - mPos.y;
        if (aimNodeHeight < 0) {
            aimNodeHeight = -aimNodeHeight;
        }
        AddScoreAtOffsetUnlessTwoSlots(gSandWormScoreByDamageLevel[damageLevel], 0, aimNodeHeight + 0x18000,
                                       mOwnerSlot);
    } else {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
    }
}

s32 SandWorm::GetDamageLevel() {
    u16 damage = mDamage;
    s32 damageLevel = 0;
    if (damage >= 100) {
        damageLevel = 2;
        return damageLevel;
    }
    if (damage >= 50) {
        damageLevel = 1;
    }
    return damageLevel;
}

void SandWorm::RefreshPartColliderBounds() {
    mColliderBounds[0].mOffsetX = mAimNodePos.x - mPos.x;
    mColliderBounds[0].mOffsetY = mAimNodePos.y - mPos.y - 0x2000;
    mCollider.mParams.mOffsetX = mColliderBounds[0].mOffsetX;
    mCollider.mParams.mOffsetY = mColliderBounds[0].mOffsetY;
    mCollider.mParams.mHalfWidth = mColliderBounds[0].mHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderBounds[0].mHalfHeight;
    mColliderBounds[1].mOffsetX = mFirstPartPos.x - mPos.x;
    mColliderBounds[1].mOffsetY = mFirstPartPos.y - mPos.y;
    mFirstPartCollider.mParams.mOffsetX = mColliderBounds[1].mOffsetX;
    mFirstPartCollider.mParams.mOffsetY = mColliderBounds[1].mOffsetY;
    mFirstPartCollider.mParams.mHalfWidth = mColliderBounds[1].mHalfWidth;
    mFirstPartCollider.mParams.mHalfHeight = mColliderBounds[1].mHalfHeight;
    mColliderBounds[2].mOffsetX = mSecondPartPos.x - mPos.x;
    mColliderBounds[2].mOffsetY = mSecondPartPos.y - mPos.y;
    mSecondPartCollider.mParams.mOffsetX = mColliderBounds[2].mOffsetX;
    mSecondPartCollider.mParams.mOffsetY = mColliderBounds[2].mOffsetY;
    mSecondPartCollider.mParams.mHalfWidth = mColliderBounds[2].mHalfWidth;
    mSecondPartCollider.mParams.mHalfHeight = mColliderBounds[2].mHalfHeight;
    mColliderBounds[3].mOffsetX = mThirdPartPos.x - mPos.x;
    mColliderBounds[3].mOffsetY = mThirdPartPos.y - mPos.y;
    mThirdPartCollider.mParams.mOffsetX = mColliderBounds[3].mOffsetX;
    mThirdPartCollider.mParams.mOffsetY = mColliderBounds[3].mOffsetY;
    mThirdPartCollider.mParams.mHalfWidth = mColliderBounds[3].mHalfWidth;
    mThirdPartCollider.mParams.mHalfHeight = mColliderBounds[3].mHalfHeight;
    mColliderBounds[4].mOffsetX = mFourthPartPos.x - mPos.x;
    mColliderBounds[4].mOffsetY = mFourthPartPos.y - mPos.y;
    mFourthPartCollider.mParams.mOffsetX = mColliderBounds[4].mOffsetX;
    mFourthPartCollider.mParams.mOffsetY = mColliderBounds[4].mOffsetY;
    mFourthPartCollider.mParams.mHalfWidth = mColliderBounds[4].mHalfWidth;
    mFourthPartCollider.mParams.mHalfHeight = mColliderBounds[4].mHalfHeight;
}

void SandWorm::RemovePartColliders() {
    if (mCollidersInList == 0) {
        return;
    }
    mCollider.RemoveFromColliderList();
    mFirstPartCollider.RemoveFromColliderList();
    mSecondPartCollider.RemoveFromColliderList();
    mThirdPartCollider.RemoveFromColliderList();
    mFourthPartCollider.RemoveFromColliderList();
    mCollidersInList = 0;
}

void SandWorm::AddPartColliders() {
    if (mCollidersInList != 0) {
        return;
    }
    mCollider.AddToColliderList();
    mFirstPartCollider.AddToColliderList();
    mSecondPartCollider.AddToColliderList();
    mThirdPartCollider.AddToColliderList();
    mFourthPartCollider.AddToColliderList();
    mCollidersInList = 1;
}

BOOL SandWorm::TryRefreshAimAngle() {
    SlotPlayer *slotPlayer = FindNearestSlotObject(NULL, NULL);
    Vector playerPosition;
    Vector *pos = &slotPlayer->mPos;
    playerPosition.x = pos->x;
    playerPosition.y = pos->y;
    playerPosition.z = pos->z;
    Vector playerCenterOffset;
    Vector *centerOffset = &slotPlayer->mCenterOffset;
    playerCenterOffset.x = centerOffset->x;
    playerCenterOffset.y = centerOffset->y;
    playerCenterOffset.z = centerOffset->z;
    Vector vectorDifference =
        ComputeVectorDifference(ComputeVectorSum(playerPosition, playerCenterOffset), mShotNodePos);
    vectorDifference.z = 0;
    u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
    if (mFacing == nearestHorizontalSignBit) {
        if (mFacing != FACING_RIGHT) {
            mAimAngle = ComputeAngleFromComponents(vectorDifference.x, -vectorDifference.y) + 0xc000;
        } else {
            mAimAngle = ComputeAngleFromComponents(vectorDifference.x, -vectorDifference.y) - 0x4000;
        }
        return TRUE;
    }
    return FALSE;
}

void SandWorm::CreateEmittersAtHomeHeight() {
    Vector emitterPosition(mPos);
    emitterPosition.y = mHomePos.y - 0x8000;
    CreateSecondEmitterAt(0x11, emitterPosition);
    CreateSecondEmitterAt(0x12, emitterPosition);
    s32 emitterY = mHomePos.y - 0x8000;
    emitterPosition.y = emitterY;
    s32 emitterWord = emitterY;
    CreateSecondManagerEmitterWithWord(0x13, emitterPosition, &emitterWord);
}

void SandWorm::KeepEmittersAtHomeHeight() {
    Vector emitterPosition(mPos);
    emitterPosition.y = mHomePos.y - 0x8000;
    mFirstEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mFirstEmitterEntry, 0x20, emitterPosition, NULL, NULL, NULL, NULL);
    mSecondEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mSecondEmitterEntry, 0x21, emitterPosition, NULL, NULL, NULL, NULL);
}

void SandWorm::UpdateOscillation() {
    mOscillationFrames++;
    if (mOscillationFrames & 0x100) {
        mVelocity.x = 0x400;
    } else {
        mVelocity.x = -0x400;
    }
    Vector emitterPosition(mPos);
    emitterPosition.y = mHomePos.y - 0x8000;
    mThirdEmitterEntry =
        KeepOrCreateSecondEmitterEntry(mThirdEmitterEntry, 0x1f, emitterPosition, NULL, NULL, NULL, NULL);
}

BOOL SandWorm::TryFinishFlipRotation() {
    if (mFacing != FACING_RIGHT) {
        mFlipRotation += gSandWormFlipPerCallFacingNonZero[mFlipDirectionIndex];
        s16 flipRotation = mFlipRotation;
        if (gSandWormFlipLimitFacingNonZero[1] <= flipRotation || flipRotation <= gSandWormFlipLimitFacingNonZero[0]) {
            mFlipRotation = gSandWormFlipLimitFacingNonZero[mFlipDirectionIndex];
            return TRUE;
        }
        return FALSE;
    }
    mFlipRotation += gSandWormFlipPerCallFacingZero[mFlipDirectionIndex];
    s16 flipRotation = mFlipRotation;
    if (gSandWormFlipLimitFacingZero[0] <= flipRotation || flipRotation <= gSandWormFlipLimitFacingZero[1]) {
        mFlipRotation = gSandWormFlipLimitFacingZero[mFlipDirectionIndex];
        return TRUE;
    }
    return FALSE;
}

BOOL SandWorm::AdvanceUntilFlag() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mVelocity.x = z;
        mVelocity.y = z;
        mVelocity.z = z;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        if ((gFlags & ((u64) 1 << (mFirstFlagHandle - 1))) != 0) {
            SetCurrentFunc(&gSandWormIntroRiseFuncEntry);
            StartShakeOnMatchingSlots(7, mContainingRectId);
            mIsShaking = 1;
            s16 scrollLimit = (u16) ((mHomePos.x - 0x20000) >> 12);
            gTileMapView->StoreScrollLimit(scrollLimit, SCROLL_LIMIT_KIND_LEFT);
        }
    }
    return TRUE;
}

BOOL SandWorm::AdvanceIntroRise() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        mHandlerTimer = 0x40;
        mAimPosShared = 1;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        }
        if (mHandlerTimer == 0x20) {
            mModel.StartAnimation(2, 0x40000000, 0x800, 0);
            StartSoundId(SE_EMY_SB_PREAPP, &mPos);
        }
        if (mHandlerTimer == 1) {
            mVelocity.y = 0x4000;
            CreateEmittersAtHomeHeight();
            StartSoundId(SE_EMY_SB_APP, &mPos);
            StartSeqRememberingId(BGM_BOSS);
            SetSurpriseRequested(1);
        }
        if (mHandlerTimer == 0) {
            AdvancePositionByAngle();
            u32 reachedRiseLimit = 0;
            if (mPos.y >= mRiseLimitPosY) {
                mPos.y = mRiseLimitPosY;
                reachedRiseLimit = 1;
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && reachedRiseLimit != 0) {
                ClearShakesWrapper();
                mIsShaking = 0;
                SetCurrentFunc(&gSandWormIntroEndFuncEntry);
            }
            mModel.mFrameIndexCounter.AdvanceFrame();
        } else if (mHandlerTimer <= 0x20) {
            KeepEmittersAtHomeHeight();
        }
    }
    return TRUE;
}

BOOL SandWorm::AdvanceIntroEnd() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(z, z, 0x800, z);
        mHandlerTimer = 0x80;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        if (mHandlerTimer == 0x60) {
            StartDefaultActionWithGroundMove(GetObjectBySlot(mGrabbedSlot));
            mUnk_97e = 0;
            gCourseGateFlags &= ~1;
            gTimeRemainingGateFlags &= ~0x10;
        }
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        } else {
            mAttackTableIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
            SetCurrentFunc(&gSandWormAimAndShootFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceRelocateWhileHidden() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        mHandlerTimer = 0x40;
        mPositionIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 10) >> 15;
        if (((1 << mPositionIndex) & mLastPositionBits) != 0) {
            u8 reselectedIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 5) >> 15;
            if (mPositionIndex < 5) {
                mPositionIndex = reselectedIndex + 5;
            } else {
                mPositionIndex = reselectedIndex;
            }
        }
        mPositionHalfOffset = ((AdvanceRandomAndSetCaller() & 0x7fff) << 1) >> 15;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        u8 positionIndex = mPositionIndex;
        s32 targetX = mHomePos.x + 0x20000 + (positionIndex << 16) + (mPositionHalfOffset << 15);
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        } else {
            SlotPlayer *slotPlayer = FindNearestSlotObject(NULL, NULL);
            Vector *pos = &slotPlayer->mPos;
            Vector playerPosition;
            playerPosition.x = pos->x;
            playerPosition.y = pos->y;
            playerPosition.z = pos->z;
            s32 halfRangeX = 0x20000;
            if (func_ov016_02131b38_inline(slotPlayer->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                halfRangeX = 0x40000;
            }
            for (u8 i = 0; i < 6; i++) {
                if (targetX - halfRangeX > playerPosition.x) {
                    break;
                }
                if (targetX + halfRangeX < playerPosition.x) {
                    break;
                }
                mPositionIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) * 6) >> 15;
                if (positionIndex < 6) {
                    mPositionIndex += 6;
                }
                if (((1 << mPositionIndex) & mLastPositionBits) != 0) {
                    mPositionIndex++;
                }
                positionIndex = mPositionIndex;
                targetX = mHomePos.x + 0x20000;
                targetX += positionIndex << 16;
                if (targetX >= mHomePos.x + 0xc8000) {
                    targetX = mHomePos.x + 0xc8000;
                }
            }
            mLastPositionBits = 0;
            mLastPositionBits |= 1 << mPositionIndex;
            mPos.x = targetX;
            mFacing = GetNearestHorizontalSignBit(this, &mPos);
            mRotation.mAngleY = gFacingAngleY[mFacing];
            mPartialRiseKind = 0;
            mTimedFullRise = 0;
            u32 startedFullRise = 0;
            s32 damageLevel = GetDamageLevel();
            if (damageLevel != 0) {
                u8 riseChoice;
                if (damageLevel == 1) {
                    riseChoice = gSandWormRiseChoiceLevel1[mAttackTableIndex];
                } else {
                    riseChoice = gSandWormRiseChoiceAboveLevel1[mAttackTableIndex];
                }
                mAttackTableIndex++;
                if (mAttackTableIndex >= 6) {
                    mAttackTableIndex = 0;
                }
                if (riseChoice == 0) {
                    mTimedFullRise = 1;
                    SetCurrentFunc(&gSandWormRiseFullFuncEntry);
                    AddPartColliders();
                    mRiseTimer = 10;
                    startedFullRise = 1;
                } else if (riseChoice == 2) {
                    mPartialRiseKind = 1;
                } else {
                    mPartialRiseKind = 2;
                }
            }
            if (startedFullRise == 0) {
                SetCurrentFunc(&gSandWormRisePartialFuncEntry);
            }
            StartShakeOnMatchingSlots(7, mContainingRectId);
            mIsShaking = 1;
        }
    }
    return TRUE;
}

BOOL SandWorm::AdvanceRisePartial() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(2, 0x40000000, 0x800, z);
        mHandlerTimer = 0x20;
        mPartialRiseLimitPosY = mHiddenPosY + 0x38000;
        mPartialRiseShakeEndPosY = mHiddenPosY + 0x30000;
        if (mPartialRiseKind != 0 && mPartialRiseKind != 2) {
            mPartialRiseLimitPosY = mHiddenPosY + 0x20000;
            mPartialRiseShakeEndPosY = mHiddenPosY + 0x18000;
        }
        StartSoundId(SE_EMY_SB_PREAPP, &mPos);
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        }
        if (mHandlerTimer == 1) {
            mVelocity.y = 0x2000;
            mRiseTimer = 10;
            CreateEmittersAtHomeHeight();
            AddPartColliders();
            StartSoundId(SE_EMY_SB_APP, &mPos);
        }
        if (mHandlerTimer == 0) {
            AdvancePositionByAngle();
            u32 reachedRiseLimit = 0;
            if (mPos.y >= mPartialRiseLimitPosY) {
                mPos.y = mPartialRiseLimitPosY;
                reachedRiseLimit = 1;
            }
            if (mPos.y >= mPartialRiseShakeEndPosY) {
                if (mIsShaking != 0) {
                    ClearShakesWrapper();
                    mIsShaking = 0;
                }
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && reachedRiseLimit != 0) {
                SetCurrentFunc(&gSandWormPartialRiseHoldFuncEntry);
            }
            mModel.mFrameIndexCounter.AdvanceFrame();
        } else {
            KeepEmittersAtHomeHeight();
        }
    }
    return TRUE;
}

BOOL SandWorm::AdvancePartialRiseHold() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(z, z, 0x800, z);
        s32 damageLevel = GetDamageLevel();
        mHandlerTimer = gSandWormPartialRiseHoldTimers[damageLevel];
        if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
            mFlipping = 1;
            mFlipRotationCount = 0;
            mFlipDirectionIndex = 1;
            mFlipRotation = 0;
            mNodeRotationActive = 1;
            mFlipRotationOn = 1;
            mPartialRiseKind = 0;
        } else if (mPartialRiseKind != 0) {
            mHandlerTimer = gSandWormPartialKindHoldTimers[damageLevel];
        }
        if (mFacing != FACING_RIGHT) {
            mOscillationFrames = 0;
        } else {
            mOscillationFrames = 0x100;
        }
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        UpdateOscillation();
        mVelocity.y = 0;
        AdvancePositionByAngle();
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        }
        if (mHandlerTimer == 0 && mFlipping == 0) {
            mNodeRotationActive = 0;
            if (mPartialRiseKind == 1) {
                SetCurrentFunc(&gSandWormSubmergeFuncEntry);
            } else if (mPartialRiseKind == 2) {
                if (mFacing == GetNearestHorizontalSignBit(this, &mPos)) {
                    SetCurrentFunc(&gSandWormAimAndShootFuncEntry);
                } else {
                    SetCurrentFunc(&gSandWormSubmergeFuncEntry);
                }
            } else {
                if (mFacing == GetNearestHorizontalSignBit(this, &mPos)) {
                    mTimedFullRise = 0;
                    SetCurrentFunc(&gSandWormRiseFullFuncEntry);
                } else {
                    SetCurrentFunc(&gSandWormSubmergeFuncEntry);
                }
            }
        }
        if (mFlipping != 0) {
            if (TryFinishFlipRotation() != 0) {
                mFlipRotationCount++;
                if (mFlipRotationCount < 2) {
                    mFlipDirectionIndex ^= 1;
                } else {
                    mFlipping = 0;
                    mNodeRotationActive = 0;
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceRiseFull() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(2, 0x40000000, 0x800, z);
        StartSoundId(SE_EMY_SB_PREAPP, &mPos);
        if (mTimedFullRise != 0) {
            mHandlerTimer = 0x20;
        } else {
            mVelocity.y = 0x4000;
            mHandlerTimer = z;
        }
    } else if (currentFuncStep == FUNC_STEP_EXIT) {
        mTimedFullRise = 0;
    } else {
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        }
        if (mHandlerTimer == 1) {
            mVelocity.y = 0x4000;
            CreateEmittersAtHomeHeight();
            StartSoundId(SE_EMY_SB_APP, &mPos);
        }
        if (mHandlerTimer == 0) {
            AdvancePositionByAngle();
            u32 reachedRiseLimit = 0;
            if (mPos.y >= mRiseLimitPosY) {
                mPos.y = mRiseLimitPosY;
                reachedRiseLimit = 1;
            }
            if (mPos.y >= mFullRiseShakeEndPosY) {
                if (mIsShaking != 0) {
                    ClearShakesWrapper();
                    mIsShaking = 0;
                }
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && reachedRiseLimit != 0) {
                SetCurrentFunc(&gSandWormAimAndShootFuncEntry);
            }
            Vector emitterPosition(mPos);
            emitterPosition.y = mHomePos.y - 0x8000;
            mThirdEmitterEntry =
                KeepOrCreateSecondEmitterEntry(mThirdEmitterEntry, 0x1f, emitterPosition, NULL, NULL, NULL, NULL);
            mModel.mFrameIndexCounter.AdvanceFrame();
        } else {
            KeepEmittersAtHomeHeight();
        }
    }
    return TRUE;
}

BOOL SandWorm::AdvanceAimAndShoot() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(1, 0x40000000, 0x800, z);
        mLastShotFrame = z;
        mNodeRotationActive = 1;
        mFlipRotationOn = z;
        mAimRotation = 0x1000;
        mAimAngleStored = z;
        mVelocity.y = z;
        if (mFacing != FACING_RIGHT) {
            mOscillationFrames = z;
        } else {
            mOscillationFrames = 0x100;
        }
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        UpdateOscillation();
        AdvancePositionByAngle();
        if (mAimAngleStored == 0) {
            if (TryRefreshAimAngle() != 0) {
                u16 aimRotation;
                if (mFacing != FACING_RIGHT) {
                    aimRotation = 0x9000 - mAimAngle;
                } else {
                    aimRotation = mAimAngle + 0x1000;
                }
                if ((s16) aimRotation >= 0x3000) {
                    aimRotation = 0x3000;
                }
                if ((s16) aimRotation < -0x800) {
                    aimRotation = 0xf800;
                }
                mAimRotation = aimRotation;
                mAimAngleStored = 1;
                if (mFacing != FACING_RIGHT) {
                    mAimAngle = 0x9000 - aimRotation;
                } else {
                    mAimAngle = aimRotation - 0x1000;
                }
            } else {
                SetCurrentFunc(&gHoldBeforeSubmergeFuncEntry);
                mNodeRotationActive = 0;
                mAimAngleStored = 0;
            }
        } else {
            s32 roundedFrame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
            if (roundedFrame == 0xc000 && mLastShotFrame != roundedFrame) {
                s16 aimAngle = mAimAngle;
                Vector shotPosition(mShotNodePos);
                Vector scale;
                scale.x = 0x1000;
                scale.y = 0x1000;
                scale.z = 0x1000;
                AddModelProjectileWithRotation(3, &shotPosition, 0, aimAngle, &scale, 0);
                mLastShotFrame = roundedFrame;
                StartSoundId(SE_EMY_SB_SHOOT, &mPos);
            }
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetCurrentFunc(&gHoldBeforeSubmergeFuncEntry);
                mNodeRotationActive = 0;
            }
            mModel.mFrameIndexCounter.AdvanceFrame();
        }
    }
    return TRUE;
}

BOOL SandWorm::AdvanceHoldBeforeSubmerge() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(z, z, 0x800, z);
        mHandlerTimer = gSandWormSubmergeHoldTimers[GetDamageLevel()];
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        UpdateOscillation();
        AdvancePositionByAngle();
        if (mHandlerTimer != 0) {
            mHandlerTimer--;
        } else {
            mVelocity.x = 0;
            SetCurrentFunc(&gSandWormSubmergeFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceSubmerge() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(4, 0x40000000, 0x800, z);
        mVelocity.y = -0x3000;
        CreateEmittersAtHomeHeight();
        StartSoundId(SE_EMY_SB_DISAPP, &mPos);
        StartShakeOnMatchingSlots(7, mContainingRectId);
        mIsShaking = 1;
    } else if (currentFuncStep == FUNC_STEP_EXIT) {
        RemovePartColliders();
    } else {
        AdvancePositionByAngle();
        u32 reachedHiddenY = 0;
        if (mPos.y <= mHiddenPosY) {
            mPos.y = mHiddenPosY;
            reachedHiddenY = 1;
        }
        if (mPos.y < mHiddenPosY + 0x8000) {
            RemovePartColliders();
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && reachedHiddenY != 0) {
            if (mIsShaking != 0) {
                ClearShakesWrapper();
                mIsShaking = 0;
            }
            SetCurrentFunc(&gRelocateWhileHiddenFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceFallToHidden() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
        if (mPos.y <= mPartialRiseLimitPosY) {
            mVelocity.y = 0x3800;
        } else {
            mVelocity.y = 0x2000;
        }
        if (mIsShaking != 0) {
            ClearShakesWrapper();
            mIsShaking = 0;
        }
        s32 z = 0;
        mVelocity.x = z;
        mVerticalAcceleration = -0x300;
        mTargetVelocity.x = z;
        mTargetVelocity.y = -0x4000;
        mTargetVelocity.z = z;
        CreateEmittersAtHomeHeight();
        StartSoundId(SE_EMY_SB_DISAPP, &mPos);
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        u32 reachedHiddenY = 0;
        if (mPos.y <= mHiddenPosY) {
            mPos.y = mHiddenPosY;
            reachedHiddenY = 1;
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && reachedHiddenY != 0) {
            SetCurrentFunc(&gRelocateWhileHiddenFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceCarryPlayerDown() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        s32 z = 0;
        mModel.StartAnimation(5, 0x40000000, 0x800, z);
        mFirstTimer = 0x20;
        mCarryStartPosY = mPos.y;
        mVelocity.x = 0;
        mVelocity.y = -0x3000;
        mAlwaysInView = 1;
    } else if (currentFuncStep == FUNC_STEP_EXIT) {
        mAlwaysInView = 0;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        SlotPlayer *slotPlayer = GetObjectBySlot(mGrabbedSlot);
        Vector carriedPlayerPos;
        Vector *pos = &slotPlayer->mPos;
        s32 playerX = pos->x;
        carriedPlayerPos.x = playerX;
        carriedPlayerPos.y = pos->y;
        s32 z = pos->z;
        carriedPlayerPos.z = z;
        s32 y = mAimNodePos.y + 0x6000;
        carriedPlayerPos.y = y;
        slotPlayer->mPos.x = playerX;
        slotPlayer->mPos.y = y;
        slotPlayer->mPos.z = z;
        if (mPos.y <= mCarryStartPosY - 0x8000) {
            mPos.y = mCarryStartPosY - 0x8000;
        }
        s32 roundedFrame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (roundedFrame == 0xf000) {
            SetCurrentFunc(&gSandWormThrowPlayerAwayFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceThrowPlayerAway() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        SlotPlayer *slotPlayer = GetObjectBySlot(mGrabbedSlot);
        mThrownSlot = mGrabbedSlot;
        slotPlayer->EnterDefaultAction();
        Vector playerPosition;
        {
            Vector *pos = &slotPlayer->mPos;
            playerPosition.x = pos->x;
            playerPosition.y = pos->y;
            playerPosition.z = pos->z;
        }
        Vector *velocity = &slotPlayer->mVelocity;
        s32 throwSpeedX;
        if (playerPosition.x < mPos.x) {
            throwSpeedX = -0x6000;
        } else {
            throwSpeedX = 0x6000;
        }
        velocity->x = throwSpeedX;
        slotPlayer->mMoveSpeed = throwSpeedX;
        s32 velocityZ = velocity->z;
        s32 velocityY = velocity->y;
        s32 velocityX = velocity->x;
        slotPlayer->mVelocity.x = velocityX;
        slotPlayer->mVelocity.y = velocityY;
        slotPlayer->mVelocity.z = velocityZ;
        (slotPlayer)->TryJumpWithSpeedIgnoreJumpKey(0x3800, 8, 1, 1, 0);
        s32 y = mGrabbedPosY;
        s32 z = playerPosition.z;
        s32 playerX = playerPosition.x;
        playerPosition.y = y;
        slotPlayer->mPos.x = playerX;
        slotPlayer->mPos.y = y;
        slotPlayer->mPos.z = z;
        slotPlayer->mActionFlags |= PLAYER_FLAG_THROWN_AWAY;
        mVelocity.x = 0;
        mVelocity.y = 0x3000;
    } else if (currentFuncStep == FUNC_STEP_EXIT) {
        SlotPlayer *slotPlayer = GetObjectBySlot(mThrownSlot);
        slotPlayer->mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
        AddPartColliders();
    } else {
        u32 reachedStartY = 0;
        if (mPos.y >= mCarryStartPosY) {
            mPos.y = mCarryStartPosY;
            reachedStartY = 1;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && reachedStartY != 0) {
            mVelocity.x = 0;
            SetCurrentFunc(&gSandWormSubmergeFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceStopThenSubmerge() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        mSpeedPerCall = 0x300;
        mVelocity.y = 0;
        mTargetVelocity.x = 0;
        mModel.StartAnimation(3, 0x40000000, 0x800, 0);
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        ApproachTargetVelocityX();
        AdvancePositionByAngle();
        s32 leftLimitX = mHomePos.x;
        s32 rightLimitX = leftLimitX + 0xc8000;
        if (mPos.x <= leftLimitX) {
            mPos.x = leftLimitX;
        }
        if (mPos.x >= rightLimitX) {
            mPos.x = rightLimitX;
        }
        if (mTargetVelocity.x == mVelocity.x) {
            SetCurrentFunc(&gSandWormSubmergeFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::AdvanceSquash() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        mModel.StartAnimation(5, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = -0x3000;
        mSquashHoldTimer = 0x3c;
        mSquashStep = SAND_WORM_SQUASH_STEP_FLATTEN;
        mCarryStartPosY = mPos.y;
        SlotPlayer *slotPlayer = GetObjectBySlot(mGrabbedSlot);
        ((void (*)(SlotPlayer *, s32))(*(void ***) slotPlayer)[45])(slotPlayer, 1);
        mIsFogEnabled = 1;
        mFlashToggle = 0;
        mFlashIntervalTimer = 0;
        mFlashRemaining = 0x20;
    } else if (currentFuncStep == FUNC_STEP_EXIT) {
        SlotPlayer *slotPlayer = GetObjectBySlot(mGrabbedSlot);
        ((void (*)(SlotPlayer *))(*(void ***) slotPlayer)[46])(slotPlayer);
    } else {
        AdvancePositionByAngle();
        SlotPlayer *slotPlayer = GetObjectBySlot(mGrabbedSlot);
        Vector *pos = &slotPlayer->mPos;
        Vector grabbedPosition(*pos);
        grabbedPosition.y = mAimNodePos.y + 0x6000;
        slotPlayer->mPos.SetComponents(grabbedPosition.x, grabbedPosition.y, grabbedPosition.z);
        if (mPos.y <= mCarryStartPosY - 0x8000) {
            mPos.y = mCarryStartPosY - 0x8000;
        }
        if (mSquashStep == SAND_WORM_SQUASH_STEP_FLATTEN) {
            mScale.y -= 0x100;
            mScale.x += 0x100;
            if (mScale.x >= 0x1800) {
                mScale.x = 0x1800;
                mSquashHoldTimer = SAND_WORM_SQUASH_HOLD_FRAMES;
                mSquashStep++;
            }
        } else if (mSquashStep == SAND_WORM_SQUASH_STEP_HOLD) {
            if (mSquashHoldTimer != 0) {
                mSquashHoldTimer--;
            }
            if (mSquashHoldTimer == 0) {
                mSquashStep++;
            }
        } else {
            mScale.y += 0x200;
            mScale.x -= 0x200;
            if (mScale.x <= 0x1000) {
                mScale.x = 0x1000;
                mScale.y = 0x1000;
                mScale.z = 0x1000;
                SetCurrentFunc(&gSandWormDefeatFuncEntry);
                RemovePartColliders();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void SandWorm::StartSoundAtFrame() {
    s32 roundedFrame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
    if (roundedFrame != 0x30000 && roundedFrame != 0x41000) {
        return;
    }
    if (mLastSoundFrame == roundedFrame) {
        return;
    }
    mLastSoundFrame = roundedFrame;
    u32 volumeIndex = 0;
    if (roundedFrame == 0x41000) {
        volumeIndex = 1;
    }
    StartSoundIdWithVolume(SE_EMY_ELCJ_DOWN_2, &mPos, gSandWormSoundVolumes[volumeIndex]);
}

BOOL SandWorm::AdvanceDefeat() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
        StopSeqAndClearRequest(30);
        s32 z = 0;
        mModel.StartAnimation(6, 0x40000000, 0x800, z);
        mVelocity.x = z;
        mVelocity.y = 0x4000;
        if (mIsShaking != 0) {
            ClearShakesWrapper();
            mIsShaking = z;
        }
        gSharedSlotIndex = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(60);
        mIsExecuteHoldSkipped = 1;
        GetObjectBySlot(gSharedSlotIndex)->mStompChainCount = 0;
        mHandlerTimer = 0x51;
        mDefeatStepTimer = 0;
        mDefeatPartCount = 0;
        mLastSoundFrame = 0;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        AdvancePositionByAngle();
        u32 reachedRiseLimit = 0;
        if (mPos.y >= mRiseLimitPosY) {
            mPos.y = mRiseLimitPosY;
            reachedRiseLimit = 1;
        }
        s32 roundedFrame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (roundedFrame >= 0x3c000) {
            UpdateDefeatParts();
        }
        StartSoundAtFrame();
        if (roundedFrame >= 0x40000 && reachedRiseLimit != 0) {
            SetCurrentFunc(&gSandWormDefeatFinishFuncEntry);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void SandWorm::UpdateDefeatParts() {
    if (mHandlerTimer != 0) {
        mHandlerTimer--;
    }
    Vector partPosition;
    u8 matchCount = 0;
    if (mHandlerTimer == 0x50) {
        partPosition.x = mFirstPartPos.x;
        partPosition.y = mFirstPartPos.y;
        partPosition.z = mFirstPartPos.z;
        matchCount++;
    }
    if (mHandlerTimer == 0x48) {
        partPosition.x = mSecondPartPos.x;
        partPosition.y = mSecondPartPos.y;
        partPosition.z = mSecondPartPos.z;
        matchCount++;
    }
    if (mHandlerTimer == 0x40) {
        partPosition.x = mThirdPartPos.x;
        partPosition.y = mThirdPartPos.y;
        partPosition.z = mThirdPartPos.z;
        matchCount++;
    }
    if (mHandlerTimer == 0x38) {
        partPosition.x = mFourthPartPos.x;
        partPosition.y = mFourthPartPos.y;
        partPosition.z = mFourthPartPos.z;
        matchCount++;
    }
    if (mHandlerTimer == 0x30) {
        partPosition.x = mAimNodePos.x;
        partPosition.y = mAimNodePos.y;
        partPosition.z = mAimNodePos.z;
        matchCount++;
    }
    if (matchCount != 0) {
        StartSoundId(SE_EMY_BOSS_DEATH, &partPosition);
        CreateSecondEmitterAt(0xc, partPosition);
        CreateSecondEmitterAt(0xd, partPosition);
    }
    if (mHandlerTimer != 0) {
        return;
    }
    if (mDefeatPartCount < 5) {
        if (mDefeatStepTimer != 0) {
            mDefeatStepTimer--;
        }
        if (mDefeatStepTimer == 0) {
            mDefeatStepTimer = 8;
            mVisibilityFrame += 0x1000;
            if (mDefeatPartCount == 0) {
                partPosition.x = mFirstPartPos.x;
                partPosition.y = mFirstPartPos.y;
                partPosition.z = mFirstPartPos.z;
            } else if (mDefeatPartCount == 1) {
                partPosition.x = mSecondPartPos.x;
                partPosition.y = mSecondPartPos.y;
                partPosition.z = mSecondPartPos.z;
            } else if (mDefeatPartCount == 2) {
                partPosition.x = mThirdPartPos.x;
                partPosition.y = mThirdPartPos.y;
                partPosition.z = mThirdPartPos.z;
            } else if (mDefeatPartCount == 3) {
                partPosition.x = mFourthPartPos.x;
                partPosition.y = mFourthPartPos.y;
                partPosition.z = mFourthPartPos.z;
            } else if (mDefeatPartCount == 4) {
                partPosition.x = mAimNodePos.x;
                partPosition.y = mAimNodePos.y;
                partPosition.z = mAimNodePos.z;
            }
            mDefeatPartCount++;
            StartSoundId(SE_EMY_SB_DOWN, &partPosition);
            if (mDefeatPartCount == 5) {
                CreateSecondEmitterAt(6, partPosition);
                CreateSecondEmitterAt(7, partPosition);
                CreateSecondEmitterAt(8, partPosition);
                CreateSecondEmitterAt(9, partPosition);
                CreateSecondEmitterAt(10, partPosition);
                CreateSecondEmitterAt(11, partPosition);
            } else {
                CreateSecondEmitterAt(0, partPosition);
                CreateSecondEmitterAt(1, partPosition);
                CreateSecondEmitterAt(2, partPosition);
                CreateSecondEmitterAt(3, partPosition);
                CreateSecondEmitterAt(4, partPosition);
                CreateSecondEmitterAt(5, partPosition);
            }
        }
    }
}

BOOL SandWorm::AdvanceDefeatFinish() {
    s8 currentFuncStep = mCurrentFuncStep;
    if (currentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = currentFuncStep + 1;
    } else if (currentFuncStep != FUNC_STEP_EXIT) {
        UpdateDefeatParts();
        mSandWormNsbva.mAnimationObject->mFrame = mVisibilityFrame;
        StartSoundAtFrame();
        if (mHandlerTimer == 0 && mDefeatPartCount >= 5) {
            Vector keyPosition(mAimNodePos);
            keyPosition.y += 0x8000;
            CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 0, &keyPosition, NULL, NULL, NULL);
            RequestEndAndAdjustEntry(1);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL SandWorm::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_SAND_WORM_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_SAND_WORM_NSBCA);
    if (!mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0)) {
        return FALSE;
    }
    NNSG3dResFileHeader *secondAnimationFileData = FindSlotFileData(FILE_ENEMY_SAND_WORM_NSBVA);
    if (!((AnimationHolder *) &mSandWormNsbva)
             ->InitAnimationObject(&mModel.mRenderObject, secondAnimationFileData, 0, 0)) {
        return FALSE;
    }
    NNSG3dResFileHeader *groundModelFileData = FindSlotFileData(FILE_ENEMY_I_SANDOBOSSJIMEN_NSBMD);
    return mGroundModel.InitModelRenderObject(groundModelFileData, 0, 0) != 0;
}

void SandWorm::SetRenderObjectUser(void *userObject) {
    mModel.mRenderObject.mPtrUser = userObject;
}

void WriteNodeRotationYOrX(NNSG3dRS *nodeCallbackState) {
    SandWorm *sandWorm;
    if (nodeCallbackState->mC[1] != 6) {
        return;
    }
    sandWorm = (SandWorm *) nodeCallbackState->mRenderObj->mPtrUser;
    if (sandWorm == NULL) {
        return;
    }
    if (sandWorm->mNodeRotationActive == 0) {
        return;
    }
    nodeCallbackState->mJntAnmResult->mFlag &= ~2;
    if (sandWorm->mFlipRotationOn == 0) {
        WriteRotationMatrixY(&gScratchMatrix, sandWorm->mAimRotation);
    } else {
        WriteRotationMatrixX(&gScratchMatrix, sandWorm->mFlipRotation);
    }
    CopyMatrix(gScratchMatrix.mAxes.mElements, nodeCallbackState->mJntAnmResult->mRot.mElements);
}

void SandWorm::SetRenderObjectCallback(NNSG3dSbcCallBackFunc callbackFn) {
    mModel.SetRenderObjectCallback(callbackFn, NULL, 6, 2);
}

s32 SandWorm::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xc0, gProcessHeap) == 0) {
        return 0;
    }
    SetRenderObjectCallback(WriteNodeRotationYOrX);
    SetRenderObjectUser(this);
    CombineOrClearAllMaterialFlags(mGroundModel.mModelResource, 1, 0x80);
    CombineOrClearAllMaterialFlags(mGroundModel.mModelResource, 1, 0x400);
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mVisibilityFrame = 0;
    mSandWormNsbva.mAnimationObject->mFrame = mVisibilityFrame;
    mPos.x += 0xa0000;
    mGroundModelPos.x = mPos.x - 0x80000;
    mGroundModelPos.y = mPos.y - 0x28000;
    mGroundModelPos.z = 0x100000;
    mRiseLimitPosY = mHomePos.y;
    mHiddenPosY = mHomePos.y - 0x59000;
    mPos.y = mHiddenPosY;
    mFullRiseShakeEndPosY = mPos.y + 0x50000;
    mPartialRiseLimitPosY = mPos.y + 0x38000;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mAimRotation = 0;
    mDamage = 0;
    mFlashIntervalTimer = 0;
    mFlashRemaining = 0;
    mCollidersInList = 1;
    mFlipping = 0;
    mLastPositionBits = 0;
    mIsShaking = 0;
    mUnk_97e = 1;
    mRiseTimer = 0;
    mAttackTableIndex = 0;
    mTimedFullRise = 0;
    mFirstEmitterEntry = 0;
    mSecondEmitterEntry = 0;
    mThirdEmitterEntry = 0;
    mGroundPoundCount = 0;
    mStompCount = 0;
    mGiantContactResult = 0;
    mAlwaysInView = 1;
    mAimPosShared = 0;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mColliderBounds[0].mOffsetX = 0;
    mColliderBounds[0].mOffsetY = 0;
    mColliderBounds[0].mHalfWidth = 0x8000;
    mColliderBounds[0].mHalfHeight = 0x6000;
    mCollider.SetupCollider(this, &gSandWormColliderParams, 0);
    mCollider.mParams.mOffsetX = mColliderBounds[0].mOffsetX;
    mCollider.mParams.mOffsetY = mColliderBounds[0].mOffsetY;
    mCollider.mParams.mHalfWidth = mColliderBounds[0].mHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderBounds[0].mHalfHeight;
    mCollider.AddToColliderList();
    mColliderBounds[1].mOffsetX = 0;
    mColliderBounds[1].mOffsetY = 0;
    mColliderBounds[1].mHalfWidth = 0x8000;
    mColliderBounds[1].mHalfHeight = 0x8000;
    mFirstPartCollider.SetupCollider(this, &gSandWormColliderParams, 0);
    mFirstPartCollider.mParams.mOffsetX = mColliderBounds[1].mOffsetX;
    mFirstPartCollider.mParams.mOffsetY = mColliderBounds[1].mOffsetY;
    mFirstPartCollider.mParams.mHalfWidth = mColliderBounds[1].mHalfWidth;
    mFirstPartCollider.mParams.mHalfHeight = mColliderBounds[1].mHalfHeight;
    mFirstPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mFirstPartCollider.AddToColliderList();
    mColliderBounds[2].mOffsetX = 0;
    mColliderBounds[2].mOffsetY = 0;
    mColliderBounds[2].mHalfWidth = 0x8000;
    mColliderBounds[2].mHalfHeight = 0x8000;
    mSecondPartCollider.SetupCollider(this, &gSandWormColliderParams, 0);
    mSecondPartCollider.mParams.mOffsetX = mColliderBounds[2].mOffsetX;
    mSecondPartCollider.mParams.mOffsetY = mColliderBounds[2].mOffsetY;
    mSecondPartCollider.mParams.mHalfWidth = mColliderBounds[2].mHalfWidth;
    mSecondPartCollider.mParams.mHalfHeight = mColliderBounds[2].mHalfHeight;
    mSecondPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mSecondPartCollider.AddToColliderList();
    mColliderBounds[3].mOffsetX = 0;
    mColliderBounds[3].mOffsetY = 0;
    mColliderBounds[3].mHalfWidth = 0x8000;
    mColliderBounds[3].mHalfHeight = 0x8000;
    mThirdPartCollider.SetupCollider(this, &gSandWormColliderParams, 0);
    mThirdPartCollider.mParams.mOffsetX = mColliderBounds[3].mOffsetX;
    mThirdPartCollider.mParams.mOffsetY = mColliderBounds[3].mOffsetY;
    mThirdPartCollider.mParams.mHalfWidth = mColliderBounds[3].mHalfWidth;
    mThirdPartCollider.mParams.mHalfHeight = mColliderBounds[3].mHalfHeight;
    mThirdPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mThirdPartCollider.AddToColliderList();
    mColliderBounds[4].mOffsetX = 0;
    mColliderBounds[4].mOffsetY = 0;
    mColliderBounds[4].mHalfWidth = 0x8000;
    mColliderBounds[4].mHalfHeight = 0x8000;
    mFourthPartCollider.SetupCollider(this, &gSandWormColliderParams, 0);
    mFourthPartCollider.mParams.mOffsetX = mColliderBounds[4].mOffsetX;
    mFourthPartCollider.mParams.mOffsetY = mColliderBounds[4].mOffsetY;
    mFourthPartCollider.mParams.mHalfWidth = mColliderBounds[4].mHalfWidth;
    mFourthPartCollider.mParams.mHalfHeight = mColliderBounds[4].mHalfHeight;
    mFourthPartCollider.mShapeKind = COLLIDER_SHAPE_KIND_CENTER_DISTANCE;
    mFourthPartCollider.AddToColliderList();
    mEndBoundsSize.mX = 0x200;
    mEndBoundsSize.mY = 0x100;
    mBoundsOffset.mX = 0;
    mBoundsOffset.mY = 0x80;
    mViewBoundsSize.mX = 0x80;
    mViewBoundsSize.mY = 0x80;
    mPendingReactions = 1;
    SetCurrentFunc(&gSandWormUntilFlagFuncEntry);
    return 1;
}

BOOL SandWorm::AdvanceNormalState() {
    RefreshPartColliderBounds();
    if (mRiseTimer != 0) {
        mRiseTimer--;
    }
    if (mKnockBackTimer != 0) {
        mKnockBackTimer--;
    }
    if (mFlashIntervalTimer != 0) {
        mFlashIntervalTimer--;
    }
    if (mFlashRemaining != 0) {
        mFlashRemaining--;
        if (mFlashRemaining == 1) {
            mIsFogEnabled = 0;
        }
        UpdateFlash();
    }
    AdvanceCurrentFuncOrDefault();
    if (mAimPosShared != 0) {
        {
            Vector v(mAimNodePos);
            SetAimPosFromVector(&v);
        }
        SetAimRequested(1);
    }
    mFirstPartCollider.ResetContactsKeepPrevBits();
    mSecondPartCollider.ResetContactsKeepPrevBits();
    mThirdPartCollider.ResetContactsKeepPrevBits();
    mFourthPartCollider.ResetContactsKeepPrevBits();
    return TRUE;
}

void SandWorm::UpdateScalePulse() {
    u16 hasScalePulseContact = 0;
    if ((u16) (mCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0) {
        hasScalePulseContact++;
    } else if ((u16) (mFirstPartCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0) {
        hasScalePulseContact++;
    } else if ((u16) (mSecondPartCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0) {
        hasScalePulseContact++;
    } else if ((u16) (mThirdPartCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0) {
        hasScalePulseContact++;
    } else if ((u16) (mFourthPartCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0) {
        hasScalePulseContact++;
    }
    if (hasScalePulseContact != 0) {
        mScalePulseRemaining = 0x18;
        mScalePulse = 0x1000;
    }
    if (mScalePulseRemaining == 0) {
        return;
    }
    (mScalePulseRemaining)--;
    if (mScalePulseRemaining & 4) {
        mScalePulse += 0x100;
    } else {
        mScalePulse -= 0x100;
    }
}

void SandWorm::RefreshNodePositionsAfterDraw() {
    Vector groundPosition(mGroundModelPos);
    Rotation groundRotation;
    groundRotation.mAngleY = 0;
    groundRotation.mAngleX = 0;
    groundRotation.mAngleZ = 0;
    Vector scale;
    scale.x = 0x1000;
    scale.y = 0x1000;
    scale.z = 0x1000;
    MtxFx43 nodeMatrix;
    WriteTranslationMatrix(&gScratchMatrix, groundPosition.x, groundPosition.y, groundPosition.z);
    ConcatRotationMatrixY(&gScratchMatrix, groundRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, groundRotation.mAngleX);
    ConcatRotationMatrixZ(&gScratchMatrix, groundRotation.mAngleZ);
    mGroundModel.mDrawMatrix = gScratchMatrix;
    mGroundModel.DrawWithScale(&scale);
    mModel.TryGetNodeMatrix(1, &nodeMatrix);
    {
        Vec3 nodeOffset = gSandWormFirstPartNodeOffset;
        MTX_MultVec43(&nodeOffset, &nodeMatrix, &mFirstPartPos);
    }
    mModel.TryGetNodeMatrix(2, &nodeMatrix);
    {
        Vec3 nodeOffset = gSandWormSecondPartNodeOffset;
        MTX_MultVec43(&nodeOffset, &nodeMatrix, &mSecondPartPos);
    }
    mModel.TryGetNodeMatrix(3, &nodeMatrix);
    {
        Vec3 nodeOffset = gSandWormThirdPartNodeOffset;
        MTX_MultVec43(&nodeOffset, &nodeMatrix, &mThirdPartPos);
    }
    mModel.TryGetNodeMatrix(4, &nodeMatrix);
    {
        Vec3 nodeOffset = gSandWormFourthPartNodeOffset;
        MTX_MultVec43(&nodeOffset, &nodeMatrix, &mFourthPartPos);
    }
    mModel.TryGetNodeMatrix(6, &nodeMatrix);
    {
        Vec3 nodeOffset = gSandWormAimNodeOffset;
        MTX_MultVec43(&nodeOffset, &nodeMatrix, &mAimNodePos);
    }
    mModel.TryGetNodePosition(8, &mShotNodePos);
}

void SandWorm::NotifyEndRequested() {
    mFirstPartCollider.RemoveFromColliderList();
    mSecondPartCollider.RemoveFromColliderList();
    mThirdPartCollider.RemoveFromColliderList();
    mFourthPartCollider.RemoveFromColliderList();
}

s32 SandWorm::Release() {
    return 1;
}

ProcessKindRecord gSandWormRecord = {{CreateSandWorm, 0x80, 0x92}, LoadSandWormFiles};

SandWormFn gSandWormSquashFuncEntry;
SandWormFn gSandWormThrowPlayerAwayFuncEntry;
SandWormFn gSandWormAimAndShootFuncEntry;
SandWormFn gSandWormRiseFullFuncEntry;
SandWormFn gSandWormPartialRiseHoldFuncEntry;
SandWormFn gSandWormSubmergeFuncEntry;
SandWormFn gSandWormCarryPlayerDownFuncEntry;
SandWormFn gSandWormFallToHiddenFuncEntry;
SandWormFn gSandWormIntroEndFuncEntry;
SandWormFn gSandWormDefeatFinishFuncEntry;
SandWormFn gHoldBeforeSubmergeFuncEntry;
SandWormFn gSandWormIntroRiseFuncEntry;
SandWormFn gRelocateWhileHiddenFuncEntry;
SandWormFn gSandWormStopThenSubmergeFuncEntry;
SandWormFn gSandWormRisePartialFuncEntry;
SandWormFn gSandWormUntilFlagFuncEntry;
SandWormFn gSandWormDefeatFuncEntry;

struct Init {
    Init() {
        const SandWormFn &advanceCarryPlayerDown = &SandWorm::AdvanceCarryPlayerDown;
        const SandWormFn &advanceHoldBeforeSubmerge = &SandWorm::AdvanceHoldBeforeSubmerge;
        const SandWormFn &advanceSubmerge = &SandWorm::AdvanceSubmerge;
        const SandWormFn &advanceRiseFull = &SandWorm::AdvanceRiseFull;
        const SandWormFn &advanceSquash = &SandWorm::AdvanceSquash;
        const SandWormFn &advanceUntilFlag = &SandWorm::AdvanceUntilFlag;
        const SandWormFn &advanceDefeat = &SandWorm::AdvanceDefeat;
        const SandWormFn &advanceDefeatFinish = &SandWorm::AdvanceDefeatFinish;
        const SandWormFn &advanceThrowPlayerAway = &SandWorm::AdvanceThrowPlayerAway;
        const SandWormFn &advancePartialRiseHold = &SandWorm::AdvancePartialRiseHold;
        const SandWormFn &advanceAimAndShoot = &SandWorm::AdvanceAimAndShoot;
        const SandWormFn &advanceRisePartial = &SandWorm::AdvanceRisePartial;
        const SandWormFn &advanceRelocateWhileHidden = &SandWorm::AdvanceRelocateWhileHidden;
        const SandWormFn &advanceIntroEnd = &SandWorm::AdvanceIntroEnd;
        const SandWormFn &advanceStopThenSubmerge = &SandWorm::AdvanceStopThenSubmerge;
        const SandWormFn &advanceFallToHidden = &SandWorm::AdvanceFallToHidden;
        const SandWormFn &advanceIntroRise = &SandWorm::AdvanceIntroRise;
        gSandWormUntilFlagFuncEntry = advanceUntilFlag;
        gSandWormIntroRiseFuncEntry = advanceIntroRise;
        gSandWormIntroEndFuncEntry = advanceIntroEnd;
        gRelocateWhileHiddenFuncEntry = advanceRelocateWhileHidden;
        gSandWormRisePartialFuncEntry = advanceRisePartial;
        gSandWormPartialRiseHoldFuncEntry = advancePartialRiseHold;
        gSandWormRiseFullFuncEntry = advanceRiseFull;
        gSandWormAimAndShootFuncEntry = advanceAimAndShoot;
        gHoldBeforeSubmergeFuncEntry = advanceHoldBeforeSubmerge;
        gSandWormSubmergeFuncEntry = advanceSubmerge;
        gSandWormFallToHiddenFuncEntry = advanceFallToHidden;
        gSandWormCarryPlayerDownFuncEntry = advanceCarryPlayerDown;
        gSandWormThrowPlayerAwayFuncEntry = advanceThrowPlayerAway;
        gSandWormStopThenSubmergeFuncEntry = advanceStopThenSubmerge;
        gSandWormSquashFuncEntry = advanceSquash;
        gSandWormDefeatFuncEntry = advanceDefeat;
        gSandWormDefeatFinishFuncEntry = advanceDefeatFinish;
    }
};


static Init sInit;
