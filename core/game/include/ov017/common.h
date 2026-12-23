#pragma once
#include "types.h"
#include "ov010/animated_model_object.h"

class Togezo;

class ThunderJugem;

class ThunderJugemLightning;

class ThunderJugem;

struct Collider;

typedef BOOL (ThunderJugem::*ThunderJugemFn)();

#define THUNDER_JUGEM_FOG_STATE_START_FOG 0

#define THUNDER_JUGEM_FOG_STATE_PULSE_START 1

#define THUNDER_JUGEM_FOG_STATE_PULSE 2

#define THUNDER_JUGEM_FOG_STATE_RAMP 3

#define THUNDER_JUGEM_FOG_STATE_HOLD_AFTER_RAMP 4

#define THUNDER_JUGEM_FOG_STATE_DONE 5

#define THUNDER_JUGEM_FOG_PULSE_RAISE 1

#define THUNDER_JUGEM_FOG_PULSE_LOWER 2

// ThunderJugem.mGiantContactResult: set by the giant-power contact, consumed in ReactToStomp (squash or knock back).
#define THUNDER_JUGEM_GIANT_CONTACT_NONE 0

#define THUNDER_JUGEM_GIANT_CONTACT_SQUASH 1

#define THUNDER_JUGEM_GIANT_CONTACT_KNOCK_BACK 2

class ThunderJugem : public AnimatedModelObject {
public:
    virtual ~ThunderJugem() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void RefreshNodePositionsAfterDraw();
    BOOL AdvanceDefeat();
    void WriteDefeatTiles();
    BOOL AdvanceSpinToHomeHeight();
    BOOL AdvanceSquash();
    BOOL AdvanceKnockBackSpin();
    BOOL AdvanceHurtAfterStomp();
    BOOL AdvanceFlyAndCreateLightning();
    void RefreshEdgeAndClearContact();
    void CreateEmitterAtBoundsCenter();
    BOOL AdvanceCreateAndThrow();
    void SetThrownVelocity(Togezo *togezo);
    BOOL AdvanceFlyThenThrow();
    BOOL AdvanceFlipFacing();
    BOOL AdvanceCircleAndSwoop();
    void StartSwoop();
    BOOL AdvanceIntroEnd();
    BOOL AdvanceIntroLightning();
    BOOL AdvanceIntroGrow();
    BOOL AdvanceUntilFlag();
    void AdvanceCirclePosition();
    void AdvanceSwoop();
    void AdvanceSidewaysFlight(s32 flightMode);
    s32 AddSlotOffsetAndWrap(s32 pointX, s32 slotIndex);
    BOOL IsRightOfBoundsCenter(s32 pointX, s32 slotIndex);
    void StartNextAttack();
    void StopStrikeEmitters();
    void KeepStrikeEmitters();
    void StopChargeEmitters();
    void KeepChargeEmitters();
    void KeepFlightEmitter();
    BOOL IsOutsideViewBox(s32 halfWidthIndex);
    void AdvanceFogTable();
    BOOL GetDamageLevel();
    void UpdateFlash();
    void AdvanceCurrentFuncOrDefault();
    void SetCurrentFuncOnly(ThunderJugemFn *newFuncEntry);
    BOOL SetCurrentFunc(ThunderJugemFn *newFuncEntry);
    static ThunderJugemFn HandlerFor(s32 use);
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL StartHurtOrDefeat();

    /* 4bc */ ThunderJugemFn *mCurrentFuncEntry;
    /* 4c0 */ ThunderJugemFn *mSavedFuncEntry;
    /* 4c4 */ s32 mCarriedObjectId;
    /* 4c8 */ Vector mThrowNodePos;
    /* 4d8 */ Vector mCarryNodePos;
    /* 4e8 */ Vector mCircleCenter;
    /* 4f8 */ s32 mGroundContactHeight;
    /* 4fc */ s32 mHomeHeight;
    /* 500 */ s32 mSwoopSpeedPerCall;
    /* 504 */ s32 mDefeatStartHeight;
    /* 508 */ s32 mIntroSwayAmplitude;
    /* 50c */ s32 mIntroSwayCenter;
    /* 510 */ s32 mKnockBackSpinPerCall;
    /* 514 */ s32 mFlightEmitterEntry;
    /* 518 */ s32 mFirstChargeEmitterEntry;
    /* 51c */ s32 mSecondChargeEmitterEntry;
    /* 520 */ s32 mFirstStrikeEmitterEntry;
    /* 524 */ s32 mSecondStrikeEmitterEntry;
    /* 528 */ s32 mFirstDefeatEmitterEntry;
    /* 52c */ s32 mSecondDefeatEmitterEntry;
    /* 530 */ s32 mUnk_530;
    /* 534 */ s32 mUnk_534;
    /* 538 */ u32 mAngleProgress;
    /* 53c */ u32 mSpinProgress;
    /* 540 */ u16 mSpinPerCall;
    /* 542 */ u16 mChargeEmitterTimer;
    /* 544 */ u16 mStrikeEmitterTimer;
    /* 546 */ u16 mGroundCheckTimer;
    /* 548 */ u16 mDamage;
    /* 54a */ u16 mUnk_54a;
    /* 54c */ u16 mGroundContactCount;
    /* 54e */ u16 mSquashHoldTimer;
    /* 550 */ u16 mAttackTableIndex;
    /* 552 */ u16 mLightningCount;
    /* 554 */ u16 mThrowTimer;
    /* 556 */ u16 mHurtTimer;
    /* 558 */ u16 mDefeatStep;
    /* 55a */ u16 mFlashToggle;
    /* 55c */ u16 mFlashIntervalTimer;
    /* 55e */ u16 mFlashRemaining;
    /* 560 */ u16 mThrowCount;
    /* 562 */ u16 mDefeatTimer;
    /* 564 */ u16 mUnk_564;
    /* 566 */ u16 mUnk_566;
    /* 568 */ u16 mSwoopStarted;
    /* 56a */ u16 mSwoopKind;
    /* 56c */ u16 mChargeTimer;
    /* 56e */ u16 mAtBoundsEdge;
    /* 570 */ u16 mColliderEnableTimer;
    /* 572 */ u16 mUnk_572;
    /* 574 */ u16 mLightningContact;
    /* 576 */ u16 mKnockBackTimer;
    /* 578 */ u16 mSavedRotation;
    /* 57a */ s16 mCircleAngle;
    /* 57c */ u8 mSubStep;
    /* 57d */ u8 mGiantContactResult;
    /* 57e */ u8 mGroundPoundCount;
    /* 57f */ u8 mStompCount;
    /* 580 */ u8 mEdgeZoomActive;
    /* 581 */ u8 mSlotIndex;
    /* 582 */ u8 mStomperSlot;
    /* 583 */ u8 mAimPosShared;
    /* 584 */ s8 mCurrentFuncStep;
    /* 585 */ u8 pad_585[0x588 - 0x585];
    /* 588 */ s32 mFogTable[8];
    /* 5a8 */ u8 mFogDirection;
    /* 5a9 */ u8 mUnk_5a9;
    /* 5aa */ u8 mFogPulseTimer;
    /* 5ab */ u8 mUnk_5ab;
    /* 5ac */ u8 mFogPulseCount;
    /* 5ad */ u8 mFogTableByte;
    /* 5ae */ u8 mFogState;
};

extern ThunderJugemFn gThunderJugemDefaultFuncEntry;
extern ThunderJugemFn gCircleAndSwoopFuncEntry;
extern ThunderJugemFn gDefeatFuncEntry;
extern ThunderJugemFn gSpinToHomeHeightFuncEntry;
extern const TileBoundsRecord gThunderJugemTopBounds;
extern const TileBoundsRecord gThunderJugemSideBounds;
extern const ColliderParams gThunderJugemColliderParams;
extern const u8 gDefeatBounceVolumeByCount[4];
extern const s16 gAngleYBySide[2];
extern const s32 gDefeatVelocityXByIndex[2];
extern const s32 gSpinTargetVelocityXByFacing[2];
extern const s32 gTargetVelocityXByRightOfCenter[2];
