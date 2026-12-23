#include "ov010/model_projectile_i_hanmmer_kind_model.h"
#include "ov010/model_projectile.h"
#include "ov010/model_projectile_third_kind_model.h"
#include "ov010/common.h"
#include "types.h"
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
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "model_set_and_texture_getters.h"
#include "model_material_set.h"
#include "func_step.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline BOOL IsPlayerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

IHanmmerKindModel::IHanmmerKindModel() {}

IHanmmerKindModel::~IHanmmerKindModel() {}

BOOL IHanmmerKindModel::TryCreateModel() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_I_HANMMER_NSBMD);
    if (modelFile != NULL) {
        if (mModelRender.InitModelRenderObject(modelFile, 0, 0) != 0) {
            return TRUE;
        }
        CombineOrClearAllMaterialFlags(mModelRender.mModelResource, 1, 0x80);
        CombineOrClearAllMaterialFlags(mModelRender.mModelResource, 1, 0x400);
    }
    return FALSE;
}

void IHanmmerKindModel::DrawProjectileModel(ModelProjectile *projectile) {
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
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mModelRender.mDrawMatrix = gScratchMatrix;
    mModelRender.DrawWithScale(GetVectorAsVec3(&projectile->mScale));
}

BOOL ModelProjectile::SetupSecondKind() {
    mKindModelIndex = 1;
    SetDrawFunc(&ModelProjectile::DrawSecondKindModel);
    SetCurrentFunc(&ModelProjectile::AdvanceSecondKind);
    return TRUE;
}

const s16 gSecondKindDirectionAngles[2] = {0, -0x8000};
const s32 gSecondKindVelocityXs[2] = {0xf00, -0xf00};
const BoundsRect gSecondKindBoundsRect = {0, 0x8000, 0x8000, 0x8000};
const ColliderParams gSecondKindColliderParams = {0, 0, 0x4000, 0x4000, 4, 0, 1, 0, 0, NULL};

BOOL ModelProjectile::DrawSecondKindModel() {
    DrawWithKindModelInPool();
    return TRUE;
}

BOOL ModelProjectile::AdvanceSecondKind() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = gSecondKindVelocityXs[mInitValue & 1];
        mVelocity.y = 0x2600;
        mVelocityYLimit = -0x4000;
        mVelocityYPerCall = -0x1e0;
        mRotation.mAngleY = gSecondKindDirectionAngles[mInitValue & 1];
        mUnk_8c = 9;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mUnk_8c != 0) {
            mUnk_8c = mUnk_8c - 1;
        }
        if (mUnk_8c == 1) {
            mPos.z = 0x1c0000;
        }
        mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
        UpdateVelocityY();
        UpdatePos();
        if (ApplySecondKindContact() == 0) {
            if (IsBoundsOutsideEverySlotView(&mPos, &gSecondKindBoundsRect, mPosRectId) != 0 ||
                IsBoundsOutsideRectById(&mPos, &gSecondKindBoundsRect, mPosRectId) != 0) {
                RemoveFromPool();
            }
        }
    }
    return TRUE;
}

BOOL ModelProjectile::ApplySecondKindContact() {
    Collider *collider = &gModelProjectileCollider;
    collider->ResetContactsKeepPrevBits();
    if ((collider->RecordContactsAtPosition(&mPos, &gSecondKindColliderParams, 0, 0) & 1) != 0) {
        SlotPlayer *object = GetContactSlotPlayer(collider);
        if (IsColliderOffViewTop(mPos.y, collider, collider->mContactSlot) != 0) {
            return FALSE;
        }
        if (object != NULL) {
            if (!IsPlayerGiant(object)) {
                if (GetBlueShellSlideKind(object) != 1) {
                    object->TryTakeDamage(NULL, 0, 0x4000, 0);
                }
            }
        }
    }
    return FALSE;
}

void SetColliderFlagOnBoomerangBros(Collider *self, Collider *other) {
    ReactiveObject *otherOwner = (ReactiveObject *) other->mOwner;
    if (otherOwner->mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
        if (otherOwner->mKindNumber == PROCESS_KIND_BOOMERANG_BROS) {
            self->mUnk_9c = 1;
        }
    }
}
