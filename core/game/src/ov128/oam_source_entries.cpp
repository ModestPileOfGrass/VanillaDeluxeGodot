#include "main/sub_oam_entries.h"
#include "ov128/oam_source_entries.h"

OamSourceEntry *gOamSourceEntries[22] = {
    gOamSource0Entries,  gOamSource1Entries,  gOamSource2Entries,  gOamSource3Entries,  gOamSource4Entries,
    gOamSource5Entries,  gOamSource6Entries,  gOamSource7Entries,  gOamSource8Entries,  gOamSource9Entries,
    gOamSource10Entries, gOamSource11Entries, gOamSource12Entries, gOamSource13Entries, gOamSource14Entries,
    gOamSource15Entries, gOamSource16Entries, gOamSource17Entries, gOamSource18Entries, gOamSource19Entries,
    gOamSource20Entries, gOamSource21Entries};
OamSourceEntry gOamSource19Entries[4] = {
    {0x41e000f8, 0x8254}, {0x81f040f8, 0x8256}, {0x801040f8, 0x825a}, {0x403000f8, 0xffff825e}};
OamSourceEntry gOamSource15Entries[3] = {{0x41f90003, 0xf24d}, {0x81f040f0, 0xf210}, {0x81f04000, 0xfffff207}};
OamSourceEntry gOamSource16Entries[3] = {{0x81e840f8, 0x8218}, {0x800840f8, 0x821c}, {0x41d800f8, 0xffffa216}};
OamSourceEntry gOamSource14Entries[2] = {{0x41fb0006, 0xf24d}, {0x81f000f0, 0xfffff210}};
OamSourceEntry gOamSource8Entries[2] = {{0x81e340f8, 0xe2d7}, {0x800240f8, 0xffffe2db}};
OamSourceEntry gOamSource6Entries[1] = {{0x1fc00fc, 0xfffff2d4}};
OamSourceEntry gOamSource7Entries[1] = {{0x1fc00fc, 0xfffff2f4}};
OamSourceEntry gOamSource17Entries[1] = {{0x41f800f8, 0xffff82d5}};
OamSourceEntry gOamSource9Entries[1] = {{0x41f800f8, 0xffff829a}};
OamSourceEntry gOamSource10Entries[1] = {{0x41f800f8, 0xffffa29c}};
OamSourceEntry gOamSource11Entries[1] = {{0x41f800f8, 0xffffc29e}};
OamSourceEntry gOamSource13Entries[1] = {{0x41f800f8, 0xffffe29e}};
OamSourceEntry gOamSource2Entries[1] = {{0x41f800f8, 0xffffe28a}};
OamSourceEntry gOamSource5Entries[1] = {{0x81f040f8, 0xffffa2db}};
OamSourceEntry gOamSource21Entries[1] = {{0x81f000f0, 0xfffff203}};
OamSourceEntry gOamSource18Entries[1] = {{0x41f800f8, 0xffffd2d5}};
OamSourceEntry gOamSource0Entries[1] = {{0x41f800f8, 0xffffa20d}};
OamSourceEntry gOamSource1Entries[1] = {{0x41f800f8, 0xfffff20b}};
OamSourceEntry gOamSource3Entries[1] = {{0x41f040fc, 0xffff8296}};
OamSourceEntry gOamSource4Entries[1] = {{0x81f040f8, 0xffffe2db}};
OamSourceEntry gOamSource12Entries[1] = {{0x41f800f8, 0xffffe29c}};
OamSourceEntry gOamSource20Entries[1] = {{0x81f000f0, 0xffff8203}};
