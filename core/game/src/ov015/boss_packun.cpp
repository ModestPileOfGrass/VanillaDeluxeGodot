#include "coop.h"  // PORT: coop
#include "ov015/boss_packun.h"
#include "main/save_blocks.h"
#include "fixed12.h"
#include "ov015/koopa_key_loader.h"
#include "types.h"
#include "ov000/common.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/second_startup_screen.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "ov000/reactive_object.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/plane_vector.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "main/smoothed_value.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "main/rect_records.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "registers.h"
#include "matrix_4x3_basic_2.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "main/sound_ids.h"

enum {
    HANDLER_ADVANCE_DEFEAT_FOG,
    HANDLER_ADVANCE_CHASE_THEN_LEAP,
};

template <class T> static inline BOOL IsPowerEqual(T value, s32 comparand) {
    return value == comparand;
}

template <class T> static inline BOOL IsFuncEqual(T *firstFunc, T secondFunc) {
    return *firstFunc == secondFunc;
}

const Vec3 gBoundsAnchorOffset = {0x18000, 0, 0};
const ColliderParams gBossPackunColliderParams = {0x18000, 0x10000, 0x14000, 0x10000, 4,
                                                  0,       0xd3,    0xfffe,  0,       ResolveEnemyOrPlayerContact};
const s16 gTargetVelocityXByTierAndFacing[3][2] = {{0x3000, -0x3000}, {0x3400, -0x3400}, {0x3800, -0x3800}};
Process *CreateBossPackun() {
    return new BossPackun();
}

void BossPackun::NotifyEndRequested() {
    mCollider.RemoveFromColliderList();
    mFirstBounds.RemoveFromList();
    mSecondBounds.RemoveFromList();
    mMiddleBounds.RemoveFromList();
}

s32 BossPackun::Release() {
    mCollider.RemoveFromColliderList();
    mFirstBounds.RemoveFromList();
    mSecondBounds.RemoveFromList();
    mMiddleBounds.RemoveFromList();
    return 1;
}

BOOL BossPackun::LoadBossPackunFiles() {
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BOSS_PACKUN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BOSS_PACKUN_NSBCA, 0);
    LoadKoopaKeyNsbmd();
    return TRUE;
}

BOOL BossPackun::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_BOSS_PACKUN_NSBMD);
    NNSG3dResFileHeader *animFile = FindSlotFileData(FILE_ENEMY_BOSS_PACKUN_NSBCA);
    return mModelAndAnimation.TryInitModelAndAnmEntries(modelFile, animFile, 0, 0, 0) != 0;
}

void BossPackun::AddDamageAndStartBlink(s32 amount) {
    mDamageTaken += amount;
    if (amount != 0) {
        mWasDamaged = 1;
    }
    if (amount > 10 || mDamageTaken >= 0x5a) {
        s32 clamped = mDamageTaken;
        if (clamped > 0x5a) {
            clamped = 0x5a;
        }
        AddScoreAtOffsetUnlessTwoSlots(gTransientIndexByDamageStage[clamped / 0x1e - 1], 0, 0x18000, 0);
    }
    StartSoundId(SE_EMY_BP_DAMAGE, &mPos);
    mCollider.RemoveFromColliderList();
    mColliderHalfWidth = 0x10000;
    mFirstBounds.RemoveFromList();
    mSecondBounds.RemoveFromList();
    mMiddleBounds.RemoveFromList();
    if (mDamageTaken < 0x5a) {
        mIsFogEnabled = 1;
        if (amount == 10) {
            mBlinkTimer = 4;
        } else {
            mBlinkTimer = 0x50;
        }
        return;
    }
    mIsFogEnabled = 1;
    mBlinkTimer = 0x50;
}

void BossPackun::ResolveContactWithPlayer(Collider *ownCollider, SlotPlayer *other) {
    SlotPlayer *player = other;
    Vector otherPos;
    Vector *otherPosPtr = &other->mPos;
    otherPos.x = otherPosPtr->x;
    otherPos.y = otherPosPtr->y;
    otherPos.z = otherPosPtr->z;
    if (mBlinkTimer != 0) {
        return;
    }
    if (mHasPlayerContact != 0) {
        return;
    }
    if (mContactTimer != 0) {
        return;
    }
    s32 savedValue = mStompSoundId;
    if (player->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
        mStompSoundId = -1;
    }
    s32 contactFlags = 0x480;
    if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
        contactFlags = 0;
    }
    s32 contactResult = ResolveStompContact(ownCollider, contactFlags, 0, 1);
    mStompSoundId = savedValue;
    if (mDamageableKind == BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP) {
        if (contactResult == 1) {
            if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
                AddDamageAndStartBlink(0x5a);
                AddGaugeValueClamped(0, 10);
                SetCurrentFunc(&BossPackun::AdvanceDefeatScaleUpThenDown, 0);
            } else {
                if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_TINY)) {
                    CreateEmitterAt(0xe2, &otherPos);
                }
                AddDamageAndStartBlink(0x1e);
                player->TryJumpWithSpeed(0x4480, 0, 0, 1, 0);
                if (mDamageTaken < 0x5a) {
                    s32 stompPushSpeed;
                    if (otherPos.x < mBoundsAnchorPos.x) {
                        stompPushSpeed = -0x3000;
                        if (otherPos.x <= gLeftScrollBounds[0] + 0x40000) {
                            stompPushSpeed = -stompPushSpeed;
                        }
                    } else {
                        stompPushSpeed = 0x3000;
                        if (otherPos.x >= gRightScrollBounds[0] - 0x40000) {
                            stompPushSpeed = -stompPushSpeed;
                        }
                    }
                    player->mMoveSpeed = stompPushSpeed;
                    SetCurrentFunc(&BossPackun::AdvanceAnimationThenResume, 0);
                } else {
                    player->TryJumpWithSpeed(0x2480, 0, 0, 1, 0);
                    s32 finalPushSpeed;
                    if (mFacing != FACING_RIGHT) {
                        finalPushSpeed = 0x1800;
                    } else {
                        finalPushSpeed = -0x1800;
                    }
                    player->mMoveSpeed = finalPushSpeed;
                    SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
                }
            }
        } else if (contactResult == 2) {
            StartSoundId(SE_PLY_JUMP_3, &mPos);
        } else {
            TryAddClampedPosX(player, (-ownCollider->mHalfOverlapColumns[0]) << 1);
            s32 weakPushSpeed;
            if (otherPos.x < mBoundsAnchorPos.x) {
                weakPushSpeed = -0x1000;
            } else {
                weakPushSpeed = 0x1000;
            }
            player->mMoveSpeed = weakPushSpeed;
        }
    } else if (GetBlueShellSlideKind(other) == 1) {
        u8 sideIndex = GetNearestHorizontalSignBit(this, &mPos);
        PlaneVector pushVelocity;
        pushVelocity.mX = gPushVelocityXBySide[sideIndex];
        pushVelocity.mY = 0x2000;
        player->KnockBackOrNudgeLight(&pushVelocity);
        mContactTimer = 8;
        StartSoundId(SE_PLY_CLASH_2, &mPos);
        CreateEmitterAt(0x56, &otherPos);
        CreateEmitterAt(0x57, &otherPos);
    } else {
        s32 sidePushSpeed;
        if (otherPos.x < mBoundsAnchorPos.x) {
            sidePushSpeed = -0x3000;
            if (otherPos.x <= gLeftScrollBounds[0] + 0x40000) {
                sidePushSpeed = -sidePushSpeed;
            }
        } else {
            sidePushSpeed = 0x3000;
            if (otherPos.x >= gRightScrollBounds[0] - 0x40000) {
                sidePushSpeed = -sidePushSpeed;
            }
        }
        player->mMoveSpeed = sidePushSpeed;
        if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            BossPackunFn fallFunc = &BossPackun::AdvanceFallThenSlam;
            if (!IsFuncEqual(&mCurrentFunc, fallFunc) &&
                mDamageableKind == BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP && mScalePulseRemaining == 0) {
                mScalePulseRemaining = 0x18;
                Vector emitterPos(mColliderAnchorPos);
                emitterPos.y += 0x10000;
                if (mFacing == FACING_RIGHT) {
                    if (mPos.x > otherPos.x) {
                        emitterPos.x -= 0x10000;
                    } else {
                        emitterPos.x += 0x10000;
                    }
                } else if (mPos.x < otherPos.x) {
                    emitterPos.x += 0x10000;
                } else {
                    emitterPos.x -= 0x10000;
                }
                CreateSecondEmitterAt(0xe, emitterPos);
                CreateSecondEmitterAt(0xf, emitterPos);
                CreateSecondEmitterAt(0x10, emitterPos);
                StartSoundId(SE_PLY_CLASH_2, &mPos);
                SetCurrentFunc(AdvanceFallThenSlamFunc(), 0);
            }
        } else {
            mHasPlayerContact = 1;
            ReactiveObject::ResolveContactWithPlayer(ownCollider, other);
        }
    }
}

const s32 gPushVelocityXBySide[2] = {0x2000, -0x2000};
ProcessKindRecord gBossPackunRecord = {{CreateBossPackun, 0x77, 0x8a}, BossPackun::LoadBossPackunFiles};
void BossPackun::ReactToProjectile() {
    if (mBlinkTimer != 0) {
        return;
    }
    BossPackunFn untilBitSetFunc = &BossPackun::AdvanceUntilBitSet;
    if (IsFuncEqual(&mCurrentFunc, untilBitSetFunc)) {
        return;
    }
    BossPackunFn introFunc = &BossPackun::AdvanceIntro;
    if (IsFuncEqual(&mCurrentFunc, introFunc)) {
        return;
    }
    BossPackunFn preludeFunc = &BossPackun::AdvanceIntroWithPrelude;
    if (IsFuncEqual(&mCurrentFunc, preludeFunc)) {
        return;
    }
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    AddDamageAndStartBlink(10);
    if (mDamageTaken < 0x5a) {
        return;
    }
    StartSoundId(SE_EMY_KAME_KERU, &mPos);
    if (mDamageableKind == BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP) {
        SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
        return;
    }
    BossPackunFn fallFunc = &BossPackun::AdvanceFallThenSlam;
    if (IsFuncEqual(&mCurrentFunc, fallFunc)) {
        return;
    }
    SetCurrentFunc(&BossPackun::AdvanceFallThenSlam, 0);
}

void BossPackun::ReactToBlueShellSlide() {
    if (mBlinkTimer != 0) {
        return;
    }
    if (mContactTimer != 0) {
        return;
    }
    mContactTimer = 8;
    SlotPlayer *player = GetObjectBySlot(mOwnerSlot);
    Vector playerPos;
    Vector *playerPosPtr = &player->mPos;
    playerPos.x = playerPosPtr->x;
    playerPos.y = playerPosPtr->y;
    playerPos.z = playerPosPtr->z;
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    AddDamageAndStartBlink(0x1e);
    player->mMoveSpeed = -player->mMoveSpeed;
    player->TryJumpWithSpeed(0x4480, 0, 0, 1, 0);
    if (mDamageTaken >= 0x5a) {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        if (mDamageableKind == BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP) {
            SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
        } else {
            BossPackunFn fallFunc = &BossPackun::AdvanceFallThenSlam;
            if (!IsFuncEqual(&mCurrentFunc, fallFunc)) {
                SetCurrentFunc(&BossPackun::AdvanceFallThenSlam, 0);
            }
        }
    } else {
        BossPackunFn otherFallFunc = &BossPackun::AdvanceFallThenSlam;
        if (!IsFuncEqual(&mCurrentFunc, otherFallFunc)) {
            SetCurrentFunc(&BossPackun::AdvanceFallThenSlam, 0);
        }
    }
}

void BossPackun::ReactToGroundPoundDive() {
    if (mBlinkTimer != 0) {
        return;
    }
    SlotPlayer *player = GetObjectBySlot(mOwnerSlot);
    Vector playerPos;
    Vector *playerPosPtr = &player->mPos;
    playerPos.x = playerPosPtr->x;
    playerPos.y = playerPosPtr->y;
    playerPos.z = playerPosPtr->z;
    if (mDamageableKind == BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP) {
        if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
            StartSoundId(SE_PLY_HIP_ATTACK_H, &mPos);
            AddDamageAndStartBlink(0x5a);
            AddGaugeValueClamped(0, 10);
        } else {
            StartSoundId(SE_EMY_BOSS_HIP, &mPos);
            AddDamageAndStartBlink(0x3c);
        }
        playerPos.z += 0x40000;
        if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_TINY) || IsPowerEqual(player->mPower, 0)) {
            CreateEmitterAt(0xe2, &playerPos);
        } else {
            CreateEmitterAt(0xe1, &playerPos);
        }
        if (mDamageTaken < 0x5a) {
            player->TryJumpWithSpeed(0x4480, 0, 0, 1, 0);
            s32 pushSpeed;
            if (mFacing == FACING_RIGHT) {
                pushSpeed = 0x3000;
                if (playerPos.x >= gRightScrollBounds[0] - 0x40000) {
                    pushSpeed = -pushSpeed;
                }
            } else {
                pushSpeed = -0x3000;
                if (playerPos.x <= gLeftScrollBounds[0] + 0x40000) {
                    pushSpeed = -pushSpeed;
                }
            }
            player->mMoveSpeed = pushSpeed;
            SetCurrentFunc(&BossPackun::AdvanceAnimationThenResume, 0);
        } else if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            SetCurrentFunc(&BossPackun::AdvanceDefeatScaleUpThenDown, 0);
        } else {
            player->TryJumpWithSpeed(0x4480, 0, 0, 1, 0);
            s32 finalPushSpeed;
            if (mFacing != FACING_RIGHT) {
                finalPushSpeed = 0x1800;
            } else {
                finalPushSpeed = -0x1800;
            }
            player->mMoveSpeed = finalPushSpeed;
            SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
        }
    } else {
        mHasPlayerContact = 1;
        player->TryTakeDamage(this, 0, 0x4000, 0);
        s32 moveSpeed;
        if (mFacing == FACING_RIGHT) {
            moveSpeed = 0x3000;
            if (playerPos.x >= gRightScrollBounds[0] - 0x40000) {
                moveSpeed = -moveSpeed;
            }
        } else {
            moveSpeed = -0x3000;
            if (playerPos.x <= gLeftScrollBounds[0] + 0x40000) {
                moveSpeed = -moveSpeed;
            }
        }
        player->mMoveSpeed = moveSpeed;
    }
}

void BossPackun::ReactToPlayerAttack() {
    AddDamageAndStartBlink(0x5a);
    SetCurrentFunc(&BossPackun::AdvanceFallThenSlam, 0);
}

s32 BossPackun::ApplyBoundsContactDamage() {
    if (mBlinkTimer != 0 || mDamageableKind != BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP) {
        return 0;
    }
    s32 result = 0;
    LineAttachment *contactNode = mMiddleBounds.mFirstRider;
    while (contactNode != NULL) {
        u8 kindMiddle = contactNode->mOwner->mGroup;
        if (kindMiddle == 1) {
            result = 2;
        } else if (kindMiddle == 0) {
            result = 3;
        }
        contactNode = contactNode->mNextObject;
    }
    if (result == 0) {
        contactNode = mFirstBounds.mFirstRider;
        while (contactNode != NULL) {
            u8 kindFirst = contactNode->mOwner->mGroup;
            if (kindFirst == 1) {
                result = 1;
            } else if (kindFirst == 0) {
                result = 3;
            }
            contactNode = contactNode->mNextObject;
        }
        if (result == 0) {
            contactNode = mSecondBounds.mFirstRider;
            while (contactNode != NULL) {
                u8 kindSecond = contactNode->mOwner->mGroup;
                if (kindSecond == 1) {
                    result = 2;
                } else if (kindSecond == 0) {
                    result = 3;
                }
                contactNode = contactNode->mNextObject;
            }
        }
    }
    if (result == 0) {
        return result;
    }
    if (result != 3) {
        SlotPlayer *player = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
        if (((SlotPlayer *) coop_near_player())->mPower == SLOT_PLAYER_STATE_POWER_TINY &&  // PORT: coop, was GetObjectBySlot(0)
            (player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) == 0) {
            player->TryJumpWithSpeed(0x4480, 0, 0, 1, 0);
            return 1;
        }
        Vector playerPos;
        Vector *playerPosPtr = &player->mPos;
        playerPos.x = playerPosPtr->x;
        playerPos.y = playerPosPtr->y;
        playerPos.z = playerPosPtr->z;
        s32 damageAmount;
        if (((SlotPlayer *) coop_near_player())->mPower != SLOT_PLAYER_STATE_POWER_TINY) {  // PORT: coop, was GetObjectBySlot(0)
            if ((player->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                playerPos.z += 0x40000;
                if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                    StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
                    StartSoundId(SE_PLY_HIP_ATTACK_H, &mPos);
                    CreateEmitterAt(0xe1, &playerPos);
                    damageAmount = 0x5a;
                    AddGaugeValueClamped(0, 10);
                } else {
                    StartSoundId(SE_EMY_BOSS_HIP, &mPos);
                    CreateEmitterAt(0xe2, &playerPos);
                    damageAmount = 0x3c;
                }
            } else if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
                StartSoundId(SE_EMY_BOSS_FUMARE, &mPos);
                damageAmount = 0x5a;
                AddGaugeValueClamped(0, 10);
            } else {
                damageAmount = 0x1e;
            }
        } else {
            CreateEmitterAt(0xe2, &playerPos);
            damageAmount = 0x1e;
        }
        AddDamageAndStartBlink(damageAmount);
        if (mDamageTaken < 0x5a) {
            BossPackunFn untilBitSetFunc = &BossPackun::AdvanceUntilBitSet;
            s32 speedAway;
            if (!IsFuncEqual(&mCurrentFunc, untilBitSetFunc)) {
                player->TryJumpWithSpeed(0x4480, 0, 0, 1, 0);
                if (playerPos.x < mBoundsAnchorPos.x) {
                    speedAway = -0x3000;
                    if (playerPos.x <= gLeftScrollBounds[0] + 0x20000) {
                        speedAway = -speedAway;
                    }
                } else {
                    speedAway = 0x3000;
                    if (playerPos.x >= gRightScrollBounds[0] - 0x20000) {
                        speedAway = -speedAway;
                    }
                }
                SetCurrentFunc(&BossPackun::AdvanceAnimationThenResume, 0);
            }
            player->mMoveSpeed = speedAway;
            return 1;
        }
        if (IsPowerEqual(player->mPower, SLOT_PLAYER_STATE_POWER_GIANT)) {
            SetCurrentFunc(&BossPackun::AdvanceDefeatScaleUpThenDown, 0);
        } else {
            player->TryJumpWithSpeed(0x2480, 0, 0, 1, 0);
            s32 speedBack;
            if (mFacing != FACING_RIGHT) {
                speedBack = 0x1800;
            } else {
                speedBack = -0x1800;
            }
            player->mMoveSpeed = speedBack;
            SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
        }
        return -1;
    }
    BossPackunFn otherUntilBitSetFunc = &BossPackun::AdvanceUntilBitSet;
    if (!IsFuncEqual(&mCurrentFunc, otherUntilBitSetFunc)) {
        BossPackunFn introFunc = &BossPackun::AdvanceIntro;
        if (!IsFuncEqual(&mCurrentFunc, introFunc)) {
            BossPackunFn preludeFunc = &BossPackun::AdvanceIntroWithPrelude;
            if (!IsFuncEqual(&mCurrentFunc, preludeFunc)) {
                StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
                AddDamageAndStartBlink(10);
                if (mDamageTaken >= 0x5a) {
                    StartSoundId(SE_EMY_KAME_KERU, &mPos);
                    SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
                }
            }
        }
    }
    return result;
}

BOOL BossPackun::SetCurrentFunc(BossPackunFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = 0;
            (this->*mCurrentFunc)(funcArgument);
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceUntilBitSet(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mAnimationIndex = 7;
        mModelAndAnimation.StartAnimationBlend(7, 0, 0, 0x800, 0);
        mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP;
        mCounter = 0;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        if (IsNodeKindWorldFlagSet() != 0) {
            s32 frameNumber = mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12;
            if ((u16) frameNumber == 0 && mCounter == 0) {
                StartSoundId(SE_EMY_BP_BREATHE_IN, &mPos);
                mCounter = 1;
            } else if ((u16) frameNumber == 0x42 && mCounter == 1) {
                StartSoundId(SE_EMY_BP_BREATHE_OUT, &mPos);
                mCounter = 0;
            }
            if ((mFlagMask & gFlags) != 0) {
                mCollider.AddToColliderList();
                SetCurrentFunc(&BossPackun::AdvanceIntroWithPrelude, 0);
            }
        } else {
            s32 frameNumberAgain = mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12;
            if ((u16) frameNumberAgain == 0 && mCounter == 0) {
                StartSoundId(SE_EMY_BP_BREATHE_IN, &mPos);
                mCounter = 1;
            } else if ((u16) frameNumberAgain == 0x42 && mCounter == 1) {
                StartSoundId(SE_EMY_BP_BREATHE_OUT, &mPos);
                mCounter = 0;
            }
            if ((mFlagMask & gFlags) != 0) {
                AddDamageAndStartBlink(0);
                mBlinkTimer = 0x5a;
                mCollider.AddToColliderList();
                SetCurrentFunc(&BossPackun::AdvanceIntro, 0);
            }
        }
    }
    return TRUE;
}

static inline void SetColliderHalfWidthAndSlamOffset(BossPackun *bossPackun) {
    if (bossPackun->mCurrentFunc == &BossPackun::AdvanceSlamAndCreateEmitters) {
        bossPackun->mColliderOffsetX = bossPackun->mColliderAnchorPos.x - bossPackun->mPos.x;
        bossPackun->mColliderHalfWidth = 0x10000;
    } else {
        bossPackun->mColliderHalfWidth = 0x2c000;
    }
}
BOOL BossPackun::AdvanceIntro(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        s32 zoneRect[4];
        mAnimationIndex = 8;
        mModelAndAnimation.StartAnimationBlend(8, 10, 0x40000000, 0x800, 0);
        FindZoneRectById(0, zoneRect);
        mZoneLeft = zoneRect[0];
        mZoneRight = zoneRect[0] + zoneRect[2];
        gCourseGateFlags |= 1;
        ((SlotPlayer *) coop_near_player())->mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;  // PORT: coop, was GetObjectBySlot(0)
        mCounter = 0;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            mCounter = 0;
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_CHASE_THEN_LEAP), 0);
            StartDefaultActionWithGroundMove((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
            gCourseGateFlags &= ~1;
            gTimeRemainingGateFlags &= ~0x10;
        } else if (mCounter == 0 && ((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16 == 35) {
            mCounter = 1;
            SetSurpriseRequested(1);
        } else if (mCounter == 1 && ((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16 == 61) {
            StartSeqRememberingId(BGM_BOSS);
            mCounter = 2;
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceIntroWithPrelude(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        s32 zoneRect[4];
        mAnimationIndex = 9;
        mModelAndAnimation.StartAnimationBlend(9, 10, 0x40000000, 0x800, 0);
        FindZoneRectById(0, zoneRect);
        mZoneLeft = zoneRect[0];
        mZoneRight = zoneRect[0] + zoneRect[2];
        gCourseGateFlags |= 1;
        ((SlotPlayer *) coop_near_player())->mActionFlags |= PLAYER_FLAG_INPUT_CLEARED;  // PORT: coop, was GetObjectBySlot(0)
        mJointOverrideKind = BOSS_PACKUN_OVERRIDE_NONE;
        mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
        mStep = BOSS_PACKUN_INTRO_UNTIL_PRELUDE_END;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        switch (mStep) {
            case BOSS_PACKUN_INTRO_UNTIL_PRELUDE_END:
                mModelAndAnimation.AdvanceAnimationBlend();
                if (((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16 == 22) {
                    mCounter = 0;
                    mStep = BOSS_PACKUN_INTRO_UNTIL_ANIMATION_END;
                }
                break;
            case BOSS_PACKUN_INTRO_UNTIL_ANIMATION_END:
                mModelAndAnimation.AdvanceAnimationBlend();
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    SetCurrentFunc(&BossPackun::AdvanceChaseThenLeap, 0);
                    StartDefaultActionWithGroundMove((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
                    gCourseGateFlags &= ~1;
                    gTimeRemainingGateFlags &= ~0x10;
                } else if (mCounter == 0 &&
                           ((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16 == 90) {
                    mCounter = 1;
                    SetSurpriseRequested(1);
                } else if (mCounter == 1 &&
                           ((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16 == 121) {
                    StartSeqRememberingId(BGM_BOSS);
                    mCounter = 2;
                }
                break;
        }
    }
    return TRUE;
}

const s32 gTransientIndexByDamageStage[4] = {4, 5, 6, 6};
const s16 gLeapVelocityXByTierAndFacing[3][2] = {{0x3000, -0x3000}, {0x3800, -0x3800}, {0x4000, -0x4000}};
void BossPackun::ResetChaseParams() {
    mVelocity.x = 0;
    if (mDamageTaken < 30) {
        mMaxAnimationSpeed = 0x1000;
        mAnimationSpeedPerCycle = 0x200;
        mAnimationSpeed = 0xa00;
        mVerticalTarget = -0x800;
        mVerticalAcceleration = -0x5c;
        mVelocity.y = 0xa00;
        mNextVelocityY = 0x200;
        mChaseDistance = 0x50;
        mYawSpeedPerCall = 0x80;
        mStartAccelerationX = 0x100;
        mCounter = 0x5a;
    } else if (mDamageTaken < 60) {
        mMaxAnimationSpeed = 0x1400;
        mAnimationSpeedPerCycle = 0x400;
        mAnimationSpeed = 0xa00;
        mVerticalTarget = -0x800;
        mVerticalAcceleration = -0x3c;
        mVelocity.y = 0xc00;
        mNextVelocityY = 0x400;
        s32 commonValue = 0x50;
        mChaseDistance = commonValue;
        mYawSpeedPerCall = 0x80;
        mStartAccelerationX = 0x180;
        mCounter = commonValue;
    } else {
        mMaxAnimationSpeed = 0x1800;
        mAnimationSpeedPerCycle = 0x600;
        mAnimationSpeed = 0xa00;
        mVerticalTarget = -0x800;
        mVerticalAcceleration = -0x2c;
        mVelocity.y = 0xe00;
        mNextVelocityY = 0x600;
        mChaseDistance = 0x50;
        mYawSpeedPerCall = 0x80;
        mStartAccelerationX = 0x200;
        mCounter = 0x46;
    }
    mAnimationIndex = 4;
    mModelAndAnimation.StartAnimationBlend(4, 10, 0, mAnimationSpeed, 0);
    mModelAndAnimation.mFrameIndexCounter.mFramePosition = 0x17000;
    mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
    mHasPlayerContact = 0;
}

BOOL BossPackun::AdvanceChaseThenLeap(s32 startKind) {
    if (mCurrentFuncStep == 0) {
        ResetChaseParams();
        if (startKind == 2) {
            mYawKind = BOSS_PACKUN_YAW_KIND_TURN_AROUND;
        }
        if (startKind == 3) {
            mYawKind = BOSS_PACKUN_YAW_KIND_TURN_TO_FACING;
        }
        mStep = BOSS_PACKUN_CHASE_RAMP_ANIMATION_SPEED;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        switch (mStep) {
            case BOSS_PACKUN_CHASE_UNTIL_VERTICAL_TARGET:
                if ((u16) (mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12) == 0) {
                    StartSoundId(SE_EMY_BP_FLAP, &mPos);
                }
                if (mVelocity.y >= mVerticalTarget) {
                    mEntriesRemaining = (AdvanceRandomAndSetCaller() & 0x6000) >> 13;
                    mEntriesRemaining++;
                    if (mEntriesRemaining >= 4) {
                        mEntriesRemaining >>= 1;
                    }
                    mIsEntryCounted = 0;
                    mHasPlayerContact = 0;
                    mSpeedPerCall = mStartAccelerationX;
                    mTargetVelocity.x = gTargetVelocityXByTierAndFacing[mDamageTaken / 30][mFacing];
                    mVerticalCycleFrames = 0;
                    mMaxAnimationSpeed >>= 1;
                    mStep = BOSS_PACKUN_CHASE_FLY_UNTIL_LEAP_START;
                } else {
                    AdvanceVelocityY();
                    AdvancePositionByAngle();
                }
                break;
            case BOSS_PACKUN_CHASE_FLY_UNTIL_LEAP_START: {
                if (mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall > mMaxAnimationSpeed) {
                    mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall -= 0x100;
                }
                mVerticalCycleFrames++;
                if (mVerticalCycleFrames <= 26) {
                    mVelocity.y = -0x800;
                } else {
                    mVelocity.y = 0x800;
                    if (mVerticalCycleFrames == 52) {
                        mVerticalCycleFrames = 0;
                    }
                }
                ApproachTargetVelocityX();
                AdvancePositionByAngle();
                if ((u16) (mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12) == 0) {
                    StartSoundId(SE_EMY_BP_FLAP, &mPos);
                }
                BOOL isLeapStart = FALSE;
                if (mIsEntryCounted == 0 && mYawKind == BOSS_PACKUN_YAW_KIND_NONE) {
                    if (mFacing == FACING_RIGHT) {
                        if (mNearestPlayerOffset.mX >= 32 && mNearestPlayerOffset.mX <= mChaseDistance) {
                            mIsEntryCounted = 1;
                            mEntriesRemaining--;
                            if (mEntriesRemaining == 0) {
                                isLeapStart = 1;
                                mVelocity.x = gLeapVelocityXByTierAndFacing[mDamageTaken / 30][mFacing];
                                mSpeedPerCall = 0x100;
                                if (mPos.x >= gRightScrollBounds[0] - 0x30000) {
                                    mVelocity.x = mVelocity.x >> 1;
                                }
                                if (mPos.x >= gRightScrollBounds[0] - 0x20000) {
                                    mVelocity.x = mVelocity.x >> 2;
                                }
                            }
                        }
                    } else {
                        if (mNearestPlayerOffset.mX <= -32 && mNearestPlayerOffset.mX >= -mChaseDistance) {
                            mIsEntryCounted = 1;
                            mEntriesRemaining--;
                            if (mEntriesRemaining == 0) {
                                isLeapStart = 1;
                                mVelocity.x = gLeapVelocityXByTierAndFacing[mDamageTaken / 30][mFacing];
                                mSpeedPerCall = 0x100;
                                if (mPos.x <= gLeftScrollBounds[0] + 0x30000) {
                                    mVelocity.x = mVelocity.x >> 1;
                                }
                                if (mPos.x <= gLeftScrollBounds[0] + 0x20000) {
                                    mVelocity.x = mVelocity.x >> 2;
                                }
                            }
                        }
                    }
                }
                if (isLeapStart != 0) {
                    mStep = BOSS_PACKUN_CHASE_UNTIL_LEAP_FRAME;
                    break;
                }
                BOOL isEdgeReached = FALSE;
                if (mFacing == FACING_RIGHT) {
                    if (mPos.x >= gRightScrollBounds[0] - ((mChaseDistance - 24) << 12)) {
                        isEdgeReached = 1;
                    }
                } else {
                    if (mPos.x <= ((mChaseDistance - 24) << 12) + gLeftScrollBounds[0]) {
                        isEdgeReached = 1;
                    }
                }
                if (isEdgeReached != 0) {
                    mSpeedPerCall = mStartAccelerationX;
                    mFacing ^= 1;
                    mTargetVelocity.x = gTargetVelocityXByTierAndFacing[mDamageTaken / 30][mFacing];
                    mYawKind = BOSS_PACKUN_YAW_KIND_TURN_AROUND;
                    mYawSpeed = 0x40;
                }
                if (mYawKind != BOSS_PACKUN_YAW_KIND_NONE) {
                    if (mYawSpeed < 0x400) {
                        mYawSpeed += mYawSpeedPerCall;
                    }
                    if (mFacing == FACING_RIGHT) {
                        mRotation.mAngleY = mRotation.mAngleY + mYawSpeed;
                        if (mRotation.mAngleY >= 0x2800) {
                            mRotation.mAngleY = 0x2800;
                            mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                            mIsEntryCounted = 0;
                        }
                    } else {
                        mRotation.mAngleY = mRotation.mAngleY - mYawSpeed;
                        if (mRotation.mAngleY <= -0x2800) {
                            mRotation.mAngleY = -0x2800;
                            mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                            mIsEntryCounted = 0;
                        }
                    }
                }
                break;
            }
            case BOSS_PACKUN_CHASE_UNTIL_LEAP_FRAME: {
                u32 frameNumber = (((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition) << 4) >> 16;
                if (frameNumber >= 22 && frameNumber < 25) {
                    mVerticalTarget = -0x8000;
                    mVerticalAcceleration = -0xc00;
                    mAnimationIndex = 0;
                    mModelAndAnimation.StartAnimationBlend(0, 10, 0x40000000, 0x800, 0);
                    StartSoundId(SE_EMY_BP_ATTACK, &mPos);
                    mUnk_6e6 = 1;
                    mHasPlayerContact = 0;
                    mStep = BOSS_PACKUN_CHASE_LEAP_ANIMATION_END;
                } else if (mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall < 0x2000) {
                    mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall += 0x400;
                }
                break;
            }
            case BOSS_PACKUN_CHASE_LEAP_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    mAnimationIndex = 1;
                    mModelAndAnimation.StartAnimationBlend(1, 10, 0, 0x2000, 0);
                    mUnk_6e6 = 2;
                    mCounter = 5;
                    mStep = BOSS_PACKUN_CHASE_FALL_UNTIL_LANDED;
                }
                break;
            case BOSS_PACKUN_CHASE_FALL_UNTIL_LANDED: {
                ApproachTargetVelocityY();
                AdvancePositionByAngle();
                if (mCounter == 0) {
                    BOOL isLanded = FALSE;
                    if (mVelocity.y < 0) {
                        if (mPos.y <= mHomePos.y) {
                            mPos.y = mHomePos.y;
                            isLanded = 1;
                        }
                    }
                    if (isLanded) {
                        CreateSecondManagerEmitterWithWord(0x12, mPos, &mPos.y);
                        CreateSecondEmitterAt(0x13, mPos);
                        if (mHasPlayerContact != 0) {
                            mAnimationIndex = 5;
                            mModelAndAnimation.StartAnimationBlend(5, 10, 0x40000000, 0x800, 0);
                            StartShakeOnMatchingSlots(6, mContainingRectId);
                            mStep = BOSS_PACKUN_CHASE_LANDED_ANIMATION_END;
                        } else {
                            SetCurrentFunc(&BossPackun::AdvanceSlamAndCreateEmitters, 0);
                        }
                        mUnk_6e6 = 0;
                    }
                } else {
                    mCounter--;
                }
                break;
            }
            case BOSS_PACKUN_CHASE_LANDED_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    mAnimationIndex = 6;
                    mModelAndAnimation.StartAnimationBlend(6, 10, 0x40000000, 0x800, 0);
                    mVelocity.x = 0;
                    mVelocity.y = 0;
                    mStep = BOSS_PACKUN_CHASE_RECOVER_ANIMATION_END;
                } else if (mCounter != 0) {
                    mCounter--;
                }
                break;
            case BOSS_PACKUN_CHASE_RECOVER_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    ResetChaseParams();
                    mStep = BOSS_PACKUN_CHASE_RAMP_ANIMATION_SPEED;
                }
                mModelAndAnimation.AdvanceAnimationBlend();
                break;
            case BOSS_PACKUN_CHASE_RAMP_ANIMATION_SPEED: {
                if (mYawKind == BOSS_PACKUN_YAW_KIND_TURN_AROUND) {
                    mRotation.mAngleY += gBossPackunAngleYPerCallByFacing[mFacing];
                    if (mRotation.mAngleY == gBossPackunAngleYLimitByFacing[mFacing]) {
                        mFacing ^= 1;
                        mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                    }
                } else if (mYawKind == BOSS_PACKUN_YAW_KIND_TURN_TO_FACING) {
                    if (mYawSpeed < 0x400) {
                        mYawSpeed += mYawSpeedPerCall;
                    }
                    if (mFacing == FACING_RIGHT) {
                        mRotation.mAngleY = mRotation.mAngleY + mYawSpeed;
                        if (mRotation.mAngleY >= 0x2800) {
                            mRotation.mAngleY = 0x2800;
                            mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                            mIsEntryCounted = 0;
                        }
                    } else {
                        mRotation.mAngleY = mRotation.mAngleY - mYawSpeed;
                        if (mRotation.mAngleY <= -0x2800) {
                            mRotation.mAngleY = -0x2800;
                            mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                            mIsEntryCounted = 0;
                        }
                    }
                }
                AdvanceVelocityY();
                AdvancePositionByAngle();
                if ((u16) (mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12) == 0) {
                    StartSoundId(SE_EMY_BP_FLAP, &mPos);
                }
                s32 maxAnimationSpeed = mMaxAnimationSpeed;
                s32 animationSpeed = mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall;
                if (animationSpeed < maxAnimationSpeed) {
                    if (mAnimationSpeed == animationSpeed &&
                        (((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16) == 25) {
                        s32 rampedSpeed = animationSpeed + mAnimationSpeedPerCycle;
                        if (rampedSpeed >= maxAnimationSpeed) {
                            rampedSpeed = maxAnimationSpeed;
                        }
                        mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall = rampedSpeed;
                    }
                    s32 nextSpeed = mAnimationSpeed + mAnimationSpeedPerCycle;
                    if (nextSpeed == mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall &&
                        (u16) (mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12) == 0) {
                        mNextVelocityY += 0xa00;
                        mVelocity.y = mNextVelocityY;
                        mAnimationSpeed = mAnimationSpeed + mAnimationSpeedPerCycle;
                    }
                }
                if (mCounter == 0 && mMaxAnimationSpeed == mModelAndAnimation.mFrameIndexCounter.mSpeedPerCall) {
                    mVerticalTarget = 0x1800;
                    mStep = BOSS_PACKUN_CHASE_UNTIL_VERTICAL_TARGET;
                    if (mDamageTaken < 30) {
                        mVerticalAcceleration = 0x80;
                    } else if (mDamageTaken < 60) {
                        mVerticalAcceleration = 0x200;
                    } else {
                        mVerticalAcceleration = 0x400;
                    }
                } else if (mCounter != 0) {
                    mCounter--;
                }
                break;
            }
        }
    }
    return TRUE;
}

inline BossPackunFn BossPackun::AdvanceFallThenSlamFunc() {
    return &BossPackun::AdvanceFallThenSlam;
}
const s16 gBossPackunAngleYPerCallByFacing[2] = {-0x400, 0x400};
BOOL BossPackun::AdvanceSlamAndCreateEmitters(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mAnimationIndex = 10;
        mModelAndAnimation.StartAnimationBlend(10, 10, 0x40000000, 0x800, 0);
        StartShakeOnMatchingSlots(3, mContainingRectId);
        StartSoundId(SE_EMY_BP_SLIP, &mPos);
        mVelocity.x >>= 10;
        mVelocity.y = 0;
        mCounter = 40;
        mStep = 0;
        mHasCreatedEmitters = 0;
        mWasDamaged = 0;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        s32 frameNumber = mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12;
        if ((u16) frameNumber == 22 && mHasCreatedEmitters == 0) {
            mHasCreatedEmitters = 1;
            if (mFacing != FACING_RIGHT) {
                CreateSecondEmitterAt(20, mPos);
                CreateSecondEmitterAt(21, mPos);
            } else {
                CreateSecondEmitterAt(22, mPos);
                CreateSecondEmitterAt(23, mPos);
            }
        } else if (mDamageableKind != BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP && (u16) frameNumber == 31) {
            mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP;
            StartSoundId(SE_EMY_BP_UPSIDE_DOWN, &mPos);
            StartShakeOnMatchingSlots(6, mContainingRectId);
            if (mFacing != FACING_RIGHT) {
                CreateSecondManagerEmitterWithWord(8, mPos, &mPos.y);
                CreateSecondManagerEmitterWithWord(9, mPos, &mPos.y);
                CreateSecondManagerEmitterWithWord(10, mPos, &mPos.y);
            } else {
                CreateSecondManagerEmitterWithWord(11, mPos, &mPos.y);
                CreateSecondManagerEmitterWithWord(12, mPos, &mPos.y);
                CreateSecondManagerEmitterWithWord(13, mPos, &mPos.y);
            }
            SetCurrentFunc(&BossPackun::AdvanceDamageableWithEmitter, 0);
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceDamageableWithEmitter(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mSpeedPerCall = 0;
        mVelocity.x = 0;
        mStep = BOSS_PACKUN_DAMAGE_START_ANIMATION_END;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        BOOL isEmitting = TRUE;
        if (mDamageTaken < 0x5a) {
            if (ApplyBoundsContactDamage() == -1) {
                return isEmitting;
            }
            if (mWasDamaged == 1) {
                isEmitting = 0;
            }
        } else {
            isEmitting = 0;
        }
        mModelAndAnimation.AdvanceAnimationBlend();
        switch (mStep) {
            case BOSS_PACKUN_DAMAGE_START_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    if (mDamageTaken < 0x5a) {
                        if (mWasDamaged == 0) {
                            mAnimationIndex = 12;
                            mModelAndAnimation.StartAnimationBlend(12, 10, 0, 0x800, 0);
                            mCounter = (3 - mDamageTaken / 30) * 180;
                            mStep = BOSS_PACKUN_DAMAGE_COUNTER_OR_DAMAGE;
                        } else {
                            SetCurrentFunc(&BossPackun::AdvanceAnimationThenJumpOrChase, 0);
                        }
                    } else {
                        SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
                    }
                }
                break;
            case BOSS_PACKUN_DAMAGE_COUNTER_OR_DAMAGE:
                if (mWasDamaged == 0) {
                    if (mCounter != 0) {
                        mCounter--;
                    } else {
                        mAnimationIndex = 3;
                        mModelAndAnimation.StartAnimationBlend(3, 10, 0x40000000, 0x800, 0);
                        mStep = BOSS_PACKUN_DAMAGE_END_ANIMATION_END;
                    }
                } else {
                    SetCurrentFunc(&BossPackun::AdvanceAnimationThenJumpOrChase, 0);
                }
                break;
            case BOSS_PACKUN_DAMAGE_END_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    if (mDamageTaken < 0x5a) {
                        SetCurrentFunc(&BossPackun::AdvanceAnimationThenJumpOrChase, 0);
                    } else {
                        SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
                    }
                } else if ((((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition << 4) >> 16) >= 10) {
                    isEmitting = 0;
                }
                break;
        }
        if (isEmitting != 0) {
            Vector emitterPos(mBoundsAnchorPos);
            emitterPos.y = emitterPos.y - 0x8000;
            mEmitterHandle = KeepOrCreateSecondEmitterEntry(mEmitterHandle, 0x18, emitterPos, NULL, NULL, NULL, NULL);
            StartSoundIdUnlessRunning(SE_EMY_BP_PIYO, &mPos);
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceAnimationThenResume(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mAnimationIndex = 2;
        mModelAndAnimation.StartAnimationBlend(2, 0, 0x40000000, 0x800, 0);
        mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            if (mDamageTaken < 0x5a) {
                SetCurrentFunc(&BossPackun::AdvanceAnimationThenJumpOrChase, 0);
            } else {
                SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
            }
        } else if (mDamageTaken >= 0x5a) {
            SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceAnimationThenJumpOrChase(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mAnimationIndex = 11;
        mModelAndAnimation.StartAnimationBlend(11, 10, 0x40000000, 0x800, 0);
        mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
            if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                if (mDamageTaken >= 0x3c) {
                    SetCurrentFunc(&BossPackun::AdvanceJumpAndLand, 2);
                } else {
                    SetCurrentFunc(&BossPackun::AdvanceChaseThenLeap, 2);
                }
            } else if (mDamageTaken >= 0x3c) {
                SetCurrentFunc(&BossPackun::AdvanceJumpAndLand, 0);
            } else {
                SetCurrentFunc(&BossPackun::AdvanceChaseThenLeap, 1);
            }
        }
    }
    return TRUE;
}

const s16 gBossPackunAngleYLimitByFacing[2] = {-0x3000, 0x3000};
const s16 gBossPackunYawPerCallByFacing[2] = {-0x400, 0x400};
BOOL BossPackun::AdvanceJumpAndLand(s32 startKind) {
    if (mCurrentFuncStep == 0) {
        mAnimationIndex = 4;
        mModelAndAnimation.StartAnimationBlend(4, 10, 0, 0x800, 0);
        mVelocity.x = 0;
        mHasPlayerContact = 0;
        mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP;
        mJointOverrideKind = BOSS_PACKUN_OVERRIDE_FIRST_SECOND;
        if (startKind == 2) {
            mYawKind = BOSS_PACKUN_YAW_KIND_TURN_AROUND;
        }
        mStep = BOSS_PACKUN_JUMP_LOWER_FIRST_JOINT_ANGLE;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        switch (mStep) {
            case BOSS_PACKUN_JUMP_LOWER_FIRST_JOINT_ANGLE:
                mPos.y -= 0x1000;
                mFirstJointRotation.mAngleY -= 0x800;
                mSecondJointRotation.mAngleY += 0x800;
                if (mFirstJointRotation.mAngleY == -0x3000) {
                    mStep = BOSS_PACKUN_JUMP_UNTIL_COUNTER;
                    mCounter = 5;
                }
                break;
            case BOSS_PACKUN_JUMP_UNTIL_COUNTER:
                mCounter--;
                if (mCounter == 0) {
                    StartSoundId(SE_EMY_BP_FLAP, &mPos);
                    mStep = BOSS_PACKUN_JUMP_RAISE_FIRST_JOINT_ANGLE;
                }
                break;
            case BOSS_PACKUN_JUMP_RAISE_FIRST_JOINT_ANGLE:
                if (mYawKind != BOSS_PACKUN_YAW_KIND_NONE) {
                    mRotation.mAngleY += gBossPackunYawPerCallByFacing[mFacing];
                    if (mRotation.mAngleY == gBossPackunYawTargetByFacing[mFacing]) {
                        mFacing ^= 1;
                        mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                    }
                }
                mPos.y += 0x2000;
                mFirstJointRotation.mAngleY += 0x1000;
                mSecondJointRotation.mAngleY -= 0x1000;
                if (mFirstJointRotation.mAngleY == 0) {
                    mJointOverrideKind = BOSS_PACKUN_OVERRIDE_NONE;
                    mHasPlayerContact = 0;
                    mVelocity.y = 0x4800;
                    mVerticalAcceleration = -0x200;
                    mStep = BOSS_PACKUN_JUMP_FLY_UNTIL_LANDED;
                    CreateSecondEmitterAt(0x11, mPos);
                }
                break;
            case BOSS_PACKUN_JUMP_FLY_UNTIL_LANDED: {
                if (mYawKind != BOSS_PACKUN_YAW_KIND_NONE) {
                    mRotation.mAngleY += gBossPackunYawPerCallByFacing[mFacing];
                    if (mRotation.mAngleY == gBossPackunYawTargetByFacing[mFacing]) {
                        mFacing ^= 1;
                        mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                    }
                }
                AdvanceVelocityY();
                AdvancePositionByAngle();
                BOOL isLanded = FALSE;
                if (mVelocity.y < 0) {
                    if (mPos.y <= mHomePos.y) {
                        mPos.y = mHomePos.y;
                        isLanded = 1;
                    }
                }
                if (isLanded) {
                    CreateSecondEmitterAt(0x11, mPos);
                    if (mFacing == FACING_RIGHT) {
                        mVelocity.x = 0x1800;
                    } else {
                        mVelocity.x = -0x1800;
                    }
                    mVelocity.y = 0x4800;
                    mCounter = (u8) (((AdvanceRandomAndSetCaller() & 0x1000) >> 12) + 1);
                    mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP;
                    mHasPlayerContact = 0;
                    StartSoundId(SE_EMY_BP_FLAP, &mPos);
                    mStep = BOSS_PACKUN_JUMP_HOP_COUNTER_OR_CONTACT;
                }
                if (mVelocity.y <= 0 || mVelocity.y >= 0x3000 ||
                    ((((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition) << 4) >> 16) != 12) {
                    mModelAndAnimation.AdvanceAnimationBlend();
                }
                break;
            }
            case BOSS_PACKUN_JUMP_HOP_COUNTER_OR_CONTACT: {
                AdvanceVelocityY();
                AdvancePositionByAngle();
                BOOL isLandedAgain = FALSE;
                if (mVelocity.y < 0) {
                    if (mPos.y <= mHomePos.y) {
                        mPos.y = mHomePos.y;
                        isLandedAgain = 1;
                    }
                }
                if (isLandedAgain) {
                    CreateSecondEmitterAt(0x11, mPos);
                    if (mHasPlayerContact != 0 || mCounter == 0) {
                        mStep = BOSS_PACKUN_JUMP_UNTIL_FACING_FRAME;
                        mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_NOT_BY_STOMP;
                    } else {
                        mCounter--;
                        mVelocity.y = 0x4800;
                        StartSoundId(SE_EMY_BP_FLAP, &mPos);
                    }
                } else if (mFacing == FACING_RIGHT) {
                    if (mPos.x >= gRightScrollBounds[0] - 0x10000) {
                        mVelocity.x = -mVelocity.x;
                        mYawKind = BOSS_PACKUN_YAW_KIND_TURN_AROUND;
                        mYawSpeed = 0x80;
                        mFacing ^= 1;
                    }
                } else {
                    if (mPos.x <= gLeftScrollBounds[0] + 0x10000) {
                        mVelocity.x = -mVelocity.x;
                        mYawKind = BOSS_PACKUN_YAW_KIND_TURN_AROUND;
                        mYawSpeed = 0x80;
                        mFacing ^= 1;
                    }
                }
                if (mVelocity.y <= 0 || mVelocity.y >= 0x3000 ||
                    ((((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition) << 4) >> 16) != 12) {
                    mModelAndAnimation.AdvanceAnimationBlend();
                }
                break;
            }
            case BOSS_PACKUN_JUMP_UNTIL_FACING_FRAME:
                mModelAndAnimation.AdvanceAnimationBlend();
                if (mYawKind == BOSS_PACKUN_YAW_KIND_NONE &&
                    ((((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition) << 4) >> 16) == 25) {
                    if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                        mStep = BOSS_PACKUN_JUMP_ROTATE_FACING;
                    } else {
                        SetCurrentFunc(&BossPackun::AdvanceChaseThenLeap, 0);
                    }
                }
                break;
            case BOSS_PACKUN_JUMP_ROTATE_FACING:
                mModelAndAnimation.AdvanceAnimationBlend();
                mRotation.mAngleY += gBossPackunYawPerCallByFacing[mFacing];
                if (gBossPackunYawTargetByFacing[mFacing] == mRotation.mAngleY) {
                    mFacing ^= 1;
                    mCounter = 20;
                    mStep = BOSS_PACKUN_JUMP_UNTIL_COUNTER_AND_FRAME;
                }
                break;
            case BOSS_PACKUN_JUMP_UNTIL_COUNTER_AND_FRAME:
                if (mCounter == 0 &&
                    ((((u32) mModelAndAnimation.mFrameIndexCounter.mFramePosition) << 4) >> 16) == 25) {
                    SetCurrentFunc(&BossPackun::AdvanceChaseThenLeap, 0);
                } else {
                    mModelAndAnimation.AdvanceAnimationBlend();
                    if (mCounter != 0) {
                        mCounter--;
                    }
                }
                break;
        }
        if (mStep >= BOSS_PACKUN_JUMP_HOP_COUNTER_OR_CONTACT &&
            mStep <= BOSS_PACKUN_JUMP_UNTIL_FACING_FRAME && mYawKind != BOSS_PACKUN_YAW_KIND_NONE) {
            if (mYawSpeed < 0x400) {
                mYawSpeed += 0x80;
            }
            if (mFacing == FACING_RIGHT) {
                mRotation.mAngleY = mRotation.mAngleY + mYawSpeed;
                if (mRotation.mAngleY >= 0x2800) {
                    mRotation.mAngleY = 0x2800;
                    mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                }
            } else {
                mRotation.mAngleY = mRotation.mAngleY - mYawSpeed;
                if (mRotation.mAngleY <= -0x2800) {
                    mRotation.mAngleY = -0x2800;
                    mYawKind = BOSS_PACKUN_YAW_KIND_NONE;
                }
            }
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceFallThenSlam(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_FALL_SLAM;
        mSpeedPerCall = 0;
        mVelocity.x = 0;
        mStep = BOSS_PACKUN_FALL_UNTIL_ANIMATION_END;
        if ((u32) mAnimationIndex <= 1) {
            mStep = BOSS_PACKUN_FALL_UNTIL_HOME;
        } else if (mAnimationIndex == 4) {
            mAnimationIndex = 0;
            mModelAndAnimation.StartAnimationBlend(0, 10, 0x40000000, 0x800, 0);
            mVerticalTarget = -0x8000;
            mVerticalAcceleration = -0xc00;
            mStep = BOSS_PACKUN_FALL_UNTIL_ANIMATION_END;
        } else if (mAnimationIndex == 11) {
            SetCurrentFunc(&BossPackun::AdvanceSlamAndCreateEmitters, 0);
        } else if (mDamageTaken < 0x5a) {
            SetCurrentFunc(&BossPackun::AdvanceAnimationThenResume, 0);
        } else {
            SetCurrentFunc(&BossPackun::AdvanceDefeatFog, 0);
        }
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        switch (mStep) {
            case BOSS_PACKUN_FALL_UNTIL_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0) {
                    mAnimationIndex = 1;
                    mModelAndAnimation.StartAnimationBlend(1, 10, 0, 0x2000, 0);
                    mStep = BOSS_PACKUN_FALL_UNTIL_HOME;
                }
                break;
            case BOSS_PACKUN_FALL_UNTIL_HOME:
                ApproachTargetVelocityY();
                AdvancePositionByAngle();
                if (mVelocity.y < 0 && mPos.y <= mHomePos.y) {
                    mPos.y = mHomePos.y;
                    CreateSecondEmitterAt(0x11, mPos);
                    SetCurrentFunc(&BossPackun::AdvanceSlamAndCreateEmitters, 0);
                }
                break;
        }
    }
    return TRUE;
}

const s16 gBossPackunYawTargetByFacing[2] = {-0x3000, 0x3000};
BOOL BossPackun::AdvanceDefeatScaleUpThenDown(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        ((SlotPlayer *) coop_near_player())->mStompChainCount = 0;  // PORT: coop, was GetObjectBySlot(0)
        gSharedSlotIndex = 0;
        gTimeRemainingGateFlags |= 0x10;
        StopSeqAndClearRequest(0x3c);
        mIsExecuteHoldSkipped = 1;
        CreateSecondEmitterAt(0x19, mPos);
        CreateSecondEmitterAt(0x1a, mPos);
        CreateSecondEmitterAt(0x1b, mPos);
        CreateSecondEmitterAt(0x1c, mPos);
        CreateSecondEmitterAt(0x1d, mPos);
        mIsDefeated = 1;
        mDefeatFrames = 0;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        if (mDefeatFrames < 8) {
            mScaleFactor.x += 0x400;
            mScaleFactor.y -= 0x200;
        } else {
            mScaleFactor.x -= 0x400;
            mScaleFactor.y += 0x200;
        }
        mDrawScale.x = MUL_FIXED12_ROUNDED(mScaleFactor.x, mScale.x);
        mDrawScale.y = MUL_FIXED12_ROUNDED(mScaleFactor.y, mScale.y);
        mDrawScale.z = MUL_FIXED12_ROUNDED(mScaleFactor.z, mScale.z);
        mDefeatFrames++;
        if (mDefeatFrames == 7) {
            ((SlotPlayer *) coop_near_player())->TryJumpWithSpeed(0x6480, 0, 0, 1, 0);  // PORT: coop, was GetObjectBySlot(0)
        }
        if (mDefeatFrames >= 0x10) {
            mDrawScale.x = mScale.x;
            mDrawScale.y = mScale.y;
            mDrawScale.z = mScale.z;
            SetCurrentFunc(HandlerFor(HANDLER_ADVANCE_DEFEAT_FOG), 0);
        }
    }
    return TRUE;
}

BOOL BossPackun::AdvanceDefeatFog(s32 funcArgument) {
    if (mCurrentFuncStep == 0) {
        ((SlotPlayer *) coop_near_player())->mStompChainCount = 0;  // PORT: coop, was GetObjectBySlot(0)
        gSharedSlotIndex = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(0x3c);
        mIsExecuteHoldSkipped = 1;
        mAnimationIndex = 2;
        mModelAndAnimation.StartAnimationBlend(2, 0, 0x40000000, 0x800, 0);
        mStep = BOSS_PACKUN_DEFEAT_UNTIL_ANIMATION_END;
        mCurrentFuncStep++;
    } else if (mCurrentFuncStep != -1) {
        mModelAndAnimation.AdvanceAnimationBlend();
        switch (mStep) {
            case BOSS_PACKUN_DEFEAT_UNTIL_ANIMATION_END:
                if (mModelAndAnimation.mFrameIndexCounter.IsAtEnd() != 0 && mIsFogEnabled == 0) {
                    mAnimationIndex = 13;
                    mModelAndAnimation.StartAnimationBlend(13, 2, 0x40000000, 0x800, 0);
                    mFogRampKind = BOSS_PACKUN_FOG_RAMP_RAISE;
                    mIsFogFlashing = 0;
                    G3X_SetFog(1, 0, 2, 0x1800);
                    mFogDensity = 0x80;
                    u32 fogWord = mFogDensity;
                    fogWord = (fogWord << 24) | (fogWord << 16) | (fogWord << 8) | fogWord;
                    for (s32 i = 0; i < 8; i++) {
                        mFogTable[i] = fogWord;
                    }
                    G3X_SetFogTable(mFogTable);
                    reg_G3X_FOG_COLOR = 0x1f7fff;
                    mIsFogEnabled = 1;
                    mFirstDefeatEmitterHandle = 0;
                    mSecondDefeatEmitterHandle = 0;
                    mStep = BOSS_PACKUN_DEFEAT_UNTIL_FLASH_FRAME;
                    mFogRampCount = 0;
                }
                break;
            case BOSS_PACKUN_DEFEAT_UNTIL_FLASH_FRAME:
                if ((u16) (mModelAndAnimation.mFrameIndexCounter.mFramePosition >> 12) == 0x22) {
                    mIsFogFlashing = 1;
                    mFogRampRemaining = 6;
                    mStep = BOSS_PACKUN_DEFEAT_RAMP_FOG_PULSES;
                    mFogFrames = 0;
                    SetSecondManagerPolygonAttrBits(0x8000);
                }
                break;
            case BOSS_PACKUN_DEFEAT_RAMP_FOG_PULSES:
                if (mFogRampKind == BOSS_PACKUN_FOG_RAMP_RAISE) {
                    mFogDensity += 12;
                    mFogRampRemaining--;
                    if (mFogRampRemaining == 0) {
                        mFogRampRemaining = 4;
                        mFogRampKind = BOSS_PACKUN_FOG_RAMP_LOWER;
                    }
                } else if (mFogRampKind == BOSS_PACKUN_FOG_RAMP_LOWER) {
                    mFogDensity -= 12;
                    mFogRampRemaining--;
                    if (mFogRampRemaining == 0) {
                        mFogRampRemaining = 6;
                        mFogRampKind = BOSS_PACKUN_FOG_RAMP_RAISE;
                        mFogRampCount++;
                        if (mFogRampCount == 2) {
                            mStep = BOSS_PACKUN_DEFEAT_RAISE_FOG_TO_FULL;
                        }
                    }
                }
                {
                    u32 fogWordAgain = mFogDensity;
                    fogWordAgain = (fogWordAgain << 24) | (fogWordAgain << 16) | (fogWordAgain << 8) | fogWordAgain;
                    for (s32 i = 0; i < 8; i++) {
                        mFogTable[i] = fogWordAgain;
                    }
                }
                G3X_SetFogTable(mFogTable);
                break;
            case BOSS_PACKUN_DEFEAT_RAISE_FOG_TO_FULL:
                if (mFogDensity < 0xff) {
                    if (mFogDensity >= 0xf8) {
                        mFogDensity = 0xff;
                    } else {
                        mFogDensity += 8;
                    }
                } else {
                    mFogRampRemaining = 20;
                    mStep = BOSS_PACKUN_DEFEAT_UNTIL_FOG_FRAMES;
                }
                {
                    u32 fogWordThird = mFogDensity;
                    fogWordThird = (fogWordThird << 24) | (fogWordThird << 16) | (fogWordThird << 8) | fogWordThird;
                    for (s32 i = 0; i < 8; i++) {
                        mFogTable[i] = fogWordThird;
                    }
                }
                G3X_SetFogTable(mFogTable);
                break;
            case BOSS_PACKUN_DEFEAT_UNTIL_FOG_FRAMES:
                if (mFogFrames >= 0x50) {
                    Vector shiftedAnchorPos(mColliderAnchorPos);
                    if (mFacing == FACING_RIGHT) {
                        shiftedAnchorPos.x = shiftedAnchorPos.x - 0x10000;
                    } else {
                        shiftedAnchorPos.x = shiftedAnchorPos.x + 0x10000;
                    }
                    CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 0, &shiftedAnchorPos, NULL, NULL, NULL);
                    CreateSecondEmitterAt(0, shiftedAnchorPos);
                    CreateSecondEmitterAt(1, shiftedAnchorPos);
                    CreateSecondEmitterAt(2, shiftedAnchorPos);
                    CreateSecondEmitterAt(3, shiftedAnchorPos);
                    CreateSecondEmitterAt(4, shiftedAnchorPos);
                    CreateSecondEmitterAt(5, shiftedAnchorPos);
                    ClearSecondManagerPolygonAttrBits();
                    RequestEndAndAdjustEntry(1);
                }
                break;
        }
        if (mIsFogFlashing != 0) {
            mFogFrames++;
            Vector shiftedAnchorPos(mColliderAnchorPos);
            if (mFacing == FACING_RIGHT) {
                shiftedAnchorPos.x = shiftedAnchorPos.x - 0x10000;
            } else {
                shiftedAnchorPos.x = shiftedAnchorPos.x + 0x10000;
            }
            if (mFirstDefeatEmitterHandle == 0) {
                StartSoundId(SE_EMY_BOSS_DEATH, &mPos);
            }
            mFirstDefeatEmitterHandle = KeepOrCreateSecondEmitterEntry(mFirstDefeatEmitterHandle, 6, shiftedAnchorPos,
                                                                       0, 0, 0, GetEmitterKeeper());
            mSecondDefeatEmitterHandle = KeepOrCreateSecondEmitterEntry(mSecondDefeatEmitterHandle, 7, shiftedAnchorPos,
                                                                        0, 0, 0, GetEmitterKeeper());
        }
    }
    return TRUE;
}

void BossPackun::AdvanceCurrentFunc(s32 funcArgument) {
    FindNearestSlotObject(&mNearestPlayerOffset.mX, &mNearestPlayerOffset.mY);
    (this->*mCurrentFunc)(funcArgument);
}

void BossPackun::UpdateBlink() {
    if (mFogRampKind != 0) {
        return;
    }
    if (mBlinkTimer <= 0) {
        return;
    }
    mBlinkTimer--;
    if ((mBlinkTimer & 3) == 0) {
        mIsFogEnabled ^= 1;
    }
    if (mBlinkTimer != 0) {
        return;
    }
    mCollider.AddToColliderList();
    mIsFogEnabled = 0;
}

void BossPackun::PlaceAndAddFirstBounds(s32 horizontalOffset, s32 verticalOffset, s16 rotation) {
    mFirstBounds.SetupFromArgs(this, horizontalOffset, verticalOffset + (mBoundsAnchorPos.y - mPos.y), -0x1000, 0x10000,
                               -0x10000, rotation, 0, NULL);
    mFirstBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mFirstBounds.AddToList();
}

void BossPackun::PlaceAndAddSecondBounds(s32 horizontalOffset, s32 verticalOffset, s16 rotation) {
    mSecondBounds.SetupFromArgs(this, horizontalOffset, verticalOffset + (mBoundsAnchorPos.y - mPos.y), -0x1000,
                                0x10000, -0x10000, rotation, 0, NULL);
    mSecondBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mSecondBounds.AddToList();
}

void BossPackun::PlaceAndAddMiddleBounds(s32 horizontalOffset, s32 verticalOffset) {
    mMiddleBounds.SetupFromArgs(this, horizontalOffset, verticalOffset + (mBoundsAnchorPos.y - mPos.y), -0x1000, 0xe000,
                                -0xe000, 0, 0, NULL);
    mMiddleBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mMiddleBounds.AddToList();
}

BOOL BossPackun::AdvanceNormalState() {
    AdvanceCurrentFunc(0);
    UpdateBlink();
    if (mBlinkTimer != 0 || mCurrentFunc == &BossPackun::AdvanceDefeatFog || mDamageTaken >= 0x5a) {
        mCollider.RemoveFromColliderList();
        mFirstBounds.RemoveFromList();
        mSecondBounds.RemoveFromList();
        mMiddleBounds.RemoveFromList();
    } else if (mCurrentFunc == &BossPackun::AdvanceUntilBitSet) {
        PlaceAndAddFirstBounds(mBoundsAnchorPos.x - mPos.x + 0x14000, 0xe000, -0x2000);
        PlaceAndAddSecondBounds(mBoundsAnchorPos.x - mPos.x - 0x1c000, 0xe000, 0x2000);
        mColliderOffsetX = mColliderAnchorPos.x - mPos.x + 0x20000;
        mColliderOffsetY = mColliderAnchorPos.y - mPos.y;
        mColliderHalfWidth = 0x2c000;
        mColliderHalfHeight = 0x10000;
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        PointLine *boundsPtr = &mFirstBounds;
        boundsPtr->RefreshPointsFromOwner();
        boundsPtr = &mSecondBounds;
        boundsPtr->RefreshPointsFromOwner();
        boundsPtr = &mMiddleBounds;
        boundsPtr->RefreshPointsFromOwner();
    } else if (mDamageableKind == BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP) {
        if (mFacing == FACING_RIGHT) {
            s32 firstBoundsOffset = mBoundsAnchorPos.x - mPos.x - 0x14000;
            PlaceAndAddFirstBounds(firstBoundsOffset, 0x18000, 0x2000);
            PlaceAndAddMiddleBounds(firstBoundsOffset + 0x1a000, 0x26000);
            PlaceAndAddSecondBounds(mBoundsAnchorPos.x - mPos.x + 0x20000, 0x18000, -0x2000);
            mColliderOffsetX = mColliderAnchorPos.x - mPos.x - 0x20000;
        } else {
            PlaceAndAddFirstBounds(mBoundsAnchorPos.x - mPos.x + 0x14000, 0x18000, -0x2000);
            s32 secondBoundsOffset = mBoundsAnchorPos.x - mPos.x - 0x20000;
            PlaceAndAddSecondBounds(secondBoundsOffset, 0x18000, 0x2000);
            PlaceAndAddMiddleBounds(secondBoundsOffset + 0x1a000, 0x26000);
            mColliderOffsetX = mColliderAnchorPos.x - mPos.x + 0x20000;
        }
        mColliderOffsetY = mColliderAnchorPos.y - mPos.y;
        SetColliderHalfWidthAndSlamOffset(this);
        mColliderHalfHeight = 0x10000;
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        PointLine *boundsPtrAgain = &mFirstBounds;
        boundsPtrAgain->RefreshPointsFromOwner();
        boundsPtrAgain = &mSecondBounds;
        boundsPtrAgain->RefreshPointsFromOwner();
        boundsPtrAgain = &mMiddleBounds;
        boundsPtrAgain->RefreshPointsFromOwner();
    } else {
        mColliderOffsetX = mColliderAnchorPos.x - mPos.x;
        mColliderOffsetY = mColliderAnchorPos.y - mPos.y + 0x4000;
        mColliderHalfWidth = 0x10000;
        mColliderHalfHeight = 0x12000;
        mCollider.mParams.mOffsetX = mColliderOffsetX;
        mCollider.mParams.mOffsetY = mColliderOffsetY;
        mCollider.mParams.mHalfWidth = mColliderHalfWidth;
        mCollider.mParams.mHalfHeight = mColliderHalfHeight;
        mFirstBounds.RemoveFromList();
        mSecondBounds.RemoveFromList();
        mMiddleBounds.RemoveFromList();
    }
    mUnk_6a0 = IsOutsideView();
    RequestEndIfOutOfBounds(0);
    {
        Vector anchorCopy(mBoundsAnchorPos);
        SetAimPosFromVector(&anchorCopy);
    }
    SetAimRequested(1);
    if (mContactTimer != 0) {
        mContactTimer--;
    }
    return TRUE;
}

void BossPackun::SetCallbackUser(void *user) {
    mModelAndAnimation.mRenderObject.mPtrUser = user;
}

void ApplyJointRotations(NNSG3dRS *renderState) {
    BossPackun *boss = (BossPackun *) renderState->mRenderObj->mPtrUser;
    if (boss->mJointOverrideKind == BOSS_PACKUN_OVERRIDE_FIRST_SECOND) {
        if (renderState->mC[1] == BOSS_PACKUN_ROTATED_JOINT_FIRST) {
            renderState->mJntAnmResult->mFlag &= ~2;
            WriteRotationMatrixZ(&gScratchMatrix, boss->mFirstJointRotation.mAngleZ);
            ConcatRotationMatrixY(&gScratchMatrix, boss->mFirstJointRotation.mAngleY);
            ConcatRotationMatrixX(&gScratchMatrix, boss->mFirstJointRotation.mAngleX);
            CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
        } else if (renderState->mC[1] == BOSS_PACKUN_ROTATED_JOINT_SECOND) {
            renderState->mJntAnmResult->mFlag &= ~2;
            WriteRotationMatrixZ(&gScratchMatrix, boss->mSecondJointRotation.mAngleZ);
            ConcatRotationMatrixY(&gScratchMatrix, boss->mSecondJointRotation.mAngleY);
            ConcatRotationMatrixX(&gScratchMatrix, boss->mSecondJointRotation.mAngleX);
            CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
        }
    } else if (boss->mJointOverrideKind == BOSS_PACKUN_OVERRIDE_THIRD) {
        if (renderState->mC[1] == BOSS_PACKUN_ROTATED_JOINT_THIRD) {
            renderState->mJntAnmResult->mFlag &= ~2;
            WriteRotationMatrixZ(&gScratchMatrix, boss->mThirdJointRotation.mAngleZ);
            ConcatRotationMatrixY(&gScratchMatrix, boss->mThirdJointRotation.mAngleY);
            ConcatRotationMatrixX(&gScratchMatrix, boss->mThirdJointRotation.mAngleX);
            CopyMatrix(gScratchMatrix.mAxes.mElements, renderState->mJntAnmResult->mRot.mElements);
        }
    }
}

void BossPackun::SetRenderObjectCallback(NNSG3dSbcCallBackFunc callback) {
    mModelAndAnimation.SetRenderObjectCallback(callback, NULL, 6, 2);
}

void BossPackun::RefreshNodePositions() {
    MtxFx43 nodeMatrix;
    mModelAndAnimation.TryGetNodeMatrix(5, &nodeMatrix);
    Vec3 anchorOffset = gBoundsAnchorOffset;
    MTX_MultVec43(&anchorOffset, &nodeMatrix, &mBoundsAnchorPos);
    mModelAndAnimation.TryGetNodeMatrix(3, &nodeMatrix);
    Vec3 firstOrigin = {0, 0, 0};
    MTX_MultVec43(&firstOrigin, &nodeMatrix, &mColliderAnchorPos);
    mModelAndAnimation.TryGetNodeMatrix(7, &nodeMatrix);
    Vec3 secondOrigin = {0, 0, 0};
    MTX_MultVec43(&secondOrigin, &nodeMatrix, &mUnk_648);
}

s32 BossPackun::DrawObject() {
    Vector drawPos(mPos);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, mRotation.mAngleX, mRotation.mAngleY, mRotation.mAngleZ);
    mModelAndAnimation.mDrawMatrix = gScratchMatrix;
    if (mIsDefeated == 0) {
        RefreshDrawScale();
    }
    if (mIsFogEnabled != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mModelAndAnimation.mModelResource, 1);
        ModelRenderAnimationBlend *modelPtr = &mModelAndAnimation;
        modelPtr->DrawWithScale(&mDrawScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mModelAndAnimation.mModelResource, 0);
    } else {
        ModelRenderAnimationBlend *modelPtrAgain = &mModelAndAnimation;
        modelPtrAgain->DrawWithScale(&mDrawScale);
    }
    RefreshNodePositions();
    return 1;
}

s32 BossPackun::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xc0, gProcessHeap) == 0) {
        return 0;
    }
    SetRenderObjectCallback(ApplyJointRotations);
    SetCallbackUser(this);
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = -0x3000;
    mHomePos.x = mPos.x;
    mHomePos.y = mPos.y;
    mHomePos.z = mPos.z;
    mCollider.SetupCollider(this, &gBossPackunColliderParams, 0);
    mCollider.RemoveFromColliderList();
    mFirstBounds.SetupFromArgs(this, 0, 0x10000, -0x1000, 0x18000, -0x18000, 0x2000, 0, NULL);
    mFirstBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mSecondBounds.SetupFromArgs(this, 0, 0x10000, -0x1000, 0x18000, -0x18000, -0x2000, 0, NULL);
    mSecondBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mMiddleBounds.SetupFromArgs(this, 0, 0x10000, -0x1000, 0x18000, -0x18000, 0, 0, NULL);
    mMiddleBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mColliderHalfWidth = 0x10000;
    mFirstBounds.RemoveFromList();
    mSecondBounds.RemoveFromList();
    mMiddleBounds.RemoveFromList();
    mIsFogEnabled = 0;
    mBlinkTimer = 0;
    mFirstJointRotation.mAngleX = 0;
    mFirstJointRotation.mAngleY = 0;
    mFirstJointRotation.mAngleZ = -0x8000;
    mSecondJointRotation.mAngleX = 0;
    mSecondJointRotation.mAngleY = 0;
    mSecondJointRotation.mAngleZ = 0;
    mThirdJointRotation.mAngleX = 0xa00;
    mThirdJointRotation.mAngleY = -0x800;
    mThirdJointRotation.mAngleZ = 0x2000;
    mDamageTaken = 0;
    mHasPlayerContact = 0;
    mDamageableKind = BOSS_PACKUN_DAMAGEABLE_KIND_BY_STOMP;
    mJointOverrideKind = BOSS_PACKUN_OVERRIDE_NONE;
    mUnk_6e4 = 0;
    mUnk_6ec = 0;
    mUnk_6e6 = 0;
    mEmitterHandle = 0;
    mFirstDefeatEmitterHandle = 0;
    mSecondDefeatEmitterHandle = 0;
    mFogRampKind = 0;
    mContactTimer = 0;
    mIsDefeated = 0;
    mScaleFactor.x = 0x1000;
    mScaleFactor.y = 0x1000;
    mScaleFactor.z = 0x1000;
    SetCurrentFunc(&BossPackun::AdvanceUntilBitSet, 0);
    mEndBoundsSize.mX = 0x200;
    mEndBoundsSize.mY = 0x200;
    mViewBoundsSize.mX = 0x100;
    mViewBoundsSize.mY = 0x100;
    mPendingReactions = 1;
    return 1;
}
inline BossPackunFn BossPackun::HandlerFor(s32 use) {
    return use == HANDLER_ADVANCE_DEFEAT_FOG ? &BossPackun::AdvanceDefeatFog : &BossPackun::AdvanceChaseThenLeap;
}
