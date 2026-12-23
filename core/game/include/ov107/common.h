#pragma once
#include "types.h"

class PendulumChain;

typedef s32 (PendulumChain::*PendulumChainFn)();

BOOL LoadTextureById(u32 fileId);

s32 ComputeAngleFromSineRatio(s32 numerator, s32 denominator);

extern PendulumChainFn gPendulumChainHandlersByRiderDriven[2];

class Vector;

class SlotPlayer;
