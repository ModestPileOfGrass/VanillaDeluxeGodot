#include "main/sub_oam_entries.h"
#include "ov129/card_hand_scene_player_entry.h"
#include "ov129/common.h"

OamSourceEntry *gCardHandPlayerEntryPointer = gCardHandPlayerEntry;
OamSourceEntry gCardHandPlayerEntry[4] = {
    {0x81fc40f8, 0x1d1}, {0x801c40f8, 0x1d5}, {0x81c340f8, 0x191}, {0x81e340f8, 0xffff0195}};
