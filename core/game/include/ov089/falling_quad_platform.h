#pragma once

#include "types.h"
#include "ov010/tile_follower_platform_scale.h"
#include "main/second_startup_screen.h"

struct ProcessKindRecord;

class Process;

Process *CreateFallingQuadPlatform(void);

extern ProcessKindRecord gFallingQuadPlatformRecord;

class FallingQuadPlatform;

typedef BOOL (FallingQuadPlatform::*FallingQuadPlatformFn)(s32);

// FallingQuadPlatform: waits for an object of group 1 on its line, then falls; in every state it asks to end when out
// of bounds.
class FallingQuadPlatform : public ThreePartQuadObject {
public:
    FallingQuadPlatform() {}
    virtual ~FallingQuadPlatform() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceFall(s32 funcArgument);
    BOOL AdvanceUntilRiddenThenFall(s32 funcArgument);
    BOOL IsPlayerOnLine();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(FallingQuadPlatformFn newFunc, s32 funcArgument);

    /* 430 */ AngleLine mLine;
    /* 4a0 */ Vector mDrawOffset;
    /* 4b0 */ FallingQuadPlatformFn mCurrentFunc;
    /* 4b8 */ s32 mLength;
    /* 4bc */ s8 mCurrentFuncStep;
    /* 4bd */ u8 pad_4bd[3];
};
