#include "autoload_3/course_tables_rect_entries.h"
#include "ov010/carrying_segment_chain.h"
#include "ov010/slot_shakes.h"
#include "ov010/slot_player_value_tables.h"
#include "ov010/segment_chain.h"
#include "ov010/rotated_strip.h"
#include "ov010/load_idokan_nsbtx_wrapper.h"
#include "main/model_render.h"
#include "ov010/common.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"

BOOL LoadIDokanNsbtxWrapper(void) {
    LoadIDokanNsbtx();
    return TRUE;
}
