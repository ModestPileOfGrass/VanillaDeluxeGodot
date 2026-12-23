#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/cell_zero_entries.h"

OamSourceEntry gCellZeroStillEntries[1] = {{0x81f000f0, 0xffff1000}};
OamSourceEntry gCellZeroThirdFrameEntries[1] = {{0x41fc80f0, 0xffff1006}};
CellZeroEntries gCellZeroEntries = {gCellZeroStillEntries, gCellZeroSecondFrameEntries, gCellZeroThirdFrameEntries};
OamSourceEntry gCellZeroSecondFrameEntries[2] = {{0x81f880f0, 0x1004}, {0x400580f0, 0xffff1006}};
