#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

class SlotPlayer;
struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadMominokiFiles(void);

Process *CreateMominoki(void);

extern ProcessKindRecord gMominokiRecord;

class Collider;

class Mominoki;

typedef BOOL (Mominoki::*MominokiFn)(s32);

extern const TileBoundsRecord gMominokiTopBounds;
extern const ColliderParams gMominokiColliderParams;

// Mominoki: momi no ki is Japanese for a fir tree; eda is Japanese for a branch and yuki for snow, as in the stems of
// its four model files.
class Mominoki : public ReactiveObject {
public:
    Mominoki() {}
    virtual ~Mominoki() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceNoYukiState(s32 isSoundSuppressed);
    BOOL AdvanceHoldThenNoYuki(s32 funcArgument);
    BOOL AdvanceShrinkYukiState(s32 funcArgument);
    BOOL AdvanceFallState(s32 funcArgument);
    BOOL AdvanceStartFallState(s32 funcArgument);
    BOOL AdvanceSwayState(s32 funcArgument);
    BOOL AdvanceUntilPlayerNear(s32 funcArgument);
    BOOL SetCurrentFunc(MominokiFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRender mModels[4];
    /* 634 */ SlotPlayer *mContactPlayer;
    /* 638 */ Vector mHomePos;
    /* 648 */ Vector mYukiPos;
    /* 658 */ Vector mYukiHomePos;
    /* 668 */ Vector mEdaPos;
    /* 678 */ Vector mLandedYukiScale;
    /* 688 */ Rotation mEdaRotation;
    /* 694 */ s32 mColliderOffsetX;
    /* 698 */ s32 mColliderOffsetY;
    /* 69c */ s32 mColliderHalfWidth;
    /* 6a0 */ s32 mColliderHalfHeight;
    /* 6a4 */ u8 pad_6a4[4];
    /* 6a8 */ s32 mGravity;
    /* 6ac */ s32 mTimer;
    /* 6b0 */ union {
        s32 mEdaDelayTimer;
        s32 mHoldTimer;
        s32 mScaleStepCount;
    };
    /* 6b4 */ s32 mSwayOffset;
    /* 6b8 */ MominokiFn mCurrentFunc;
    /* 6c0 */ s16 mCurrentFuncStep;
    /* 6c2 */ u16 mYukiModelKind;
    /* 6c4 */ u8 mIsMirrored;
    /* 6c5 */ u8 mIsSwayMovingDown;
    /* 6c6 */ u8 mEdaAngleZUnits;
    /* 6c7 */ u8 pad_6c7;
};
