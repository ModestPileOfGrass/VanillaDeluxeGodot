#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadBasabasaFiles(void);

Process *CreateBasabasa(void);

extern ProcessKindRecord gBasabasaRecord;

class Collider;

class Basabasa;

typedef BOOL (Basabasa::*BasabasaFn)();

// Basabasa is a Japanese word for the sound of flapping.
class Basabasa : public ReactiveObject {
public:
    Basabasa() {}
    virtual ~Basabasa() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToStomp();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL TryResolveContactAndReflect(SlotPlayer *reactiveObject);
    BOOL AdvanceRiseState();
    BOOL AdvanceTurnAndReduceAngleXState();
    BOOL AdvanceDiveState();
    BOOL AdvanceInitialState();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(BasabasaFn newFunc);

    /* 3f4 */ ModelRenderAnimation mModels[2];
    /* 544 */ BasabasaFn mCurrentFunc;
    /* 54c */ s16 mReflectAngleY;
    /* 54e */ u8 mModelIndex;
    /* 54f */ s8 mNearestOwnerSlot;
    /* 550 */ s8 mCurrentFuncStep;
    /* 551 */ u8 pad_551[3];
};

extern const s32 gBasabasaTargetVelocityXByFacing[2];
extern const ColliderParams gBasabasaDefaultScaleColliderParams;
extern const ColliderParams gBasabasaDoubleScaleColliderParams;
