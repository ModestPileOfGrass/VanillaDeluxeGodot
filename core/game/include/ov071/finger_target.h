#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

BOOL LoadFingerTargetObjVramFiles(void);

Process *CreateFingerTarget(void);

extern ProcessKindRecord gFingerTargetRecord;

class Collider;

class Finger;

class FingerTarget;

typedef BOOL (FingerTarget::*FingerTargetFn)(s32);

// FingerTarget: stores its position in gFingerTargetPos and sets gFingerTargetActive, which Finger reads.
class FingerTarget : public ReactiveObject {
public:
    FingerTarget();
    virtual ~FingerTarget();
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceHoldShownThenPatrol(s32 funcArgument);
    BOOL AdvancePatrolHidden(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(FingerTargetFn newFunc, s32 funcArgument);

    /* 3f4 */ Vector mUnk_3f4;
    /* 404 */ FingerTargetFn mCurrentFunc;
    /* 40c */ FingerTargetFn mPrevFunc;
    /* 414 */ s32 mLimitMin;
    /* 418 */ s32 mLimitMax;
    /* 41c */ s32 mUnk_41c;
    /* 420 */ s32 mUnk_420;
    /* 424 */ s16 mHoldTimer;
    /* 426 */ u8 pad_426[6];
    /* 42c */ u8 mUnk_42c;
    /* 42d */ u8 pad_42d[3];
};

extern const s32 gFingerTargetVelocityX[];
extern const ColliderParams gFingerTargetColliderParams;
