#pragma once
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

class ChainLink;

typedef void (ChainLink::*ChainLinkFn)();

class ChainLink {
public:
    ChainLink();
    ~ChainLink();
    void StartFlyingApart();
    void Update();
    void ResetToIdle();
    void AdvanceFall();
    void NopHandler();
    ChainLinkFn HandlerFor(s32 use);

    /* 00 */ ChainLinkFn mHandlerFunc;
    /* 08 */ Vector mPos;
    /* 18 */ Vector mDrawPos;
    /* 28 */ PlaneVector mVelocity;
    /* 34 */ s32 mDrawOffsetY;
};

class WanwanChain;

typedef void (WanwanChain::*WanwanChainFn)(Vector *);

class WanwanChain {
public:
    void StartFlyingApart();
    void StartFollowTrail(Vector *headPos);
    void StartWave();
    void DrawLinks();
    void Update(Vector *headPos);
    void Init(Vector *anchorPos);
    void NopHandler(Vector *headPos);
    void AdvanceFollowTrail(Vector *headPos);
    Vector GetTrailPosition(s32 index);
    void AdvanceHang(Vector *headPos);
    void AdvanceWave(Vector *headPos);
    void AdvanceStretchToAnchor(Vector *headPos);
    void ClampLinksHorizontal(Vector *headPos, s32 spacing);
    void UpdateLinksFall(Vector *headPos);
    BOOL TryInitModelRenderObject();
    WanwanChainFn GetFollowTrailFunc();

    /* 000 */ WanwanChainFn mHandlerFunc;
    /* 008 */ Vector mAnchorPos;
    /* 018 */ ChainLink mLinks[7];
    /* 1a0 */ PlaneVector mTrailPositions[32];
    /* 320 */ ModelRender mWanwanChainNsbmd;
    /* 3b0 */ s32 mIsModelReady;
    /* 3b4 */ Vector mLinkScale;
    /* 3c4 */ s32 mTrailOffsetY;
    /* 3c8 */ s32 mWaveAmplitude;
    /* 3cc */ u16 mWaveAngle;
    /* 3ce */ u8 mTrailIndex;
    /* 3cf */ u8 pad_3cf[1];
};

class Wanwan;

typedef BOOL (Wanwan::*WanwanFn)(s32);

class Collider;

class Wanwan : public ReactiveObject {
public:
    virtual ~Wanwan() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToEnemyContact();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceFlyApart(s32 argument);
    BOOL AdvanceMoveAwayFromAnchor(s32 argument);
    BOOL AdvancePatrolAfterLunge(s32 argument);
    BOOL AdvanceLunge(s32 argument);
    BOOL AdvanceFaceTarget(s32 argument);
    BOOL AdvancePatrol(s32 argument);
    BOOL TryRequestEndIfAllOutOfBounds();
    BOOL IsOutOfBounds(Vector *point, BoundsRect *bounds);
    void RefreshColliderOffset();
    u16 ComputeAngleToNearestSlotObject();
    void MarkHomePoint();
    void StartMovingAwayFromAnchor();
    void RequestEndUnlessFlying();
    BOOL AdvanceRotationToFacing();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(WanwanFn newFunc, s32 funcArgument);
    WanwanChainFn GetStretchToAnchorFunc();
    WanwanFn HandlerForGroup3(s32 use);
    WanwanFn FlyApartFromBlueShellSlide();
    WanwanFn HandlerForGroup2(s32 use);
    WanwanChainFn GetHangFunc();
    WanwanFn HandlerForGroup1(s32 use);

    /* 3f4 */ WanwanChain mChain;
    /* 7c4 */ WanwanFn mCurrentFunc;
    /* 7cc */ ModelRenderAnimation mWanwanNsbmdAndNsbca;
    /* 874 */ Vector mHomePos;
    /* 884 */ Vector mAnchorPos;
    /* 894 */ s32 mGroundY;
    /* 898 */ s32 mColliderDistance;
    /* 89c */ s16 mTargetPitch;
    /* 89e */ u16 mAngleToSlotObject;
    /* 8a0 */ s8 mCurrentFuncStep;
    /* 8a1 */ u8 mLungeFrames;
    /* 8a2 */ u8 mHasReachedChainEnd;
    /* 8a3 */ u8 mHasLandedOnce;
    /* 8a4 */ u8 mHasChosenDirection;
    /* 8a5 */ u8 mLandingsRemaining;
    /* 8a6 */ u8 mContactTimer;
};

extern const s16 gWanwanYawPerCallByFacing[2];
extern const s32 gWanwanStartOffsetY;
extern const s32 gWanwanColliderDistance;
extern const s32 gWanwanGroundOffsetY;
extern const s16 gWanwanEndYawByFacing[2];
extern const s16 gWanwanKnockBackXBySide[2];
extern const s32 gWanwanScale;
extern const s32 gWanwanAnchorOffsetY;
extern const s32 gWanwanAwayVelocityXByFacing[2];
extern const s32 gWanwanAccelerationXByFacing[2];
extern const s32 gWanwanMaxVelocityXByFacing[2];
extern const ColliderParams gWanwanColliderParams;
