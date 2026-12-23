#include "ov088/swing.h"
#include "fixed12.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov000/tile_contact_find.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov088/common.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov010/tiled_part_quad_bar.h"
#include "main/remembered_game_state.h"
#include "main/smoothed_value.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov012/yajirusi.h"
#include "ov000/tile_map_view_ov000.h"
#include "main/view_bounds_checks.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"

ProcessKindRecord gSwingRecord = {{CreateSwing, 0xe4, 0xbf}, LoadSwingNsbmd};

Process *CreateSwing(void) {
    return new Swing();
}

s32 Swing::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    CreationParamView parameterFields;
    parameterFields.mWord = mCreationParam;
    s32 scaleValue = parameterFields.mFields.mUnk_1c << 11;
    if (scaleValue == 0) {
        scaleValue = 0x800;
    }
    mScale.x = scaleValue;
    mScale.y = scaleValue;
    mScale.z = scaleValue;
    mAngleAmplitude = parameterFields.mFields.mUnk_18 << 10;
    mWaveAnglePerCall = parameterFields.mFields.mUnk_14 << 6;
    mWaveAngle = (u16) (parameterFields.mFields.mUnk_10 << 12) + mWaveAnglePerCall * gCourseFrames;
    mRotation.mAngleZ = MUL_FIXED12_ROUNDED(mAngleAmplitude, FX_SinIdx(mWaveAngle));
    mLine.SetupFromArgs(this, 0, 0, -0x70000, 0x40000, -0x40000, mRotation.mAngleZ, 0, &mScale);
    mLine.AddToList();
    mPendingReactions = 1;
    return TRUE;
}

BOOL Swing::TryCreateModelsOrLocateTexture() {
    return mSwingNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_SWING_NSBMD), 0, 0) != 0;
}

s32 Swing::Release() {
    mLine.RemoveFromList();
    return TRUE;
}

void Swing::NotifyEndRequested() {}

s32 Swing::DrawObject() {
    Vector drawPosition = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPosition, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPosition.x, drawPosition.y, drawPosition.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    mSwingNsbmd.mDrawMatrix = gScratchMatrix;
    mSwingNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

BOOL Swing::AdvanceNormalState() {
    mWaveAngle = mWaveAngle + mWaveAnglePerCall;
    mRotation.mAngleZ = MUL_FIXED12_ROUNDED(mAngleAmplitude, FX_SinIdx(mWaveAngle));
    mLine.mAngle = mRotation.mAngleZ;
    mLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL LoadSwingNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_SWING_NSBMD, 0);
    return TRUE;
}
