#include "main/sub_oam_entries.h"
#include "ov129/run_marker_sequence_images.h"
#include "ov129/multi_missile_scene.h"
#include "ov129/aim_marker_sequence_entries.h"
#include "types.h"
#include "ov129/multi_missile_scene_entries.h"

FrameSequenceTable gRunMarkerSequenceTable = {gRunMarkerSequenceRows, 4};
OamSourceEntry gRunMarkerSequenceRepeatedImage[5] = {
    {0x11f280f7, 0x30c2}, {0x680f7, 0x30c2}, {0x21f74006, 0x30e3}, {0x1f740f2, 0x30e3}, {0x81f000f0, 0xffff3095}};
OamSourceEntry gRunMarkerSequenceFrame2Image[5] = {
    {0x11f480f7, 0x30c2}, {0x480f7, 0x30c2}, {0x21f74004, 0x30e3}, {0x1f740f4, 0x30e3}, {0x81f000f0, 0xffff3095}};
OamSourceEntry gRunMarkerSequenceFrame0Image[5] = {
    {0x11f080f7, 0x30c2}, {0x880f7, 0x30c2}, {0x21f74008, 0x30e3}, {0x1f740f0, 0x30e3}, {0x81f000f0, 0xffff3095}};
FrameSequenceRow gRunMarkerSequenceRows[4] = {
    gRunMarkerSequenceFrame0Image, 7, 0, gRunMarkerSequenceRepeatedImage, 7, 0,
    gRunMarkerSequenceFrame2Image, 7, 0, gRunMarkerSequenceRepeatedImage, 7, 0};
