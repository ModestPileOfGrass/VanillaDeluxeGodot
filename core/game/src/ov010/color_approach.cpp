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

ColorApproach::ColorApproach() {
    mChannels[0] = 0;
    mChannels[1] = 0;
    mChannels[2] = 0;
    mTargetChannels[0] = -1;
    mTargetChannels[1] = -1;
    mTargetChannels[2] = -1;
    mTargetChannels[0] = -1;
    mTargetChannels[1] = -1;
    mTargetChannels[2] = -1;
}

ColorApproach::~ColorApproach() {}

s16 ColorApproach::ApproachChannel(s16 *channel, s16 target, s16 step) {
    *channel = *channel + step;
    if (step < 0) {
        if (*channel < target) {
            *channel = target;
        }
    } else if (step > 0) {
        if (*channel > target) {
            *channel = target;
        }
    }
    s32 remaining = target - *channel;
    if (remaining < 0) {
        remaining = -remaining;
    }
    return remaining;
}

BOOL ColorApproach::ApproachColor(s32 color, s32 stepFraction) {
    s16 lowChannel = (color & 0x1f) << 8;
    s16 middleChannel = ((color & 0x3e0) >> 5) << 8;
    s16 highChannel = ((color & 0x7c00) >> 10) << 8;
    if (mTargetChannels[0] != lowChannel || mTargetChannels[1] != middleChannel || mTargetChannels[2] != highChannel) {
        mChannelPerCall[0] = stepFraction * (lowChannel - mChannels[0]) >> 8;
        mChannelPerCall[1] = stepFraction * (middleChannel - mChannels[1]) >> 8;
        mChannelPerCall[2] = stepFraction * (highChannel - mChannels[2]) >> 8;
    }
    mTargetChannels[0] = lowChannel;
    mTargetChannels[1] = middleChannel;
    mTargetChannels[2] = highChannel;
    s16 lowRemaining = ApproachChannel(&mChannels[0], mTargetChannels[0], mChannelPerCall[0]);
    s16 middleRemaining = ApproachChannel(&mChannels[1], mTargetChannels[1], mChannelPerCall[1]);
    s16 highRemaining = ApproachChannel(&mChannels[2], mTargetChannels[2], mChannelPerCall[2]);
    if (lowRemaining == 0 && middleRemaining == 0 && highRemaining == 0) {
        return TRUE;
    }
    return FALSE;
}
