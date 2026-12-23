#include "ov008/world_select_ring.h"
#include "ov008/save_slot_scene.h"
#include "ov008/world_map_scene.h"
#include "ov008/world_select_camera.h"
#include "types.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "fixed12.h"
#include "main/file_slot_loading.h"
#include "main/sound_requests.h"
#include "main/save_blocks.h"
#include "ov008/common.h"
#include "ov008/world_map_camera.h"
#include "ov008/world_map.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/view_bounds_checks.h"
#include "main/screen_transition_process.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/sub_oam_entries.h"
#include "main/rect_records.h"
#include "main/course_table.h"
#include "main/slot_players.h"
#include "main/common.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov000/selection_rows.h"
#include "ov008/roaming_model.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "heap_block_free_and_resize.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/file_ids.h"
#include "main/input_repeat.h"
#include "autoload_3/scratch_matrix.h"
#include "ov000/camera_process.h"
#include "main/sound_ids.h"

u32 gWorldNsbmdFileIds[8] = {FILE_MAP_WORLD1_NSBMD, FILE_MAP_WORLD2_NSBMD, FILE_MAP_WORLD3_NSBMD,
                             FILE_MAP_WORLD4_NSBMD, FILE_MAP_WORLD5_NSBMD, FILE_MAP_WORLD6_NSBMD,
                             FILE_MAP_WORLD7_NSBMD, FILE_MAP_WORLD8_NSBMD};

Process *CreateWorldSelectRing(void) {
    return new WorldSelectRing();
}

s32 WorldSelectRing::TryInitOnCreate() {
    if (TryCreateFittedHeap(0, gProcessHeap) == 0) {
        return 0;
    }
    mPos.x = 0;
    mPos.y = 0;
    mPos.z = 0;
    mRotation.mAngleX = 0;
    mRotation.mAngleY = 0;
    mRotation.mAngleZ = 0;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRadius = 0x30000;
    mAngle = 0;
    mSelectedIndex = 0;
    SetState(WORLD_SELECT_RING_STATE_SELECTION);
    return 1;
}

BOOL WorldSelectRing::TryCreateModelsOrLocateTexture() {
    for (s32 i = 0; i < 8; i++) {
        if (mWorldNsbmd[i].InitModelRenderObject(FindSlotFileData(gWorldNsbmdFileIds[i]), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 WorldSelectRing::Release() {
    return 1;
}

void WorldSelectRing::NotifyEndRequested() {}

s32 WorldSelectRing::DrawObject() {
    Vector position;
    Vector scale;
    s16 rotationAngleX = gCameraObject->mRotation.mAngleX;
    position.y = 0;
    for (s32 i = 0; i < 8; i++) {
        u16 elementAngle;
        if (i == ((u32) (u16) mAngle >> 13) && mStateNumber == WORLD_SELECT_RING_STATE_SELECTION) {
            scale.x = 0x1800;
            scale.y = 0x1800;
            scale.z = 0x1800;
        } else {
            scale.x = 0x1000;
            scale.y = 0x1000;
            scale.z = 0x1000;
        }
        elementAngle = i * 0x2000 - mAngle;
        position.x = MUL_FIXED12_ROUNDED(mRadius, FX_SinIdx(elementAngle));
        position.z = MUL_FIXED12_ROUNDED(mRadius, FX_CosIdx(elementAngle));
        WriteTranslationMatrix(&gScratchMatrix, position.x, position.y, position.z);
        ConcatRotationMatrixX(&gScratchMatrix, rotationAngleX);
        mWorldNsbmd[i].mDrawMatrix = gScratchMatrix;
        mWorldNsbmd[i].DrawWithScale(&scale);
    }
    return 1;
}

s32 WorldSelectRing::AdvanceOnExecute() {
    AdvanceState();
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_R) != 0 ||
        (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_L) != 0) {
        u16 inputBits = gParticipantInputBits[gOwnParticipantInputIndex].mDownBits;
        if ((gParticipantInputBits[gOwnParticipantInputIndex].mDownBits & DOWN_AND_PRESSED_BITS_L) != 0) {
            inputBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
        }
        if ((inputBits & 0x10) != 0) {
            mRadius = mRadius + 0x800;
        } else if ((inputBits & 0x20) != 0) {
            mRadius = mRadius - 0x800;
        }
    }
    return 1;
}

void WorldSelectRing::NopEnterSelection() {}

void WorldSelectRing::AdvanceSelection() {
    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 1) != 0) {
        StartSoundId(SE_SYS_COURSE_IN, NULL);
        RequestObjectAndFadeOut(9, mSelectedIndex);
        return;
    }
    if ((pressedBits & 0x10) != 0) {
        mIsSlideReversed = 0;
        SetState(WORLD_SELECT_RING_STATE_SLIDE_OFFSET);
        return;
    }
    if ((pressedBits & 0x20) != 0) {
        mIsSlideReversed = 1;
        SetState(WORLD_SELECT_RING_STATE_SLIDE_OFFSET);
    }
}

void WorldSelectRing::EnterSlideOffsetAndSelectedIndex() {
    mTimer = 0x20;
}

void WorldSelectRing::AdvanceSlideOffsetAndSelectedIndex() {
    if (mIsSlideReversed != 0) {
        mAngle = mAngle - 0x100;
    } else {
        mAngle = mAngle + 0x100;
    }
    mTimer = mTimer - 1;
    if (mTimer != 0) {
        return;
    }
    StartSoundId(SE_PLY_ARRIVE_POINT, NULL);
    SetState(WORLD_SELECT_RING_STATE_SELECTION);
    if (mIsSlideReversed != 0) {
        mSelectedIndex = mSelectedIndex - 1;
    } else {
        mSelectedIndex = mSelectedIndex + 1;
    }
    mSelectedIndex = mSelectedIndex & 7;
}

void WorldSelectRing::SetState(s32 stateNumber) {
    mStateNumber = stateNumber;
    mStateFunc = gWorldSelectRingStateAdvanceFuncs[stateNumber];
    mEnterPending = 1;
}

void WorldSelectRing::AdvanceState() {
    if (mEnterPending != 0) {
        (this->*gWorldSelectRingStateEnterFuncs[mStateNumber])();
        mEnterPending = 0;
    }
    (this->*mStateFunc)();
}

BOOL AcquireWorldSelectRingFiles(void) {
    for (s32 i = 0; i < 8; i++) {
        AcquireHeapFileInActiveSlots(gWorldNsbmdFileIds[i], 0);
    }
    return TRUE;
}

ProcessKindRecord gWorldSelectRingRecord = {{CreateWorldSelectRing, 0x13d, 0x124}, AcquireWorldSelectRingFiles};

void (WorldSelectRing::*gWorldSelectRingStateEnterFuncs[])() = {&WorldSelectRing::NopEnterSelection,
                                                                &WorldSelectRing::EnterSlideOffsetAndSelectedIndex};
void (WorldSelectRing::*gWorldSelectRingStateAdvanceFuncs[])() = {&WorldSelectRing::AdvanceSelection,
                                                                  &WorldSelectRing::AdvanceSlideOffsetAndSelectedIndex};
