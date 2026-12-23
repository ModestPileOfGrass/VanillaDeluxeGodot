#pragma once
#include "types.h"
#include "ov120/i_test_kui.h"

class ITestKui;

class Collider;

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);
void AddSurfaceRipple(s32 ripplePosition, s32 amplitudeIndex);

extern ITestKuiFn gComputeLinearDecreaseFunc;
extern ITestKuiFn gLookupShortEaseFunc;
extern ITestKuiFn gLookupLongEaseFunc;
extern ITestKuiFn gLookupMediumEaseFunc;
extern ITestKuiFn gLookupShortEaseReversedFunc;
