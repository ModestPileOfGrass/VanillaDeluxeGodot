#include "ov010/model_projectile.h"
#include "ov010/transient.h"
#include "types.h"
#include "ov010/common.h"
#include "ov010/frame_cycles.h"
#include "main/sound_requests.h"
#include "main/frame_counter.h"
#include "ov000/reactive_object.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "ov010/projectile.h"
#include "ov010/goomba.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov010/koopa_troopa.h"

u8 gCycleFrames;
u8 gHoldTimer;
u8 gQuarterFrameIndex;
u8 gQuarterTimer;
u8 gCycleFrameIndex;
u8 gHoldFrameIndex;

Rotation gSpinRotation;
Rotation gQuarterRotation;

const u8 gHoldFrameCounts[4] = {0x32, 6, 6, 6};
const u8 gQuarterFrameCounts[4] = {0xc, 8, 8, 8};

FrameCycles::FrameCycles() {
    gSpinRotation.mAngleX = 0;
    gSpinRotation.mAngleY = 0;
    gSpinRotation.mAngleZ = 0;
    gCycleFrames = 0;
    gCycleFrameIndex = 0;
    gQuarterRotation.mAngleX = 0;
    gQuarterRotation.mAngleY = 0;
    gQuarterRotation.mAngleZ = 0;
    gQuarterFrameIndex = 0;
    gQuarterTimer = 12;
    gHoldFrameIndex = 0;
    gHoldTimer = 50;
}

FrameCycles::~FrameCycles() {}

BOOL UpdateFrameCycles(void) {
    gCycleFrameIndex = (u32) gCycleFrames >> 3;
    if (gCycleFrameIndex >= 4) {
        gCycleFrameIndex = gCycleFrameIndex - 4;
    }
    gSpinRotation.mAngleY = gCycleFrames << 10;
    gCycleFrames++;
    if (gCycleFrames >= 0x40) {
        gCycleFrames = 0;
    }
    gQuarterTimer = gQuarterTimer - 1;
    if (gQuarterTimer == 0) {
        gQuarterFrameIndex = gQuarterFrameIndex + 1;
        if (gQuarterFrameIndex >= 4) {
            gQuarterFrameIndex = 0;
            gQuarterRotation.mAngleY = gQuarterRotation.mAngleY + 0x3fff;
            gQuarterRotation.mAngleY = gQuarterRotation.mAngleY & 0xc000;
        }
        gQuarterTimer = gQuarterFrameCounts[gQuarterFrameIndex];
    }
    if (gQuarterFrameIndex != 0) {
        gQuarterRotation.mAngleY = gQuarterRotation.mAngleY + 0x2aa;
    }
    gHoldTimer = gHoldTimer - 1;
    if (gHoldTimer == 0) {
        gHoldFrameIndex = gHoldFrameIndex + 1;
        if (gHoldFrameIndex >= 4) {
            gHoldFrameIndex = 0;
        }
        gHoldTimer = gHoldFrameCounts[gHoldFrameIndex];
    }
    return TRUE;
}
