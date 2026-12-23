#include "ov054/course_intro_digit_oam_entries.h"

OamSourceEntry gDigit4Entry = {0x80f8, 0xffff0004};
OamSourceEntry gDigit0Entry = {0x80f8, 0xffff0000};
OamSourceEntry gDigit1Entry = {0x80f8, 0xffff0001};
OamSourceEntry gDigit2Entry = {0x80f8, 0xffff0002};
OamSourceEntry gDigit5Entry = {0x80f8, 0xffff0005};
OamSourceEntry gDigit9Entry = {0x80f8, 0xffff0009};
OamSourceEntry gDigit3Entry = {0x80f8, 0xffff0003};
OamSourceEntry gDigit8Entry = {0x80f8, 0xffff0008};
OamSourceEntry gDigit6Entry = {0x80f8, 0xffff0006};
OamSourceEntry gDigit7Entry = {0x80f8, 0xffff0007};
OamSourceEntry gCourseIntroEntriesByNodeKind16[2] = {{0x41f700f7, 0x18}, {0x41f800f8, 0xffff1018}};
OamSourceEntry gCourseIntroEntriesByNodeKind5[2] = {{0x41f700f7, 0x1010}, {0x41f800f8, 0xffff1010}};
OamSourceEntry gCourseIntroEntriesByNodeKind3[2] = {{0x41f700f7, 0x100e}, {0x41f800f8, 0xffff100e}};
OamSourceEntry gCourseIntroEntriesByNodeKind4[2] = {{0x41f700f7, 0x100f}, {0x41f800f8, 0xffff100f}};
OamSourceEntry gCourseIntroEntriesByNodeKind6[2] = {{0x41f700f7, 0x1011}, {0x41f800f8, 0xffff1011}};
OamSourceEntry gCourseIntroEntriesByNodeKind11[2] = {{0x41f700f7, 0x1034}, {0x41f800f8, 0xffff1034}};
OamSourceEntry gCourseIntroEntriesByNodeKind8[2] = {{0x41f700f7, 0x1013}, {0x41f800f8, 0xffff1013}};
OamSourceEntry gCourseIntroEntriesByNodeKind22[2] = {{0x41f700f7, 0x3014}, {0x41f800f8, 0xffff1014}};
OamSourceEntry gCourseIntroEntriesByNodeKind10[2] = {{0x41f700f7, 0x1033}, {0x41f800f8, 0xffff1033}};
OamSourceEntry gCourseIntroEntriesByNodeKind9[2] = {{0x41f700f7, 0x1032}, {0x41f800f8, 0xffff1032}};
OamSourceEntry gCourseIntroEntriesByNodeKind12[2] = {{0x41f700f7, 0x17}, {0x41f800f8, 0xffff1017}};
OamSourceEntry gCourseIntroEntriesByNodeKind1[2] = {{0x41f700f7, 0x100c}, {0x41f800f8, 0xffff100c}};
OamSourceEntry gCourseIntroEntriesByNodeKind13[2] = {{0x41f700f7, 0xb}, {0x41f800f8, 0xffff000b}};
OamSourceEntry gCourseIntroEntriesByNodeKind14[2] = {{0x41f700f7, 0x19}, {0x41f800f8, 0xffff1019}};
OamSourceEntry gCourseIntroEntriesByNodeKind7[2] = {{0x41f700f7, 0x1012}, {0x41f800f8, 0xffff1012}};
OamSourceEntry gFileTableSlot2Tables0Entry20[2] = {{0x41f700f7, 0x15}, {0x41f800f8, 0xffff0015}};
OamSourceEntry gCourseIntroEntriesByNodeKind0[2] = {{0x41f700f7, 0x16}, {0x41f800f8, 0xffff1016}};
OamSourceEntry gCourseIntroEntriesByNodeKind2[2] = {{0x41f700f7, 0x100d}, {0x41f800f8, 0xffff100d}};
OamSourceEntry gCourseIntroEntriesByNodeKind21[4] = {
    {0x580f7, 0xa}, {0x680f8, 0xa}, {0x41f700f7, 0xb}, {0x41f800f8, 0xffff000b}};
OamSourceEntry gCourseIntroEntriesCharacterOne[7] = {
    {0x1680f8, 9},       {0xd80f8, 9},        {0x41fa00f8, 0x29},     {0x41e200f4, 0x202e},
    {0x1f280f4, 0x202f}, {0x1e24004, 0x2030}, {0x1f20004, 0xffff2031}};
OamSourceEntry gCourseIntroEntriesDefault[7] = {
    {0x1680f8, 9},       {0xd80f8, 9},        {0x41fa00f8, 0x29},     {0x41e200f4, 0x202a},
    {0x1f280f4, 0x202b}, {0x1e24004, 0x202c}, {0x1f20004, 0xffff202d}};
OamSourceEntry gFileTableSlot2Tables0Entry26[11] = {
    {0x401000f7, 0x1a},   {0x81bb40f7, 0x1b},   {0x81db40f7, 0x1d},      {0x401100f8, 0x101a},
    {0x81bc40f8, 0x101b}, {0x81dc40f8, 0x101d}, {0x81b040f8, 0x1f},      {0x81d040f8, 0x21},
    {0x81f040f8, 0x23},   {0x801040f8, 0x25},   {0x803040f8, 0xffff0027}};
OamSourceEntry *gFileTableSlot2Tables0[32] = {&gDigit0Entry,
                                                         &gDigit1Entry,
                                                         &gDigit2Entry,
                                                         &gDigit3Entry,
                                                         &gDigit4Entry,
                                                         &gDigit5Entry,
                                                         &gDigit6Entry,
                                                         &gDigit7Entry,
                                                         &gDigit8Entry,
                                                         &gDigit9Entry,
                                                         gCourseIntroEntriesByNodeKind21,
                                                         gCourseIntroEntriesByNodeKind1,
                                                         gCourseIntroEntriesByNodeKind2,
                                                         gCourseIntroEntriesByNodeKind3,
                                                         gCourseIntroEntriesByNodeKind4,
                                                         gCourseIntroEntriesByNodeKind5,
                                                         gCourseIntroEntriesByNodeKind6,
                                                         gCourseIntroEntriesByNodeKind7,
                                                         gCourseIntroEntriesByNodeKind8,
                                                         gCourseIntroEntriesByNodeKind22,
                                                         gFileTableSlot2Tables0Entry20,
                                                         gCourseIntroEntriesByNodeKind0,
                                                         gCourseIntroEntriesByNodeKind12,
                                                         gCourseIntroEntriesByNodeKind16,
                                                         gCourseIntroEntriesByNodeKind13,
                                                         gCourseIntroEntriesByNodeKind14,
                                                         gFileTableSlot2Tables0Entry26,
                                                         gCourseIntroEntriesDefault,
                                                         gCourseIntroEntriesCharacterOne,
                                                         gCourseIntroEntriesByNodeKind9,
                                                         gCourseIntroEntriesByNodeKind10,
                                                         gCourseIntroEntriesByNodeKind11};
