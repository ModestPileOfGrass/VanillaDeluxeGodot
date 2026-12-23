#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/climb_obstacle_entry_lists.h"

OamSourceEntry gObstacle0Entries[1] = {{0x81f800f0, 0xffff0180}};
OamSourceEntry gObstacle1Entries[1] = {{0x81f000f0, 0xffff0183}};
OamSourceEntry gObstacle2Entries[1] = {{0x81f800f0, 0xffff0187}};
OamSourceEntry gObstacle3Entries[1] = {{0x91e800f0, 0xffff0180}};
OamSourceEntry gObstacle4Entries[1] = {{0x91f000f0, 0xffff0183}};
OamSourceEntry gObstacle5Entries[1] = {{0x91e800f0, 0xffff0187}};
OamSourceEntry gObstacle6Entries[1] = {{0x81f800f0, 0xffff1180}};
OamSourceEntry gObstacle7Entries[1] = {{0x81f000f0, 0xffff1183}};
OamSourceEntry gObstacle8Entries[1] = {{0x81f800f0, 0xffff1187}};
OamSourceEntry gObstacle9Entries[1] = {{0x91e800f0, 0xffff1180}};
OamSourceEntry gObstacle10Entries[1] = {{0x91f000f0, 0xffff1183}};
OamSourceEntry gObstacle11Entries[1] = {{0x91e800f0, 0xffff1187}};
OamSourceEntry gObstacle12Entries[1] = {{0x81f800f0, 0xffff2180}};
OamSourceEntry gObstacle13Entries[1] = {{0x81f000f0, 0xffff2183}};
OamSourceEntry gObstacle14Entries[1] = {{0x81f800f0, 0xffff2187}};
OamSourceEntry gObstacle15Entries[1] = {{0x91e800f0, 0xffff2180}};
OamSourceEntry gObstacle16Entries[1] = {{0x91f000f0, 0xffff2183}};
OamSourceEntry gObstacle17Entries[1] = {{0x91e800f0, 0xffff2187}};
OamSourceEntry gObstacle18Entries[1] = {{0x81f800f0, 0xffff3180}};
OamSourceEntry gObstacle19Entries[1] = {{0x81f000f0, 0xffff3183}};
OamSourceEntry gObstacle20Entries[1] = {{0x81f800f0, 0xffff3187}};
OamSourceEntry gObstacle21Entries[1] = {{0x91e800f0, 0xffff3180}};
OamSourceEntry gObstacle22Entries[1] = {{0x91f000f0, 0xffff3183}};
OamSourceEntry gObstacle23Entries[1] = {{0x91e800f0, 0xffff3187}};
OamSourceEntry *gObstacleEntryLists[24] = {
    gObstacle0Entries,  gObstacle1Entries,  gObstacle2Entries,  gObstacle3Entries,  gObstacle4Entries,
    gObstacle5Entries,  gObstacle6Entries,  gObstacle7Entries,  gObstacle8Entries,  gObstacle9Entries,
    gObstacle10Entries, gObstacle11Entries, gObstacle12Entries, gObstacle13Entries, gObstacle14Entries,
    gObstacle15Entries, gObstacle16Entries, gObstacle17Entries, gObstacle18Entries, gObstacle19Entries,
    gObstacle20Entries, gObstacle21Entries, gObstacle22Entries, gObstacle23Entries};
