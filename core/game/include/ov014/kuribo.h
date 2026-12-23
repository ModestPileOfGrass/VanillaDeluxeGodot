#pragma once

#include "types.h"
#include "ov010/animated_model_object.h"
#include "main/second_startup_screen.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Kuribo;

typedef BOOL (Kuribo::*KuriboFn)(s32);

#define KURIBO_FOG_STATE_START_FOG 0

#define KURIBO_FOG_STATE_START_PULSE 1

#define KURIBO_FOG_STATE_PULSE_FOG 2

#define KURIBO_FOG_STATE_RAISE_FOG_TO_FULL 3

#define KURIBO_FOG_STATE_HOLD_AFTER_FULL 4

#define KURIBO_FOG_STATE_DONE 5

#define KURIBO_FOG_PULSE_RAISE 1

#define KURIBO_FOG_PULSE_LOWER 2

extern const s16 gKuriboFlipRotationStepsByChance[];

extern const s16 gKuriboFlipRotationStepsByWall[];

extern const s32 gKuriboMoveVelocitySlow[];

extern const s32 gKuriboMoveVelocityFast[];

extern const s32 gKuriboMoveVelocityMedium[];

extern const s32 gKuriboContactEmitterOffsetX[];

extern const s32 gKuriboGiantEmitterOffsetX[];

extern const s32 gKuriboRecoilVelocityX[];

extern const s32 gKuriboKnockBackSpeed[];

extern const s32 gKuriboScoreKindByDamageLevel[];

extern const ColliderParams gKuriboColliderParams;

extern const ColliderParams gKuriboSecondColliderParams;

extern const TileBoundsRecord gKuriboTopBounds;

extern const TileBoundsRecord gKuriboSideBounds;

s32 LoadKoopaKeyNsbmd(void);

Process *CreateKuribo(void);

void StartShakeOnMatchingSlots(s32 presetIndex, u8 matchValue);

void RequestEdgeZoom(s32 requestedX);

class SlotPlayer;

// Kuribo: kuri is Japanese for a chestnut.
class Kuribo : public AnimatedModelObject {
public:
    Kuribo() {}
    virtual ~Kuribo() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceDefeatFinish(s32 funcArgument);
    BOOL AdvanceDefeatFog(s32 funcArgument);
    BOOL AdvanceDefeatReleasePlayer(s32 funcArgument);
    BOOL AdvanceDefeatCarryPlayer(s32 funcArgument);
    BOOL AdvanceDefeatWithoutPlayer(s32 funcArgument);
    BOOL AdvanceSpinThenDefeat(s32 funcArgument);
    BOOL AdvanceHurtThrowPlayerAway(s32 funcArgument);
    BOOL AdvanceHurtCarryPlayer(s32 funcArgument);
    BOOL AdvanceRecoil(s32 funcArgument);
    void RefreshNodePositionsAfterDraw();
    void UpdateFlash();
    void RefreshColliderBounds();
    void ResolveBoundsContacts();
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(KuriboFn newFunc, s32 funcArgument);
    KuriboFn HandlerFor(s32 use);
    void AdvanceFogTable();
    BOOL TryFlagPlayerInRect();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    BOOL AdvanceFlipFacingAndRotate(s32 funcArgument);
    BOOL AdvanceMoveInFacing(s32 funcArgument);
    void UpdateRandomTexturePattern();
    BOOL AdvanceGrow(s32 funcArgument);
    BOOL AdvanceMoveToHome(s32 funcArgument);
    BOOL AdvanceUntilFlag(s32 funcArgument);
    void StartFootstepImpactAtFrame();
    void StartFootstepSoundAtFrame();
    void UpdateSquash();
    void StartFlash();
    void DisableContacts();
    void EnableContacts();
    BOOL StartHurtOrDefeat(s32 defeatOnly);
    void PlaceAndAddRightBounds();
    void PlaceAndAddLeftBounds();
    void PlaceAndAddMiddleBounds();
    void StartSquashAndRepelPlayerUp(SlotPlayer *player, BOOL isSmallJump);
    void UpdateScalePulse();
    static BOOL LoadKuriboFiles();

    /* 4bc */ AnimationHolder mKuriboNsbtp;
    /* 4e8 */ Collider mSecondCollider;
    /* 598 */ s32 mColliderOffsetX;
    /* 59c */ s32 mColliderOffsetY;
    /* 5a0 */ s32 mColliderHalfWidth;
    /* 5a4 */ s32 mColliderHalfHeight;
    /* 5a8 */ KuriboFn mCurrentFunc;
    /* 5b0 */ KuriboFn mResumeFunc;
    /* 5b8 */ TwoPointLine mMiddleBounds;
    /* 628 */ TwoPointLine mLeftBounds;
    /* 698 */ TwoPointLine mRightBounds;
    /* 708 */ Vector mAimNodePos;
    /* 718 */ Vector mBoundsAnchorPos;
    /* 728 */ Vector mFirstFootstepPos;
    /* 738 */ Vector mSecondFootstepPos;
    /* 748 */ s32 mHomePosX;
    /* 74c */ s32 mSquashScaleY;
    /* 750 */ s32 mSquashPerCall;
    /* 754 */ s32 mDrawOffsetY;
    /* 758 */ s32 mStomperPosY;
    /* 75c */ s32 mPlayerVelocityY;
    /* 760 */ u32 mUnk_760;
    /* 764 */ u8 pad_764[4];
    /* 768 */ u32 mSpinTotal;
    /* 76c */ u32 mFirstDefeatEmitterEntry;
    /* 770 */ u32 mSecondDefeatEmitterEntry;
    /* 774 */ u16 mTexturePatternPlaying;
    /* 776 */ u16 mTexturePatternTimer;
    /* 778 */ u16 mUnk_778;
    /* 77a */ u16 mSquashTimer;
    /* 77c */ u16 mFlipTimer;
    /* 77e */ u16 mRecoilTimer;
    /* 780 */ u16 mFootstepTimer;
    /* 782 */ u16 mDamageLevel;
    /* 784 */ u16 mFlipHoldTimer;
    /* 786 */ u16 mDamage;
    /* 788 */ u16 mSquashRecovering;
    /* 78a */ u16 mSquashFrames;
    /* 78c */ u16 mFlipByChance;
    /* 78e */ u16 mFlipAnimationEnded;
    /* 790 */ s16 mSpinSpeed;
    /* 792 */ s16 mSpinSlowdownPerCall;
    /* 794 */ u16 mSpinDirection;
    /* 796 */ u16 mUnk_796;
    /* 798 */ u16 mHaltPlayer;
    /* 79a */ u16 mKnockBackTimer;
    /* 79c */ u16 mBoundsActive;
    /* 79e */ u16 mFlashToggle;
    /* 7a0 */ u16 mFlashIntervalTimer;
    /* 7a2 */ u16 mFlashRemaining;
    /* 7a4 */ u16 mDefeatWithoutPlayer;
    /* 7a6 */ u16 mGrowStartTimer;
    /* 7a8 */ u16 mArrived;
    /* 7aa */ u16 mPlayerIsGiant;
    /* 7ac */ u16 mFootstepEmitterTimer;
    /* 7ae */ u16 mEdgeZoomActive;
    /* 7b0 */ u8 mUnk_7b0;
    /* 7b1 */ u8 mThrownPlayerSlot;
    /* 7b2 */ u8 mStomperSlot;
    /* 7b3 */ u8 mAimPosShared;
    /* 7b4 */ s8 mCurrentFuncStep;
    /* 7b5 */ u8 pad_7b5[3];
    /* 7b8 */ u32 mFogTable[8];
    /* 7d8 */ u8 mFogPulseDirection;
    /* 7d9 */ u8 mUnk_7d9;
    /* 7da */ u8 mFogPulseTimer;
    /* 7db */ u8 mUnk_7db;
    /* 7dc */ u8 mFogPulseCount;
    /* 7dd */ u8 mFogTableByte;
    /* 7de */ u8 mFogState;
};

void ClearShakesWrapper(void);

extern ProcessKindRecord gKuriboRecord;
