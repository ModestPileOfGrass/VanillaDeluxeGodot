#include "ov087/w_maruta.h"
#include "fixed12.h"
#include "ov000/reactive_object.h"
#include "ov000/collider.h"
#include "types.h"
#include "ov010/slot_player.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/file_slot.h"
#include "main/view_bounds_checks.h"
#include "main/main_oam_entries.h"
#include "main/kind_overlays.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/approach_target_values.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "ov087/waterland_uzu.h"
#include "ov087/water_current.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov000/common.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov011/slot_player_state.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "autoload_3/scratch_matrix.h"
#include "heap_block_free_and_resize.h"

Process *CreateWMaruta(void) {
    return new WMaruta;
}

s32 WMaruta::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRiderLine.SetupFromRecord(this, &gWMarutaLineRecord, &mScale);
    mRiderLine.AddToList();
    mPendingReactions = 1;
    mWasRidden = 0;
    return TRUE;
}

BOOL WMaruta::TryCreateModelsOrLocateTexture() {
    return mWMarutaNsbmd.InitModelRenderObject(FindSlotFileData(FILE_ENEMY_W_MARUTA_NSBMD), 0, 0) != 0;
}

s32 WMaruta::Release() {
    mRiderLine.RemoveFromList();
    return TRUE;
}

void WMaruta::NotifyEndRequested() {}

s32 WMaruta::DrawObject() {
    Vector drawPos = mPos;
    Rotation drawRotation = mRotation;
    CallWrapPositionFunc(&drawPos, &drawRotation, 1);
    WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
    ConcatRotationMatrixZ(&gScratchMatrix, drawRotation.mAngleZ);
    ConcatRotationMatrixX(&gScratchMatrix, drawRotation.mAngleX);
    ConcatRotationMatrixY(&gScratchMatrix, drawRotation.mAngleY);
    mWMarutaNsbmd.mDrawMatrix = gScratchMatrix;
    mWMarutaNsbmd.DrawWithScale(&mScale);
    return TRUE;
}

BOOL WMaruta::AdvanceNormalState() {
    if (mRiderLine.mFirstRider != NULL) {
        if (mMoveSpeed < 0x400) {
            mMoveSpeed += 2;
            if (mMoveSpeed >= 0x80) {
                mMoveSpeed += 2;
            }
        }
        mSpeedSum = mSpeedSum + (s16) mMoveSpeed;
        if (mSpeedSum >= 0x4000) {
            mRiderLine.RemoveFromList();
        }
        mWasRidden = 1;
    } else {
        if (mWasRidden != 0) {
            mWasRidden = 0;
            if (mMoveSpeed < 0x80) {
                mMoveSpeed = 0x80;
            }
        }
        if (mMoveSpeed > 0) {
            mMoveSpeed -= 2;
        }
        mSpeedSum = 0;
        if (mRiderLine.mLinked == 0) {
            mRiderLine.AddToList();
        }
    }
    mRotation.mAngleX = mRotation.mAngleX + (s16) mMoveSpeed;
    mRiderLine.SetScaledSideOffset(MUL_FIXED12_ROUNDED(FX_CosIdx(mSpeedSum), 0x20000), mScale.y);
    mRiderLine.RefreshPointsFromOwner();
    RequestEndIfOutOfBounds(0);
    return TRUE;
}

BOOL LoadWMarutaNsbmd(void) {
    AcquireHeapFileInActiveSlots(FILE_ENEMY_W_MARUTA_NSBMD, 0);
    return TRUE;
}

ProcessKindRecord gWMarutaRecord = {{CreateWMaruta, 0xe3, 0xbe}, LoadWMarutaNsbmd};
AngleLineRecord gWMarutaLineRecord = {0, 0, 0x20000, 0x80000, -0x80000, 0, 0};
