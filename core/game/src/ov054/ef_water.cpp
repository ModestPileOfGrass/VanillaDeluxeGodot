#include "ov054/ef_water.h"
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
#include "ov054/checkpoint_flag.h"
#include "ov054/w_yougan.h"
#include "ov054/common.h"
#include "ov000/reactive_object.h"
#include "ov054/file_table_slot_image_oam_entries.h"
#include "autoload_3/scratch_matrix.h"
#include "main/file_slot_loading.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "billboard_opcodes_and_draw_setup.h"
#include "model_material_set.h"

ProcessKindRecord gEfWaterRecord = {{CreateEfWater, 0x12e, 0x112}, LoadEfWaterFiles};

Process *CreateEfWater(void) {
    return new EfWater;
}

BOOL LoadEfWaterFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_EF_WATER_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_EF_WATER_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_EF_WATER_NSBMA, 0);
    return TRUE;
}

EfWater::EfWater() {}

EfWater::~EfWater() {}

BOOL EfWater::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_EF_WATER_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_EF_WATER_NSBCA);
    if (mEfWaterNsbmdAndNsbca.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 0) == 0) {
        return FALSE;
    }
    return ((AnimationHolder *) &mEfWaterNsbma)
               ->InitAnimationObject(&mEfWaterNsbmdAndNsbca.mRenderObject, FindSlotFileData(FILE_ENEMY_EF_WATER_NSBMA),
                                     0, NULL) != 0;
}

s32 EfWater::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return 0;
    }
    mEfWaterNsbmdAndNsbca.mFrameIndexCounter.ReplaceClampBits(0x40000000);
    CombineOrClearPolyAttrMasks(mEfWaterNsbmdAndNsbca.mModelResource, 1, 0x8000);
    NNS_G3dMdlSetMdlFogEnableFlagAll(mEfWaterNsbmdAndNsbca.mModelResource, 0);
    CombineOrClearPolyAttrMasks(mEfWaterNsbmdAndNsbca.mModelResource, 1, 0x3f000000);
    NNS_G3dMdlSetMdlPolygonID(mEfWaterNsbmdAndNsbca.mModelResource, 0, 5);
    NNS_G3dMdlSetMdlPolygonID(mEfWaterNsbmdAndNsbca.mModelResource, 1, 6);
    return 1;
}

s32 EfWater::DrawObject() {
    WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
    mEfWaterNsbmdAndNsbca.mDrawMatrix = gScratchMatrix;
    mEfWaterNsbmdAndNsbca.DrawWithScale(&mScale);
    return 1;
}

s32 EfWater::AdvanceOnExecute() {
    if (mEfWaterNsbmdAndNsbca.mFrameIndexCounter.IsAtEnd() != 0) {
        this->RequestEnd();
    }
    mEfWaterNsbmdAndNsbca.mFrameIndexCounter.AdvanceFrame();
    mEfWaterNsbma.mHolder.mAnimationObject->mFrame = mEfWaterNsbmdAndNsbca.mFrameIndexCounter.mFramePosition;
    return 1;
}
