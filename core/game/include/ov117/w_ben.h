#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadWBenFiles(void);

Process *CreateWBen(void);

extern ProcessKindRecord gWBenRecord;

class WBen;

struct WBenCreationBits {
    u32 mFacing : 4;
    u32 mUnk_04 : 24;
    u32 mUnk_28 : 4;
};

union WBenCreationView {
    u32 mWord;
    WBenCreationBits mFields;
};

typedef BOOL (WBen::*WBenFn)(s32);

// WBen: W_ben and W_ben_01 are the stems of the two model files /enemy/W_ben.nsbmd and W_ben_01.nsbmd it loads.
class WBen : public ReactiveObject {
public:
    WBen() {}
    virtual ~WBen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceRotateBack(s32 funcArgument);
    BOOL AdvanceQuiver(s32 funcArgument);
    BOOL AdvanceUntilNearestOutOfRange(s32 funcArgument);
    BOOL AdvanceRotateAway(s32 funcArgument);
    BOOL AdvanceUntilContactThenRotate(s32 funcArgument);
    BOOL SetCurrentFunc(WBenFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mModels[2];
    /* 514 */ Rotation mSavedRotation;
    /* 520 */ Bounds mBounds;
    /* 58c */ WBenFn mCurrentFunc;
    /* 594 */ s16 mCurrentFuncStep;
    /* 596 */ u8 pad_596[2];
    /* 598 */ s32 mTimer;
    /* 59c */ u8 mModelIndex;
    /* 59d */ u8 mHasContact;
    /* 59e */ u8 pad_59e[2];
};

extern const ColliderParams gWBenFacing4ColliderParams;
extern const ColliderParams gWBenFacing6ColliderParams;

void NopWBenUndersideContact(WBen *wben, ReactiveObject *reactiveObject);
void ResolveWBenTopContact(WBen *wben, ReactiveObject *reactiveObject);

BOOL ResolveWBenContact(Collider *collider, Collider *unusedCollider);
