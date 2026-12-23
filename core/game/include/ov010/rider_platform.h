#pragma once

#include "types.h"
#include "ov010/rider_platform_riders.h"

struct ProcessKindRecord;

extern ProcessKindRecord gWavePlatformRecord;

class Process;

class WavePlatform : public RiderPlatform {
public:
    virtual ~WavePlatform() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
};

Process *CreateWavePlatform(void);
