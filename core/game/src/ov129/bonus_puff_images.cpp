#include "main/sub_oam_entries.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "ov129/multi_piece_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"

OamSourceEntry *gBonusImage = gBonusEntries;
OamSourceEntry gBonusPuffImage1Entries[1] = {{0x1f800f8, 0xffff71a7}};
OamSourceEntry gBonusPuffImage2Entries[1] = {{0x1f800f8, 0xffff71c7}};
OamSourceEntry gBonusPuffImage7Entries[1] = {{0x1f800f8, 0xffff41e7}};
OamSourceEntry gBonusPuffImage4Entries[1] = {{0x1f800f8, 0xffff4187}};
OamSourceEntry gBonusPuffImage5Entries[1] = {{0x1f800f8, 0xffff41a7}};
OamSourceEntry gBonusPuffImage6Entries[1] = {{0x1f800f8, 0xffff41c7}};
OamSourceEntry gBonusPuffImage3Entries[1] = {{0x1f800f8, 0xffff71e7}};
OamSourceEntry gBonusEntries[1] = {{0x41f800f8, 0xffff6016}};
OamSourceEntry gBonusPuffImage0Entries[1] = {{0x1f800f8, 0xffff7187}};
OamSourceEntry *gBonusPuffImages[8] = {gBonusPuffImage0Entries, gBonusPuffImage1Entries, gBonusPuffImage2Entries,
                                       gBonusPuffImage3Entries, gBonusPuffImage4Entries, gBonusPuffImage5Entries,
                                       gBonusPuffImage6Entries, gBonusPuffImage7Entries};
