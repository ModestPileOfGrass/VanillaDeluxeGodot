#pragma once

#include "types.h"
#include "main/file_slot.h"

class WavePlatform;

class Vector;

class PlatformRef {
public:
    Vector *GetPlatformPos();
    u8 IsRiderOn(s32 index);
    u32 IsAnyRiderOn();
    void StartFallAndClearPlatform();
    void StartWave();
    void SetPlatformY(s32 newY);
    void RequestEndAndClearPlatform();
    void SetPlatform(WavePlatform *platform);

    /* 00 */ WavePlatform *mPlatform;
};
