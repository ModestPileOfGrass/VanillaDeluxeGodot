#include "main/sub_oam_entries.h"
#include "ov129/paddle_ball_shadow_entries.h"
#include "ov129/common.h"

OamSourceEntry *gShadowEntry = gShadowEntryArray;
OamSourceEntry gBallImage33[1] = {{0x81f440f8, 0xffff00c8}};
OamSourceEntry gBallImage34[1] = {{0x81f440f8, 0xffff20c8}};
OamSourceEntry gBallImage40[1] = {{0x2000f8, 0xffff0111}};
OamSourceEntry gBallImage31[1] = {{0x81f000e8, 0xffff0084}};
OamSourceEntry gBallImage36[1] = {{0x81f840f8, 0xffff2088}};
OamSourceEntry gBallImage35[1] = {{0x81f840f8, 0xffff0088}};
OamSourceEntry gBallImage32[1] = {{0x81f000e8, 0xffff2084}};
OamSourceEntry gShadowEntryArray[1] = {{0x41f800f8, 0xffff0100}};
OamSourceEntry gBallImage39[1] = {{0x1fc40ff, 0xffff00ac}};
OamSourceEntry gBallImage30[1] = {{0x81f000e8, 0xffff2080}};
OamSourceEntry gBallImage29[1] = {{0x81f000e8, 0xffff0080}};
OamSourceEntry gBallImage38[2] = {{0x1f940ff, 0x208c}, {0x900ff, 0xffff208e}};
OamSourceEntry gBallImage41[2] = {{0x11f880fc, 0x3141}, {0x80fc, 0xffff3141}};
OamSourceEntry gBallImage42[2] = {{0x91f080f2, 0x316e}, {0x800080f2, 0xffff316e}};
OamSourceEntry gBallImage37[2] = {{0x1f940ff, 0x8c}, {0x900ff, 0xffff008e}};
OamSourceEntry gBallImage46[4] = {
    {0x71e6000f, 0x3142}, {0x51e600ed, 0x3142}, {0x600a000f, 0x3142}, {0x400a00ed, 0xffff3142}};
OamSourceEntry gBallImage47[4] = {
    {0x31e4001c, 0x3162}, {0x11e400ec, 0x3162}, {0x2014001c, 0x3162}, {0x1400ec, 0xffff3162}};
OamSourceEntry gBallImage28[6] = {{0x1f400fe, 0x2145},  {0x1f60000, 0x2145}, {0x300ff, 0x2145},
                                  {0x41f800eb, 0x2000}, {0x1f840fb, 0x2040}, {0x81f040f8, 0xffff20c8}};
OamSourceEntry gBallImage27[6] = {{0x1f400fe, 0x145}, {0x1f60000, 0x145}, {0x300ff, 0x145},
                                  {0x41f800eb, 0x0},  {0x1f840fb, 0x40},  {0x81f040f8, 0xffff00c8}};
OamSourceEntry gBallImage24[9] = {{0x800f4, 0x3145}, {0x1f100f4, 0x3145}, {0x1fc0003, 0x3145},
                                  {0x600fb, 0x3146}, {0x1f900ff, 0x3146}, {0x1f00000, 0x3145},
                                  {0x40000, 0x3144}, {0x81f880e8, 0x0},   {0x1f600f8, 0xffff3144}};
OamSourceEntry gBallImage44[9] = {{0x91e00004, 0x3180}, {0x91e000e4, 0x316a}, {0x80000004, 0x3180},
                                  {0x800000e4, 0x316a}, {0x1d000e4, 0x3145},  {0x1f8002c, 0x3145},
                                  {0x100014, 0x3145},   {0x2800f4, 0x3145},   {0x800dc, 0xffff3145}};
