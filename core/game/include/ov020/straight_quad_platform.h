#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "ov010/tile_follower_platform_scale.h"

struct ProcessKindRecord;

extern ProcessKindRecord gStraightQuadPlatformRecord;

class StraightQuadPlatform : public ThreePartQuadObject {
public:
    StraightQuadPlatform() {}
    virtual ~StraightQuadPlatform() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();

    /* 430 */ AngleLine mLine;
    /* 4a0 */ u8 mIsEndIfOutOfBoundsSkipped;
    /* 4a1 */ u8 pad_4a1[3];
};
