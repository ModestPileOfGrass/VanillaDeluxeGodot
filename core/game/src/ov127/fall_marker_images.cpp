#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/fall_marker_images.h"

OamSourceEntry *gFallMarkerImageByImageIndex[3] = {gFallMarkerImageByImageIndex0, gFallMarkerImageByImageIndex1,
                                                   gFallMarkerImageByImageIndex2};
OamSourceEntry gFallMarkerImageByImageIndex1[3] = {{0x401800f8, 0x1a}, {0x81d840f8, 0x0}, {0x81f840f8, 0xffff0004}};
OamSourceEntry gFallMarkerImageByImageIndex0[3] = {{0x401800f8, 0x18}, {0x81d840f8, 0x0}, {0x81f840f8, 0xffff0004}};
OamSourceEntry gFallMarkerImageByImageIndex2[3] = {{0x401800f8, 0x1c}, {0x81d840f8, 0x0}, {0x81f840f8, 0xffff0004}};
