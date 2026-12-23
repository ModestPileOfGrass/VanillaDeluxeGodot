#pragma once

#include "types.h"

extern const u16 gRippleAnglesPerCall[4];
extern const u32 gRippleAmplitudes[4];

struct Ripple;

typedef void (Ripple::*RippleFn)();

struct Ripple {
    /* 000 */ s32 mHeights[64];
    /* 100 */ RippleFn mHandlerFunc;
    /* 108 */ s32 mPosX;
    /* 10c */ s32 mAmplitude;
    /* 110 */ u16 mAnglePerCall;
    /* 112 */ u16 mAngle;
    /* 114 */ u8 mTimer;
    /* 115 */ u8 mHeadIndex;
    /* 116 */ u8 pad_116[2];
    void AdvanceActive();
    void NopHandler();
    void PushSampleAndDecayHeights();
    void DecayHeights();
    void StartAtPosition(s32 posX, u32 amplitude);
    void AdvanceHandlerFunc();
    void ResetAnglePerCallAndStop(u8 anglePerCallIndex);
};
