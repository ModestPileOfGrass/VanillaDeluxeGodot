#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/touch_counter_beside_number_entries.h"

OamSourceEntry *gTouchCounterBesideNumberEntries[2] = {gTouchCounterBesideNumberEntries0,
                                                       gTouchCounterBesideNumberEntries1};
OamSourceEntry gTouchCounterBesideNumberEntries0[4] = {
    {0x81c040f8, 0x80}, {0x81e040f8, 0x84}, {0x800040f8, 0x88}, {0x802040f8, 0xffff008c}};
OamSourceEntry gTouchCounterBesideNumberEntries1[4] = {
    {0x81c040f8, 0xc0}, {0x81e040f8, 0xc4}, {0x800040f8, 0xc8}, {0x802040f8, 0xffff00cc}};
