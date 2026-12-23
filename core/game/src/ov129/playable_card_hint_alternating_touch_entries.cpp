#include "main/sub_oam_entries.h"
#include "ov129/playable_card_hint_alternating_touch_entries.h"
#include "ov129/multi_draggable_card_scene.h"
#include "types.h"
#include "ov129/common.h"

OamSourceEntry *gPlayableCardHintEntry = gPlayableCardHintEntryArray;
OamSourceEntry gPlayableCardHintEntryArray[1] = {{0x41f800f8, 0xffff209d}};
EntryListTriple gEntryListTriple = {gAlternatingFirstEntries, gAlternatingSecondEntries, gTouchThirdEntries};
OamSourceEntry gAlternatingSecondEntries[4] = {
    {0x81e040f8, 0x118}, {0x800040f8, 0x11c}, {0x81e140f9, 0x2118}, {0x800140f9, 0xffff211c}};
OamSourceEntry gAlternatingFirstEntries[4] = {
    {0x81e040f8, 0x1118}, {0x800040f8, 0x111c}, {0x81e140f9, 0x2118}, {0x800140f9, 0xffff211c}};
OamSourceEntry gTouchThirdEntries[4] = {
    {0x81e800e8, 0x15a}, {0x800880e8, 0x15e}, {0x81e84008, 0x1da}, {0x40080008, 0xffff01de}};
