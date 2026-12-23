#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/piece_burst_entries.h"

OamSourceEntry gPieceEntry1[1] = {{0x81f880ec, 0xffff1000}};
OamSourceEntry gPieceEntry2[1] = {{0x81f880ec, 0xffff0002}};
OamSourceEntry gPieceEntry3[1] = {{0x81f880ec, 0xffff0000}};
OamSourceEntry gBurstAlternateImage0Entries[1] = {{0x41f800f9, 0xffff5100}};
OamSourceEntry gBurstAlternateImage2Entries[1] = {{0x81f000f0, 0xffff5140}};
OamSourceEntry gPieceEntry4[1] = {{0x81f880ec, 0xffff1004}};
OamSourceEntry gPieceEntry5[1] = {{0x81f880ec, 0xffff1006}};
OamSourceEntry gPieceEntry6[1] = {{0x81f880ec, 0xffff0004}};
OamSourceEntry gPieceEntry7[1] = {{0x81f880ec, 0xffff0006}};
OamSourceEntry gPieceEntry8[1] = {{0x81f880ec, 0xffff2004}};
OamSourceEntry gPieceEntry9[1] = {{0x81f880ec, 0xffff2006}};
OamSourceEntry gPieceEntry0[1] = {{0x81f880ec, 0xffff1002}};
OamSourceEntry *gBurstImageEntries[5] = {gBurstAlternateImage0Entries, gBurstAlternateImage1Entries,
                                         gBurstAlternateImage2Entries, gBurstAlternateImage3Entries,
                                         gBurstAlternateImage4Entries};
OamSourceEntry gBurstAlternateImage1Entries[4] = {
    {0x41f000f0, 0x5102}, {0x61f00000, 0x5102}, {0x500000f0, 0x5102}, {0x70000000, 0xffff5102}};
OamSourceEntry gBurstAlternateImage3Entries[13] = {
    {0x1eb80ef, 0x5104}, {0x1ec8007, 0x5144},  {0x1fb00ed, 0x5105},     {0x240ee, 0x5106},    {0xd00fb, 0x5125},
    {0x1400d, 0x5165},   {0x31ea0001, 0x5125}, {0x1f80013, 0x5105},     {0x21f60010, 0x5145}, {0x31ed40ed, 0x5165},
    {0xc00f5, 0x5146},   {0x100b8005, 0x5144}, {0x11e800fa, 0xffff5146}};
OamSourceEntry gBurstAlternateImage4Entries[13] = {
    {0x1ed00eb, 0x5145},  {0x400ea, 0x5126},    {0xc00ec, 0x5146},       {0xd0013, 0x5167},   {0x1f10019, 0x5126},
    {0x2011000e, 0x5146}, {0x1e500fb, 0x5145},  {0x1500ff, 0x5146},      {0x1e3000a, 0x5167}, {0x1f500e9, 0x5126},
    {0x101400f5, 0x5145}, {0x21fe0017, 0x5145}, {0x31e80012, 0xffff5145}};
