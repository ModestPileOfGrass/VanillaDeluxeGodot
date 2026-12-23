#include "autoload_3/slot_and_material_texture_state.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/slot_players.h"
#include "ov000/course_scene.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/slot_shakes.h"
#include "ov010/common.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov010/segment_chain.h"
#include "ov010/rotated_strip.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/line_rider.h"
#include "ov011/common.h"

const ChainParams gDefaultChainParams[2] = {{0x8000, 0x4000, 0x4000, 0x30, 0}, {0xa000, 0x2000, 0x4000, 0x12, 0}};
const u32 gNinePartQuadFileIds[5] = {0xc7130618, 0xc7020557, 0xc7030558, 0xc7000555, 0xc7010556};

DirectionFactors gShakeDirections[8] = {{0, 1}, {1, 1}, {1, 0}, {1, -1}, {0, -1}, {-1, -1}, {-1, 0}, {-1, 1}};

u32 gShakePresets[10][6] = {{0, 0x1a00, 0x1a0, 0x1a00, 0x100, 2},    {0, 0x2000, 0x100, 0x1000, 0x100, 2},
                            {0, 0x4000, 0x100, 0x1000, 0x100, 5},    {0, 0x4000, 0x100, 0x1000, 0x100, 0},
                            {0, 0x1a00, 0x1a0, 0x1a00, 0x100, 0},    {0, 0x1000, 0x100, 0x1000, 0x100, 0},
                            {0, 0x4000, 0x80, 0x1000, 0x100, 0},     {0x2000, 1, 0x40, 0x2000, 0x10, 8},
                            {0x2000, 0x1000, 0x40, 0x2000, 0x10, 0}, {0, 0x12000, 0xc0, 0x1000, 0x10, 0}};

void ClearShakesWrapper2(void) {
    ClearShakes();
}

void ClearShakes(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        gShakes[i].mMagnitudeTarget = 0;
        gShakes[i].mMagnitude = 0;
        gSlotShakeOffsetsX[i] = 0;
        gSlotShakeOffsetsY[i] = 0;
    }
}

void UpdateShakes(void) {
    s32 i;
    for (i = 0; i < 2; i++) {
        if (gShakes[i].mMagnitude != 0) {
            s32 magnitudeTarget;
            s32 magnitude;
            s32 bits;
            u32 directionIndex = ((AdvanceRandomAndSetCaller() & 0x7fff) << 3) >> 15;
            magnitudeTarget = gShakes[i].mMagnitudeTarget;
            magnitude = gShakes[i].mMagnitude;
            bits = gShakes[i].mBits;
            if (ApproachTargetValueByFraction(&magnitude, magnitudeTarget, gShakes[i].mEaseFactor,
                                              gShakes[i].mMaxEaseStep, gShakes[i].mMinEaseStep) == 0 &&
                magnitudeTarget == 0) {
                gSlotShakeOffsetsX[i] = 0;
                gSlotShakeOffsetsY[i] = 0;
            } else {
                gSlotShakeOffsetsX[i] = magnitude * gShakeDirections[directionIndex].mFactorX;
                gSlotShakeOffsetsY[i] = magnitude * gShakeDirections[directionIndex].mFactorY;
                if (bits & 8) {
                    gSlotShakeOffsetsX[i] /= 2;
                }
            }
            gShakes[i].mMagnitude = magnitude;
        }
    }
}

void ClearShakesWrapper(void) {
    ClearShakes();
}

void SetShake(s32 slotIndex, Shake *shake) {
    gShakes[slotIndex].mMagnitudeTarget = shake->mMagnitudeTarget;
    gShakes[slotIndex].mMagnitude = shake->mMagnitude;
    gShakes[slotIndex].mEaseFactor = shake->mEaseFactor;
    gShakes[slotIndex].mMaxEaseStep = shake->mMaxEaseStep;
    gShakes[slotIndex].mMinEaseStep = shake->mMinEaseStep;
    gShakes[slotIndex].mBits = shake->mBits;
}

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue) {
    s32 slotIndex;
    for (slotIndex = 0; slotIndex < 2; slotIndex++) {
        SlotPlayer *slotObject = GetObjectBySlot(slotIndex);
        if (slotObject != NULL && matchValue == slotObject->mContainingRectId) {
            StartShake(presetIndex, matchValue, slotIndex, 0);
        }
    }
}

void StartShakeOnSlotAndMatchingOther(s32 presetIndex, u32 matchValue, u32 slotIndex) {
    StartShake(presetIndex, matchValue, slotIndex, 1);
    slotIndex ^= 1;
    SlotPlayer *otherObject = GetObjectBySlot(slotIndex);
    if (otherObject == NULL) {
        return;
    }
    if (matchValue != otherObject->mContainingRectId) {
        return;
    }
    StartShake(presetIndex, matchValue, slotIndex, 0);
}

void StartShake(s32 presetIndex, u32 bitIndex, u32 slotIndex, BOOL applyBits) {
    Shake shake;
    shake.mMagnitudeTarget = gShakePresets[presetIndex][0];
    shake.mMagnitude = gShakePresets[presetIndex][1];
    shake.mEaseFactor = gShakePresets[presetIndex][2];
    shake.mMaxEaseStep = gShakePresets[presetIndex][3];
    shake.mMinEaseStep = gShakePresets[presetIndex][4];
    shake.mBits = gShakePresets[presetIndex][5];
    SetShake((s64) slotIndex & 1, &shake);
    if (applyBits == 0) {
        return;
    }
    if (shake.mBits & SHAKE_BIT_KNOCK_UP) {
        gCourseSceneFlags |= 0x10 << (slotIndex & 1);
        gShakeKnockUpRectMasks[slotIndex & 1] |= 1 << bitIndex;
    }
    if (shake.mBits & SHAKE_BIT_NUDGE_LIGHT) {
        gCourseSceneFlags |= 0x40;
        gShakeNudgeRectMask |= 1 << bitIndex;
    }
    if (shake.mBits & SHAKE_BIT_NUDGE_HEAVY) {
        gCourseSceneFlags |= 0x80;
        gShakeNudgeRectMask |= 1 << bitIndex;
    }
}

void LoadNinePartQuadFiles(void) {
    const u32 *idCursor = gNinePartQuadFileIds;
    const u32 *idEnd = gNinePartQuadFileIds + 5;
    u8 compression = 0;
    do {
        AcquireHeapFileInActiveSlots(*idCursor, compression);
        idCursor++;
    } while (idCursor < idEnd);
}

BOOL NinePartQuad::TryLocateAllTextures() {
    TextureHolder *holdersEnd = mTextureParts + 5;
    const u32 *idCursor = gNinePartQuadFileIds;
    TextureHolder *holder = mTextureParts;
    do {
        if (holder->LocateTexture(FindSlotFileData(*idCursor)) == 0) {
            return FALSE;
        }
        holder++;
        idCursor++;
    } while (holder < holdersEnd);
    return TRUE;
}

Shake gShakes[2];
s32 gSlotShakeOffsetsX[2];
s32 gSlotShakeOffsetsY[2];
