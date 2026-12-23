#include "main/sub_oam_entries.h"
#include "ov129/aim_marker_sequence_entries.h"
#include "ov129/multi_missile_scene.h"
#include "ov129/run_marker_sequence_images.h"
#include "types.h"
#include "ov129/multi_missile_scene_entries.h"

OamSourceEntry gAimMarkerEntry0[1] = {{0x41f800f8, 0xffff30a3}};
OamSourceEntry gAimMarkerEntry1[1] = {{0x41f800f8, 0xffff20a3}};
FrameSequenceTable gAimMarkerSequenceTable = {gAimMarkerRows, 2};
FrameSequenceRow gAimMarkerRows[2] = {gAimMarkerEntry0, 8, 0, gAimMarkerEntry1, 8, 0};
