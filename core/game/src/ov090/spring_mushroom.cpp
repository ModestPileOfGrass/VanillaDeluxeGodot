#include "ov090/spring_mushroom.h"
#include "fixed12.h"
#include "ov090/mushroom_drawers.h"
#include "types.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot_loading.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "signed_word_pair.h"
#include "background_pointer_getters.h"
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
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sub_screen_animation.h"
#include "ov000/collider.h"
#include "main/emitter_managers.h"
#include "main/sound_requests.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math_3.h"
#include "neighbor_slope_rules.h"
#include "main/frame_counter.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/textured_strip.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov090/common.h"
#include "heap_block_free_and_resize.h"
#include "main/sound_ids.h"

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}
ProcessKindRecord gSpringMushroomRecord = {{CreateSpringMushroom, 0xc2, 0xf0}, LoadSpringMushroomFiles};

Process *CreateSpringMushroom(void) {
    return new SpringMushroom;
}

BOOL LoadSpringMushroomFiles(void) {
    LoadSpringMushroomDrawerFiles();
    return ResetNextZIndex();
}

BOOL SpringMushroom::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateTextures();
}

void SpringMushroom::RefreshDisplacement() {
    mDisplacement = MUL_FIXED12_ROUNDED(mSpringAmplitude, -FX_SinIdx(mSpringAngle));
}

void SpringMushroom::LaunchPlayersAndStartSpring() {
    LineAttachment *attachment = mLine.mFirstRider;
    if (attachment == NULL) {
        return;
    }
    s32 boostFrames = 5;
    s32 launchFrames = 16;
    do {
        SlotPlayer *player = (SlotPlayer *) attachment->mOwner;
        if (player->mGroup == 1) {
            s8 slot = player->mOwnerSlot;
            if ((u32) slot < 2) {
                u8 *boostWindow = mBoostWindowBySlot[slot];
                if (player->mMotionFlags & PLAYER_FLAG_SPIN_JUMP) {
                    boostWindow[0] = 0;
                    StartSoundId(SE_OBJ_TRAMPOLINE_JUMP2, &mPos);
                } else {
                    boostWindow[0] = boostFrames;
                    if ((player)->IsJumpKeyPressedRecently() != 0) {
                        boostWindow[1] = 1;
                    } else {
                        boostWindow[1] = 0;
                    }
                    StartSoundId(SE_OBJ_TRAMPOLINE_JUMP, &mPos);
                }
                player->TryJumpWithSpeedIgnoreJumpKey(0x4000, launchFrames, 0, 1, 0);
                mSpringAmplitude = 0x4000;
                mSpringAngle = 0;
            }
        }
        attachment = attachment->mNextObject;
    } while (attachment != NULL);
}

s32 SpringMushroom::TryInitOnCreate() {
    u32 lineFlags;
    u32 sideIndex;
    u32 heightSize;
    s32 height;
    s32 rightEnd;
    s32 leftEnd;
    u32 creationValue;

    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    creationValue = mCreationParam;
    heightSize = (creationValue & 7) + 1;
    sideIndex = (creationValue & 0x30) >> 4;
    if (sideIndex != 1) {
        if (sideIndex == 2) {
            mPos.x = mPos.x + 0x8000;
        }
    } else {
        mPos.x = mPos.x - 0x8000;
    }
    height = (heightSize << 16) + 0x4000;
    mPos.y = mPos.y - height;
    mDrawPos.x = mPos.x;
    mDrawPos.y = mPos.y;
    mDrawPos.z = mPos.z;
    mDrawPos.y = mDrawPos.y + (height >> 1);
    rightEnd = 0x34000;
    leftEnd = -0x34000;
    lineFlags = 2;
    if (creationValue & 0x100) {
        lineFlags = lineFlags | 0x80;
        rightEnd = rightEnd - 0x4000;
    }
    if (creationValue & 0x1000) {
        leftEnd = leftEnd + 0x4000;
        lineFlags = lineFlags | 0x100;
    }
    mLine.SetupFromArgs(this, 0, height >> 1, (height >> 1) + 0xc000, rightEnd, leftEnd, 0, 0, NULL);
    mLine.mLineFlags = lineFlags;
    mLine.AddToList();
    mDrawer.InitSizes(height);
    MIi_CpuClear32(0, mBoostWindowBySlot, 4);
    mSpringAmplitude = 0;
    mSpringAngle = 0;
    RefreshDisplacement();
    LaunchPlayersAndStartSpring();
    mLine.RefreshPointsFromOwner();
    return TRUE;
}

BOOL SpringMushroom::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    mSpringAngle = mSpringAngle + 0x2000;
    mSpringAmplitude = mSpringAmplitude - 0x100;
    if (mSpringAmplitude < 0) {
        mSpringAmplitude = 0;
    }
    RefreshDisplacement();
    LaunchPlayersAndStartSpring();
    mLine.RefreshPointsFromOwner();
    s32 slot;
    SlotPlayer *player;
    u8 *boostWindow = mBoostWindowBySlot[0];
    for (slot = 0; slot < 2; slot++, boostWindow += 2) {
        if (boostWindow[0] != 0) {
            player = GetObjectBySlot(slot);
            if (player != NULL) {
                if (player->IsJumpKeyPressed() != 0) {
                    boostWindow[1] = 1;
                }
                boostWindow[0] = boostWindow[0] - 1;
                if (boostWindow[0] == 0) {
                    if (boostWindow[1] != 0) {
                        (player)->TryJumpWithSpeedIgnoreJumpKey(0x4c00, 16, 0, 1, 0);
                        StartSoundId(SE_OBJ_TRAMPOLINE_JUMP2, &mPos);
                    }
                }
            }
        }
    }
    return TRUE;
}

s32 SpringMushroom::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mDrawer.DrawWithDisplacement(&mDrawPos, mDisplacement);
    return TRUE;
}

s32 SpringMushroom::Release() {
    mLine.RemoveFromList();
    return TRUE;
}
