#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

struct ProcessKindRecord;

class Karon;

typedef BOOL (Karon::*KaronFn)();

class Collider;

class Karon : public AnimatedModelObject {
public:
    Karon() {}
    virtual ~Karon() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToPlayerAttack();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void RefreshNodePositionsAfterDraw();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback);
    void SetRenderObjectUser(void *user);
    BOOL IsHeadOutsideViewsWithoutContact();
    BOOL AdvanceHeadReattach();
    BOOL AdvanceHoldDetached();
    BOOL AdvanceDetachAnimation();
    void AdvanceHeadDetachAndFall();
    void AdvanceHeadFall();
    BOOL AdvanceNodeAngleOscillation();
    BOOL AdvanceFlipFacingAndRotateYaw();
    BOOL AdvanceMoveByFacing();
    u32 RefreshContactBits();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(KaronFn *newFuncEntry);

    /* 4bc */ ModelRenderAnimation mKaronHeadNsbmdAndNsbca;
    /* 564 */ TileContact mHeadTileContact;
    /* 61c */ LineAttachment mHeadLineAttachment;
    /* 650 */ Vector mHeadPos;
    /* 660 */ Vector mHeadVelocity;
    /* 670 */ Vector mHeadNodePos;
    /* 680 */ Vector mHeadSurfaceVelocity;
    /* 690 */ Rotation mHeadRotation;
    /* 69c */ KaronFn *mCurrentFuncEntry;
    /* 6a0 */ KaronFn *mSavedFuncEntry;
    /* 6a4 */ s32 mHeadRotationOffsetY;
    /* 6a8 */ s32 mLastSurfaceVelocityX;
    /* 6ac */ s16 mNodeAngle;
    /* 6ae */ u16 mHoldTimerSelector;
    /* 6b0 */ u16 mDetachedHoldTimer;
    /* 6b2 */ s16 mHeadAnglePerCall;
    /* 6b4 */ u16 mWasOnMovingSurface;
    /* 6b6 */ u16 mWasOnSurface;
    /* 6b8 */ u16 mHasStartedReattachAnimation;
    /* 6ba */ u16 mIsLarge;
    /* 6bc */ u16 mNodeAngleIndex;
    /* 6be */ u8 mHasStartedDetach;
    /* 6bf */ u8 mUnk_6bf;
    /* 6c0 */ u8 mIsHeadAnimationPaused;
    /* 6c1 */ u8 mIsHeadDetached;
    /* 6c2 */ u8 mHeadContactCount;
    /* 6c3 */ u8 mIsHeadAtNode;
    /* 6c4 */ u8 mHeadAngleToggleFrames;
    /* 6c5 */ u8 mIsNodeAngleActive;
    /* 6c6 */ s8 mCurrentFuncStep;
    /* 6c7 */ u8 pad_6c7;
};

// LargeKaron: the Karon of kind 0x38; creation takes the branch with scale 0x3000 and the larger collider.
class LargeKaron : public Karon {
public:
    LargeKaron() {}
    virtual ~LargeKaron() {}
};

extern const s16 gKaronRotateYawPerCallByFacing[2];
extern const s16 gKaronAngleYByFacing[2];
extern const s16 gKaronHeadAnglePerCall[2];
extern const s32 gKaronHeadStartOffsetXByFacing[2];
extern const s32 gKaronVelocityXByFacing[2];
extern const s32 gKaronHeadVelocityXByFacing[2];
extern const TileBoundsRecord gKaronMainTopBounds;
extern const TileBoundsRecord gKaronSmallSideBounds;
extern const TileBoundsRecord gKaronLargeSideBounds;
extern const TileBoundsRecord gKaronHeadTopBounds;
extern const TileBoundsRecord gKaronHeadUndersideBounds;
extern const TileBoundsRecord gKaronHeadSideBounds;
extern const s16 gKaronNodeAngleLimits[12];
extern const ColliderParams gLargeKaronColliderParams;
extern const ColliderParams gKaronColliderParams;
extern const s16 gKaronNodeAngleStepsPerCall[18];
extern KaronFn gKaronHoldDetachedFuncEntry;
extern KaronFn gKaronHeadReattachFuncEntry;
extern KaronFn gKaronNodeAngleOscillationFuncEntry;
extern KaronFn gKaronDetachAnimationFuncEntry;
extern KaronFn gKaronFlipFacingFuncEntry;
extern KaronFn gKaronDefaultFuncEntry;

void WriteKaronNodeRotationZ(NNSG3dRS *nodeCallbackState);
BOOL LoadKaronFiles(void);
Process *CreateLargeKaron(void);
Process *CreateKaron(void);

extern ProcessKindRecord gKaronRecord;
extern ProcessKindRecord gLargeKaronRecord;
