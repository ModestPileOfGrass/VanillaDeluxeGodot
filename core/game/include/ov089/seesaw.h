#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadSeesawNsbmd(void);

Process *CreateSeesaw(void);

extern ProcessKindRecord gSeesawRecord;

class Seesaw;

typedef BOOL (Seesaw::*SeesawCurrentFn)(s32);

typedef void (Seesaw::*SeesawDrawFn)();

class Seesaw : public ReactiveObject {
public:
    Seesaw() {}
    virtual ~Seesaw() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void DrawModelWithAngleZ();
    void NopDraw();
    BOOL AdvanceShownState(s32 funcArgument);
    BOOL AdvanceHiddenState(s32 funcArgument);
    BOOL TrySetAngleAccelerationFromRiders();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(SeesawCurrentFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mSeesawNsbmd;
    /* 484 */ AngleLine mLine;
    /* 4f4 */ SeesawCurrentFn mCurrentFunc;
    /* 4fc */ SeesawDrawFn mDrawFunc;
    /* 504 */ u32 mFlagGated;
    /* 508 */ s8 mCurrentFuncStep;
    /* 509 */ s8 mAngleAcceleration;
    /* 50a */ s8 mAnglePerCall;
    /* 50b */ u8 pad_50b;
};
