#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct BoundsRect;

struct ProcessKindRecord;

class Process;

BOOL LoadWaterlandUzuFiles(void);

Process *CreateWaterlandUzu(void);

extern ProcessKindRecord gWaterlandUzuRecord;

class WaterlandUzu;

typedef BOOL (WaterlandUzu::*WaterlandUzuFn)(s32);

// WaterlandUzu: uzu is Japanese for a whirlpool.
class WaterlandUzu : public ReactiveObject {
public:
    WaterlandUzu();
    virtual ~WaterlandUzu();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceGrowState(s32 funcArgument);
    BOOL AdvanceShrinkState(s32 funcArgument);
    BOOL AdvanceTimerThenShrinkState(s32 funcArgument);
    void StartSoundAboveUnlessRunning();
    BOOL AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(WaterlandUzuFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mWaterlandUzuNsbmdAndNsbca;
    /* 49c */ AnimationHolder mWaterlandUzuNsbta;
    /* 4c8 */ WaterlandUzuFn mCurrentFunc;
    /* 4d0 */ WaterlandUzuFn mPrevFunc;
    /* 4d8 */ u8 pad_4d8[4];
    /* 4dc */ s16 mTimer;
    /* 4de */ u8 pad_4de[6];
    /* 4e4 */ s8 mCurrentFuncStep;
    /* 4e5 */ u8 mHidesWhenShrunk;
    /* 4e6 */ u8 pad_4e6[2];
};

extern const BoundsRect gWaterlandUzuBoundsRect;
extern const ColliderParams gWaterlandUzuColliderParams;

void ResolveWaterlandUzuContact(Collider *collider, Collider *otherCollider);
