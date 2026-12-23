#include "ov008/roaming_model.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/course_and_remembered_game_state.h"
#include "main/sub_screen_animation.h"
#include "types.h"
#include "main/file_slot.h"
#include "main/file_slot_loading.h"
#include "main/common.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov008/common.h"
#include "ov008/scripted_cursor.h"
#include "background_pointer_getters.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/file_ids.h"

u32 gRoamingFileIdsByKind[2][2] = {{FILE_ENEMY_HAMMER_BROS_NSBMD, FILE_ENEMY_HAMMER_BROS_NSBCA},
                                   {FILE_ENEMY_PATA_BLOCK_NSBMD, FILE_MAP_MAP_SWING_NSBCA}};

RoamingModel::RoamingModel() {}

RoamingModel::~RoamingModel() {}

BOOL RoamingModel::TryInitModelsAndAnimations(s32 kind) {
    if (mBodyNsbmdAndNsbca.TryInitModelAndAnm(FindSlotFileData(gRoamingFileIdsByKind[kind][0]),
                                              FindSlotFileData(gRoamingFileIdsByKind[kind][1]), 0, 0, 0) == 0) {
        return FALSE;
    }
    if (kind == 0) {
        if (mSecondNsbmd.InitModelRenderObject(FindSlotFileData(FILE_MAP_HAMMER_MAP_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
    } else if (kind == 1) {
        if (mBodyNsbtp.InitAnimationObjectAndCounter(&mBodyNsbmdAndNsbca.mRenderObject,
                                                     FindSlotFileData(FILE_ENEMY_PATA_BLOCK_NSBTP), 0,
                                                     mBodyNsbmdAndNsbca.mTextureResource) == 0) {
            return FALSE;
        }
        mBodyNsbtp.SetFrameIndex(1);
        if (mSecondNsbmd.InitModelRenderObject(FindSlotFileData(FILE_MAP_MAP_SHADOW_NSBMD), 0, 0) == 0) {
            return FALSE;
        }
        if (mSecondNsbca.InitAnimationObjectAndCounter(&mSecondNsbmd.mRenderObject,
                                                       FindSlotFileData(FILE_MAP_MAP_SHADOW_NSBCA), 0, NULL) == 0) {
            return FALSE;
        }
    }
    mKind = kind;
    return TRUE;
}
