#include "ov054/counter_digit_gauge_cell_oam_entries.h"

OamSourceEntry gCourseValueDigit9Entry = {0x80f8, 0xffff0044};
OamSourceEntry gCounterDigit3Entry = {0x80f8, 0xffff0003};
OamSourceEntry gCounterDigit4Entry = {0x80f8, 0xffff0004};
OamSourceEntry gCourseValueDigit8Entry = {0x80f8, 0xffff0054};
OamSourceEntry gCounterDigit0Entry = {0x80f8, 0xffff0000};
OamSourceEntry gCounterDigit5Entry = {0x80f8, 0xffff0005};
OamSourceEntry gCounterDigit6Entry = {0x80f8, 0xffff0006};
OamSourceEntry gCounterDigit7Entry = {0x80f8, 0xffff0007};
OamSourceEntry gCounterDigit8Entry = {0x80f8, 0xffff0008};
OamSourceEntry gCounterDigit9Entry = {0x80f8, 0xffff0009};
OamSourceEntry gCourseValueDigit3Entry = {0x80f8, 0xffff004f};
OamSourceEntry gCellTilePartial15Entry = {0x81f040f8, 0xffff1038};
OamSourceEntry gCounterDigitEntryList12 = {0x81f000f0, 0xffff500d};
OamSourceEntry gCounterDigitEntryList13 = {0x1f800f8, 0xffff0011};
OamSourceEntry gCounterDigitEntryList14 = {0x1f800f8, 0xffff0011};
OamSourceEntry gCellTilePartial17Entry = {0x81f040f8, 0xffff103c};
OamSourceEntry gCounterDigitEntryList16 = {0x1f800f8, 0xffff0011};
OamSourceEntry gCounterDigitEntryList17 = {0x1f800f8, 0xffff0011};
OamSourceEntry gCellTilePartial19Entry = {0x81f040f8, 0xffff1040};
OamSourceEntry gCellTileEmptyEntry = {0x81f040f8, 0xffff101a};
OamSourceEntry gCellTilePartial1Entry = {0x81f040f8, 0xffff101c};
OamSourceEntry gCellTilePartial2Entry = {0x81f040f8, 0xffff101e};
OamSourceEntry gCellTilePartial3Entry = {0x81f040f8, 0xffff1020};
OamSourceEntry gCellTilePartial4Entry = {0x81f040f8, 0xffff1022};
OamSourceEntry gCellTilePartial5Entry = {0x81f040f8, 0xffff1024};
OamSourceEntry gCellTilePartial6Entry = {0x81f040f8, 0xffff1026};
OamSourceEntry gCellTilePartial7Entry = {0x81f040f8, 0xffff1028};
OamSourceEntry gCellTilePartial8Entry = {0x81f040f8, 0xffff102a};
OamSourceEntry gCellTilePartial9Entry = {0x81f040f8, 0xffff102c};
OamSourceEntry gCellTilePartial10Entry = {0x81f040f8, 0xffff102e};
OamSourceEntry gCellTilePartial11Entry = {0x81f040f8, 0xffff1030};
OamSourceEntry gCellTilePartial12Entry = {0x81f040f8, 0xffff1032};
OamSourceEntry gCellTilePartial13Entry = {0x81f040f8, 0xffff1034};
OamSourceEntry gCellTilePartial14Entry = {0x81f040f8, 0xffff1036};
OamSourceEntry gCounterDigit1Entry = {0x80f8, 0xffff0001};
OamSourceEntry gCellTilePartial16Entry = {0x81f040f8, 0xffff103a};
OamSourceEntry gCourseValueDigit4Entry = {0x80f8, 0xffff0050};
OamSourceEntry gCellTilePartial18Entry = {0x81f040f8, 0xffff103e};
OamSourceEntry gCourseValueDigit5Entry = {0x80f8, 0xffff0051};
OamSourceEntry gCellTileFullEntry = {0x81f040f8, 0xffff3042};
OamSourceEntry gCourseValueDigit6Entry = {0x80f8, 0xffff0052};
OamSourceEntry gCourseValueDigit7Entry = {0x80f8, 0xffff0053};
OamSourceEntry gCourseValueDigit0Entry = {0x80f8, 0xffff004c};
OamSourceEntry gCourseValueDigit1Entry = {0x80f8, 0xffff004d};
OamSourceEntry gCourseValueDigit2Entry = {0x80f8, 0xffff004e};
OamSourceEntry gCounterDigit2Entry = {0x80f8, 0xffff0002};
OamSourceEntry gCourseValueTwoDigitEntries[3] = {
    {0x1a8000, 0x44}, {0x128000, 0x44}, {0x40000000, 0xffff0045}};
OamSourceEntry gCourseValueSkipCountEntries[4] = {
    {0x801c0000, 0x500d}, {0x80004008, 0x6046}, {0x803b4008, 0x6048}, {0x805b4008, 0xffff604a}};
OamSourceEntry gCoinDigitEntries[4] = {
    {0xe80f8, 9}, {0x680f8, 9}, {0x41f600f8, 0xa}, {0x41e900f8, 0xffff300b}};
OamSourceEntry gGaugeAnchorEntries[4] = {
    {0x901f00f0, 0x6012}, {0x800000f0, 0x6016}, {0x81e000f0, 0x6016}, {0x81c200f0, 0xffff6012}};
OamSourceEntry gCourseValueThreeDigitEntries[4] = {
    {0x228000, 0x44}, {0x1a8000, 0x44}, {0x128000, 0x44}, {0x40000000, 0xffff0045}};
OamSourceEntry gSecondsDigitEntries[4] = {
    {0xc80f8, 3}, {0x480f8, 3}, {0x1fc80f8, 3}, {0x41ec00f8, 0xffff600c}};
OamSourceEntry gGaugeCellEntries[5] = {
    {0x81c340f8, 0x101a}, {0x81da40f8, 0x101a}, {0x81f140f8, 0x101a}, {0x800840f8, 0x101a}, {0x801f40f8, 0xffff101a}};
OamSourceEntry *gCounterDigitEntryLists[53] = {&gCounterDigit0Entry,
                                                          &gCounterDigit1Entry,
                                                          &gCounterDigit2Entry,
                                                          &gCounterDigit3Entry,
                                                          &gCounterDigit4Entry,
                                                          &gCounterDigit5Entry,
                                                          &gCounterDigit6Entry,
                                                          &gCounterDigit7Entry,
                                                          &gCounterDigit8Entry,
                                                          &gCounterDigit9Entry,
                                                          gCoinDigitEntries,
                                                          gSecondsDigitEntries,
                                                          &gCounterDigitEntryList12,
                                                          &gCounterDigitEntryList13,
                                                          &gCounterDigitEntryList14,
                                                          gGaugeAnchorEntries,
                                                          &gCounterDigitEntryList16,
                                                          &gCounterDigitEntryList17,
                                                          gGaugeCellEntries,
                                                          &gCellTileEmptyEntry,
                                                          &gCellTilePartial1Entry,
                                                          &gCellTilePartial2Entry,
                                                          &gCellTilePartial3Entry,
                                                          &gCellTilePartial4Entry,
                                                          &gCellTilePartial5Entry,
                                                          &gCellTilePartial6Entry,
                                                          &gCellTilePartial7Entry,
                                                          &gCellTilePartial8Entry,
                                                          &gCellTilePartial9Entry,
                                                          &gCellTilePartial10Entry,
                                                          &gCellTilePartial11Entry,
                                                          &gCellTilePartial12Entry,
                                                          &gCellTilePartial13Entry,
                                                          &gCellTilePartial14Entry,
                                                          &gCellTilePartial15Entry,
                                                          &gCellTilePartial16Entry,
                                                          &gCellTilePartial17Entry,
                                                          &gCellTilePartial18Entry,
                                                          &gCellTilePartial19Entry,
                                                          &gCellTileFullEntry,
                                                          gCourseValueThreeDigitEntries,
                                                          gCourseValueTwoDigitEntries,
                                                          gCourseValueSkipCountEntries,
                                                          &gCourseValueDigit0Entry,
                                                          &gCourseValueDigit1Entry,
                                                          &gCourseValueDigit2Entry,
                                                          &gCourseValueDigit3Entry,
                                                          &gCourseValueDigit4Entry,
                                                          &gCourseValueDigit5Entry,
                                                          &gCourseValueDigit6Entry,
                                                          &gCourseValueDigit7Entry,
                                                          &gCourseValueDigit8Entry,
                                                          &gCourseValueDigit9Entry};
