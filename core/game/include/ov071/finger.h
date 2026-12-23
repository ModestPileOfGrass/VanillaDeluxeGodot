#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadFingerFiles(void);

Process *CreateFinger(void);

extern ProcessKindRecord gFingerRecord;

class Finger;

typedef BOOL (Finger::*FingerFn)(s32);

class Finger : public ReactiveObject {
public:
    Finger();
    virtual ~Finger();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceApproachAngleAndAnimation(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(FingerFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimationBlend mFingerNsbmdAndNsbca;
    /* 4b8 */ FingerFn mCurrentFunc;
    /* 4c0 */ FingerFn mPrevFunc;
    /* 4c8 */ u8 pad_4c8[8];
    /* 4d0 */ s8 mCurrentFuncStep;
    /* 4d1 */ u8 pad_4d1[3];
};
