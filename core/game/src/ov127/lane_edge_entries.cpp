#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/lane_edge_entries.h"

OamSourceEntry *gLaneEdgeEntriesPtr = gLaneEdgeEntries;
OamSourceEntry gLaneEdgeEntries[4] = {{0x81f480ec, 0x17}, {0x400480ec, 0x19}, {0x1f4400c, 0x1a}, {0x4000c, 0xffff001c}};
