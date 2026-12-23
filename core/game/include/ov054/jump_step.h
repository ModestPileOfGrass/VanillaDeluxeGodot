#pragma once

#include "types.h"
#include "ov054/star_coin.h"

class SlotPlayer;

struct ProcessKindRecord;

struct TileBoundsRecord;

extern const TileBoundsRecord gJumpStepLargeSideBounds;

extern const u8 gJumpStepCompressFrameCounts[4];

extern const s32 gJumpStepLaunchSpeeds[2];

extern const s32 gJumpStepPlayerOffsets[2];

extern const TileBoundsRecord gJumpStepTopBounds;

extern const TileBoundsRecord gJumpStepUndersideBounds;

extern const TileBoundsRecord gJumpStepLargeUndersideBounds;

extern const TileBoundsRecord gJumpStepSideBounds;

extern const TileBoundsRecord gJumpStepLargeTopBounds;

extern ProcessKindRecord gJumpStepRecord;

class Collider;

struct ColliderParams;

class JumpStep;

class JumpStep : public ModelObject {
public:
    JumpStep() {}
    virtual ~JumpStep() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceBeingCarriedState();
    virtual BOOL AdvanceThrownReverseKeepSpeedState();
    virtual void StartBeingThrown();
    virtual void StopBeingThrown();
    virtual void StartBeingCarried();
    virtual void StopBeingCarried();
    virtual s32 ReactToHazard();
    virtual void NudgeUpLight();
    virtual void NudgeUpHeavy();
    virtual void NotifyBeforeDraw();
    virtual void RefreshNodePositionsAfterDraw();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc renderCallback);
    void SetRenderObjectUser(void *userData);
    BOOL NopHandler();
    BOOL AdvanceCompressAndLaunch();
    void AdvancePlayerLaunch(s32 slot);
    BOOL IsLaunchInputGiven(SlotPlayer *player, s32 slot);
    BOOL UpdateCompressAndCarry();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(JumpStepFn *funcEntry);
    BOOL TryCatchPlayerOnTop(Collider *collider, SlotPlayer *slotPlayer);
    static BOOL LoadJumpStepNsbmd();

    /* 4a0 */ JumpStepFn *mCurrentFuncEntry;
    /* 4a4 */ s32 mColliderOffsetX;
    /* 4a8 */ s32 mColliderOffsetY;
    /* 4ac */ s32 mColliderHalfWidth;
    /* 4b0 */ s32 mColliderHalfHeight;
    /* 4b4 */ Vector mTopNodePos;
    /* 4c4 */ s32 mLaunchSpeeds[2];
    /* 4cc */ s32 mPlayerPosXs[2];
    /* 4d4 */ s32 mUnsquashedColliderOffsetY;
    /* 4d8 */ s32 mUnsquashedColliderHalfHeight;
    /* 4dc */ s32 mSavedSurfaceVelocityX;
    /* 4e0 */ s32 mSizeIndex;
    /* 4e4 */ s32 mSquashScale;
    /* 4e8 */ s32 mInverseSquashScale;
    /* 4ec */ u16 mWasJumpHeld[2];
    /* 4f0 */ u16 mHasSavedSurfaceVelocityX;
    /* 4f2 */ u16 mReentryTimers[2];
    /* 4f6 */ u16 mWasOnGround;
    /* 4f8 */ u16 mIsPlayerOn[2];
    /* 4fc */ u16 mLaunchKinds[2];
    /* 500 */ u16 mIsCompressing;
    /* 502 */ u16 mGroundedFrames;
    /* 504 */ s8 mCurrentFuncStep;
    /* 505 */ u8 mCatchTimer;
    /* 506 */ u8 mCompressTimer;
};

class Process;

extern const ColliderParams gJumpStepColliderParams;

extern JumpStepFn gJumpStepDefaultFuncEntry;

extern JumpStepFn gJumpStepNopFuncEntry;

void WriteJumpStepNodeScale(NNSG3dRS *renderState);

void ResolveJumpStepPlayerContact(Collider *jumpStepCollider, Collider *playerCollider);

Process *CreateJumpStep(void);
