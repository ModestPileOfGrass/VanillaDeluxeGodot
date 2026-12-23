#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/mover_runner_images.h"

OamSourceEntry gMoverRunnerImage0[1] = {{0x81f000f0, 0xffff0004}};
OamSourceEntry gMoverRunnerImage4[1] = {{0x81f000f0, 0xffff0080}};
OamSourceEntry gMoverRunnerImage1[1] = {{0x81f000f0, 0xffff0008}};
OamSourceEntry gMoverRunnerImage2[1] = {{0x81f000f0, 0xffff0084}};
OamSourceEntry gMoverRunnerImage3[1] = {{0x81f000f0, 0xffff0088}};
OamSourceEntry gMoverRunnerImage5[1] = {{0x81f000f2, 0xffff0000}};
OamSourceEntry gMoverRunnerImage6[1] = {{0x91f000f0, 0xffff0080}};
OamSourceEntry gMoverRunnerImage7[1] = {{0x91f000f0, 0xffff0004}};
OamSourceEntry gMoverRunnerImage8[1] = {{0x91f000f0, 0xffff0008}};
OamSourceEntry gMoverRunnerImage9[1] = {{0x91f000f0, 0xffff0084}};
OamSourceEntry gMoverRunnerImage10[1] = {{0x91f000f0, 0xffff0088}};
OamSourceEntry gMoverRunnerImage18[1] = {{0x81f600f0, 0xffff0084}};
OamSourceEntry gMoverRunnerImage13[1] = {{0x81f000ee, 0xffff0000}};
OamSourceEntry gMoverRunnerImage20[1] = {{0x91ec00f0, 0xffff0084}};
OamSourceEntry gMoverRunnerImage15[3] = {{0x81f040f0, 0x8c}, {0x41f04000, 0xcc}, {0x41f04008, 0xffff00ec}};
OamSourceEntry gMoverRunnerImage11[3] = {{0x81f040f0, 0xc}, {0x41f04000, 0x4c}, {0x41f04008, 0xffff006c}};
OamSourceEntry gMoverRunnerImage12[3] = {{0x41f04007, 0x6c}, {0x81ef40ef, 0x0}, {0x41ef40ff, 0xffff0040}};
OamSourceEntry gMoverRunnerImage19[3] = {{0x91ef40f0, 0x80}, {0x51ef4000, 0xc0}, {0x11fc4008, 0xffff00e4}};
OamSourceEntry gMoverRunnerImage17[3] = {{0x81f340f0, 0x80}, {0x41f34000, 0xc0}, {0x1f64008, 0xffff00e4}};
OamSourceEntry gMoverRunnerImage14[4] = {
    {0x81f140ef, 0x0}, {0x41f140ff, 0x40}, {0x1f84006, 0xed}, {0x80007, 0xffff00ef}};
OamSourceEntry gMoverRunnerImage16[4] = {{0x81f040f1, 0x0}, {0x41f04001, 0x40}, {0x1f80009, 0x6d}, {0x9, 0xffff00ee}};
OamSourceEntry *gMoverRunnerImages[21] = {
    gMoverRunnerImage0,  gMoverRunnerImage1,  gMoverRunnerImage2,  gMoverRunnerImage3,  gMoverRunnerImage4,
    gMoverRunnerImage5,  gMoverRunnerImage6,  gMoverRunnerImage7,  gMoverRunnerImage8,  gMoverRunnerImage9,
    gMoverRunnerImage10, gMoverRunnerImage11, gMoverRunnerImage12, gMoverRunnerImage13, gMoverRunnerImage14,
    gMoverRunnerImage15, gMoverRunnerImage16, gMoverRunnerImage17, gMoverRunnerImage18, gMoverRunnerImage19,
    gMoverRunnerImage20};
