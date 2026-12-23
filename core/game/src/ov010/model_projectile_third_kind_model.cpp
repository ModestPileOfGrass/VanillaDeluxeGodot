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
#include "ov010/model_projectile_fourth_kind_model.h"
#include "ov010/model_projectile_bone_0_kind_model.h"
#include "ov010/countdown_timer.h"
#include "ov010/bare_reactive_object.h"
#include "ov000/reactive_object.h"
#include "main/sound_requests.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "main/view_bounds_checks.h"
#include "model_set_and_texture_getters.h"
#include "func_step.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

static inline BOOL IsPlayerGiant(SlotPlayer *slotPlayer) {
    return slotPlayer->mPower == SLOT_PLAYER_STATE_POWER_GIANT;
}

const ColliderParams gThirdKindAbsAngle2000To6000Params = {0, 0x10000, 0x4000, 0x8000, 4, 0, 1, 0, 0, NULL};
const ColliderParams gThirdKindAbsAngleOutsideParams = {0, 0x10000, 0x8000, 0x4000, 4, 0, 1, 0, 0, NULL};
const BoundsRect gThirdKindBoundsRect = {0, 0x10000, 0x10000, 0x10000};
const s32 gThirdKindVelocityXs[2] = {0x1400, -0x1400};

ThirdKindModel::ThirdKindModel() {}

ThirdKindModel::~ThirdKindModel() {}

BOOL ThirdKindModel::TryCreateModel() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_M_HAMMER_NSBMD);
    if (modelFile != NULL) {
        if (mModelRender.InitModelRenderObject(modelFile, 0, 0) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

void ThirdKindModel::DrawProjectileModel(ModelProjectile *projectile) {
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
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0x10000, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -0x10000, 0);
    mModelRender.mDrawMatrix = gScratchMatrix;
    mModelRender.DrawWithScale(GetVectorAsVec3(&projectile->mScale));
}

BOOL ModelProjectile::SetupThirdKind() {
    mKindModelIndex = 2;
    SetDrawFunc(&ModelProjectile::DrawKindModelAfterFirstCall);
    SetCurrentFunc(&ModelProjectile::AdvanceThirdKind);
    return TRUE;
}

BOOL ModelProjectile::DrawKindModelAfterFirstCall() {
    if (mDrawFuncStep == FUNC_STEP_ENTER) {
        mDrawFuncStep = mDrawFuncStep + 1;
    } else {
        DrawWithKindModelInPool();
    }
    return TRUE;
}

BOOL ModelProjectile::AdvanceThirdKind() {
    if (mCurrentFuncStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = mCurrentFuncStep + 1;
        mVelocity.x = gThirdKindVelocityXs[mDirection];
        mVelocity.y = 0x2800;
        mVelocityYPerCall = -0x200;
        mVelocityYLimit = -0x8000;
        mRotation.mAngleX = 0;
        mRotation.mAngleY = 0;
        mRotation.mAngleZ = 0;
    } else if (mCurrentFuncStep != FUNC_STEP_EXIT) {
        if (mDirection != 0) {
            mRotation.mAngleZ = mRotation.mAngleZ + 0x800;
        } else {
            mRotation.mAngleZ = mRotation.mAngleZ - 0x800;
        }
        UpdateVelocityY();
        UpdatePos();
        if (ApplyThirdKindContact() == 0) {
            if (IsBoundsOutsideEverySlotView(&mPos, &gThirdKindBoundsRect, mPosRectId) != 0 ||
                IsBoundsOutsideRectById(&mPos, &gThirdKindBoundsRect, mPosRectId) != 0) {
                RemoveFromPool();
            }
        }
    }
    return TRUE;
}

BOOL ModelProjectile::ApplyThirdKindContact() {
    s16 angle;
    u16 colliderBits;
    Collider *collider = &gModelProjectileCollider;
    collider->ResetContactsKeepPrevBits();
    angle = mRotation.mAngleZ;
    if (angle < 0) {
        angle = -angle;
    }
    if ((u32) (angle - 0x2000) <= 0x4000) {
        colliderBits = collider->RecordContactsAtPosition(&mPos, &gThirdKindAbsAngle2000To6000Params, 0, 0);
    } else {
        colliderBits = collider->RecordContactsAtPosition(&mPos, &gThirdKindAbsAngleOutsideParams, 0, 0);
    }
    if ((colliderBits & 1) != 0) {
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
