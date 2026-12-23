#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadObjCorkNsbmd(void);

Process *CreateObjCork(void);

extern ProcessKindRecord gObjCorkRecord;

class ObjCork;

typedef BOOL (ObjCork::*ObjCorkFn)(s32);

class ObjCork : public ReactiveObject {
public:
    ObjCork() {}
    virtual ~ObjCork() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceMoveSpinAndEmit(s32 funcArgument);
    BOOL AdvanceFirstStepOnly(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(ObjCorkFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mObjCorkNsbmd;
    /* 484 */ Bounds mBounds;
    /* 4f0 */ ObjCorkFn mCurrentFunc;
    /* 4f8 */ u32 mEmitter154Handle;
    /* 4fc */ s8 mCurrentFuncStep;
    /* 4fd */ u8 pad_4fd[3];
};
