#pragma once

#include "types.h"
#include "ov013/speed_x_by_side.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ParamByDirectionTable;

struct CarryHeightTable;

struct SpeedXBySide;

struct PushXBySideTable;

struct RecoilSpeedTable;

struct ChoiceMaskTable;

struct SpeedByKindTable;

struct ObjectParamTable;

struct HeapSizeByKind;

struct BoundEdgeOffsetTable;

struct PieceModelFileIdTable;

struct TileBoundsRecord;

extern const s16 gRotationPerCallByDirection[2];

extern const s16 gFacingAngleByDirection[2];

extern const u16 gDefeatOnFlagAnimationByKind[3];

extern const u16 gFinishAnimationByKind[3];

extern const u16 gDefeatAnimationByKind[3];

extern const u16 gObjectThenImpactAnimationByKind[3];

extern const u16 gLandingAnimationByKind[3];

extern const u16 gObjectNearHeadAnimationByKind[3];

extern const u16 gRotateAndAccelerateAnimationByKind[3];

extern const u16 gFallAnimationByKind[3];

extern const u16 gMoveAnimationReversedSpeedByKind[3];

extern const u16 gIntroAnimationByKind[3];

extern const u16 gReduceSpeedAnimationByKind[3];

extern const u16 gAccelerateToBoundAnimationByKind[3];

extern const u16 gRotateBackAnimationByKind[3];

struct ValuesByKind {
    u16 mUnk_00[3];
};

extern const ValuesByKind gMoveAnimationByKind;

extern const u16 gMoveAnimationReversedByKind[3];

extern const u16 gRecoilAnimationByKind[3];

extern const u16 gCarryAnimationByKind[3];

extern const u16 gJumpAnimationByKind[3];

extern const ValuesByKind gMoveAnimationSpeedByKind;

extern const s8 gBreakPieceIndices[8];

extern const u32 gActionFramePosSecondKind[2];

extern const s16 gJumpTimersSecondKind[4];

extern const u32 gAttackFramePosThirdKind[2];

extern const u32 gJumpFramePosThirdKind[2];

extern const u32 gJumpFramePosFirstKind[2];

extern const u32 gAttackFramePosFirstKind[2];

extern const s16 gJumpTimersThirdKind[4];

extern const s16 gJumpTimersFirstKind[4];

extern const ChoiceMaskTable gAttackChoiceMasks;

extern const s8 gDefeatPieceIndices[8];

extern const ParamByDirectionTable gMoveParamByDirection;

extern const CarryHeightTable gCarryHeightByScale;

extern const SpeedXBySide gJumpSpeedXByDirection;

extern const PushXBySideTable gPushXBySide;

extern const RecoilSpeedTable gRecoilSpeeds;

extern const ObjectParamTable gThreeObjectParams;

extern const TileBoundsRecord gKoopaNewUndersideBounds;

extern const TileBoundsRecord gKoopaNewSideBounds;

extern const u32 gEventParticleIdsByKind[3];

extern const u32 gEventFramePosWindowByKind[3];

extern const u32 gTripleParticleSecondIdByKind[3];

extern const u32 gTripleParticleThirdIdByKind[3];

extern const s16 gBarrageAngles[6];

extern const SpeedByKindTable gMoveSpeedByKind;

extern const u32 gJumpAirFramePosByKind[3];

extern const TileBoundsRecord gKoopaNewTopBounds;

extern const u32 gTripleParticleFirstIdByKind[3];

extern const HeapSizeByKind gKoopaNewHeapSizeByKind;

extern const u32 gJumpEndFramePosByKind[3];

extern const BoundEdgeOffsetTable gMaxBoundEdgeOffsets;

extern const s16 gAttackTimersFirstKind[8];

extern const s16 gAttackTimersSecondKind[8];

extern const BoundEdgeOffsetTable gMinBoundEdgeOffsets;

extern const s16 gAttackTimersThirdKind[8];

extern const PieceModelFileIdTable gPieceModelFileIds;

struct ProcessKindRecord;

extern ProcessKindRecord gFirstKindRecord;

extern ProcessKindRecord gSecondKindRecord;

extern ProcessKindRecord gThirdKindRecord;

class Rotation;

class Vector;

class Collider;

class KoopaNew;

typedef BOOL (KoopaNew::*KoopaNewBoolNoArgFn)();

class Collider;

typedef void (KoopaNew::*KoopaNewSlotPlayerFn)(SlotPlayer *);

// Values 2 to 5 of KoopaNew::mJumpCycleStep.
#define KOOPA_NEW_JUMP_RISE_UNTIL_CRY 2

#define KOOPA_NEW_JUMP_RISE_UNTIL_SECOND_LIMIT 3

#define KOOPA_NEW_JUMP_COUNTDOWN_THEN_FALL 4

#define KOOPA_NEW_JUMP_FALL_UNTIL_LIMIT 5

void RotateJointByHeadAngle(NNSG3dRS *callbackInfo);

void ClearShakesWrapper();

struct ColliderParams;

class KoopaNew;

typedef void (KoopaNew::*KoopaNewVoidNoArgFn)();

typedef BOOL (KoopaNew::*KoopaNewCurrentFn)(s32);

extern const s32 gPushXByScale[2];

extern const s32 gPushYByScale[2];

extern const s32 gBodyScaleByIndex[2];

extern const s32 gJumpSpeedYByKind[3];

extern const s32 gDamageLevelValues[3];

struct BoundEdgeOffsetTable {
    /* 00 */ s32 mOffsets[2][2];
};

class KoopaNewPiece {
public:
    KoopaNewPiece();
    ~KoopaNewPiece();
    void Draw(ModelRender *modelList);
    void AdvanceAtPos(Vector *pos);
    void ResetAtPos(Vector *pos, s32 pieceIndex);

    /* 00 */ s8 mPieceIndex;
    /* 04 */ Rotation mRotation;
    /* 10 */ s16 mRotationPerCall;
    /* 14 */ Vector mPos;
};

typedef s32 (KoopaNew::*KoopaNewIntNoArgFn)();

class SlotPlayer;

class KoopaNew : public ReactiveObject {
public:
    KoopaNew();
    virtual ~KoopaNew() {}
// KoopaNew.mParticleKind: StartHeadParticles creates the emitter pair chosen by mKind for this value.
#define KOOPA_NEW_PARTICLE_BY_KIND 0
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual void AdvanceVisualsAfterMove();
    virtual void ReactToProjectile();
    virtual void ReactToBlueShellSlide();
    virtual BOOL TryClaimContactFromPlayer(Collider *collider, Collider *otherCollider);
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    void GetEmitterParticlePositions(Vector *positions, u32 handle, u32 maxCount);
    s32 GetMaxBoundEdgePosX();
    s32 GetMinBoundEdgePosX();
    void StartCarryAnimation();
    void StartFallAnimation();
    void StartRecoilAnimation();
    void StartIntroAnimation();
    void StartFinishAnimation();
    void StartJumpCyclesAnimation();
    void StartDefeatAnimation();
    void StartDefeatOnFlagAnimation();
    void StartLandingAnimation();
    void StartJumpAnimation();
    void StartReduceSpeedAnimation();
    void StartAccelerateToBoundAnimation();
    void StartRotateAndAccelerateAnimation();
    void StartObjectThenImpactAnimation();
    void StartThrowsAnimation();
    void StartCreateObjectNearHeadAnimation();
    void StartMoveAnimationReversed();
    void StartMoveAnimation();
    void StartRotateThenMoveToEdgeAnimation();
    void StartPauseAnimation();
    void DrawPieces();
    void ResetPieces(Vector *pos, const s8 *pieceIndices, s32 pieceCount);
    void DrawThirdKind();
    void DrawSecondKind();
    void DrawSecondModel();
    void DrawFirstKind();
    BOOL EaseHeadAngleToSlightTilt();
    void SetFourthBodyBoxLarge();
    void SetFourthBodyBoxSmall();
    void SetThirdBodyBoxLarge();
    void SetThirdBodyBoxSmall();
    void SetSecondBodyBoxLarge();
    void SetSecondBodyBoxSmall();
    void SetHeadBoxLarge();
    void SetHeadBoxSmall();
    void SetBodyBoxLarge();
    void SetBodyBoxSmall();
    BOOL TryStartBarrage();
    void ResetJumpTimerAndAdvanceAttackTimer();
    void AdvanceAllTimers();
    BOOL AdvanceDefeatThirdKind(s32 funcArgument);
    BOOL AdvanceDefeatedIntoPieces(s32 funcArgument);
    BOOL AdvanceDefeatSecondKind(s32 funcArgument);
    void StartImpactThirdKind();
    void StartImpactSecondKind();
    void StartImpactFirstKind();
    void AdvanceStartEventsWithSound();
    void AdvanceStartEventsWithShake();
    void AdvanceMoveSoundEvents();
    void AdvanceMoveEventsWithShake();
    void StartFiveParticlesAt(Vector *pos);
    void UpdateEmittersAtSlotHeight();
    void StartEmittersAtSlotHeight();
    BOOL AdvanceSecondModelRiseAndFall(s32 funcArgument);
    BOOL AdvanceJumpCycle();
    BOOL AdvanceJumpCyclesAfterDefeat(s32 funcArgument);
    BOOL AdvanceDefeatFirstKind(s32 funcArgument);
    BOOL AdvanceDefeatOnFlag(s32 funcArgument);
    BOOL AdvanceRecoilAfterContact(s32 funcArgument);
    BOOL AdvanceRecoilAfterDamage(s32 funcArgument);
    BOOL AdvanceFinishAnimationThenBreak(s32 funcArgument);
    BOOL AdvanceFinishAnimationThenDefeat(s32 funcArgument);
    BOOL AdvanceBreakIntoPieces(s32 funcArgument);
    BOOL AdvanceCarrySlotObjectThenBreak(s32 funcArgument);
    BOOL AdvanceShrinkToBodyScale(s32 funcArgument);
    BOOL AdvanceCarryAndJumpSlotObject(s32 funcArgument);
    BOOL AdvanceReduceSpeedToStop(s32 funcArgument);
    BOOL AdvanceAccelerateToBound(s32 funcArgument);
    BOOL AdvanceRotateAndAccelerate(s32 funcArgument);
    BOOL AdvanceRotateThenMoveToEdge(s32 funcArgument);
    s32 RefreshMoveDirection();
    BOOL TryFaceAfterTimer();
    void CreateBarrageObjectAtPos(Vector *pos);
    void CreateThreeObjectsAtPos(Vector *pos);
    void CreateObjectAtPosWithFlags(Vector *pos);
    void CreateObjectAtPos(Vector *pos);
    void CreateObjectNearHead();
    void ThrowProjectile();
    BOOL AdvanceThrows(s32 funcArgument);
    BOOL AdvanceObjectThenImpact(s32 funcArgument);
    BOOL AdvanceCreateObjectNearHead(s32 funcArgument);
    void StartJump();
    BOOL AdvanceLanding(s32 funcArgument);
    BOOL AdvanceJump(s32 funcArgument);
    BOOL GetEdgeReachedThirdKind();
    s32 GetEdgeReachedSecondKind();
    BOOL GetEdgeReachedFirstKind();
    s32 GetEdgeReached();
    void StartMoveInDirection();
    BOOL AdvanceMoveToEdge(s32 funcArgument);
    BOOL AdvanceBarrage(s32 funcArgument);
    void AdvanceAttackAndJumpTimers();
    BOOL AdvanceIntroThirdKind(s32 funcArgument);
    BOOL AdvanceIntroMoveInSecondKind(s32 funcArgument);
    BOOL AdvanceIntroLandingSecondKind(s32 funcArgument);
    BOOL AdvanceIntroLandingFirstKind(s32 funcArgument);
    BOOL AdvanceFallToGround(s32 funcArgument);
    BOOL AdvanceUntilFlag(s32);
    BOOL AdvancePauseAtEdge(s32 funcArgument);
    BOOL NopTryInterrupt();
    static KoopaNewCurrentFn HandlerForGroup1(s32 use);
    static KoopaNewCurrentFn HandlerForGroup2(s32 use);
    static KoopaNewIntNoArgFn HandlerForGroup3(s32 use);
    static KoopaNewSlotPlayerFn DamageAndKnockBackSlotObjectFunc();
    static KoopaNewVoidNoArgFn AdvanceAttackAndJumpTimersFunc();
    static KoopaNewVoidNoArgFn DrawFirstKindFunc();
    static KoopaNewCurrentFn HandlerForGroup4(s32 use);
    static KoopaNewCurrentFn HandlerForGroup5(s32 use);
    static KoopaNewSlotPlayerFn DamageSlotObjectIfVulnerableFunc();
    static KoopaNewCurrentFn AdvanceObjectThenImpact2Func();
    static KoopaNewVoidNoArgFn HandlerForGroup6(s32 use);
    static KoopaNewVoidNoArgFn AdvanceMoveSoundEventsFunc();
    static KoopaNewVoidNoArgFn HandlerForGroup7(s32 use);
    static KoopaNewCurrentFn HandlerForGroup8(s32 use);
    static KoopaNewVoidNoArgFn HandlerForGroup9(s32 use);
    static KoopaNewVectorFn HandlerForGroup10(s32 use);
    static KoopaNewBoolNoArgFn NopTryInterruptFunc();
    static void GetStartImpactSecondKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetThirdBodyBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetHeadBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetFourthBodyBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetThirdBodyBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetAdvanceStartEventsWithSoundFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetFourthBodyBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetCreateObjectAtPosFirstKindFunc(KoopaNewVectorFn *out);
    static void GetSetThirdBodyBoxLargeFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetSecondBodyBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetFourthBodyBoxLargeFunc(KoopaNewVoidNoArgFn *out);
    static void GetAdvanceStartEventsWithShakeFirstKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetStartImpactFirstKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetCreateObjectAtPosSecondKindFunc(KoopaNewVectorFn *out);
    static void GetSetSecondBodyBoxLargeFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetHeadBoxLargeFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetHeadBoxSmallFirstKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetAdvanceStartEventsWithShakeThirdKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetSetSecondBodyBoxSmallSecondKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetStartImpactThirdKindFunc(KoopaNewVoidNoArgFn *out);
    static void GetCreateObjectAtPosWithFlagsFunc(KoopaNewVectorFn *out);

    /* 3f4 */ ModelRenderAnimationBlend mBodyModel;
    /* 4b8 */ ModelRenderAnimation mSecondModel;
    /* 560 */ ModelRender mPieceModels[6];
    /* 8c0 */ KoopaNewPiece mPieces[8];
    /* 9e0 */ KoopaNewCurrentFn mCurrentFunc;
    /* 9e8 */ void (KoopaNew::*mDrawFunc)();
    /* 9f0 */ void (KoopaNew::*mTimerFunc)();
    /* 9f8 */ BOOL (KoopaNew::*mTryActionFunc)(s32);
    /* a00 */ void (KoopaNew::*mCreateObjectFunc)(Vector *);
    /* a08 */ BOOL (KoopaNew::*mTryInterruptFunc)();
    /* a10 */ s32 (KoopaNew::*mEdgeReachedFunc)();
    /* a18 */ KoopaNewSlotPlayerFn mContactFunc;
    /* a20 */ void (KoopaNew::*mSetBodyBoxFunc)();
    /* a28 */ void (KoopaNew::*mSetHeadBoxFunc)();
    /* a30 */ void (KoopaNew::*mSetSecondBodyBoxFunc)();
    /* a38 */ void (KoopaNew::*mSetThirdBodyBoxFunc)();
    /* a40 */ void (KoopaNew::*mSetFourthBodyBoxFunc)();
    /* a48 */ void (KoopaNew::*mMoveEventsFunc)();
    /* a50 */ void (KoopaNew::*mStartMoveEventsFunc)();
    /* a58 */ void (KoopaNew::*mImpactFunc)();
    void EaseHeadAngleByHeight();
    BOOL EaseHeadAngleToZero();
    BOOL ThrowEaseHeadAngleToZero();
    BOOL ObjectEaseHeadAngleToZero();
    void UpdateHeadAngleTowardSlotObject();
    void UpdateSecondParticlePos();
    void UpdateFirstParticlePos();
    void UpdateThrowPos();
    void UpdateHeadPos();
    void RefreshBounds();
    void InitTimersAndStartFirstFunc();
    void InitTileContact();
    void SetFacingFromSide();
    void SetupKindFuncs();
    void StartThreeParticlesAt(Vector *pos);
    void StartHeadParticles();
    void StartDefaultActionAndClearFlags();
    BOOL TrySetJumpDirection();
    BOOL TryStartActionThirdKind(s32 index);
    BOOL TryStartActionSecondKind(s32 index);
    BOOL TryStartActionFirstKind(s32 index);
    void StartThrowTimer();
    void StartJumpTimer();
    void StartAttackTimer();
    void StartBarrageShake();
    void StartIntroShake();
    void StartCarryEndShakeAndSound();
    void StartShakeAndSoundId(s32 shakeStrength, s32 soundId);
    BOOL LatchFlagAndAdvanceCurrentFunc(s32 argument);
    void StartCarrySequence(s32 argument);
    void StartDefeatSequence(s32 argument);
    void StartRandomAttack(s32 argument);
    BOOL StartMoveToEdge();
    void ToggleDirectionAndStartMoveToEdge();
    void SetupDefeat();
    void KnockBackSlotObjectBySide(SlotPlayer *slotObject);
    void PushSlotObjectBack(SlotPlayer *slotObject);
    void UpdatePulseScale();
    void DamageAndKnockBackSlotObject(SlotPlayer *slotObject);
    void DamageSlotObjectIfVulnerable(SlotPlayer *slotObject);
    void ResolveBlueShellContact(SlotPlayer *slotObject);
    void StartRecoilFromContact(SlotPlayer *slotObject);
    void StartDefeatFromContact(SlotPlayer *slotObject);
    BOOL IsStompContact(Collider *collider, s32 allowRising);
    /* a60 */ s8 mCurrentFuncStep;
    /* a61 */ u8 pad_a61[1];
    /* a62 */ s16 mMoveDirection;
    /* a64 */ s32 mHandlerParam;
    /* a68 */ s8 mKind;
    /* a69 */ s8 mScaleIndex;
    /* a6a */ s8 mEventFlags;
    /* a6b */ s8 mThrowsRemaining;
    /* a6c */ Vector mHeadPos;
    /* a7c */ Vector mThrowPos;
    /* a8c */ Vector mFirstParticlePos;
    /* a9c */ Vector mSecondParticlePos;
    /* aac */ s32 mAccelPerCall;
    /* ab0 */ s32 mSavedSlotObjectVelocityX;
    /* ab4 */ s8 mIsFlagLatched;
    /* ab5 */ s8 mEndProgress;
    /* ab6 */ u8 pad_ab6[2];
    /* ab8 */ s32 mMinBoundPosX;
    /* abc */ s32 mMaxBoundPosX;
    /* ac0 */ s8 mJumpCyclesRemaining;
    /* ac1 */ s8 mJumpCycleStep;
    /* ac2 */ u8 pad_ac2;
    /* ac3 */ s8 mIsImpactDone;
    /* ac4 */ s8 mIsEdgeZoomRequested;
    /* ac5 */ u8 pad_ac5;
    /* ac6 */ u16 mContactTimer;
    /* ac8 */ s32 mScaleFactor;
    /* acc */ SlotPlayer *mSlotObject;
    /* ad0 */ s8 mRecoilDirection;
    /* ad1 */ s8 mIsHeadAngleEnabled;
    /* ad2 */ s16 mHeadAngle;
    /* ad4 */ s8 mPendingDirection;
    /* ad5 */ s8 mHealth;
    /* ad6 */ s8 mDamageLevelsRemaining;
    /* ad7 */ s8 mIsFlashing;
    /* ad8 */ u16 mTimer;
    /* ada */ u16 mFlashTimer;
    /* adc */ s16 mFaceTimer;
    /* ade */ s16 mPulseTimer;
    /* ae0 */ s8 mAttackTimerIndex;
    /* ae1 */ u8 pad_ae1;
    /* ae2 */ s16 mAttackTimer;
    /* ae4 */ s16 mJumpTimer;
    /* ae6 */ s16 mThrowTimer;
    /* ae8 */ s8 mParticleKind;
    /* ae9 */ u8 pad_ae9[1];
    /* aea */ s16 mBarrageIndex;
    /* aec */ Collider mMainCollider;
    /* b9c */ Collider mHeadCollider;
    /* c4c */ TileContact mTileContact;
    /* d04 */ s32 mFirstEmitterHandle;
    /* d08 */ s32 mSecondEmitterHandle;
};

void SetDefeatProgress(s32 progress);

void RequestEdgeZoom(s32 requestedX);

BOOL SetKoopaNewCurrentFunc(KoopaNew *boss, KoopaNewCurrentFn newFunc, s32 argument);

extern const ColliderParams gHeadBoxSmall;

extern const ColliderParams gHeadBoxLarge;

class KoopaNew;

struct HeapSizeByKind {
    /* 00 */ s32 mHeapSizeByKind[3];
};

struct HeadParticleIdPair {
    /* 00 */ u32 mFirstParticleId;
    /* 04 */ u32 mSecondParticleId;
};

void SetAttackRaised(s32 value);

extern const HeadParticleIdPair gHeadParticleIdsByKind[3];

struct RecoilSpeedTable {
    /* 00 */ s32 mSpeeds[2];
};

extern const u32 gKindParticleIds[][5];

class KoopaNew;

struct ParamByDirectionTable {
    /* 00 */ s32 mParamByDirection[2];
};

struct PushXBySideTable {
    /* 00 */ s32 mPushXBySide[2];
};

struct ChoiceMaskTable {
    /* 00 */ s32 mChoiceMasks[2];
};

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);

BOOL IsAttackRaised();

s32 GetAttackRaised();

extern const s16 *gAttackTimersByKind[];

extern const s16 *gJumpTimersByKind[];

struct PieceModelFileIdTable {
    /* 00 */ u32 mPieceModelFileIds[6];
};

class Koopafire;

typedef BOOL (Koopafire::*KoopafireFn)(s32);

BOOL LoadThirdKindFiles();

BOOL LoadSecondKindFiles();

BOOL LoadFirstKindFiles();

s32 GetDefeatProgress();

Process *CreateKoopaNewThirdKind();

Process *CreateKoopaNewSecondKind();

Process *CreateKoopaNew();

extern s8 gIsAttackRaised;

extern s8 gDefeatProgress;
