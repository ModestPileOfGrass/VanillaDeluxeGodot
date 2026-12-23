#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/climb_follower_burst_images.h"

OamSourceEntry gFollowerBurstImage0[1] = {{0x41f800f8, 0xffff01cd}};
OamSourceEntry gFollowerBurstImage1[1] = {{0x41f800f8, 0xffff01d1}};
OamSourceEntry gFollowerBurstImage2[1] = {{0x41f800f8, 0xffff01d3}};
OamSourceEntry gFollowerBurstImage3[1] = {{0x41f800f8, 0xffff01d5}};
OamSourceEntry gFollowerBurstImage4[1] = {{0x41f800f8, 0xffff11cd}};
OamSourceEntry gFollowerBurstImage5[1] = {{0x41f800f8, 0xffff11d1}};
OamSourceEntry gFollowerBurstImage6[1] = {{0x41f800f8, 0xffff11d3}};
OamSourceEntry gFollowerBurstImage7[1] = {{0x41f800f8, 0xffff11d5}};
OamSourceEntry gFollowerBurstImage8[1] = {{0x41f800f8, 0xffff21cd}};
OamSourceEntry gFollowerBurstImage9[1] = {{0x41f800f8, 0xffff21d1}};
OamSourceEntry gFollowerBurstImage10[1] = {{0x41f800f8, 0xffff21d3}};
OamSourceEntry gFollowerBurstImage11[1] = {{0x41f800f8, 0xffff21d5}};
OamSourceEntry gFollowerBurstImage12[1] = {{0x41f800f8, 0xffff31cd}};
OamSourceEntry gFollowerBurstImage13[1] = {{0x41f800f8, 0xffff31d1}};
OamSourceEntry gFollowerBurstImage14[1] = {{0x41f800f8, 0xffff31d3}};
OamSourceEntry gFollowerBurstImage15[1] = {{0x41f800f8, 0xffff31d5}};
OamSourceEntry *gFollowerBurstImages[16] = {
    gFollowerBurstImage0,  gFollowerBurstImage1,  gFollowerBurstImage2,  gFollowerBurstImage3,
    gFollowerBurstImage4,  gFollowerBurstImage5,  gFollowerBurstImage6,  gFollowerBurstImage7,
    gFollowerBurstImage8,  gFollowerBurstImage9,  gFollowerBurstImage10, gFollowerBurstImage11,
    gFollowerBurstImage12, gFollowerBurstImage13, gFollowerBurstImage14, gFollowerBurstImage15};
