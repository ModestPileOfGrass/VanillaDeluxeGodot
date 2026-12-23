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
#include "timing.h"

ProcessKindRecord gCountdownTimerRecord = {{CreateCountdownTimer, 0x13, 0x1a}, 0};

Process *CreateCountdownTimer(void) {
    return new CountdownTimer();
}

s32 CountdownTimer::TryInitOnCreate() {
    if ((mCreationParam & 0xf) == 0) {
        mTimer = 200;
    } else {
        mTimer = 0x200;
    }
    return 1;
}

s32 CountdownTimer::AdvanceOnExecute() {
    if (mTimer != 0) {
        mTimer = mTimer - 1;
    }
    return 1;
}

s32 CountdownTimer::DrawObject() {
    return 1;
}

void CountdownTimer::NotifyEndRequested() {}

s32 CountdownTimer::Release() {
    return 1;
}
