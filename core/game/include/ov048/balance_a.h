#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadBalanceANsbmd(void);

Process *CreateBalanceA(void);

extern ProcessKindRecord gBalanceARecord;

class BalanceA;

typedef BOOL (BalanceA::*BalanceAFn)(s32);

class BalanceA : public ReactiveObject {
public:
    BalanceA() {}
    virtual ~BalanceA() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceFallState(s32 funcArgument);
    BOOL AdvanceTiltState(s32 funcArgument);
    void UpdateTiltSpeed();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(BalanceAFn newFunc, s32 funcArgument);

    /* 3f4 */ BalanceAFn mCurrentFunc;
    /* 3fc */ ModelRender mBalanceANsbmd;
    /* 48c */ AngleLine mRiderLine;
    /* 4fc */ u8 pad_4fc[4];
    /* 500 */ s16 mTiltAngle;
    /* 502 */ s16 mPrevTiltAngle;
    /* 504 */ s8 mCurrentFuncStep;
    /* 505 */ s8 mTiltSpeed;
    /* 506 */ u8 pad_506[2];
};
