#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct BoundsRecord;

class Process;

struct ProcessKindRecord;

class FallingPlatform;

Process *CreateFallingPlatform(void);

extern ProcessKindRecord gFallingPlatformRecord;

class FallingPlatform;

typedef BOOL (FallingPlatform::*FallingPlatformFn)();

class FallingPlatform : public ReactiveObject {
public:
    FallingPlatform() {}
    virtual ~FallingPlatform() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceJitterThenFall();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(FallingPlatformFn *newFuncEntry);

    /* 3f4 */ FallingPlatformFn *mCurrentFuncEntry;
    /* 3f8 */ Bounds mBounds;
    /* 464 */ Vector mBoundsScale;
    /* 474 */ s32 mOffsetX;
    /* 478 */ u16 mFallTimer;
    /* 47a */ u16 mUnk_47a;
    /* 47c */ s8 mUnk_47c[2];
    /* 47e */ s8 mCurrentFuncStep;
    /* 47f */ u8 pad_47f;
};

extern FallingPlatformFn gFallingPlatformDefaultFuncEntry;
extern BoundsRecord gFallingPlatformBoundsRecord;
