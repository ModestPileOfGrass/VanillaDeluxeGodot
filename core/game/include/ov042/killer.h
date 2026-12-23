#pragma once

#include "types.h"
#include "ov000/common.h"
#include "main/second_startup_screen.h"
#include "ov042/killer_cannon.h"

class Vector;

struct ProcessKindRecord;

extern ProcessKindRecord gKillerRecord;

extern ProcessKindRecord gMagKillerRecord;

class KillerCannon;

BOOL LoadKillerNsbmd();

BOOL LoadMagKillerNsbmd(void);

class MagnumBattery : public KillerCannon {
public:
    MagnumBattery() {}
    virtual ~MagnumBattery() {}
};

class Killer;

typedef BOOL (Killer::*KillerFn)();

class Collider;

class SlotPlayer;

class Killer : public ReactiveObject {
public:
    Killer() {}
    virtual ~Killer() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToEnemyContact();
    virtual void ReactToGiantContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void RequestEndOnEvent(SlotPlayer *touchingObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *other);
    virtual void StartPlayerStompJump(SlotPlayer *player, s32 inputAmount);
    BOOL AdvanceFlyAndCreateEmitter();
    void AdvanceTiltBetweenLimits();
    void GrowScaleDepthToHeight();
    void InitSlopeLine();
    BOOL TryResolveSlopeLineContacts();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(KillerFn *newFuncEntry);

    /* 3f4 */ ModelRender mModel;
    /* 484 */ TwoPointLine mSlopeLine;
    /* 4f4 */ Collider mSecondCollider;
    /* 5a4 */ s32 mColliderOffsetX;
    /* 5a8 */ s32 mColliderOffsetY;
    /* 5ac */ s32 mColliderHalfWidth;
    /* 5b0 */ s32 mColliderHalfHeight;
    /* 5b4 */ u8 pad_5b4[0x10];
    /* 5c4 */ KillerFn *mCurrentFuncEntry;
    /* 5c8 */ s32 mIsSmall;
    /* 5cc */ u32 mEmitterHandle;
    /* 5d0 */ s32 mHighParamNibble;
    /* 5d4 */ u16 mEmitterStartTimer;
    /* 5d6 */ u16 mEmitterDepthTimer;
    /* 5d8 */ u16 mIsTiltDecreasing;
    /* 5da */ u16 mStartTimer;
    /* 5dc */ u16 mSlopeLineOffTimer;
    /* 5de */ u16 mHasSlopeLineAndCollider;
    /* 5e0 */ u16 mUnk_5e0;
    /* 5e2 */ u8 mSpeedPatternIndex;
    /* 5e3 */ s8 mCurrentFuncStep;
};

Process *CreateBigShot(Vector *position, u32 parameter);

Killer *TryCreateSmallShotBelowCount(Vector *position, u32 parameter, u32 maxCount);

extern const s16 gShotYawByFacing[2];

extern const u16 gTiltSpeedPerCallByKind[2];

extern const u16 gTiltLimitByKind[2];

extern const s32 gShotTargetVelocityXByFacing[2];

extern const s32 gVelocityXByFacing[2];

extern const s32 gSmallRearOffsetXByFacing[2];

extern const s32 gBigRearOffsetXByFacing[2];

extern const u8 gTiltSpeedKindPattern[16];

extern const s16 gPitchByFixedHeading[10];

extern const ColliderParams gBigShotColliderParams;

extern const ColliderParams gSmallShotColliderParams;

extern const s32 gVelocityYByFixedHeading[8];

extern const s32 gSlopeLineByFacing[8];

extern const s32 gVelocityXByFixedHeading[8];

extern KillerFn gAdvanceFlyAndCreateEmitterFunc;

Process *CreateMagKiller();

Process *CreateKiller();
