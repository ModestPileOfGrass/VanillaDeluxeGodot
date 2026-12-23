#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/cell_one_touches_remaining_entries.h"

OamSourceEntry gCellOneStillEntries[1] = {{0x81f000f0, 0xffff1007}};
OamSourceEntry gCellOneThirdFrameEntries[1] = {{0x41fc80f0, 0xffff1006}};
CellOneEntries gCellOneEntries = {gCellOneStillEntries, gCellOneSecondFrameEntries, gCellOneThirdFrameEntries};
OamSourceEntry gTouchesRemaining4Entries[2] = {{0x41f800f0, 0x14}, {0xc1f080e0, 0xffff001c}};
OamSourceEntry gTouchesRemaining3Entries[2] = {{0x41f800f0, 0x12}, {0xc1f080e0, 0xffff001c}};
OamSourceEntry gTouchesRemaining2Entries[2] = {{0x41f800f0, 0x10}, {0xc1f080e0, 0xffff001c}};
OamSourceEntry gTouchesRemaining0Entries[2] = {{0x41f800f0, 0xd}, {0xc1f080e0, 0xffff001c}};
OamSourceEntry gCellOneSecondFrameEntries[2] = {{0x81f880f0, 0x100b}, {0x400580f0, 0xffff1006}};
OamSourceEntry gTouchesRemaining1Entries[2] = {{0x1fc80f0, 0xf}, {0xc1f080e0, 0xffff001c}};
OamSourceEntry *gTouchesRemainingEntries[5] = {gTouchesRemaining0Entries, gTouchesRemaining1Entries,
                                               gTouchesRemaining2Entries, gTouchesRemaining3Entries,
                                               gTouchesRemaining4Entries};
