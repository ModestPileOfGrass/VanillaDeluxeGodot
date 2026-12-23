#pragma once

#include "types.h"

class HeightBump;

typedef void (HeightBump::*HeightBumpFn)();

class HeightBump {
public:
    BOOL TryStart(s32 bumpColumn, s32 ownerSlot);
    void AdvanceHandler();
    void Init(s32 bumpColumn);
    void StartRise();
    void Reset();
    void AdvanceRiseAndFall();
    void NopHandler();

    /* 00 */ HeightBumpFn mHandlerFunc;
    /* 08 */ s32 mCenterX;
    /* 0c */ s32 mRiseSpeed;
    /* 10 */ s32 mHeight;
    /* 14 */ s8 mOwnerSlot;
    /* 15 */ u8 pad_15[3];
};
