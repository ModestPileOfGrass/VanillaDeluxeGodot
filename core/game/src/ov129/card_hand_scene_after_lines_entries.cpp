#include "main/sub_oam_entries.h"
#include "ov129/card_hand_scene_after_lines_entries.h"
#include "ov129/local_marker_hand_result_entries.h"
#include "types.h"

OamSourceEntry *gAfterLinesEntries = gAfterLinesEntriesArray;
OamSourceEntry gAfterLinesEntriesArray[6] = {{0x484000, 0x10de},   {0x41a84000, 0x10dc}, {0x41c84000, 0x10dc},
                                             {0x40284000, 0x10dc}, {0x40084000, 0x10dc}, {0x41e84000, 0xffff10dc}};
