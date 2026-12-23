#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

BOOL NopLoadFlagRampFiles();

Process *CreateFlagRamp();

extern ProcessKindRecord gFlagRampRecord;

class FlagRamp;

struct FlagRampCreationBits {
    u32 pad_00 : 20;
    u32 mBitNumber : 4;
    u32 mUnk_18 : 4;
    u32 mFacing : 4;
};

union FlagRampCreationView {
    u32 mWord;
    FlagRampCreationBits mFields;
};

typedef void (FlagRamp::*FlagRampFn)();

#define FLAG_RAMP_STATE_UNTIL_FLAG_SET 0

#define FLAG_RAMP_STATE_RAMP_UP 1

#define FLAG_RAMP_STATE_UNTIL_FLAG_CLEAR 2

#define FLAG_RAMP_STATE_RAMP_DOWN 3

// FlagRamp: the object of kind 0xe5; tests gFlags against mFlagMask and steps mRampLevel in its ramp states.
class FlagRamp : public ReactiveObject {
public:
    FlagRamp() {}
    virtual ~FlagRamp() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL AdvanceNormalState();
    void AdvanceState();
    void SetState(s32 state);
    void AdvanceRampDownState();
    void EnterRampDownState();
    void AdvanceUntilFlagClear();
    void NopEnterUntilFlagClearState();
    void AdvanceRampUpState();
    void EnterRampUpState();
    void AdvanceUntilFlagSet();
    void NopEnterUntilFlagSetState();

    /* 3f4 */ FlagRampFn mStateFunc;
    /* 3fc */ s32 mState;
    /* 400 */ s32 mEnterPending;
    /* 404 */ s32 mRampLevel;
// FlagRamp: counts calls down from 1 or 2; the level changes when it reaches 0.
    /* 408 */ s32 mRampTimer;
    /* 40c */ u8 mUnk_40c;
// FlagRamp: one bit (1, 2 or 4) of gUnreadFlagRampMask; set on entering ramp up, cleared on entering ramp down.
    /* 40d */ u8 mBitMask;
    /* 40e */ u8 pad_40e[2];
};

extern FlagRampFn gFlagRampHandlersByState[4];
extern FlagRampFn gFlagRampStateFuncTable[4];
