#include "main/sub_oam_entries.h"
#include "ov129/extra_entries_by_image_index.h"
#include "ov129/multi_roamer_trap_scene.h"
#include "ov129/reflecting_image_entries.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"
#include "ov129/entries_and_counters.h"
#include "main/common.h"
#include "main/byte_exchange.h"
#include "ov127/upper_entry_records.h"

OamSourceEntry *gExtraEntriesByImageIndex[5] = {gExtraEntriesForImageIndex0, gExtraEntriesForImageIndex1,
                                                gExtraEntriesForImageIndex2, gExtraEntriesForImageIndex3,
                                                gExtraEntriesForImageIndex4};
OamSourceEntry gExtraEntriesForImageIndex4[4] = {
    {0x51d800f8, 0x700e}, {0x401800f8, 0x700e}, {0xd00080e0, 0x7008}, {0xc1e080e0, 0xffff7008}};
OamSourceEntry gExtraEntriesForImageIndex2[4] = {
    {0x51d800f8, 0x708c}, {0x401800f8, 0x708c}, {0xd00080e0, 0x7008}, {0xc1e080e0, 0xffff7008}};
OamSourceEntry gExtraEntriesForImageIndex3[4] = {
    {0x51d800f8, 0x70cc}, {0x401800f8, 0x70cc}, {0xd00080e0, 0x7008}, {0xc1e080e0, 0xffff7008}};
OamSourceEntry gExtraEntriesForImageIndex0[4] = {
    {0x51d800f8, 0x700c}, {0x401800f8, 0x700c}, {0xd00080e0, 0x7008}, {0xc1e080e0, 0xffff7008}};
OamSourceEntry gExtraEntriesForImageIndex1[4] = {
    {0x51d800f8, 0x704c}, {0x401800f8, 0x704c}, {0xd00080e0, 0x7008}, {0xc1e080e0, 0xffff7008}};
