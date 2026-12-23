#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/path_progress_tracker.h"

class SlotPlayer;

struct ColliderParams;
class Process;

struct ProcessKindRecord;

extern const s32 gLaunchedVelocityXByFacing[];
extern const s32 gExtraVelocityXByFacing[];
extern const s32 gUnlaunchedVelocityXByFacing[];
extern const ColliderParams gPickupCoinColliderParams;

void LoadNinePartQuadFiles(void);

Process *CreatePickupCoin(void);

Process *CreateFirstPickupCoin(void);

extern ProcessKindRecord gFirstPickupCoinRecord;
extern ProcessKindRecord gSecondPickupCoinRecord;

class Collider;

class PickupCoin;

typedef BOOL (PickupCoin::*PickupCoinFn)();

extern PickupCoinFn gDroppedCoinFuncEntry;
extern PickupCoinFn gPlacedCoinFuncEntry;
extern PickupCoinFn gCreatePlacedCoinsFuncEntry;

// PickupCoin: mKind 0 creates the placed coins, 1 is a placed coin, 2 and 3 are dropped coins.
#define PICKUP_COIN_KIND_CREATOR 0

#define PICKUP_COIN_KIND_PLACED 1

#define PICKUP_COIN_KIND_DROPPED 2

#define PICKUP_COIN_KIND_DROPPED_EXTRA 3

class PickupCoin : public ReactiveObject {
public:
    PickupCoin() {}
    virtual ~PickupCoin() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *other);
    void CreateExtraCoin();
    BOOL AdvanceDroppedCoinState();
    BOOL AdvancePlacedCoinState();
    BOOL AdvanceCreatePlacedCoinsState();
    void CreatePlacedCoin(s32 withSound);
    BOOL TryCountAndSortPositions();
    void AdvancePulseScale();
    void AddCoinAndRequestEnd(SlotPlayer *player, s32 slotIndex);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(const PickupCoinFn *newFuncEntry);

    /* 3f4 */ u8 pad_3f4[0x474 - 0x3f4];
    /* 474 */ s32 mPlacedCoinObjectIds[1];
    /* 478 */ const PickupCoinFn *mCurrentFuncEntry;
    /* 47c */ PathProgressTracker mPathProgressTracker;
    /* 49c */ TileBoundsRecord mTopBounds;
    /* 4a8 */ TileBoundsRecord mUndersideBounds;
    /* 4b4 */ TileBoundsRecord mSideBounds;
    /* 4c0 */ s32 mKind;
    /* 4c4 */ u32 mUsedPositionMask;
    /* 4c8 */ u32 mExtraCoinsLeft;
    /* 4cc */ u32 mPlayerSlot;
    /* 4d0 */ u16 mUnk_4d0;
    /* 4d2 */ u16 mPulseStage;
    /* 4d4 */ u16 mNoTileContactSeen;
    /* 4d6 */ u16 mTimer;
    /* 4d8 */ u16 mColliderTimer;
    /* 4da */ u16 mPlacedCoinPositionIndices[2];
    /* 4de */ u16 mPositionCount;
    /* 4e0 */ u16 mBlinkTimer;
    /* 4e2 */ u16 mBlinkHidden;
    /* 4e4 */ u16 mContactHandled;
    /* 4e6 */ u16 mIsLaunched;
    /* 4e8 */ u16 mGrowStage;
    /* 4ea */ u16 mSolidProbeTimer;
    /* 4ec */ u8 mUnk_4ec;
    /* 4ed */ s8 mCurrentFuncStep;
    /* 4ee */ u8 pad_4ee[2];
};
