#include "main/sub_oam_entries.h"
#include "ov129/catcher_entries.h"
#include "ov129/multi_catcher_scene.h"
#include "ov129/catcher_marker_entries.h"
#include "types.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov127/upper_entry_records.h"

OamSourceEntry *gCatcherEntries[4] = {gCatcherEntry0, gCatcherEntry1, gCatcherEntry2, gCatcherEntry3};
OamSourceEntry gCatcherEntry1[5] = {
    {0x80080000, 0x1090}, {0x91d84001, 0x1090}, {0x81d84011, 0x10d0}, {0x81e800f3, 0x301a}, {0x800880f3, 0xffff301e}};
OamSourceEntry gCatcherEntry2[5] = {
    {0x80080000, 0x1090}, {0x91d84001, 0x1090}, {0x81d84011, 0x10d0}, {0x81e800f3, 0x201a}, {0x800880f3, 0xffff201e}};
OamSourceEntry gCatcherEntry3[5] = {
    {0x80080000, 0x1090}, {0x91d84001, 0x1090}, {0x81d84011, 0x10d0}, {0x81e800f3, 0x401a}, {0x800880f3, 0xffff401e}};
OamSourceEntry gCatcherEntry0[5] = {
    {0x80080000, 0x1090}, {0x91d84001, 0x1090}, {0x81d84011, 0x10d0}, {0x81e800f3, 0x701a}, {0x800880f3, 0xffff701e}};
