#pragma once

#include "types.h"
#include "ov010/bumping_block.h"

struct ProcessKindRecord;

extern ProcessKindRecord gChildBlockRecord;

class Process;

Process *CreateChildBlock(void);

class ChildBlockParent;

class ChildBlock;

typedef BOOL (ChildBlock::*ChildBlockFn)();

extern ChildBlockFn gChildBlockCycleUntilBumpFuncEntry;
extern ChildBlockFn gChildBlockMarkOnBumpFuncEntry;
extern ChildBlockFn gChildBlockUntilParentFlagFuncEntry;
extern ChildBlockFn gChildBlockBumpDownFuncEntry;
extern ChildBlockFn gChildBlockHopAndSignalFuncEntry;
extern ChildBlockFn gChildBlockBumpUpFuncEntry;
extern ChildBlockFn gChildBlockNoContactsFuncEntry;
extern ChildBlockFn gChildBlockOnParentFlagsFuncEntry;
extern const u8 gChildBlockAboveImageIndices[4];
extern const u8 gChildBlockQuarterImageIndices[4];
extern const u8 gChildBlockCycleImageIndices[4];
extern const u8 gChildBlockPlainImageIndices[8];
extern const u8 gChildBlockAlternateImageIndices[8];

// ChildBlock: finds the object of kind 0x86 as its parent; bumps up or down when struck, and
// draws images chosen by mKind.
class ChildBlock : public BumpingBlock {
public:
    ChildBlock() {}
    virtual ~ChildBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    BOOL AdvanceNoContacts();
    BOOL AdvanceBumpDown();
    BOOL AdvanceBumpUp();
    void ProcessPendingChoiceAndCode();
    BOOL AdvanceMarkOnBump();
    BOOL AdvanceCycleUntilBump();
    BOOL AdvanceHopAndSignal();
    BOOL AdvanceUntilParentFlag();
    BOOL AdvanceOnParentFlags();
    void MarkChildInParentAndCreateObject(u8 unused);
    void CreateTripleEmittersObjectAndSound(u8 paramLow);
    void CreateChildEmittersObjectAndSound(u8 paramLow);
    BOOL KnockBackContactSlotsOnStrike();
    BOOL TryStartBump();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(ChildBlockFn *newFuncEntry);

    /* 41c */ ChildBlockParent *mParent;
    /* 420 */ Bounds mBounds;
    /* 48c */ BoundsRecord mBoundsRecord;
    /* 4a8 */ Vector mBoundsScale;
    /* 4b8 */ Vector mHomePos;
    /* 4c8 */ ChildBlockFn *mCurrentFuncEntry;
    /* 4cc */ s32 mTargetX;
    /* 4d0 */ u8 mPendingChoice;
    // 0 = none; set by AdvanceMarkOnBump, handled and cleared by ProcessPendingChoiceAndCode.
    /* 4d1 */ u8 mPendingCode;
    // 0 = none, else 1 to 4 (index + 1 into gChildBlockAboveImageIndices); non-zero also makes a bump start a pending
    // code.
    /* 4d2 */ u8 mAboveImageHandle;
    /* 4d3 */ u8 mUnk_4d3;
    /* 4d4 */ u8 mHasCollider;
    /* 4d5 */ u8 mCycleImageIndex;
    /* 4d6 */ u8 mWaitTimer;
    /* 4d7 */ u8 mKind;
    /* 4d8 */ u8 mUnk_4d8;
    /* 4d9 */ u8 mSide;
    /* 4da */ u8 mUnk_4da;
    /* 4db */ u8 mChildIndex;
    /* 4dc */ u8 mIsAlternateImage;
    /* 4dd */ u8 mStep;
    /* 4de */ s8 mCurrentFuncStep;
    /* 4df */ u8 pad_4df;
};
