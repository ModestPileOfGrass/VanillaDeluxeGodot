#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/touch_button_particle_entry_lists.h"

OamSourceEntry gParticleEntryList0[1] = {{0x1fc00fc, 0xffffe2b0}};
OamSourceEntry gParticleEntryList1[1] = {{0x1fc00fc, 0xffffe290}};
OamSourceEntry gParticleEntryList2[1] = {{0x1fc00fc, 0xffffe295}};
OamSourceEntry gParticleEntryList3[1] = {{0x41f800f8, 0xffffe291}};
OamSourceEntry gParticleEntryList4[1] = {{0x41f800f8, 0xffffe293}};
OamSourceEntry *gParticleEntryLists[5] = {gParticleEntryList0, gParticleEntryList1, gParticleEntryList2,
                                          gParticleEntryList3, gParticleEntryList4};
