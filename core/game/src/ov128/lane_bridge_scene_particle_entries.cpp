#include "main/sub_oam_entries.h"
#include "ov128/lane_bridge_scene_particle_entries.h"

OamSourceEntry *gParticleOamEntriesByAge[4] = {gLaneBridgeParticleEntry0, gLaneBridgeParticleEntry1,
                                               gLaneBridgeParticleEntry2, gLaneBridgeParticleEntry3};
OamSourceEntry gLaneBridgeParticleEntry1[1] = {{0x1f800f8, 0xffff003f}};
OamSourceEntry gLaneBridgeParticleEntry2[1] = {{0x1f800f8, 0xffff005f}};
OamSourceEntry gLaneBridgeParticleEntry0[1] = {{0x1f800f8, 0xffff001f}};
OamSourceEntry gLaneBridgeParticleEntry3[1] = {{0x1f800f8, 0xffff007f}};
