#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class Process;

struct ProcessKindRecord;

class Collider;

Process *CreateFlagEntrance(void);

extern ProcessKindRecord gFlagEntranceRecord;

class FlagEntrance;

typedef BOOL (FlagEntrance::*FlagEntranceFn)(s32);

// FlagEntrance: enabled by a bit of gFlags; while enabled, a non-giant player touching it and pressing up on the ground
// is sent to the entry the creation value gives.
class FlagEntrance : public ReactiveObject {
public:
    virtual ~FlagEntrance() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL AdvanceNormalState();
    static BOOL LoadFlagEntranceFiles();
    BOOL UpdateMaskBit();
    void StartEntranceFromContact();
    BOOL DisableOnSecondStep(s32 funcArgument);
    BOOL EnableOnSecondStep(s32 funcArgument);
    BOOL AdvanceFirstStepOnly(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 argument);
    BOOL SetCurrentFunc(FlagEntranceFn newFunc, s32 argument);

    /* 3f4 */ FlagEntranceFn mCurrentFunc;
    /* 3fc */ s8 mCurrentFuncStep;
    /* 3fd */ s8 mEnabled;
    /* 3fe */ s8 mBitSet;
    /* 3ff */ s8 mPrevBitSet;
};

extern const ColliderParams gFlagEntranceColliderParams;

void ResolveFlagEntranceContact(Collider *collider, Collider *otherCollider);
