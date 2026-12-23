#pragma once

#include "types.h"

struct ChainParams;
struct DirectionFactors;

void LoadNinePartQuadFiles(void);

#define SHAKE_BIT_NUDGE_LIGHT 2

#define SHAKE_BIT_NUDGE_HEAVY 4

struct Shake {
    /* 00 */ u32 mMagnitudeTarget;
    /* 04 */ u32 mMagnitude;
    /* 08 */ u32 mEaseFactor;
    /* 0c */ u32 mMaxEaseStep;
    /* 10 */ u32 mMinEaseStep;
    /* 14 */ u32 mBits;
};

// Shake.mBits: StartShake with applyBits set records rect-mask bits for the knock-up and the light and heavy nudge.
#define SHAKE_BIT_KNOCK_UP 1

extern const ChainParams gDefaultChainParams[2];

extern const u32 gNinePartQuadFileIds[5];

extern u32 gShakePresets[10][6];

extern Shake gShakes[2];

void StartShake(s32 presetIndex, u32 bitIndex, u32 slotIndex, BOOL applyBits);

void StartShakeOnSlotAndMatchingOther(s32 presetIndex, u32 matchValue, u32 slotIndex);

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);

void SetShake(s32 slotIndex, Shake *shake);

void ClearShakesWrapper(void);

void ClearShakes(void);

extern DirectionFactors gShakeDirections[];

void ClearShakesWrapper2(void);
