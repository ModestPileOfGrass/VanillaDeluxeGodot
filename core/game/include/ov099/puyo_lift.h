#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadPuyoLiftFiles();

Process *CreatePuyoLift();

extern ProcessKindRecord gPuyoLiftRecord;

class PuyoLift;

struct PuyoLiftCreationWord {
    u32 pad_00 : 28;
    u32 mStateBits : 4;
};

union PuyoLiftCreationView {
    u32 mWord;
    PuyoLiftCreationWord mFields;
};

typedef void (PuyoLift::*PuyoLiftStateFn)();

// PuyoLift: puyo_lift is the stem of the texture file /enemy/puyo_lift.nsbtx it loads.
class PuyoLift : public ReactiveObject {
public:
    PuyoLift() {}
    virtual ~PuyoLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void AdvanceState();
    void SetState(s32 stateNumber);
    void AdvanceLaunchPulseState();
    void AdvanceSquashWhileContactState();

    /* 3f4 */ Bounds mBounds;
    /* 460 */ u8 pad_460[0x480 - 0x460];
    /* 480 */ TextureHolder mTextureHolder;
    /* 488 */ u32 mTexImageParam;
    /* 48c */ u32 mTexPlttBase;
    /* 490 */ PuyoLiftStateFn mStateFunc;
    /* 498 */ s32 mStateNumber;
    /* 49c */ s32 mHoldTimer;
    /* 4a0 */ u8 pad_4a0[2];
    /* 4a2 */ s16 mSegmentHeight;
};
