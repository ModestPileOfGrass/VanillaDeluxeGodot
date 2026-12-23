#include "main/sub_oam_entries.h"
#include "ov129/board_cell_switch_images.h"
#include "ov129/board_scene.h"
#include "types.h"

FrameSequenceTable gCellSwitchImage = {gCellSwitchImageRows, 6};
OamSourceEntry gCellSwitchImage4Entries[2] = {{0x1f300f8, 0x209f}, {0x10001, 0xffff209f}};
OamSourceEntry gCellSwitchImage3Entries[3] = {{0x1fc0003, 0x20be}, {0x1fe00f4, 0x209f}, {0x1f100fb, 0xffff209e}};
OamSourceEntry gCellSwitchImage2Entries[4] = {
    {0x1f800ef, 0x20be}, {0x1fe00f5, 0x20bf}, {0x1f200fd, 0x209f}, {0x1fb0006, 0xffff209e}};
OamSourceEntry gCellSwitchImage0Entries[4] = {
    {0x200fe, 0x20be}, {0x1fa0007, 0x20bf}, {0x1f100fe, 0x209f}, {0x1f900f5, 0xffff209e}};
OamSourceEntry gCellSwitchImage1Entries[5] = {
    {0x500f8, 0x209e}, {0x1f60009, 0x20be}, {0x1fc00f3, 0x209f}, {0x30003, 0x20bf}, {0x1f200f7, 0xffff209e}};
FrameSequenceRow gCellSwitchImageRows[6] = {gCellSwitchImage0Entries,
                                            4,
                                            0,
                                            gCellSwitchImage1Entries,
                                            4,
                                            0,
                                            gCellSwitchImage2Entries,
                                            4,
                                            0,
                                            gCellSwitchImage3Entries,
                                            4,
                                            0,
                                            gCellSwitchImage4Entries,
                                            4,
                                            0,
                                            0,
                                            4,
                                            0};
