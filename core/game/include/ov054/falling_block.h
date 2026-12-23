#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct BoundsRecord;

class Process;

struct ProcessKindRecord;

class FallingBlock;

Process *CreateFallingBlock(void);

extern ProcessKindRecord gFallingBlockRecord;

class FallingBlock;

typedef BOOL (FallingBlock::*FallingBlockFn)();

class FallingBlock : public ReactiveObject {
public:
    FallingBlock() {}
    virtual ~FallingBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    virtual void AdvanceVisualsAfterMove();
    BOOL AdvanceJitterThenFall();
    void UpdateContactTimerAndEnd();
    static void RecordPlayerContactSlot(FallingBlock *self, ReactiveObject *contactObject);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(FallingBlockFn *newFuncEntry);

    /* 3f4 */ FallingBlockFn *mCurrentFuncEntry;
    /* 3f8 */ Bounds mBounds;
    /* 464 */ Vector mBoundsScale;
    /* 474 */ s32 mOffsetX;
    /* 478 */ u16 mFallTimer;
    /* 47a */ u16 mContactTimer;
    /* 47c */ s8 mContactSlots[2];
    /* 47e */ u8 pad_47e[2];
    /* 480 */ s8 mCurrentFuncStep;
    /* 481 */ u8 pad_481[3];
};

extern FallingBlockFn gFallingBlockDefaultFuncEntry;
extern BoundsRecord gFallingBlockBoundsRecord;
