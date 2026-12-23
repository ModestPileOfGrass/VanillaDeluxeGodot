#include "ov100/square_lift.h"
#include "autoload_2/process_create_delete.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov100/common.h"
#include "ov100/lift.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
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
#include "ov100/rect_lift.h"
#include "heap_block_free_and_resize.h"

Process *CreateSquareLift(void) {
    return new SquareLift();
}

BOOL LoadSquareLiftNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SQUARE_LIFT_NSBMD, 0);
    return TRUE;
}

BOOL SquareLift::TryCreateModelsOrLocateTexture() {
    return mSquareLiftNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_SQUARE_LIFT_NSBMD), 0, 0) != 0;
}

s32 SquareLift::TryInitOnCreate() {
    ClearLinesPointer();
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (Lift::TryInitOnCreate() == 0) {
        return FALSE;
    }
    SetupFromTable(&gSquareLiftStopTable, mStopLines);
    return TRUE;
}

s32 SquareLift::DrawObject() {
    if (mScaleState != LIFT_SCALE_STATE_HIDDEN) {
        WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
        ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ);
        mSquareLiftNsbmd.mDrawMatrix = gScratchMatrix;
        mSquareLiftNsbmd.DrawWithScale(&mScale);
    }
    return TRUE;
}

const StopTable gSquareLiftStopTable = {gSquareLiftStopRecords, 4};
const StopRecord gSquareLiftStopRecords[4] = {{0x18000, 0x18000, -0x18000, 0},
                                              {0x18000, 0x18000, -0x18000, 0x4000},
                                              {0x18000, 0x18000, -0x18000, 0x8000},
                                              {0x18000, 0x18000, -0x18000, 0xc000}};
ProcessKindRecord gSquareLiftRecord = {{CreateSquareLift, 0xb5, 0xdc}, LoadSquareLiftNsbmd};
