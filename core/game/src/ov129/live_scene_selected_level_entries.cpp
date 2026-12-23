#include "main/sub_oam_entries.h"
#include "ov129/live_scene_selected_level_entries.h"
#include "ov129/common.h"

OamSourceEntry *gSelectedLevelEntries[3] = {gSelectedLevelEntry0, gSelectedLevelEntry1, gSelectedLevelEntry2};
OamSourceEntry gSelectedLevelEntry1[4] = {
    {0x58000, 0x825d}, {0x41f60000, 0x825e}, {0x81ea40f0, 0x821b}, {0xa80f0, 0xffff821f}};
OamSourceEntry gSelectedLevelEntry0[4] = {
    {0x58000, 0x825c}, {0x41f60000, 0x825e}, {0x81ea40f0, 0x821b}, {0xa80f0, 0xffff821f}};
OamSourceEntry gSelectedLevelEntry2[4] = {
    {0x58000, 0x825b}, {0x41f60000, 0x825e}, {0x81ea40f0, 0x821b}, {0xa80f0, 0xffff821f}};
