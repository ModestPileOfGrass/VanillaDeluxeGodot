#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/pile_entries_by_index_mod4.h"

OamSourceEntry gPileEntriesByIndexMod40[1] = {{0x81f040f8, 0xffff0080}};
OamSourceEntry gPileEntriesByIndexMod41[1] = {{0x81f000f0, 0xffff000b}};
OamSourceEntry gPileEntriesByIndexMod42[1] = {{0x81f040f8, 0xffff0084}};
OamSourceEntry gPileEntriesByIndexMod43[1] = {{0x81f040f8, 0xffff0088}};
OamSourceEntry *gPileEntriesByIndexMod4[4] = {gPileEntriesByIndexMod40, gPileEntriesByIndexMod41,
                                              gPileEntriesByIndexMod42, gPileEntriesByIndexMod43};
