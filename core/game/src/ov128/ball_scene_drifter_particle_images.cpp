#include "main/sub_oam_entries.h"
#include "ov128/ball_scene_drifter_particle_images.h"

OamSourceEntry *gDrifterParticleImages[5] = {gDrifterParticle0Entries, gDrifterParticle1Entries,
                                             gDrifterParticle2Entries, gDrifterParticle3Entries,
                                             gDrifterParticle4Entries};
OamSourceEntry gDrifterParticle1Entries[1] = {{0x1fc00fc, 0xffff0081}};
OamSourceEntry gDrifterParticle2Entries[1] = {{0x1fc00fc, 0xffff0082}};
OamSourceEntry gDrifterParticle3Entries[1] = {{0x1fc00fc, 0xffff0083}};
OamSourceEntry gDrifterParticle4Entries[1] = {{0x1fc00fc, 0xffff0084}};
OamSourceEntry gStartPosEntries[1] = {{0x81f000f0, 0xffff2000}};
OamSourceEntry gDrifterParticle0Entries[1] = {{0x1fc00fc, 0xffff0080}};
OamSourceEntry *gStartPosOamEntry = gStartPosEntries;
