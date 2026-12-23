#include "main/sub_oam_entries.h"
#include "ov128/piece_zone_scene_oam_entries.h"

OamSourceEntry gPieceZoneSceneTable1Entries[10] = {
    {0x400000ef, 0x3094}, {0x1080ef, 0x3096}, {0x40ff, 0x30d4},   {0x1000ff, 0x30d6}, {0x40000017, 0x30d7},
    {0x108017, 0x30d9},   {0x4007, 0x30f4},   {0x100007, 0x30f6}, {0x400f, 0x30b7},   {0x10000f, 0xffff30b9}};
OamSourceEntry gPieceZoneSceneTable7Entries[8] = {{0x51f0000f, 0x3014}, {0x11e8800f, 0x3016},    {0x11f0401f, 0x3054},
                                                  {0x11e8001f, 0x3056}, {0x51f000ef, 0x3014},    {0x11e880ef, 0x3016},
                                                  {0x11f040ff, 0x3054}, {0x11e800ff, 0xffff3056}};
OamSourceEntry gPieceZoneSceneTable2Entries[8] = {{0x4000000f, 0x3014}, {0x10800f, 0x3016},    {0x401f, 0x3054},
                                                  {0x10001f, 0x3056},   {0x400000ef, 0x3014},  {0x1080ef, 0x3016},
                                                  {0x40ff, 0x3054},     {0x1000ff, 0xffff3056}};
OamSourceEntry gPieceZoneSceneTable4Entries[8] = {{0x1fd8010, 0x301a}, {0x1fd80e0, 0x301a},    {0x1fd0000, 0x301b},
                                                  {0x1fd0030, 0x301b}, {0x1fd00f0, 0x305a},    {0x1fd00f8, 0x305a},
                                                  {0x1fd0020, 0x305a}, {0x1fd0028, 0xffff305a}};
OamSourceEntry gPieceZoneSceneTable9Entries[8] = {{0x1fb8010, 0x301a}, {0x1fb0020, 0x305a},    {0x1fb0028, 0x305a},
                                                  {0x1fb0030, 0x301b}, {0x1fb80e0, 0x301a},    {0x1fb00f0, 0x305a},
                                                  {0x1fb00f8, 0x305a}, {0x1fb0000, 0xffff301b}};
OamSourceEntry gPieceZoneSceneTable6Entries[6] = {{0x91f080ef, 0x3094}, {0x51e880ef, 0x3096}, {0x51f0000f, 0x30b7},
                                                  {0x11e8800f, 0x30b9}, {0x11f0401f, 0x30f7}, {0x11e8001f, 0xffff30f9}};
OamSourceEntry gPieceZoneSceneTable5Entries[5] = {
    {0x1fb8000, 0x301a}, {0x1fb0010, 0x305a}, {0x1fb0018, 0x305a}, {0x1fb0020, 0x301b}, {0x1fb80f0, 0xffff301a}};
OamSourceEntry gPieceZoneSceneTable0Entries[5] = {
    {0x1fd8000, 0x301a}, {0x1fd80f0, 0x301a}, {0x1fd0010, 0x305a}, {0x1fd0018, 0x305a}, {0x1fd0020, 0xffff301b}};
OamSourceEntry *gPieceZoneSceneOamEntryTable[10] = {gPieceZoneSceneTable0Entries, gPieceZoneSceneTable1Entries,
                                                    gPieceZoneSceneTable2Entries, gPieceZoneSceneTable3Entries,
                                                    gPieceZoneSceneTable4Entries, gPieceZoneSceneTable5Entries,
                                                    gPieceZoneSceneTable6Entries, gPieceZoneSceneTable7Entries,
                                                    gPieceZoneSceneTable8Entries, gPieceZoneSceneTable9Entries};
OamSourceEntry gPieceZoneSceneTable8Entries[4] = {
    {0x91f080e7, 0x3097}, {0x51e880e7, 0x3099}, {0x91f0800f, 0x3017}, {0x51e8800f, 0xffff3019}};
OamSourceEntry gPieceZoneSceneTable3Entries[4] = {
    {0x8000800f, 0x3017}, {0x4010800f, 0x3019}, {0x800080e7, 0x3097}, {0x401080e7, 0xffff3099}};
OamSourceEntry gPieceSceneOamEntries[1] = {{0x81f880f0, 0xffff0100}};
OamSourceEntry *gPieceSceneOamEntry = gPieceSceneOamEntries;
