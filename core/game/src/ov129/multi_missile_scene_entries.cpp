#include "main/sub_oam_entries.h"
#include "ov129/multi_missile_scene_entries.h"
#include "ov129/multi_missile_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/player_counter_tally.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"

OamSourceEntry *gTeamLineupEntryLists[1] = {gTeamLineupEntries};
OamSourceEntry gTeamLineupEntries[24] = {
    {0x800000f5, 0x611c}, {0x81e400eb, 0x6118}, {0x1e04008, 0x71b5},  {0x1f00008, 0x71b7},   {0x1f04000, 0x71b5},
    {0x0, 0x71b7},        {0x40f8, 0x71b5},     {0x1000f8, 0x71b7},   {0x1040f0, 0x71b5},    {0x2000f0, 0x71b7},
    {0x41c04018, 0x71a0}, {0x41e04018, 0x71a4}, {0x40004018, 0x71a8}, {0x40204018, 0x71ac},  {0x404018, 0x71b0},
    {0x1d04010, 0x7182},  {0x1e00010, 0x7184},  {0x2040e8, 0x31b2},   {0x3000e8, 0x31b4},    {0x41b840e0, 0x7185},
    {0x41d840e0, 0x7189}, {0x41f840e0, 0x718d}, {0x401840e0, 0x7191}, {0x3840e0, 0xffff7195}};
