#include "main/sub_oam_entries.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_piece_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"
#include "ov129/multi_roamer_trap_scene.h"
#include "ov129/reflecting_image_entries.h"
#include "ov129/extra_entries_by_image_index.h"
#include "ov129/multi_dragged_actor_scene.h"

OamSourceEntry gContactSparkImage2[1] = {{0x41f800f8, 0xffff5117}};
OamSourceEntry gContactSparkImage0[1] = {{0x41f800f8, 0xffff5113}};
OamSourceEntry gContactSparkImage1[1] = {{0x41f800f8, 0xffff5115}};
OamSourceEntry *gContactSparkImages[3] = {gContactSparkImage0, gContactSparkImage1, gContactSparkImage2};
OamSourceEntry gRoamerBurstImage6[2] = {{0x51fa00f8, 0x14e}, {0x11f280f8, 0xffff0150}};
OamSourceEntry gRoamerBurstImage13[2] = {{0x41f600f8, 0x14e}, {0x680f8, 0xffff0150}};
OamSourceEntry gRoamerBurstImage8[3] = {{0x51f800f8, 0x551}, {0x11f100fd, 0x193}, {0x100500fc, 0xffff0992}};
OamSourceEntry gRoamerBurstImage9[3] = {{0x51f800f8, 0x551}, {0x31f200fc, 0x173}, {0x300500fe, 0xffff0991}};
OamSourceEntry gRoamerBurstImage1[3] = {{0x41f800f8, 0x551}, {0x700fd, 0x193}, {0x1f300fc, 0xffff0992}};
OamSourceEntry gRoamerBurstImage2[3] = {{0x41f800f8, 0x551}, {0x200600fc, 0x173}, {0x21f300fe, 0xffff0991}};
OamSourceEntry gRoamerBurstImage7[3] = {{0x51f800f8, 0x551}, {0x11f100fd, 0x193}, {0x100500fc, 0xffff0992}};
OamSourceEntry gRoamerBurstImage0[3] = {{0x41f800f8, 0x551}, {0x600fc, 0x173}, {0x1f300fb, 0xffff0991}};
OamSourceEntry gRoamerBurstImage4[4] = {
    {0x1f90001, 0x190}, {0x41f800f8, 0x551}, {0x700fd, 0x193}, {0x1f300fc, 0xffff0992}};
OamSourceEntry gRoamerBurstImage11[4] = {
    {0x11ff0001, 0x190}, {0x51f800f8, 0x551}, {0x11f100fd, 0x193}, {0x100500fc, 0xffff0992}};
OamSourceEntry gRoamerBurstImage5[4] = {
    {0x1f90001, 0x190}, {0x41f800f8, 0x551}, {0x200600fc, 0x173}, {0x21f300fe, 0xffff0991}};
OamSourceEntry gRoamerBurstImage12[4] = {
    {0x11ff0001, 0x190}, {0x51f800f8, 0x551}, {0x31f200fc, 0x173}, {0x300500fe, 0xffff0991}};
OamSourceEntry gRoamerBurstImage3[4] = {
    {0x1f90001, 0x190}, {0x41f800f8, 0x551}, {0x600fc, 0x173}, {0x1f300fb, 0xffff0991}};
OamSourceEntry gRoamerBurstImage10[4] = {
    {0x11ff0001, 0x190}, {0x51f800f8, 0x551}, {0x11f200fc, 0x173}, {0x100500fb, 0xffff0991}};
OamSourceEntry *gRoamerBurstImages[14] = {
    gRoamerBurstImage0,  gRoamerBurstImage1,  gRoamerBurstImage2,  gRoamerBurstImage3, gRoamerBurstImage4,
    gRoamerBurstImage5,  gRoamerBurstImage6,  gRoamerBurstImage7,  gRoamerBurstImage8, gRoamerBurstImage9,
    gRoamerBurstImage10, gRoamerBurstImage11, gRoamerBurstImage12, gRoamerBurstImage13};
