#include "main/sub_oam_entries.h"
#include "ov129/catcher_marker_entries.h"
#include "ov129/multi_catcher_scene.h"
#include "ov129/catcher_entries.h"
#include "types.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov127/upper_entry_records.h"

OamSourceEntry gCatcherMarkerEntry0[1] = {{0x41f800f8, 0xffff7014}};
OamSourceEntry gCatcherMarkerEntry1[1] = {{0x41f800f8, 0xffff3014}};
OamSourceEntry gCatcherMarkerEntry2[1] = {{0x41f800f8, 0xffff2014}};
OamSourceEntry gCatcherMarkerEntry3[1] = {{0x41f800f8, 0xffff4014}};
OamSourceEntry *gCatcherMarkerEntries[4] = {gCatcherMarkerEntry0, gCatcherMarkerEntry1, gCatcherMarkerEntry2,
                                            gCatcherMarkerEntry3};
