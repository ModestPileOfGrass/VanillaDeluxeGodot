#pragma once

#include "types.h"
#include "ov010/bumping_block.h"
#include "ov010/content_object.h"

struct ProcessKindRecord;

class Vector;

struct BoundsRecord;

struct TileBoundsRecord;

class TimedBump;

class Process;

class TimedBump : public BumpingBlock {
public:
    virtual ~TimedBump() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual s32 ReactToHazard();
    BOOL AdvanceBumpUntilTimerEnds(u8 slot);
    void JumpOrKnockBackContactSlots();
    void AdvanceCurrentFuncOrDefault(u8 slot);
    BOOL SetCurrentFunc(TimedBumpFn newFunc, u8 slot);

    /* 41c */ Bounds mBounds;
    /* 488 */ BoundsRecord mBoundsRecord;
    /* 4a4 */ Vector mBoundsScale;
    /* 4b4 */ TimedBumpFn mCurrentFuncs[5];
    /* 4dc */ u16 mEndTimer;
    /* 4de */ u8 pad_4de[2];
    /* 4e0 */ u16 mUnk_4e0;
    /* 4e2 */ u16 mCurrentFuncSlot;
    /* 4e4 */ u16 mInList;
    /* 4e6 */ s8 mCurrentFuncSteps[5];
    /* 4eb */ u8 mVariant;
};

Process *CreateTimedBump(void);

extern ProcessKindRecord gTimedBumpRecord;

extern const TileBoundsRecord gTimedBumpBounds;
