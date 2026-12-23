#pragma once

#include "types.h"
#include "ov010/model_object.h"

struct ProcessKindRecord;

class Process;

BOOL LoadWAwaNsbmd(void);

Process *CreateWAwa(void);

extern ProcessKindRecord gWAwaRecord;

class Collider;

class WAwa;

typedef BOOL (WAwa::*WAwaFn)();

// WAwa: awa is Japanese for bubbles or foam.
class WAwa : public ModelObject {
public:
    WAwa() {}
    virtual ~WAwa() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceGrowState();
    BOOL AdvanceHiddenState();
    BOOL AdvanceShrinkState();
    BOOL AdvanceScaleCycleThenShrink();
    void AdvanceScaleCycle(s32 isTimerRunning);
    void AdvanceSlotPushes();
    void AdvanceSlotPush(s32 slot);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(WAwaFn *newFuncEntry);

    /* 4a0 */ WAwaFn *mCurrentFuncEntry;
    /* 4a4 */ PlaneVector mPushVelocity[2];
    /* 4bc */ s32 mScalePerCall;
    /* 4c0 */ s32 mScaleLimit;
    /* 4c4 */ s32 mUnk_4c4;
    /* 4c8 */ u16 mTimer;
    /* 4ca */ u16 mPushTimer[2];
    /* 4ce */ s8 mPushedSlotsDuringTimer[2];
    /* 4d0 */ u8 mUnk_4d0;
    /* 4d1 */ u8 mIsTimerRunning;
    /* 4d2 */ u8 mScaleCycleStep;
    /* 4d3 */ s8 mPushedSlot[2];
    /* 4d5 */ s8 mCurrentFuncStep;
    /* 4d6 */ u8 pad_4d6[2];
};

extern const ColliderParams gWAwaColliderParams;
extern WAwaFn gWAwaDefaultFuncEntry;
extern WAwaFn gWAwaGrowFuncEntry;
extern WAwaFn gWAwaHiddenFuncEntry;
extern WAwaFn gWAwaShrinkFuncEntry;
