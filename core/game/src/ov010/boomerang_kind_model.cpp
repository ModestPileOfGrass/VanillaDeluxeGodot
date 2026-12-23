#include "ov010/model_projectile_i_hanmmer_kind_model.h"
#include "ov010/model_projectile.h"
#include "ov010/model_projectile_third_kind_model.h"
#include "ov010/common.h"
#include "ov010/boomerang_kind_model.h"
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
#include "model_set_and_texture_getters.h"
#include "model_material_set.h"

static inline Vec3 *GetVectorAsVec3(Vector *vector) {
    return vector;
}

BoomerangKindModel::BoomerangKindModel() {}

BoomerangKindModel::~BoomerangKindModel() {}

BOOL BoomerangKindModel::TryCreateModel() {
    NNSG3dResFileHeader *modelFile = FindSlotFileData(FILE_ENEMY_BOOMERANG_NSBMD);
    if (modelFile != NULL) {
        if (mModelRender.InitModelRenderObject(modelFile, 0, 0) != 0) {
            return TRUE;
        }
        CombineOrClearAllMaterialFlags(mModelRender.mModelResource, 1, 0x80);
        CombineOrClearAllMaterialFlags(mModelRender.mModelResource, 1, 0x400);
    }
    return FALSE;
}

void BoomerangKindModel::DrawProjectileModel(ModelProjectile *projectile) {
    Vector drawPos;
    Vector *posAddress = &projectile->mPos;
    drawPos.x = posAddress->x;
    drawPos.y = posAddress->y;
    drawPos.z = posAddress->z;
    Rotation drawRotation(projectile->mRotation);
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    ConcatTranslationMatrix(&gScratchMatrix, 0, 0x8000, 0);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatTranslationMatrix(&gScratchMatrix, 0, -0x8000, 0);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    mModelRender.mDrawMatrix = gScratchMatrix;
    mModelRender.DrawWithScale(GetVectorAsVec3(&projectile->mScale));
}

BOOL ModelProjectile::SetupFirstKind() {
    mKindModelIndex = 0;
    SetDrawFunc(&ModelProjectile::DrawKindModel);
    SetCurrentFunc(&ModelProjectile::AdvanceFirstKind);
    return TRUE;
}
