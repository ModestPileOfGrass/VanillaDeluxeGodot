#include "main/sub_oam_entries.h"
#include "ov129/board_banner_entries.h"
#include "ov129/board_eliminated_row_entries.h"
#include "ov129/board_queue_kind_elimination_drop_frame_images.h"
#include "ov129/board_drop_shadow_entry.h"
#include "types.h"

OamSourceEntry *gBannerImage = gBannerEntries;
OamSourceEntry gBannerEntries[3] = {{0xc1b040e8, 0x180}, {0xc1f040e8, 0x188}, {0x803000e8, 0xffff0190}};
