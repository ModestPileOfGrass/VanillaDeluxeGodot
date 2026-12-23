#include "ov010/model_projectile_fourth_kind_model.h"
#include "fixed12.h"
#include "ov010/model_projectile_bone_0_kind_model.h"
#include "ov010/model_projectile.h"
#include "ov010/countdown_timer.h"
#include "ov010/bare_reactive_object.h"
#include "ov000/reactive_object.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/sound_requests.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "main/emitter_managers.h"
#include "model_set_and_texture_getters.h"
#include "model_material_set.h"
#include "main/sound_ids.h"
#include "func_step.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline BOOL IsPlayerPowerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

const ColliderParams gFourthKindColliderParams = {0, 0, 0x6000, 0x6000, 4, 0, 1, 0, 0, NULL};
const BoundsRect gFourthKindBoundsRect = {0, 0x8000, 0x10000, 0x10000};
const TileBoundsRecord gModelProjectileSideBounds = {0, 0x4000, 0};
const TileBoundsRecord gModelProjectileUndersideBounds = {0, 0, 0x4000};
const TileBoundsRecord gModelProjectileTopBounds = {0, 0, -0x4000};

FourthKindModel::FourthKindModel() {}

FourthKindModel::~FourthKindModel() {}

BOOL FourthKindModel::TryCreateModel() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_I_SANDOBOSS_ISHI_NSBMD);
    if (modelFile != NULL) {
        if (mModelRender.InitModelRenderObject(modelFile, 0, 0) != 0) {
            return TRUE;
        }
        CombineOrClearAllMaterialFlags(mModelRender.mModelResource, 1, 0x80);
        CombineOrClearAllMaterialFlags(mModelRender.mModelResource, 1, 0x400);
    }
    return FALSE;
}

void FourthKindModel::DrawProjectileModel(ModelProjectile *projectile) {
    Vector drawPos;
    Vector *posAddress = &projectile->mPos;
    drawPos.x = posAddress->x;
    drawPos.y = posAddress->y;
    drawPos.z = posAddress->z;
    Rotation drawRotation(projectile->mRotation);
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0, 0);
    mModelRender.mDrawMatrix = gScratchMatrix;
    mModelRender.DrawWithScale(GetVectorAsVec3(&projectile->mScale));
}

BOOL ModelProjectile::SetupFourthKind() {
    mKindModelIndex = 3;
    SetDrawFunc(&ModelProjectile::DrawFourthKindModelAfterFirstCall);
    SetCurrentFunc(&ModelProjectile::AdvanceFourthKind);
    return TRUE;
}

BOOL ModelProjectile::DrawFourthKindModelAfterFirstCall() {
    if (mDrawFuncStep == FUNC_STEP_ENTER) {
        mDrawFuncStep = mDrawFuncStep + 1;
    } else {
        DrawWithKindModelInPool();
    }
    return TRUE;
}

BOOL ModelProjectile::AdvanceFourthKind() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mUnk_8c = 0;
        mUnk_90 = 0;
        mUnk_7c = 1;
        s32 angleTableOffset = ((u16) mInitValue >> 4) << 1;
        Vector launchVelocity(MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleTableOffset + 1], 0x2800),
                              MUL_FIXED12_ROUNDED(FX_SinCosTable_[angleTableOffset], 0x2800), 0);
        mVelocity = launchVelocity;
        mCurrentFuncStep = mCurrentFuncStep + 1;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        UpdatePos();
        mRotation.mAngleZ = mRotation.mAngleZ + 0x400;
        Vector emitterPos;
        emitterPos.SetComponents(mPos.x, mPos.y, 0x101000);
        if (ClassifyContact() != 0) {
            mUnk_7c = 0;
            CreateSecondEmitterAt(0x1b, emitterPos);
            CreateSecondEmitterAt(0x1c, emitterPos);
            CreateSecondEmitterAt(0x1d, emitterPos);
            s32 emitterArgument = -0xa0000 - gViewTop[gCurrentSlot];
            CreateSecondManagerEmitterWithWord(0x1e, emitterPos, &emitterArgument);
            StartSoundId(SE_OBJ_BLOCK_BREAK, &mPos);
            RemoveFromPool();
        } else if (ApplyFourthKindContact() != 0) {
            mUnk_7c = 0;
            RemoveFromPool();
        } else if (IsBoundsOutsideEverySlotView(&mPos, &gFourthKindBoundsRect, mPosRectId) != 0 ||
                   IsBoundsOutsideRectById(&mPos, &gFourthKindBoundsRect, mPosRectId) != 0) {
            mUnk_7c = 0;
            RemoveFromPool();
        }
        if (mUnk_7c != 0) {
            s16 reverseDirection[3];
            emitterPos.x = mPos.x;
            emitterPos.y = mPos.y;
            emitterPos.z = mPos.z;
            Vector velocityDirection;
            velocityDirection.x = mVelocity.x;
            velocityDirection.y = mVelocity.y;
            velocityDirection.z = mVelocity.z;
            Vector unitVelocity = velocityDirection.Normalize();
            reverseDirection[0] = -unitVelocity.x;
            reverseDirection[1] = -unitVelocity.y;
            reverseDirection[2] = -unitVelocity.z;
            emitterPos.SetComponents(mPos.x, mPos.y, mPos.z);
            mUnk_8c = KeepOrCreateSecondEmitterEntry(mUnk_8c, 0x14, emitterPos, reverseDirection, NULL, NULL,
                                                     GetEmitterKeeper());
            emitterPos.SetComponents(mPos.x, mPos.y, mPos.z);
            mUnk_90 = KeepOrCreateSecondEmitterEntry(mUnk_90, 0x15, emitterPos, reverseDirection, NULL, NULL, NULL);
        }
    }
    return TRUE;
}

BOOL ModelProjectile::ApplyFourthKindContact() {
    Collider *collider = &gModelProjectileCollider;
    u32 verticalPos;
    collider->ResetContactsKeepPrevBits();
    if ((collider->RecordContactsAtPosition(&mPos, &gFourthKindColliderParams, 0, 0) & 1) != 0) {
        SlotPlayer *object = GetContactSlotPlayer(collider);
        if (object != NULL) {
            Vector emitterPos;
            verticalPos = mPos.y;
            emitterPos.x = mPos.x;
            emitterPos.y = verticalPos;
            emitterPos.z = 0x101000;
            if (GetBlueShellSlideKind(object) == 1) {
                StartSoundId(SE_OBJ_HIT_KOURA, &mPos);
                CreateEmitters121And122At(emitterPos);
                return TRUE;
            }
            if (GetBlueShellSlideKind(object) == 2) {
                StartSoundId(SE_OBJ_HIT_KOURA, &mPos);
                CreateEmitters121And122At(emitterPos);
                return TRUE;
            }
            if (IsPlayerPowerGiant(object)) {
                StartSoundId(SE_EMY_KAME_KERU, &mPos);
                CreateEmitters121And122At(emitterPos);
            } else {
                if (IsColliderOffViewTop(mPos.y, collider, object->mOwnerSlot) != 0) {
                    return TRUE;
                }
                s32 emitterArgument = -0xa0000 - gViewTop[gCurrentSlot];
                CreateSecondEmitterAt(0x1b, emitterPos);
                CreateSecondEmitterAt(0x1c, emitterPos);
                CreateSecondEmitterAt(0x1d, emitterPos);
                CreateSecondManagerEmitterWithWord(0x1e, emitterPos, &emitterArgument);
                object->TryTakeDamage(NULL, 0, 0x4000, 0);
            }
            return TRUE;
        }
    }
    return FALSE;
}

s32 ModelProjectile::ClassifyContact() {
    u32 contactBits = gModelProjectileContact.SetupFromPointers(
        &mPos, &mVelocity, &mOwnerSlot, &gModelProjectileTopBounds, &gModelProjectileUndersideBounds,
        &gModelProjectileSideBounds, &gModelProjectilePlacement, 0);
    if ((contactBits & TILE_CONTACT_TOP_MASK) != 0) {
        return 1;
    }
    if ((contactBits & TILE_CONTACT_UNDERSIDE_MASK) != 0) {
        return 2;
    }
    s32 velocityX = mVelocity.x;
    if (velocityX > 0) {
        if ((contactBits & TILE_CONTACT_SIDE_RIGHT_MASK) != 0) {
            return 3;
        }
    }
    if (velocityX < 0) {
        if ((contactBits & TILE_CONTACT_SIDE_LEFT_MASK) != 0) {
            return 3;
        }
    }
    return 0;
}
