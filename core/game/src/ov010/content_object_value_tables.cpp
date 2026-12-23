#include "ov010/content_object.h"
#include "ov010/content_block.h"
#include "ov010/content_object_value_tables.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"
#include "types.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov000/tile_contact.h"
#include "ov000/tile_contact_find.h"
#include "main/line_attachment.h"
#include "parent_start_and_heap_forwarding.h"
#include "itcm/tile_contact_itcm.h"
#include "ov011/common.h"

const u16 gTileTrailValues[2] = {7, 8};
const u8 gDrawToggleValues[4] = {0, 1, 0, 0};
const s32 gFastRunSpeedByFacing[2] = {0x1600, -5632};
const s32 gRunSpeedByFacing[2] = {0x1000, -4096};
const u16 gTileTrailFrameIndices[4] = {8, 0xa, 9, 0xa};
const u16 gCoinFrameIndices[4] = {0xf, 0x10, 0x11, 0x12};
const u8 gPowerByTableIndex[8] = {1, 2, 3, 4, 5, 0, 0, 0};
const s32 gContentVelocityXBySide[2] = {0x1000, -4096};
const s32 gMotionDirectionOffsetY[4] = {0x8000, 0x8000, 0x10000, 0};
