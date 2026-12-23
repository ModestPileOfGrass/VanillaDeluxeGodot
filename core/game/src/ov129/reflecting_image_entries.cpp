#include "main/sub_oam_entries.h"
#include "ov129/reflecting_image_entries.h"
#include "ov129/multi_roamer_trap_scene.h"
#include "ov129/extra_entries_by_image_index.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"
#include "ov129/entries_and_counters.h"
#include "main/common.h"
#include "main/byte_exchange.h"
#include "ov127/upper_entry_records.h"

OamSourceEntry *gReflectingImageEntriesPointer = gReflectingImageEntries;
OamSourceEntry gReflectingImageEntries[4] = {
    {0xe1c00800, 0x7000}, {0xf0000800, 0x7000}, {0xd00008c0, 0x7000}, {0xc1c008c0, 0xffff7000}};
