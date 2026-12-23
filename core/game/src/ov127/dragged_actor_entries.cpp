#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dragged_actor_entries.h"

OamSourceEntry gDraggedActor1Entries[1] = {{0x81f000f0, 0xffff0008}};
OamSourceEntry gDraggedActor0Entries[1] = {{0x81f000f0, 0xffff0004}};
OamSourceEntry gDraggedActor2Entries[1] = {{0x81f000f0, 0xffff4004}};
OamSourceEntry gDraggedActor3Entries[1] = {{0x81f000f0, 0xffff4008}};
OamSourceEntry gDraggedActor4Entries[1] = {{0x81f000f0, 0xffff3004}};
OamSourceEntry gDraggedActor5Entries[1] = {{0x81f000f0, 0xffff3008}};
OamSourceEntry gDraggedActor6Entries[1] = {{0x81f000f0, 0xffff2004}};
OamSourceEntry gDraggedActor7Entries[1] = {{0x81f000f0, 0xffff2008}};
OamSourceEntry gDraggedActor8Entries[1] = {{0x41f800f8, 0xffff1012}};
OamSourceEntry gDraggedActor10Entries[1] = {{0x81f000f0, 0xffff1052}};
OamSourceEntry gDraggedActor9Entries[4] = {
    {0x41f000f0, 0x1014}, {0x500000f0, 0x1014}, {0x61f00000, 0x1014}, {0x70000000, 0xffff1014}};
OamSourceEntry *gDraggedActorEntries[13] = {
    gDraggedActor0Entries,  gDraggedActor1Entries,  gDraggedActor2Entries, gDraggedActor3Entries, gDraggedActor4Entries,
    gDraggedActor5Entries,  gDraggedActor6Entries,  gDraggedActor7Entries, gDraggedActor8Entries, gDraggedActor9Entries,
    gDraggedActor10Entries, gDraggedActor11Entries, gDraggedActor12Entries};
OamSourceEntry gDraggedActor11Entries[13] = {
    {0x1ec80ef, 0x1016},  {0x1fc00ed, 0x1017},  {0x340ee, 0x1018},       {0xe00fb, 0x1037}, {0x31ee40ed, 0x1077},
    {0xd00f5, 0x1058},    {0x11e900fa, 0x1058}, {0x100c8005, 0x1056},    {0x2400d, 0x1077}, {0x1f90013, 0x1017},
    {0x21f70010, 0x1057}, {0x1ed8007, 0x1056},  {0x31eb0001, 0xffff1037}};
OamSourceEntry gDraggedActor12Entries[13] = {
    {0x1ed00e3, 0x1057},  {0x400e2, 0x1038},    {0xc00e4, 0x1058},       {0xd000b, 0x1079},   {0x1f10011, 0x1038},
    {0x20110006, 0x1058}, {0x1e500f3, 0x1057},  {0x1500f7, 0x1058},      {0x1e30002, 0x1079}, {0x1f500e1, 0x1038},
    {0x101400ed, 0x1057}, {0x21fe000f, 0x1057}, {0x31e8000a, 0xffff1057}};
