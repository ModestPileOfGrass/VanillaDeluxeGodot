#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gCoinCreatorRecord;

class Process;

Process *CreateCoinCreator(void);

class CoinCreator;

typedef BOOL (CoinCreator::*CoinCreatorFn)();

extern CoinCreatorFn gCoinCreatorFuncEntry;

class CoinCreator : public ReactiveObject {
public:
    virtual ~CoinCreator() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceCreateCoins();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(CoinCreatorFn *newFuncEntry);

    /* 3f4 */ CoinCreatorFn *mCurrentFuncEntry;
    /* 3f8 */ u32 mUsesGlobalCount;
    /* 3fc */ u32 mCountRemaining;
    /* 400 */ u32 mReloadCount;
    /* 404 */ u32 mObjectParam;
    /* 408 */ s32 mIsActive;
    /* 40c */ s8 mCurrentFuncStep;
};
