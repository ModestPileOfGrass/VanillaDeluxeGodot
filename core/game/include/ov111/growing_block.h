#pragma once

#include "ov010/bumping_block.h"
#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern const s32 gHeightLimits[4];

Process *CreateGrowingBlock(void);

extern ProcessKindRecord gGrowingBlockRecord;

class GrowingBlock;

typedef BOOL (GrowingBlock::*GrowingBlockFn)();

extern GrowingBlockFn gGrowingBlockUntilBumpFuncEntry;
extern GrowingBlockFn gGrowingBlockHoldFuncEntry;
extern GrowingBlockFn gGrowingBlockHandler;

class GrowingBlock : public BumpingBlock {
public:
    GrowingBlock() {}
    virtual ~GrowingBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceHoldThenShrink();
    BOOL AdvanceBumpUp();
    BOOL AdvanceUntilBump();
    void UpdateBoundsFromHeight();
    BOOL StartBumpUpIfBumped();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(GrowingBlockFn *newFuncEntry);
    BOOL IsCurrentFuncEntryEqual(GrowingBlockFn *funcEntry);

    /* 41c */ Bounds mBounds;
    /* 488 */ BoundsRecord mBoundsRecord;
    /* 4a4 */ Vector mBoundsScale;
    /* 4b4 */ GrowingBlockFn *mCurrentFuncEntry;
    /* 4b8 */ s32 mHeight;
    /* 4bc */ s32 mHomeY;
// Only written: 0x1000 at creation, and the scale y with its low 12 bits cleared in the bump reaction; never read.
    /* 4c0 */ s32 mUnk_4c0;
// Only written: 0x8000 at creation; nothing reads it.
    /* 4c4 */ s32 mUnk_4c4;
    /* 4c8 */ s32 mKeepsHeight;
    /* 4cc */ s32 mTimer;
    /* 4d0 */ u16 mHeightLevel;
    /* 4d2 */ u16 mLevelBeforeBump;
    /* 4d4 */ u8 pad_4d4[2];
    /* 4d6 */ u8 mBumpingUp;
// Only written: set to 0, then to mStrikerSlots[0] and mStrikerSlots[1] when not -1, in StartBumpUpIfBumped;
// never read.
    /* 4d7 */ s8 mUnk_4d7;
    /* 4d8 */ s8 mCurrentFuncStep;
    /* 4d9 */ u8 pad_4d9[3];
};
