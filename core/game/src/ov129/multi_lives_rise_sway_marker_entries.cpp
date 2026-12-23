#include "main/sub_oam_entries.h"
#include "ov129/multi_lives_rise_sway_marker_entries.h"
#include "ov129/common.h"

OamSourceEntry gRiseSwayMarkerEntry3[2] = {{0x81e040f8, 0x0}, {0x800040f8, 0xffff0004}};
OamSourceEntry *gRiseSwayMarkerEntries[4] = {gRiseSwayMarkerEntry0, gRiseSwayMarkerEntry1, gRiseSwayMarkerEntry2,
                                             gRiseSwayMarkerEntry3};
OamSourceEntry gRiseSwayMarkerEntry1[3] = {{0x401800f8, 0x1a}, {0x81d840f8, 0x0}, {0x81f840f8, 0xffff0004}};
OamSourceEntry gRiseSwayMarkerEntry2[3] = {{0x401800f8, 0x1c}, {0x81d840f8, 0x0}, {0x81f840f8, 0xffff0004}};
OamSourceEntry gRiseSwayMarkerEntry0[3] = {{0x401800f8, 0x18}, {0x81d840f8, 0x0}, {0x81f840f8, 0xffff0004}};
