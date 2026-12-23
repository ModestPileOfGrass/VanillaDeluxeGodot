#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ProcessKindRecord;

class KoopaJrDemo;

typedef BOOL (KoopaJrDemo::*KoopaJrDemoFn)();

class KoopaJrDemo : public AnimatedModelObject {
public:
    KoopaJrDemo() {}
    virtual ~KoopaJrDemo() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToProjectile();
    virtual void RefreshNodePositionsAfterDraw();
    BOOL AdvanceFlagSequence();
    BOOL AdvanceReplaceTiles();
    void ReplaceTileColumn();
    void ReplaceTileAtMarkerWithSound(u32 replaceLimit);
    void ReplaceTileAtPosition(u32 replaceLimit, Vector *position, BOOL createsEffects);
    void ReplaceTileAtMarker(u32 replaceLimit, BOOL createsEffects);
    void StoreZoneScrollLimits();
    BOOL AdvanceJumpForward();
    BOOL AdvanceJumpSequence();
    BOOL AdvanceRotateToFacing();
    BOOL AdvanceAnimationOnce();
    BOOL AdvanceFall();
    BOOL AdvanceUntilPlayerNear();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(KoopaJrDemoFn *newFuncEntry);
    static KoopaJrDemoFn HandlerFor(s32 use);

    /* 4bc */ AnimationHolderBase mVisibilityAnimation;
    /* 4d4 */ u8 pad_4d4[8];
    /* 4dc */ Process *mCreatedObject;
    /* 4e0 */ s32 mCreatedObjectId;
    /* 4e4 */ u8 pad_4e4[0x10];
    /* 4f4 */ KoopaJrDemoFn *mCurrentFuncEntry;
    /* 4f8 */ Vector mTileMarkPos;
    /* 508 */ u8 pad_508[0xc];
    /* 514 */ s32 mScrollLimitX;
    /* 518 */ s32 mUnk_518;
    /* 51c */ s32 mStartPosY;
    /* 520 */ s32 mZoneId;
    /* 524 */ s32 mKind;
    /* 528 */ s32 mFormIndex;
    /* 52c */ u16 mStateCounter;
    /* 52e */ u16 mReplacedCount;
    /* 530 */ u8 pad_530[2];
    /* 532 */ u16 mSequenceStep;
    /* 534 */ u16 mUnk_534;
    /* 536 */ u16 mSoundTimer;
    /* 538 */ u16 mIsInvisible;
    /* 53a */ s8 mCurrentFuncStep;
    /* 53b */ s8 mJumpStep;
    /* 53c */ u8 mUnk_53c;
    /* 53d */ u8 mHasCreatedObject;
    /* 53e */ u8 pad_53e[2];
};

extern const s32 gFormHeapSizes[2];
extern const TileBoundsRecord gZeroTileBoundsRecord;
extern KoopaJrDemoFn gDemoUntilPlayerNearFuncEntry;
extern KoopaJrDemoFn gDemoFallFuncEntry;
extern KoopaJrDemoFn gFlagSequenceFuncEntry;
extern KoopaJrDemoFn gReplaceTilesFuncEntry;
extern KoopaJrDemoFn gJumpForwardFuncEntry;
extern KoopaJrDemoFn gJumpSequenceFuncEntry;
extern KoopaJrDemoFn gRotateToFacingFuncEntry;
extern KoopaJrDemoFn gAnimationOnceFuncEntry;

Process *CreateKind114(void);
BOOL LoadKoopaJrDemoAndPeachFiles(void);

extern ProcessKindRecord gKindRecord114;
