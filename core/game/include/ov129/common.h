#pragma once
#include "types.h"
#include "ov127/mic_sampling.h"
#include "ov127/scene.h"
#include "ov127/dealer.h"
#include "main/byte_exchange.h"
#include "main/emitter_managers.h"

struct OamSourceEntry;
extern s32 gFallOutsRemainingBySide[2];
extern OamSourceEntry *gLocalMarkerEntries[];
extern OamSourceEntry *gRankEntries[];
extern const Vec3 gObjectDrawScale;

typedef struct EntryListPair {
    /* 00 */ OamSourceEntry *mFirstEntries;
    /* 04 */ OamSourceEntry *mSecondEntries;
} EntryListPair;

extern EntryListPair gEntryListPair;

typedef struct EntryListTriple {
    /* 00 */ OamSourceEntry *mFirstEntries;
    /* 04 */ OamSourceEntry *mSecondEntries;
    /* 08 */ OamSourceEntry *mThirdEntries;
} EntryListTriple;

extern EntryListTriple gEntryListTriple;

class LiveScene;

class LivePool;

#include "ov129/rank_rows.h"

extern AnimationFile gCharacterJumpAnmFile;
extern ModelFile gModelFileForFirstPlayer;
extern AnimationFile gCharacterRollJumpAnmFile;
extern AnimationFile gCharacterWjmpAnmFile;
extern AnimationFile gCharacter2jmp1AnmFile;
extern AnimationFile gCharacterSdownAnmFile;
extern ModelFile gModelFileForOtherPlayers;
extern AnimationFile gCharacterStruggleAnmFile;
extern AnimationFile gCharacterFirejmpAnmFile;

class MultiSceneStateMachine;

typedef void (MultiSceneStateMachine::*MultiSceneStateMachineFn)();

class MultiSceneStateMachine {
public:
    MultiSceneStateMachine();
    void DrawByDrawFunc();
    void AdvanceTimerAndHandlerFunc();
    void StartState(s32 state);
    void DrawAlternatingEntryIfSyncBitNotSet();
    BOOL TryLatchSceneAllowsFinish();
    void AdvanceFinishAfterTimerClearByte();
    void AdvanceStoreBytesThenFinish();
    void AdvanceTimerToFinishAndClearByte();
    void AdvanceMaskKindThenSoundByOwnByte();
    void AdvanceTimerToStoreBytes();
    void AdvanceMaskSoundByOwnByteThenKind();
    void AdvanceMaskSoundAndKindsByOwnByte();
    void AdvanceMaskSoundAndKindsByOwnByte2();
    void EnterSetAllBitsByteThenMaskKinds2();
    void EnterSetStateByteThenMaskSoundKind();
    void EnterSetStateByteThenMaskKinds2();
    void EnterSetStateByteThenMaskKinds();
    void EnterKindWithSoundThenStoreBytes();
    void EnterSetAllBitsByteThenMaskKinds();
    void EnterSetFlagByteThenMaskKinds();
    void AdvanceStartTimerOnAllFlags();
    void EnterSetStateByteWithSoundAndKind();
    void EnterSetFlagByteWithSoundAndKind();
    void AdvanceFadeOutThenFinish();
    void EnterTimerThenFadeOut();
    void AdvanceFinishAfterTimer();
    void EnterKindThenFinishAfterTimer();
    void EnterSetAllBitsByteThenMaskKind();
    void EnterSetFlagByteThenMaskKind();
    void AdvanceFadeInThenFinish();
    void EnterFadeInThenFinish();
    void ClearReservedByte();
    void SetReservedByte(s8 value);
    BOOL DoAllPlayersHaveFlag();
    void ClearSyncBit();
    s32 SetSyncBitAndDoAllPlayersHaveIt();
    s32 DoAllPlayersHaveSyncBit();

    /* 00 */ MultiSceneStateMachineFn mEnterFunc;
    /* 08 */ MultiSceneStateMachineFn mHandlerFunc;
    /* 10 */ MultiSceneStateMachineFn mDrawFunc;
    /* 18 */ ReservedByte mReservedByte;
    /* 20 */ s32 mState;
    /* 24 */ s32 mTimer;
    /* 28 */ s32 mStopped;
    /* 2c */ s32 mIsSyncBitSet;
    /* 30 */ s32 mSceneAllowsFinishLatch;
};

class LiveScene : public Scene {
public:
    LiveScene();
    virtual ~LiveScene();
    virtual BOOL TryPassCreateGate();
    void DrawAlternatingEntry(s32 drawX, s32 drawY);
    virtual void ProcessCreateResult(s32 result);
    virtual void ProcessDeleteResult(s32 result);
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);
    virtual s32 TryPassDrawGate();
    virtual s32 UpdateBeforeGeometryFlush();
    virtual BOOL TryContinueFrameStart();
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();
    virtual void StartNextSceneRequest();
    virtual s32 GetScreenMode();
    virtual s32 GetOpenCount();
    virtual void func_v29();
    virtual void SetupBanksAndLoadObjFiles();
    virtual void func_v31();
    void LoadSubBg3();
    void LoadMainBg3();

    /* 80 */ MultiSceneStateMachine mStateMachine;
    /* b4 */ s32 mUnk_b4;
    /* b8 */ s32 mUnk_b8;
    /* bc */ u8 mFirstPlayer;
    /* bd */ u8 pad_bd[0x3];
};

class MultiSingleCameraScene : public LiveScene {
public:
    virtual ~MultiSingleCameraScene() {}
    virtual void ProcessCreateResult(s32 createResult);
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual BOOL TryPassExecuteGate();
    virtual s32 TryPassDrawGate();
    virtual s32 GetScreenMode();
    virtual void SetupBanksAndLoadObjFiles();

    /* c0 */ Camera mCamera;
    /* 188 */ EmitterManagerHolder mEmitterManagers;
};

class MultiCameraScene : public LiveScene {
public:
    MultiCameraScene();
    virtual ~MultiCameraScene();
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 result);
    virtual void ProcessDeleteResult(s32 result);
    virtual BOOL TryPassExecuteGate();
    virtual s32 TryPassDrawGate();
    virtual void ProcessDrawResult(s32 result);
    virtual BOOL TryContinueVBlankWrite();
    virtual s32 UpdateOnVBlank();
    virtual s32 GetScreenMode();
    virtual void SetupBanksAndLoadObjFiles();
    void ClearMainOamOnly();

    /* c0 */ u8 pad_c0[0x8];
    /* c8 */ Camera mCameras[8];
    /* 708 */ EmitterManagerHolder mEmitterManagers;
    /* efc */ s32 mUnk_efc;
    /* f00 */ s32 mIsSubDispBitCleared;
};

class MultiCharacter;

typedef struct MultiMarker {
    /* 00 */ u16 mPosX;
    /* 02 */ u16 mPosY;
    /* 04 */ u16 mBlinkFrames;
    /* 06 */ u8 pad_06[0x2];
    /* 08 */ u8 mIsActive;
    /* 09 */ u8 mIsShown;
    /* 0a */ u8 mToggleCount;
    /* 0b */ u8 pad_0b[0x1];
} MultiMarker;

typedef struct MultiObstacle {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ u8 pad_0c[0x4];
    /* 10 */ s32 mOrbitCenterX;
    /* 14 */ s32 mOrbitCenterY;
    /* 18 */ u16 mImageShownFrames;
    /* 1a */ u16 mTimer;
    /* 1c */ u8 pad_1c[0x2];
    /* 1e */ u16 mDirectionFrames;
    /* 20 */ u16 mOrbitAngle;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ u8 mIsActive;
    /* 25 */ u8 mIsShown;
    /* 26 */ u8 mImageIndex;
    /* 27 */ u8 mDirection;
    /* 28 */ u8 pad_28[0x1];
    /* 29 */ u8 mVariant;
    /* 2a */ u8 mState;
    /* 2b */ u8 pad_2b[0x1];
} MultiObstacle;

typedef struct MultiDecor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 pad_08[0x8];
    /* 10 */ u16 mAngle;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mIsAngleDecreasing;
    /* 17 */ u8 pad_17[0x1];
} MultiDecor;

typedef struct MultiPlayer {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ s32 mHurtY;
    /* 10 */ s32 mFollowerPosX[3];
    /* 1c */ s32 mFollowerPosY[3];
    /* 28 */ s32 mFollowerOffsetX[3];
    /* 34 */ s32 mFollowerOffsetY[3];
    /* 40 */ s32 mFollowerTargetOffsetX[3];
    /* 4c */ s32 mFollowerTargetOffsetY[3];
    /* 58 */ s32 mFollowerOffsetSpeedPerCall[3];
    /* 64 */ s32 mFollowerMicVelocityY[3];
    /* 70 */ s32 mFollowerAmplitudeX[3];
    /* 7c */ s32 mFollowerAmplitudeY[3];
    /* 88 */ s32 mPlayingSoundId;
    /* 8c */ u16 mImageShownFrames;
    /* 8e */ u16 mInvulnerableTimer;
    /* 90 */ u16 mCrashEndTimer;
    /* 92 */ u16 mFollowerBurstShownFrames[3];
    /* 98 */ u16 mFollowerMicHoldTimer[3];
    /* 9e */ u16 mFramesRemainingAtTop;
    /* a0 */ u8 mFollowerIsLive[3];
    /* a3 */ u8 mFollowerIsShown[3];
    /* a6 */ u8 mFollowerBurstImageIndex[3];
    /* a9 */ u8 mFollowerStep[3];
    /* ac */ u8 mIsFollowerAmplitudeXFlipped[3];
    /* af */ u8 mIsFollowerAmplitudeYFlipped[3];
    /* b2 */ u8 mFollowerState[3];
    /* b5 */ u8 mFollowerMicLevel[3];
    /* b8 */ u8 mState;
    /* b9 */ u8 mIsActive;
    /* ba */ u8 mIsShown;
    /* bb */ u8 mImageSequence;
    /* bc */ u8 mImageIndex;
    /* bd */ u8 mMicLiftLevel;
    /* be */ u8 mMicStartStep;
    /* bf */ u8 pad_bf[0x1];
} MultiPlayer;

typedef struct MultiLayerScroll {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mScrollY;
    /* 08 */ s32 mTileRowsScrollY;
} MultiLayerScroll;

class RankRows;

typedef void (RankRows::*RankRowsFn)();

class RankRows {
public:
    void AdvanceBlinkLocalRow();
    void AdvanceRevealFourth();
    void AdvanceRevealThird();
    void AdvanceRevealSecond();
    void AdvanceRevealFirst();
    void AdvanceRankAndPlaceRows();
    void SetRowRank(s32 rank, s32 playerIndex);
    void SetRowGlyphBase(s32 glyphBase, s32 playerIndex);
    void SetRowAlignment(s32 alignment, s32 playerIndex);
    void SetRowValue(s32 playerIndex, s32 value);
    void StartRanking();
    void EnableTimeMode();
    void DrawRows();
    void AdvanceHandlerFunc();
    void ClearRowsAndHandler();
    void ResetAll();

    /* 00 */ RankRowsFn mHandlerFunc;
    /* 08 */ RankRow mRows[4];
    /* 88 */ u16 mTimer;
    /* 8a */ u16 mBlinkFrames;
    /* 8c */ u8 pad_8c[0x1];
    /* 8d */ u8 mIsTimeMode;
    /* 8e */ u8 mRevealedCount;
    /* 8f */ u8 mIsRevealDone;
    /* 90 */ u8 mIsAllTied;
    /* 91 */ u8 mIsRankSet;
};

#define MULTI_CLIMB_STATE_START_COUNTDOWN 0

#define MULTI_CLIMB_STATE_COUNTDOWN_THEN_RUN 1

#define MULTI_CLIMB_STATE_END_OR_ADVANCE_RUN 2

#define MULTI_CLIMB_STATE_SHOW_RANK_MESSAGE 3

#define MULTI_PLAYER_STATE_MIC_FLY_UNTIL_TOP 1

#define MULTI_PLAYER_STATE_RISE_STAND_AT_TOP 2

#define MULTI_PLAYER_STATE_HURT_IMAGES_THEN_FLY 3

#define MULTI_PLAYER_STATE_FALL_UNTIL_GROUND 4

#define MULTI_PLAYER_STATE_CRASH_THEN_END_IMAGES 5

#define MULTI_FOLLOWER_STATE_ADVANCE_OFFSETS 1

#define MULTI_FOLLOWER_STATE_MIC_STATE_STEPS 2

// MultiPlayer.mFollowerStep in AdvanceMicStateSteps: raise the offset by the mic velocity until it passes the target.
#define MULTI_FOLLOWER_MIC_STEP_RAISE_FIRST 0

// MultiPlayer.mFollowerStep in AdvanceMicStateSteps: count the hold timer down, then lower the offset.
#define MULTI_FOLLOWER_MIC_STEP_HOLD_THEN_LOWER 1

// MultiPlayer.mFollowerStep in AdvanceMicStateSteps: raise the offset again until it passes the target.
#define MULTI_FOLLOWER_MIC_STEP_RAISE_SECOND 2

#define MULTI_OBSTACLE_STATE_TIMER_THEN_MOVE 0

#define MULTI_OBSTACLE_STATE_MOVE_TO_SIDE_EDGE 1

#define MULTI_OBSTACLE_STATE_ORBIT 3

class MultiClimbScene;

typedef void (MultiClimbScene::*MultiClimbSceneIndexFn)(s32);

typedef void (MultiClimbScene::*MultiClimbSceneVoidNoArgFn)();

typedef void (MultiClimbScene::*MultiClimbSceneVoidS32S32ArgFn)(s32, s32);

class MultiClimbScene : public LiveScene {
public:
    void AdvanceMicPrompt();
    void StartMicPrompt();
    void ClearMicPrompt();
    void DrawDecors();
    void AdvanceDecorAngles();
    void SetupDecors();
    void ClearDecors();
    void DrawTimeLimit();
    void AdvanceTimeLimit();
    void StartTimeLimit();
    void ClearTimeLimit();
    void AdvanceRankTimerThenSetDoneByte();
    void StartRankTimer(u8 rank);
    void ClearRankTimer();
    void AdvanceObstacleImageIndex(s32 obstacleIndex);
    void AdvanceOrbit(s32 obstacleIndex);
    void AdvanceTimerFlippingDirection(s32 obstacleIndex);
    void AdvanceMoveToSideEdge(s32 obstacleIndex);
    void AdvanceTimerThenEnterMoveState(s32 obstacleIndex);
    void DrawObstacles();
    void AdvanceObstacles();
    void SetupRandomObstacles();
    void ClearObstacles();
    void DrawMarkers();
    void AdvanceMarkersThenClearOnMicInput();
    void StartLocalMarker();
    void ClearMarkers();
    void DrawCountdown();
    void AdvanceCountdown();
    void StartCountdown();
    void ClearCountdown();
    void AdvanceMicStateSteps(s32 playerIndex, s32 followerIndex);
    void EnterMicStateOrAdvanceOffsets(s32 playerIndex, s32 followerIndex);
    void EnterFollowStateAtPlayer(s32 playerIndex, s32 followerIndex);
    void StartFallAndBurstLiveFollowers(s32 playerIndex);
    void AdvanceFollowerBurst(s32 playerIndex, s32 followerIndex);
    void AdvanceFollowers(s32 playerIndex);
    void SetupFollowersAndFlyImageSequence();
    static MultiClimbSceneVoidS32S32ArgFn EnterFollowStateAtPlayerFunc();
    s32 ComputeFollowerTargetOffsetY(s32 playerIndex, s32 followerIndex);
    s32 ComputeFollowerTargetOffsetX(s32 playerIndex, s32 followerIndex);
    void StartFallIfOneFollowerLive(s32 playerIndex);
    void AdvanceObstacleProximitySound(s32 playerIndex);
    void AdvanceInvulnerableOrStartHurt(s32 playerIndex);
    void AdvancePlayerImageIndex(s32 playerIndex);
    void AdvanceMoveWithMicLift(s32 playerIndex);
    void AdvanceTimerThenSetCrashEndImages(s32 playerIndex);
    void AdvanceFallUntilGround(s32 playerIndex);
    void EnterFlyStateWhenHurtImagesEnd(s32 playerIndex);
    void AdvanceRiseThenStandAtTop(s32 playerIndex);
    void AdvanceMicFlyUntilTop(s32 playerIndex);
    void EnterFlyStateAfterCountdown(s32 playerIndex);
    void DrawPlayersAndFollowers();
    void AdvancePlayers();
    void SetupPlayersOnGround();
    void ClearPlayers();
    void AdvanceScrollToPlayer();
    void WriteTileRowsForLayer(s32 layerIndex);
    void ResetScroll();
    BOOL TryAssignRanksAndStartRankTimer();
    void AdvanceCounterThenShowRankMessage();
    void EnterEndStateOrAdvanceRun();
    void AdvanceCountdownThenStartRun();
    void StartCountdownAndLocalMarker();
    void ResetAll();
    MultiClimbScene();
    virtual ~MultiClimbScene();
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);

    /* c0 */ MultiPlayer mPlayers[4];
    union {
        /* 3c0 */ MultiLayerScroll mLayerScrolls[3];
        struct {
            /* 3c0 */ u8 pad_3c0[0x1c];
            /* 3dc */ s32 mScrollY;
        };
    };
    /* 3e4 */ u16 mCountdownSecondsRemaining;
    /* 3e6 */ u16 mCountdownSecondFrames;
    /* 3e8 */ u8 mIsCountdownActive;
    /* 3e9 */ u8 mIsCountdownShown;
    /* 3ea */ u8 pad_3ea[0x2];
    /* 3ec */ MultiMarker mMarkers[4];
    /* 41c */ MultiObstacle mObstacles[24];
    /* 83c */ u16 mUnk_83c;
    /* 83e */ u16 mUnk_83e;
    /* 840 */ u16 mRankTimer;
    /* 842 */ u8 pad_842[0x2];
    /* 844 */ u8 mIsRankTimerActive;
    /* 845 */ u8 mUnk_845;
    /* 846 */ u8 mRankAtTimerStart;
    /* 847 */ u8 pad_847[0x1];
    /* 848 */ s32 mTimeDisplayPosX;
    /* 84c */ s32 mTimeDisplayPosY;
    /* 850 */ s32 mUnk_850;
    /* 854 */ u16 mTimeLimitSecondsRemaining;
    /* 856 */ u16 mTimeLimitSecondFrames;
    /* 858 */ u8 mIsTimeLimitActive;
    /* 859 */ u8 mIsTimeLimitShown;
    /* 85a */ u8 pad_85a[0x2];
    /* 85c */ MultiDecor mDecors[3];
    /* 8a4 */ u16 mNoInputFrames;
    /* 8a6 */ u16 mBlinkFrames;
    /* 8a8 */ u8 mIsPromptActive;
    /* 8a9 */ u8 mIsPromptBlinking;
    /* 8aa */ u8 mBlinkToggle;
    /* 8ab */ u8 mPromptImageIndex;
    /* 8ac */ u8 mIsMicInputSeen;
    /* 8ad */ u8 pad_8ad[0x3];
    /* 8b0 */ ReservedByte mMicLevelByte;
    /* 8b8 */ ReservedByte mTopReachedByte;
    /* 8c0 */ ReservedByte mRankTimerDoneByte;
    /* 8c8 */ RankRows mRankRows;
    /* 95c */ MicSetup mMicSetup;
    /* 978 */ s32 mState;
    /* 97c */ u16 mCounter;
    /* 97e */ u16 mFramesToTopByPlayer[4];
    /* 986 */ u8 mRankByPlayer[4];
    /* 98a */ u8 pad_98a[0x2];
    /* 98c */ void *mMicRingBuffer;
    /* 990 */ void *mMicCopyBuffer;
    /* 994 */ u8 mNextRank;
    /* 995 */ u8 mIsAllTied;
    /* 996 */ u8 pad_996[0x1];
    /* 997 */ u8 mIsPrevRowOrbit;
};

typedef struct MultiCycleActor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u8 pad_0a[0x2];
    /* 0c */ u8 mIsActive;
    /* 0d */ u8 mIsShown;
    /* 0e */ u8 mImageIndex;
    /* 0f */ u8 mPlayerSide;
} MultiCycleActor;

typedef struct ZoneTileBlock {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u8 pad_0a[0x2];
    /* 0c */ u8 mState;
    /* 0d */ u8 mFrameIndex;
    /* 0e */ u8 pad_0e[0x2];
} ZoneTileBlock;

#define MULTI_ZONE_PIECE_STATE_TIMER_THEN_SHOW 0

#define MULTI_ZONE_PIECE_STATE_MOVING 1

#define MULTI_ZONE_PIECE_STATE_DRAGGING 2

#define MULTI_ZONE_PIECE_STATE_TIMER_THEN_REMOVE 3

#define MULTI_ZONE_PIECE_STATE_HOLD_ON_REMOVAL 4

#define MULTI_ZONE_PIECE_STATE_MOVE_IN_ZONE 5

#define MULTI_ZONE_PIECE_STATE_BY_STEP 6

#define MULTI_ZONE_PIECE_STEP_SET_RISE_SPEED 0

#define MULTI_ZONE_ENTRANCE_STATE_CLEAR_COUNTER 0

#define MULTI_ZONE_ENTRANCE_STATE_FRAME_UP 1

#define MULTI_ZONE_BLOCK_STATE_NOP 0

#define MULTI_ZONE_BLOCK_STATE_ADVANCE_IMAGE 1

#define MULTI_ZONE_ENTRANCE_STATE_FRAME_UP_HELD 2

#define MULTI_ZONE_PIECE_IMAGE_GROUP_ZONE 0

#define MULTI_ZONE_PIECE_IMAGE_GROUP_MOVING 1

#define MULTI_ZONE_PIECE_IMAGE_GROUP_EXPIRING 2

#define MULTI_ZONE_PIECE_IMAGE_GROUP_REMOVAL 3

typedef struct MultiZonePiece {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mGrabOffsetX;
    /* 0c */ s32 mGrabOffsetY;
    /* 10 */ s32 mSpeed;
    /* 14 */ u8 pad_14[0x4];
    /* 18 */ s32 mTargetPosY;
    /* 1c */ s32 mLastPosX;
    /* 20 */ s32 mLastPosY;
    /* 24 */ s32 mPlayingSoundId;
    /* 28 */ u8 pad_28[0x4];
    /* 2c */ u16 mAngle;
    /* 2e */ u16 mImageShownFrames;
    /* 30 */ u16 mTimer;
    /* 32 */ u16 mLifeTimer;
    /* 34 */ u8 mImageGroup;
    /* 35 */ u8 mImageIndex;
    /* 36 */ u8 mSide;
    /* 37 */ u8 mState;
    /* 38 */ u8 mPresent;
    /* 39 */ u8 mIsVisible;
    /* 3a */ u8 pad_3a[0x1];
    /* 3b */ u8 mStep;
    /* 3c */ u8 pad_3c[0x3];
    /* 3f */ u8 mTouchIndex;
    /* 40 */ u8 mPlayerSide;
    /* 41 */ u8 pad_41[0x3];
} MultiZonePiece;

typedef struct MultiEntranceActor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u16 mImageShownFrames;
    /* 0a */ u16 mPlayerSide;
    /* 0c */ u8 mState;
    /* 0d */ u8 mPresent;
    /* 0e */ u8 mIsVisible;
    /* 0f */ u8 mImageIndex;
} MultiEntranceActor;

class MultiPieceZoneScene;

typedef void (MultiPieceZoneScene::*MultiPieceZoneSceneIndexFn)(s32);

typedef void (MultiPieceZoneScene::*MultiPieceZoneSceneVoidNoArgFn)();

class MultiPieceZoneScene : public LiveScene {
public:
    MultiPieceZoneScene() {}
    virtual ~MultiPieceZoneScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void WriteZoneTileBlock(s32 slotIndex);
    void StopZoneTileBlockAndWrite(s32 slotIndex);
    void AdvanceZoneTileBlockImage(s32 slotIndex);
    void NopZoneTileBlockStateHandler(s32 slotIndex);
    void StartLaunchOfZoneHalf(s32 slotIndex);
    void AdvanceZoneTileBlocks();
    void SetupZoneTileBlocks();
    void DrawCycleActors();
    void AdvanceCycleActors();
    void StartCycleActor(s32 recordIndex, u16 side);
    void ClearCycleActorStates();
    void StartEntranceActor(s32 isBottom, s32 side);
    void DrawEntranceActors();
    void AdvanceEntranceFrameDown(s32 recordIndex);
    void NopEntranceActorStateHandler(s32 recordIndex);
    void AdvanceEntranceFrameUp(s32 recordIndex);
    void ClearEntranceActorCounter(s32 recordIndex);
    void AdvanceEntranceActors();
    void SetupEntranceActors();
    void ClearEntranceActorFlags();
    void StopDragAndEnterZones(s32 pieceIndex);
    void StartRemovalOfPiecesOnSide(s32 pieceIndex);
    void StartEndingIfInOtherZone(s32 pieceIndex);
    void EnterOwnZoneIfInside(s32 pieceIndex);
    void StartDragIfPressed(s32 pieceIndex);
    void ReflectAtWallsAndCorners(s32 pieceIndex);
    void AdvancePieceImage(s32 pieceIndex);
    void AdvanceRestartPiece(s32 pieceIndex);
    void AdvanceFallToTargetY(s32 pieceIndex);
    void AdvanceRiseOffscreenThenRelocate(s32 pieceIndex);
    void SetRiseSpeedAndNextStep(s32 pieceIndex);
    void AdvanceByStep(s32 pieceIndex);
    void AdvanceMoveInZone(s32 pieceIndex);
    void NopStateHandler(s32 pieceIndex);
    void AdvanceTimerThenStartRemoval(s32 pieceIndex);
    void AdvanceDragUntilRelease(s32 pieceIndex);
    void AdvanceLifeTimerAndMove(s32 pieceIndex);
    void AdvanceTimerThenShow(s32 pieceIndex);
    void FinishIfEndingSidePiecesGone();
    void StartLaunchesByZoneCount();
    void DrawPieces();
    void AdvancePieces();
    void AddPieces();
    void ClearPieceStatus();
    void AdvancePiecesAndEntranceActors();
    void AdvanceMainState();
    void SetupEntranceActorsThenEnterState();
    void SetPlayerSides();
    void ResetAll();
    static MultiPieceZoneSceneIndexFn HandlerForGroup1(s32 use);
    static MultiPieceZoneSceneVoidNoArgFn HandlerForGroup2(s32 use);
    static MultiPieceZoneSceneIndexFn HandlerForGroup3(s32 use);
    static MultiPieceZoneSceneVoidNoArgFn AdvanceMainStateFunc();
    static MultiPieceZoneSceneIndexFn HandlerForGroup4(s32 use);
    static MultiPieceZoneSceneIndexFn AdvanceLifeTimerAndMoveFunc();

    /* c0 */ MultiZonePiece mPieces[84];
    /* 1710 */ MultiEntranceActor mEntranceActors[4];
    /* 1750 */ MultiCycleActor mCycleActors[4];
    /* 1790 */ ZoneTileBlock mZoneTileBlocks[8];
    /* 1810 */ s32 mState;
    /* 1814 */ s32 mAddedPieceCount;
    /* 1818 */ s32 mAddBlockTimers[2];
    /* 1820 */ u16 mAddTimer;
    /* 1822 */ u8 mIsTouchDragging[4];
    /* 1826 */ u8 mPlayerSides[4];
    /* 182a */ u8 mIsEnding;
    /* 182b */ u8 mEndingSide;
};

extern MultiPieceZoneSceneIndexFn gPieceStateFuncs[];
extern MultiPieceZoneSceneVoidNoArgFn gPieceGameStateFuncs[];
extern u8 *gSideZeroImageIndices[];
extern u8 *gSideOneImageIndices[];
extern OamSourceEntry *gPieceImageTable[];

BOOL SetLowMusicTargetBigStepFlagOn(void);

extern MultiPieceZoneSceneIndexFn gZoneTileBlockStateFuncs[];
extern MultiPieceZoneSceneIndexFn gEntranceActorStateFuncs[];
extern MultiPieceZoneSceneIndexFn gPieceStepFuncs[];
extern const s32 gZoneTileBlockColumns[];
extern const s32 gZoneTileBlockRows[];
extern const s32 gCycleActorPosY[];
extern const s32 gEntranceActorPosX[];
extern const s32 gEntranceActorPosY[];
extern u8 *gPieceImageFrameCountsByGroup[];
extern u8 gPieceImageCountByGroup[];

typedef struct PaddleBall {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mHeightOffsetY;
    /* 0c */ s32 mSpeed;
    /* 10 */ s32 mHeightVelocity;
    /* 14 */ s32 mHeightVelocityPerCall;
    /* 18 */ s32 mPlayingSoundId;
    /* 1c */ u8 pad_1c[0x4];
    /* 20 */ u16 mAngle;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ u16 mImageShownFrames;
    /* 26 */ u16 mTimer;
    /* 28 */ u8 pad_28[0x2];
    /* 2a */ u16 mSignedHeightVelocityTotal;
    /* 2c */ u8 mImageGroup;
    /* 2d */ u8 mImageIndex;
    /* 2e */ u8 mUsesSecondImageSet;
    /* 2f */ u8 mState;
    /* 30 */ u8 mPresent;
    /* 31 */ u8 mIsVisible;
    /* 32 */ u8 pad_32[0x1];
    /* 33 */ u8 mStep;
    /* 34 */ u8 mHasMissed;
    /* 35 */ u8 mIsAlternateImage;
    /* 36 */ u8 mUnk_36;
    /* 37 */ u8 mSide;
    /* 38 */ u8 mIsBeforeFirstReflect;
    /* 39 */ u8 mUnk_39;
    /* 3a */ u8 mUnk_3a;
    /* 3b */ u8 mAlternateImageToggleValue;
    /* 3c */ u8 mUnk_3c;
    /* 3d */ u8 mUnk_3d;
    /* 3e */ u8 pad_3e[0x2];
} PaddleBall;

typedef struct Paddle {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mLastPosX;
    /* 0c */ s32 mLastPosY;
    /* 10 */ s32 mLastMoveX;
    /* 14 */ s32 mLastMoveY;
    /* 18 */ s32 mGrabOffsetX;
    /* 1c */ s32 mGrabOffsetY;
    /* 20 */ s32 mScale;
    /* 24 */ u16 mTimer;
    /* 26 */ u8 pad_26[0x2];
    /* 28 */ u8 mPresent;
    /* 29 */ u8 mIsVisible;
    /* 2a */ u8 mState;
    /* 2b */ u8 mScaleState;
} Paddle;

typedef struct BallShadow {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mScale;
    /* 0c */ u8 mPresent;
    /* 0d */ u8 mIsVisible;
    /* 0e */ u8 pad_0e[0x2];
} BallShadow;

typedef struct TileCycle {
    /* 00 */ u16 mTimer;
    /* 02 */ u16 mImageShownFrames;
    /* 04 */ u16 mImageIndex;
    /* 06 */ u8 pad_06[0x2];
} TileCycle;

#define PADDLE_BALL_SCENE_STATE_ENTER_MAIN_STATE 0
#define PADDLE_BALL_SCENE_STATE_MAIN 1
#define PADDLE_BALL_SCENE_STATE_ENDED 2

#define PADDLE_BALL_STATE_MOVE_AND_LAND 1

#define PADDLE_BALL_STATE_HOLD 3

#define PADDLE_BALL_STATE_BY_STEP 4

#define PADDLE_BALL_STEP_MOVE_THEN_NEXT 0
#define PADDLE_BALL_STEP_REFLECTED_MOVE_AND_LAND 1

#define PADDLE_STATE_START_DRAG_IF_DOWN 0
#define PADDLE_STATE_DRAG_UNTIL_RELEASE 1

class PaddleBallScene;

typedef void (PaddleBallScene::*PaddleBallSceneVoidNoArgFn)();

typedef void (PaddleBallScene::*PaddleBallSceneIndexFn)(s32);

class PaddleBallScene : public LiveScene {
public:
    PaddleBallScene() {}
    virtual ~PaddleBallScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    void UploadTileCycleImage(s32 cycleIndex, s32 imageIndex);
    void AdvanceTileCycles();
    void ResetTileCycles();
    void AdvancePaletteCycle();
    void RemoveLife(s32 side);
    void DrawLives();
    void ResetLivesRemaining();
    void ClearLivesRemaining();
    void DrawShadows();
    void UpdateShadows();
    void StartShadow(s32 ballIndex);
    void ClearShadowFlags();
    void AdvancePaddleScale(s32 paddleIndex);
    void AdvanceDragUntilRelease(s32 paddleIndex);
    void AdvanceStartDragIfDown(s32 paddleIndex);
    void DrawPaddles();
    void AdvancePaddles();
    void ResetPaddles();
    void ClearPaddleStatus();
    void SortDrawOrder();
    void ResetDrawOrder();
    BOOL ReflectOrMissAtPaddles(s32 ballIndex);
    void DrawBall(s32 ballIndex);
    void AdvanceBallImage(s32 ballIndex);
    void ReverseHeightVelocity(s32 ballIndex);
    void AdvancePosAndHeight(s32 ballIndex);
    void AdvanceReflectedMoveAndLand(s32 ballIndex);
    void AdvanceMoveThenNextStep(s32 ballIndex);
    void AdvanceByStep(s32 ballIndex);
    void NopStateHandler(s32 ballIndex);
    void AdvanceTimerThenStartRemoval(s32 ballIndex);
    void AdvanceMoveAndLand(s32 ballIndex);
    void AdvanceShowThenMove(s32 ballIndex);
    void StartEndingIfOutOfLives();
    void DrawBalls();
    void AdvanceBalls();
    void AddBall();
    void ClearBallStatus();
    void AdvanceEndedState();
    void AdvanceMainState();
    void EnterMainState();
    void SetPlayerSides();
    void ResetAll();

    /* c0 */ PaddleBall mBalls[16];
    /* 4c0 */ Paddle mPaddles[2];
    /* 518 */ BallShadow mShadows[16];
    /* 618 */ s32 mLivesRemaining[2];
    /* 620 */ TileCycle mTileCycles[4];
    /* 640 */ s32 mDrawOrder[8];
    /* 660 */ s32 mDrawCount;
    /* 664 */ s32 mState;
    /* 668 */ u8 pad_668[0x4];
    /* 66c */ u16 mAddTimer;
    /* 66e */ u16 mEndTimer;
    /* 670 */ u16 mPaletteCycleTimer;
    /* 672 */ u8 mPlayerSides[4];
    /* 676 */ u8 mIsStopped;
    /* 677 */ u8 mLosingSide;
    /* 678 */ u8 mIsTie;
    /* 679 */ u8 mPaletteIndex;
    /* 67a */ u8 pad_67a[0x2];
};

extern PaddleBallSceneVoidNoArgFn gBallGameStateFuncs[];
extern const s32 gEdgePointPosX[];
extern const s32 gEdgePointPosY[];
extern const u16 gBallStartAngles[];
extern const u16 gTileCycleCharOffsets[];
extern const u16 *gTileCycleChars[];
extern const u16 *gTileCycleFrameCounts[];
extern const u8 gPaletteCycleOrder[];
extern const void *gPaletteTable[];
extern const u16 gPaletteCycleFrameCounts[];
extern OamSourceEntry *gBallImageTable[];
extern OamSourceEntry *gShadowEntry;
extern PaddleBallSceneIndexFn gBallStepFuncs[];
extern PaddleBallSceneIndexFn gPaddleStateFuncs[];
extern PaddleBallSceneIndexFn gBallStateFuncs[];
extern OamSourceEntry *gPaddleEntries[];
extern u8 *gSecondSetImageIndices[];
extern u8 *gFirstSetImageIndices[];
extern u8 *gBallImageFrameCountsByGroup[];
extern u8 gBallImageCountByGroup[];
extern MultiClimbSceneVoidNoArgFn gMultiClimbStateAdvanceFuncs[];
extern MultiClimbSceneIndexFn gMultiPlayerStateAdvanceFuncs[];
extern u8 *gMultiPlayerSequenceImages[];
extern const s32 gMultiStartXAndSpacingByCount[];
extern const u16 gMultiLayerMapOffsets[];
extern const u8 gZoneTileBlockSecondRowCounts[];
extern const u16 *gZoneTileBlockTiles[];
extern const u16 gZoneTileBlockFrameCounts[];

u16 CopyMicSamples(void);

void StopMicSampling(void);

BOOL IsMicSampleAnalysisActive(void);

void StopMicSampleAnalysis(void);
void WriteMicAmpGain(u32 gain);

u32 StartMicSampling(void);

void InitMicHardware(void);
void InitMicSampleAnalysisFromState(void);
void SetMicLimitLevel(u8 limitLevel);
void StartMicSampleAnalysis(void);

extern MultiClimbSceneIndexFn gMultiObstacleStateAdvanceFuncs[];
extern MultiClimbSceneVoidS32S32ArgFn gMultiFollowerStateAdvanceFuncs[];
extern const s32 *gMultiFollowerTargetYByCount[];
extern const s32 *gMultiFollowerTargetXByCount[];
extern u8 *gMultiPlayerSequenceFrameCounts[];
extern u8 gMultiPlayerSequenceImageCounts[];
extern const s32 gMultiDecorPosX[];
extern const s32 gMultiObstacleOrbitStartOffsetX[];
extern const s32 gMultiObstacleOrbitStartOffsetY[];
extern const u16 gMultiObstacleOrbitStartAngles[];
extern const u8 gMultiObstacleOrbitStartDirections[];

void SetButtonShownByKind(s32 kind, u8 shownValue);

class PlayerDice;

#define MULTI_DIE_STATE_HIDDEN_UNTIL_STARTED 0

#define MULTI_DIE_STATE_TIMER_THEN_MOVE_TO_HOME 1

#define MULTI_DIE_STATE_SETTLE_UNTIL_TAPPED 2

#define MULTI_DIE_STATE_RAISED_UNTIL_CONFIRMED 3

// Result of MultiDie.ComputeRepeatKindAndTopValues when no value is shown on two dice.
#define MULTI_DIE_REPEAT_KIND_NONE 0

// Result of MultiDie.ComputeRepeatKindAndTopValues when the most common value is shown on two dice and no second value
// is.
#define MULTI_DIE_REPEAT_KIND_ONE_PAIR 1

// Result of MultiDie.ComputeRepeatKindAndTopValues when two different values are each shown on two dice.
#define MULTI_DIE_REPEAT_KIND_TWO_PAIRS 2

// Result of MultiDie.ComputeRepeatKindAndTopValues when one value is shown on three dice and no second value is shown
// on two.
#define MULTI_DIE_REPEAT_KIND_THREE_EQUAL 3

// Result of MultiDie.ComputeRepeatKindAndTopValues when one value is shown on three dice and another on two.
#define MULTI_DIE_REPEAT_KIND_THREE_AND_PAIR 4

// Result of MultiDie.ComputeRepeatKindAndTopValues when one value is shown on four dice.
#define MULTI_DIE_REPEAT_KIND_FOUR_EQUAL 5

// Result of MultiDie.ComputeRepeatKindAndTopValues when one value is shown on all five dice.
#define MULTI_DIE_REPEAT_KIND_FIVE_EQUAL 6

#define MULTI_DIE_STATE_OFFSCREEN_AND_REPLACE 4

#define MULTI_DIE_STATE_RETURN_HOME_THEN_SETTLE 5

#define MULTI_DIE_STATE_REPLACED_OFFSCREEN 6

#define MULTI_DIE_STATE_MOVE_TO_TARGET_COLUMN 7

#define MULTI_DIE_STATE_AT_TARGET_COLUMN 8

#define MULTI_DIE_STATE_MOVE_TO_ROW_Y 9

#define MULTI_DIE_STATE_TIMER_THEN_MOVE_TARGET_X 10

class MultiDie {
public:
    MultiDie();
    ~MultiDie();
    virtual void DrawDieImage(PlaneVector groupPos);
    virtual void AdvanceState();
    virtual s32 GetOffscreenPosY();
    void StartMoveOffLeft();
    void StartMoveToColumn(s32 column);
    s32 CompareByRepeats(MultiDie *otherDice);
    void StartMoveAllToRowY();
    s32 SortByRepeatsAndSetTargets();
    s32 ComputeRepeatKindAndTopValues(s16 *topValues);
    BOOL DoesEveryDieShowFinalImage();
    s32 DoesEveryDieHaveState(s32 state);
    s32 CountWithState(s32 state);
    s32 GetFirstIndexByState(s32 state);
    void ResetKeepingHomePos();
    void InitWithHomePosAndOwner(PlaneVector *homePos, PlayerDice *owner);

    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mHomePos;
    /* 1c */ PlaneVector mSpeedPerCall;
    /* 28 */ PlaneVector mTargetPos;
    /* 34 */ s32 mImageIndexFixed;
    /* 38 */ PlayerDice *mOwner;
    /* 3c */ s32 mIsBlinking;
    /* 40 */ s16 mTimer;
    /* 42 */ u8 mValue;
    /* 43 */ u8 pad_43[0x2];
    /* 45 */ u8 mState;
    /* 46 */ u8 mIsRevealed;
    /* 47 */ u8 mIsRepeated;
};

class PlayerPieces;

class MultiPiece {
public:
    MultiPiece();
    ~MultiPiece();
    virtual void DrawIfShown();
    virtual void AdvanceStateAtSlot(s32 slotIndex);
    void LinkNextPiece(MultiPiece *nextPiece);
    void RemovePieceFromList();
    BOOL IsTouchedWhenReady();
    BOOL IsAdjacentWithSameKind(MultiPiece *otherPiece);
    void StartFlyToReserve(PlayerPieces *receivingPlayerPieces, s32 timer);
    void StartMoveToSlot(s32 slotIndex);
    void InitWithSlotIndex(s32 slotIndex);

    /* 04 */ MultiPiece *mPrevPiece;
    /* 08 */ MultiPiece *mNextPiece;
    /* 0c */ PlayerPieces *mPlayerPieces;
    /* 10 */ PlaneVector mPos;
    /* 1c */ PlaneVector mTargetPos;
    /* 28 */ PlaneVector mSpeedPerCall;
    /* 34 */ s32 mImageIndexFixed;
    /* 38 */ s16 mTimer;
    /* 3a */ s16 mSlotIndex;
    /* 3c */ u8 mKind;
    /* 3d */ u8 mState;
    /* 3e */ u8 mIsShown;
    /* 3f */ u8 mIsOpponent;
};

class Missile;

class Supply;

typedef void (Supply::*SupplyFn)();

struct ScreenPoint {
    void StartScoreToken(s16 playerIndex, s16 amount);
    void ConvertToWorldPos(Vector *worldPosPtr);
    /* 00 */ s16 mPosX;
    /* 02 */ s16 mPosY;
};

class MissileTarget {
public:
    virtual BOOL TryContactMissile(Missile *missilePtr) = 0;
    void AddToTargetList();

    /* 04 */ MissileTarget *mNext;
};

class Supply : public MissileTarget {
public:
    Supply();
    ~Supply();
    virtual BOOL TryContactMissile(Missile *missilePtr);
    void DrawSequences();
    void AdvanceHandlerFuncAndSequences();
    void Init(ScreenPoint *screenPointPtr);
    void AdvanceScaleDownThenEnterReady();
    void EnterScaleDownState();
    void AdvanceScaleUpThenEnterScaleDown();
    void EnterScaleUpState();
    void NopHandlerAfterBurst();
    void EnterBurstState();
    void AdvanceTouchNearThenEnterBurst();
    void EnterReadyState();
    void NopHandler();
    void EnterNopState();
    void SetPool(s32 supplyCount);

    /* 08 */ SupplyFn mHandlerFunc;
    /* 10 */ FrameSequence mSequence;
    /* 48 */ FrameSequence mHintSequence;
    /* 80 */ ScreenPoint mScreenPoint;
    /* 84 */ Vector mPos;
    /* 94 */ PlaneVector mScale;
    /* a0 */ u8 pad_a0[0x4];
    /* a4 */ s32 mCounter;
    /* a8 */ s32 mIsHintShown;
};

class Thrower;

class Missile {
public:
    Missile();
    virtual ~Missile();
    void DrawModelAndTail();
    void UpdateFlightAndContacts();
    BOOL TryContactTargets();
    void Start(Vector *startPosPtr, Vector *targetPosPtr, s32 playerIndex);
    void InitModel();
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }

    /* 04 */ MaterialShapeModel mModel;
    /* 10 */ Vector mPos;
    /* 20 */ Vector mVelocity;
    /* 30 */ Vector mSideDirection;
    /* 40 */ s32 mTrailLength;
    /* 44 */ s32 mIsActive;
    /* 48 */ s32 mFramesRemaining;
    /* 4c */ s32 mPlayerIndex;
};

class TeamScore {
public:
    TeamScore();
    virtual ~TeamScore();
    void DrawIconsAndScore();
    void InitPosAndPlayerMask(PlaneVector *posPtr, s32 playerMask);
    static void operator delete(void *memory) {
        ::operator delete(memory);
    }

    /* 04 */ PlaneVector mPos;
    /* 10 */ s32 mScore;
    /* 14 */ s32 mPlayerMask;
    /* 18 */ s16 mImageIndex;
    /* 1a */ s16 mImageShownFrames;
};

class Thrower;

typedef void (Thrower::*ThrowerFn)();

class Thrower : public MissileTarget {
public:
    Thrower();
    virtual BOOL TryContactMissile(Missile *missilePtr);
    virtual ~Thrower();
    void ResolveSupplyContacts();
    void RefreshModelMatrix();
    void DrawModelsAndMarkers();
    BOOL IsAmmoCountShown();
    void AdvanceRotationToFrontInLoser();
    void EnterLoserState(s32 poseIndex);
    void AdvanceRotationToFront();
    void EnterWinnerState();
    void AdvanceStruckThenEnterReadyOrRun();
    void EnterStruckState();
    void AdvanceThrowThenEnterReadyOrRun();
    void EnterThrowState();
    void AdvanceRunTowardTouchThenEnterReady();
    void EnterRunTowardTouchState();
    void AdvanceTouchThenEnterRunOrThrow();
    void EnterReadyState();
    void AdvanceRunToTargetThenEnterStand();
    void EnterRunToTargetState();
    void NopHandler();
    void EnterStandState();
    void AdvanceHandlerFuncAndTimers();
    void ResetPosAndAmmo();
    void InitModelsAndSequences(s32 playerIndex);
    void SetMaterialPalette(NNSG3dRS *renderState);

    /* 008 */ ThrowerFn mHandlerFunc;
    /* 010 */ ModelRenderDefaultScaleBlend mBodyModel;
    /* 0dc */ ModelRenderDefaultScaleBlend mHeadModel;
    /* 1a8 */ FrameSequence mRunMarkerSequence;
    /* 1e0 */ FrameSequence mAimMarkerSequence;
    /* 218 */ u8 pad_218[0x30];
    /* 248 */ s32 mPlayingSoundId;
    /* 24c */ s32 mPlayerIndex;
    /* 250 */ s32 mAmmoCount;
    /* 254 */ s32 mBlinkRemaining;
    /* 258 */ s32 mEmptyWarningRemaining;
    /* 25c */ s32 mIsMarkerShown;
    /* 260 */ Vector mPos;
    /* 270 */ Vector mTargetPos;
    /* 280 */ Vector mAimPos;
    /* 290 */ Rotation mRotation;
    /* 29c */ ScreenPoint mAimTouchPoint;
    /* 2a0 */ ScreenPoint mRunTouchPoint;
    /* 2a4 */ s16 mAimAngle;
    /* 2a6 */ u8 pad_2a6[0x2];
};

class MultiDropBinScene;

extern s32 gCharacterGravityPerScale;
extern s32 gBottomScreenY;
extern s32 gCharacterLaunchVelocityXPerPixel;
extern u8 gIsEnding;
extern u8 gLaunchAtBottom;
extern u8 gIsCharacterIndicatorShown;
extern u16 gCharacterIndicatorAngle;
extern MultiCharacter *gCharacters;
extern NNSG3dResFileHeader *gCharacterStruggleAnm;
extern OamSourceEntry *gIndicator;
extern void (*gFallOutCallback)(MultiCharacter *character);
extern NNSG3dResFileHeader *gCharacterJumpAnm;
extern NNSG3dResFileHeader *gCharacterRollJumpAnm;
extern NNSG3dResFileHeader *gCharacter2jmp1Anm;
extern NNSG3dResFileHeader *gCharacterWjmpAnm;
extern NNSG3dResFileHeader *gCharacterSdownAnm;
extern NNSG3dResFileHeader *gCharacterFirejmpAnm;
extern void (*gContactCallback)(MultiCharacter *upperCharacter, MultiCharacter *lowerCharacter);
extern NNSG3dResFileHeader *gMultiRibbonUnreadLastAnimation;
extern NNSG3dResFileHeader *gObjectWjmpAnmHeader;
extern NNSG3dResFileHeader *gObjectFallOutAnmHeader;
extern NNSG3dResFileHeader *gObject2jmp1AnmHeader;
extern NNSG3dResFileHeader *gMultiRibbonUnreadJmpedAnimation;
extern NNSG3dResFileHeader *gObjectRisingAnmHeader;

class MultiRibbonCharacter;

extern MultiRibbonCharacter *gObjectArray;
extern NNSG3dResFileHeader *gObjectJumpAnmHeader;
extern NNSG3dResFileHeader *gMultiRibbonUnreadAnimation;
extern s32 gUnreadIsLaunchStarted;
extern s32 gNextLaunchSide;
extern s16 gMultiSharedAppearanceCount;

#define MULTI_MOVE_KIND_AT_ALTERNATING_SIDE 0

#define MULTI_MOVE_KIND_ROW_RANDOM_TARGET_ANGLE 1

#define MULTI_MOVE_KIND_RANDOM_POSITIONS 2

#define MULTI_MOVE_KIND_THREE_COLUMN_GRID 3

extern s16 gMultiMoveKind;
extern u8 gIsSwitchSoundStarted;
extern s32 gCharacterRequestLaunchVelocityY;
extern s32 gCharacterMaxFallVelocityY;
extern s32 gCharacterLaunchVelocityY;
extern s32 gCharacterGravity;
extern s32 gUnreadCharacterScaleRootProduct;
extern s32 gAppearPosY;
extern s32 gMultiChainCount;

class MultiChain;

typedef void (MultiChain::*MultiChainFn)();

class MultiChainScene;

typedef void (MultiChainScene::*MultiChainSceneFn)();

extern OamSourceEntry *gRiseSwayMarkerEntries[];
extern OamSourceEntry *gIconEntryLists[];
extern const s16 gMultiMoveKindByLatestValue[];
extern const s32 gMultiChainCountByLatestValue[];
extern u16 gUnreadMultiChainExecuteSum;
extern u16 gMultiSharedAppearanceBits;
extern u16 gMultiSharedAppearanceIndices[];
extern u16 gMultiAppearanceByIndex[];
extern OamSourceEntry *gMultiSegmentImages[];

struct OamRecord;

extern void *gObjPlttFile;
extern void *gObjCharsFile;
extern s32 gCharacterCount;
extern s32 gCharacterOffscreenCount;
extern s32 gObjectCountLimit;
extern s32 gObjectCount;
extern s32 gUnreadFallOutCounter;
extern AnimationFile gObjectWjmpAnmFile;
extern AnimationFile gObject2jmp2AnmFile;
extern AnimationFile gObjectJmpedAnmFile;
extern AnimationFile gObjectSdownAnmFile;
extern AnimationFile gObject2jmp1AnmFile;
extern AnimationFile gObjectJumpAnmFile;
extern AnimationFile gObjectFallOutAnmFile;
extern AnimationFile gObjectRisingAnmFile;
extern ModelFile gObjectModelFile;
extern s32 gPlayerOrderIndex;
extern OamSourceEntry *gMultiPieceImages[];
extern OamSourceEntry *gMultiBallEntryLists[];
extern OamSourceEntry *gSelectedLevelEntries[];
extern OamSourceEntry *gCardImageEntryLists[];
extern OamSourceEntry *gMultiDigitGlyphEntryLists[];
extern u16 gCurrentCameraIndex;

void ResetVramAllocators(void);
void DrawTouchButtons(void);
void AdvanceTouchButtons(void);
void DrawParticlePool(void);
void AdvanceParticlePool(void);
void StopMusicIfKindZeroElseStart(void);
void RemoveButtonsOfKind(s32 kind);
void DisableAllVramBanks(void);
void ClearBgScrolls(void);
void ResetButtonsParticlesAndTileSlots(void);
void DrawEntryOnScreenWithNullMatrix(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority);

OamRecord *DrawScaledEntryByRow(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 priority, s32 scale,
                                u16 angle);

void AddOamEntriesToSecondList(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow);
void AddOamEntriesToSecondListEx(OamSourceEntry *entries, s32 anchorColumn, s32 anchorRow, s32 upperField,
                                 s32 lowerField);
void DrawMatrixEntryOnScreen(OamSourceEntry *entry, s32 column, s32 row, s32 screen, s32 priority, s32 *matrix);
void DrawEntriesOnScreen(OamSourceEntry *entries, s32 column, s32 row, s32 screen, s32 priority);
void DrawMatrixEntryOnLowerAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);

extern OamSourceEntry *gCardHandSceneEntryTable[];
extern OamSourceEntry *gCardHandPlayerEntryPointer;

void DrawMatrixEntryOnUpperAsIs(OamSourceEntry *entry, s32 column, s32 row, s32 *matrix);

s32 SetLowMusicTargetSmallStepFlagOff(void);
s32 CountPlayingSeqsOfPlayerOne(void);
s32 ComputeSoundPanFromFixedX(s32 positionX);

void StartSoundWithPanFromFixedX(s32 soundId, s32 positionX);
void StartSoundAndSetupTracks(s32 soundId, s32 flags, s32 volume, s32 pitch, s32 pan);
void StartSoundSeqArcAndSetupTracks(s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch, s32 pan);
void ResetKindCoordsAndLayer(void);
void SetupCaptureForSubObjBanks(void);
void SetupCaptureForSubBgBanks(void);
void StartJingle(s32 jingleId);

u32 AllocPaletteVramOffset(u32 size, u32 fromStart);

void OpenButton(s32 kind, s32 column, s32 row, s32 screen, s32 priority, s16 entranceStyle);
void SetScreenGap(s32 gap);

extern OamSourceEntry *gUpperWrongFigureImages[];
extern OamSourceEntry *gLowerWrongFigureImages[];

void StopSeqsOfFivePlayers(s32 frameCount);
void StartSound2(s32 soundId);

s32 StartOrRenewEntryIdAndSetupTracks(s32 entryId, s32 archiveIndex, s32 index, s32 flags, s32 volume, s32 pitch,
                                      s32 pan, s16 frameCount);

void StorePlayerRankOrLast(u8 playerIndex, u8 rank);
void AdvanceFloatersAndPushApart(void);
void DrawFloaters(void);

BOOL IsEveryFloaterParked(void);

void StartAllFloatersFlyAway(void);
void StartParkedFloaterFromLateRecords(void);
void ClearScoreAndStartFloaters(void *unreadValue, s32 layoutIndex);

extern s32 gIsPressEnabled;
extern OamSourceEntry *gRegionJAndGiveUpEntryTable[];

s32 GetScreenGap(void);

void DrawMatrixEntryOnBothPaletteOnly(OamSourceEntry *entry, s32 column, s32 row, s32 paletteBank, s32 *matrix);
