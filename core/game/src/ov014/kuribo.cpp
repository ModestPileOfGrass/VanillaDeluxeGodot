#include "ov014/kuribo.h"
#include "types.h"
#include "ov000/common.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"
#include "main/file_slot.h"
#include "ov010/course_camera.h"
#include "main/smoothed_value.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "ov010/common.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/sound_requests.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "registers.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"

#define KURIBO_FOG_PULSE_RAISE_FRAMES 6
#define KURIBO_FOG_PULSE_LOWER_FRAMES 4

enum {
    HANDLER_DEFEAT_WITHOUT_PLAYER_FROM_SPIN_THEN_DEFEAT,
    HANDLER_RECOIL_FROM_RECOIL,
    HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS_GROUND_POUND_DIVE,
    HANDLER_DEFEAT_FINISH_FROM_DEFEAT_FOG,
    HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS_POWER_TINY,
    HANDLER_DEFEAT_FOG_FROM_DEFEAT_WITHOUT_PLAYER,
    HANDLER_DEFEAT_FOG_FROM_DEFEAT_RELEASE_PLAYER,
    HANDLER_UNTIL_FLAG_FROM_TRY_INIT_ON_CREATE,
    HANDLER_MOVE_TO_HOME_FROM_UNTIL_FLAG,
    HANDLER_GROW_FROM_MOVE_TO_HOME,
    HANDLER_MOVE_IN_FACING_FROM_CURRENT_FUNC_OR_DEFAULT,
    HANDLER_MOVE_IN_FACING_FROM_GROW,
    HANDLER_RECOIL_FROM_START_SQUASH_AND_REPEL_PLAYER_UP,
    HANDLER_DEFEAT_CARRY_PLAYER_FROM_START_HURT_OR_DEFEAT,
    HANDLER_FLIP_FACING_AND_ROTATE_FROM_HURT_THROW_PLAYER_AWAY_ANIMATION_END,
    HANDLER_DEFEAT_WITHOUT_PLAYER_FROM_START_HURT_OR_DEFEAT,
    HANDLER_DEFEAT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS,
    HANDLER_FLIP_FACING_AND_ROTATE_FROM_HURT_THROW_PLAYER_AWAY_RESUME,
    HANDLER_HURT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS_POWER_TINY,
    HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING,
    HANDLER_HURT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS_GROUND_POUND_DIVE,
    HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING_CHECK,
    HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS,
    HANDLER_FLIP_FACING_AND_ROTATE_FROM_RESOLVE_BOUNDS_CONTACTS,
    HANDLER_MOVE_IN_FACING_FROM_FLIP_FACING_AND_ROTATE_BY_WALL,
    HANDLER_SPIN_THEN_DEFEAT_FROM_REACT_TO_PLAYER_ATTACK,
    HANDLER_RECOIL_FROM_REACT_TO_GIANT_CONTACT_CHECK,
    HANDLER_RECOIL_FROM_REACT_TO_GIANT_CONTACT,
    HANDLER_DEFEAT_RELEASE_PLAYER_FROM_DEFEAT_CARRY_PLAYER,
    HANDLER_HURT_THROW_PLAYER_AWAY_FROM_HURT_CARRY_PLAYER,
    HANDLER_HURT_CARRY_PLAYER_FROM_START_HURT_OR_DEFEAT,
    HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING_ON_TILE_CONTACT,
    HANDLER_MOVE_IN_FACING_FROM_FLIP_FACING_AND_ROTATE_BY_CHANCE,
};

inline KuriboFn Kuribo::HandlerFor(s32 use) {
    return use == HANDLER_MOVE_IN_FACING_FROM_FLIP_FACING_AND_ROTATE_BY_CHANCE ? &Kuribo::AdvanceMoveInFacing
           : use == HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING_ON_TILE_CONTACT
               ? &Kuribo::AdvanceFlipFacingAndRotate
           : use == HANDLER_HURT_CARRY_PLAYER_FROM_START_HURT_OR_DEFEAT         ? &Kuribo::AdvanceHurtCarryPlayer
           : use == HANDLER_HURT_THROW_PLAYER_AWAY_FROM_HURT_CARRY_PLAYER       ? &Kuribo::AdvanceHurtThrowPlayerAway
           : use == HANDLER_DEFEAT_RELEASE_PLAYER_FROM_DEFEAT_CARRY_PLAYER      ? &Kuribo::AdvanceDefeatReleasePlayer
           : use == HANDLER_RECOIL_FROM_REACT_TO_GIANT_CONTACT            ? &Kuribo::AdvanceRecoil
           : use == HANDLER_RECOIL_FROM_REACT_TO_GIANT_CONTACT_CHECK      ? &Kuribo::AdvanceRecoil
           : use == HANDLER_SPIN_THEN_DEFEAT_FROM_REACT_TO_PLAYER_ATTACK        ? &Kuribo::AdvanceSpinThenDefeat
           : use == HANDLER_MOVE_IN_FACING_FROM_FLIP_FACING_AND_ROTATE_BY_WALL  ? &Kuribo::AdvanceMoveInFacing
           : use == HANDLER_FLIP_FACING_AND_ROTATE_FROM_RESOLVE_BOUNDS_CONTACTS ? &Kuribo::AdvanceFlipFacingAndRotate
           : use == HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS ? &Kuribo::AdvanceHurtThrowPlayerAway
           : use == HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING_CHECK    ? &Kuribo::AdvanceFlipFacingAndRotate
           : use == HANDLER_HURT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS_GROUND_POUND_DIVE
               ? &Kuribo::AdvanceHurtCarryPlayer
           : use == HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING ? &Kuribo::AdvanceFlipFacingAndRotate
           : use == HANDLER_HURT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS_POWER_TINY ? &Kuribo::AdvanceHurtCarryPlayer
           : use == HANDLER_FLIP_FACING_AND_ROTATE_FROM_HURT_THROW_PLAYER_AWAY_RESUME
               ? &Kuribo::AdvanceFlipFacingAndRotate
           : use == HANDLER_DEFEAT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS ? &Kuribo::AdvanceDefeatCarryPlayer
           : use == HANDLER_DEFEAT_WITHOUT_PLAYER_FROM_START_HURT_OR_DEFEAT  ? &Kuribo::AdvanceDefeatWithoutPlayer
           : use == HANDLER_FLIP_FACING_AND_ROTATE_FROM_HURT_THROW_PLAYER_AWAY_ANIMATION_END
               ? &Kuribo::AdvanceFlipFacingAndRotate
           : use == HANDLER_DEFEAT_CARRY_PLAYER_FROM_START_HURT_OR_DEFEAT ? &Kuribo::AdvanceDefeatCarryPlayer
           : use == HANDLER_RECOIL_FROM_START_SQUASH_AND_REPEL_PLAYER_UP  ? &Kuribo::AdvanceRecoil
           : use == HANDLER_MOVE_IN_FACING_FROM_GROW                      ? &Kuribo::AdvanceMoveInFacing
           : use == HANDLER_MOVE_IN_FACING_FROM_CURRENT_FUNC_OR_DEFAULT   ? &Kuribo::AdvanceMoveInFacing
           : use == HANDLER_GROW_FROM_MOVE_TO_HOME                        ? &Kuribo::AdvanceGrow
           : use == HANDLER_MOVE_TO_HOME_FROM_UNTIL_FLAG                  ? &Kuribo::AdvanceMoveToHome
           : use == HANDLER_UNTIL_FLAG_FROM_TRY_INIT_ON_CREATE            ? &Kuribo::AdvanceUntilFlag
           : use == HANDLER_DEFEAT_FOG_FROM_DEFEAT_RELEASE_PLAYER         ? &Kuribo::AdvanceDefeatFog
           : use == HANDLER_DEFEAT_FOG_FROM_DEFEAT_WITHOUT_PLAYER         ? &Kuribo::AdvanceDefeatFog
           : use == HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS_POWER_TINY
               ? &Kuribo::AdvanceHurtThrowPlayerAway
           : use == HANDLER_DEFEAT_FINISH_FROM_DEFEAT_FOG ? &Kuribo::AdvanceDefeatFinish
           : use == HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS_GROUND_POUND_DIVE
               ? &Kuribo::AdvanceHurtThrowPlayerAway
           : use == HANDLER_DEFEAT_WITHOUT_PLAYER_FROM_SPIN_THEN_DEFEAT ? &Kuribo::AdvanceDefeatWithoutPlayer
                                                                        : &Kuribo::AdvanceRecoil;
}

static inline BOOL IsCurrentFuncEqualForBoundsContacts(KuriboFn *funcPtr, KuriboFn *otherFuncPtr) {
    return *funcPtr == *otherFuncPtr;
}

static inline BOOL IsCurrentFuncEqualForSquash(KuriboFn *funcPtr, KuriboFn *otherFuncPtr) {
    return *funcPtr == *otherFuncPtr;
}

const s16 gKuriboFlipRotationStepsByWall[2] = {0x400, -0x400};
const s16 gKuriboFlipRotationStepsByChance[2] = {0x200, -0x200};
const s32 gKuriboRecoilVelocityX[2] = {0x4000, -0x4000};
const s32 gKuriboGiantEmitterOffsetX[2] = {0x2c000, -0x2c000};
const s32 gKuriboContactEmitterOffsetX[2] = {-0x10000, 0x10000};
const s32 gKuriboMoveVelocityMedium[2] = {0x1000, -0x1000};
const s32 gKuriboMoveVelocityFast[2] = {0x1400, -0x1400};
const s32 gKuriboMoveVelocitySlow[2] = {0xc00, -0xc00};
const s32 gKuriboKnockBackSpeed[2] = {0x2000, -0x2000};
const s32 gKuriboScoreKindByDamageLevel[3] = {4, 5, 6};
const TileBoundsRecord gKuriboSideBounds = {1, 0x7f000, 0x10000, {0x30000}};
const TileBoundsRecord gKuriboTopBounds = {1, -0x2c000, 0x2c000, {0x4000, 0, 0}};
const ColliderParams gKuriboSecondColliderParams = {0, 0x18000, 0x20000, 0x16000, 4,
                                                    0, 0xd3,    0xfbfe,  0,       ResolveEnemyOrPlayerContact};
const ColliderParams gKuriboColliderParams = {0, 0x50000, 0x30000, 0x24000, 4,
                                              0, 0xd3,    0xfbfe,  0,       ResolveEnemyOrPlayerContact};

ProcessKindRecord gKuriboRecord = {{CreateKuribo, 0xef, 0x1e}, Kuribo::LoadKuriboFiles};

Process *CreateKuribo(void) {
    return new Kuribo();
}

BOOL Kuribo::LoadKuriboFiles() {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KURIBO_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KURIBO_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KURIBO_NSBTP, 0);
    LoadKoopaKeyNsbmd();
    return TRUE;
}

BOOL Kuribo::SetCurrentFunc(KuriboFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != NULL) {
            mCurrentFuncStep = -1;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = 0;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void Kuribo::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == NULL) {
        SetCurrentFunc(HandlerFor(HANDLER_MOVE_IN_FACING_FROM_CURRENT_FUNC_OR_DEFAULT), 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

void Kuribo::UpdateScalePulse() {
    ReactiveObject *thisObject = this;
    if ((u16) (mCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0 ||
        (u16) (mSecondCollider.mContactCategoryBits & COLLIDER_CONTACT_CATEGORY_SCALE_PULSE) != 0) {
        thisObject->mScalePulseRemaining = 0x18;
        thisObject->mScalePulse = 0x1000;
    }
    if (thisObject->mScalePulseRemaining != 0) {
        thisObject->mScalePulseRemaining--;
        if ((thisObject->mScalePulseRemaining & 4) != 0) {
            thisObject->mScalePulse += 0x80;
        } else {
            thisObject->mScalePulse -= 0x80;
        }
    }
}

void Kuribo::PlaceAndAddMiddleBounds() {
    mMiddleBounds.SetupFromArgs(this, mBoundsAnchorPos.x - 0x10000 - mPos.x, mBoundsAnchorPos.y + 0x28000 - mPos.y,
                                mBoundsAnchorPos.x + 0x10000 - mPos.x, mBoundsAnchorPos.y + 0x28000 - mPos.y);
    mMiddleBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mMiddleBounds.AddToList();
    mBoundsActive = 1;
}

void Kuribo::PlaceAndAddLeftBounds() {
    mLeftBounds.SetupFromArgs(this, mBoundsAnchorPos.x - 0x30000 - mPos.x, mBoundsAnchorPos.y - 0x14000 - mPos.y,
                              mBoundsAnchorPos.x - 0x10000 - mPos.x, mBoundsAnchorPos.y + 0x28000 - mPos.y);
    mLeftBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mLeftBounds.AddToList();
    mBoundsActive = 1;
}

void Kuribo::PlaceAndAddRightBounds() {
    mRightBounds.SetupFromArgs(this, mBoundsAnchorPos.x + 0x30000 - mPos.x, mBoundsAnchorPos.y - 0x14000 - mPos.y,
                               mBoundsAnchorPos.x + 0x10000 - mPos.x, mBoundsAnchorPos.y + 0x28000 - mPos.y);
    mRightBounds.mLineFlags = POINT_LINE_FLAG_SLOT_PLAYER_GROUP_ONLY;
    mRightBounds.AddToList();
    mBoundsActive = 1;
}

void Kuribo::StartSquashAndRepelPlayerUp(SlotPlayer *player, BOOL isSmallJump) {
    if (mSquashTimer < 0x12) {
        KuriboFn recoilFunc = HandlerFor(HANDLER_RECOIL_FROM_START_SQUASH_AND_REPEL_PLAYER_UP);
        if (!IsCurrentFuncEqualForSquash(&mCurrentFunc, &recoilFunc)) {
            mSquashTimer = 0x20;
            mSquashFrames = 0;
        }
    }
    player->mMoveSpeed = 0;
    Vector *velocity = &player->mVelocity;
    s32 velocityZ = velocity->z;
    s32 velocityY = velocity->y;
    player->mVelocity.x = 0;
    player->mVelocity.y = velocityY;
    player->mVelocity.z = velocityZ;
    if (isSmallJump != 0) {
        player->TryJumpWithSpeed(0x4000, 0, 1, 1, 0);
    } else {
        player->TryJumpWithSpeed(0x6000, 0, 1, 1, 0);
    }
}

BOOL Kuribo::StartHurtOrDefeat(s32 defeatOnly) {
    BOOL defeated = FALSE;
    if (defeatOnly == 0) {
        if (mDamage >= 0x10e) {
            mHaltPlayer = 0;
            DisableContacts();
            mDefeatWithoutPlayer = 0;
            SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_CARRY_PLAYER_FROM_START_HURT_OR_DEFEAT), 0);
            AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x48000, mOwnerSlot);
            defeated = 1;
        } else {
            SetCurrentFunc(HandlerFor(HANDLER_HURT_CARRY_PLAYER_FROM_START_HURT_OR_DEFEAT), 0);
        }
    } else if (mDamage >= 0x10e) {
        mHaltPlayer = 0;
        DisableContacts();
        mDefeatWithoutPlayer = 1;
        SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_WITHOUT_PLAYER_FROM_START_HURT_OR_DEFEAT), 0);
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x48000, mOwnerSlot);
        defeated = 1;
    }
    if (mDamage < 0x5a) {
        mDamageLevel = 0;
    } else if (mDamage < 0xb4) {
        mDamageLevel = 1;
    } else {
        mDamageLevel = 2;
    }
    return defeated;
}

void Kuribo::ResolveBoundsContacts() {
    if (mBoundsActive == 0) {
        return;
    }
    Vector riderPosition;
    BOOL hasGroupOneRider = FALSE;
    BOOL hasGroupZeroRider = FALSE;
    SlotPlayer *groupOneRider;
    LineAttachment *riderNode = mMiddleBounds.mFirstRider;
    while (riderNode != NULL) {
        SlotPlayer *rider = (SlotPlayer *) riderNode->mOwner;
        if (rider->mGroup == 1) {
            hasGroupOneRider = 1;
            groupOneRider = rider;
        } else if (rider->mGroup == 0) {
            hasGroupZeroRider = 1;
        }
        riderNode = riderNode->mNextObject;
    }
    riderNode = mRightBounds.mFirstRider;
    while (riderNode != NULL) {
        SlotPlayer *rider = (SlotPlayer *) riderNode->mOwner;
        if (rider->mGroup == 1) {
            hasGroupOneRider = 1;
            groupOneRider = rider;
        } else if (rider->mGroup == 0) {
            hasGroupZeroRider = 1;
        }
        riderNode = riderNode->mNextObject;
    }
    riderNode = mLeftBounds.mFirstRider;
    while (riderNode != NULL) {
        SlotPlayer *rider = (SlotPlayer *) riderNode->mOwner;
        if (rider->mGroup == 1) {
            hasGroupOneRider = 1;
            groupOneRider = rider;
        } else if (rider->mGroup == 0) {
            hasGroupZeroRider = 1;
        }
        riderNode = riderNode->mNextObject;
    }
    if (hasGroupOneRider != 0) {
        mOwnerSlot = groupOneRider->mOwnerSlot;
        if (groupOneRider->mPower == SLOT_PLAYER_STATE_POWER_GIANT) {
            if (mPlayerVelocityY < 0) {
                mHaltPlayer = 1;
                mDefeatWithoutPlayer = 0;
                StartFlash();
                SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS), 0);
                mStomperSlot = groupOneRider->mOwnerSlot;
                AddGaugeValueClamped((s8) mStomperSlot, 10);
                StartSoundId(SE_EMY_BK_FUMARE_BY_HUGE, &mPos);
                StartSoundId(SE_PLY_HIP_ATTACK_H, &mPos);
                AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x48000, mOwnerSlot);
                DisableContacts();
            } else {
                Vector *pos = &groupOneRider->mPos;
                riderPosition.x = pos->x;
                riderPosition.y = pos->y;
                riderPosition.z = pos->z;
                s32 moveSpeed = 0x4000;
                if (riderPosition.x < mPos.x) {
                    moveSpeed = -moveSpeed;
                }
                Vector *velocity = &groupOneRider->mVelocity;
                velocity->x = moveSpeed;
                groupOneRider->mMoveSpeed = moveSpeed;
                s32 velocityZ = velocity->z;
                s32 velocityY = velocity->y;
                s32 velocityX = velocity->x;
                groupOneRider->mVelocity.x = velocityX;
                groupOneRider->mVelocity.y = velocityY;
                groupOneRider->mVelocity.z = velocityZ;
                groupOneRider->TryJumpWithSpeed(0x6000, 0, 1, 1, 0);
            }
            return;
        } else if (groupOneRider->mPower == SLOT_PLAYER_STATE_POWER_TINY) {
            KuriboFn throwFunc = HandlerFor(HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS_POWER_TINY);
            if (!IsCurrentFuncEqualForBoundsContacts(&mCurrentFunc, &throwFunc)) {
                KuriboFn carryFunc = HandlerFor(HANDLER_HURT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS_POWER_TINY);
                if (!IsCurrentFuncEqualForBoundsContacts(&mCurrentFunc, &carryFunc)) {
                    if ((groupOneRider->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
                        Vector *pos = &groupOneRider->mPos;
                        riderPosition.x = pos->x;
                        riderPosition.y = pos->y;
                        riderPosition.z = pos->z;
                        {
                            Vector emitterPos(riderPosition.x, riderPosition.y, riderPosition.z + 0x40000);
                            CreateEmitterAt(0xe2, &emitterPos);
                        }
                        mFlashRemaining = 5;
                        mFlashToggle = 1;
                        mDamage += 0x1e;
                        StartSoundId(SE_EMY_KURIBO_FUMU, &mPos);
                        StartHurtOrDefeat(1);
                    }
                    StartSquashAndRepelPlayerUp(groupOneRider, 1);
                }
            }
        } else if ((groupOneRider->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) != 0) {
            KuriboFn groundPoundThrowFunc =
                HandlerFor(HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS_GROUND_POUND_DIVE);
            if (!IsCurrentFuncEqualForBoundsContacts(&mCurrentFunc, &groundPoundThrowFunc)) {
                KuriboFn groundPoundCarryFunc =
                    HandlerFor(HANDLER_HURT_CARRY_PLAYER_FROM_RESOLVE_BOUNDS_CONTACTS_GROUND_POUND_DIVE);
                if (!IsCurrentFuncEqualForBoundsContacts(&mCurrentFunc, &groundPoundCarryFunc)) {
                    Vector *pos = &groupOneRider->mPos;
                    riderPosition.x = pos->x;
                    riderPosition.y = pos->y;
                    riderPosition.z = pos->z;
                    StartFlash();
                    mStomperPosY = riderPosition.y;
                    mStomperSlot = groupOneRider->mOwnerSlot;
                    mResumeFunc = HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_FROM_RESOLVE_BOUNDS_CONTACTS);
                    groupOneRider->TryStartBlockedWithAnimation(1);
                    StartSoundId(SE_EMY_BIG_KURIBO_DAMAGE, &mPos);
                    mDamage += 0x5a;
                    u16 damageLevel = mDamageLevel;
                    if (!StartHurtOrDefeat(0)) {
                        (this)->AddScoreAtOffsetUnlessTwoSlots(gKuriboScoreKindByDamageLevel[damageLevel], 0, 0x48000,
                                                               mOwnerSlot);
                    }
                }
            }
        } else {
            KuriboFn hurtThrowFunc = HandlerFor(HANDLER_HURT_THROW_PLAYER_AWAY_FROM_RESOLVE_BOUNDS_CONTACTS);
            if (IsCurrentFuncEqualForBoundsContacts(&mCurrentFunc, &hurtThrowFunc)) {
                if (groupOneRider->mVelocity.y < 0) {
                    groupOneRider->TryJumpWithSpeed(0x4000, 0, 1, 1, 0);
                }
                if ((groupOneRider->mActionFlags & PLAYER_FLAG_THROWN_AWAY) == 0) {
                    groupOneRider->TryJumpWithSpeed(0x4000, 0, 1, 1, 0);
                }
                return;
            } else {
                StartSquashAndRepelPlayerUp(groupOneRider, 0);
            }
        }
    } else if (hasGroupZeroRider != 0) {
        ReactiveObject *thisObject = this;
        thisObject->mScalePulseRemaining = 0x18;
        thisObject->mScalePulse = 0x1000;
        Kuribo::ReactToProjectile();
    }
}

void Kuribo::EnableContacts() {
    mBoundsActive = 1;
    mCollider.AddToColliderList();
    mSecondCollider.AddToColliderList();
    mMiddleBounds.AddToList();
    mLeftBounds.AddToList();
    mRightBounds.AddToList();
}

void Kuribo::DisableContacts() {
    mBoundsActive = 0;
    mCollider.RemoveFromColliderList();
    mSecondCollider.RemoveFromColliderList();
    mMiddleBounds.RemoveFromList();
    mLeftBounds.RemoveFromList();
    mRightBounds.RemoveFromList();
}

static inline BOOL IsCurrentFuncEqualForRecoil(KuriboFn *funcPtr, KuriboFn *otherFuncPtr) {
    return *funcPtr == *otherFuncPtr;
}

void Kuribo::RefreshColliderBounds() {
    s32 power = GetObjectBySlot(gCurrentSlot)->mPower;
    u16 previousPlayerIsGiant = mPlayerIsGiant;
    if (power == 3) {
        mPlayerIsGiant = 1;
    } else {
        mPlayerIsGiant = 0;
    }
    if (previousPlayerIsGiant != mPlayerIsGiant) {
        if (mPlayerIsGiant != 0) {
            mColliderOffsetX = 0;
            mColliderOffsetY = 0x38000;
            mColliderHalfWidth = 0;
            mColliderHalfHeight = 0x10000;
        } else {
            mColliderOffsetX = 0;
            mColliderOffsetY = 0x50000;
            mColliderHalfWidth = 0;
            mColliderHalfHeight = 0x24000;
        }
    }
    mCollider.mParams.mOffsetX = mColliderOffsetX;
    mCollider.mParams.mOffsetY = mColliderOffsetY;
    mCollider.mParams.mHalfWidth = mColliderHalfWidth;
    mCollider.mParams.mHalfHeight = mColliderHalfHeight;
}

static inline BOOL IsCurrentFuncEqualForFlip(KuriboFn *funcPtr, KuriboFn *otherFuncPtr) {
    return *funcPtr == *otherFuncPtr;
}

static inline BOOL IsCurrentFuncEqualForPowerThree(KuriboFn *funcPtr, KuriboFn *otherFuncPtr) {
    return *funcPtr == *otherFuncPtr;
}

void Kuribo::UpdateFlash() {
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

void Kuribo::StartFlash() {
    mFlashToggle = 0;
    mFlashIntervalTimer = 0;
    mFlashRemaining = 0x40;
}

void Kuribo::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    if (GetBlueShellSlideKind(reactiveObject) == 1) {
        u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
        PlaneVector knockBackVector;
        knockBackVector.mX = gKuriboKnockBackSpeed[nearestHorizontalSignBit];
        knockBackVector.mY = 0x2000;
        if (mKnockBackTimer == 0) {
            reactiveObject->KnockBackOrNudgeLight(&knockBackVector);
            mKnockBackTimer = 0x10;
            Vector *pos = &reactiveObject->mPos;
            Vector emitterPos = *pos;
            emitterPos.x += gKuriboContactEmitterOffsetX[nearestHorizontalSignBit];
            emitterPos.y += 0x8000;
            emitterPos.z = 0x200000;
            CreateEmitterAt(0x56, &emitterPos);
            CreateEmitterAt(0x57, &emitterPos);
        }
    } else {
        reactiveObject->TryTakeDamage(this, 0, 0x4000, 0);
    }
}

void Kuribo::ReactToStomp() {}

void Kuribo::ReactToProjectile() {
    if (mFlashRemaining != 0) {
        return;
    }
    mFlashRemaining = 5;
    mFlashToggle = 1;
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    mDamage += 10;
    if (StartHurtOrDefeat(1) != 0) {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
    }
}

void Kuribo::ReactToPlayerAttack() {
    DisableContacts();
    SetCurrentFunc(HandlerFor(HANDLER_SPIN_THEN_DEFEAT_FROM_REACT_TO_PLAYER_ATTACK), 0);
    StartSoundId(SE_EMY_DOWN_BY_PUNCH, &mPos);
}

void Kuribo::ReactToGiantContact() {
    SlotPlayer *ownerSlotObject = GetObjectBySlot(mOwnerSlot);
    if (mRecoilTimer != 0) {
        return;
    }
    u8 nearestHorizontalSignBit = GetNearestHorizontalSignBit(this, &mPos);
    Vector emitterPos;
    s32 y = mPos.y;
    s32 x = mPos.x;
    s32 emitterY = y + 0x50000;
    emitterPos.x = x + gKuriboGiantEmitterOffsetX[nearestHorizontalSignBit];
    emitterPos.y = emitterY;
    emitterPos.z = 0x200000;
    CreateSecondEmitterAt(8, emitterPos);
    CreateSecondEmitterAt(9, emitterPos);
    CreateSecondEmitterAt(10, emitterPos);
    PlaneVector knockBackVector;
    knockBackVector.mX = gKuriboKnockBackSpeed[nearestHorizontalSignBit];
    knockBackVector.mY = 0x2000;
    if (mKnockBackTimer == 0) {
        ownerSlotObject->KnockBackOrNudgeLight(&knockBackVector);
        mKnockBackTimer = 0x10;
    }
    KuriboFn recoilFunc = HandlerFor(HANDLER_RECOIL_FROM_REACT_TO_GIANT_CONTACT_CHECK);
    if (!IsCurrentFuncEqualForPowerThree(&mCurrentFunc, &recoilFunc)) {
        mRecoilTimer = 0x20;
        mVelocity.x = gKuriboRecoilVelocityX[nearestHorizontalSignBit ^ 1];
        mTargetVelocity.x = 0;
        mResumeFunc = mCurrentFunc;
        SetCurrentFunc(HandlerFor(HANDLER_RECOIL_FROM_REACT_TO_GIANT_CONTACT), 0);
    }
}

void Kuribo::ReactToRecordedContact() {}

void Kuribo::ReactToEnemyContact() {}

void Kuribo::ReactToMovingPlayer() {}

void Kuribo::ReactToGroundPoundDive() {}

void Kuribo::ReactToBlueShellSlide() {
    StartFlash();
    mDamage += 90;
    StartSoundId(SE_EMY_BOSS_DAMAGE, &mPos);
    u16 damageLevel = mDamageLevel;
    if (StartHurtOrDefeat(1) == 0) {
        AddScoreAtOffsetUnlessTwoSlots(gKuriboScoreKindByDamageLevel[damageLevel], 0, 0x48000, mOwnerSlot);
    } else {
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
    }
    Kuribo::ReactToGiantContact();
}

void Kuribo::AdvanceFogTable() {
    switch (mFogState) {
        case KURIBO_FOG_STATE_START_FOG: {
            mFogPulseDirection = KURIBO_FOG_PULSE_RAISE;
            mUnk_7db = 0;
            G3X_SetFog(1, 0, 2, 0x1800);
            mFogTableByte = 0x80;
            u32 fogByte = mFogTableByte;
            u32 fogTableEntry = (fogByte << 24) | (fogByte << 16) | (fogByte << 8) | fogByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = fogTableEntry;
            }
            G3X_SetFogTable(mFogTable);
            reg_G3X_FOG_COLOR = 0x1f7fff;
            mFogState = KURIBO_FOG_STATE_START_PULSE;
            mFogPulseCount = 0;
            mIsFogEnabled = 1;
            break;
        }
        case KURIBO_FOG_STATE_START_PULSE:
            mUnk_7db = 1;
            mFogPulseTimer = KURIBO_FOG_PULSE_RAISE_FRAMES;
            mFogState = KURIBO_FOG_STATE_PULSE_FOG;
            mUnk_7d9 = 0;
            SetSecondManagerPolygonAttrBits(0x8000);
            break;
        case KURIBO_FOG_STATE_PULSE_FOG: {
            if (mFogPulseDirection == KURIBO_FOG_PULSE_RAISE) {
                mFogTableByte += 12;
                mFogPulseTimer--;
                if (mFogPulseTimer == 0) {
                    mFogPulseTimer = KURIBO_FOG_PULSE_LOWER_FRAMES;
                    mFogPulseDirection = KURIBO_FOG_PULSE_LOWER;
                }
            } else if (mFogPulseDirection == KURIBO_FOG_PULSE_LOWER) {
                mFogTableByte -= 12;
                mFogPulseTimer--;
                if (mFogPulseTimer == 0) {
                    mFogPulseTimer = KURIBO_FOG_PULSE_RAISE_FRAMES;
                    mFogPulseDirection = KURIBO_FOG_PULSE_RAISE;
                    mFogPulseCount++;
                    if (mFogPulseCount == 2) {
                        mFogState = KURIBO_FOG_STATE_RAISE_FOG_TO_FULL;
                    }
                }
            }
            u32 fogByte = mFogTableByte;
            u32 fogTableEntry = (fogByte << 24) | (fogByte << 16) | (fogByte << 8) | fogByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = fogTableEntry;
            }
            G3X_SetFogTable(mFogTable);
            break;
        }
        case KURIBO_FOG_STATE_RAISE_FOG_TO_FULL: {
            if (mFogTableByte < 255) {
                if (mFogTableByte >= 248) {
                    mFogTableByte = 255;
                } else {
                    mFogTableByte += 8;
                }
            } else {
                mFogPulseTimer = 20;
                mFogState = KURIBO_FOG_STATE_HOLD_AFTER_FULL;
            }
            u32 fogByte = mFogTableByte;
            u32 fogTableEntry = (fogByte << 24) | (fogByte << 16) | (fogByte << 8) | fogByte;
            for (s32 i = 0; i < 8; i++) {
                mFogTable[i] = fogTableEntry;
            }
            G3X_SetFogTable(mFogTable);
            break;
        }
        case KURIBO_FOG_STATE_HOLD_AFTER_FULL:
            if (mUnk_7d9 >= 0x50) {
                mFogState = KURIBO_FOG_STATE_DONE;
            }
            break;
    }
}

void Kuribo::UpdateSquash() {
    if (mSquashTimer != 0) {
        mSquashTimer--;
    } else {
        return;
    }
    if (mSquashTimer >= 24) {
        mSquashPerCall = 0x400;
    } else if (mSquashTimer >= 8) {
        mSquashPerCall = 0x200;
    } else if (mSquashTimer == 1) {
        mSquashScaleY = mScale.x;
        mScale.y = mSquashScaleY;
        return;
    } else {
        mSquashPerCall = 0x100;
    }
    if (mSquashRecovering == 0) {
        mSquashFrames++;
        mSquashScaleY -= mSquashPerCall;
        if (mSquashFrames >= 4) {
            mSquashRecovering ^= 1;
            mSquashFrames = 0;
        }
    } else {
        mSquashScaleY += mSquashPerCall;
        if (mSquashScaleY >= mScale.x) {
            mSquashScaleY = mScale.x;
            mSquashRecovering ^= 1;
        }
    }
    mScale.y = mSquashScaleY;
}

void Kuribo::StartFootstepSoundAtFrame() {
    s32 frame = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
    if (mFootstepTimer != 0) {
        mFootstepTimer--;
    }
    if (mFootstepTimer != 0) {
        return;
    }
    if (mDamageLevel == 2) {
        if (frame == 0x1000 || frame == 0x2000 || frame == 0x10000 || frame == 0x11000) {
            mFootstepTimer = 4;
            StartSoundId(SE_EMY_CHIBI_KURI_WALK, &mPos);
        }
    } else if (frame == 0x1000 || frame == 0x10000) {
        mFootstepTimer = 3;
        StartSoundId(SE_EMY_CHIBI_KURI_WALK, &mPos);
    }
}

void Kuribo::StartFootstepImpactAtFrame() {
    s32 frame = mModel.mFrameIndexCounter.mFramePosition + 0x1000 & -0x1000;
    if (mFootstepTimer != 0) {
        mFootstepTimer--;
    }
    s32 footNumber = 0;
    if (mFootstepTimer == 0) {
        if (mDamageLevel == 2) {
            if (frame == 0x1000 || frame == 0x2000 || frame == 0x10000 || frame == 0x11000) {
                mFootstepTimer = 4;
                StartShakeOnMatchingSlots(4, mContainingRectId);
                StartSoundId(SE_EMY_BIG_KURIBO_WALK, &mPos);
            }
        } else if (frame == 0x1000 || frame == 0x10000) {
            mFootstepTimer = 3;
            StartShakeOnMatchingSlots(4, mContainingRectId);
            StartSoundId(SE_EMY_BIG_KURIBO_WALK, &mPos);
        }
    }
    if (mFootstepEmitterTimer != 0) {
        mFootstepEmitterTimer--;
    }
    if (mFootstepEmitterTimer == 0) {
        if (mDamageLevel == 2) {
            if (frame == 0xf000 || frame == 0x10000 || frame == 0x1e000 || frame == 0x1f000) {
                mFootstepEmitterTimer = 4;
                if (frame == 0xf000 || frame == 0x10000) {
                    footNumber = 2;
                } else {
                    footNumber = 1;
                }
            }
        } else if (frame == 0xf000 || frame == 0x1e000) {
            mFootstepEmitterTimer = 3;
            if (frame == 0xf000) {
                footNumber = 2;
            } else {
                footNumber = 1;
            }
        }
    }
    if (footNumber == 0) {
        return;
    }
    if (mRotation.mAngleY >= 0) {
        if (footNumber == 1) {
            CreateSecondEmitterAt(18, mFirstFootstepPos);
        } else {
            CreateSecondEmitterAt(19, mSecondFootstepPos);
        }
    } else {
        if (footNumber == 1) {
            CreateSecondEmitterAt(20, mFirstFootstepPos);
        } else {
            CreateSecondEmitterAt(21, mSecondFootstepPos);
        }
    }
}

BOOL Kuribo::TryFlagPlayerInRect() {
    u8 ownerRectId = GetObjectBySlot((GetCurrentSlotObject())->mOwnerSlot)->mContainingRectId;
    if (ownerRectId == mContainingRectId) {
        mUnk_7b0 = 1;
        return TRUE;
    }
    return FALSE;
}

BOOL Kuribo::AdvanceUntilFlag(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mFlipHoldTimer = 0x10;
        mModel.StartAnimation(3, 0, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if ((gFlags & ((u64) 1 << (mFirstFlagHandle - 1))) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_MOVE_TO_HOME_FROM_UNTIL_FLAG), 0);
            mUnk_760 |= 0x80000001;
            gViewScrollMode = 3;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceMoveToHome(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(0, 0, 0xc00, 0);
        mVelocity.x = -0x800;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mArrived = 0;
        mAimPosShared = 1;
    } else if (step != -1) {
        AdvancePositionByAngle();
        if (mArrived == 0) {
            StartFootstepSoundAtFrame();
            if (mPos.x <= mHomePosX) {
                mPos.x = mHomePosX;
                mArrived = 1;
                mGrowStartTimer = 30;
                mVelocity.x = 0;
                mVelocity.y = 0;
                mVelocity.z = 0;
                mModel.StartAnimation(3, 0, 0x800, 0);
            }
        } else {
            if (mGrowStartTimer != 0) {
                mGrowStartTimer--;
            }
            if (mGrowStartTimer == 0) {
                SetCurrentFunc(HandlerFor(HANDLER_GROW_FROM_MOVE_TO_HOME), 0);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceGrow(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(4, 0x40000000, 0x800, 0);
        StartSoundId(SE_EMY_KURI_CHANGE_BIG, &mPos);
        StartSeqUnlessCurrent(BGM_BOSS, 0);
        StartShakeOnMatchingSlots(7, mContainingRectId);
        mEdgeZoomActive = 1;
        SetSurpriseRequested(1);
    } else if (step == -1) {
        mUnk_760 &= ~1;
        EnableContacts();
    } else {
        mScale.x += 0x400;
        mDrawOffsetY += 0x3d7;
        if (mDrawOffsetY >= 0x6000) {
            mDrawOffsetY = 0x6000;
        }
        if (mScale.x >= 0x7330) {
            mScale.x = 0x7330;
        }
        mScale.y = mScale.x;
        mScale.z = mScale.x;
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            StartDefaultActionWithGroundMove(GetObjectBySlot(0));
            gCourseGateFlags &= ~1;
            gTimeRemainingGateFlags &= ~0x10;
            PlaceAndAddMiddleBounds();
            PlaceAndAddLeftBounds();
            PlaceAndAddRightBounds();
            mDrawOffsetY = 0x6000;
            mDrawOffset.mY = mDrawOffsetY;
            ClearShakesWrapper();
            SetCurrentFunc(HandlerFor(HANDLER_MOVE_IN_FACING_FROM_GROW), 0);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

void Kuribo::UpdateRandomTexturePattern() {
    if (mTexturePatternTimer != 0) {
        mTexturePatternTimer--;
    } else {
        u32 random = AdvanceRandomAndSetCallerWrapper() >> 16;
        if ((random & 1) != 0) {
            mTexturePatternTimer = (random & 0x7f) + 0x40;
            mTexturePatternPlaying = 1;
            mKuriboNsbtp.SetFrameIndex(0);
        }
    }
    if (mTexturePatternPlaying == 0) {
        return;
    }
    mKuriboNsbtp.AdvanceAnimationFrame();
    if (mKuriboNsbtp.mFrameCounter.IsAtEnd() != 0) {
        mTexturePatternPlaying = 0;
    }
}

BOOL Kuribo::AdvanceMoveInFacing(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    u8 facing = mFacing;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mSquashTimer = 0;
        mKuriboNsbtp.StartAnimation(0, 0x40000000, 0x1000, 0);
        if (mDamageLevel == 0) {
            mModel.StartAnimation(0, 0, 0xc00, 0);
            mVelocity.x = gKuriboMoveVelocitySlow[facing];
            mVelocity.y = 0;
            mVelocity.z = 0;
            mKuriboNsbtp.mFrameCounter.mSpeedPerCall = 0xc00;
        } else if (mDamageLevel == 1) {
            mModel.StartAnimation(0, 0, 0x1000, 0);
            mVelocity.x = gKuriboMoveVelocityMedium[facing];
            mVelocity.y = 0;
            mVelocity.z = 0;
        } else {
            mModel.StartAnimation(0, 0, 0x1400, 0);
            mVelocity.x = gKuriboMoveVelocityFast[facing];
            mVelocity.y = 0;
            mVelocity.z = 0;
            mKuriboNsbtp.mFrameCounter.mSpeedPerCall = 0x1400;
        }
        mVerticalAcceleration = -0x300;
        mSquashScaleY = mScale.y;
    } else if (step != -1) {
        UpdateRandomTexturePattern();
        UpdateSquash();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if ((RefreshTileContactsClearVelocityY() & 4) != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING_ON_TILE_CONTACT), 0);
            mFlipByChance = 0;
            mFlipTimer += 0x20;
        }
        StartFootstepImpactAtFrame();
        if (mFlipTimer != 0) {
            mFlipTimer--;
        } else {
            u32 randomBits = AdvanceRandomAndSetCallerWrapper() >> 16;
            if (mDamageLevel == 2) {
                mFlipTimer = (randomBits & 0x7f) + 0x80;
            } else {
                mFlipTimer = (u16) ((randomBits >> 8) & 0xff) + 0xc0;
            }
            BOOL shouldFlip = TRUE;
            if ((randomBits & 2) != 0) {
                shouldFlip = 0;
            }
            if (shouldFlip) {
                KuriboFn flipFunc = HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING_CHECK);
                if (!IsCurrentFuncEqualForFlip(&mCurrentFunc, &flipFunc)) {
                    SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_FROM_MOVE_IN_FACING), 0);
                    mFlipByChance = 1;
                }
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceFlipFacingAndRotate(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mTargetVelocity.x = 0x1000;
        mTargetVelocity.y = -0x8000;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x300;
        mFacing ^= 1;
        mFlipHoldTimer = 0x20;
        mFlipAnimationEnded = 0;
        mModel.mFrameIndexCounter.ReplaceClampBits(0x40000000);
    } else if (step != -1) {
        UpdateRandomTexturePattern();
        UpdateSquash();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mFlipAnimationEnded == 0) {
            if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mFlipAnimationEnded++;
                mVelocity.x = 0;
                mVelocity.y = 0;
                mVelocity.z = 0;
            }
            StartFootstepImpactAtFrame();
        } else {
            if (mFlipHoldTimer != 0) {
                mFlipHoldTimer--;
            }
            if (mFlipHoldTimer == 1) {
                mModel.mFrameIndexCounter.ReplaceClampBits(0);
            }
            if (mFlipHoldTimer == 0) {
                if (mFlipByChance != 0) {
                    if (AdvanceRotationToLimit(gFacingAngleY, gKuriboFlipRotationStepsByChance) != 0) {
                        SetCurrentFunc(HandlerFor(HANDLER_MOVE_IN_FACING_FROM_FLIP_FACING_AND_ROTATE_BY_CHANCE), 0);
                    }
                } else {
                    if (AdvanceRotationToLimit(gFacingAngleY, gKuriboFlipRotationStepsByWall) != 0) {
                        SetCurrentFunc(HandlerFor(HANDLER_MOVE_IN_FACING_FROM_FLIP_FACING_AND_ROTATE_BY_WALL), 0);
                    }
                }
                StartFootstepImpactAtFrame();
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceRecoil(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(7, 0x40000000, 0x800, 0);
        mKuriboNsbtp.StartAnimation(2, 0x40000000, 0x800, 0);
        mSpeedPerCall = 0x200;
    } else if (step != -1) {
        ApproachTargetVelocityX();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            KuriboFn recoilFunc = HandlerFor(HANDLER_RECOIL_FROM_RECOIL);
            if (IsCurrentFuncEqualForRecoil(&mCurrentFunc, &recoilFunc)) {
                SetCurrentFunc(mResumeFunc, 0);
            }
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        mKuriboNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceHurtCarryPlayer(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
        mKuriboNsbtp.StartAnimation(1, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mFirstTimer = 0x20;
        Vector emitterPos = mPos;
        emitterPos.SetComponents(mPos.x, mPos.y + 0x4c000, mPos.z);
        CreateSecondEmitterAt(11, emitterPos);
        CreateSecondEmitterAt(12, emitterPos);
        CreateSecondEmitterAt(13, emitterPos);
        CreateSecondEmitterAt(14, emitterPos);
        CreateSecondEmitterAt(15, emitterPos);
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        SlotPlayer *slotPlayer = GetObjectBySlot(mStomperSlot);
        Vector anchorPosition;
        Vector *pos = &slotPlayer->mPos;
        s32 x = pos->x;
        anchorPosition.x = x;
        anchorPosition.y = pos->y;
        s32 z = pos->z;
        anchorPosition.z = z;
        s32 anchorY = mBoundsAnchorPos.y;
        anchorPosition.y = anchorY;
        slotPlayer->mPos.x = x;
        slotPlayer->mPos.y = anchorY;
        slotPlayer->mPos.z = z;
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0 && mFirstTimer == 0) {
            SetCurrentFunc(HandlerFor(HANDLER_HURT_THROW_PLAYER_AWAY_FROM_HURT_CARRY_PLAYER), 0);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        mKuriboNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceHurtThrowPlayerAway(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        SlotPlayer *slotPlayer = GetObjectBySlot(mStomperSlot);
        mThrownPlayerSlot = mStomperSlot;
        slotPlayer->EnterDefaultAction();
        Vector slotPlayerPos;
        Vector *pos = &slotPlayer->mPos;
        slotPlayerPos.x = pos->x;
        slotPlayerPos.y = pos->y;
        slotPlayerPos.z = pos->z;
        Vector *velocity = &slotPlayer->mVelocity;
        s32 horizontalSpeed = slotPlayerPos.x < mPos.x ? -0x6000 : 0x6000;
        velocity->x = horizontalSpeed;
        slotPlayer->mMoveSpeed = horizontalSpeed;
        s32 z = velocity->z;
        s32 y = velocity->y;
        s32 x = velocity->x;
        slotPlayer->mVelocity.x = x;
        slotPlayer->mVelocity.y = y;
        slotPlayer->mVelocity.z = z;
        (slotPlayer)->TryJumpWithSpeedIgnoreJumpKey(0x3800, 8, 1, 1, 0);
        s32 newPosY = mStomperPosY;
        s32 slotPlayerZ = slotPlayerPos.z;
        s32 slotPlayerX = slotPlayerPos.x;
        slotPlayerPos.y = newPosY;
        slotPlayer->mPos.x = slotPlayerX;
        slotPlayer->mPos.y = newPosY;
        slotPlayer->mPos.z = slotPlayerZ;
        slotPlayer->mActionFlags |= PLAYER_FLAG_THROWN_AWAY;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mModel.StartAnimation(2, 0x40000000, 0x800, 0);
        mKuriboNsbtp.StartAnimation(4, 0x40000000, 0x800, 0);
        mResumeFunc = HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_FROM_HURT_THROW_PLAYER_AWAY_RESUME);
    } else if (step == -1) {
        GetObjectBySlot(mThrownPlayerSlot)->mMotionFlags &= ~PLAYER_FLAG_FAST_RISE;
    } else {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_FLIP_FACING_AND_ROTATE_FROM_HURT_THROW_PLAYER_AWAY_ANIMATION_END), 0);
            mFlipByChance = 0;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        mKuriboNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceSpinThenDefeat(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mSpinDirection = GetNearestHorizontalSignBit(this, &mPos);
        mSpinSpeed = 0x2000;
        mSpinTotal = 0;
        mSpinSlowdownPerCall = 0x80;
        mUnk_796 = 1;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        mSpinTotal = mSpinTotal + (u16) mSpinSpeed;
        mSpinSpeed = mSpinSpeed - mSpinSlowdownPerCall;
        if (mSpinSpeed <= 0x100) {
            mSpinSpeed = 0x100;
        }
        if (mSpinDirection != 0) {
            mRotation.mAngleY = mRotation.mAngleY + mSpinSpeed;
        } else {
            mRotation.mAngleY = mRotation.mAngleY - mSpinSpeed;
        }
        if (mSpinTotal >= 0x10000) {
            if (mRotation.mAngleY < 0x4000 && mRotation.mAngleY > -0x4000) {
                mSpinSlowdownPerCall = 0x100;
                if (mRotation.mAngleY < 0x400 && mRotation.mAngleY > -0x400) {
                    mRotation.mAngleY = 0;
                    SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_WITHOUT_PLAYER_FROM_SPIN_THEN_DEFEAT), 0);
                }
            }
        }
    }
    return TRUE;
}

BOOL Kuribo::AdvanceDefeatWithoutPlayer(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mModel.StartAnimation(6, 0x40000000, 0x800, 0);
        mKuriboNsbtp.StartAnimation(5, 0x40000000, 0x800, 0);
        gScrollLockBits |= 1;
    } else if (step != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RefreshTileContactsClearVelocityY();
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            StartSoundId(SE_EMY_BATTAN_FALLDOWN, &mPos);
            SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_FOG_FROM_DEFEAT_WITHOUT_PLAYER), 0);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        mKuriboNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceDefeatCarryPlayer(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        mModel.StartAnimation(1, 0x40000000, 0x800, 0);
        mKuriboNsbtp.StartAnimation(1, 0x40000000, 0x800, 0);
        Vector emitterPos = mPos;
        emitterPos = Vector(mPos.x, mPos.y + 0x4c000, mPos.z);
        CreateSecondEmitterAt(11, emitterPos);
        CreateSecondEmitterAt(12, emitterPos);
        CreateSecondEmitterAt(13, emitterPos);
        CreateSecondEmitterAt(14, emitterPos);
        CreateSecondEmitterAt(15, emitterPos);
        mEdgeZoomActive = 0;
        gScrollLockBits |= 1;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mRotation.mAngleY = 0;
        mFirstTimer = 0x40;
        mUnk_796 = 1;
    } else if (step != -1) {
        if (mDefeatWithoutPlayer == 0) {
            SlotPlayer *slotPlayer = GetObjectBySlot(mStomperSlot);
            Vector *pos = &slotPlayer->mPos;
            s32 z = pos->z;
            s32 x = pos->x;
            s32 y = mBoundsAnchorPos.y;
            slotPlayer->mPos.x = x;
            slotPlayer->mPos.y = y;
            slotPlayer->mPos.z = z;
            if (mHaltPlayer != 0) {
                slotPlayer->mVelocity.x = 0;
                slotPlayer->mMoveSpeed = 0;
            }
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_RELEASE_PLAYER_FROM_DEFEAT_CARRY_PLAYER), 0);
            StartShakeOnMatchingSlots(4, mContainingRectId);
            mHaltPlayer = 0;
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        mKuriboNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceDefeatReleasePlayer(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mSecondTimer = 0x80;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        if (mDefeatWithoutPlayer == 0) {
            GetObjectBySlot(mStomperSlot)->EnterDefaultAction();
        }
        mModel.StartAnimation(5, 0x40000000, 0x800, 0);
        mKuriboNsbtp.StartAnimation(3, 0x40000000, 0x800, 0);
        mFootstepTimer = 0;
        if (TryFlagPlayerInRect() != 0) {
            StopSeqAndClearRequest(0x1e);
        }
    } else if (step != -1) {
        s32 roundedFramePos = (mModel.mFrameIndexCounter.mFramePosition + 0x1000) & -0x1000;
        if (mFootstepTimer != 0) {
            mFootstepTimer--;
        }
        if (mFootstepTimer == 0 && roundedFramePos == 0x2c000) {
            mFootstepTimer = 3;
            StartSoundId(SE_EMY_BIG_KURIBO_DOWN, &mPos);
            StartShakeOnMatchingSlots(4, mContainingRectId);
        }
        if (mModel.mFrameIndexCounter.IsAtEnd() != 0) {
            StartSoundId(SE_EMY_BATTAN_FALLDOWN, &mPos);
            SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_FOG_FROM_DEFEAT_RELEASE_PLAYER), 0);
        }
        mModel.mFrameIndexCounter.AdvanceFrame();
        mKuriboNsbtp.AdvanceAnimationFrame();
    }
    return TRUE;
}

BOOL Kuribo::AdvanceDefeatFog(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mSecondTimer = 2;
        mCurrentFuncStep = mCurrentFuncStep + 1;
        gSharedSlotIndex = 0;
        mEdgeZoomActive = 0;
        gCourseEndFlags |= COURSE_END_SLOT0_BIT;
        StopSeqAndClearRequest(0x3c);
        mIsExecuteHoldSkipped = 1;
        mFogState = KURIBO_FOG_STATE_START_FOG;
        AdvanceFogTable();
        if (mDefeatWithoutPlayer == 0) {
            GetObjectBySlot(gSharedSlotIndex)->mStompChainCount = 0;
        }
    } else if (step != -1) {
        Vector pos = mPos;
        pos.y += 0x10000;
        mFirstDefeatEmitterEntry =
            KeepOrCreateSecondEmitterEntry(mFirstDefeatEmitterEntry, 6, pos, NULL, NULL, NULL, GetEmitterKeeper());
        mSecondDefeatEmitterEntry =
            KeepOrCreateSecondEmitterEntry(mSecondDefeatEmitterEntry, 7, pos, NULL, NULL, NULL, GetEmitterKeeper());
        AdvanceFogTable();
        if (mSecondTimer == 1) {
            StartSoundId(SE_EMY_BIG_KURIBO_DESITION, &mPos);
            StartSoundId(SE_EMY_BOSS_DEATH, &mPos);
        }
        if (mSecondTimer == 0) {
            mScale.x -= 0x200;
            if (mScale.x <= 0) {
                mScale.x = 0;
            }
            mScale.y = mScale.x;
            mScale.z = mScale.x;
            if (mScale.x == 0) {
                StartSoundId(SE_EMY_BIG_KURIBO_SMOKE, &mPos);
                SetCurrentFunc(HandlerFor(HANDLER_DEFEAT_FINISH_FROM_DEFEAT_FOG), 0);
            }
        }
    }
    return TRUE;
}

BOOL Kuribo::AdvanceDefeatFinish(s32 funcArgument) {
    s32 step = mCurrentFuncStep;
    if (step == 0) {
        mCurrentFuncStep = step + 1;
        Vector pos = mPos;
        pos.y += 0x40000;
        CreateWithStartValues(PROCESS_KIND_KOOPA_KEY, 0, &pos, NULL, NULL, NULL);
        gViewScrollMode = 0;
        mUnk_760 |= 8;
        pos.y = mPos.y;
        pos.y += 0x10000;
        CreateSecondEmitterAt(0, pos);
        CreateSecondEmitterAt(1, pos);
        CreateSecondEmitterAt(2, pos);
        CreateSecondEmitterAt(3, pos);
        CreateSecondEmitterAt(4, pos);
        CreateSecondEmitterAt(5, pos);
        RequestEndAndAdjustEntry(1);
    }
    return TRUE;
}

BOOL Kuribo::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_KURIBO_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_KURIBO_NSBCA);
    if (mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *patternFileData = FindSlotFileData(FILE_ENEMY_KURIBO_NSBTP);
    return mKuriboNsbtp.InitAnimationObjectAndCounter(&mModel.mRenderObject, patternFileData, 0,
                                                      mModel.mTextureResource) != 0;
}

s32 Kuribo::TryInitOnCreate() {
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return 0;
    }
    mHomePosX = mPos.x;
    mPos.x += 0x48000;
    mCollider.SetupCollider(this, &gKuriboColliderParams, 0);
    mCollider.mShapeKind = COLLIDER_SHAPE_KIND_Y_SLOPE;
    mCollider.mFirstEdgeStartOffset = -0xc000;
    mCollider.mSecondEdgeStartOffset = 0xc000;
    mCollider.mFirstEdgeEndOffset = -0x30000;
    mCollider.mSecondEdgeEndOffset = 0x30000;
    mCollider.mUnk_9c = 0;
    mPlayerIsGiant = 0xff;
    RefreshColliderBounds();
    mSecondCollider.SetupCollider(this, &gKuriboSecondColliderParams, 0);
    mSecondCollider.mUnk_9c = 1;
    mStompReachIndex = 2;
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    mMainTileContact.SetBoundsFromObject(this, &gKuriboTopBounds, NULL, &gKuriboSideBounds, NULL);
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleY[mFacing];
    mDrawOffsetY = 0;
    mDamageLevel = 0;
    s32 drawOffsetY = mDrawOffsetY;
    mRotationOffset.mX = 0;
    mRotationOffset.mY = 0x40000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = drawOffsetY;
    u8 flipTimerBonus = AdvanceRandomAndSetCallerWrapper() > 16 ? 1 : 0;
    mFlipTimer = flipTimerBonus + 0x100;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mUnk_49c = -1;
    mDamage = 0;
    mSquashTimer = 0;
    mFootstepTimer = 0;
    mUnk_760 = 0;
    mUnk_796 = 0;
    mUnk_778 = 0;
    mUnk_7b0 = 0;
    mTexturePatternTimer = 0x80;
    mTexturePatternPlaying = 0;
    mHaltPlayer = 0;
    mBoundsActive = 0;
    mDefeatWithoutPlayer = 0;
    mEdgeZoomActive = 0;
    mFirstDefeatEmitterEntry = 0;
    mSecondDefeatEmitterEntry = 0;
    mAlwaysInView = 1;
    mAimPosShared = 0;
    mDrawOffset.mY = 0x6000;
    mEndBoundsSize.mX = 0x100;
    mEndBoundsSize.mY = 0x100;
    mViewBoundsSize.mX = 0x100;
    mViewBoundsSize.mY = 0x100;
    mPendingReactions = 1;
    SetCurrentFunc(HandlerFor(HANDLER_UNTIL_FLAG_FROM_TRY_INIT_ON_CREATE), 0);
    return 1;
}

BOOL Kuribo::AdvanceNormalState() {
    ResolveBoundsContacts();
    if (mUnk_778 != 0) {
        mUnk_778--;
    }
    if (mRecoilTimer != 0) {
        mRecoilTimer--;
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
    AdvanceCurrentFuncOrDefault(0);
    RefreshColliderBounds();
    if (mAimPosShared != 0) {
        {
            Vector aimNodePos = mAimNodePos;
            SetAimPosFromVector(&aimNodePos);
        }
        SetAimRequested(1);
    }
    if (mBoundsActive != 0) {
        mMiddleBounds.RefreshPointsFromOwner();
        mRightBounds.RefreshPointsFromOwner();
        mLeftBounds.RefreshPointsFromOwner();
    }
    if (mEdgeZoomActive != 0) {
        RequestEdgeZoom(mPos.x);
        mUnk_760 &= ~4;
    }
    mSecondCollider.ResetContactsKeepPrevBits();
    mPlayerVelocityY = GetObjectBySlot(gCurrentSlot)->mVelocity.y;
    return TRUE;
}

void Kuribo::RefreshNodePositionsAfterDraw() {
    mModel.TryGetNodePosition(2, &mFirstFootstepPos);
    mModel.TryGetNodePosition(3, &mSecondFootstepPos);
    mModel.TryGetNodePosition(5, &mAimNodePos);
    mModel.TryGetNodePosition(6, &mBoundsAnchorPos);
}

s32 Kuribo::Release() {
    mSecondCollider.RemoveFromColliderList();
    mMiddleBounds.RemoveFromList();
    mLeftBounds.RemoveFromList();
    mRightBounds.RemoveFromList();
    return 1;
}
