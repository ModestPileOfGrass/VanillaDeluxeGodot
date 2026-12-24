#include "coop.h"  // PORT: coop
#include "ov013/koopa_new.h"
#include "fixed12.h"
#include "main/sound_requests.h"
#include "ov011/slot_player_state.h"
#include "main/smoothed_value.h"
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
#include "ov000/reactive_object.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/kind_overlays.h"
#include "main/emitter_managers.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "ov000/tile_contact.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov013/speed_x_by_side.h"
#include "ov013/object_param_table.h"
#include "ov013/koopafire.h"
#include "ov013/common.h"
#include "ov043/common.h"
#include "ov043/pot_koopa_jr.h"
#include "matrix_4x3_basic_2.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "matrix_copy_33_to_43.h"
#include "matrix_scale_and_rotation_43.h"
#include "main/sound_ids.h"

enum {
    HANDLER_ADVANCE_INTRO_THIRD_KIND,
    HANDLER_ADVANCE_UNTIL_FLAG,
    HANDLER_ADVANCE_JUMP,
};

enum {
    HANDLER_ADVANCE_CARRY_AND_JUMP_SLOT_OBJECT,
    HANDLER_ADVANCE_DEFEATED_INTO_PIECES,
};

enum {
    HANDLER_EDGE_REACHED_SECOND_KIND,
    HANDLER_EDGE_REACHED_THIRD_KIND,
    HANDLER_EDGE_REACHED_FIRST_KIND,
};

enum {
    HANDLER_ADVANCE_ROTATE_AND_ACCELERATE,
    HANDLER_ADVANCE_ROTATE_AND_ACCELERATE2,
    HANDLER_ADVANCE_DEFEAT_THIRD_KIND,
    HANDLER_ADVANCE_FINISH_ANIMATION_THEN_DEFEAT,
    HANDLER_ADVANCE_DEFEAT_FIRST_KIND,
    HANDLER_ADVANCE_ACCELERATE_TO_BOUND,
    HANDLER_ADVANCE_ROTATE_AND_ACCELERATE3,
};

enum {
    HANDLER_ADVANCE_MOVE_TO_EDGE,
    HANDLER_ADVANCE_OBJECT_THEN_IMPACT,
    HANDLER_ADVANCE_CREATE_OBJECT_NEAR_HEAD,
    HANDLER_ADVANCE_CARRY_SLOT_OBJECT_THEN_BREAK,
    HANDLER_ADVANCE_CARRY_AND_JUMP_SLOT_OBJECT2,
    HANDLER_ADVANCE_BARRAGE,
    HANDLER_TRY_START_ACTION_THIRD_KIND,
};

enum {
    HANDLER_DRAW_SECOND_KIND,
    HANDLER_DRAW_PIECES,
    HANDLER_ADVANCE_ALL_TIMERS,
};

enum {
    HANDLER_DRAW_THIRD_KIND,
    HANDLER_RESET_JUMP_TIMER_AND_ADVANCE_ATTACK_TIMER,
};

enum {
    HANDLER_ADVANCE_CREATE_OBJECT_NEAR_HEAD2,
    HANDLER_ADVANCE_DEFEAT_SECOND_KIND,
    HANDLER_ADVANCE_FINISH_ANIMATION_THEN_BREAK,
    HANDLER_ADVANCE_BREAK_INTO_PIECES,
    HANDLER_TRY_START_ACTION_SECOND_KIND,
    HANDLER_TRY_START_ACTION_FIRST_KIND,
};

enum {
    HANDLER_SET_BODY_BOX_LARGE,
    HANDLER_SET_BODY_BOX_SMALL,
    HANDLER_ADVANCE_MOVE_EVENTS_WITH_SHAKE,
};

enum {
    HANDLER_CREATE_THREE_OBJECTS_AT_POS,
    HANDLER_CREATE_BARRAGE_OBJECT_AT_POS,
};

inline KoopaNew::KoopaNew() {}

static inline BOOL func_ov013_02137bec_inline_u16(u16 value) {
    return value != 0;
}

static inline BOOL IsHealthDepleted(s8 value) {
    return value <= 0;
}

static inline void SetVectorXyz(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

static inline BOOL IsTimerZeroForFlash(u16 value) {
    return value == 0;
}

static inline BOOL IsEitherInvulnerableTimerSet(SlotPlayer *slotPlayer) {
    return slotPlayer->mInvulnerableTimer != 0 || slotPlayer->mSecondInvulnerableTimer != 0;
}

static inline BOOL func_ov013_02138154_inline_fn(KoopaNewCurrentFn *firstFunc, KoopaNewCurrentFn *secondFunc) {
    return *firstFunc == *secondFunc;
}

static inline BOOL func_ov013_02137a14_inline_u16(u16 value) {
    return value != 0;
}

static inline BOOL func_ov013_02137a14_inline_s8(s8 value) {
    return value <= 0;
}

static inline BOOL IsTimerZeroForPauseAtEdge(u16 value) {
    return value == 0;
}

static inline void SetVectorXyzForFallToGround(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

static inline BOOL func_ov013_02137a14_inline_fn(KoopaNewCurrentFn *firstFunc, KoopaNewCurrentFn *secondFunc) {
    return *firstFunc == *secondFunc;
}

static inline BOOL IsTimerZeroForImpact(u16 value) {
    return value == 0;
}

static inline void SetVectorXyzForJumpAndThrow(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

static inline BOOL IsTimerZeroForBreakIntoPieces(u16 value) {
    return value == 0;
}

static inline void SetSlotPlayerPos(SlotPlayer *slotPlayer, s32 xValue, s32 yValue, s32 zValue) {
    slotPlayer->mPos.x = xValue;
    slotPlayer->mPos.y = yValue;
    slotPlayer->mPos.z = zValue;
}

static inline void SetVectorXyzForBreakPieces(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

static inline BOOL IsTimerZeroForFace(s16 value) {
    return value == 0;
}

static inline void SetVectorXyzForEmitPos(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->x = xValue;
    vector->y = yValue;
    vector->z = zValue;
}

static inline BOOL IsTimerZero(u16 value) {
    return value == 0;
}

static inline void SetVectorXyzForDefeatedPieces(Vector *vector, s32 xValue, s32 yValue, s32 zValue) {
    vector->y = yValue;
    vector->x = xValue;
    vector->z = zValue;
}

static inline BOOL IsTimerZeroForSecondAndThirdDefeat(u16 value) {
    return value == 0;
}

const s32 gPushXByScale[2] = {0x2000, 0x4000};
const ObjectParamTable gThreeObjectParams = {{2, 1, 0x102}};
inline void KoopaNew::GetSetSecondBodyBoxLargeFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetSecondBodyBoxLarge;
}
BOOL KoopaNew::NopTryInterrupt() {
    return FALSE;
}

Process *CreateKoopaNew() {
    return new KoopaNew();
}

Process *CreateKoopaNewSecondKind() {
    return new KoopaNew();
}

KoopaNewPiece::KoopaNewPiece() {}

Process *CreateKoopaNewThirdKind() {
    return new KoopaNew();
}

void SetAttackRaised(s32 value) {
    gIsAttackRaised = value;
}

s32 GetAttackRaised() {
    return gIsAttackRaised;
}

BOOL IsAttackRaised() {
    return gIsAttackRaised == 1;
}

void SetDefeatProgress(s32 progress) {
    gDefeatProgress = progress;
}

s32 GetDefeatProgress() {
    return gDefeatProgress;
}

BOOL LoadFirstKindFiles() {
    LoadKoopafire1NsbmdAndNsbta();
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_NEW_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_NEW_NSBCA, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONEKOOPA_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONEKOOPA2_NSBCA, 0);
    return TRUE;
}

BOOL LoadSecondKindFiles() {
    LoadKoopafire1NsbmdAndNsbta();
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONEKOOPA_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BONEKOOPA_NSBCA, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE0_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE1_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE2_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE3_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE4_NSBMD, 0);
    AcquireBufferFileInActiveSlots(FILE_ENEMY_BONE5_NSBMD, 0);
    return TRUE;
}

BOOL LoadThirdKindFiles() {
    LoadKoopafire1AndKoopafire2();
    AcquireBufferFileInActiveSlots(FILE_ENEMY_KOOPA_NEW_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_KOOPA_NEW_NSBCA, 0);
    return TRUE;
}

BOOL KoopaNew::TryCreateModelsOrLocateTexture() {
    s32 kind = mKind;
    if (kind == 0) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_KOOPA_NEW_NSBMD);
        NNSG3dResFileHeader *pairFile = FindSlotFileData(FILE_ENEMY_KOOPA_NEW_NSBCA);
        if (mBodyModel.TryInitModelAndAnmEntries(modelFile, pairFile, 0, 0, 0) == 0) {
            return FALSE;
        }
        modelFile = FindSlotFileData(FILE_ENEMY_BONEKOOPA_NSBMD);
        pairFile = FindSlotFileData(FILE_ENEMY_BONEKOOPA2_NSBCA);
        if (mSecondModel.TryInitModelAndAnm(modelFile, pairFile, 0, 0, 0) == 0) {
            return FALSE;
        }
    } else if (kind == 1) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_BONEKOOPA_NSBMD);
        NNSG3dResFileHeader *pairFile = FindSlotFileData(FILE_ENEMY_BONEKOOPA_NSBCA);
        if (mBodyModel.TryInitModelAndAnmEntries(modelFile, pairFile, 0, 0, 0) == 0) {
            return FALSE;
        }
        PieceModelFileIdTable fileIds = gPieceModelFileIds;
        for (s32 i = 0; i < 6; i++) {
            if (mPieceModels[i].InitModelRenderObject(FindSlotFileData(fileIds.mPieceModelFileIds[i]), 0, 0) == 0) {
                return FALSE;
            }
        }
    } else if (kind == 2) {
        NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_KOOPA_NEW_NSBMD);
        NNSG3dResFileHeader *pairFile = FindSlotFileData(FILE_ENEMY_KOOPA_NEW_NSBCA);
        if (mBodyModel.TryInitModelAndAnmEntries(modelFile, pairFile, 0, 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

BOOL KoopaNew::TryClaimContactFromPlayer(Collider *collider, Collider *otherCollider) {
    SlotPlayer *otherObject = (SlotPlayer *) otherCollider->mOwner;
    IsLeftOfOther(otherObject);
    if (otherObject->mGroup != 1) {
        return FALSE;
    }
    if (GetBlueShellSlideKind(otherObject) == 2) {
        if (TryRequestBlueShellSlide(otherObject) != 0) {
            PushSlotObjectBack(otherObject);
            return TRUE;
        }
    }
    return FALSE;
}

void KoopaNew::ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject) {
    if (mEndProgress != 0) {
        return;
    }
    SlotPlayer *slotObject = otherObject;
    switch (slotObject->mPower) {
        case SLOT_PLAYER_STATE_POWER_GIANT:
            if (IsStompContact(collider, 1) == 1) {
                mEndProgress = 1;
                mIsEdgeZoomRequested = 0;
                mMainCollider.RemoveFromColliderList();
                mHeadCollider.RemoveFromColliderList();
                SetupDefeat();
                AddGaugeValueClamped(otherObject->mOwnerSlot, 10);
                SetDefeatProgress(1);
                StartDefeatFromContact(slotObject);
            } else {
                StartRecoilFromContact(slotObject);
            }
            break;
        case SLOT_PLAYER_STATE_POWER_BLUE_SHELL:
            ResolveBlueShellContact(slotObject);
            break;
        default:
            (this->*mContactFunc)(slotObject);
            break;
    }
}

BOOL KoopaNew::IsStompContact(Collider *collider, s32 allowRising) {
    if ((u16) (collider->mContactCategoryBits & 1) == 0) {
        return FALSE;
    }
    return IsWithinStompReach(collider, GetContactSlotPlayer(collider), allowRising) != 0;
}

void KoopaNew::StartDefeatFromContact(SlotPlayer *slotObject) {
    AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, gCurrentSlot);
    if (slotObject->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE) {
        StartSoundId(SE_PLY_HIP_ATTACK_H, &mPos);
    }
    StartSoundId(SE_EMY_OLKP_FUMARE, &mPos);
    Vector particlePos;
    if (mKind == 1) {
        u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
        KoopaNewCurrentFn firstFunc = HandlerForGroup1(HANDLER_ADVANCE_JUMP);
        if (func_ov013_02138154_inline_fn(&mCurrentFunc, &firstFunc)) {
            if (framePos >= 0x12000) {
                SetVectorXyz(&particlePos, mPos.x, mPos.y + 0x36000, mPos.z);
                StartFiveParticlesAt(&particlePos);
                SetKoopaNewCurrentFunc(this, HandlerForGroup8(HANDLER_ADVANCE_FINISH_ANIMATION_THEN_BREAK), 1);
                return;
            }
        } else {
            KoopaNewCurrentFn secondFunc = AdvanceObjectThenImpact2Func();
            if (func_ov013_02138154_inline_fn(&mCurrentFunc, &secondFunc)) {
                if (framePos >= 0x18000 && framePos <= 0x2b000) {
                    SetVectorXyz(&particlePos, mPos.x, mPos.y + 0x36000, mPos.z);
                    StartFiveParticlesAt(&particlePos);
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceFinishAnimationThenBreak, 1);
                    return;
                }
            }
        }
    }
    SetVectorXyz(&particlePos, mPos.x, mPos.y + 0x4b000, mPos.z);
    StartFiveParticlesAt(&particlePos);
    StartCarrySequence(1);
}

inline void KoopaNew::GetCreateObjectAtPosFirstKindFunc(KoopaNewVectorFn *out) {
    *out = &KoopaNew::CreateObjectAtPos;
}
inline void KoopaNew::GetSetHeadBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetHeadBoxSmall;
}
const PieceModelFileIdTable gPieceModelFileIds = {{0x4d2, 0x4d3, 0x4d4, 0x4d5, 0x4d6, 0x4d7}};
const u16 gCarryAnimationByKind[3] = {0xd, 0xc, 0xd};
void KoopaNew::StartRecoilFromContact(SlotPlayer *slotObject) {
    StartSoundId(SE_PLY_CLASH_2, &mPos);
    Vector *slotPosPtr = &GetCurrentSlotObject()->mPos;
    Vector slotPos = *slotPosPtr;
    Vector *ownPosPtr = &mPos;
    Vector ownPos = *ownPosPtr;
    Vector midPos;
    midPos.x = ((slotPos.x + ownPos.x) >> 1) - 0x3000;
    midPos.y = mHeadPos.y;
    midPos.z = mPos.z;
    StartThreeParticlesAt(&midPos);
    mRecoilDirection = GetNearestHorizontalSignBit(this, &mPos);
    s32 speedSize = slotObject->mVelocity.x;
    if (speedSize < 0) {
        speedSize = -speedSize;
    }
    mHandlerParam = 0;
    if (speedSize > 0x3800) {
        mHandlerParam = 1;
    }
    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRecoilAfterContact, 1);
    KnockBackSlotObjectBySide(slotObject);
}

const TileBoundsRecord gKoopaNewTopBounds = {0, 0, 0};
const TileBoundsRecord gKoopaNewSideBounds = {0, 0x10000, 0x8000};
void KoopaNew::ResolveBlueShellContact(SlotPlayer *slotObject) {
    if (GetBlueShellSlideKind(slotObject) == 1) {
        Vector *slotPosPtr = &slotObject->mPos;
        Vector slotPos = *slotPosPtr;
        Vector *ownPosPtr = &mPos;
        Vector ownPos = *ownPosPtr;
        Vector midPos;
        midPos.x = ((slotPos.x + ownPos.x) >> 1) - 0x3000;
        midPos.y = slotPos.y + 0x8000;
        midPos.z = mPos.z;
        StartThreeParticlesAt(&midPos);
        PlaneVector pushVelocity;
        if (mRotation.mAngleY < 0) {
            s32 scaleIndex = mScaleIndex;
            pushVelocity.mX = -gPushXByScale[scaleIndex];
            pushVelocity.mY = gPushYByScale[scaleIndex];
        } else {
            s32 scaleIndex = mScaleIndex;
            pushVelocity.mX = gPushXByScale[scaleIndex];
            pushVelocity.mY = gPushYByScale[scaleIndex];
        }
        slotObject->TryKnockBackHeavy(&pushVelocity, 0);
        mContactTimer = 40;
    } else {
        (this->*mContactFunc)(slotObject);
    }
}

void KoopaNew::DamageSlotObjectIfVulnerable(SlotPlayer *slotObject) {
    if (mContactTimer != 0) {
        return;
    }
    if (func_ov013_02137bec_inline_u16(mFlashTimer)) {
        return;
    }
    if (IsEitherInvulnerableTimerSet(slotObject)) {
        return;
    }
    slotObject->TryTakeDamage(this, 0, 0x4000, 0);
}

void KoopaNew::DamageAndKnockBackSlotObject(SlotPlayer *slotObject) {
    if (mContactTimer != 0) {
        return;
    }
    PlaneVector pushVelocity;
    pushVelocity.mX = -0x3800;
    pushVelocity.mY = 0x6000;
    if (IsTimerZeroForFlash(mFlashTimer)) {
        slotObject->TryTakeDamage(this, 0, 0x4000, 0);
    }
    slotObject->mInvulnerableTimer = 127;
    slotObject->TryKnockBackHeavy(&pushVelocity, 0);
}

void KoopaNew::ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject) {
    if (mEndProgress != 0) {
        return;
    }
    if (otherObject->mKindNumber != PROCESS_KIND_KOOPA_TROOPA) {
        return;
    }
    StartSoundId(SE_EMY_KAME_KERU, &otherObject->mPos);
    if (otherObject->mVelocity.x >= 0) {
        otherObject->mContactSide = 1;
    } else {
        otherObject->mContactSide = 0;
    }
    otherObject->mPendingReactions = otherObject->mPendingReactions | PENDING_REACTION_ENEMY_CONTACT;
}

void KoopaNew::ReactToProjectile() {
    if (mKind == 1) {
        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
        return;
    }
    if (func_ov013_02137bec_inline_u16(mFlashTimer)) {
        return;
    }
    mMainCollider.ResetContactsKeepPrevBits();
    mHeadCollider.ResetContactsKeepPrevBits();
    mPulseTimer = 24;
    StartSoundId(SE_EMY_OLKP_DAMAGE, &mPos);
    mHealth = mHealth - 1;
    if (IsHealthDepleted(mHealth) != 0) {
        mMainCollider.RemoveFromColliderList();
        mHeadCollider.RemoveFromColliderList();
        AddScoreAtOffsetUnlessTwoSlots(6, 0, 0x18000, gCurrentSlot);
        SetupDefeat();
        mIsEdgeZoomRequested = 0;
        SetDefeatProgress(1);
        mHandlerParam = 1;
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        StartDefeatSequence(1);
    } else {
        mIsFlashing = 1;
        mFlashTimer = 4;
    }
}

void KoopaNew::ReactToBlueShellSlide() {
    KoopaNewCurrentFn blockedFunc = HandlerForGroup4(HANDLER_ADVANCE_FINISH_ANIMATION_THEN_DEFEAT);
    if (func_ov013_02137a14_inline_fn(&mCurrentFunc, &blockedFunc)) {
        return;
    }
    if (func_ov013_02137a14_inline_u16(mFlashTimer)) {
        return;
    }
    mIsFlashing = 1;
    mFlashTimer = 4;
    StartSoundId(SE_EMY_OLKP_DAMAGE, &mPos);
    mMainCollider.ResetContactsKeepPrevBits();
    mHeadCollider.ResetContactsKeepPrevBits();
    mContactTimer = 40;
    if (mKind == 2) {
        mHealth = mHealth - 10;
    } else {
        mHealth = mHealth - 3;
    }
    s32 slotIndex = gCurrentSlot;
    mDamageLevelsRemaining = mDamageLevelsRemaining - 1;
    AddScoreAtOffsetUnlessTwoSlots(gDamageLevelValues[mDamageLevelsRemaining], 0, 0x18000, slotIndex);
    if (func_ov013_02137a14_inline_s8(mHealth)) {
        mMainCollider.RemoveFromColliderList();
        mHeadCollider.RemoveFromColliderList();
        SetupDefeat();
        mIsEdgeZoomRequested = 0;
        StartSoundId(SE_EMY_KAME_KERU, &mPos);
        SetDefeatProgress(1);
        mHandlerParam = 0;
        StartDefeatSequence(1);
        return;
    }
    mHandlerParam = 2;
    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRecoilAfterDamage, 1);
}

void KoopaNew::UpdatePulseScale() {
    s16 cycleBit = (mPulseTimer >> 2) & 1;
    s32 cyclePos = 3 - (mPulseTimer & 3);
    s32 scale;
    if (cycleBit != 0) {
        scale = cyclePos * 192;
    } else {
        scale = 768 - cyclePos * 192;
    }
    scale += gBodyScaleByIndex[mScaleIndex];
    mScale.z = scale;
    mScale.y = scale;
}

void KoopaNew::PushSlotObjectBack(SlotPlayer *slotObject) {
    s32 pushValue;
    if (slotObject->mVelocity.x > 0) {
        mRecoilDirection = 1;
        slotObject->mMoveSpeed = -0x2b00;
        pushValue = 0x6000;
    } else if (slotObject->mVelocity.x < 0) {
        mRecoilDirection = 0;
        slotObject->mMoveSpeed = 0x2b00;
        pushValue = 0x6000;
    } else {
        pushValue = 0x3000;
        if (slotObject->mPos.x > mPos.x) {
            mRecoilDirection = 0;
            slotObject->mMoveSpeed = 0x1b00;
        } else {
            mRecoilDirection = 1;
            slotObject->mMoveSpeed = -0x1b00;
        }
    }
    slotObject->TryJumpWithSpeedIgnoreJumpKey(pushValue, 0, 1, 1, 0);
}

void KoopaNew::KnockBackSlotObjectBySide(SlotPlayer *slotObject) {
    PushXBySideTable pushXBySide = gPushXBySide;
    PlaneVector pushVelocity;
    pushVelocity.mX = pushXBySide.mPushXBySide[GetNearestHorizontalSignBit(this, &mPos)];
    pushVelocity.mY = 0x2000;
    slotObject->KnockBackOrNudgeLight(&pushVelocity);
}

void KoopaNew::SetupDefeat() {
    if (mKind == 2) {
        if (FindNextObjectOfKind(PROCESS_KIND_KOOPA_JR, NULL) != NULL) {
            return;
        }
    }
    ((SlotPlayer *) coop_scene_player(GetObjectBySlot(0)))->mStompChainCount = 0;  // PORT: coop, was GetObjectBySlot(0)
    gSharedSlotIndex = 0;
    gCourseEndFlags |= COURSE_END_SLOT0_BIT;
    StopSeqAndClearRequest(60);
    ClearShakesWrapper();
    mIsExecuteHoldSkipped = 1;
}

BOOL SetKoopaNewCurrentFunc(KoopaNew *boss, KoopaNewCurrentFn newFunc, s32 argument) {
    if (boss->mCurrentFunc != newFunc) {
        if (boss->mCurrentFunc != NULL) {
            boss->mCurrentFuncStep = -1;
            (boss->*(boss->mCurrentFunc))(argument);
        }
        boss->mCurrentFunc = newFunc;
        boss->mCurrentFuncStep = 0;
        (boss->*(boss->mCurrentFunc))(argument);
    }
    return TRUE;
}

void KoopaNew::ToggleDirectionAndStartMoveToEdge() {
    mMoveDirection = mMoveDirection + 1;
    mMoveDirection = mMoveDirection & 1;
    mPendingDirection = -1;
    StartMoveToEdge();
}

BOOL KoopaNew::StartMoveToEdge() {
    ParamByDirectionTable moveParams = gMoveParamByDirection;
    mHandlerParam = moveParams.mParamByDirection[mMoveDirection];
    SetKoopaNewCurrentFunc(this, HandlerForGroup5(HANDLER_ADVANCE_MOVE_TO_EDGE), 1);
    return TRUE;
}

void KoopaNew::StartRandomAttack(s32 argument) {
    static KoopaNewCurrentFn attackFuncs[4] = {HandlerForGroup8(HANDLER_ADVANCE_CREATE_OBJECT_NEAR_HEAD2),
                                               HandlerForGroup5(HANDLER_ADVANCE_OBJECT_THEN_IMPACT),
                                               HandlerForGroup5(HANDLER_ADVANCE_BARRAGE),
                                               HandlerForGroup5(HANDLER_ADVANCE_CREATE_OBJECT_NEAR_HEAD)};
    ChoiceMaskTable masks = gAttackChoiceMasks;
    u32 randomValue = (AdvanceRandomAndSetCaller() & 0x7fff) * 0x7fff;
    s32 mask = masks.mChoiceMasks[GetAttackRaised()];
    SetKoopaNewCurrentFunc(this, attackFuncs[(u16) (randomValue >> 15) & mask], 1);
}

const s8 gBreakPieceIndices[8] = {5, 0, 1, 1, 2, 2, 3, 4};
void KoopaNew::StartDefeatSequence(s32 argument) {
    static KoopaNewCurrentFn kindFuncs[3] = {HandlerForGroup4(HANDLER_ADVANCE_DEFEAT_FIRST_KIND),
                                             HandlerForGroup8(HANDLER_ADVANCE_DEFEAT_SECOND_KIND),
                                             HandlerForGroup4(HANDLER_ADVANCE_DEFEAT_THIRD_KIND)};
    SetKoopaNewCurrentFunc(this, kindFuncs[mKind], 1);
}

inline void KoopaNew::GetAdvanceStartEventsWithSoundFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::AdvanceStartEventsWithSound;
}
const s16 gRotationPerCallByDirection[2] = {0x444, -1092};
const s32 gDamageLevelValues[3] = {6, 5, 4};
const BoundEdgeOffsetTable gMinBoundEdgeOffsets = {{{0x30000, -196608}, {0x38000, -229376}}};
void KoopaNew::StartCarrySequence(s32 argument) {
    static KoopaNewCurrentFn kindFuncs[3] = {HandlerForGroup5(HANDLER_ADVANCE_CARRY_AND_JUMP_SLOT_OBJECT2),
                                             HandlerForGroup5(HANDLER_ADVANCE_CARRY_SLOT_OBJECT_THEN_BREAK),
                                             HandlerForGroup2(HANDLER_ADVANCE_CARRY_AND_JUMP_SLOT_OBJECT)};
    SetKoopaNewCurrentFunc(this, kindFuncs[mKind], 1);
}

const ValuesByKind gMoveAnimationSpeedByKind = {{0x800, 0xc00, 0x800}};
const u32 gTripleParticleFirstIdByKind[3] = {0, 3, 0xc};
const ColliderParams gHeadBoxSmall = {0x7000, 0, 0x10000, 0xa000, 4, 0, 0x93, 2, 0, ResolveEnemyOrPlayerContact};
inline void KoopaNew::GetStartImpactThirdKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::StartImpactThirdKind;
}
inline KoopaNewCurrentFn KoopaNew::HandlerForGroup1(s32 use) {
    return use == HANDLER_ADVANCE_JUMP               ? &KoopaNew::AdvanceJump
           : use == HANDLER_ADVANCE_INTRO_THIRD_KIND ? &KoopaNew::AdvanceIntroThirdKind
                                                     : &KoopaNew::AdvanceUntilFlag;
}
const SpeedXBySide gJumpSpeedXByDirection = {{-2048, 0x800}};
const u16 gMoveAnimationReversedByKind[3] = {1, 1, 1};
inline void KoopaNew::GetSetFourthBodyBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetFourthBodyBoxSmall;
}
const u32 gTripleParticleSecondIdByKind[3] = {1, 4, 0xd};
const s16 gAttackTimersFirstKind[8] = {0x19, 0xc, 0x19, 0x19, 0x19, 0xc, 0xc, 0x19};
const u32 gTripleParticleThirdIdByKind[3] = {2, 5, 0xe};
s8 gIsAttackRaised;
const u16 gRotateAndAccelerateAnimationByKind[3] = {3, 3, 3};
inline void KoopaNew::GetSetThirdBodyBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetThirdBodyBoxSmall;
}
inline void KoopaNew::GetCreateObjectAtPosWithFlagsFunc(KoopaNewVectorFn *out) {
    *out = &KoopaNew::CreateObjectAtPosWithFlags;
}
const u16 gAccelerateToBoundAnimationByKind[3] = {2, 2, 2};
const s32 gBodyScaleByIndex[2] = {0x1440, 0x1b00};
const s16 gJumpTimersFirstKind[4] = {0xc, 0xf, 0x12, 0x14};
const s16 gJumpTimersSecondKind[4] = {0xd, 0xe, 0xf, 0xe};
const s16 gAttackTimersSecondKind[8] = {0xc, 6, 0xc, 0xc, 0xc, 6, 6, 0xc};
inline void KoopaNew::GetStartImpactSecondKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::StartImpactSecondKind;
}
inline KoopaNewCurrentFn KoopaNew::HandlerForGroup2(s32 use) {
    return use == HANDLER_ADVANCE_CARRY_AND_JUMP_SLOT_OBJECT ? &KoopaNew::AdvanceCarryAndJumpSlotObject
                                                             : &KoopaNew::AdvanceDefeatedIntoPieces;
}
const u16 gRotateBackAnimationByKind[3] = {1, 1, 1};
const u16 gMoveAnimationReversedSpeedByKind[3] = {0x800, 0xc00, 0x800};
const s16 gJumpTimersThirdKind[4] = {9, 0xb, 0xd, 0xf};
BOOL KoopaNew::LatchFlagAndAdvanceCurrentFunc(s32 argument) {
    BOOL isNewlyLatched;
    if ((gFlags & (1ULL << (mSecondFlagHandle - 1))) != 0 && mIsFlagLatched == 0) {
        mIsFlagLatched = 1;
        isNewlyLatched = TRUE;
    } else {
        isNewlyLatched = FALSE;
    }
    if (isNewlyLatched != 0) {
        if (mEndProgress == 0) {
            mIsEdgeZoomRequested = 0;
            AddScore(gCurrentSlot, 4000);
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceDefeatOnFlag, 1);
        } else if (mKind == 2) {
            if (IsAttackRaised() == 0) {
                AddScore(gCurrentSlot, 4000);
            }
        }
    }
    if (mCurrentFunc == NULL) {
        return TRUE;
    }
    return (this->*mCurrentFunc)(argument);
}

const HeapSizeByKind gKoopaNewHeapSizeByKind = {{0x100, 0xc0, 0xc0}};
inline KoopaNewIntNoArgFn KoopaNew::HandlerForGroup3(s32 use) {
    return use == HANDLER_EDGE_REACHED_FIRST_KIND    ? &KoopaNew::GetEdgeReachedFirstKind
           : use == HANDLER_EDGE_REACHED_SECOND_KIND ? &KoopaNew::GetEdgeReachedSecondKind
                                                     : &KoopaNew::GetEdgeReachedThirdKind;
}
const u32 gAttackFramePosFirstKind[2] = {0x2f000, 0x29800};
void KoopaNew::StartShakeAndSoundId(s32 shakeStrength, s32 soundId) {
    StartShakeOnMatchingSlots(shakeStrength, (GetCurrentSlotObject())->mContainingRectId);
    Vector soundPos;
    s32 depth = mPos.z;
    s32 verticalValue = ComputeViewCenterY(0);
    soundPos.x = ComputeViewCenterX(0);
    soundPos.y = verticalValue;
    soundPos.z = depth;
    StartSoundId(soundId, &soundPos);
}

void KoopaNew::StartCarryEndShakeAndSound() {
    StartShakeOnMatchingSlots(3, (GetCurrentSlotObject())->mContainingRectId);
    Vector soundPos;
    s32 depth = mPos.z;
    s32 verticalValue = ComputeViewCenterY(0);
    soundPos.x = ComputeViewCenterX(0);
    soundPos.y = verticalValue;
    soundPos.z = depth;
    StartSoundId(SE_EMY_OLKP_LAND, &soundPos);
}

void KoopaNew::StartIntroShake() {
    StartShakeOnMatchingSlots(7, mContainingRectId);
}

void KoopaNew::StartBarrageShake() {
    StartShakeOnMatchingSlots(8, mContainingRectId);
}

void KoopaNew::StartAttackTimer() {
    mAttackTimer = gAttackTimersByKind[mKind][mAttackTimerIndex];
    if (mKind == 2) {
        if (GetAttackRaised() == 0) {
            mAttackTimer = mAttackTimer + 180;
        }
    }
    mAttackTimerIndex = mAttackTimerIndex + 1;
    mAttackTimerIndex = mAttackTimerIndex & 7;
}

void KoopaNew::StartJumpTimer() {
    const s16 *timerValues = gJumpTimersByKind[mKind];
    u32 randomValue = AdvanceRandomAndSetCaller();
    mJumpTimer = timerValues[((u16) ((randomValue & 0x7fff) * 0x7fff >> 15)) & 3];
}

void KoopaNew::StartThrowTimer() {
    mThrowTimer = 16;
}

BOOL KoopaNew::TryStartActionFirstKind(s32 index) {
    u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
    if (mAttackTimer <= 0 && framePos == gAttackFramePosFirstKind[index]) {
        StartRandomAttack(1);
        StartAttackTimer();
        return TRUE;
    }
    if (mJumpTimer <= 0 && framePos == gJumpFramePosFirstKind[index]) {
        StartJumpTimer();
        if (TrySetJumpDirection() != 0) {
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceJump, 1);
            return TRUE;
        }
    }
    return FALSE;
}

const ColliderParams gBodyBoxLarge = {-0x8000, 0x1d000, 0x12000, 0x1d000, 4,
                                      0,       0x93,    2,       0,       ResolveEnemyOrPlayerContact};
const u32 gJumpFramePosFirstKind[2] = {0x2f000, 0x29800};
BOOL KoopaNew::TryStartActionSecondKind(s32 index) {
    u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
    u32 tablePos;
    u32 shiftedFramePos;
    if (index == 1 && mVelocity.x > 0) {
        shiftedFramePos = framePos + 0xc00;
        tablePos = gActionFramePosSecondKind[index];
        if (framePos > tablePos || shiftedFramePos <= tablePos) {
            return FALSE;
        }
    } else {
        shiftedFramePos = framePos - 0xc00;
        tablePos = gActionFramePosSecondKind[index];
        if (framePos < tablePos || shiftedFramePos >= tablePos) {
            return FALSE;
        }
    }
    if (mAttackTimer <= 0) {
        StartRandomAttack(1);
        StartAttackTimer();
        return TRUE;
    }
    if (mJumpTimer <= 0) {
        StartJumpTimer();
        if (TrySetJumpDirection() != 0) {
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceJump, 1);
            return TRUE;
        }
    }
    if (mThrowTimer > 0) {
        return FALSE;
    }
    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceThrows, 1);
    StartThrowTimer();
    return TRUE;
}

BOOL KoopaNew::TryStartActionThirdKind(s32 index) {
    u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
    if (mAttackTimer <= 0 && framePos == gAttackFramePosThirdKind[index]) {
        StartRandomAttack(1);
        StartAttackTimer();
        return TRUE;
    }
    if (mJumpTimer <= 0 && framePos == gJumpFramePosThirdKind[index]) {
        StartJumpTimer();
        if (TrySetJumpDirection() != 0) {
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceJump, 1);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL KoopaNew::TrySetJumpDirection() {
    s32 minBound = mMinBoundPosX;
    s32 maxBound = mMaxBoundPosX;
    s32 innerMin = minBound + 0x20000;
    s32 innerMax = maxBound - 0x20000;
    s32 leftEdge;
    KoopaNewCurrentFn firstFunc;
    s32 rightEdge;
    s32 middleBound = minBound + maxBound >> 1;
    leftEdge = GetMinBoundEdgePosX();
    rightEdge = GetMaxBoundEdgePosX();
    firstFunc = &KoopaNew::AdvancePauseAtEdge;
    if (func_ov013_02137a14_inline_fn(&mCurrentFunc, &firstFunc)) {
        if (mPos.x < middleBound) {
            mHandlerParam = 0x10000;
        } else {
            mHandlerParam = 0;
        }
    } else {
        KoopaNewCurrentFn secondFunc = &KoopaNew::AdvanceMoveToEdge;
        if (func_ov013_02137a14_inline_fn(&mCurrentFunc, &secondFunc)) {
            if (mVelocity.x < 0) {
                if (leftEdge <= innerMin - 0x18000) {
                    return FALSE;
                }
                mHandlerParam = 0;
            } else if (mVelocity.x > 0) {
                u16 randomBits = (u16) ((AdvanceRandomAndSetCaller() & 0x7fff) * 0x7fff >> 15) & 3;
                if (randomBits != 0) {
                    if (leftEdge <= innerMin - 0x18000) {
                        mHandlerParam = 0x10000;
                    } else {
                        mHandlerParam = 0;
                    }
                } else {
                    if (rightEdge >= innerMax) {
                        return FALSE;
                    }
                    mHandlerParam = 0x10000;
                }
            }
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvancePauseAtEdge(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 1;
        mFaceTimer = 0;
        u32 randomValue = AdvanceRandomAndSetCaller();
        mTimer = (((u16) ((randomValue & 0x7fff) * 0x7fff >> 15)) & 0x3f) + 16;
        StartPauseAnimation();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        if ((this->*mTryInterruptFunc)() != 0) {
            return TRUE;
        }
        (this->*mTimerFunc)();
        if ((this->*mTryActionFunc)(0) != 0) {
            mMoveDirection = mMoveDirection + 1;
            mMoveDirection = mMoveDirection & 1;
            return TRUE;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        if (mFaceTimer > 0) {
            if (TryFaceAfterTimer() != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
                return TRUE;
            }
        } else {
            if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                mFaceTimer = 10;
            }
        }
        UpdateHeadAngleTowardSlotObject();
        if (mTimer != 0) {
            mTimer = mTimer - 1;
        }
        if (IsTimerZeroForPauseAtEdge(mTimer)) {
            ToggleDirectionAndStartMoveToEdge();
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceUntilFlag(s32) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if ((gFlags & (1ULL << (mFirstFlagHandle - 1))) != 0) {
            mHandlerParam = 0;
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceFallToGround, 1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceFallToGround(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        StartFallAnimation();
        mIsHeadAngleEnabled = 0;
        StartSoundId(SE_EMY_OLKP_APP, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        Vector ownPos;
        Vector groundPos;
        SetVectorXyzForFallToGround(&ownPos, mPos.x, mPos.y, mPos.z);
        if (TryFindTileTopBelow(ownPos, &groundPos) != 0) {
            if (mPos.y - groundPos.y <= 0x2000) {
                if (mKind == 1) {
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceIntroLandingSecondKind, 1);
                } else {
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceIntroLandingFirstKind, 1);
                }
            }
        }
    }
    return TRUE;
}

void KoopaNew::StartDefaultActionAndClearFlags() {
    StartDefaultActionWithGroundMove(GetObjectBySlot(0));
    gCourseGateFlags &= ~1;
    gTimeRemainingGateFlags &= ~0x10;
}

BOOL KoopaNew::AdvanceIntroLandingFirstKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        StartIntroAnimation();
        mIsImpactDone = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.x = 0;
                mVelocity.y = 0;
                mVelocity.z = 0;
                if (mIsImpactDone == 0) {
                    (this->*mImpactFunc)();
                    SetSurpriseRequested(1);
                    mIsImpactDone = 1;
                }
            }
            if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x1c000) {
                StartIntroShake();
                StartSoundId(SE_EMY_OLKP_BARK, &mPos);
                StartSeqRememberingId(BGM_BOSS);
            } else if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x5f000) {
                StartDefaultActionAndClearFlags();
                gViewScrollMode = 1;
                mIsEdgeZoomRequested = 1;
                ClearShakesWrapper();
            }
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                StartMoveToEdge();
            }
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceIntroLandingSecondKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        StartIntroAnimation();
        mIsImpactDone = 0;
        StartSoundId(SE_EMY_OLKP_APP, &mPos);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.x = 0;
                mVelocity.y = 0;
                mVelocity.z = 0;
                if (mIsImpactDone == 0) {
                    CreateSecondEmitterAt(15, mPos);
                    SetSurpriseRequested(1);
                    StartShakeAndSoundId(0, 216);
                    mIsImpactDone = 1;
                }
            }
            if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x32000) {
                StartSeqRememberingId(BGM_BOSS);
            } else if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x36000) {
                StartSoundId(SE_EMY_HNKP_UNITE, &mPos);
            }
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceIntroMoveInSecondKind, 1);
            }
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceIntroMoveInSecondKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 1;
        mBodyModel.StartAnimationBlend(1, 10, 0x40000000, 0xc00, 0);
        mVelocity.x = -0x840;
        mVelocity.y = 0;
        mVelocity.z = 0;
        gViewScrollMode = 1;
        mIsEdgeZoomRequested = 1;
        StartDefaultActionAndClearFlags();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.y = 0;
            }
            if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
                mVelocity.x = 0;
            }
            (this->*mMoveEventsFunc)();
            UpdateHeadAngleTowardSlotObject();
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceThrows, 1);
            }
        }
    }
    return TRUE;
}

inline void KoopaNew::GetSetThirdBodyBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetThirdBodyBoxSmall;
}
inline KoopaNewSlotPlayerFn KoopaNew::DamageAndKnockBackSlotObjectFunc() {
    return &KoopaNew::DamageAndKnockBackSlotObject;
}
inline KoopaNewVoidNoArgFn KoopaNew::AdvanceAttackAndJumpTimersFunc() {
    return &KoopaNew::AdvanceAttackAndJumpTimers;
}
BOOL KoopaNew::AdvanceIntroThirdKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        SetSurpriseRequested(1);
        StartIntroAnimation();
        mIsImpactDone = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.x = 0;
                mVelocity.y = 0;
                mVelocity.z = 0;
            }
            s32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
            if (framePos == 0x17000) {
                StartIntroShake();
                StartSoundId(SE_EMY_OLKP_BARK, &mPos);
            } else if (framePos == 0x60000) {
                ClearShakesWrapper();
                StartDefaultActionAndClearFlags();
                gViewScrollMode = 1;
                mIsEdgeZoomRequested = 1;
                ((PotKoopaJr *) FindNextObjectOfKind(0x74, NULL))->mSignaled = 1;
            }
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                StartMoveToEdge();
            }
        }
    }
    return TRUE;
}

void KoopaNew::AdvanceAttackAndJumpTimers() {
    if (mJumpTimer > 0) {
        if (mAttackTimer > 0) {
            mAttackTimer--;
            mJumpTimer--;
        }
    }
}

BOOL KoopaNew::AdvanceBarrage(s32 funcArgument) {
    s16 emitterAngles[3];
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsImpactDone = 0;
        mBodyModel.StartAnimationBlend(0x11, 8, 0x40000000, 0x800, 0);
        mBarrageIndex = 0;
        mFirstEmitterHandle = 0;
        mSecondEmitterHandle = 0;
        KoopaNewVectorFn creatorFunc = HandlerForGroup10(HANDLER_CREATE_BARRAGE_OBJECT_AT_POS);
        mParticleKind = 3;
        mCreateObjectFunc = creatorFunc;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
        ClearShakesWrapper();
        KoopaNewVectorFn creatorFunc = HandlerForGroup10(HANDLER_CREATE_THREE_OBJECTS_AT_POS);
        mParticleKind = 2;
        mCreateObjectFunc = creatorFunc;
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        s16 barrageIndex = mBarrageIndex;
        s32 endFramePos;
        u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
        endFramePos = barrageIndex * 0xd800 + 0x1c000;
        if (framePos >= 0x1a000 && framePos <= 0x4e000) {
            s32 angleIndex = (u16) gBarrageAngles[barrageIndex] >> 4;
            Vector emitterDir;
            emitterDir.x = (s32) (((s64) FX_SinCosTable_[angleIndex * 2 + 1] * 0xa000 + 0x800) >> 12);
            emitterDir.y = (s32) (((s64) FX_SinCosTable_[angleIndex * 2] * 0xa000 + 0x800) >> 12);
            emitterDir.z = 0;
            emitterDir.TryNormalize();
            emitterAngles[0] = emitterDir.x;
            emitterAngles[1] = emitterDir.y;
            emitterAngles[2] = emitterDir.z;
            mFirstEmitterHandle =
                KeepOrCreateSecondEmitterEntry(mFirstEmitterHandle, 0x15, mHeadPos, emitterAngles, NULL, NULL, NULL);
            mSecondEmitterHandle =
                KeepOrCreateSecondEmitterEntry(mSecondEmitterHandle, 0x16, mHeadPos, emitterAngles, NULL, NULL, NULL);
        }
        if (framePos >= endFramePos && framePos <= 0x52000) {
            if (mBarrageIndex == 0) {
                StartBarrageShake();
                StartSoundId(SE_EMY_OLKP_BARK, &mPos);
            }
            CreateObjectNearHead();
            mBarrageIndex++;
        }
        if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
            mAttackTimer = 12;
            mTimerFunc = &KoopaNew::AdvanceAttackAndJumpTimers;
            StartMoveToEdge();
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceMoveToEdge(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        StartMoveInDirection();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        if ((this->*mTryInterruptFunc)() != 0) {
            return TRUE;
        }
        (this->*mTimerFunc)();
        if ((this->*mTryActionFunc)(1) != 0) {
            return TRUE;
        }
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        (this->*mMoveEventsFunc)();
        if (mFaceTimer > 0) {
            if (TryFaceAfterTimer() != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
                return TRUE;
            }
        } else {
            if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                mFaceTimer = 10;
            }
        }
        UpdateHeadAngleTowardSlotObject();
        s32 edgeResult = GetEdgeReached();
        if (edgeResult == 1) {
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvancePauseAtEdge, 1);
        } else if (edgeResult == 2) {
            mPendingDirection = -1;
            mMoveDirection = 0;
            StartThrowTimer();
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceThrows, 1);
        }
    }
    return TRUE;
}

inline KoopaNewVoidNoArgFn KoopaNew::DrawFirstKindFunc() {
    return &KoopaNew::DrawFirstKind;
}
ProcessKindRecord gSecondKindRecord = {{CreateKoopaNewSecondKind, 0x84, 0x96}, LoadSecondKindFiles};
ProcessKindRecord gThirdKindRecord = {{CreateKoopaNewThirdKind, 0x85, 0x97}, LoadThirdKindFiles};
void KoopaNew::StartMoveInDirection() {
    mFaceTimer = 0;
    mIsHeadAngleEnabled = 1;
    SpeedByKindTable speeds = gMoveSpeedByKind;
    if (RefreshMoveDirection() == 0) {
        mVelocity.x = -speeds.mSpeedByKind[mKind];
        mVelocity.y = 0;
        mVelocity.z = 0;
        StartMoveAnimation();
    } else {
        mVelocity.x = speeds.mSpeedByKind[mKind];
        mVelocity.y = 0;
        mVelocity.z = 0;
        StartMoveAnimationReversed();
    }
}

s32 KoopaNew::GetEdgeReached() {
    return (this->*mEdgeReachedFunc)();
}

BOOL KoopaNew::GetEdgeReachedFirstKind() {
    s32 horizontalSpeed = mVelocity.x;
    if (horizontalSpeed < 0) {
        s32 minBound = mMinBoundPosX;
        if (GetMinBoundEdgePosX() <= minBound) {
            if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x29800) {
                return TRUE;
            }
        }
    } else if (horizontalSpeed > 0) {
        s32 maxBound = mMaxBoundPosX;
        if (GetMaxBoundEdgePosX() >= maxBound - 0x8000) {
            if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x2000) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

s32 KoopaNew::GetEdgeReachedSecondKind() {
    s32 horizontalSpeed = mVelocity.x;
    if (horizontalSpeed < 0) {
        s32 minBound = mMinBoundPosX;
        if (GetMinBoundEdgePosX() <= minBound) {
            return 1;
        }
    } else if (horizontalSpeed > 0) {
        s32 maxBound = mMaxBoundPosX;
        if (GetMaxBoundEdgePosX() >= maxBound - 0x2000) {
            return 2;
        }
    }
    return 0;
}

BOOL KoopaNew::GetEdgeReachedThirdKind() {
    s32 horizontalSpeed = mVelocity.x;
    if (horizontalSpeed < 0) {
        s32 minBound = mMinBoundPosX;
        if (GetMinBoundEdgePosX() <= minBound) {
            if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x29800) {
                return TRUE;
            }
        }
    } else if (horizontalSpeed > 0) {
        s32 maxBound = mMaxBoundPosX;
        if (GetMaxBoundEdgePosX() >= maxBound - 0x10000) {
            if (mBodyModel.mFrameIndexCounter.mFramePosition == 0x2000) {
                return TRUE;
            }
        }
    }
    return FALSE;
}

BOOL KoopaNew::AdvanceJump(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        StartJump();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (mBodyModel.mFrameIndexCounter.mFramePosition < gJumpEndFramePosByKind[mKind]) {
            AdvanceVisualsAfterMove();
        }
        UpdateHeadAngleTowardSlotObject();
        if (mBodyModel.mFrameIndexCounter.mFramePosition >= gJumpAirFramePosByKind[mKind]) {
            AdvanceVelocityY();
            AdvancePositionByAngle();
            Vector ownPos;
            Vector groundPos;
            SetVectorXyzForJumpAndThrow(&ownPos, mPos.x, mPos.y, mPos.z);
            BOOL hasGround = TryFindTileTopBelow(ownPos, &groundPos);
            if (mVelocity.y < 0 && hasGround != 0) {
                if (mPos.y - groundPos.y <= 0x10000) {
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceLanding, 1);
                    return TRUE;
                }
            }
            s32 maxBound = mMaxBoundPosX;
            if (GetMaxBoundEdgePosX() >= maxBound + 0x8000) {
                mVelocity.x = 0;
            }
        } else {
            if (mFaceTimer > 0) {
                if (TryFaceAfterTimer() != 0) {
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
                    return TRUE;
                }
            } else {
                if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                    mFaceTimer = 10;
                }
            }
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceLanding(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mFaceTimer = 0;
        StartLandingAnimation();
        mIsImpactDone = 0;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        UpdateHeadAngleTowardSlotObject();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            if (mIsImpactDone == 0) {
                (this->*mImpactFunc)();
                mIsImpactDone = 1;
            }
            if (mFaceTimer > 0) {
                if (TryFaceAfterTimer() != 0) {
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
                    return TRUE;
                }
            } else {
                if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                    mFaceTimer = 10;
                }
            }
            if (mBodyModel.mFrameIndexCounter.mFramePosition >= 0x13800) {
                StartMoveToEdge();
            }
        } else {
            s32 maxBound = mMaxBoundPosX;
            if (GetMaxBoundEdgePosX() >= maxBound + 0x8000) {
                mVelocity.x = 0;
            }
        }
    }
    return TRUE;
}

const s16 gFacingAngleByDirection[2] = {0x4000, -16384};
void KoopaNew::StartJump() {
    SpeedXBySide speedsBySide = gJumpSpeedXByDirection;
    s32 riseSpeed = gJumpSpeedYByKind[mKind];
    mIsHeadAngleEnabled = 1;
    mFaceTimer = 0;
    s32 sideIndex = RefreshMoveDirection();
    mVelocity.x = speedsBySide.mSpeedXBySide[sideIndex];
    mVelocity.y = riseSpeed;
    mVelocity.z = 0;
    StartJumpAnimation();
}

BOOL KoopaNew::AdvanceCreateObjectNearHead(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 1;
        mFaceTimer = 0;
        StartCreateObjectNearHeadAnimation();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            if ((this->*mTryInterruptFunc)() != 0) {
                return TRUE;
            }
            ObjectEaseHeadAngleToZero();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.y = 0;
            }
            u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
            if (framePos == 0x18000) {
                StartHeadParticles();
            } else if (framePos == 0x1a000) {
                CreateObjectNearHead();
            }
            if (mFaceTimer > 0) {
                if (TryFaceAfterTimer() != 0) {
                    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
                    return TRUE;
                }
            } else {
                if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                    mFaceTimer = 10;
                }
            }
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                (this->*mSetBodyBoxFunc)();
                mMainCollider.AddToColliderList();
                StartMoveToEdge();
                return TRUE;
            }
        }
    }
    return TRUE;
}

const u32 gAttackFramePosThirdKind[2] = {0x2f000, 0x29800};
BOOL KoopaNew::AdvanceObjectThenImpact(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 1;
        mFaceTimer = 0;
        StartObjectThenImpactAnimation();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            ObjectEaseHeadAngleToZero();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.y = 0;
            }
            (this->*mSetFourthBodyBoxFunc)();
            mMainCollider.AddToColliderList();
            u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
            if (framePos == 0x22000) {
                StartHeadParticles();
            } else if (framePos == 0x24000) {
                CreateObjectNearHead();
            } else if (framePos == 0x2f000) {
                (this->*mImpactFunc)();
            } else if (framePos <= 0xd000 || framePos >= 0x32000) {
                if (mFaceTimer > 0) {
                    if (TryFaceAfterTimer() != 0) {
                        SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
                        return TRUE;
                    }
                } else {
                    if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                        mFaceTimer = 10;
                    }
                }
            }
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                (this->*mSetBodyBoxFunc)();
                mMainCollider.AddToColliderList();
                mTimer = 2;
                mCurrentFuncStep = 2;
            }
        } else if (funcStep == 2) {
            if (mTimer != 0) {
                mTimer--;
            }
            if (IsTimerZeroForImpact(mTimer)) {
                StartMoveToEdge();
            }
        }
    }
    return TRUE;
}

const u32 gJumpAirFramePosByKind[3] = {0x23000, 0x10000, 0x23000};
const CarryHeightTable gCarryHeightByScale = {{0xc000, 0x10000}};
BOOL KoopaNew::AdvanceThrows(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 1;
        mFaceTimer = 0;
        StartThrowsAnimation();
        mThrowsRemaining = 3;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        if (funcStep == 1) {
            AdvanceVisualsAfterMove();
            AdvanceVelocityY();
            AdvancePositionByAngle();
            ThrowEaseHeadAngleToZero();
            if (mTileContact.RefreshTopContactWithLine() != 0) {
                mVelocity.y = 0;
            }
            u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
            if (framePos == 0x16800) {
                mEventFlags = mEventFlags | 1;
            } else if (framePos == 0x18000) {
                mEventFlags = mEventFlags & 0xfe;
                ThrowProjectile();
            }
            if (mFaceTimer > 0) {
                if (TryFaceAfterTimer() != 0) {
                    SetKoopaNewCurrentFunc(this, HandlerForGroup4(HANDLER_ADVANCE_ROTATE_AND_ACCELERATE), 1);
                    return TRUE;
                }
            } else {
                if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
                    mFaceTimer = 10;
                }
            }
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                mThrowsRemaining = mThrowsRemaining - 1;
                if (mThrowsRemaining != 0) {
                    mBodyModel.mFrameIndexCounter.mFramePosition = 0;
                } else {
                    StartMoveToEdge();
                }
            }
        }
    }
    return TRUE;
}

void KoopaNew::ThrowProjectile() {
    Vector impactPos;
    SetVectorXyzForJumpAndThrow(&impactPos, mThrowPos.x, mThrowPos.y, mThrowPos.z - 0x10000);
    StartSoundId(SE_EMY_HAMMER, &impactPos);
    AddModelProjectileWithRotation(4, &impactPos, 0, 0, NULL, 0);
}

void KoopaNew::CreateObjectNearHead() {
    Vector impactPos;
    impactPos.x = mHeadPos.x - 0xc000;
    impactPos.y = mHeadPos.y - 0x6000;
    impactPos.z = mHeadPos.z;
    StartSoundId(SE_EMY_OLKP_FIRE_SHOT, &impactPos);
    (this->*mCreateObjectFunc)(&impactPos);
}

void KoopaNew::CreateObjectAtPos(Vector *pos) {
    s8 kind = mKind;
    s32 scaleValue = 0x1000;
    CreateWithStartValues(PROCESS_KIND_KOOPAFIRE, kind << 28, pos, NULL, &scaleValue, NULL);
}

void KoopaNew::CreateObjectAtPosWithFlags(Vector *pos) {
    s8 kind = mKind;
    s32 scaleValue = 0x1400;
    CreateWithStartValues(PROCESS_KIND_KOOPAFIRE, 0x1001 | (kind << 28), pos, NULL, &scaleValue, NULL);
}

void KoopaNew::CreateThreeObjectsAtPos(Vector *pos) {
    s32 kindBits = mKind << 28;
    ObjectParamTable paramTable = gThreeObjectParams;
    s32 scaleValue = 0x1400;
    for (s32 i = 0; i < 3; i++) {
        u32 paramBits = paramTable.mParams[i];
        CreateWithStartValues(PROCESS_KIND_KOOPAFIRE, paramBits | kindBits, pos, NULL, &scaleValue, NULL);
    }
}

void KoopaNew::CreateBarrageObjectAtPos(Vector *pos) {
    pos->x += 0xc000;
    pos->y += 0xa000;
    s16 barrageIndex = mBarrageIndex;
    s8 kind = mKind;
    u32 objectParam = ((gBarrageAngles[barrageIndex] << 4) & 0xffff0) | 3 | (kind << 28);
    s32 scaleValue = 0x1400;
    CreateWithStartValues(PROCESS_KIND_KOOPAFIRE, objectParam, pos, NULL, &scaleValue, NULL);
}

BOOL KoopaNew::TryFaceAfterTimer() {
    mFaceTimer--;
    if (IsTimerZeroForFace(mFaceTimer)) {
        if (GetNearestHorizontalSignBit(this, &mPos) == 0) {
            return TRUE;
        }
    }
    return FALSE;
}

s32 KoopaNew::RefreshMoveDirection() {
    s8 pendingSide = mPendingDirection;
    if (pendingSide > 0) {
        mPendingDirection = -1;
        mMoveDirection = pendingSide;
        return pendingSide;
    }
    BOOL side;
    if (((u32) mHandlerParam >> 16) & 1) {
        s32 maxBound = mMaxBoundPosX;
        if (GetMaxBoundEdgePosX() >= maxBound) {
            side = 0;
        } else {
            side = 1;
        }
    } else {
        s32 minBound = mMinBoundPosX;
        side = GetMinBoundEdgePosX() <= minBound;
    }
    mPendingDirection = side;
    mMoveDirection = side;
    return side;
}

BOOL KoopaNew::AdvanceRotateThenMoveToEdge(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mIsHeadAngleEnabled = 1;
        StartRotateThenMoveToEdgeAnimation();
        mFacing = FACING_LEFT;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        mBodyModel.AdvanceAnimationBlend();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        (this->*mSetSecondBodyBoxFunc)();
        mMainCollider.AddToColliderList();
        mRotation.mAngleY = mRotation.mAngleY + gRotationPerCallByDirection[mFacing];
        EaseHeadAngleToZero();
        s16 maxAngle = gFacingAngleByDirection[0];
        if (mRotation.mAngleY >= maxAngle) {
            mRotation.mAngleY = maxAngle;
            (this->*mSetBodyBoxFunc)();
            mMainCollider.AddToColliderList();
            (this->*mSetHeadBoxFunc)();
            mHeadCollider.AddToColliderList();
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateAndAccelerate, 1);
        } else if (mRotation.mAngleY <= gFacingAngleByDirection[1]) {
            mRotation.mAngleY = gFacingAngleByDirection[1];
            (this->*mSetBodyBoxFunc)();
            mMainCollider.AddToColliderList();
            (this->*mSetHeadBoxFunc)();
            mHeadCollider.AddToColliderList();
            mMoveDirection = 0;
            mHandlerParam = 0;
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceMoveToEdge, 1);
        }
    }
    return TRUE;
}

const u16 gRecoilAnimationByKind[3] = {0xe, 0xe, 0xe};
const u32 gActionFramePosSecondKind[2] = {0x2b000, 0x28800};
const u16 gDefeatOnFlagAnimationByKind[3] = {0xa, 9, 0xa};
BOOL KoopaNew::AdvanceRotateAndAccelerate(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 1;
        StartRotateAndAccelerateAnimation();
        mFacing = FACING_RIGHT;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        mBodyModel.AdvanceAnimationBlend();
        mVelocity.x += 66;
        if (mVelocity.x > 0x1080) {
            mVelocity.x = 0x1080;
        }
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        (this->*mSetSecondBodyBoxFunc)();
        mMainCollider.AddToColliderList();
        if (mPos.x > mMaxBoundPosX - 0x20000) {
            mVelocity.x = 0;
        }
        mRotation.mAngleY = mRotation.mAngleY + gRotationPerCallByDirection[0];
        EaseHeadAngleByHeight();
        if (mRotation.mAngleY >= gFacingAngleByDirection[0]) {
            mRotation.mAngleY = gFacingAngleByDirection[0];
            (this->*mSetBodyBoxFunc)();
            mMainCollider.AddToColliderList();
            (this->*mSetHeadBoxFunc)();
            mHeadCollider.AddToColliderList();
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetKoopaNewCurrentFunc(this, HandlerForGroup4(HANDLER_ADVANCE_ACCELERATE_TO_BOUND), 1);
            }
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceAccelerateToBound(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 1;
        StartAccelerateToBoundAnimation();
        mTimer = 16;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        (this->*mStartMoveEventsFunc)();
        if (mPos.x > mMaxBoundPosX - 0x12000) {
            mVelocity.x = 0;
        } else {
            mVelocity.x += 66;
            if (mVelocity.x > 0x1080) {
                mVelocity.x = 0x1080;
            }
            AdvanceVelocityY();
        }
        if (mTimer != 0) {
            mTimer--;
            if (mTimer == 0) {
                (this->*mSetThirdBodyBoxFunc)();
                mMainCollider.AddToColliderList();
            }
        }
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        UpdateHeadAngleTowardSlotObject();
        if (mFacing != GetNearestHorizontalSignBit(this, &mPos)) {
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceReduceSpeedToStop, 1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceReduceSpeedToStop(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 1;
        StartReduceSpeedAnimation();
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        mBodyModel.AdvanceAnimationBlend();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        if (mPos.x > mMaxBoundPosX - 0x12000) {
            mVelocity.x = 0;
        }
        EaseHeadAngleToSlightTilt();
        if (mVelocity.x > 0) {
            mVelocity.x -= 69;
        } else {
            mVelocity.x = 0;
            if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateThenMoveToEdge, 1);
            }
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceCarryAndJumpSlotObject(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        StartCarryAnimation();
        mIsHeadAngleEnabled = 0;
        mMainCollider.RemoveFromColliderList();
        mHeadCollider.RemoveFromColliderList();
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mScaleFactor = 0x1000;
        mSlotObject = GetCurrentSlotObject();
        mSavedSlotObjectVelocityX = mSlotObject->mVelocity.x;
        mSlotObject->TryEnterInertAction(1);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        CarryHeightTable heightTable = gCarryHeightByScale;
        s32 scaleEntry;
        s32 heightOffset;
        s32 stretchRatio;
        s32 squashDivisor;
        s8 scaleIndex;
        scaleIndex = mScaleIndex;
        scaleEntry = gBodyScaleByIndex[scaleIndex];
        heightOffset = heightTable.mHeights[scaleIndex];
        stretchRatio = ((mScaleFactor - 0x1000) << 12) / 0x2400 + 0x1000;
        squashDivisor = MUL_FIXED12_ROUNDED(mScaleFactor, 0xa00);
        if (squashDivisor < 0x1000) {
            squashDivisor = 0x1000;
        }
        mScale.z = MUL_FIXED12_ROUNDED(stretchRatio, scaleEntry);
        mScale.y = (scaleEntry << 12) / squashDivisor;
        Vector position = mSlotObject->mPos;
        s32 raisedHeight = mHeadPos.y + heightOffset / squashDivisor;
        position.y = raisedHeight;
        SetSlotPlayerPos(mSlotObject, position.x, raisedHeight, position.z);
        mScaleFactor += 0x5aa;
        if (mScaleFactor > 0x3200) {
            mScaleFactor = 0x3200;
            mSlotObject->mMoveSpeed = mSavedSlotObjectVelocityX;
            mSlotObject->EnterDefaultAction();
            mSlotObject->TryJumpWithSpeed(0x5000, 0, 1, 1, 0);
            StartCarryEndShakeAndSound();
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceShrinkToBodyScale, 1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceShrinkToBodyScale(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        s8 scaleIndex = mScaleIndex;
        s32 scaleEntry = gBodyScaleByIndex[scaleIndex];
        s32 stretchRatio = (mScaleFactor - 0x1000 << 12) / 0x2400 + 0x1000;
        s32 squashDivisor = (s32) ((s64) mScaleFactor * 0xa00 + 0x800 >> 12);
        if (squashDivisor < 0x1000) {
            squashDivisor = 0x1000;
        }
        mScale.z = (s32) ((s64) stretchRatio * scaleEntry + 0x800 >> 12);
        mScale.y = (scaleEntry << 12) / squashDivisor;
        mScaleFactor -= 0x16a8;
        if (mScaleFactor < 0x1000) {
            mScaleFactor = 0x1000;
            mScale.x = scaleEntry;
            mScale.y = scaleEntry;
            mScale.z = scaleEntry;
            StartDefeatSequence(1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceCarrySlotObjectThenBreak(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        StartCarryAnimation();
        mIsHeadAngleEnabled = 0;
        mMainCollider.RemoveFromColliderList();
        mHeadCollider.RemoveFromColliderList();
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mScaleFactor = 0x1000;
        mSlotObject = GetCurrentSlotObject();
        mSavedSlotObjectVelocityX = mSlotObject->mVelocity.x;
        mSlotObject->TryEnterInertAction(1);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        s32 squashValue = mScaleFactor;
        mScale.z = MUL_FIXED12_ROUNDED((squashValue - 0x1000) / 12 + 0x1000, 0x1440);
        mScale.y = 0x1440000 / squashValue;
        Vector slotPos = mSlotObject->mPos;
        s32 raisedHeight = mHeadPos.y + 0xc000 / squashValue;
        slotPos.y = raisedHeight;
        SetSlotPlayerPos(mSlotObject, slotPos.x, raisedHeight, slotPos.z);
        mScaleFactor += 0x680;
        if (mScaleFactor >= 0x7180) {
            mScaleFactor = 0x7800;
            StartCarryEndShakeAndSound();
            mSlotObject->EnterDefaultAction();
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceBreakIntoPieces, 1);
        }
    }
    return TRUE;
}

const BoundEdgeOffsetTable gMaxBoundEdgeOffsets = {{{-98304, 0x18000}, {-131072, 0x20000}}};
inline KoopaNewCurrentFn KoopaNew::HandlerForGroup4(s32 use) {
    return use == HANDLER_ADVANCE_ROTATE_AND_ACCELERATE3         ? &KoopaNew::AdvanceRotateAndAccelerate
           : use == HANDLER_ADVANCE_ACCELERATE_TO_BOUND          ? &KoopaNew::AdvanceAccelerateToBound
           : use == HANDLER_ADVANCE_DEFEAT_FIRST_KIND            ? &KoopaNew::AdvanceDefeatFirstKind
           : use == HANDLER_ADVANCE_FINISH_ANIMATION_THEN_DEFEAT ? &KoopaNew::AdvanceFinishAnimationThenDefeat
           : use == HANDLER_ADVANCE_DEFEAT_THIRD_KIND            ? &KoopaNew::AdvanceDefeatThirdKind
           : use == HANDLER_ADVANCE_ROTATE_AND_ACCELERATE        ? &KoopaNew::AdvanceRotateAndAccelerate
                                                                 : &KoopaNew::AdvanceRotateAndAccelerate;
}
const u32 gEventParticleIdsByKind[3] = {0xf, 0x10, 0x27};
const u16 gLandingAnimationByKind[3] = {9, 8, 9};
inline KoopaNewCurrentFn KoopaNew::HandlerForGroup5(s32 use) {
    return use == HANDLER_TRY_START_ACTION_THIRD_KIND            ? &KoopaNew::TryStartActionThirdKind
           : use == HANDLER_ADVANCE_BARRAGE                      ? &KoopaNew::AdvanceBarrage
           : use == HANDLER_ADVANCE_CARRY_AND_JUMP_SLOT_OBJECT2  ? &KoopaNew::AdvanceCarryAndJumpSlotObject
           : use == HANDLER_ADVANCE_CARRY_SLOT_OBJECT_THEN_BREAK ? &KoopaNew::AdvanceCarrySlotObjectThenBreak
           : use == HANDLER_ADVANCE_CREATE_OBJECT_NEAR_HEAD      ? &KoopaNew::AdvanceCreateObjectNearHead
           : use == HANDLER_ADVANCE_MOVE_TO_EDGE                 ? &KoopaNew::AdvanceMoveToEdge
                                                                 : &KoopaNew::AdvanceObjectThenImpact;
}
const PushXBySideTable gPushXBySide = {{0x2000, -8192}};
const u16 gObjectThenImpactAnimationByKind[3] = {6, 6, 6};
const RecoilSpeedTable gRecoilSpeeds = {{0x1200, 0x1400}};
const u16 gFallAnimationByKind[3] = {8, 7, 8};
const u32 gKindParticleIds[3][5] = {{7, 8, 9, 0xa, 0xb}, {0xa, 0xb, 0xc, 0xd, 0xe}, {0x1b, 0x1c, 0x1d, 0x1e, 0x1f}};
const u16 gJumpAnimationByKind[3] = {8, 7, 8};
const u16 gFinishAnimationByKind[3] = {0xd, 0xc, 0xd};
const u16 gIntroAnimationByKind[3] = {0xf, 0xf, 0x10};
BOOL KoopaNew::AdvanceBreakIntoPieces(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mFirstEmitterHandle = 0;
        mSecondEmitterHandle = 0;
        mTimer = 1;
        mCurrentFuncStep = 1;
    } else if (funcStep == -1) {
        RequestEndAndAdjustEntry(1);
    } else if (funcStep == 1) {
        Vector startPos;
        SetVectorXyzForBreakPieces(&startPos, mPos.x, mPos.y + 0x18000, mPos.z);
        mFirstEmitterHandle =
            KeepOrCreateSecondEmitterEntry(mFirstEmitterHandle, 0, startPos, NULL, NULL, NULL, GetEmitterKeeper());
        mSecondEmitterHandle =
            KeepOrCreateSecondEmitterEntry(mSecondEmitterHandle, 1, startPos, NULL, NULL, NULL, GetEmitterKeeper());
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForBreakIntoPieces(mTimer)) {
            Vector burstPos;
            SetVectorXyzForBreakPieces(&burstPos, mPos.x, mPos.y + 0x18000, mPos.z);
            ResetPieces(&burstPos, gBreakPieceIndices, 8);
            mTimer = 200;
            mDrawFunc = &KoopaNew::DrawPieces;
            mCurrentFuncStep = 2;
        }
    } else if (funcStep == 2) {
        AdvanceVisualsAfterMove();
        Vector updatePos;
        SetVectorXyzForBreakPieces(&updatePos, mPos.x, mPos.y + 0x18000, mPos.z);
        mFirstEmitterHandle =
            KeepOrCreateSecondEmitterEntry(mFirstEmitterHandle, 0, updatePos, NULL, NULL, NULL, GetEmitterKeeper());
        mSecondEmitterHandle =
            KeepOrCreateSecondEmitterEntry(mSecondEmitterHandle, 1, updatePos, NULL, NULL, NULL, GetEmitterKeeper());
        Vector firstPositions[1];
        Vector secondPositions[7];
        GetEmitterParticlePositions(firstPositions, mFirstEmitterHandle, 1);
        GetEmitterParticlePositions(secondPositions, mSecondEmitterHandle, 7);
        Vector pieceVec;
        s32 i;
        Vector *firstCursor = firstPositions;
        for (i = 0; i < sizeof(firstPositions) / sizeof(firstPositions[0]); i++) {
            pieceVec.x = (*firstCursor).x;
            pieceVec.y = (*firstCursor).y;
            pieceVec.z = 0x270000;
            mPieces[i].AdvanceAtPos(&pieceVec);
            firstCursor++;
        }
        Vector *secondCursor = secondPositions;
        for (s32 j = 0; j < sizeof(secondPositions) / sizeof(secondPositions[0]); j++) {
            pieceVec.x = (*secondCursor).x;
            pieceVec.y = (*secondCursor).y;
            pieceVec.z = 0x270000;
            mPieces[j + 1].AdvanceAtPos(&pieceVec);
            secondCursor++;
        }
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForBreakIntoPieces(mTimer)) {
            mDrawFunc = 0;
            mCurrentFuncStep = -1;
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceFinishAnimationThenDefeat(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        StartFinishAnimation();
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 0;
        mEndProgress = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
            StartDefeatSequence(1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceFinishAnimationThenBreak(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mBodyModel.StartAnimationBlend(13, 2, 0x40000000, 0x800, 0);
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 0;
        mEndProgress = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep != -1) {
        AdvanceVisualsAfterMove();
        if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
            SetKoopaNewCurrentFunc(this, HandlerForGroup8(HANDLER_ADVANCE_BREAK_INTO_PIECES), 1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceRecoilAfterDamage(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        StartRecoilAnimation();
        if (mRecoilDirection != 0) {
            mAccelPerCall = -57;
            mVelocity.x = 0x1200;
            mVelocity.y = 0x2000;
            mVelocity.z = 0;
        } else {
            mAccelPerCall = 57;
            mVelocity.x = -0x1200;
            mVelocity.y = 0x2000;
            mVelocity.z = 0;
        }
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
        mHeadAngle = 0;
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        mVelocity.x += mAccelPerCall;
        if (mAccelPerCall < 0 && mVelocity.x <= 0) {
            mVelocity.x = 0;
        } else if (mAccelPerCall > 0 && mVelocity.x >= 0) {
            mVelocity.x = 0;
        }
        AdvanceVelocityY();
        if (mRotation.mAngleY > 0) {
            if (mVelocity.x > 0) {
                s32 maxBound = mMaxBoundPosX;
                if (GetMinBoundEdgePosX() >= maxBound + 0x10000) {
                    mVelocity.x = 0;
                }
            } else if (mVelocity.x < 0) {
                s32 minBound = mMinBoundPosX;
                if (GetMaxBoundEdgePosX() <= minBound) {
                    mVelocity.x = 0;
                }
            }
        } else {
            if (mVelocity.x > 0) {
                s32 maxBound = mMaxBoundPosX;
                if (GetMaxBoundEdgePosX() >= maxBound + 0x10000) {
                    mVelocity.x = 0;
                }
            } else if (mVelocity.x < 0) {
                s32 minBound = mMinBoundPosX;
                if (GetMinBoundEdgePosX() <= minBound) {
                    mVelocity.x = 0;
                }
            }
        }
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
            if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateThenMoveToEdge, 1);
            } else {
                SetKoopaNewCurrentFunc(this, HandlerForGroup4(HANDLER_ADVANCE_ROTATE_AND_ACCELERATE2), 1);
            }
        }
    }
    return TRUE;
}

const u32 gJumpFramePosThirdKind[2] = {0x2f000, 0x29800};
const s16 gAttackTimersThirdKind[8] = {0x15, 0xa, 0x15, 0x15, 0x15, 0xa, 0xa, 0x15};
inline KoopaNewSlotPlayerFn KoopaNew::DamageSlotObjectIfVulnerableFunc() {
    return &KoopaNew::DamageSlotObjectIfVulnerable;
}
const ColliderParams gHeadBoxLarge = {0xe000, 0, 0x18000, 0xe000, 4, 0, 0x93, 2, 0, ResolveEnemyOrPlayerContact};
BOOL KoopaNew::AdvanceRecoilAfterContact(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        StartRecoilAnimation();
        RecoilSpeedTable speeds = gRecoilSpeeds;
        s32 startSpeed = speeds.mSpeeds[mHandlerParam & 1];
        if (mRecoilDirection != 0) {
            mAccelPerCall = -startSpeed / 80;
            mVelocity.x = startSpeed;
            mVelocity.y = 0x2000;
            mVelocity.z = 0;
        } else {
            mAccelPerCall = startSpeed / 80;
            mVelocity.x = -startSpeed;
            mVelocity.y = 0x2000;
            mVelocity.z = 0;
        }
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
        mHeadAngle = 0;
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        mVelocity.x += mAccelPerCall;
        if (mAccelPerCall < 0 && mVelocity.x <= 0) {
            mVelocity.x = 0;
        } else if (mAccelPerCall > 0 && mVelocity.x >= 0) {
            mVelocity.x = 0;
        }
        AdvanceVelocityY();
        if (mRotation.mAngleY > 0) {
            if (mVelocity.x > 0) {
                s32 maxBound = mMaxBoundPosX;
                if (GetMinBoundEdgePosX() >= maxBound + 0x10000) {
                    mVelocity.x = 0;
                }
            } else if (mVelocity.x < 0) {
                s32 minBound = mMinBoundPosX;
                if (GetMaxBoundEdgePosX() <= minBound) {
                    mVelocity.x = 0;
                }
            }
        } else {
            if (mVelocity.x > 0) {
                s32 maxBound = mMaxBoundPosX;
                if (GetMaxBoundEdgePosX() >= maxBound + 0x10000) {
                    mVelocity.x = 0;
                }
            } else if (mVelocity.x < 0) {
                s32 minBound = mMinBoundPosX;
                if (GetMinBoundEdgePosX() <= minBound) {
                    mVelocity.x = 0;
                }
            }
        }
        AdvancePositionByAngle();
        if (mTileContact.RefreshTopContactWithLine() != 0) {
            mVelocity.y = 0;
        }
        if (mTileContact.RefreshSideContactFlags(NULL, 0) != 0) {
            mVelocity.x = 0;
        }
        if (mBodyModel.mFrameIndexCounter.IsAtEnd() != 0) {
            if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
                SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceRotateThenMoveToEdge, 1);
            } else {
                SetKoopaNewCurrentFunc(this, HandlerForGroup4(HANDLER_ADVANCE_ROTATE_AND_ACCELERATE3), 1);
            }
        }
    }
    return TRUE;
}

inline KoopaNewCurrentFn KoopaNew::AdvanceObjectThenImpact2Func() {
    return &KoopaNew::AdvanceObjectThenImpact;
}
inline void KoopaNew::GetSetHeadBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetHeadBoxSmall;
}
inline void KoopaNew::GetSetSecondBodyBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetSecondBodyBoxSmall;
}
inline void KoopaNew::GetSetFourthBodyBoxLargeFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetFourthBodyBoxLarge;
}
const ColliderParams gBodyBoxSmall = {-0x5000, 0x16000, 0xd000, 0x16000, 4, 0, 0x93, 2, 0, ResolveEnemyOrPlayerContact};
const s16 gBarrageAngles[6] = {-25088, -29824, 0x7970, 0x6680, 0x5400, 0};
const SpeedByKindTable gMoveSpeedByKind = {{0x580, 0x840, 0x580}};
inline void KoopaNew::GetAdvanceStartEventsWithShakeFirstKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::AdvanceStartEventsWithShake;
}
inline void KoopaNew::GetStartImpactFirstKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::StartImpactFirstKind;
}
inline KoopaNewVoidNoArgFn KoopaNew::HandlerForGroup6(s32 use) {
    return use == HANDLER_ADVANCE_ALL_TIMERS ? &KoopaNew::AdvanceAllTimers
           : use == HANDLER_DRAW_SECOND_KIND ? &KoopaNew::DrawSecondKind
                                             : &KoopaNew::DrawPieces;
}
const s32 gJumpSpeedYByKind[3] = {0x6400, 0x6400, 0x7400};
inline void KoopaNew::GetCreateObjectAtPosSecondKindFunc(KoopaNewVectorFn *out) {
    *out = &KoopaNew::CreateObjectAtPos;
}
const u16 gReduceSpeedAnimationByKind[3] = {4, 4, 4};
const u16 gDefeatAnimationByKind[3] = {0xb, 0xa, 0xb};
const s16 *gJumpTimersByKind[3] = {gJumpTimersFirstKind, gJumpTimersSecondKind, gJumpTimersThirdKind};
const s8 gDefeatPieceIndices[8] = {0, 1, 1, 2, 2, 3, 4, -1};
inline KoopaNewVoidNoArgFn KoopaNew::AdvanceMoveSoundEventsFunc() {
    return &KoopaNew::AdvanceMoveSoundEvents;
}
BOOL KoopaNew::AdvanceDefeatOnFlag(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        StartDefeatOnFlagAnimation();
        ClearShakesWrapper();
        mEndProgress = 1;
        mMainCollider.RemoveFromColliderList();
        mHeadCollider.RemoveFromColliderList();
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mIsHeadAngleEnabled = 0;
        mTimer = 90;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_JITABATA, &mPos);
        if (mRotation.mAngleY != -0x4000) {
            mRotation.mAngleY = mRotation.mAngleY + 0x444;
            if (mRotation.mAngleY >= 0x4000) {
                mRotation.mAngleY = 0x4000;
            }
        }
        Vector groundPos;
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZero(mTimer)) {
            mTimer = 1;
            mCurrentFuncStep = mCurrentFuncStep + 1;
        } else if (mPos.x >= mMaxBoundPosX - 0x8000) {
            mTimer = 64;
            mCurrentFuncStep = mCurrentFuncStep + 1;
        } else if (TryFindTileTopBelow(mPos, &groundPos) == 0) {
            mTimer = 38;
            mCurrentFuncStep = mCurrentFuncStep + 1;
        }
    } else if (funcStep == 2) {
        AdvanceVisualsAfterMove();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_JITABATA, &mPos);
        if (mRotation.mAngleY != -0x4000) {
            mRotation.mAngleY = mRotation.mAngleY + 0x444;
            if (mRotation.mAngleY >= 0x4000) {
                mRotation.mAngleY = 0x4000;
            }
        }
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZero(mTimer)) {
            StartDefeatSequence(1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceDefeatFirstKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mPos.z = -0x180000;
        if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
            mAccelPerCall = -0x80;
            mVelocity.x = 0x1400;
            mVelocity.y = 0x2c00;
            mVelocity.z = 0;
        } else {
            mAccelPerCall = 0x80;
            mVelocity.x = -0x1400;
            mVelocity.y = 0x2c00;
            mVelocity.z = 0;
        }
        mPos.z = 0x1ff000;
        mTimer = 10;
        StartDefeatAnimation();
        mIsHeadAngleEnabled = 0;
        mEndProgress = 1;
        mCurrentFuncStep = 1;
    } else if (funcStep == -1) {
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        AdvanceVelocityY();
        mVelocity.x += mAccelPerCall;
        if (mAccelPerCall < 0 && mVelocity.x <= 0) {
            mVelocity.x = 0;
        } else if (mAccelPerCall > 0 && mVelocity.x >= 0) {
            mVelocity.x = 0;
        }
        if (mVelocity.x > 0) {
            s32 edgePos;
            if (mRotation.mAngleY > 0) {
                edgePos = GetMinBoundEdgePosX();
            } else {
                edgePos = GetMaxBoundEdgePosX();
            }
            if (edgePos > mMaxBoundPosX + 0x4000) {
                mVelocity.x = 0;
            }
        }
        AdvancePositionByAngle();
        UpdateHeadAngleTowardSlotObject();
        if (mTimer != 0) {
            if (mTimer != 0) {
                mTimer--;
            }
            if (IsTimerZero(mTimer)) {
                StartSoundId(SE_EMY_OLKP_FALL_DOWN, &mPos);
            }
        }
        if (mPos.y < gSurfaceHeights[gCurrentSlot]) {
            mFirstEmitterHandle = 0;
            mSecondEmitterHandle = 0;
            StartEmittersAtSlotHeight();
            UpdateEmittersAtSlotHeight();
            StartSoundId(SE_EMY_OLKP_IN_LAVA, &mPos);
            mCurrentFuncStep = 2;
        }
    } else if (funcStep == 2) {
        AdvanceVisualsAfterMove();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (mPos.y + 0x50000 < gSurfaceHeights[gCurrentSlot] - 0x4000) {
            UpdateEmittersAtSlotHeight();
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceJumpCyclesAfterDefeat, 1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceJumpCyclesAfterDefeat(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        StartJumpCyclesAnimation();
        UpdateEmittersAtSlotHeight();
        mJumpCycleStep = 0;
        mJumpCyclesRemaining = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_GOBOGOBO, &mPos);
        UpdateEmittersAtSlotHeight();
        if (AdvanceJumpCycle() != 0) {
            mJumpCyclesRemaining = mJumpCyclesRemaining - 1;
            if (mJumpCyclesRemaining <= 0) {
                mTimer = 20;
                mCurrentFuncStep = 2;
            }
        }
    } else if (funcStep == 2) {
        AdvanceVisualsAfterMove();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_GOBOGOBO, &mPos);
        UpdateEmittersAtSlotHeight();
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZero(mTimer)) {
            SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceSecondModelRiseAndFall, 1);
        }
    }
    return TRUE;
}

inline KoopaNewVoidNoArgFn KoopaNew::HandlerForGroup7(s32 use) {
    return use == HANDLER_DRAW_THIRD_KIND ? &KoopaNew::DrawThirdKind : &KoopaNew::ResetJumpTimerAndAdvanceAttackTimer;
}
inline KoopaNewCurrentFn KoopaNew::HandlerForGroup8(s32 use) {
    return use == HANDLER_TRY_START_ACTION_FIRST_KIND           ? &KoopaNew::TryStartActionFirstKind
           : use == HANDLER_TRY_START_ACTION_SECOND_KIND        ? &KoopaNew::TryStartActionSecondKind
           : use == HANDLER_ADVANCE_BREAK_INTO_PIECES           ? &KoopaNew::AdvanceBreakIntoPieces
           : use == HANDLER_ADVANCE_FINISH_ANIMATION_THEN_BREAK ? &KoopaNew::AdvanceFinishAnimationThenBreak
           : use == HANDLER_ADVANCE_CREATE_OBJECT_NEAR_HEAD2    ? &KoopaNew::AdvanceCreateObjectNearHead
                                                                : &KoopaNew::AdvanceDefeatSecondKind;
}
inline KoopaNewVoidNoArgFn KoopaNew::HandlerForGroup9(s32 use) {
    return use == HANDLER_ADVANCE_MOVE_EVENTS_WITH_SHAKE ? &KoopaNew::AdvanceMoveEventsWithShake
           : use == HANDLER_SET_BODY_BOX_LARGE           ? &KoopaNew::SetBodyBoxLarge
                                                         : &KoopaNew::SetBodyBoxSmall;
}
inline void KoopaNew::GetSetThirdBodyBoxLargeFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetThirdBodyBoxLarge;
}
ProcessKindRecord gFirstKindRecord = {{CreateKoopaNew, 0x83, 0x95}, LoadFirstKindFiles};
const s16 *gAttackTimersByKind[3] = {gAttackTimersFirstKind, gAttackTimersSecondKind, gAttackTimersThirdKind};
const u32 gJumpEndFramePosByKind[3] = {0x31800, 0x20000, 0x31800};
s8 gDefeatProgress;
const s32 gPushYByScale[2] = {0x2000, 0x3200};
const u16 gObjectNearHeadAnimationByKind[3] = {5, 5, 5};
const TileBoundsRecord gKoopaNewUndersideBounds = {-1073741824, 0, 0x48000};
inline void KoopaNew::GetSetFourthBodyBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetFourthBodyBoxSmall;
}
BOOL KoopaNew::AdvanceJumpCycle() {
    BOOL hasCompleted = FALSE;
    s32 groundHeight = gSurfaceHeights[gCurrentSlot];
    switch (mJumpCycleStep) {
        case 0:
            mTimer = 20;
            mJumpCycleStep = 1;
            break;
        case 1:
            if (mTimer != 0) {
                mTimer--;
            }
            if (IsTimerZero(mTimer)) {
                mVelocity.x = 0;
                mVelocity.y = 0x1100;
                mVelocity.z = 0;
                mJumpCycleStep = KOOPA_NEW_JUMP_RISE_UNTIL_CRY;
            }
            break;
        case KOOPA_NEW_JUMP_RISE_UNTIL_CRY:
            AdvancePositionByAngle();
            if (mPos.y + 0x50000 > groundHeight) {
                mRotation.mAngleY = gFacingAngleByDirection[GetNearestHorizontalSignBit(this, &mPos)];
                StartSoundId(SE_EMY_OLKP_CRY, &mPos);
                mJumpCycleStep = KOOPA_NEW_JUMP_RISE_UNTIL_SECOND_LIMIT;
            }
            break;
        case KOOPA_NEW_JUMP_RISE_UNTIL_SECOND_LIMIT:
            AdvancePositionByAngle();
            if (mPos.y + 0x40000 > groundHeight + 0x20000) {
                mTimer = 14;
                mJumpCycleStep = KOOPA_NEW_JUMP_COUNTDOWN_THEN_FALL;
            }
            break;
        case KOOPA_NEW_JUMP_COUNTDOWN_THEN_FALL:
            if (mTimer != 0) {
                mTimer--;
            }
            if (IsTimerZero(mTimer)) {
                mVelocity.x = 0;
                mVelocity.y = -0xd00;
                mVelocity.z = 0;
                mJumpCycleStep = KOOPA_NEW_JUMP_FALL_UNTIL_LIMIT;
            }
            break;
        case KOOPA_NEW_JUMP_FALL_UNTIL_LIMIT:
            AdvancePositionByAngle();
            if (mPos.y + 0x50000 < groundHeight - 0x4000) {
                mTimer = 14;
                mRotation.mAngleY = gFacingAngleByDirection[GetNearestHorizontalSignBit(this, &mPos)];
                hasCompleted = TRUE;
                mJumpCycleStep = 1;
            }
            break;
    }
    return hasCompleted;
}

BOOL KoopaNew::AdvanceSecondModelRiseAndFall(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        mVelocity.x = 0;
        mVelocity.y = 0x1100;
        mVelocity.z = 0;
        UpdateEmittersAtSlotHeight();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_GOBOGOBO, &mPos);
        mSecondModel.StartAnimation(0, 0, 0x800, 0);
        mDrawFunc = &KoopaNew::DrawSecondModel;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
        RequestEndAndAdjustEntry(1);
    } else if (funcStep == 1) {
        mSecondModel.mFrameIndexCounter.AdvanceFrame();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_GOBOGOBO, &mPos);
        UpdateEmittersAtSlotHeight();
        AdvancePositionByAngle();
        if (mPos.y + 0x50000 >= gSurfaceHeights[gCurrentSlot]) {
            mRotation.mAngleY = gFacingAngleByDirection[GetNearestHorizontalSignBit(this, &mPos)];
            mCurrentFuncStep = 2;
        }
    } else if (funcStep == 2) {
        mSecondModel.mFrameIndexCounter.AdvanceFrame();
        AdvancePositionByAngle();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_GOBOGOBO, &mPos);
        UpdateEmittersAtSlotHeight();
        if (mPos.y + 0x30000 >= gSurfaceHeights[gCurrentSlot] + 0x10000) {
            mTimer = 100;
            StartSoundId(SE_EMY_OLKP_CRY, &mPos);
            mVelocity.x = 0;
            mVelocity.y = 0;
            mVelocity.z = 0;
            mVerticalAcceleration = -0x30;
            mCurrentFuncStep = 3;
        }
    } else if (funcStep == 3) {
        mSecondModel.mFrameIndexCounter.AdvanceFrame();
        AdvanceVelocityY();
        AdvancePositionByAngle();
        UpdateEmittersAtSlotHeight();
        StartSoundIdUnlessRunning(SE_EMY_OLKP_GOBOGOBO, &mPos);
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZero(mTimer)) {
            mCurrentFuncStep = -1;
        }
    }
    return TRUE;
}

inline void KoopaNew::GetSetSecondBodyBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetSecondBodyBoxSmall;
}
void KoopaNew::StartEmittersAtSlotHeight() {
    Vector emitterPos;
    emitterPos.x = mPos.x;
    emitterPos.y = gSurfaceHeights[gCurrentSlot];
    emitterPos.z = 0x200000;
    CreateSecondEmitterAt(16, emitterPos);
    CreateSecondEmitterAt(17, emitterPos);
}

void KoopaNew::UpdateEmittersAtSlotHeight() {
    Vector emitterPos;
    emitterPos.x = mPos.x;
    emitterPos.y = gSurfaceHeights[gCurrentSlot];
    emitterPos.z = 0x200000;
    mFirstEmitterHandle = KeepOrCreateSecondEmitterEntry(mFirstEmitterHandle, 12, emitterPos, NULL, NULL, NULL, NULL);
    mSecondEmitterHandle = KeepOrCreateSecondEmitterEntry(mSecondEmitterHandle, 13, emitterPos, NULL, NULL, NULL, NULL);
}

void KoopaNew::StartFiveParticlesAt(Vector *pos) {
    const u32 *particleIds = gKindParticleIds[mKind];
    for (s32 i = 0; i < 5; i++, particleIds++) {
        CreateSecondEmitterAt(*particleIds, *pos);
    }
}

void KoopaNew::AdvanceMoveEventsWithShake() {
    Vector emitPos;
    if (mEventFlags & 2) {
        SetVectorXyzForEmitPos(&emitPos, mFirstParticlePos.x, mFirstParticlePos.y - 0x8000,
                               mFirstParticlePos.z + 0xa000);
        CreateSecondEmitterAt(gEventParticleIdsByKind[mKind], mFirstParticlePos);
        StartShakeAndSoundId(0, 208);
        mEventFlags &= 0xfd;
        return;
    } else if (mEventFlags & 4) {
        SetVectorXyzForEmitPos(&emitPos, mSecondParticlePos.x, mSecondParticlePos.y - 0x8000,
                               mSecondParticlePos.z + 0xa000);
        CreateSecondEmitterAt(gEventParticleIdsByKind[mKind], mSecondParticlePos);
        StartShakeAndSoundId(0, 208);
        mEventFlags &= 0xfb;
        return;
    } else {
        s32 horizontalSpeed = mVelocity.x;
        u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
        if (horizontalSpeed < 0) {
            u32 prevFramePos = framePos - gEventFramePosWindowByKind[mKind];
            if (framePos >= 0x14000 && prevFramePos < 0x14000) {
                mEventFlags |= 2;
            } else if (framePos >= 0x28000 && prevFramePos < 0x28000) {
                mEventFlags |= 4;
            }
        } else if (horizontalSpeed > 0) {
            u32 prevFramePos = framePos + gEventFramePosWindowByKind[mKind];
            if (framePos <= 0x16000 && prevFramePos > 0x16000) {
                mEventFlags |= 4;
            } else if (framePos <= 0x4000 && prevFramePos > 0x4000) {
                mEventFlags |= 2;
            }
        }
    }
}

void KoopaNew::AdvanceMoveSoundEvents() {
    s32 horizontalSpeed = mVelocity.x;
    u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
    if (horizontalSpeed < 0) {
        u32 prevFramePos = framePos - gEventFramePosWindowByKind[mKind];
        if (framePos >= 0x14000 && prevFramePos < 0x14000) {
            StartSoundId(SE_EMY_HNKP_FOOT, &mPos);
        } else if (framePos >= 0x28000 && prevFramePos < 0x28000) {
            StartSoundId(SE_EMY_HNKP_FOOT, &mPos);
        }
    } else if (horizontalSpeed > 0) {
        u32 prevFramePos = framePos + gEventFramePosWindowByKind[mKind];
        if (framePos <= 0x16000 && prevFramePos > 0x16000) {
            StartSoundId(SE_EMY_HNKP_FOOT, &mPos);
        } else if (framePos <= 0x4000 && prevFramePos > 0x4000) {
            StartSoundId(SE_EMY_HNKP_FOOT, &mPos);
        }
    }
}

void KoopaNew::AdvanceStartEventsWithShake() {
    Vector emitPos;
    if (mEventFlags & 2) {
        SetVectorXyzForEmitPos(&emitPos, mFirstParticlePos.x + 0x3000, mFirstParticlePos.y - 0x8000,
                               mFirstParticlePos.z + 0xa000);
        CreateSecondEmitterAt(gEventParticleIdsByKind[mKind], mFirstParticlePos);
        StartShakeAndSoundId(0, 208);
        mEventFlags &= 0xfd;
        return;
    } else if (mEventFlags & 4) {
        SetVectorXyzForEmitPos(&emitPos, mSecondParticlePos.x + 0x3000, mSecondParticlePos.y - 0x8000,
                               mSecondParticlePos.z + 0xa000);
        CreateSecondEmitterAt(gEventParticleIdsByKind[mKind], mSecondParticlePos);
        StartShakeAndSoundId(0, 208);
        mEventFlags &= 0xfb;
        return;
    } else {
        u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
        u32 prevFramePos = framePos - gEventFramePosWindowByKind[mKind];
        if (framePos >= 0x7000 && prevFramePos < 0x7000) {
            mEventFlags |= 4;
        } else if (framePos >= 0x1800 && prevFramePos < 0x1800) {
            mEventFlags |= 2;
        }
    }
}

void KoopaNew::AdvanceStartEventsWithSound() {
    Vector emitPos;
    if (mEventFlags & 2) {
        SetVectorXyzForEmitPos(&emitPos, mFirstParticlePos.x + 0x3000, mFirstParticlePos.y - 0x8000,
                               mFirstParticlePos.z + 0xa000);
        CreateSecondEmitterAt(gEventParticleIdsByKind[mKind], mFirstParticlePos);
        StartSoundId(SE_EMY_HNKP_FOOT, &mPos);
        mEventFlags &= 0xfd;
        return;
    } else if (mEventFlags & 4) {
        SetVectorXyzForEmitPos(&emitPos, mSecondParticlePos.x + 0x3000, mSecondParticlePos.y - 0x8000,
                               mSecondParticlePos.z + 0xa000);
        CreateSecondEmitterAt(gEventParticleIdsByKind[mKind], mSecondParticlePos);
        StartSoundId(SE_EMY_HNKP_FOOT, &mPos);
        mEventFlags &= 0xfb;
        return;
    } else {
        u32 framePos = mBodyModel.mFrameIndexCounter.mFramePosition;
        u32 prevFramePos = framePos - gEventFramePosWindowByKind[mKind];
        if (framePos >= 0x1800 && prevFramePos < 0x1800) {
            mEventFlags |= 4;
        } else if (framePos >= 0x8000 && prevFramePos < 0x8000) {
            mEventFlags |= 2;
        }
    }
}

void KoopaNew::StartImpactFirstKind() {
    CreateSecondEmitterAt(14, mPos);
    StartShakeAndSoundId(3, 215);
}

void KoopaNew::StartImpactSecondKind() {
    CreateSecondEmitterAt(15, mPos);
    StartShakeAndSoundId(0, 217);
}

void KoopaNew::StartImpactThirdKind() {
    CreateSecondEmitterAt(34, mPos);
    StartShakeAndSoundId(3, 215);
}

void KoopaNew::StartHeadParticles() {
    switch (mParticleKind) {
        case 0:
            CreateSecondEmitterAt(gHeadParticleIdsByKind[mKind].mFirstParticleId, mHeadPos);
            CreateSecondEmitterAt(gHeadParticleIdsByKind[mKind].mSecondParticleId, mHeadPos);
            break;
        case 1:
        case 2:
            CreateSecondEmitterAt(19, mHeadPos);
            CreateSecondEmitterAt(20, mHeadPos);
            break;
    }
}

void KoopaNew::StartThreeParticlesAt(Vector *pos) {
    CreateSecondEmitterAt(gTripleParticleFirstIdByKind[mKind], *pos);
    CreateSecondEmitterAt(gTripleParticleSecondIdByKind[mKind], *pos);
    CreateSecondEmitterAt(gTripleParticleThirdIdByKind[mKind], *pos);
}

BOOL KoopaNew::AdvanceDefeatSecondKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        mVelocity.z = 0;
        mPos.z = -0x180000;
        StartDefeatAnimation();
        mIsHeadAngleEnabled = 0;
        mTimer = 150;
        if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
            mAccelPerCall = -0x80;
            mVelocity.x = 0x1400;
            mVelocity.y = 0x2c00;
            mVelocity.z = 0;
        } else {
            mAccelPerCall = 0x80;
            mVelocity.x = -0x1400;
            mVelocity.y = 0x2c00;
            mVelocity.z = 0;
        }
        mEndProgress = 1;
        mCurrentFuncStep = 1;
    } else if (funcStep == -1) {
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        AdvanceVelocityY();
        mVelocity.x += mAccelPerCall;
        if (mAccelPerCall < 0 && mVelocity.x <= 0) {
            mVelocity.x = 0;
        } else if (mAccelPerCall > 0 && mVelocity.x >= 0) {
            mVelocity.x = 0;
        }
        if (mVelocity.x > 0) {
            s32 edgePos;
            if (mRotation.mAngleY > 0) {
                edgePos = GetMinBoundEdgePosX();
            } else {
                edgePos = GetMaxBoundEdgePosX();
            }
            if (edgePos > mMaxBoundPosX + 0x4000) {
                mVelocity.x = 0;
            }
        }
        AdvancePositionByAngle();
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForSecondAndThirdDefeat(mTimer)) {
            StartShakeAndSoundId(6, 213);
            mTimer = 60;
            mCurrentFuncStep = 2;
        } else if (mTimer == 140) {
            StartSoundId(SE_EMY_OLKP_FALL_DOWN, &mPos);
        } else if (mTimer == 122) {
            StartSoundId(SE_EMY_OLKP_CRY_FO, &mPos);
        }
    } else if (funcStep == 2) {
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForSecondAndThirdDefeat(mTimer)) {
            SetKoopaNewCurrentFunc(this, HandlerForGroup2(HANDLER_ADVANCE_DEFEATED_INTO_PIECES), 1);
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceDefeatedIntoPieces(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mIsHeadAngleEnabled = 0;
        mDrawFunc = HandlerForGroup6(HANDLER_DRAW_PIECES);
        Vector burstPos;
        SetVectorXyzForDefeatedPieces(&burstPos, mPos.x, gViewTop[gCurrentSlot] - 0x90000, mPos.z);
        mFirstEmitterHandle = 0;
        ResetPieces(&burstPos, gDefeatPieceIndices, 8);
        mTimer = 200;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (funcStep == -1) {
        RequestEndAndAdjustEntry(1);
    } else if (funcStep == 1) {
        Vector emitterPos;
        emitterPos.x = mPos.x;
        emitterPos.y = -0x90000 - gViewTop[gCurrentSlot];
        emitterPos.z = 0x200000;
        mFirstEmitterHandle =
            KeepOrCreateSecondEmitterEntry(mFirstEmitterHandle, 2, emitterPos, NULL, NULL, NULL, GetEmitterKeeper());
        Vector piecePositions[7];
        GetEmitterParticlePositions(piecePositions, mFirstEmitterHandle, 7);
        mPieces[0].AdvanceAtPos(&piecePositions[0]);
        mPieces[1].AdvanceAtPos(&piecePositions[1]);
        mPieces[2].AdvanceAtPos(&piecePositions[2]);
        mPieces[3].AdvanceAtPos(&piecePositions[3]);
        mPieces[4].AdvanceAtPos(&piecePositions[4]);
        mPieces[5].AdvanceAtPos(&piecePositions[5]);
        mPieces[6].AdvanceAtPos(&piecePositions[6]);
        if (mTimer != 0) {
            mTimer--;
        }
        if (mTimer < 190) {
            SetDefeatProgress(2);
        }
        if (IsTimerZeroForSecondAndThirdDefeat(mTimer)) {
            mDrawFunc = 0;
            mCurrentFuncStep = -1;
        }
    }
    return TRUE;
}

BOOL KoopaNew::AdvanceDefeatThirdKind(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == 0) {
        mVelocity.x = 0;
        mVelocity.y = 0x2000;
        mVelocity.z = 0;
        mPos.z = -0x180000;
        StartDefeatAnimation();
        mIsHeadAngleEnabled = 0;
        mTimer = 180;
        if (GetNearestHorizontalSignBit(this, &mPos) != 0) {
            mAccelPerCall = -0x80;
            mVelocity.x = 0x1400;
            mVelocity.y = 0x2c00;
            mVelocity.z = 0;
        } else {
            mAccelPerCall = 0x80;
            mVelocity.x = -0x1400;
            mVelocity.y = 0x2c00;
            mVelocity.z = 0;
        }
        mEndProgress = 1;
        mCurrentFuncStep = 1;
    } else if (funcStep == -1) {
        if (FindNextObjectOfKind(PROCESS_KIND_KOOPA_JR, NULL) == NULL) {
            RequestEndAndAdjustEntry(1);
        }
    } else if (funcStep == 1) {
        AdvanceVisualsAfterMove();
        AdvanceVelocityY();
        mVelocity.x += mAccelPerCall;
        if (mAccelPerCall < 0 && mVelocity.x <= 0) {
            mVelocity.x = 0;
        } else if (mAccelPerCall > 0 && mVelocity.x >= 0) {
            mVelocity.x = 0;
        }
        if (mVelocity.x > 0) {
            s32 edgePos;
            if (mRotation.mAngleY > 0) {
                edgePos = GetMinBoundEdgePosX();
            } else {
                edgePos = GetMaxBoundEdgePosX();
            }
            if (edgePos > mMaxBoundPosX + 0x4000) {
                mVelocity.x = 0;
            }
        }
        AdvancePositionByAngle();
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForSecondAndThirdDefeat(mTimer)) {
            StartShakeAndSoundId(9, 215);
            mTimer = 60;
            mCurrentFuncStep = 2;
        } else if (mTimer == 170) {
            StartSoundId(SE_EMY_OLKP_FALL_DOWN, &mPos);
        } else if (mTimer == 146) {
            StartSoundId(SE_EMY_OLKP_CRY_FO, &mPos);
        }
    } else if (funcStep == 2) {
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForSecondAndThirdDefeat(mTimer)) {
            Vector emitterPos;
            emitterPos.x = gViewLeft[gCurrentSlot] + 0x80000;
            emitterPos.y = -0x1a0000;
            emitterPos.z = 0x101000;
            CreateSecondEmitterAt(7, emitterPos);
            CreateSecondEmitterAt(8, emitterPos);
            CreateSecondEmitterAt(9, emitterPos);
            CreateSecondEmitterAt(10, emitterPos);
            CreateSecondEmitterAt(11, emitterPos);
            mEndProgress = 2;
            mTimer = 60;
            mCurrentFuncStep = 3;
        }
    } else if (funcStep == 3) {
        if (mTimer != 0) {
            mTimer--;
        }
        if (IsTimerZeroForSecondAndThirdDefeat(mTimer)) {
            mCurrentFuncStep = -1;
        }
    }
    return TRUE;
}

s32 KoopaNew::TryInitOnCreate() {
    SetupKindFuncs();
    HeapSizeByKind heapSizes = gKoopaNewHeapSizeByKind;
    if (TryCreateFittedHeap(heapSizes.mHeapSizeByKind[mKind], gProcessHeap) == 0) {
        return 0;
    }
    SetFacingFromSide();
    mScale.x = 0x1200;
    mScale.y = 0x1200;
    mScale.z = 0x1200;
    InitTileContact();
    (this->*mSetBodyBoxFunc)();
    mMainCollider.AddToColliderList();
    (this->*mSetHeadBoxFunc)();
    mHeadCollider.AddToColliderList();
    mVelocity.x = 0;
    mVelocity.y = 0;
    mVelocity.z = 0;
    mVerticalAcceleration = -0x300;
    mTargetVelocity.x = 0x4000;
    mTargetVelocity.y = -0x8000;
    mTargetVelocity.z = 0;
    mPulseTimer = -1;
    mIsFlashing = 0;
    mIsEdgeZoomRequested = 0;
    mDamageLevelsRemaining = 3;
    mContactTimer = 0;
    mSlotObject = NULL;
    mEventFlags = 0;
    mFlashTimer = 0;
    if (mKind == 2) {
        mHealth = 30;
    } else {
        mHealth = 9;
    }
    RefreshBounds();
    s32 scaleValue = gBodyScaleByIndex[mScaleIndex];
    mScale.x = scaleValue;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
    mIsFlagLatched = 0;
    mEndProgress = 0;
    InitTimersAndStartFirstFunc();
    SetAttackRaised(0);
    SetDefeatProgress(0);
    mBodyModel.SetRenderObjectCallback(RotateJointByHeadAngle, NULL, 6, 2);
    mBodyModel.mRenderObject.mPtrUser = this;
    mPendingReactions = 1;
    mIsExecuteHoldSkipped = 1;
    return 1;
}

void KoopaNew::AdvanceAllTimers() {
    if (mJumpTimer <= 0) {
        return;
    }
    if (mAttackTimer <= 0) {
        return;
    }
    if (mThrowTimer <= 0) {
        return;
    }
    mAttackTimer--;
    mJumpTimer--;
    mThrowTimer--;
}

void KoopaNew::ResetJumpTimerAndAdvanceAttackTimer() {
    mJumpTimer = 16;
    if (mAttackTimer > 0) {
        mAttackTimer--;
    }
}

BOOL KoopaNew::TryStartBarrage() {
    if (IsAttackRaised() == 0) {
        return FALSE;
    }
    SetKoopaNewCurrentFunc(this, &KoopaNew::AdvanceBarrage, 1);
    mTryInterruptFunc = &KoopaNew::NopTryInterrupt;
    return TRUE;
}

const HeadParticleIdPair gHeadParticleIdsByKind[3] = {{3, 4}, {6, 7}, {0x11, 0x12}};
const ChoiceMaskTable gAttackChoiceMasks = {{1, 3}};
inline KoopaNewVectorFn KoopaNew::HandlerForGroup10(s32 use) {
    return use == HANDLER_CREATE_THREE_OBJECTS_AT_POS ? &KoopaNew::CreateThreeObjectsAtPos
                                                      : &KoopaNew::CreateBarrageObjectAtPos;
}
inline KoopaNewBoolNoArgFn KoopaNew::NopTryInterruptFunc() {
    return &KoopaNew::NopTryInterrupt;
}
const ParamByDirectionTable gMoveParamByDirection = {{8, 0x10008}};
static inline KoopaNewCurrentFn GetAdvanceUntilFlagFuncPtr() {
    return &KoopaNew::AdvanceUntilFlag;
}
const u32 gEventFramePosWindowByKind[3] = {0x800, 0x1800, 0x800};
const ValuesByKind gMoveAnimationByKind = {{1, 1, 1}};
void KoopaNew::SetupKindFuncs() {
    if (mKindNumber == PROCESS_KIND_KOOPA_NEW_FIRST) {
        KoopaNewVectorFn createObjectFunc;
        KoopaNewVoidNoArgFn headBoxFunc;
        KoopaNewVoidNoArgFn secondBodyBoxFunc;
        KoopaNewVoidNoArgFn thirdBodyBoxFunc;
        KoopaNewVoidNoArgFn fourthBodyBoxFunc;
        KoopaNewVoidNoArgFn startMoveEventsFunc;
        KoopaNewVoidNoArgFn impactFunc;
        mKind = 0;
        mScaleIndex = 0;
        mDrawFunc = DrawFirstKindFunc();
        mTimerFunc = AdvanceAttackAndJumpTimersFunc();
        mTryActionFunc = HandlerForGroup8(HANDLER_TRY_START_ACTION_FIRST_KIND);
        GetCreateObjectAtPosFirstKindFunc(&createObjectFunc);
        mParticleKind = 0;
        mCreateObjectFunc = createObjectFunc;
        mTryInterruptFunc = &KoopaNew::NopTryInterrupt;
        mEdgeReachedFunc = HandlerForGroup3(HANDLER_EDGE_REACHED_FIRST_KIND);
        mContactFunc = DamageSlotObjectIfVulnerableFunc();
        GetSetFourthBodyBoxSmallFirstKindFunc(&fourthBodyBoxFunc);
        GetSetThirdBodyBoxSmallFirstKindFunc(&thirdBodyBoxFunc);
        GetSetSecondBodyBoxSmallFirstKindFunc(&secondBodyBoxFunc);
        GetSetHeadBoxSmallFirstKindFunc(&headBoxFunc);
        mSetBodyBoxFunc = HandlerForGroup9(HANDLER_SET_BODY_BOX_SMALL);
        mSetHeadBoxFunc = headBoxFunc;
        mSetSecondBodyBoxFunc = secondBodyBoxFunc;
        mSetThirdBodyBoxFunc = thirdBodyBoxFunc;
        mSetFourthBodyBoxFunc = fourthBodyBoxFunc;
        GetStartImpactFirstKindFunc(&impactFunc);
        GetAdvanceStartEventsWithShakeFirstKindFunc(&startMoveEventsFunc);
        mMoveEventsFunc = &KoopaNew::AdvanceMoveEventsWithShake;
        mStartMoveEventsFunc = startMoveEventsFunc;
        mImpactFunc = impactFunc;
    } else if (mKindNumber == PROCESS_KIND_KOOPA_NEW_SECOND) {
        KoopaNewVectorFn createObjectFunc;
        KoopaNewVoidNoArgFn headBoxFunc;
        KoopaNewVoidNoArgFn secondBodyBoxFunc;
        KoopaNewVoidNoArgFn thirdBodyBoxFunc;
        KoopaNewVoidNoArgFn fourthBodyBoxFunc;
        KoopaNewVoidNoArgFn startMoveEventsFunc;
        KoopaNewVoidNoArgFn impactFunc;
        mKind = 1;
        mScaleIndex = 0;
        mDrawFunc = HandlerForGroup6(HANDLER_DRAW_SECOND_KIND);
        mTimerFunc = HandlerForGroup6(HANDLER_ADVANCE_ALL_TIMERS);
        mTryActionFunc = HandlerForGroup8(HANDLER_TRY_START_ACTION_SECOND_KIND);
        GetCreateObjectAtPosSecondKindFunc(&createObjectFunc);
        mParticleKind = 0;
        mCreateObjectFunc = createObjectFunc;
        mTryInterruptFunc = NopTryInterruptFunc();
        mEdgeReachedFunc = HandlerForGroup3(HANDLER_EDGE_REACHED_SECOND_KIND);
        mContactFunc = &KoopaNew::DamageSlotObjectIfVulnerable;
        GetSetFourthBodyBoxSmallSecondKindFunc(&fourthBodyBoxFunc);
        GetSetThirdBodyBoxSmallSecondKindFunc(&thirdBodyBoxFunc);
        GetSetSecondBodyBoxSmallSecondKindFunc(&secondBodyBoxFunc);
        GetSetHeadBoxSmallSecondKindFunc(&headBoxFunc);
        mSetBodyBoxFunc = &KoopaNew::SetBodyBoxSmall;
        mSetHeadBoxFunc = headBoxFunc;
        mSetSecondBodyBoxFunc = secondBodyBoxFunc;
        mSetThirdBodyBoxFunc = thirdBodyBoxFunc;
        mSetFourthBodyBoxFunc = fourthBodyBoxFunc;
        GetStartImpactSecondKindFunc(&impactFunc);
        GetAdvanceStartEventsWithSoundFunc(&startMoveEventsFunc);
        mMoveEventsFunc = AdvanceMoveSoundEventsFunc();
        mStartMoveEventsFunc = startMoveEventsFunc;
        mImpactFunc = impactFunc;
    } else if (mKindNumber == PROCESS_KIND_KOOPA_NEW_THIRD) {
        KoopaNewVectorFn createObjectFunc;
        KoopaNewVoidNoArgFn headBoxFunc;
        KoopaNewVoidNoArgFn secondBodyBoxFunc;
        KoopaNewVoidNoArgFn thirdBodyBoxFunc;
        KoopaNewVoidNoArgFn fourthBodyBoxFunc;
        KoopaNewVoidNoArgFn startMoveEventsFunc;
        KoopaNewVoidNoArgFn impactFunc;
        mKind = 2;
        mScaleIndex = 1;
        mDrawFunc = HandlerForGroup7(HANDLER_DRAW_THIRD_KIND);
        mTimerFunc = HandlerForGroup7(HANDLER_RESET_JUMP_TIMER_AND_ADVANCE_ATTACK_TIMER);
        mTryActionFunc = HandlerForGroup5(HANDLER_TRY_START_ACTION_THIRD_KIND);
        GetCreateObjectAtPosWithFlagsFunc(&createObjectFunc);
        mParticleKind = 1;
        mCreateObjectFunc = createObjectFunc;
        mTryInterruptFunc = &KoopaNew::TryStartBarrage;
        mEdgeReachedFunc = HandlerForGroup3(HANDLER_EDGE_REACHED_THIRD_KIND);
        mContactFunc = DamageAndKnockBackSlotObjectFunc();
        GetSetFourthBodyBoxLargeFunc(&fourthBodyBoxFunc);
        GetSetThirdBodyBoxLargeFunc(&thirdBodyBoxFunc);
        GetSetSecondBodyBoxLargeFunc(&secondBodyBoxFunc);
        GetSetHeadBoxLargeFunc(&headBoxFunc);
        mSetBodyBoxFunc = HandlerForGroup9(HANDLER_SET_BODY_BOX_LARGE);
        mSetHeadBoxFunc = headBoxFunc;
        mSetSecondBodyBoxFunc = secondBodyBoxFunc;
        mSetThirdBodyBoxFunc = thirdBodyBoxFunc;
        mSetFourthBodyBoxFunc = fourthBodyBoxFunc;
        GetStartImpactThirdKindFunc(&impactFunc);
        GetAdvanceStartEventsWithShakeThirdKindFunc(&startMoveEventsFunc);
        mMoveEventsFunc = HandlerForGroup9(HANDLER_ADVANCE_MOVE_EVENTS_WITH_SHAKE);
        mStartMoveEventsFunc = startMoveEventsFunc;
        mImpactFunc = impactFunc;
    }
}

inline void KoopaNew::GetAdvanceStartEventsWithShakeThirdKindFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::AdvanceStartEventsWithShake;
}
inline void KoopaNew::GetSetHeadBoxLargeFunc(KoopaNewVoidNoArgFn *out) {
    *out = &KoopaNew::SetHeadBoxLarge;
}
void KoopaNew::SetFacingFromSide() {
    mFacing = GetNearestHorizontalSignBit(this, &mPos);
    mRotation.mAngleY = gFacingAngleByDirection[mFacing];
}

void KoopaNew::InitTileContact() {
    mTileContact.SetBoundsFromObject(this, &gKoopaNewTopBounds, &gKoopaNewUndersideBounds, &gKoopaNewSideBounds, NULL);
}

void KoopaNew::InitTimersAndStartFirstFunc() {
    mMoveDirection = 0;
    if (mKind == 2) {
        mAttackTimer = 24;
    } else {
        mAttackTimer = 1;
    }
    mJumpTimer = 2;
    mThrowTimer = 4;
    if (mKind == 2) {
        SetKoopaNewCurrentFunc(this, HandlerForGroup1(HANDLER_ADVANCE_INTRO_THIRD_KIND), 1);
        return;
    }
    u32 paramFlags = mCreationParam & 0xf;
    if (paramFlags != 0) {
        ToggleDirectionAndStartMoveToEdge();
        return;
    }
    SetKoopaNewCurrentFunc(this, GetAdvanceUntilFlagFuncPtr(), 1);
}

void KoopaNew::RefreshBounds() {
    switch (mKind) {
        case 0:
        case 1:
            mMinBoundPosX = (mPos.x & 0xf00000) + 0x40000;
            mMaxBoundPosX = mMinBoundPosX + 0x84000;
            mMinBoundPosX = mMinBoundPosX - 0x4000;
            mMaxBoundPosX = mMaxBoundPosX - 0x4000;
            break;
        case 2:
            mMinBoundPosX = (mPos.x & 0xf00000) + 0x40000;
            mMaxBoundPosX = mMinBoundPosX + 0x84000;
            mMinBoundPosX = mMinBoundPosX - 0xa0000;
            mMaxBoundPosX = mMaxBoundPosX - 0x90000;
            break;
    }
}

void KoopaNew::SetBodyBoxSmall() {
    mMainCollider.SetupCollider(this, &gBodyBoxSmall, 0);
    if (mRotation.mAngleY < 0) {
        return;
    }
    mMainCollider.mParams.mOffsetX = 0x8000 - gBodyBoxSmall.mOffsetX;
    mMainCollider.mParams.mOffsetY = gBodyBoxSmall.mOffsetY;
    mMainCollider.mParams.mHalfWidth = gBodyBoxSmall.mHalfWidth;
    mMainCollider.mParams.mHalfHeight = gBodyBoxSmall.mHalfHeight;
}

void KoopaNew::SetBodyBoxLarge() {
    mMainCollider.SetupCollider(this, &gBodyBoxLarge, 0);
    if (mRotation.mAngleY < 0) {
        return;
    }
    mMainCollider.mParams.mOffsetX = 0x8000 - gBodyBoxLarge.mOffsetX;
    mMainCollider.mParams.mOffsetY = gBodyBoxLarge.mOffsetY;
    mMainCollider.mParams.mHalfWidth = gBodyBoxLarge.mHalfWidth;
    mMainCollider.mParams.mHalfHeight = gBodyBoxLarge.mHalfHeight;
}

void KoopaNew::SetHeadBoxSmall() {
    mHeadCollider.SetupCollider(this, &gHeadBoxSmall, 0);
    PlaneVector headOffset(mHeadPos.x - mPos.x, mHeadPos.y - mPos.y);
    if (mRotation.mAngleY < 0) {
        headOffset.mX += gHeadBoxSmall.mOffsetX;
        headOffset.mY += gHeadBoxSmall.mOffsetY;
    } else {
        headOffset.mX -= gHeadBoxSmall.mOffsetX;
        headOffset.mY += gHeadBoxSmall.mOffsetY;
    }
    mHeadCollider.mParams.mOffsetX = headOffset.mX;
    mHeadCollider.mParams.mOffsetY = headOffset.mY;
    mHeadCollider.mParams.mHalfWidth = gHeadBoxSmall.mHalfWidth;
    mHeadCollider.mParams.mHalfHeight = gHeadBoxSmall.mHalfHeight;
}

void KoopaNew::SetHeadBoxLarge() {
    mHeadCollider.SetupCollider(this, &gHeadBoxLarge, 0);
    PlaneVector headOffset(mHeadPos.x - mPos.x, mHeadPos.y - mPos.y);
    if (mRotation.mAngleY < 0) {
        headOffset.mX += gHeadBoxLarge.mOffsetX;
        headOffset.mY += gHeadBoxLarge.mOffsetY;
    } else {
        headOffset.mX -= gHeadBoxLarge.mOffsetX;
        headOffset.mY += gHeadBoxLarge.mOffsetY;
    }
    mHeadCollider.mParams.mOffsetX = headOffset.mX;
    mHeadCollider.mParams.mOffsetY = headOffset.mY;
    mHeadCollider.mParams.mHalfWidth = 0x16000;
    mHeadCollider.mParams.mHalfHeight = 0xd000;
}

void KoopaNew::SetSecondBodyBoxSmall() {
    mMainCollider.SetupCollider(this, &gHeadBoxLarge, 0);
    mMainCollider.mParams.mOffsetX = 0;
    mMainCollider.mParams.mOffsetY = 0x14000;
    mMainCollider.mParams.mHalfWidth = 0x14000;
    mMainCollider.mParams.mHalfHeight = 0x14000;
}

void KoopaNew::SetSecondBodyBoxLarge() {
    mMainCollider.SetupCollider(this, &gHeadBoxLarge, 0);
    mMainCollider.mParams.mOffsetX = 0;
    mMainCollider.mParams.mOffsetY = 0x1b000;
    mMainCollider.mParams.mHalfWidth = 0x16000;
    mMainCollider.mParams.mHalfHeight = 0x1b000;
}

void KoopaNew::SetThirdBodyBoxSmall() {
    mMainCollider.SetupCollider(this, &gBodyBoxSmall, 0);
    mMainCollider.mParams.mOffsetX = 0xd000 - gBodyBoxSmall.mOffsetX;
    mMainCollider.mParams.mOffsetY = gBodyBoxSmall.mOffsetY;
    mMainCollider.mParams.mHalfWidth = gBodyBoxSmall.mHalfWidth + 0x5000;
    mMainCollider.mParams.mHalfHeight = gBodyBoxSmall.mHalfHeight;
}

void KoopaNew::SetThirdBodyBoxLarge() {
    mMainCollider.SetupCollider(this, &gBodyBoxSmall, 0);
    mMainCollider.mParams.mOffsetX = 0x12000 - gBodyBoxLarge.mOffsetX;
    mMainCollider.mParams.mOffsetY = gBodyBoxLarge.mOffsetY;
    mMainCollider.mParams.mHalfWidth = gBodyBoxLarge.mHalfWidth + 0x9000;
    mMainCollider.mParams.mHalfHeight = gBodyBoxLarge.mHalfHeight;
}

void KoopaNew::SetFourthBodyBoxSmall() {
    mMainCollider.SetupCollider(this, &gBodyBoxSmall, 0);
    Vector offsetPos(mHeadPos.x - mPos.x, mHeadPos.y - mPos.y, 0);
    s32 offsetHorizontal = offsetPos.x;
    s32 offsetVertical = offsetPos.y;
    mMainCollider.mParams.mOffsetX = offsetHorizontal + 0x12000;
    mMainCollider.mParams.mOffsetY = offsetVertical - 0x12000;
    mMainCollider.mParams.mHalfWidth = 0xe000;
    mMainCollider.mParams.mHalfHeight = 0x1c000;
}

void KoopaNew::SetFourthBodyBoxLarge() {
    mMainCollider.SetupCollider(this, &gBodyBoxSmall, 0);
    Vector offsetPos(mHeadPos.x - mPos.x, mHeadPos.y - mPos.y, 0);
    s32 offsetHorizontal = offsetPos.x;
    s32 offsetVertical = offsetPos.y;
    mMainCollider.mParams.mOffsetX = offsetHorizontal + 0x12000;
    mMainCollider.mParams.mOffsetY = offsetVertical - 0x1a000;
    mMainCollider.mParams.mHalfWidth = 0x14000;
    mMainCollider.mParams.mHalfHeight = 0x22000;
}

void KoopaNew::UpdateHeadPos() {
    MtxFx43 jointMatrix;
    mBodyModel.TryGetNodeMatrix(15, &jointMatrix);
    Vec3 originVec = {0, 0, 0};
    MTX_MultVec43(&originVec, &jointMatrix, &mHeadPos);
}

void KoopaNew::UpdateThrowPos() {
    MtxFx43 jointMatrix;
    mBodyModel.TryGetNodeMatrix(10, &jointMatrix);
    Vec3 originVec = {0, 0, 0};
    MTX_MultVec43(&originVec, &jointMatrix, &mThrowPos);
}

void KoopaNew::UpdateFirstParticlePos() {
    MtxFx43 jointMatrix;
    mBodyModel.TryGetNodeMatrix(3, &jointMatrix);
    Vec3 originVec = {0, 0, 0};
    MTX_MultVec43(&originVec, &jointMatrix, &mFirstParticlePos);
}

void KoopaNew::UpdateSecondParticlePos() {
    MtxFx43 jointMatrix;
    mBodyModel.TryGetNodeMatrix(6, &jointMatrix);
    Vec3 originVec = {0, 0, 0};
    MTX_MultVec43(&originVec, &jointMatrix, &mSecondParticlePos);
}

void KoopaNew::UpdateHeadAngleTowardSlotObject() {
    SlotPlayer *slotObject = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    Vector slotPos = GetSlotPlayerNodePosRaised(slotObject);
    Vec3 *jointPtr = &slotObject->mCharacterModel.mNodeMatrices[4].mRows[3];
    Vector jointPos(*jointPtr);
    s16 angleToSlot = ComputeAngleFromComponents(slotPos.x - mHeadPos.x, -(slotPos.y - mHeadPos.y));
    s16 targetAngle;
    if (mRotation.mAngleY < 0) {
        targetAngle = angleToSlot + 0x4200;
    } else {
        targetAngle = 0x4200 - angleToSlot;
    }
    ApproachTargetAngle(&mHeadAngle, targetAngle, 0x400);
    if (mHeadAngle < -0x2000) {
        mHeadAngle = -0x2000;
    } else if (mHeadAngle > 0x2000) {
        mHeadAngle = 0x2000;
    }
}

BOOL KoopaNew::ObjectEaseHeadAngleToZero() {
    return ApproachTargetAngle(&mHeadAngle, 0, 0x400);
}

BOOL KoopaNew::ThrowEaseHeadAngleToZero() {
    return ApproachTargetAngle(&mHeadAngle, 0, 0x400);
}

BOOL KoopaNew::EaseHeadAngleToZero() {
    return ApproachTargetAngle(&mHeadAngle, 0, 0x400);
}

void KoopaNew::EaseHeadAngleByHeight() {
    SlotPlayer *slotObject = ((SlotPlayer *) coop_near_player());  // PORT: coop, was GetObjectBySlot(0)
    Vector slotPos = GetSlotPlayerNodePosRaised(slotObject);
    Vec3 *jointPtr = &slotObject->mCharacterModel.mNodeMatrices[4].mRows[3];
    Vector jointPos(*jointPtr);
    if (slotPos.y - 0x10000 >= mHeadPos.y) {
        ApproachTargetAngle(&mHeadAngle, -0x2000, 0x400);
    } else {
        ApproachTargetAngle(&mHeadAngle, 0, 0x400);
    }
}

BOOL KoopaNew::EaseHeadAngleToSlightTilt() {
    return ApproachTargetAngle(&mHeadAngle, -0x800, 0x400);
}

BOOL KoopaNew::AdvanceNormalState() {
    if (mFlashTimer != 0) {
        mFlashTimer--;
        mFlashTimer &= 3;
        if (mFlashTimer == 0) {
            mIsFlashing ^= 1;
        }
    }
    if (mContactTimer != 0) {
        mContactTimer--;
    }
    if (mEndProgress == 0) {
        (this->*mSetHeadBoxFunc)();
        mHeadCollider.AddToColliderList();
    }
    if (mIsEdgeZoomRequested != 0) {
        RequestEdgeZoom(mPos.x);
    }
    KoopaNewCurrentFn listedFuncs = HandlerForGroup1(HANDLER_ADVANCE_UNTIL_FLAG);
    if (!func_ov013_02137a14_inline_fn(&mCurrentFunc, &listedFuncs) && mEndProgress != 2) {
        Vector focusPos;
        focusPos.SetComponents(mHeadPos.x, mHeadPos.y - 0x8000, mHeadPos.z);
        {
            Vector focusPosCopy = focusPos;
            SetAimPosFromVector(&focusPosCopy);
        }
        SetAimRequested(1);
    }
    LatchFlagAndAdvanceCurrentFunc(0);
    if (mPulseTimer >= 0) {
        mPulseTimer--;
        UpdatePulseScale();
    }
    return TRUE;
}

s32 KoopaNew::DrawObject() {
    if (mDrawFunc == NULL) {
        return 1;
    }
    (this->*mDrawFunc)();
    return 1;
}

void KoopaNew::DrawFirstKind() {
    Vector ownPos = mPos;
    Rotation ownRotation = mRotation;
    WriteTranslationMatrix(&gScratchMatrix, ownPos.x, ownPos.y, ownPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, ownRotation.mAngleX, ownRotation.mAngleY, ownRotation.mAngleZ);
    mBodyModel.mDrawMatrix = gScratchMatrix;
    if (mIsFlashing != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModel.mModelResource, 1);
        ModelRenderAnimationBlend *modelPtr = &mBodyModel;
        modelPtr->DrawWithScale(&mScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModel.mModelResource, 0);
    } else {
        ModelRenderAnimationBlend *modelPtr = &mBodyModel;
        modelPtr->DrawWithScale(&mScale);
    }
    UpdateHeadPos();
    if (mEventFlags & 2) {
        UpdateFirstParticlePos();
    }
    if (mEventFlags & 4) {
        UpdateSecondParticlePos();
    }
}

void KoopaNew::DrawSecondModel() {
    Vector ownPos = mPos;
    Rotation ownRotation = mRotation;
    WriteTranslationMatrix(&gScratchMatrix, ownPos.x, ownPos.y, ownPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, ownRotation.mAngleX, ownRotation.mAngleY, ownRotation.mAngleZ);
    mSecondModel.mDrawMatrix = gScratchMatrix;
    ModelRenderAnimation *secondModelPtr = &mSecondModel;
    secondModelPtr->DrawWithScale(&mScale);
}

void KoopaNew::DrawSecondKind() {
    Vector ownPos = mPos;
    Rotation ownRotation = mRotation;
    WriteTranslationMatrix(&gScratchMatrix, ownPos.x, ownPos.y, ownPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, ownRotation.mAngleX, ownRotation.mAngleY, ownRotation.mAngleZ);
    mBodyModel.mDrawMatrix = gScratchMatrix;
    if (mIsFlashing != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModel.mModelResource, 1);
        ModelRenderAnimationBlend *modelPtr = &mBodyModel;
        modelPtr->DrawWithScale(&mScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModel.mModelResource, 0);
    } else {
        ModelRenderAnimationBlend *modelPtr = &mBodyModel;
        modelPtr->DrawWithScale(&mScale);
    }
    UpdateHeadPos();
    if (mEventFlags & 1) {
        UpdateThrowPos();
    }
    if (mEventFlags & 2) {
        UpdateFirstParticlePos();
    }
    if (mEventFlags & 4) {
        UpdateSecondParticlePos();
    }
}

void KoopaNew::DrawThirdKind() {
    Vector ownPos = mPos;
    Rotation ownRotation = mRotation;
    WriteTranslationMatrix(&gScratchMatrix, ownPos.x, ownPos.y, ownPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, ownRotation.mAngleX, ownRotation.mAngleY, ownRotation.mAngleZ);
    mBodyModel.mDrawMatrix = gScratchMatrix;
    if (mIsFlashing != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModel.mModelResource, 1);
        ModelRenderAnimationBlend *modelPtr = &mBodyModel;
        modelPtr->DrawWithScale(&mScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mBodyModel.mModelResource, 0);
    } else {
        ModelRenderAnimationBlend *modelPtr = &mBodyModel;
        modelPtr->DrawWithScale(&mScale);
    }
    UpdateHeadPos();
    if (mEventFlags & 2) {
        UpdateFirstParticlePos();
    }
    if (mEventFlags & 4) {
        UpdateSecondParticlePos();
    }
}

void KoopaNew::ResetPieces(Vector *pos, const s8 *pieceIndices, s32 pieceCount) {
    s32 i;
    for (i = 0; i < 8; i++) {
        if (i >= pieceCount) {
            mPieces[i].ResetAtPos(pos, -1);
        } else {
            mPieces[i].ResetAtPos(pos, pieceIndices[i]);
        }
    }
}

void KoopaNew::DrawPieces() {
    s32 i;
    for (i = 0; i < 8; i++) {
        mPieces[i].Draw(mPieceModels);
    }
}

void RotateJointByHeadAngle(NNSG3dRS *callbackInfo) {
    s32 jointIndex;
    s32 headAngle;
    NNSG3dJntAnmResult *renderData = callbackInfo->mJntAnmResult;
    NNSG3dRenderObj *userData = callbackInfo->mRenderObj;
    MtxFx43 jointMatrix;
    MtxFx43 rotationMatrix;
    if ((callbackInfo->mFlag & 0x10) != 0) {
        jointIndex = callbackInfo->mCurrentNodeDesc;
    } else {
        jointIndex = -1;
    }
    KoopaNew *boss = (KoopaNew *) userData->mPtrUser;
    if (boss->mIsHeadAngleEnabled == 0) {
        return;
    }
    if (jointIndex != 14) {
        return;
    }
    headAngle = (u16) boss->mHeadAngle;
    renderData->mFlag &= ~2;
    MTX_Copy33To43_(&renderData->mRot, &jointMatrix);
    s16 sine = FX_SinCosTable_[1];
    s16 cosine = FX_SinCosTable_[0];
    MTX_RotX43_(&rotationMatrix, cosine, sine);
    MTX_Concat43(&jointMatrix, &rotationMatrix, &jointMatrix);
    MTX_RotY43_(&rotationMatrix, cosine, sine);
    MTX_Concat43(&jointMatrix, &rotationMatrix, &jointMatrix);
    s32 tableIndex = (headAngle >> 4) * 2;
    MTX_RotZ43_(&rotationMatrix, FX_SinCosTable_[tableIndex], FX_SinCosTable_[tableIndex + 1]);
    MTX_Concat43(&jointMatrix, &rotationMatrix, &jointMatrix);
    CopyMatrix(jointMatrix.mAxes.mElements, renderData->mRot.mElements);
}

void KoopaNew::StartPauseAnimation() {
    u16 indicesByKind[3] = {0, 0, 0};
    mBodyModel.StartAnimationBlend(indicesByKind[mKind], 10, 0, 0x800, 0);
}

void KoopaNew::StartRotateThenMoveToEdgeAnimation() {
    u16 indicesByKind[3] = {gRotateBackAnimationByKind[0], gRotateBackAnimationByKind[1],
                            gRotateBackAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 4, 0, 0x800, 0);
}

void KoopaNew::StartMoveAnimation() {
    ValuesByKind indicesByKind = gMoveAnimationByKind;
    ValuesByKind paramsByKind = gMoveAnimationSpeedByKind;
    s32 kind = mKind;
    mBodyModel.StartAnimationBlend(indicesByKind.mUnk_00[kind], 10, 0, paramsByKind.mUnk_00[kind], 0);
}

void KoopaNew::StartMoveAnimationReversed() {
    u16 indicesByKind[3] = {gMoveAnimationReversedByKind[0], gMoveAnimationReversedByKind[1],
                            gMoveAnimationReversedByKind[2]};
    u16 paramsByKind[3] = {gMoveAnimationReversedSpeedByKind[0], gMoveAnimationReversedSpeedByKind[1],
                           gMoveAnimationReversedSpeedByKind[2]};
    s32 kind = mKind;
    u32 frameCount = mBodyModel.mFrameIndexCounter.GetFrameCount();
    mBodyModel.StartAnimationBlend(indicesByKind[kind], 10, 0, -paramsByKind[kind], (frameCount - 1));
}

void KoopaNew::StartCreateObjectNearHeadAnimation() {
    u16 indicesByKind[3] = {gObjectNearHeadAnimationByKind[0], gObjectNearHeadAnimationByKind[1],
                            gObjectNearHeadAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0x40000000, 0x800, 0);
}

void KoopaNew::StartThrowsAnimation() {
    if (mKind != 1) {
        return;
    }
    mBodyModel.StartAnimationBlend(0x10, 10, 0x40000000, 0xc00, 0);
}

void KoopaNew::StartObjectThenImpactAnimation() {
    u16 indicesByKind[3] = {gObjectThenImpactAnimationByKind[0], gObjectThenImpactAnimationByKind[1],
                            gObjectThenImpactAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0x40000000, 0x800, 0);
}

void KoopaNew::StartRotateAndAccelerateAnimation() {
    u16 indicesByKind[3] = {gRotateAndAccelerateAnimationByKind[0], gRotateAndAccelerateAnimationByKind[1],
                            gRotateAndAccelerateAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 4, 0x40000000, 0x800, 0);
}

void KoopaNew::StartAccelerateToBoundAnimation() {
    u16 indicesByKind[3] = {gAccelerateToBoundAnimationByKind[0], gAccelerateToBoundAnimationByKind[1],
                            gAccelerateToBoundAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 4, 0, 0x800, 0);
}

void KoopaNew::StartReduceSpeedAnimation() {
    u16 indicesByKind[3] = {gReduceSpeedAnimationByKind[0], gReduceSpeedAnimationByKind[1],
                            gReduceSpeedAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 4, 0x40000000, 0x800, 0);
}

void KoopaNew::StartJumpAnimation() {
    u16 indicesByKind[3] = {gJumpAnimationByKind[0], gJumpAnimationByKind[1], gJumpAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0x40000000, 0x800, 0);
}

void KoopaNew::StartLandingAnimation() {
    u16 indicesByKind[3] = {gLandingAnimationByKind[0], gLandingAnimationByKind[1], gLandingAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 4, 0x40000000, 0x800, 0);
}

void KoopaNew::StartDefeatOnFlagAnimation() {
    u16 indicesByKind[3] = {gDefeatOnFlagAnimationByKind[0], gDefeatOnFlagAnimationByKind[1],
                            gDefeatOnFlagAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0, 0x800, 0);
}

void KoopaNew::StartDefeatAnimation() {
    u16 indicesByKind[3] = {gDefeatAnimationByKind[0], gDefeatAnimationByKind[1], gDefeatAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 4, 0, 0x800, 0);
}

void KoopaNew::StartJumpCyclesAnimation() {
    if (mKind != 0) {
        return;
    }
    mBodyModel.StartAnimationBlend(12, 4, 0, 0x800, 0);
}

void KoopaNew::StartFinishAnimation() {
    u16 indicesByKind[3] = {gFinishAnimationByKind[0], gFinishAnimationByKind[1], gFinishAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0x40000000, 0x800, 0);
}

void KoopaNew::StartIntroAnimation() {
    u16 indicesByKind[3] = {gIntroAnimationByKind[0], gIntroAnimationByKind[1], gIntroAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 0, 0x40000000, 0x800, 0);
}

void KoopaNew::StartRecoilAnimation() {
    u16 indicesByKind[3] = {gRecoilAnimationByKind[0], gRecoilAnimationByKind[1], gRecoilAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0x40000000, 0x800, 0);
}

void KoopaNew::StartFallAnimation() {
    u16 indicesByKind[3] = {gFallAnimationByKind[0], gFallAnimationByKind[1], gFallAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 0, 0x40000000, 0x800, 0x22);
}

void KoopaNew::StartCarryAnimation() {
    u16 indicesByKind[3] = {gCarryAnimationByKind[0], gCarryAnimationByKind[1], gCarryAnimationByKind[2]};
    mBodyModel.StartAnimationBlend(*(u16 *) ((s32) (indicesByKind + mKind)), 10, 0x40000000, 0x1000, 0);
}

s32 KoopaNew::GetMinBoundEdgePosX() {
    BoundEdgeOffsetTable edgeOffsets = gMinBoundEdgeOffsets;
    s32 isFlipped = mRotation.mAngleY < 0;
    return mPos.x + edgeOffsets.mOffsets[mScaleIndex][isFlipped];
}

s32 KoopaNew::GetMaxBoundEdgePosX() {
    BoundEdgeOffsetTable edgeOffsets = gMaxBoundEdgeOffsets;
    s32 isFlipped = mRotation.mAngleY < 0;
    return mPos.x + edgeOffsets.mOffsets[mScaleIndex][isFlipped];
}

void KoopaNew::GetEmitterParticlePositions(Vector *positions, u32 handle, u32 maxCount) {
    ParticleInstance *node;
    u32 count;
    ParticleEmitter *record = GetEmitterByHandleUnchecked(handle);
    if (record == NULL) {
        return;
    }
    node = record->mParticles.mFront;
    count = 0;
    if (node == NULL) {
        return;
    }
    do {
        s32 firstHorizontal = node->mOffset.x;
        s32 secondHorizontal = node->mEmitterPosition.x;
        s32 firstVertical = node->mOffset.y;
        s32 secondVertical = node->mEmitterPosition.y;
        s32 firstDepth = node->mOffset.z;
        s32 secondDepth = node->mEmitterPosition.z;
        positions->x = firstHorizontal + secondHorizontal;
        positions->y = firstVertical + secondVertical;
        positions->z = firstDepth + secondDepth;
        count++;
        node = node->mNext;
        positions++;
        if (count >= maxCount) {
            return;
        }
    } while (node != NULL);
}

void KoopaNew::NotifyEndRequested() {}

s32 KoopaNew::Release() {
    mMainCollider.RemoveFromColliderList();
    mHeadCollider.RemoveFromColliderList();
    SetDefeatProgress(2);
    return 1;
}

void KoopaNewPiece::ResetAtPos(Vector *pos, s32 pieceIndex) {
    u32 randomValue = AdvanceRandomAndSetCaller();
    mPieceIndex = pieceIndex;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = (((randomValue & 0x7fff) * 0x7fff >> 15) & 15) * 0x1000 - 0x8000;
    mRotationPerCall = 0x300;
    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
}

void KoopaNewPiece::AdvanceAtPos(Vector *pos) {
    mPos.x = pos->x;
    mPos.y = pos->y;
    mPos.z = pos->z;
    mRotation.mAngleZ += mRotationPerCall;
}

void KoopaNewPiece::Draw(ModelRender *modelList) {
    s32 pieceIndex = mPieceIndex;
    if (pieceIndex < 0 || pieceIndex >= 6) {
        return;
    }
    Vector *posPtr = &mPos;
    Vector ownPos(*posPtr);
    Rotation ownRotation(mRotation);
    Vector unitScale;
    unitScale.x = 0x1000;
    unitScale.y = 0x1000;
    unitScale.z = 0x1000;
    WriteTranslationMatrix(&gScratchMatrix, ownPos.x, ownPos.y, ownPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, ownRotation.mAngleX, ownRotation.mAngleY, ownRotation.mAngleZ);
    modelList[pieceIndex].mDrawMatrix = gScratchMatrix;
    modelList[pieceIndex].DrawWithScale(&unitScale);
}

void KoopaNew::AdvanceVisualsAfterMove() {
    mBodyModel.AdvanceAnimationBlend();
}

BOOL KoopaNew::IsOutsideView() {
    return FALSE;
}

KoopaNewPiece::~KoopaNewPiece() {}

