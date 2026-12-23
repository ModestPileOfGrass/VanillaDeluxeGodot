#include "ov011/file_table_slot_oam_entries.h"
#include "ov052/slot_value_digit_oam_entries.h"
#include "ov009/file_table_slot4_slot5_entries.h"
#include "types.h"
#include "main/sub_oam_entries.h"
#include "main/view_bounds_checks.h"

OamSourceEntry gFileTableSlot9Tables6Entry18 = {0x71f820f8, 0xffff1008};
OamSourceEntry gGoombaDrawEntry9 = {0x81f020e0, 0xffff2048};
OamSourceEntry gFileTableSlot9Tables6Entry14 = {0x71f820f8, 0xffff0006};
OamSourceEntry gFileTableSlot9Tables6Entry7 = {0x61f820f8, 0xffff1002};
OamSourceEntry gFileTableSlot9Tables7Entry0 = {0x81f020f0, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables5Entry14 = {0x41f820f8, 0xffff1028};
OamSourceEntry gFileTableSlot9Tables6Entry23 = {0x61f820f8, 0xffff000a};
OamSourceEntry gGoombaDrawEntry14 = {0x91ef20e3, 0xffff2068};
OamSourceEntry gGoombaDrawEntry16 = {0x91ef20e3, 0xffff2078};
OamSourceEntry gFileTableSlot9Tables6Entry21 = {0x51f820f8, 0xffff000a};
OamSourceEntry gGoombaDrawEntry7 = {0x91f020e0, 0xffff2038};
OamSourceEntry gFileTableSlot9Tables6Entry10 = {0x71f820f8, 0xffff0004};
OamSourceEntry gFileTableSlot9Tables6Entry20 = {0x41f820f8, 0xffff000a};
OamSourceEntry gFileTableSlot9Tables6Entry11 = {0x61f820f8, 0xffff0004};
OamSourceEntry gFileTableSlot9Tables6Entry1 = {0x51f820f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables6Entry24 = {0x41f820f8, 0xffff000c};
OamSourceEntry gGoombaDrawEntry8 = {0x81f020e0, 0xffff2040};
OamSourceEntry gFileTableSlot9Tables5Entry7 = {0x41f820f8, 0xffff100e};
OamSourceEntry gGoombaDrawEntry11 = {0x91f020e0, 0xffff2058};
OamSourceEntry gGoombaDrawEntry13 = {0x81f020e0, 0xffff2060};
OamSourceEntry gFileTableSlot9Tables6Entry2 = {0x71f820f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables6Entry8 = {0x41f820f8, 0xffff0004};
OamSourceEntry gGoombaDrawEntry1 = {0x91f020e0, 0xffff2008};
OamSourceEntry gFileTableSlot9Tables5Entry0 = {0x41f820f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables6Entry25 = {0x51f820f8, 0xffff000c};
OamSourceEntry gFileTableSlot9Tables6Entry28 = {0x41f820f8, 0xffff000e};
OamSourceEntry gFileTableSlot9Tables6Entry12 = {0x41f820f8, 0xffff0006};
OamSourceEntry gFileTableSlot9Tables6Entry13 = {0x51f820f8, 0xffff0006};
OamSourceEntry gFileTableSlot9Tables5Entry4 = {0x41f820f8, 0xffff0008};
OamSourceEntry gFileTableSlot9Tables6Entry16 = {0x41f820f8, 0xffff1008};
OamSourceEntry gFileTableSlot9Tables5Entry21 = {0x81f020f0, 0xffff1036};
OamSourceEntry gFileTableSlot9Tables6Entry19 = {0x61f820f8, 0xffff1008};
OamSourceEntry gFileTableSlot9Tables6Entry26 = {0x71f820f8, 0xffff000c};
OamSourceEntry gGoombaDrawEntry6 = {0x91f020e0, 0xffff2030};
OamSourceEntry gFileTableSlot9Tables6Entry15 = {0x61f820f8, 0xffff0006};
OamSourceEntry gFileTableSlot9Tables6Entry29 = {0x51f820f8, 0xffff000e};
OamSourceEntry gFileTableSlot9Tables6Entry6 = {0x71f820f8, 0xffff1002};
OamSourceEntry gGoombaDrawEntry15 = {0x91ef20e3, 0xffff2070};
OamSourceEntry gFileTableSlot9Tables5Entry19 = {0x41f820f8, 0xffff0032};
OamSourceEntry gSelectedRightEdgeEntry = {0x100080f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables5Entry3 = {0x41f820f8, 0xffff0006};
OamSourceEntry gGoombaDrawEntry10 = {0x91f020e0, 0xffff2050};
OamSourceEntry gFileTableSlot9Tables5Entry5 = {0x41f820f8, 0xffff000a};
OamSourceEntry gFileTableSlot9Tables5Entry15 = {0x41f820f8, 0xffff002a};
OamSourceEntry gFileTableSlot9Tables7Entry2 = {0x41f820f8, 0xffff100a};
OamSourceEntry gFileTableSlot9Tables7Entry3 = {0x41f820f8, 0xffff100c};
OamSourceEntry gFileTableSlot9Tables6Entry5 = {0x51f820f8, 0xffff1002};
OamSourceEntry gFileTableSlot17Tables0Entry13 = {0x91fba0e0, 0xffff2034};
OamSourceEntry gFileTableSlot9Tables6Entry17 = {0x51f820f8, 0xffff1008};
OamSourceEntry gFileTableSlot9Tables5Entry10 = {0x41f820f8, 0xffff0020};
OamSourceEntry gFileTableSlot9Tables7Entry1 = {0x41f820f8, 0xffff1008};
OamSourceEntry gFileTableSlot9Tables6Entry0 = {0x41f820f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables6Entry30 = {0x71f820f8, 0xffff000e};
OamSourceEntry gFileTableSlot9Tables7Entry5 = {0x41f820f8, 0xfffff010};
OamSourceEntry gFileTableSlot9Tables7Entry6 = {0x41f820f8, 0xfffff010};
OamSourceEntry gFileTableSlot9Tables7Entry7 = {0x41f820f8, 0xffff0012};
OamSourceEntry gFileTableSlot9Tables7Entry8 = {0x41f820f8, 0xffff1014};
OamSourceEntry gFileTableSlot9Tables7Entry9 = {0x41f820f8, 0xffff1016};
OamSourceEntry gFileTableSlot9Tables7Entry10 = {0x41f820f8, 0xffff1018};
OamSourceEntry gFileTableSlot9Tables7Entry11 = {0x41f820f8, 0xfffff010};
OamSourceEntry gFileTableSlot9Tables7Entry12 = {0x41f820f8, 0xfffff010};
OamSourceEntry gFileTableSlot9Tables7Entry13 = {0x41f820f8, 0xfffff010};
OamSourceEntry gFileTableSlot9Tables7Entry14 = {0x81f020f0, 0xffff1000};
OamSourceEntry gFileTableSlot9Tables7Entry15 = {0x41f820f8, 0xffff001a};
OamSourceEntry gFileTableSlot9Tables7Entry16 = {0x41f820f8, 0xffff001a};
OamSourceEntry gFileTableSlot9Tables7Entry17 = {0x41f820f8, 0xffff001a};
OamSourceEntry gFileTableSlot9Tables7Entry18 = {0x41f820f8, 0xffff001a};
OamSourceEntry gFileTableSlot9Tables7Entry19 = {0x41f820f8, 0xfffff010};
OamSourceEntry gFileTableSlot9Tables7Entry20 = {0x41f820f8, 0xffff101c};
OamSourceEntry gFileTableSlot17Tables0Entry24 = {0x91f060f0, 0xffff2051};
OamSourceEntry gFileTableSlot9Tables0Entry0 = {0x1fc00fc, 0xffff1000};
OamSourceEntry gFileTableSlot9Tables0Entry1 = {0x1fc00fc, 0xffff1001};
OamSourceEntry gFileTableSlot9Tables0Entry2 = {0x1fc00fc, 0xffff1002};
OamSourceEntry gFileTableSlot9Tables0Entry3 = {0x1fc00fc, 0xffff1003};
OamSourceEntry gFileTableSlot9Tables0Entry4 = {0x41f800f8, 0xffff1004};
OamSourceEntry gFileTableSlot9Tables0Entry5 = {0x1fc00fc, 0xffff1005};
OamSourceEntry gFileTableSlot9Tables0Entry6 = {0x1fc00fc, 0xffff1006};
OamSourceEntry gFileTableSlot9Tables0Entry7 = {0x1fc00fc, 0xffff1007};
OamSourceEntry gFileTableSlot9Tables0Entry8 = {0x1fc00fc, 0xffff1008};
OamSourceEntry gFileTableSlot9Tables0Entry9 = {0x41f800f8, 0xffff1009};
OamSourceEntry gFileTableSlot9Tables0Entry10 = {0x1fc00fc, 0xffff100a};
OamSourceEntry gFileTableSlot9Tables0Entry11 = {0x1fc00fc, 0xffff100b};
OamSourceEntry gFileTableSlot9Tables0Entry12 = {0x41f800f8, 0xffff100c};
OamSourceEntry gFileTableSlot9Tables0Entry13 = {0x41f800f8, 0xffff100d};
OamSourceEntry gFileTableSlot9Tables0Entry14 = {0x1fc00fc, 0xffff100e};
OamSourceEntry gFileTableSlot9Tables0Entry15 = {0x1fc00fc, 0xffff100f};
OamSourceEntry gFileTableSlot9Tables0Entry16 = {0x41f800f8, 0xffff0010};
OamSourceEntry gFileTableSlot9Tables0Entry17 = {0x41f800f8, 0xffff0011};
OamSourceEntry gFileTableSlot9Tables0Entry18 = {0x41f800f8, 0xffff0012};
OamSourceEntry gGoombaDrawEntry22 = {0x91ef20e2, 0xffff20a9};
OamSourceEntry gFileTableSlot9Tables1Entry0 = {0x41f820f7, 0xffff2000};
OamSourceEntry gFileTableSlot9Tables1Entry1 = {0x41f920f8, 0xffff2002};
OamSourceEntry gFileTableSlot9Tables7Entry4 = {0x41f820f8, 0xffff000e};
OamSourceEntry gFileTableSlot9Tables1Entry3 = {0x41f620f8, 0xffff2006};
OamSourceEntry gFileTableSlot9Tables1Entry4 = {0x1fc20fc, 0xffff2008};
OamSourceEntry gFileTableSlot9Tables1Entry5 = {0x1fc20fc, 0xffff2009};
OamSourceEntry gFileTableSlot9Tables1Entry6 = {0x1fc20fd, 0xffff200a};
OamSourceEntry gFileTableSlot9Tables1Entry7 = {0x1fc20fe, 0xffff200b};
OamSourceEntry gGoombaDrawEntry24 = {0x91f120e2, 0xffff20ba};
OamSourceEntry gGoombaDrawEntry25 = {0x81f220e2, 0xffff20a9};
OamSourceEntry gFileTableSlot9Tables5Entry8 = {0x81f020f0, 0xffff1010};
OamSourceEntry gFileTableSlot9Tables2Entry0 = {0x41f820f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables2Entry1 = {0x41f820f8, 0xffff0002};
OamSourceEntry gFileTableSlot9Tables2Entry2 = {0x41f820f8, 0xffff0004};
OamSourceEntry gFileTableSlot9Tables2Entry3 = {0x41f820f8, 0xffff0006};
OamSourceEntry gFileTableSlot9Tables2Entry4 = {0x41f820f8, 0xffff0008};
OamSourceEntry gFileTableSlot9Tables2Entry5 = {0x41f820f8, 0xffff000a};
OamSourceEntry gFileTableSlot9Tables3Entry0 = {0x41f820f8, 0xffff0000};
OamSourceEntry gFileTableSlot9Tables3Entry1 = {0x41f820f8, 0xffff0002};
OamSourceEntry gFileTableSlot9Tables3Entry2 = {0x41f820f8, 0xffff0004};
OamSourceEntry gFileTableSlot9Tables3Entry3 = {0x41f820f8, 0xffff0006};
OamSourceEntry gFileTableSlot9Tables3Entry4 = {0x41f820f8, 0xffff0008};
OamSourceEntry gFileTableSlot9Tables5Entry2 = {0x41f820f8, 0xffff0004};
OamSourceEntry gFirstPartsFrameEntry0 = {0x41f820f8, 0xffff3000};
OamSourceEntry gFirstPartsFrameEntry1 = {0x41f820f8, 0xffff3002};
OamSourceEntry *gFirstPartsFrameEntries[2] = {&gFirstPartsFrameEntry0, &gFirstPartsFrameEntry1};
OamSourceEntry gFileTableSlot9Tables6Entry31 = {0x61f820f8, 0xffff000e};
OamSourceEntry gFileTableSlot9Tables8Entry0 = {0x41f800f8, 0xffff1000};
OamSourceEntry gFileTableSlot9Tables8Entry1 = {0x41f800f8, 0xffff1001};
OamSourceEntry gFileTableSlot9Tables8Entry2 = {0x41f800f8, 0xffff1002};
OamSourceEntry gFileTableSlot9Tables8Entry3 = {0x41f800f8, 0xffff1003};
OamSourceEntry gFileTableSlot9Tables8Entry4 = {0x41f800f8, 0xffff1004};
OamSourceEntry gFileTableSlot9Tables8Entry5 = {0x41f800f8, 0xffff1005};
OamSourceEntry gFileTableSlot9Tables8Entry6 = {0x41f800f8, 0xffff1006};
OamSourceEntry gFileTableSlot9Tables8Entry7 = {0x41f800f8, 0xffff1007};
OamSourceEntry gGoombaDrawEntry2 = {0x91f020e0, 0xffff2010};
OamSourceEntry gSelectedLeftEdgeEntry = {0x1f880f8, 0xffff0000};
OamSourceEntry gGoombaDrawEntry3 = {0x91f020e0, 0xffff2018};
OamSourceEntry gGoombaDrawEntry4 = {0x91f020e0, 0xffff2020};
OamSourceEntry gFileTableSlot0Tables0Entry3 = {0x41f800f8, 0xffff0011};
OamSourceEntry gGoombaDrawEntry5 = {0x91f020e0, 0xffff2028};
OamSourceEntry gFileTableSlot17Tables0Entry0 = {0x91fba0e0, 0xffff2000};
OamSourceEntry gFileTableSlot17Tables0Entry1 = {0x91fba0e0, 0xffff2004};
OamSourceEntry gFileTableSlot17Tables0Entry2 = {0x91fba0e0, 0xffff2008};
OamSourceEntry gFileTableSlot17Tables0Entry3 = {0x91fba0e0, 0xffff200c};
OamSourceEntry gFileTableSlot17Tables0Entry4 = {0x91fba0e0, 0xffff2010};
OamSourceEntry gFileTableSlot17Tables0Entry5 = {0x91fba0e0, 0xffff2014};
OamSourceEntry gFileTableSlot17Tables0Entry6 = {0x91fba0e0, 0xffff2018};
OamSourceEntry gFileTableSlot17Tables0Entry7 = {0x91fba0e0, 0xffff201c};
OamSourceEntry gFileTableSlot17Tables0Entry8 = {0x91fba0e0, 0xffff2020};
OamSourceEntry gFileTableSlot17Tables0Entry9 = {0x91fba0e0, 0xffff2024};
OamSourceEntry gFileTableSlot17Tables0Entry10 = {0x91fba0e0, 0xffff2028};
OamSourceEntry gFileTableSlot17Tables0Entry11 = {0x91fba0e0, 0xffff202c};
OamSourceEntry gFileTableSlot17Tables0Entry12 = {0x91fba0e0, 0xffff2030};
OamSourceEntry gGoombaDrawEntry12 = {0x81f020e0, 0xffff2050};
OamSourceEntry gFileTableSlot17Tables0Entry14 = {0x91fba0e0, 0xffff2038};
OamSourceEntry gFileTableSlot17Tables0Entry15 = {0x91fba0e0, 0xffff203c};
OamSourceEntry gFileTableSlot17Tables0Entry16 = {0x41f820f0, 0xffff2040};
OamSourceEntry gFileTableSlot17Tables0Entry17 = {0x41f820f0, 0xffff2042};
OamSourceEntry gFileTableSlot17Tables0Entry18 = {0x51f820f0, 0xffff2044};
OamSourceEntry gFileTableSlot17Tables0Entry19 = {0x51f820f0, 0xffff2042};
OamSourceEntry gFileTableSlot17Tables0Entry20 = {0x81f8a0e0, 0xffff2046};
OamSourceEntry gFileTableSlot17Tables0Entry21 = {0x81f9a0e0, 0xffff204a};
OamSourceEntry gFileTableSlot17Tables0Entry22 = {0x91f8a0e0, 0xffff2046};
OamSourceEntry gFileTableSlot9Tables5Entry6 = {0x41f820f8, 0xffff000c};
OamSourceEntry gGoombaDrawEntry17 = {0x91ef20e3, 0xffff2080};
OamSourceEntry gFileTableSlot17Tables0Entry25 = {0x91f060f0, 0xffff2055};
OamSourceEntry gFileTableSlot9Tables5Entry20 = {0x41f820f8, 0xffff0034};
OamSourceEntry gGoombaDrawEntry19 = {0x91ef20e3, 0xffff2091};
OamSourceEntry gFileTableSlot9Tables6Entry3 = {0x61f820f8, 0xffff0000};
OamSourceEntry gGoombaDrawEntry20 = {0x91ef20e3, 0xffff2099};
OamSourceEntry gFileTableSlot9Tables5Entry11 = {0x41f820f8, 0xffff0022};
OamSourceEntry gGoombaDrawEntry21 = {0x91ef20e3, 0xffff20a1};
OamSourceEntry gFileTableSlot9Tables6Entry4 = {0x41f820f8, 0xffff1002};
OamSourceEntry gFileTableSlot9Tables1Entry2 = {0x41f820f9, 0xffff2004};
OamSourceEntry gFileTableSlot9Tables5Entry22 = {0x81f020f0, 0xffff103e};
OamSourceEntry gFileTableSlot9Tables6Entry22 = {0x71f820f8, 0xffff000a};
OamSourceEntry gFileTableSlot9Tables5Entry16 = {0x41f820f8, 0xffff002c};
OamSourceEntry gFileTableSlot9Tables6Entry9 = {0x51f820f8, 0xffff0004};
OamSourceEntry gFileTableSlot9Tables5Entry17 = {0x41f820f8, 0xffff002e};
OamSourceEntry gFileTableSlot17Tables0Entry41 = {0x81f9a0e0, 0xffff20a6};
OamSourceEntry gFileTableSlot9Tables5Entry12 = {0x41f820f8, 0xffff0024};
OamSourceEntry gFileTableSlot9Tables5Entry18 = {0x41f820f8, 0xffff0030};
OamSourceEntry gFileTableSlot9Tables5Entry13 = {0x41f820f8, 0xffff0026};
OamSourceEntry gFileTableSlot9Tables5Entry1 = {0x41f820f8, 0xffff0002};
OamSourceEntry gFileTableSlot9Tables6Entry27 = {0x61f820f8, 0xffff000c};
OamSourceEntry gFileTableSlot9Tables5Entry9 = {0x81f020f0, 0xffff1018};
OamSourceEntry gGoombaDrawEntry0 = {0x91f120e0, 0xffff2000};
OamSourceEntry gGoombaDrawEntry30[2] = {{0x91f020e0, 0x2020}, {0x91ef60e8, 0xffff20d2}};
OamSourceEntry gGoombaDrawEntry31[2] = {{0x91f020e0, 0x2028}, {0x91ef60e6, 0xffff20d6}};
OamSourceEntry gGoombaDrawEntry32[2] = {{0x91f020e0, 0x2030}, {0x91f060e5, 0xffff20da}};
OamSourceEntry gGoombaDrawEntry33[2] = {{0x91f020e0, 0x2038}, {0x91f060e4, 0xffff20de}};
OamSourceEntry *gFileTableSlot0Tables0[4] = {&gSelectedLeftEdgeEntry, &gSelectedRightEdgeEntry,
                                             gFileTableSlot0Tables0Entry2, &gFileTableSlot0Tables0Entry3};
OamSourceEntry gFileTableSlot17Tables0Entry23[2] = {{0x51f920f0, 0x204e}, {0x11f1a0f0, 0xffff2050}};
OamSourceEntry gGoombaDrawEntry18[2] = {{0x11e720f3, 0x2088}, {0x91ef20e3, 0xffff2089}};
OamSourceEntry gFileTableSlot17Tables0Entry27[2] = {{0x91fda0de, 0x205e}, {0x51f5a0de, 0xffff2062}};
OamSourceEntry gGoombaDrawEntry23[2] = {{0xd20ea, 0x20b1}, {0x81ed20e2, 0xffff20b2}};
OamSourceEntry gFileTableSlot17Tables0Entry37[2] = {{0x41f820f4, 0x2098}, {0x81f060e4, 0xffff209a}};
OamSourceEntry gFileTableSlot17Tables0Entry38[2] = {{0x81f7a0e3, 0x209e}, {0x41f060ec, 0xffff20a2}};
OamSourceEntry gFileTableSlot17Tables0Entry39[2] = {{0x91f9a0e3, 0x209e}, {0x51f060eb, 0xffff20a4}};
EntryTable gProjectileTransientEntryTables[2] = {{gProjectileTransientTables0Rows, 4},
                                                 {gProjectileTransientTables1Rows, 4}};
OamSourceEntry gFileTableSlot17Tables0Entry40[2] = {{0x51f820f4, 0x2098}, {0x91f060e4, 0xffff209a}};
OamSourceEntry gGoombaDrawEntry26[2] = {{0x91f120e0, 0x2000}, {0x91f060e5, 0xffff20c2}};
OamSourceEntry gGoombaDrawEntry27[2] = {{0x91f020e0, 0x2008}, {0x91f060e5, 0xffff20c6}};
OamSourceEntry gGoombaDrawEntry28[2] = {{0x91f020e0, 0x2010}, {0x91ee60e6, 0xffff20ca}};
OamSourceEntry gGoombaDrawEntry29[2] = {{0x91f020e0, 0x2018}, {0x91ef60e6, 0xffff20ce}};
OamSourceEntry *gFileTableSlot9Tables3[5] = {&gFileTableSlot9Tables3Entry0, &gFileTableSlot9Tables3Entry1,
                                             &gFileTableSlot9Tables3Entry2, &gFileTableSlot9Tables3Entry3,
                                             &gFileTableSlot9Tables3Entry4};
OamSourceEntry gFileTableSlot17Tables0Entry34[3] = {
    {0x51fb20e2, 0x2069}, {0x91f7a0ee, 0x2086}, {0x51f420e0, 0xffff208a}};
OamSourceEntry gFileTableSlot17Tables0Entry35[3] = {
    {0x51fb20e3, 0x2069}, {0x91f7a0ef, 0x208c}, {0x51f420e0, 0xffff2090}};
OamSourceEntry gFileTableSlot17Tables0Entry36[3] = {
    {0x51fb20e4, 0x2069}, {0x91f7a0f0, 0x2092}, {0x51f320e1, 0xffff2096}};
OamSourceEntry *gFileTableSlot9Tables2[6] = {&gFileTableSlot9Tables2Entry0, &gFileTableSlot9Tables2Entry1,
                                             &gFileTableSlot9Tables2Entry2, &gFileTableSlot9Tables2Entry3,
                                             &gFileTableSlot9Tables2Entry4, &gFileTableSlot9Tables2Entry5};
OamSourceEntry gFileTableSlot17Tables0Entry28[3] = {
    {0x51fa20e5, 0x2064}, {0x51f820ee, 0x2066}, {0x11f860fe, 0xffff2068}};
OamSourceEntry gFileTableSlot17Tables0Entry29[3] = {
    {0x51fb20e3, 0x2069}, {0x91f7a0ef, 0x206b}, {0x51f420e0, 0xffff206f}};
OamSourceEntry gFileTableSlot17Tables0Entry30[3] = {
    {0x51fb20e2, 0x2069}, {0x91f7a0ee, 0x2071}, {0x51f120e1, 0xffff2075}};
OamSourceEntry gFileTableSlot17Tables0Entry31[3] = {
    {0x51fb20e1, 0x2069}, {0x91f7a0ed, 0x2077}, {0x11f160ea, 0xffff207b}};
OamSourceEntry gFileTableSlot17Tables0Entry32[3] = {
    {0x11ef60e8, 0x207c}, {0x51fb20e0, 0x2069}, {0x91f7a0ec, 0xffff207d}};
OamSourceEntry gFileTableSlot17Tables0Entry33[3] = {
    {0x51fb20e1, 0x2069}, {0x91f7a0ed, 0x2081}, {0x11f060e8, 0xffff2085}};
OamSourceEntry *gFileTableSlot9Tables8[8] = {&gFileTableSlot9Tables8Entry0, &gFileTableSlot9Tables8Entry1,
                                             &gFileTableSlot9Tables8Entry2, &gFileTableSlot9Tables8Entry3,
                                             &gFileTableSlot9Tables8Entry4, &gFileTableSlot9Tables8Entry5,
                                             &gFileTableSlot9Tables8Entry6, &gFileTableSlot9Tables8Entry7};
FileTableEntry gFileTableSlot16Table[2] = {{0xc50e06a9, gGoombaDrawEntries, 0x22, 0},
                                           {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
OamSourceEntry gFileTableSlot17Tables0Entry26[4] = {
    {0x51fc20e2, 0x2059}, {0x11f4a0e2, 0x205b}, {0x11fc60f2, 0x205c}, {0x11f420f2, 0xffff205d}};
FileTableEntry gFileTableSlot17Table[2] = {{0xc00706ad, gFileTableSlot17Tables0, 0x2a, 0},
                                           {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
OamSourceEntry *gFileTableSlot9Tables1[8] = {&gFileTableSlot9Tables1Entry0, &gFileTableSlot9Tables1Entry1,
                                             &gFileTableSlot9Tables1Entry2, &gFileTableSlot9Tables1Entry3,
                                             &gFileTableSlot9Tables1Entry4, &gFileTableSlot9Tables1Entry5,
                                             &gFileTableSlot9Tables1Entry6, &gFileTableSlot9Tables1Entry7};
FileTableEntry gFileTableSlot0Table[2] = {{0xc51a0799, gFileTableSlot0Tables0, 0x4, 0},
                                          {FILE_TABLE_ENTRY_END_FILE_ID, 0, 1, 0}};
EntryTableRow gKoopaEntryTables2Rows[3] = {{&gFileTableSlot17Tables0Entry20, 3, 0},
                                           {&gFileTableSlot17Tables0Entry21, 3, 0},
                                           {&gFileTableSlot17Tables0Entry22, 3, 0}};
EntryTableRow gProjectileTransientTables1Rows[4] = {{&gFileTableSlot9Tables1Entry4, 3, 0},
                                                    {&gFileTableSlot9Tables1Entry5, 3, 0},
                                                    {&gFileTableSlot9Tables1Entry6, 3, 0},
                                                    {&gFileTableSlot9Tables1Entry7, 3, 0}};
EntryTableRow gKoopaEntryTables1Rows[4] = {{&gFileTableSlot17Tables0Entry16, 3, 0},
                                           {&gFileTableSlot17Tables0Entry17, 3, 0},
                                           {&gFileTableSlot17Tables0Entry18, 3, 0},
                                           {&gFileTableSlot17Tables0Entry19, 2, 0}};
EntryTableRow gKoopaEntryTables5Rows[4] = {{gFileTableSlot17Tables0Entry37, 4, 0},
                                           {gFileTableSlot17Tables0Entry38, 5, 0},
                                           {gFileTableSlot17Tables0Entry39, 4, 0},
                                           {gFileTableSlot17Tables0Entry40, 4, 0}};
EntryTableRow gProjectileTransientTables0Rows[4] = {{&gFileTableSlot9Tables1Entry0, 3, 0},
                                                    {&gFileTableSlot9Tables1Entry1, 3, 0},
                                                    {&gFileTableSlot9Tables1Entry2, 3, 0},
                                                    {&gFileTableSlot9Tables1Entry3, 3, 0}};
EntryTable gKoopaEntryTables[7] = {
    {gKoopaEntryTables0Rows, 16}, {gKoopaEntryTables1Rows, 4}, {gKoopaEntryTables2Rows, 3}, {gKoopaEntryTables3Rows, 7},
    {gKoopaEntryTables4Rows, 8},  {gKoopaEntryTables5Rows, 4}, {gKoopaEntryTables6Rows, 5}};
EntryTableRow gKoopaEntryTables6Rows[5] = {{&gFileTableSlot17Tables0Entry22, 2, 0},
                                           {&gFileTableSlot17Tables0Entry21, 2, 0},
                                           {&gFileTableSlot17Tables0Entry41, 6, 0},
                                           {&gFileTableSlot17Tables0Entry21, 2, 0},
                                           {&gFileTableSlot17Tables0Entry22, 2, 0}};
OamSourceEntry *gFileTableSlot9Tables0[19] = {
    &gFileTableSlot9Tables0Entry0,  &gFileTableSlot9Tables0Entry1,  &gFileTableSlot9Tables0Entry2,
    &gFileTableSlot9Tables0Entry3,  &gFileTableSlot9Tables0Entry4,  &gFileTableSlot9Tables0Entry5,
    &gFileTableSlot9Tables0Entry6,  &gFileTableSlot9Tables0Entry7,  &gFileTableSlot9Tables0Entry8,
    &gFileTableSlot9Tables0Entry9,  &gFileTableSlot9Tables0Entry10, &gFileTableSlot9Tables0Entry11,
    &gFileTableSlot9Tables0Entry12, &gFileTableSlot9Tables0Entry13, &gFileTableSlot9Tables0Entry14,
    &gFileTableSlot9Tables0Entry15, &gFileTableSlot9Tables0Entry16, &gFileTableSlot9Tables0Entry17,
    &gFileTableSlot9Tables0Entry18};
OamSourceEntry *gFileTableSlot9Tables7[21] = {
    &gFileTableSlot9Tables7Entry0,  &gFileTableSlot9Tables7Entry1,  &gFileTableSlot9Tables7Entry2,
    &gFileTableSlot9Tables7Entry3,  &gFileTableSlot9Tables7Entry4,  &gFileTableSlot9Tables7Entry5,
    &gFileTableSlot9Tables7Entry6,  &gFileTableSlot9Tables7Entry7,  &gFileTableSlot9Tables7Entry8,
    &gFileTableSlot9Tables7Entry9,  &gFileTableSlot9Tables7Entry10, &gFileTableSlot9Tables7Entry11,
    &gFileTableSlot9Tables7Entry12, &gFileTableSlot9Tables7Entry13, &gFileTableSlot9Tables7Entry14,
    &gFileTableSlot9Tables7Entry15, &gFileTableSlot9Tables7Entry16, &gFileTableSlot9Tables7Entry17,
    &gFileTableSlot9Tables7Entry18, &gFileTableSlot9Tables7Entry19, &gFileTableSlot9Tables7Entry20};
EntryTableRow gKoopaEntryTables3Rows[7] = {
    {gFileTableSlot17Tables0Entry23, 3, 0},  {&gFileTableSlot17Tables0Entry24, 3, 0},
    {&gFileTableSlot17Tables0Entry25, 3, 0}, {gFileTableSlot17Tables0Entry26, 2, 0},
    {gFileTableSlot17Tables0Entry27, 3, 0},  {gFileTableSlot17Tables0Entry28, 6, 0},
    {&gFileTableSlot17Tables0Entry2, 3, 0}};
OamSourceEntry *gFileTableSlot9Tables5[23] = {
    &gFileTableSlot9Tables5Entry0,  &gFileTableSlot9Tables5Entry1,  &gFileTableSlot9Tables5Entry2,
    &gFileTableSlot9Tables5Entry3,  &gFileTableSlot9Tables5Entry4,  &gFileTableSlot9Tables5Entry5,
    &gFileTableSlot9Tables5Entry6,  &gFileTableSlot9Tables5Entry7,  &gFileTableSlot9Tables5Entry8,
    &gFileTableSlot9Tables5Entry9,  &gFileTableSlot9Tables5Entry10, &gFileTableSlot9Tables5Entry11,
    &gFileTableSlot9Tables5Entry12, &gFileTableSlot9Tables5Entry13, &gFileTableSlot9Tables5Entry14,
    &gFileTableSlot9Tables5Entry15, &gFileTableSlot9Tables5Entry16, &gFileTableSlot9Tables5Entry17,
    &gFileTableSlot9Tables5Entry18, &gFileTableSlot9Tables5Entry19, &gFileTableSlot9Tables5Entry20,
    &gFileTableSlot9Tables5Entry21, &gFileTableSlot9Tables5Entry22};
EntryTableRow gKoopaEntryTables4Rows[8] = {
    {gFileTableSlot17Tables0Entry29, 3, 0}, {gFileTableSlot17Tables0Entry30, 3, 0},
    {gFileTableSlot17Tables0Entry31, 3, 0}, {gFileTableSlot17Tables0Entry32, 3, 0},
    {gFileTableSlot17Tables0Entry33, 3, 0}, {gFileTableSlot17Tables0Entry34, 3, 0},
    {gFileTableSlot17Tables0Entry35, 3, 0}, {gFileTableSlot17Tables0Entry36, 3, 0}};
OamSourceEntry *gFileTableSlot9Tables6[32] = {
    &gFileTableSlot9Tables6Entry0,  &gFileTableSlot9Tables6Entry1,  &gFileTableSlot9Tables6Entry2,
    &gFileTableSlot9Tables6Entry3,  &gFileTableSlot9Tables6Entry4,  &gFileTableSlot9Tables6Entry5,
    &gFileTableSlot9Tables6Entry6,  &gFileTableSlot9Tables6Entry7,  &gFileTableSlot9Tables6Entry8,
    &gFileTableSlot9Tables6Entry9,  &gFileTableSlot9Tables6Entry10, &gFileTableSlot9Tables6Entry11,
    &gFileTableSlot9Tables6Entry12, &gFileTableSlot9Tables6Entry13, &gFileTableSlot9Tables6Entry14,
    &gFileTableSlot9Tables6Entry15, &gFileTableSlot9Tables6Entry16, &gFileTableSlot9Tables6Entry17,
    &gFileTableSlot9Tables6Entry18, &gFileTableSlot9Tables6Entry19, &gFileTableSlot9Tables6Entry20,
    &gFileTableSlot9Tables6Entry21, &gFileTableSlot9Tables6Entry22, &gFileTableSlot9Tables6Entry23,
    &gFileTableSlot9Tables6Entry24, &gFileTableSlot9Tables6Entry25, &gFileTableSlot9Tables6Entry26,
    &gFileTableSlot9Tables6Entry27, &gFileTableSlot9Tables6Entry28, &gFileTableSlot9Tables6Entry29,
    &gFileTableSlot9Tables6Entry30, &gFileTableSlot9Tables6Entry31};
OamSourceEntry *gGoombaDrawEntries[34] = {
    &gGoombaDrawEntry0,  &gGoombaDrawEntry1,  &gGoombaDrawEntry2,  &gGoombaDrawEntry3,  &gGoombaDrawEntry4,
    &gGoombaDrawEntry5,  &gGoombaDrawEntry6,  &gGoombaDrawEntry7,  &gGoombaDrawEntry8,  &gGoombaDrawEntry9,
    &gGoombaDrawEntry10, &gGoombaDrawEntry11, &gGoombaDrawEntry12, &gGoombaDrawEntry13, &gGoombaDrawEntry14,
    &gGoombaDrawEntry15, &gGoombaDrawEntry16, &gGoombaDrawEntry17, gGoombaDrawEntry18,  &gGoombaDrawEntry19,
    &gGoombaDrawEntry20, &gGoombaDrawEntry21, &gGoombaDrawEntry22, gGoombaDrawEntry23,  &gGoombaDrawEntry24,
    &gGoombaDrawEntry25, gGoombaDrawEntry26,  gGoombaDrawEntry27,  gGoombaDrawEntry28,  gGoombaDrawEntry29,
    gGoombaDrawEntry30,  gGoombaDrawEntry31,  gGoombaDrawEntry32,  gGoombaDrawEntry33};
FileTableEntry gFileTableSlot9Table[10] = {
    {0xc50d06a8, gFileTableSlot9Tables0, 0x13, 0x0}, {0xc50a06a2, gFileTableSlot9Tables1, 0x8, 0x0},
    {0xc51106b2, gFileTableSlot9Tables2, 0x6, 0x0},  {0xc51006b1, gFileTableSlot9Tables3, 0x5, 0x0},
    {0xc509069b, gFirstPartsFrameEntries, 0x2, 0x0}, {0xc502068b, gFileTableSlot9Tables5, 0x17, 0x0},
    {0xc501068a, gFileTableSlot9Tables6, 0x20, 0x0}, {0xc50c06a3, gFileTableSlot9Tables7, 0x15, 0x0},
    {0xc51306bc, gFileTableSlot9Tables8, 0x8, 0x0},  {FILE_TABLE_ENTRY_END_FILE_ID, 0x0, 0x1, 0x0}};
OamSourceEntry *gFileTableSlot17Tables0[42] = {
    &gFileTableSlot17Tables0Entry0,  &gFileTableSlot17Tables0Entry1,  &gFileTableSlot17Tables0Entry2,
    &gFileTableSlot17Tables0Entry3,  &gFileTableSlot17Tables0Entry4,  &gFileTableSlot17Tables0Entry5,
    &gFileTableSlot17Tables0Entry6,  &gFileTableSlot17Tables0Entry7,  &gFileTableSlot17Tables0Entry8,
    &gFileTableSlot17Tables0Entry9,  &gFileTableSlot17Tables0Entry10, &gFileTableSlot17Tables0Entry11,
    &gFileTableSlot17Tables0Entry12, &gFileTableSlot17Tables0Entry13, &gFileTableSlot17Tables0Entry14,
    &gFileTableSlot17Tables0Entry15, &gFileTableSlot17Tables0Entry16, &gFileTableSlot17Tables0Entry17,
    &gFileTableSlot17Tables0Entry18, &gFileTableSlot17Tables0Entry19, &gFileTableSlot17Tables0Entry20,
    &gFileTableSlot17Tables0Entry21, &gFileTableSlot17Tables0Entry22, gFileTableSlot17Tables0Entry23,
    &gFileTableSlot17Tables0Entry24, &gFileTableSlot17Tables0Entry25, gFileTableSlot17Tables0Entry26,
    gFileTableSlot17Tables0Entry27,  gFileTableSlot17Tables0Entry28,  gFileTableSlot17Tables0Entry29,
    gFileTableSlot17Tables0Entry30,  gFileTableSlot17Tables0Entry31,  gFileTableSlot17Tables0Entry32,
    gFileTableSlot17Tables0Entry33,  gFileTableSlot17Tables0Entry34,  gFileTableSlot17Tables0Entry35,
    gFileTableSlot17Tables0Entry36,  gFileTableSlot17Tables0Entry37,  gFileTableSlot17Tables0Entry38,
    gFileTableSlot17Tables0Entry39,  gFileTableSlot17Tables0Entry40,  &gFileTableSlot17Tables0Entry41};
EntryTableRow gKoopaEntryTables0Rows[16] = {
    {&gFileTableSlot17Tables0Entry0, 3, 0},  {&gFileTableSlot17Tables0Entry1, 3, 0},
    {&gFileTableSlot17Tables0Entry2, 3, 0},  {&gFileTableSlot17Tables0Entry3, 3, 0},
    {&gFileTableSlot17Tables0Entry4, 3, 0},  {&gFileTableSlot17Tables0Entry5, 3, 0},
    {&gFileTableSlot17Tables0Entry6, 3, 0},  {&gFileTableSlot17Tables0Entry7, 3, 0},
    {&gFileTableSlot17Tables0Entry8, 3, 0},  {&gFileTableSlot17Tables0Entry9, 3, 0},
    {&gFileTableSlot17Tables0Entry10, 3, 0}, {&gFileTableSlot17Tables0Entry11, 3, 0},
    {&gFileTableSlot17Tables0Entry12, 3, 0}, {&gFileTableSlot17Tables0Entry13, 3, 0},
    {&gFileTableSlot17Tables0Entry14, 3, 0}, {&gFileTableSlot17Tables0Entry15, 3, 0}};
OamSourceEntry gFileTableSlot0Tables0Entry2[28] = {
    {0x90500000, 0x1}, {0x905000e0, 0x1}, {0xb0500018, 0x5},       {0xa0300018, 0x9}, {0x80300000, 0xd},
    {0x803000e0, 0xd}, {0x803000c8, 0x9}, {0xa0100018, 0x9},       {0x80100000, 0xd}, {0x801000e0, 0xd},
    {0x801000c8, 0x9}, {0x905000c8, 0x5}, {0xa1f00018, 0x9},       {0x81f00000, 0xd}, {0x81f000e0, 0xd},
    {0x81f000c8, 0x9}, {0xa1d00018, 0x9}, {0x81d00000, 0xd},       {0x81d000e0, 0xd}, {0x81d000c8, 0x9},
    {0xa1b00018, 0x9}, {0x81b00000, 0xd}, {0x81b000e0, 0xd},       {0x81b000c8, 0x9}, {0x81900000, 0x1},
    {0x819000e0, 0x1}, {0xa1900018, 0x5}, {0x819000c8, 0xffff0005}};
FileTableSlot gFileTableSlots[29] = {{gFileTableSlot0Table, 0},
                                     {&gFileTableSlot1Table, 0},
                                     {&gFileTableSlot2Table, 0},
                                     {gFileTableSlot3Table, 0},
                                     {gFileTableSlot4Table, 0},
                                     {gFileTableSlot5Table, 0},
                                     {&gFileTableSlot6Table, 0},
                                     {&gFileTableSlot7Table, 0},
                                     {gFileTableSlot8Table, 0},
                                     {gFileTableSlot9Table, 0},
                                     {&gFileTableSlot10Table, 0},
                                     {gFileTableSlot11Table, 0},
                                     {&gFileTableSlot12Table, 0},
                                     {&gFileTableSlot13Table, 0},
                                     {gFileTableSlot14Table, 0},
                                     {gFileTableSlot15Table, 0},
                                     {gFileTableSlot16Table, 0},
                                     {gFileTableSlot17Table, 0},
                                     {&gFileTableSlot18Table, 0},
                                     {&gFileTableSlot19Table, 0},
                                     {&gFileTableSlot20Table, 0},
                                     {&gFileTableSlot21Table, 0},
                                     {&gFileTableSlot22Table, 0},
                                     {&gFileTableSlot23Table, 0},
                                     {&gFileTableSlot24Table, 0},
                                     {&gFileTableSlot25Table, 0},
                                     {&gFileTableSlot26Table, 0},
                                     {&gFileTableSlot27Table, 0},
                                     {NULL, 0}};
