#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/climb_marker_entry_lists.h"

OamSourceEntry gMarker0Entries[1] = {{0x61f800f8, 0xffff01cb}};
OamSourceEntry gMarker1Entries[1] = {{0x61f800f8, 0xffff11cb}};
OamSourceEntry gMarker2Entries[1] = {{0x61f800f8, 0xffff21cb}};
OamSourceEntry gMarker3Entries[1] = {{0x61f800f8, 0xffff31cb}};
OamSourceEntry *gMarkerEntryLists[4] = {gMarker0Entries, gMarker1Entries, gMarker2Entries, gMarker3Entries};
