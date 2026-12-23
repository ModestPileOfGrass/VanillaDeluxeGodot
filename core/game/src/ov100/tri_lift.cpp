#include "ov100/tri_lift.h"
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

Process *CreateTriLift(void) {
    return new TriLift();
}

BOOL LoadTriLiftNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_TRI_LIFT_NSBMD, 0);
    return TRUE;
}

BOOL TriLift::TryCreateModelsOrLocateTexture() {
    return mTriLiftNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_TRI_LIFT_NSBMD), 0, 0) != 0;
}

s32 TriLift::TryInitOnCreate() {
    ClearLinesPointer();
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (Lift::TryInitOnCreate() == 0) {
        return FALSE;
    }
    SetupFromTable(&gTriLiftStopTable, mStopLines);
    return TRUE;
}

s32 TriLift::DrawObject() {
    if (mScaleState != LIFT_SCALE_STATE_HIDDEN) {
        WriteTranslationMatrix(&gScratchMatrix, mPos.x, mPos.y, mPos.z);
        ConcatRotationMatrixZ(&gScratchMatrix, mRotation.mAngleZ + 0x8000);
        mTriLiftNsbmd.mDrawMatrix = gScratchMatrix;
        mTriLiftNsbmd.DrawWithScale(&mScale);
    }
    return TRUE;
}

const StopTable gTriLiftStopTable = {gTriLiftStopRecords, 3};
const StopRecord gTriLiftStopRecords[3] = {
    {0xd000, 0x18000, -0x18000, 0}, {0xd000, 0x18000, -0x18000, 0x5555}, {0xd000, 0x18000, -0x18000, 0xaaaa}};
ProcessKindRecord gTriLiftRecord = {{CreateTriLift, 0xb4, 0xdb}, LoadTriLiftNsbmd};
