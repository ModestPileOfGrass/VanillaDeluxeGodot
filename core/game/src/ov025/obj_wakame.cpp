#include "ov025/obj_wakame.h"
#include "ov025/common.h"
#include "autoload_2/process_create_delete.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "main/file_slot_loading.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"

ProcessKindRecord gObjWakameRecord = {{CreateObjWakame, 0x12d, 0x111}, LoadObjWakameFiles};

Process *CreateObjWakame(void) {
    return new ObjWakame;
}

BOOL LoadObjWakameFiles(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_WAKAME_NSBMD, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_OBJ_WAKAME_NSBCA, 0);
    return TRUE;
}

BOOL ObjWakame::TryCreateModelsOrLocateTexture() {
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_OBJ_WAKAME_NSBMD);
    NNSG3dResFileHeader *animationFileData = FindSlotFileData(FILE_ENEMY_OBJ_WAKAME_NSBCA);
    return mModel.TryInitModelAndAnm(modelFileData, animationFileData, 0, 0, 3) != 0;
}

s32 ObjWakame::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x80, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x2400;
    mScale.y = 0x2400;
    mScale.z = 0x2400;
    mRotationOffset.mX = 0x10000;
    mRotationOffset.mY = 0x10000;
    mDrawOffset.mX = 0;
    mDrawOffset.mY = 0;
    mAlpha = 0xff;
    mIsFogEnabled = 0;
    mPos.z = -0x180000;
    mModel.StartAnimation(0, 0, 0x1000, 0);
    return TRUE;
}

BOOL ObjWakame::AdvanceNormalState() {
    mModel.mFrameIndexCounter.AdvanceFrame();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

