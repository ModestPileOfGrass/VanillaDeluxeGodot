#include "ov081/pakkun_with_bubble.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/nameplate_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "matrix_4x3_basic_2.h"
#include "neighbor_slope_rules.h"
#include "ov081/common.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "main/sound_ids.h"
#include "func_step.h"

ProcessKindRecord gKindRecord100 = {{CreatePakkunWithBubble, 0x64, 0xe4}, LoadPakkunFilesAndBubbleNsbmd};
const TileBoundsRecord gPakkunWithBubbleTopBounds = {0, 0, 0};
const Vec3 gPakkunNodeOffset = {0, 0x7000, 0};
const ColliderParams gPakkunWithBubbleColliderParams = {0, 0x8000, 0x4000, 0x8000, 5,
                                                        0, 0x93,   0xfffe, 0,      ResolveEnemyOrPlayerContact};

Process *CreatePakkunWithBubbleKind99(void) {
    return new PakkunWithBubble;
}

Process *CreatePakkunWithBubble(void) {
    return new PakkunWithBubble;
}

BOOL LoadPakkunFilesAndBubbleNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PAKKUN_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_PAKKUN_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_BUBBLE_NSBMD, 0);
    return TRUE;
}

BOOL PakkunWithBubble::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_PAKKUN_NSBMD);
    NNSG3dResFileHeader *animationFile = FindSlotFileData(FILE_ENEMY_PAKKUN_NSBCA);
    if (mPakkunNsbmdAndNsbca.TryInitModelAndAnm(modelFile, animationFile, 0, 0, 0) == 0) {
        return FALSE;
    }
    NNSG3dResFileHeader *bubbleModelFileData = FindSlotFileData(FILE_ENEMY_BUBBLE_NSBMD);
    return mBubbleNsbmd.InitModelRenderObject(bubbleModelFileData, 0, 0) != 0;
}

BOOL PakkunWithBubble::SetCurrentFunc(PakkunWithBubbleFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void PakkunWithBubble::AdvanceCurrentFuncOrDefault(s32 funcArgument) {
    if (mCurrentFunc == 0) {
        SetCurrentFunc(&PakkunWithBubble::AdvanceRotateToSlotObjectAndSound, 0);
    }
    (this->*mCurrentFunc)(funcArgument);
}

ProcessKindRecord gKindRecord99 = {{CreatePakkunWithBubbleKind99, 0x63, 0xe3}, LoadPakkunFilesAndBubbleNsbmd};

void PakkunWithBubble::RefreshNodeOffsetPosition() {
    MtxFx43 nodeMatrix;
    mPakkunNsbmdAndNsbca.TryGetNodeMatrix(6, &nodeMatrix);
    Vec3 nodeOffset = gPakkunNodeOffset;
    MTX_MultVec43(&nodeOffset, &nodeMatrix, &mNodeOffsetPosition);
}

BOOL PakkunWithBubble::AdvanceRotateToSlotObjectAndSound(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mPakkunNsbmdAndNsbca.StartAnimation(0, 0x40000000, 0x800, 0);
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        PlaneVector nearestSlotVector;
        FindNearestSlotObject(&nearestSlotVector.mX, &nearestSlotVector.mY);
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            Vector zeroVector(0, 0, 0);
            mVelocity.y = zeroVector.y;
        }
        if (nearestSlotVector.mY < 0) {
            nearestSlotVector.mY = -nearestSlotVector.mY;
        }
        ApproachTargetAngleByDivisorNoMin(
            &mRotation.mAngleY, ComputeAngleFromComponents(nearestSlotVector.mX, nearestSlotVector.mY), 0x10, 0x200);
        if (mPakkunNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
            mPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition = 0;
        }
        mPakkunNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
        s32 framePosition = mPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
        if (framePosition == 0xf000 || framePosition == 0x1d000 || framePosition == 0x33000 ||
            framePosition == 0x4a000) {
            if (mKindNumber == 99) {
                StartSoundId(SE_EMY_PAKKUN_MOUTH, &mPos);
            } else {
                StartSoundId(SE_EMY_PAKKUN_MOUTH_2, &mPos);
            }
        }
    }
    return TRUE;
}

BOOL PakkunWithBubble::AdvanceShrinkCreateThenEnd(s32 funcArgument) {
    s8 step = mCurrentFuncStep;
    if (step == FUNC_STEP_ENTER) {
        mCollider.RemoveFromColliderList();
        mSecondCollider.RemoveFromColliderList();
        mPakkunNsbmdAndNsbca.StartAnimation(1, 0x40000000, 0x800, 0);
        if (mHasProjectileContact != 0) {
            if (mKindNumber == 99) {
                mCreateRemaining = 1;
            } else {
                mCreateRemaining = 8;
            }
        } else {
            mCreateRemaining = 0;
        }
        mDefeated = 1;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (step != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        if (RefreshSurfaceVelocity() != 0) {
            mVelocity.y = 0;
        }
        if (((u32) (mPakkunNsbmdAndNsbca.mFrameIndexCounter.mFramePosition << 4) >> 16) >= 0x3b) {
            s32 scale = mScale.x - 0x80;
            if (scale < 1) {
                scale = 1;
                if (mCreateRemaining != 0) {
                    mCreateRemaining = mCreateRemaining - 1;
                    CreateCoinAtOffsetX(this, mCreateRemaining);
                } else {
                    RequestEndAndAdjustEntry(mDefeated);
                }
            }
            mScale.x = scale;
            mScale.y = scale;
            mScale.z = scale;
            return TRUE;
        }
        mPakkunNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    }
    return TRUE;
}

s32 PakkunWithBubble::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mCollider.SetupCollider(this, &gPakkunWithBubbleColliderParams, 0);
    mSecondCollider.SetupCollider(this, &gPakkunWithBubbleColliderParams, 0);
    if (mKindNumber == 99) {
        mScale.x = 0x1200;
        mScale.y = 0x1200;
        mScale.z = 0x1200;
        mCollider.mParams.mHalfWidth = 0x8000;
        mCollider.mParams.mHalfHeight = 0x8000;
    } else {
        mScale.x = 0x2400;
        mScale.y = 0x2400;
        mScale.z = 0x2400;
        mCollider.mParams.mHalfWidth = 0xd000;
        mCollider.mParams.mHalfHeight = 0xd000;
        mSecondCollider.mParams.mOffsetX = 0;
        mSecondCollider.mParams.mOffsetY = 0x10000;
        mSecondCollider.mParams.mHalfWidth = 0x6000;
        mSecondCollider.mParams.mHalfHeight = 0x10000;
    }
    mCollider.AddToColliderList();
    mSecondCollider.AddToColliderList();
    mMainTileContact.SetBoundsFromObject(this, &gPakkunWithBubbleTopBounds, NULL, NULL, NULL);
    mNodeOffsetPosition.x = mPos.x;
    mNodeOffsetPosition.y = mPos.y;
    mNodeOffsetPosition.z = mPos.z;
    mProjectileContactCount = 0;
    mHasProjectileContact = 0;
    SetCurrentFunc(&PakkunWithBubble::AdvanceRotateToSlotObjectAndSound, 0);
    mPendingReactions = mPendingReactions & ~6;
    return TRUE;
}

BOOL PakkunWithBubble::AdvanceNormalState() {
    AdvanceCurrentFuncOrDefault(0);
    s32 colliderOffsetX = mNodeOffsetPosition.x - mPos.x;
    s32 colliderOffsetY = mNodeOffsetPosition.y - mPos.y;
    mCollider.mParams.mOffsetX = colliderOffsetX;
    mCollider.mParams.mOffsetY = colliderOffsetY;
    RequestEndIfOutOfBounds(0);
    mSecondCollider.ResetContactsKeepPrevBits();
    return TRUE;
}

s32 PakkunWithBubble::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    RefreshDrawScale();
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
    mPakkunNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    if (mIsOutsideView != 0) {
        mPakkunNsbmdAndNsbca.mRenderObject.mFlag = mPakkunNsbmdAndNsbca.mRenderObject.mFlag | 4;
    } else {
        mPakkunNsbmdAndNsbca.mRenderObject.mFlag = mPakkunNsbmdAndNsbca.mRenderObject.mFlag & ~4;
    }
    if (mFirstTimer != 0) {
        NNS_G3dMdlSetMdlFogEnableFlagAll(mPakkunNsbmdAndNsbca.mModelResource, 1);
        mPakkunNsbmdAndNsbca.DrawWithScale(&mDrawScale);
        NNS_G3dMdlSetMdlFogEnableFlagAll(mPakkunNsbmdAndNsbca.mModelResource, 0);
    } else {
        mPakkunNsbmdAndNsbca.DrawWithScale(&mDrawScale);
    }
    RefreshNodeOffsetPosition();
    return TRUE;
}

void PakkunWithBubble::NotifyEndRequested() {}

s32 PakkunWithBubble::Release() {
    mSecondCollider.RemoveFromColliderList();
    return TRUE;
}

void PakkunWithBubble::ReactToProjectile() {
    mHasProjectileContact = 1;
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    if (mKindNumber == 99) {
        StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
        SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
        return;
    }
    mProjectileContactCount = mProjectileContactCount + 1;
    mFirstTimer = 0x10;
    if (mProjectileContactCount < 3) {
        StartSoundId(SE_OBJ_FIREBALL_DISAPP, &mPos);
        StartSoundId(SE_EMY_PAKKUN_DAMAGE, &mPos);
        return;
    }
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
    SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
}

void PakkunWithBubble::ReactToSpinJumpContact() {
    GetObjectBySlot(mOwnerSlot);
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
    SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
}

void PakkunWithBubble::ReactToEnemyContact() {
    SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
}

void PakkunWithBubble::ReactToPlayerAttack() {
    SlotPlayer *ownerSlotObject = GetObjectBySlot(mOwnerSlot);
    if (ownerSlotObject->mAttackChainCount < SLOT_PLAYER_STATE_ATTACK_CHAIN_LIMIT) {
        ownerSlotObject->mAttackChainCount = ownerSlotObject->mAttackChainCount + 1;
    }
    if (ownerSlotObject->mAttackChainCount > SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP) {
        ownerSlotObject->mAttackChainCount = SLOT_PLAYER_STATE_ATTACK_CHAIN_CLAMP;
    }
    AddScoreAtOffsetUnlessTwoSlots(ownerSlotObject->mAttackChainCount, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
    SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
}

void PakkunWithBubble::ReactToRecordedContact() {
    ReactToGiantContact();
}

void PakkunWithBubble::ReactToGiantContact() {
    GetObjectBySlot(mOwnerSlot);
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    AddGaugeValueClamped(mOwnerSlot, 10);
    StartSoundId(SE_PLY_STAR_ATTACK, &mPos);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
    SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
}

void PakkunWithBubble::ReactToBlueShellSlide() {
    AddScoreAtOffsetUnlessTwoSlots(1, 0, 0x18000, mOwnerSlot);
    StartSoundId(SE_EMY_PAKKUN_DOWN, &mPos);
    SetCurrentFunc(&PakkunWithBubble::AdvanceShrinkCreateThenEnd, 0);
}

void CreateCoinAtOffsetX(ReactiveObject *object, u8 createRemaining) {
    Vector *pos = &object->mPos;
    Vector coinPosition = *pos;
    coinPosition.x = coinPosition.x - 0x8000;
    u32 coinParam;
    if (object->mKindNumber == 99 || object->mKindNumber == PROCESS_KIND_SMALL_PAKKUN) {
        coinParam = 5;
    } else {
        coinParam = 3;
    }
    CreateWithStartValues(PROCESS_KIND_COIN, coinParam, &coinPosition, NULL, NULL, NULL);
}

BOOL PakkunWithBubble::IsOutsideView() {
    BoundsRect bounds;
    bounds.mOffsetX = mBoundsOffset.mX << 12;
    bounds.mOffsetY = mBoundsOffset.mY << 12;
    bounds.mHalfWidth = mViewBoundsSize.mX << 11;
    bounds.mHalfHeight = mViewBoundsSize.mY << 11;
    mIsOutsideView = 0;
    if (IsBoundsOutsideView(&mPos, &bounds, gCurrentSlot) != 0) {
        mIsOutsideView = 1;
    }
    return FALSE;
}

s32 PakkunWithBubble::ReactToHazard() {}
