#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/climb_decor_marker_entries.h"

OamSourceEntry *gDecorEntriesPointer = gDecorEntries;
OamSourceEntry gMarkerTable4Entries[1] = {{0x41f800f8, 0xffff8256}};
OamSourceEntry gDecorEntries[1] = {{0xc1e98000, 0xffff411c}};
OamSourceEntry gMarkerTable2Entries[2] = {{0x41fb00f8, 0x8200}, {0x41f300f8, 0xffff820b}};
OamSourceEntry gMarkerTable0Entries[2] = {{0x41fd00f8, 0xa240}, {0x41f300f8, 0xffffa20b}};
OamSourceEntry gMarkerTable1Entries[2] = {{0x41fb00f8, 0xb242}, {0x41f300f8, 0xffffb20b}};
OamSourceEntry gMarkerTable3Entries[2] = {{0x41fc00f8, 0xc202}, {0x41f300f8, 0xffffc20b}};
OamSourceEntry *gMarkerEntryTables[5] = {gMarkerTable0Entries, gMarkerTable1Entries, gMarkerTable2Entries,
                                         gMarkerTable3Entries, gMarkerTable4Entries};
u8 gMicLimitLevel[28] = {1};
