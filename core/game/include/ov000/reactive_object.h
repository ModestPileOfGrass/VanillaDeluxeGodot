#pragma once

#include "autoload_2/sine_table.h"
#include "types.h"
#include "ov000/tile_contact.h"
#include "main/line_attachment.h"
#include "ov000/common.h"
#include "main/slot_players.h"

struct ObjectEntry;
struct ObjectKindRow;
class ScreenTransitionHolder;

class PlaneVector;
class Vector;
class Rotation;
class ReactiveObject;
class SlotPlayer;

struct PlayerContactRecord {
    /* 00 */ SlotPlayer *mObject;
    /* 04 */ s32 mOffsetX;
    /* 08 */ s32 mOffsetY;
};

struct SecondContactRecord {
    /* 00 */ SlotPlayer *mObject;
    /* 04 */ s32 mOffsetX;
    /* 08 */ s32 mOffsetY;
    /* 0c */ u16 mSecondCategoryBits;
};

class SlotPlayer;
extern SlotPlayer *(*gNearestFinder)(s32 goalColumn, s32 goalRow, void *outColumn, void *outRow);

struct ParticleEmitter;
BOOL AddTransientForSlotToPool(s8 kind, Vector *pos, s8 slotIndex);
BOOL TryAddPosXAndFlagDirection(SlotPlayer *slotPlayer, s32 delta);
void TryAddClampedPosX(SlotPlayer *slotPlayer, s32 delta);
BOOL IsSpeedTableIndexOne(SlotPlayer *slotPlayer);
Vector GetSlotPlayerNodePosRaised(SlotPlayer *slotPlayer);
BOOL GetTileContactMaskedFlags(TileContact *tileContact);
class Rotation;
class Process;
Process *CreateWithStartValues(u16 kind, u32 param, Vector *position, Rotation *rotation, s32 *scale, s8 *ownerSlot);
template <class T>
static inline T *CreateWithStartValuesAs(u16 kind, u32 param, Vector *position, Rotation *rotation, s32 *scale,
                                         s8 *ownerSlot) {
    return (T *) CreateWithStartValues(kind, param, position, rotation, scale, ownerSlot);
}
SlotPlayer *GetContactSlotPlayer(Collider *collider);
BOOL IsColliderOffViewTop(s32 ownerY, Collider *collider, s32 slot);

void ResolveSlideOrThrownContact(Collider *ownCollider, Collider *otherCollider);
void RecordPlayerContact(Collider *ownCollider, Collider *otherCollider);
BOOL TryCreateTileRunProcess(s32 posX, s32 posY, u32 kindAndSetIndex, u32 tileCount, u8 tileCountSecondByte,
                             u8 direction, s8 ownerSlot);
u32 AdvanceRandomAndSetCallerWrapper(void);
void AddStompChainScoreAtPosition(Vector *position, u32 scoreIndex, s32 slot);
void AddScoreAtPosition(Vector *position, u32 scoreIndex, s32 slot);
void AddCoinTransient(Vector *position, u32 coinIndex, s32 slot);
void AddScoreAboveSlotPlayer(s32 scoreIndex, s32 slot);
void AddScoreAtPositionUnlessTwoSlots(Vector *position, u32 scoreIndex, s32 slot);
u8 GetNearestVerticalSignBit(void *unusedArg, Vector *position);
u8 GetNearestHorizontalSignBit(void *unusedArg, Vector *position);
BOOL IsBoundsOutsideRectById(Vector *position, const BoundsRect *bounds, u32 rectId);

class Process;
class SlotPlayer;

class Vector;

struct TileBoundsRecord;

class ReactiveObject;
class SlotPlayer;

class ColliderObject : public WorldObject {
public:
    ColliderObject();
    virtual ~ColliderObject();
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);

    /* 120 */ Collider mCollider;
    /* 1d0 */ TileContact mMainTileContact;
    /* 288 */ LineAttachment mMainLineAttachment;
    /* 2bc */ u8 mCarryKind;
    /* 2bd */ u8 mFacing;
    /* 2be */ u8 mContainingRectId;
    /* 2bf */ u8 mPushedSideBits;
    /* 2c0 */ s32 mUnk_2c0;
};

enum Facing { FACING_RIGHT, FACING_LEFT };
enum FlagTimerSound { UNK_020986e0_A_0, UNK_020986e0_A_1 };

// ReactiveObject::mScoreKind value that gives no score.
#define REACTIVE_OBJECT_SCORE_KIND_NO_SCORE 2
// Bits of ReactiveObject::mPendingReactions.
#define PENDING_REACTION_ENEMY_CONTACT 0x40
#define PENDING_REACTION_HAZARD 0x80
#define PENDING_REACTION_END_ON_EVENT 0x100
#define PENDING_REACTION_PROJECTILE 0x20
#define PENDING_REACTION_PLAYER_ATTACK 0x200
#define PENDING_REACTION_MOVING_PLAYER 0x1000
#define PENDING_REACTION_STOMP 0x2000
#define PENDING_REACTION_GROUND_POUND_DIVE 0x4000
#define PENDING_REACTION_BLUE_SHELL_SLIDE 0x8000
#define PENDING_REACTION_SPIN_JUMP_CONTACT 0x800
#define PENDING_REACTION_NET_ATTACK_CONTACT 0x10000
#define PENDING_REACTION_GIANT_CONTACT 0x400
// Bits of ReactiveObject::mFlags; BLOCK_ ones stop the PENDING_REACTION_ bit of the same name from being set,
// except BLOCK_END_ON_EVENT, which makes RequestEndOnEvent do nothing.
#define REACTIVE_FLAG_ADD_RIPPLE 0x4
#define REACTIVE_FLAG_NO_BOUNDS_END 0x2
#define REACTIVE_FLAG_BLOCK_END_ON_EVENT 0x10
#define REACTIVE_FLAG_BLOCK_GROUND_POUND_DIVE 0x20
#define REACTIVE_FLAG_BLOCK_GIANT_CONTACT 0x80
#define REACTIVE_FLAG_BLOCK_PLAYER_ATTACK 0x100
#define REACTIVE_FLAG_BLOCK_MOVING_PLAYER 0x200
#define REACTIVE_FLAG_BLOCK_BLUE_SHELL_SLIDE 0x400
#define REACTIVE_FLAG_NO_SCALE_PULSE 0x4000
#define REACTIVE_FLAG_CHECK_CENTER_SOLID 0x8000
// Values of ReactiveObject::mBehaviorState; FLIP_CARRIED is set when a KaitenWaku flip starts carrying the object and
// the flip end sets it back to NORMAL.
#define BEHAVIOR_STATE_NORMAL 0
#define BEHAVIOR_STATE_UNUSED 1
#define BEHAVIOR_STATE_DEFEATED_FLIGHT 2
#define BEHAVIOR_STATE_SOUND_STARTED_FLIGHT 3
#define BEHAVIOR_STATE_FLIP_CARRIED 4
#define BEHAVIOR_STATE_BEING_CARRIED 5
#define BEHAVIOR_STATE_THROWN_IN_PLACE 6
#define BEHAVIOR_STATE_THROWN_REVERSE_KEEP_SPEED 7
#define BEHAVIOR_STATE_THROWN_REVERSE_HALF_SPEED 8
#define BEHAVIOR_STATE_SLIDE 9
// Bits of ReactiveObject::mThrowRequestBits.
#define REACTIVE_THROW_REQUEST_SLIDE_AFTER 2
// ReactiveObject.mThrowKind values, the indices of gThrowSpeedByKind; each picks the state a thrown object enters.
#define REACTIVE_OBJECT_THROW_KIND_IN_PLACE 0
#define REACTIVE_OBJECT_THROW_KIND_KEEP_SPEED 1
// gNudgeKindBits bits: NudgeUpLight and NudgeUpHeavy.
#define REACTIVE_OBJECT_NUDGE_KIND_LIGHT 1
#define REACTIVE_OBJECT_NUDGE_KIND_HEAVY 2
#define COLLIDER_PUSHED_SIDE_RIGHT_OF_CENTER 1
#define COLLIDER_PUSHED_SIDE_LEFT_OF_CENTER 2
#define COLLIDER_PUSHED_SIDE_UNDERSIDE_CONTACT 4
#define COLLIDER_PUSHED_SIDE_TOP_CONTACT 8

class ReactiveObject : public ColliderObject {
public:
    ReactiveObject();
    virtual ~ReactiveObject() {}
    virtual s32 AdvanceOnExecute();
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);
    virtual s32 TryPassDrawGate();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual BOOL AdvanceUnusedState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual BOOL AdvanceSoundStartedFlightState();
    virtual BOOL AdvanceFlipCarriedState();
    virtual BOOL AdvanceBeingCarriedState();
    virtual BOOL AdvanceThrownInPlaceState();
    virtual BOOL AdvanceThrownReverseKeepSpeedState();
    virtual BOOL AdvanceThrownReverseHalfSpeedState();
    virtual BOOL AdvanceSlideState();
    virtual void AdvanceVisualsAfterMove();
    virtual void StartBeingThrown();
    virtual void StopBeingThrown();
    virtual BOOL func_v34();
    virtual void StartBeingCarried();
    virtual void StopBeingCarried();
    virtual void StartSlideFromStriker(SlotPlayer *striker);
    virtual void StartSlide();
    virtual void StopSlide();
    virtual void UpdateScalePulse();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToMovingPlayer();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToSpinJumpContact();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ReactToBlueShellSlide();
    virtual void ReactToNetAttackContact();
    virtual void StartKnockedUpward();
    virtual void RequestEndOnEvent(SlotPlayer *other);
    virtual void BurstAndRequestEnd();
    virtual void NudgeUpLight();
    virtual void NudgeUpHeavy();
    virtual void ClearVelocityXYAndAcceleration();
    virtual BOOL TryClaimContactFromPlayer(Collider *ownCollider, Collider *otherCollider);
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    virtual void StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadValue);
    virtual void StartDefeatedFlightWithSound(s32 velocityX, s32 velocityY, s32 verticalAcceleration);
    virtual BOOL ClearContactHandler();
    virtual void FlipFacingAndRestoreContactHandler();
    virtual void StartPlayerStompJump(SlotPlayer *player, s32 extraJumpSpeed);

    BOOL IsObjectInRect(WorldObject *other, u32 rectId);
    s32 ResolveBlueShellSlideContact(Collider *collider, SlotPlayer *other);
    u8 ComputeStateDrawFlags(u32 rowOverride);
    void ClearIndexBit(u32 bitIndex);
    void SetIndexBit(u32 bitIndex);
    void WriteFlagAndFlagTimer(u8 flagIndex, s32 timerValue, BOOL isFlagSet, u8 flipsFlag, BOOL playsCountdownSound);
    void RefreshRectIdAt(Vector *position);
    Vector NormalizeUnlessZero(Vector &vector);
    s32 RefreshSideContactsByMove();
    s32 RefreshSurfaceVelocity();
    BOOL IsPushedIntoSurface();
    BOOL TryRequestGroundPoundDive(SlotPlayer *other);
    BOOL TryCreateEmittersAtEndPos(Vector *position);
    u32 RefreshTileContactsClearVelocityY();
    BOOL IsPlayerWithinXYDistance(s32 maxDistanceX, s32 maxDistanceY);
    BOOL IsPlayerWithinDistance(s32 maxDistance);
    BOOL AdvanceRotationToLimit(const s16 *limits, const s16 *steps);
    void RefreshDrawScale();
    void RequestEndAndAdjustEntry(u8 isDefeated);
    void DecayVelocityOnGround(s32 minimumVelocity, s32 horizontalFactor, s32 verticalFactor);

    void AddStompChainScoreAtOffset(s32 scoreIndex, s32 offsetX, s32 offsetY, s32 slot);
    void AddScoreAtOffsetUnlessTwoSlots(s32 scoreIndex, s32 offsetX, s32 offsetY, s32 slot);
    void AddScoreAtOffset(s32 scoreIndex, s32 offsetX, s32 offsetY, s32 slot);
    u8 IsLeftOfOther(WorldObject *other);
    BOOL TryRequestGiantContact(WorldObject *other);
    BOOL TryRequestPlayerAttack(WorldObject *other);
    BOOL TryRequestBlueShellSlide(WorldObject *other);
    BOOL TryRequestMovingPlayer(SlotPlayer *other);
    BOOL TryRequestSpinJumpContact(WorldObject *other);
    BOOL TryRequestNetAttackContact(SlotPlayer *other);
    BOOL RefreshFallSlowdown(Vector *position, s32 normalAcceleration);
    void RefreshFallSlowdownOrEnd(Vector *position, s32 normalAcceleration);
    void RefreshFallSlowdownAndAddRipple(s32 normalAcceleration);
    void AdvancePositionByAngle();
    void RequestStomp(ColliderObject *other);
    BOOL TryRecordContactFromPlayer(SlotPlayer *other);
    void CreateCoinAtCenter();
    u32 TryFollowCarrier(s32 depth, s32 vertical, s32 horizontal);
    BOOL RequestEndIfOutOfBounds(u32 checkFlags);
    BOOL RefreshSideContactAndIsCenterSolid();
    BOOL TryStartBeingCarriedBy(SlotPlayer *player);
    void EnterNormalStateAndFlipDepthFacing();
    void EnterState4AndClearContactHandler();
    u8 IsRightOfOther(WorldObject *other);
    void AddTransientAtOffsetToPool(s32 offsetX, s32 offsetY, u32 transientIndex);
    Process *CreateContentObjectWithSound(Vector *position, u32 contentIndex, u32 slot, u32 startValues,
                                          u8 valueAtBit31);
    Process *CreateContentObjectBySlotSide(Vector *position, u32 contentIndex, u32 slot, u32 startValues, u8 flagValue,
                                           u8 hasFixedDepth);
    SlotPlayer *FindNearestSlotObject(void *horizontalOut, void *verticalOut);
    BOOL IsAnySlotObjectInSameRect();
    void PlaceAtCarrier(s32 depth, s32 vertical, s32 horizontal);
    u32 ResolvePlayerContactRecordOverlap(s32 usesDirectionFlag, u32 skipBits, s32 slot);
    BOOL IsWithinStompReach(Collider *collider, SlotPlayer *player, s32 allowRising);
    void ResolvePlayerStomp(SlotPlayer *player, s32 extraJumpSpeed, u8 skipChainAndScore);
    s32 ResolveStompContact(Collider *collider, s32 jumpSpeed, s32 allowRising, u8 skipChainAndScore);

    /* 2c4 */ u8 mUnk_2c4;
    /* 2c5 */ u8 pad_2c5;
    /* 2c6 */ u16 mFlags;
    /* 2c8 */ u16 mUnk_2c8;
    /* 2ca */ u16 mUnk_2ca;
    /* 2cc */ u8 mFirstTimer;
    /* 2cd */ u8 mSecondTimer;
    /* 2ce */ u8 pad_2ce[2];
    /* 2d0 */ s32 mUnk_2d0;
    /* 2d4 */ PlayerContactRecord mPlayerContactRecords[2];
    /* 2ec */ SecondContactRecord mSecondContactRecords[2];
    /* 30c */ Vector mUnk_30c;
    /* 31c */ Vector mSurfaceVelocity;
    /* 32c */ s32 mUnk_32c;
    /* 330 */ s32 mThrowVelocityY;
    /* 334 */ u64 mFlagMask;
    union {
        /* 33c */ u16 mFlagHandles;
        struct {
            /* 33c */ u8 mFirstFlagHandle;
            /* 33d */ u8 mSecondFlagHandle;
        };
    };
    /* 33e */ u8 pad_33e[2];
    /* 340 */ s32 mBehaviorState;
    /* 344 */ u8 pad_344[4];
    /* 348 */ s32 mUnk_348;
    /* 34c */ s32 mStompSoundId;
    /* 350 */ s32 mRippleAmplitudeIndex;
    /* 354 */ u32 mThrowRequestBits;
    /* 358 */ s32 mUnk_358;
    /* 35c */ Vector mDrawScale;
    /* 36c */ PlaneVector mEndBoundsSize;
    /* 378 */ PlaneVector mViewBoundsSize;
    /* 384 */ PlaneVector mBoundsOffset;
    /* 390 */ PlaneVector mOwnContactPoint;
    /* 39c */ PlaneVector mOtherContactPoint;
    /* 3a8 */ s32 mScalePulse;
    /* 3ac */ u8 pad_3ac[0x3b4 - 0x3ac];
    /* 3b4 */ u32 mPendingReactions;
    /* 3b8 */ s32 mSlideTravel;
    /* 3bc */ u16 mScalePulseRemaining;
    /* 3be */ u16 mFallSlowed;
    /* 3c0 */ u16 mThrowKind;
    /* 3c2 */ u16 mSlidesAfterThrow;
    /* 3c4 */ u8 pad_3c4[2];
    /* 3c6 */ u16 mSlotContactBlockRemaining[3];
    /* 3cc */ u16 *mEntryTimerPointer;
    /* 3d0 */ u8 mHasFallSlowdownEnded;
    /* 3d1 */ u8 mWasFallSlowedAtDefeat;
    /* 3d2 */ u8 mReflectTimer;
    /* 3d3 */ u8 mBumpKind;
    /* 3d4 */ u8 mHazardTimer;
    /* 3d5 */ u8 pad_3d5[3];
    /* 3d8 */ u8 *mEntryFlagsPointer;
    /* 3dc */ u8 mThrowFacing;
    /* 3dd */ u8 mChainCount;
    /* 3de */ u8 mScoreKind;
    /* 3df */ u8 mUnk_3df;
    /* 3e0 */ u8 mUnk_3e0;
    /* 3e1 */ u8 mUnk_3e1;
    /* 3e2 */ u8 mHazardSide;
    /* 3e3 */ u8 mUnk_3e3;
    /* 3e4 */ u8 mDefeated;
    /* 3e5 */ u8 pad_3e5;
    /* 3e6 */ u8 mIsExecuteHoldSkipped;
    /* 3e7 */ s8 mUnk_3e7;
    /* 3e8 */ u8 mSpinByFacing;
    /* 3e9 */ u8 mAlwaysInView;
    /* 3ea */ u8 mUnk_3ea;
    /* 3eb */ u8 mUnk_3eb;
    /* 3ec */ u8 mStompReachIndex;
    /* 3ed */ u8 mUnk_3ed;
    /* 3ee */ u8 mContactSide;
    /* 3ef */ u8 mIsExecuteHoldLatched;
    /* 3f0 */ u8 mDepthIndex;
    /* 3f1 */ u8 mIsLimitedSlide;
    /* 3f2 */ s8 mCurrentFuncStep;
    /* 3f3 */ u8 mUnk_3f3;
};

class SlotPlayer;

u16 GetProcessKindByKindIndex(u32 index);
u16 *GetObjectKindRecord(u32 index);
s32 GetTileValueAtFixedPos(s32 posX, s32 posY);
s32 GetBlueShellSlideKind(SlotPlayer *collider);
BOOL TryUnlinkObject(SlotPlayer *slotPlayer, ColliderObject *reactiveObject);
void CreateEmitters121And122At(Vector &position);
void CreateEmitters161And162At(Vector &position);

extern s32 gCurrentSlot;


void AddSurfaceRipple(s32 ripplePosition, s32 amplitudeIndex);

void ClearCoinPositions(void);
void ClearCoinPositionsWrapper(void);

class Process;

struct TileStrikeEntry {
    /* 00 */ s32 mObjectId;
    /* 04 */ s32 mPosX;
    /* 08 */ s32 mPosY;
    /* 0c */ u16 mCallCount;
    /* 0e */ u8 pad_0e[2];
};

class TileMapView;
BOOL AddTransientForSlotToPool(s8 kind, Vector *pos, s8 slotIndex);

void CreateTimedBumpAndAddScore(s32 posX, s32 posY, u8 valueAtBit4, u32 unreadValue, u8 bumpKind, s8 slotIndex,
                                u16 breakVariant);
void AddBreakTransientAndScore(s32 posX, s32 posY, u32 initValueLowBits, s32 unusedValue, u8 unusedBumpKind,
                               s8 slotIndex, u16 breakVariant);
u32 AddStrikeAtTile(s32 strikeX, s32 strikeY);
BOOL ResolveTileStrike(u32 posX, s32 posY, u32 tileCode, s32 tableKind, u8 valueAtBit18, u8 skipsEarlyBreak, s8 slot,
                       u8 valueAtBit24);
BOOL WriteTileAndBreakBlock(u32 posX, s32 posY, u32 tileCode, s32 tableKind, u8 valueAtBit4, s8 slotIndex, u8 bumpKind);
void ClearTileCreateCoin(u32 posX, u32 posY, s32 slotIndex);
void CreateFallingBlockOrPlatform(u32 posX, s32 posY, s32 tileCode);
void CreateRandomViewTopObjectCreator(void);

extern TileMapView *gTileMapView;
extern TileStrikeEntry gTileStrikeEntries[];

struct EntryScanRange {
    /* 00 */ s32 mEdgeX;
    /* 04 */ s32 mEdgeY;
    /* 08 */ s32 mLeft;
    /* 0c */ s32 mRight;
    /* 10 */ s32 mTop;
    /* 14 */ s32 mBottom;
    /* 18 */ s32 mDirectionX;
    /* 1c */ s32 mDirectionY;
};

union CreationFlagHandles {
    u16 mFlagHandles;
    u8 mFlagHandleBytes[2];
};

void InitFogAndClearTables(void);
void ResetPrevViewAndCreateEntryObjects(s32 slot);
void DecrementEntryTimersAndClearFlags(void);
ReactiveObject *CreateObjectByKind(u32 kindIndex, u32 startValues, Vector *position);
ReactiveObject *CreateObjectFromEntry(ObjectEntry *entry, ObjectKindRow *kindRow, u8 *entryFlags, u16 *entryTimer,
                                      u8 containingRectId, s32 slot);
BOOL IsEntryInSlotView(ObjectEntry *entry, ObjectKindRow *kindRow, s32 slot);
void CreateEntriesAtEdge(EntryScanRange *scanRange, s32 slot, s32 isZoomUnchanged);
void CreateEntryObjectsForSlotView(s32 slot);
void AdvanceEntryObjects(void);
void CreateObjectForEachEntry(s32 slot);
void CreateEntryObjectsByRectId(s32 slot);
void CreateEntryObjectsFromRectTable(s32 slot);
void CreateEntryObjectsForSlot(s32 slot, BOOL useRectTable);

extern s32 gPrevZoom[2];
extern u8 gEntryFlagTable[];
extern u16 gEntryTimerTable[];
extern ScreenTransitionHolder gScreenTransitionHolder;


class SlotPlayer;
extern SlotPlayer *(*gNearestFinderTable[])(s32 goalColumn, s32 goalRow, void *outColumn, void *outRow);
extern u8 (*gLessFuncTable[])(s32 leftValue, s32 rightValue);
extern u8 (*gLessFunc)(s32 leftValue, s32 rightValue);
extern SlotPlayer *(*gNearestFinder)(s32 goalColumn, s32 goalRow, void *outColumn, void *outRow);

void ResolveEnemyOrPlayerContact(Collider *ownCollider, Collider *otherCollider);
void ResolveCarriedContact(Collider *ownCollider, Collider *otherCollider);
void SetNearestFinder(u32 wrapLevel);
void CallWrapPositionFunc(void *position, void *rotation, s32 addPeriodBelowLimit);
void SetWrapPositionFuncWrapper(u32 wrapLevel);
void SetLessFunc(u32 wrapLevel);
void SetWrapLevel(u32 wrapLevel);
BOOL IsLessWrapped(s32 leftValue, s32 rightValue);
BOOL IsLess(s32 leftValue, s32 rightValue);

extern const s16 gStrikerSlideVelocityXByFacing[2];
extern const u16 gSecondContactBitBySlot[2];
extern const u8 gFlipDepthFilterByIndex[4];
extern const u16 gPlayerContactBitBySlot[2];
extern const s16 gSlideVelocityXHighByFacing[2];
extern const s16 gSlideVelocityXLowByFacing[2];
extern const s32 gStrikeCompareOffsetXByFacing[2];
extern const s8 gOffsetTransientIds[8];
extern const s32 gDefeatedFlightVelocityXByFacing[2];
extern const s32 gLimitedSlideEndVelocityXByFacing[2];
extern const s32 gFlipDepthPosZByIndex[2];
extern const s8 gStompChainTransientIds[12];
extern const s32 gThrowSpeedByKind[3];
extern const s8 gScoreTransientIdsUnlessTwoSlots[12];
extern const s8 gScoreTransientIds[12];
extern const TileBoundsRecord gTileContactTopBounds;
extern const u8 gStateDrawFlags[16];
extern const u16 gBreakVariantsKind2[8];
extern const s32 gScoreOffsetYByRequestedPower[6];
extern const u8 gInitFogTable[32];
extern const u16 gStrikeTileValuesKind1[16];
extern const u16 gBreakTileValuesKind2[16];
extern const s32 gStompChainScores[10];
extern const s32 gScoresAtPositionUnlessTwoSlots[10];
extern const s32 gStompReachLimits[2][5];
extern const s32 gScoresAtPosition[10];
extern const s32 gStrikeObjectCodesKind1[16];
extern const s32 gContentObjectCodes[16];
extern const u16 gStrikeTileValuesKind0[56];
extern const s32 gStrikeObjectCodesKind0[54];
extern const u16 gProcessKindsByKindIndex[326];
extern s16 gRotateYawPerCallHighByFacing[2];
extern u8 gDepthFilterByIndex[4];
extern s16 gRotateYawPerCallByFacing[2];
extern s8 gSignByDirection[4];
extern s16 gSideVelocityX[2];
extern s16 gFacingAngleY[2];
extern s32 gDepthPosZByIndex[2];
extern u16 gEntryKindsSkippingRectTest[14];
extern u16 gObjectKindWords[326];
extern u8 gIsKaitenWakuTriggered;
extern u8 gIsEntryObjectsSkipped;
extern u8 gNudgeKindBits;
extern u8 gSmallShotCount;
extern s8 gSharedSlotIndex;
extern u8 gPostStompTimer;
extern u8 gNextTargetOffsetIndex;
extern u8 gIsExecuteHoldActive;
extern u8 gBombMenboAndWYouganActiveCount;
extern u16 gUnreadClearedAtCourseInit;
extern CreationFlagHandles gCreationFlagHandles;
extern s32 gHorizontalLimit;
extern u32 gUnreadIndexFlags;
extern u32 gNudgeRectMask;
extern s32 gIsGroundPoundSoundSuppressed;
extern u8 *gLastEntryFlagsPointer;
extern u32 gGlobalReactionFlags;
extern s32 gPrevEntryViewLeft[2];
extern s32 gPrevEntryEdgeX[2];
extern u32 gKnockUpRectMasks[2];
extern u64 gCreationFlagMask;
extern s32 gPrevEntryEdgeY[2];
extern s32 gPrevEntryViewTop[2];
extern u8 gRedCoinCounts[8];
extern u16 gUnreadClearedTableAtCourseInit[24];
