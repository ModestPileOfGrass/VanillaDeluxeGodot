#include "main/sub_oam_entries.h"
#include "ov129/local_marker_hand_result_entries.h"
#include "ov129/card_hand_scene_after_lines_entries.h"
#include "types.h"
#include "ov129/common.h"

OamSourceEntry gLocalMarkerEntry1[1] = {{0x1f880f8, 0xffff8255}};
OamSourceEntry gLocalMarkerEntry0[1] = {{0x1f880f8, 0xffff8254}};
OamSourceEntry gLocalMarkerEntry3[1] = {{0x100080f8, 0xffff8255}};
OamSourceEntry gLocalMarkerEntry2[1] = {{0x100080f8, 0xffffd254}};
OamSourceEntry gHandResultEntry3[2] = {{0x41f600f8, 0x114b}, {0x180f8, 0xffff1105}};
OamSourceEntry *gLocalMarkerEntries[4] = {gLocalMarkerEntry0, gLocalMarkerEntry1, gLocalMarkerEntry2,
                                          gLocalMarkerEntry3};
OamSourceEntry gHandResultEntry2[2] = {{0x41f600f8, 0x149}, {0x180f8, 0xffff0104}};
OamSourceEntry gHandResultEntry0[2] = {{0x41f600f8, 0x142}, {0x180f8, 0xffff0102}};
OamSourceEntry gHandResultEntry4[2] = {{0x81e840f8, 0x14d}, {0x400800f8, 0xffff0151}};
OamSourceEntry gHandResultEntry1[2] = {{0x41f600f8, 0x1144}, {0x180f8, 0xffff1103}};
OamSourceEntry *gHandResultEntries[5] = {gHandResultEntry0, gHandResultEntry1, gHandResultEntry2, gHandResultEntry3,
                                         gHandResultEntry4};
