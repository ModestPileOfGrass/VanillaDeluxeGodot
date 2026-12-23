#pragma once

#include "types.h"

class PlaneVector;

void DrawParticlePool(void);

void AdvanceParticlePool(void);

void AddToParticlePool(s32 kind, s16 frames, PlaneVector *position, PlaneVector *velocityOrStartPos,
                       PlaneVector *gravityOrEndPos, void (*arrivalFunc)());
