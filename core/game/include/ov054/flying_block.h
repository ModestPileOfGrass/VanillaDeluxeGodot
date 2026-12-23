#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

class SlotPlayer;

struct ProcessKindRecord;

struct TileBoundsRecord;

extern const u16 gChildKindIds[4];
extern const TileBoundsRecord gFlyingBlockUndersideBounds;
extern const TileBoundsRecord gFlyingBlockSideBounds;
extern const TileBoundsRecord gFlyingBlockTopBounds;
extern ProcessKindRecord gFlyingBlockRecord;

class Process;

BOOL LoadFlyingBlockFiles(void);

Process *CreateFlyingBlock(void);

class Collider;

class FlyingBlock;

void ResolveFlyingBlockSideContact(FlyingBlock *flyingBlock, SlotPlayer *slotPlayer);
void ResolveFlyingBlockTopContact(FlyingBlock *flyingBlock, SlotPlayer *slotPlayer);
void ResolveFlyingBlockBottomContact(FlyingBlock *flyingBlock, SlotPlayer *slotPlayer);

typedef BOOL (FlyingBlock::*FlyingBlockFn)(s32);

extern const s32 gWaveHoldTimerStartValues[3];

class FlyingBlock : public ReactiveObject {
public:
    FlyingBlock() {}
    virtual ~FlyingBlock() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL TryClaimContactFromPlayer(Collider *ownCollider, Collider *otherCollider);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    void StoreFingerTargetPos();
    u32 RefreshContactBits();
    void SetupBounds();
    BOOL TryCreateContent(s32 strikeValue);
    BOOL TryStartStrike(s32 strikeValue);
    BOOL AdvanceWavePosition();
    BOOL AdvanceRevealUsedBlock(s32 funcArg);
    BOOL AdvanceUsedBlock(s32 funcArgument);
    BOOL AdvanceBumpUp(s32 funcArgument);
    BOOL AdvanceFlying(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArg);
    void SetCurrentFunc(FlyingBlockFn newFunc, s32 funcArg);

    /* 3f4 */ ModelRenderAnimation mPataBlockNsbmdAndNsbca;
    /* 49c */ ModelRender mIHatenaNormalNsbmd;
    /* 52c */ ModelRender mIHatenaBlockNsbmd;
    /* 5bc */ s8 mIsVisible;
    /* 5bd */ u8 pad_5bd[3];
    /* 5c0 */ FlyingBlockFn mCurrentFunc;
    /* 5c8 */ s8 mCurrentFuncStep;
    /* 5c9 */ s8 mCallbackTimer;
    /* 5ca */ u8 pad_5ca[2];
    /* 5cc */ Vector mPosBeforeWave;
    /* 5dc */ PlaneVector mTilePos;
    /* 5e8 */ s32 mWaveAngle;
    /* 5ec */ s32 mSavedVelocityX;
    /* 5f0 */ s8 mKind;
    /* 5f1 */ u8 pad_5f1;
    /* 5f2 */ s8 mStrikerSlot;
    /* 5f3 */ s8 mIsDestroyed;
    /* 5f4 */ s8 mRemovesBoundsOnPause;
    /* 5f5 */ s8 mIsFading;
    /* 5f6 */ u8 pad_5f6[2];
    /* 5f8 */ u32 mFadeAlpha;
    /* 5fc */ s32 mUnk_5fc;
    /* 600 */ s32 mChildId;
    /* 604 */ s32 mHoldTimer;
    /* 608 */ TileContact mTileContact;
    /* 6c0 */ Bounds mBounds;
};
