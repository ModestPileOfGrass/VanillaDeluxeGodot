#pragma once

#include "types.h"
#include "ov091/wave_surface.h"

struct ProcessKindRecord;

extern ProcessKindRecord gSineWaveSurfaceRecord;

class SineWaveSurface : public WaveSurface {
public:
    SineWaveSurface() {}
    virtual ~SineWaveSurface() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
};
