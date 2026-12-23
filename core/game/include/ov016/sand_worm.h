#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"

class Rotation;

struct ProcessKindRecord;

extern const s16 gSandWormFlipLimitFacingNonZero[2];

extern const u8 gSandWormSoundVolumes[4];

extern const s16 gSandWormFlipPerCallFacingZero[2];

extern const s16 gSandWormFlipLimitFacingZero[2];

extern const s16 gSandWormFlipPerCallFacingNonZero[2];

extern const s32 gSandWormBlueShellEmitterOffsetX[2];

extern const s32 gSandWormGiantEmitterOffsetX[2];

extern const u16 gSandWormPartialKindHoldTimers[4];

extern const u16 gSandWormSubmergeHoldTimers[4];

extern const u8 gSandWormRiseChoiceLevel1[8];

extern const s32 gSandWormStopThenSubmergeVelocityX[2];

extern const s32 gSandWormKnockBackX[2];

extern const u8 gSandWormRiseChoiceAboveLevel1[8];

extern const u16 gSandWormPartialRiseHoldTimers[4];

extern const Vec3 gSandWormFirstPartNodeOffset;

extern const Vec3 gSandWormSecondPartNodeOffset;

extern const Vec3 gSandWormAimNodeOffset;

extern const Vec3 gSandWormFourthPartNodeOffset;

extern const s32 gSandWormScoreByDamageLevel[3];

extern const Vec3 gSandWormThirdPartNodeOffset;

extern ProcessKindRecord gSandWormRecord;

class SlotPlayer;

class TileMapView;

class SandWorm;

typedef BOOL (SandWorm::*SandWormFn)();

struct SandWormColliderBounds {
    /* 00 */ s32 mOffsetX;
    /* 04 */ s32 mOffsetY;
    /* 08 */ s32 mHalfWidth;
    /* 0c */ s32 mHalfHeight;
};

class SandWorm : public AnimatedModelObject {
public:
    SandWorm() {}
    virtual ~SandWorm() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void UpdateScalePulse();
    void RefreshNodePositionsAfterDraw();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc callbackFn);
    void SetRenderObjectUser(void *userObject);
    BOOL AdvanceDefeatFinish();
    void UpdateDefeatParts();
    BOOL AdvanceDefeat();
    void StartSoundAtFrame();
    BOOL AdvanceSquash();
    BOOL AdvanceStopThenSubmerge();
    void RefreshPartColliderBounds();
    void RemovePartColliders();
    void UpdateFlash();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(SandWormFn *newFuncEntry);
    BOOL AdvanceThrowPlayerAway();
    BOOL AdvanceCarryPlayerDown();
    BOOL AdvanceFallToHidden();
    BOOL AdvanceSubmerge();
    BOOL AdvanceHoldBeforeSubmerge();
    BOOL AdvanceAimAndShoot();
    BOOL AdvanceRiseFull();
    BOOL AdvancePartialRiseHold();
    BOOL AdvanceRisePartial();
    BOOL AdvanceRelocateWhileHidden();
    BOOL AdvanceIntroEnd();
    BOOL AdvanceIntroRise();
    BOOL AdvanceUntilFlag();
    BOOL TryFinishFlipRotation();
    void UpdateOscillation();
    void KeepEmittersAtHomeHeight();
    void CreateEmittersAtHomeHeight();
    BOOL TryRefreshAimAngle();
    void AddPartColliders();
    s32 GetDamageLevel();
    void ReactToBlueShellSlide();
    void ReactToEnemyContact();
    void ReactToPlayerAttack();
    void ReactToMovingPlayer();
    void ReactToProjectile();
    void ReactToGroundPoundDive();
    void ReactToGiantContact();
    void ReactToRecordedContact();
    void ReactToStomp();
    void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    void DamageOrKnockBackPlayer(SlotPlayer *slotPlayer);
    void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    BOOL StartHurtOrDefeat(s32 isProjectileHit);

// mGroundModel: jimen is Japanese for ground, from the name of its model file.
    /* 4bc */ ModelRender mGroundModel;
    /* 54c */ AnimationHolderBase mSandWormNsbva;
    /* 564 */ u8 pad_564[8];
    /* 56c */ Collider mFirstPartCollider;
    /* 61c */ Collider mSecondPartCollider;
    /* 6cc */ Collider mThirdPartCollider;
    /* 77c */ Collider mFourthPartCollider;
    /* 82c */ SandWormColliderBounds mColliderBounds[6];
    /* 88c */ Vector mHomePos;
    /* 89c */ Vector mGroundModelPos;
    /* 8ac */ Vector mFirstPartPos;
    /* 8bc */ Vector mSecondPartPos;
    /* 8cc */ Vector mThirdPartPos;
    /* 8dc */ Vector mFourthPartPos;
    /* 8ec */ Vector mAimNodePos;
    /* 8fc */ Vector mShotNodePos;
    /* 90c */ SandWormFn *mCurrentFuncEntry;
    /* 910 */ s32 mLastShotFrame;
    /* 914 */ s32 mRiseLimitPosY;
    /* 918 */ s32 mFullRiseShakeEndPosY;
    /* 91c */ s32 mHiddenPosY;
    /* 920 */ s32 mPartialRiseLimitPosY;
    /* 924 */ s32 mPartialRiseShakeEndPosY;
    /* 928 */ s32 mGrabbedVelocityY;
    /* 92c */ s32 mGrabbedPosY;
    /* 930 */ s32 mCarryStartPosY;
    /* 934 */ s32 mVisibilityFrame;
    /* 938 */ s32 mLastSoundFrame;
    /* 93c */ s16 mAimRotation;
    /* 93e */ s16 mFlipRotation;
    /* 940 */ s32 mFirstEmitterEntry;
    /* 944 */ s32 mSecondEmitterEntry;
    /* 948 */ s32 mThirdEmitterEntry;
    /* 94c */ u16 mIsShaking;
    /* 94e */ u16 mSquashHoldTimer;
    /* 950 */ u16 mDefeatPartCount;
    /* 952 */ u16 mDamage;
    /* 954 */ u16 mDefeatStepTimer;
    /* 956 */ u8 pad_956[2];
    /* 958 */ u16 mHandlerTimer;
    /* 95a */ u16 mFlashToggle;
    /* 95c */ u16 mFlashIntervalTimer;
    /* 95e */ u16 mFlashRemaining;
    /* 960 */ u16 mRiseTimer;
    /* 962 */ u16 mCollidersInList;
    /* 964 */ u16 mFlipping;
    /* 966 */ u16 mFlipRotationCount;
    /* 968 */ u16 mLastPositionBits;
    /* 96a */ u16 mNodeRotationActive;
    /* 96c */ u16 mAimAngleStored;
    /* 96e */ u16 mPartialRiseKind;
    /* 970 */ u16 mKnockBackTimer;
    /* 972 */ u16 mOscillationFrames;
    /* 974 */ u16 mAimAngle;
    /* 976 */ u8 mSquashStep;
    /* 977 */ u8 mGiantContactResult;
    /* 978 */ u8 mGroundPoundCount;
    /* 979 */ u8 mStompCount;
    /* 97a */ u8 mTimedFullRise;
    /* 97b */ u8 mAttackTableIndex;
    /* 97c */ u8 mFlipRotationOn;
    /* 97d */ u8 mStomperSlot;
    /* 97e */ u8 mUnk_97e;
    /* 97f */ u8 mPositionIndex;
    /* 980 */ u8 mPositionHalfOffset;
    /* 981 */ u8 mGrabbedSlot;
    /* 982 */ u8 mAimPosShared;
    /* 983 */ u8 mThrownSlot;
    /* 984 */ u8 mFlipDirectionIndex;
    /* 985 */ s8 mCurrentFuncStep;
};

void WriteNodeRotationYOrX(NNSG3dRS *nodeCallbackState);

void ClearShakesWrapper();

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);

void AddModelProjectileWithRotation(s32 kind, Vector *startPos, s32 startValue, s32 initValue, Vector *scale,
                                    Rotation *rotation);

extern const ColliderParams gSandWormColliderParams;

extern SandWormFn gRelocateWhileHiddenFuncEntry;

extern SandWormFn gSandWormIntroRiseFuncEntry;

extern SandWormFn gHoldBeforeSubmergeFuncEntry;

extern SandWormFn gSandWormIntroEndFuncEntry;

extern SandWormFn gSandWormThrowPlayerAwayFuncEntry;

extern SandWormFn gSandWormAimAndShootFuncEntry;

extern SandWormFn gSandWormRiseFullFuncEntry;

extern SandWormFn gSandWormPartialRiseHoldFuncEntry;

extern SandWormFn gSandWormRisePartialFuncEntry;

extern SandWormFn gSandWormDefeatFuncEntry;

extern SandWormFn gSandWormUntilFlagFuncEntry;

extern SandWormFn gSandWormDefeatFinishFuncEntry;

extern SandWormFn gSandWormSubmergeFuncEntry;

class Process;

extern SandWormFn gSandWormSquashFuncEntry;

extern SandWormFn gSandWormStopThenSubmergeFuncEntry;

extern SandWormFn gSandWormFallToHiddenFuncEntry;

extern SandWormFn gSandWormCarryPlayerDownFuncEntry;

BOOL LoadSandWormFiles();

Process *CreateSandWorm();
