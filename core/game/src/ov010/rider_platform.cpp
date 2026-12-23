#include "ov010/model_projectile_fourth_kind_model.h"
#include "ov010/model_projectile_bone_0_kind_model.h"
#include "ov010/model_projectile.h"
#include "ov010/countdown_timer.h"
#include "ov010/bare_reactive_object.h"
#include "ov000/reactive_object.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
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
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/rider_platform.h"
#include "ov010/platform_ref.h"
#include "ov010/load_three_part_quad_texture_file.h"
#include "ov010/common.h"
#include "ov010/rider_platform_riders.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "func_step.h"

ProcessKindRecord gWavePlatformRecord = {{CreateWavePlatform, 0xb0, 0xd7}, LoadThreePartQuadTextureFile};

inline RiderPlatform::~RiderPlatform() {}

Process *CreateWavePlatform(void) {
    return new WavePlatform();
}

s32 RiderPlatform::SetSecondCurrentFunc(RiderPlatformFn newFunc, s32 argument) {
    if (mSecondCurrentFunc != newFunc) {
        if (mSecondCurrentFunc != 0) {
            mSecondCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mSecondCurrentFunc)(argument);
        }
        mSecondCurrentFunc = newFunc;
        mSecondCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mSecondCurrentFunc)(argument);
    }
    return 1;
}

void RiderPlatform::AdvanceSecondCurrentFunc(s32 argument) {
    (this->*mSecondCurrentFunc)(argument);
}

void RiderPlatform::UpdateAngleFromWave() {
    s32 sineValue;
    s16 waveAngle = mWaveAngle;
    s16 amplitude = mWaveAmplitude;
    sineValue = FX_SinIdx((u16) waveAngle);
    sineValue = (s32) sineValue;
    mRotation.mAngleZ = sineValue * amplitude >> 12;
    mWaveAngle = waveAngle + 0x1200;
    amplitude = amplitude - (s16) ((amplitude >> 2) + 4);
    if (amplitude < 0) {
        amplitude = 0;
    }
    mWaveAmplitude = amplitude;
}

s32 RiderPlatform::AdvanceFirstStepOnly(s32 funcArgument) {
    if (mSecondCurrentFuncStep == FUNC_STEP_ENTER) {
        mSecondCurrentFuncStep++;
    }
    return 1;
}

s32 RiderPlatform::AdvanceFallAndEndIfOutOfBounds(s32 funcArgument) {
    if (mSecondCurrentFuncStep == FUNC_STEP_ENTER) {
        mSecondCurrentFuncStep++;
        mVelocity.x = 0;
        mVelocity.y = 0;
        mVelocity.z = 0;
        mTargetVelocity.x = 0;
        mTargetVelocity.y = -0x2800;
        mTargetVelocity.z = 0;
        mVerticalAcceleration = -0x200;
    } else if (mSecondCurrentFuncStep != FUNC_STEP_EXIT) {
        AdvanceVelocityY();
        AdvancePositionByAngle();
        RequestEndIfOutOfBounds(0);
    }
    return 1;
}

s32 WavePlatform::TryInitOnCreate() {
    if (RiderPlatform::TryInitOnCreate() == 0) {
        return 0;
    }
    mWaveAngle = 0;
    mWaveAmplitude = 0;
    UpdateAngleFromWave();
    mSecondCurrentFunc = 0;
    SetSecondCurrentFunc(&RiderPlatform::AdvanceFirstStepOnly, 0);
    return 1;
}

BOOL WavePlatform::AdvanceNormalState() {
    UpdateAngleFromWave();
    AdvanceSecondCurrentFunc(0);
    RiderPlatform::AdvanceNormalState();
    return TRUE;
}

void RiderPlatform::StartWave() {
    if (mWaveAmplitude != 0) {
        return;
    }
    mWaveAngle = (((u32) mRiderOffsetSum >> 31) << 15) + 0x8000;
    mWaveAmplitude = 0x500;
}
