#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadSandTornadoFiles(void);

Process *CreateSandTornado(void);

extern ProcessKindRecord gSandTornadoRecord;

class SandTornado;

typedef BOOL (SandTornado::*SandTornadoFn)(s32);

class SandTornado : public ReactiveObject {
public:
    SandTornado();
    virtual ~SandTornado();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceStepOnly(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(SandTornadoFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mSandTornadoNsbmdAndNsbca;
    /* 49c */ AnimationHolder mSandTornadoNsbta;
    /* 4c8 */ SandTornadoFn mCurrentFunc;
    /* 4d0 */ SandTornadoFn mPrevFunc;
    /* 4d8 */ s32 mUnk_4d8;
    /* 4dc */ s32 mUnk_4dc;
    /* 4e0 */ u8 pad_4e0[8];
    /* 4e8 */ s8 mCurrentFuncStep;
    /* 4e9 */ u8 pad_4e9[3];
};

extern const ColliderParams gSandTornadoColliderParams;

void ResolveSandTornadoContact(Collider *ownerCollider, Collider *otherCollider);
