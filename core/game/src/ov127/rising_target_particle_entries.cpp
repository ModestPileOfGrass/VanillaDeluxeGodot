#include "main/sub_oam_entries.h"
#include "ov127/upper_entry_records.h"
#include "ov127/rising_target_particle_entries.h"

OamSourceEntry *gRisingTargetParticleEntries[1] = {gRisingTargetParticleEntries0};
OamSourceEntry gParticlePoolEntriesByImage1[1] = {{0x41f800f8, 0xffff2093}};
OamSourceEntry gParticlePoolEntriesByImage2[1] = {{0x1fc00fc, 0xffff20b0}};
OamSourceEntry gParticlePoolEntriesByImage3[1] = {{0x1fc00fc, 0xffff2090}};
OamSourceEntry gRisingTargetParticleEntries0[1] = {{0x41f800f8, 0xffff208c}};
OamSourceEntry gParticlePoolEntriesByImage0[1] = {{0x41f800f8, 0xffff2091}};
OamSourceEntry *gParticlePoolEntriesByImage[4] = {gParticlePoolEntriesByImage0, gParticlePoolEntriesByImage1,
                                                  gParticlePoolEntriesByImage2, gParticlePoolEntriesByImage3};
