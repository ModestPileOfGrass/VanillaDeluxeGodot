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
#include "main/halt_screen_and_irq_wait.h"

void PlatformRef::SetPlatform(WavePlatform *platform) {
    mPlatform = platform;
}

void PlatformRef::RequestEndAndClearPlatform() {
    if (mPlatform != NULL) {
        mPlatform->RequestEnd();
        mPlatform = NULL;
    }
}

void PlatformRef::SetPlatformY(s32 newY) {
    if (mPlatform != NULL) {
        mPlatform->mPos.y = newY;
    }
}

void PlatformRef::StartWave() {
    if (mPlatform != NULL) {
        mPlatform->StartWave();
    }
}

void PlatformRef::StartFallAndClearPlatform() {
    if (mPlatform != NULL) {
        mPlatform->SetSecondCurrentFunc(&RiderPlatform::AdvanceFallAndEndIfOutOfBounds, 0);
        mPlatform = NULL;
    }
}

u32 PlatformRef::IsAnyRiderOn() {
    u32 anyFlag = 0;
    if (mPlatform != NULL) {
        anyFlag = mPlatform->IsAnyRiderOn();
    }
    return anyFlag;
}

u8 PlatformRef::IsRiderOn(s32 index) {
    u8 flag = 0;
    if (mPlatform != NULL) {
        flag = mPlatform->mRiderFlags[index];
    }
    return flag;
}

Vector *PlatformRef::GetPlatformPos() {
    Vector *pos = NULL;
    if (mPlatform != NULL) {
        pos = &mPlatform->mPos;
    }
    return pos;
}
