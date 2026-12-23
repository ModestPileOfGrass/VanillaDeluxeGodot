#include "ov010/coin.h"
#include "ov010/rotating_platform.h"
#include "ov010/scrolling_quad_grid.h"
#include "ov010/cross_watcher.h"
#include "ov010/slot_zoom.h"
#include "ov000/tile_contact_find.h"
#include "types.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov010/course_camera.h"
#include "ov010/model_object.h"
#include "ov010/animated_model_object.h"
#include "ov010/bulge_curve_strip.h"
#include "ov010/transient.h"
#include "render_object_resources_5.h"
#include "ov010/slot_player.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "ov000/reactive_object.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov010/vertical_quad_mover.h"
#include "ov010/nine_part_quad_object.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/common.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_player_value_tables.h"
#include "main/model_render.h"
#include "main/file_slot_loading.h"
#include "ov010/three_part_quad.h"
#include "ov010/rotated_strip.h"
#include "ov012/s_flag.h"
#include "ov012/tile_follower_platform.h"
#include "ov010/tile_follower.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "heap_block_free_and_resize.h"
#include "angle.h"

BOOL LoadFileAndResetNextZIndex(void) {
    LoadFileById(0xc70b0596);
    return ResetNextZIndex();
}

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

BOOL ThreePartQuadObject::TryCreateModelsOrLocateTexture() {
    return mThreePartQuad.TryLocateTextureById(0xc70b0596);
}

s32 ThreePartQuadObject::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return 0;
    }
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    return ZIndexReactiveObject::TryInitOnCreate();
}

void ThreePartQuadObject::ResetScale() {
    mScaleValue = 0;
    mAmplitude = 0x1000;
    mWaveAngle = 0;
    mScaleState = 0;
}

void ThreePartQuadObject::AdvanceScale() {
    u8 state = mScaleState;
    if (state == 1) {
        s32 amplitudeBefore = mAmplitude;
        s32 amplitude = amplitudeBefore - ((amplitudeBefore >> 4) + 0x80);
        if (amplitude < 0) {
            amplitude = 0;
        }
        s32 scaleValue;
        if (amplitude == 0) {
            mScaleState = 2;
            scaleValue = 0x1000;
        } else {
            u16 newAngle = mWaveAngle + 0x1000;
            mWaveAngle = newAngle;
            scaleValue = 0x1000;
            scaleValue -= (s32) ((s64) amplitude * FX_SinCosTable_[(newAngle >> 4 << 1) + 1] + 0x800 >> 12);
        }
        mAmplitude = amplitude;
        mScaleValue = scaleValue;
        mThreePartQuad.SetScale(scaleValue);
    } else if (state == 3) {
        s32 shrunkValue = mScaleValue - 0x1c0;
        if (shrunkValue <= 0x200) {
            shrunkValue = 0;
            mScaleState = 0;
        }
        mScaleValue = shrunkValue;
        mThreePartQuad.SetScale(shrunkValue);
    }
}

void ThreePartQuadObject::StartScaleWave() {
    mScaleValue = 0;
    mAmplitude = 0x1000;
    mWaveAngle = ANGLE_EIGHTH_TURN;
    mScaleState = 1;
}

void ThreePartQuadObject::StartScaleShrink() {
    if (mScaleValue != 0) {
        mScaleState = 3;
    } else {
        mScaleState = 0;
    }
}

void ThreePartQuadObject::SetScaleFull() {
    mScaleValue = 0x1000;
    mThreePartQuad.SetScale(0x1000);
    mScaleState = 2;
}

// PORT: inline and always written, because other files define an inline copy too.
__attribute__((used)) inline ThreePartQuadObject::~ThreePartQuadObject() {}

LoadedFile *LoadFileById(u32 fileId) {
    return AcquireHeapFileInActiveSlots(fileId, 0);
}
