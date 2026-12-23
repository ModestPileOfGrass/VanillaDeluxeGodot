#include "main/sub_oam_entries.h"
#include "ov129/board_eliminated_row_entries.h"
#include "ov129/board_banner_entries.h"
#include "ov129/board_queue_kind_elimination_drop_frame_images.h"
#include "ov129/board_drop_shadow_entry.h"
#include "types.h"

OamSourceEntry *gEliminatedRowImage = gEliminatedRowEntries;
OamSourceEntry gEliminatedRowEntries[3] = {{0x81d040f8, 0x140}, {0x81f040f8, 0x144}, {0x801040f8, 0xffff0148}};
