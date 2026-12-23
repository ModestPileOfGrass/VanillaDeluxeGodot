#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadTogepukuFiles(void);

Process *CreateTogepuku(void);

extern ProcessKindRecord gTogepukuRecord;

class Togepuku;

typedef BOOL (Togepuku::*TogepukuFn)();

// Togepuku: toge is Japanese for a spike.
class Togepuku : public ReactiveObject {
public:
    Togepuku() {}
    virtual ~Togepuku() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void AddRippleEmittersSoundOnCrossing();
    BOOL AdvanceJumpUntilBelowSurface();
    BOOL AdvanceDiveThenRise();
    BOOL AdvanceFollowSurfaceThenDive();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(TogepukuFn newFunc);

    /* 3f4 */ ModelRenderAnimation mTogepukuNsbmdAndNsbca;
    /* 49c */ TogepukuFn mCurrentFunc;
    /* 4a4 */ TogepukuFn mPrevFunc;
    /* 4ac */ s32 mCreatorId;
    /* 4b0 */ s32 mSavedVelocityX;
    /* 4b4 */ u8 mTimer;
    /* 4b5 */ u8 mIsReturningFromJump;
    /* 4b6 */ u8 mTurnCount;
    /* 4b7 */ s8 mCurrentFuncStep;
};

extern const s32 gTogepukuVelocityXByFacing[2];
extern const ColliderParams gTogepukuColliderParams;
