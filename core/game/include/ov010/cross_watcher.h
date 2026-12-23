#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gKindRecord49;

class Process;

Process *CreateCrossWatcher(void);

class CrossWatcher : public ReactiveObject {
public:
    CrossWatcher() {}
    virtual ~CrossWatcher() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 3f4 */ s32 mCrossLeftValue;
    /* 3f8 */ s32 mCrossRightValue;
    /* 3fc */ s32 mLeftX;
    /* 400 */ s32 mRightX;
    /* 404 */ s32 mBandHeight;
    /* 408 */ s32 mDistanceLimitX;
    /* 40c */ s32 mCrossDivisor;
    /* 410 */ s32 mOnLeft[2];
};
