#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dice_scene_upper_row_entries.h"

OamSourceEntry gDiceSceneUpperRowEntry0[2] = {{0x81e040f8, 0x0}, {0x800040f8, 0xffff0004}};
OamSourceEntry gDiceSceneUpperRowEntry2[2] = {{0x81e040f8, 0x80}, {0x800040f8, 0xffff0084}};
OamSourceEntry gDiceSceneUpperRowEntry1[2] = {{0x81e040f8, 0x40}, {0x800040f8, 0xffff0044}};
OamSourceEntry gDiceSceneUpperRowEntry3[2] = {{0x81e040f8, 0xc0}, {0x800040f8, 0xffff00c4}};
OamSourceEntry gDiceSceneUpperRowEntry5[2] = {{0x81e040f8, 0x140}, {0x800040f8, 0xffff0144}};
OamSourceEntry gDiceSceneUpperRowEntry4[2] = {{0x81e040f8, 0x100}, {0x800040f8, 0xffff0104}};
OamSourceEntry *gDiceSceneUpperRowEntries[6] = {gDiceSceneUpperRowEntry0, gDiceSceneUpperRowEntry1,
                                                gDiceSceneUpperRowEntry2, gDiceSceneUpperRowEntry3,
                                                gDiceSceneUpperRowEntry4, gDiceSceneUpperRowEntry5};
