#include "ov009/slot_world_status_oam_entries.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/view_bounds_checks.h"

OamSourceEntry gSubCanvasSettledSourceEntries[1] = {{0x41f800f8, 0xffff0000}};
OamSourceEntry gIndicatorSourceEntries[1] = {{0x81f000f0, 0xffff00fa}};
OamSourceEntry gSlotStatusSourceEntry0[1] = {{0x41f800f8, 0xffff20b6}};
OamSourceEntry gSlotWorldSourceEntry2[2] = {{0x8000, 0x8}, {0x18001, 0xffff0008}};
OamSourceEntry gSlotStatusSourceEntry1[2] = {{0x41ff00f8, 0x20b6}, {0x41f100f8, 0xffff20b6}};
OamSourceEntry gSlotWorldSourceEntry7[2] = {{0x8000, 0x12}, {0x18001, 0xffff0012}};
OamSourceEntry gSlotWorldSourceEntry5[2] = {{0x8000, 0xe}, {0x18001, 0xffff000e}};
OamSourceEntry gSlotWorldSourceEntry4[2] = {{0x8000, 0xc}, {0x18001, 0xffff000c}};
OamSourceEntry gSlotWorldSourceEntry3[2] = {{0x8000, 0xa}, {0x18001, 0xffff000a}};
OamSourceEntry gSlotWorldSourceEntry0[2] = {{0x8000, 0x4}, {0x18001, 0xffff0004}};
OamSourceEntry gSlotWorldSourceEntry1[2] = {{0x8000, 0x6}, {0x18001, 0xffff0006}};
OamSourceEntry gSlotWorldSourceEntry6[2] = {{0x8000, 0x10}, {0x18001, 0xffff0010}};
OamSourceEntry gSlotStatusSourceEntry2[3] = {{0x41ff00ff, 0x20b6}, {0x41f100ff, 0x20b6}, {0x41f800f1, 0xffff20b6}};
