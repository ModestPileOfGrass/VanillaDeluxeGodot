#include "main/sub_oam_entries.h"
#include "ov129/board_drop_shadow_entry.h"
#include "ov129/board_banner_entries.h"
#include "ov129/board_eliminated_row_entries.h"
#include "ov129/board_queue_kind_elimination_drop_frame_images.h"
#include "types.h"

OamSourceEntry *gDropShadowImage = gDropShadowEntry;
OamSourceEntry gDropShadowEntry[1] = {{0x41f800f8, 0xffff0054}};
