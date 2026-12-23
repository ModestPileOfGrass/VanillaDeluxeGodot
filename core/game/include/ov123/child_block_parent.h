#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ProcessKindRecord;

class Process;

Process *CreateChildBlockParent(void);

BOOL LoadKinojiFilesAndObjVramFiles(void);

extern ProcessKindRecord gKindRecord134;

class ChildBlockParent;

typedef BOOL (ChildBlockParent::*ChildBlockParentFn)();

extern ChildBlockParentFn gCreateItemsThenShuffleFuncEntry;
extern ChildBlockParentFn gRequestEndAfterFirstTimerFuncEntry;
extern ChildBlockParentFn gUntilNoRegisteredIdsFuncEntry;
extern ChildBlockParentFn gFrameOnlyFuncEntry;
extern ChildBlockParentFn gAdvanceUntilChildMaskSetFuncEntry;
extern ChildBlockParentFn gCreateBlockUntilBumpReadyFuncEntry;
extern ChildBlockParentFn gRegisteredIdOrTimeoutFuncEntry;
extern ChildBlockParentFn gUntilWaitTimerEndsFuncEntry;
extern ChildBlockParentFn gChildMaskRepickFuncEntry;
extern const u32 gContentChildStartValueByItem[6];

class ChildBlockParent : public AnimatedModelObject {
public:
    ChildBlockParent() {}
    virtual ~ChildBlockParent() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual void RefreshNodePositionsAfterDraw();
    BOOL AdvanceRequestEndAfterFirstTimer();
    BOOL AdvanceUntilNoRegisteredIds();
    BOOL AdvanceFrameOnly();
    BOOL AdvanceUntilChildMaskSet();
    BOOL AdvanceCreateBlockUntilBumpReady();
    BOOL AdvanceUntilRegisteredIdOrTimeout();
    BOOL AdvanceUntilWaitTimerEnds();
    BOOL AdvanceChildMaskAndRepick();
    BOOL AdvanceCreateItemsThenShuffle();
    void AdvanceEmittersByAnimationFrame();
    u8 PickRandomFreeIndex(u32 usedMask);
    void CreateChildBlockAtOffset();
    void CreateItemObject();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(ChildBlockParentFn *newFuncEntry);

    /* 4bc */ ChildBlockParentFn *mCurrentFuncEntry;
    /* 4c0 */ Vector mJointPos;
    /* 4d0 */ s32 mChildHomeX[6];
    /* 4e8 */ s32 mChildHomeY[6];
    /* 500 */ u32 mChildMask;
    /* 504 */ u32 mEmitterHandle;
    /* 508 */ u16 mStep;
    /* 50a */ u16 mWaitTimer;
    /* 50c */ u16 mItemIndex;
    /* 50e */ u16 mCreateStep;
    /* 510 */ u8 pad_510[2];
    /* 512 */ u8 mSoundPending;
    /* 513 */ u8 mTimeoutLatch;
    /* 514 */ u8 mChildArrivedMask;
    /* 515 */ u8 mIsReleaseRequested;
    /* 516 */ u8 mIsFinished;
    /* 517 */ u8 mIsSecondRepickRequested;
    /* 518 */ u8 mIsThirdRepickRequested;
    /* 519 */ u8 mHasEndOnParentFlagChild;
    /* 51a */ u8 mFirstSpecialIndex;
    /* 51b */ u8 mSecondSpecialIndex;
    /* 51c */ u8 mThirdSpecialIndex;
    /* 51d */ u8 mChildCount;
    /* 51e */ u8 mChildDropDoneMask;
    /* 51f */ u8 mIsGatherStarted;
    /* 520 */ u8 mIsSpreadStarted;
    /* 521 */ u8 mIsBumpReady;
    /* 522 */ u8 mKind;
    /* 523 */ s8 mCurrentFuncStep;
};
