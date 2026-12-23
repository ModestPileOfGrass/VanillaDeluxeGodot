#pragma once

#include "types.h"
#include "ov127/mic_sampling.h"
#include "ov128/common.h"
#include "card_removal_handling.h"

struct KindTableRecord;

extern KindTableRecord gClimbSceneRecord;

extern u8 gFlyImageFrameCounts[4];

extern u8 gFlyImages[4];

extern u8 gFallImageFrameCounts[4];

extern u8 gNeverSelectedSequenceImages[4];

extern u8 gStartImages[4];

extern u8 gStartImageFrameCounts[4];

extern u8 gCrashEndImageFrameCounts[4];

extern u8 gFallImages[4];

extern u8 gNeverSelectedSequenceFrameCounts[4];

extern u8 gCrashEndImages[4];

extern u8 gCrashImages[8];

extern u8 gCrashImageFrameCounts[8];

extern u8 gTopImageFrameCounts[8];

extern u8 gTopImages[8];

class Process;

class DraggedActorScene;

#define CLIMB_STATE_START_COUNTDOWN_AND_MARKER 0

#define CLIMB_STATE_COUNTDOWN_THEN_START_RUN 1

#define CLIMB_STATE_END_OR_ADVANCE_RUN 2

#define CLIMB_STATE_COUNTER_THEN_FINISH_RUN 3

#define PLAYER_STATE_MIC_FLY_UNTIL_TOP 1

#define PLAYER_STATE_RISE_THEN_STAND_AT_TOP 2

#define PLAYER_STATE_HURT_IMAGES_THEN_FLY 3

#define PLAYER_STATE_FALL_UNTIL_GROUND 4

#define PLAYER_STATE_CRASH_THEN_END_IMAGES 5

#define FOLLOWER_STATE_ADVANCE_OFFSETS 1

#define FOLLOWER_STATE_MIC_STATE_STEPS 2

#define OBSTACLE_STATE_TIMER_THEN_MOVE 0

#define OBSTACLE_STATE_MOVE_TO_SIDE_EDGE 1

#define OBSTACLE_STATE_ORBIT 3

class ClimbScene;

typedef void (ClimbScene::*ClimbSceneIndexFn)(s32);

extern s32 gClimbSceneArchiveSlots[2];

struct Decor {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ u8 pad_08[0x8];
    /* 10 */ u16 mAngle;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsShown;
    /* 16 */ u8 mIsAngleDecreasing;
    /* 17 */ u8 pad_17[0x1];
};

struct Obstacle {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ u8 pad_0c[0x4];
    /* 10 */ s32 mOrbitCenterX;
    /* 14 */ s32 mOrbitCenterY;
    /* 18 */ s32 mUnk_18;
    /* 1c */ u16 mImageShownFrames;
    /* 1e */ u16 mTimer;
    /* 20 */ u8 pad_20[0x2];
    /* 22 */ u16 mDirectionFrames;
    /* 24 */ u16 mOrbitAngle;
    /* 26 */ u8 pad_26[0x2];
    /* 28 */ u8 mIsActive;
    /* 29 */ u8 mIsShown;
    /* 2a */ u8 mImageIndex;
    /* 2b */ u8 mDirection;
    /* 2c */ u8 pad_2c[0x1];
    /* 2d */ u8 mVariant;
    /* 2e */ u8 mState;
    /* 2f */ u8 pad_2f[0x1];
};

struct Player {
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
    /* 90 */ u16 mCrashTimer;
    /* 92 */ u16 mFollowerBurstShownFrames[3];
    /* 98 */ u16 mFollowerMicHoldTimer[3];
    /* 9e */ u16 mFramesToTop;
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
};

struct LayerScroll {
    /* 00 */ s32 mUnk_00;
    /* 04 */ s32 mScrollY;
    /* 08 */ s32 mTileRowsScrollY;
};

typedef void (ClimbScene::*ClimbSceneVoidNoArgFn)();

extern ClimbSceneIndexFn gObstacleStateAdvanceFuncs[];

extern ClimbSceneIndexFn gPlayerStateAdvanceFuncs[];

extern ClimbSceneVoidNoArgFn gClimbStateAdvanceFuncs[];

extern const s32 gDecorPosX[];

class ClimbScene : public ValueTableScene {
public:
    ClimbScene();
    virtual ~ClimbScene();
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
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
    void AdvanceObstacleImageIndex(s32 obstacleIndex);
    void AdvanceOrbit(s32 obstacleIndex);
    void AdvanceTimerFlippingDirection(s32 obstacleIndex);
    void AdvanceMoveToSideEdge(s32 obstacleIndex);
    void AdvanceTimerThenEnterMoveState(s32 obstacleIndex);
    void DrawObstacles();
    void AdvanceObstacles();
    void SetupRandomObstacles();
    void ClearObstacles();
    void AdvanceMarker();
    void StartMarker();
    void ClearMarker();
    void DrawCountdown();
    void AdvanceCountdown();
    void StartCountdown();
    void ClearCountdown();
    void AdvanceMicStateSteps(s32 playerIndex, s32 followerIndex);
    void EnterMicStateOrAdvanceOffsets(s32 playerIndex, s32 followerIndex);
    void EnterFollowStateAtPlayer(s32 playerIndex, s32 followerIndex);
    void AdvanceFollowerBurst(s32 playerIndex, s32 followerIndex);
    void AdvanceFollowers(s32 playerIndex);
    void SetupFollowersAndFlyImageSequence();
    static ClimbSceneIndexFn EnterFlyStateWhenHurtImagesEndFunc();
    static ClimbSceneIndexFn AdvanceRiseThenStandAtTopFunc();
    static ClimbSceneIndexFn AdvanceOrbitFunc();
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
    void DrawFollowersAndPlayer();
    void AdvancePlayer();
    void SetupPlayerOnGround();
    void ClearPlayer();
    void AdvanceScrollToPlayer();
    void WriteTileRowsForLayer(s32 layerIndex);
    void LoadScreenMaps();
    void ResetScroll();
    BOOL TryEndRunAndStartFallOnTimeUp();
    void AdvanceCounterThenFinishRun();
    void EnterEndStateOrAdvanceRun();
    void AdvanceCountdownThenStartRun();
    void StartCountdownAndMarker();
    void ResetAll();

    /* 2520 */ Player mPlayers[1];
    /* 25e0 */ LayerScroll mLayerScrolls[3];
    /* 2604 */ u16 mCountdownSecondsRemaining;
    /* 2606 */ u16 mCountdownSecondFrames;
    /* 2608 */ u8 mIsCountdownActive;
    /* 2609 */ u8 mIsCountdownShown;
    /* 260a */ u8 pad_260a[0x2];
    /* 260c */ u16 mMarkerPosX;
    /* 260e */ u16 mMarkerPosY;
    /* 2610 */ u16 mMarkerFrames;
    /* 2612 */ u8 pad_2612[0x2];
    /* 2614 */ u8 mIsMarkerActive;
    /* 2615 */ u8 mIsMarkerShown;
    /* 2616 */ u8 mMarkerToggleCount;
    /* 2617 */ u8 pad_2617[0x1];
    /* 2618 */ Obstacle mObstacles[24];
    /* 2a98 */ s32 mTimeDisplayPosX;
    /* 2a9c */ s32 mTimeDisplayPosY;
    /* 2aa0 */ s32 mTimeDisplayVelocityY;
    /* 2aa4 */ u16 mTimeLimitSecondsRemaining;
    /* 2aa6 */ u16 mTimeLimitSecondRemainder;
    /* 2aa8 */ u16 mTimeLimitFramesRemaining;
    /* 2aaa */ u8 pad_2aaa[0x2];
    /* 2aac */ u8 mIsTimeLimitActive;
    /* 2aad */ u8 mIsTimeLimitShown;
    /* 2aae */ u8 pad_2aae[0x2];
    /* 2ab0 */ Decor mDecors[3];
    /* 2af8 */ u16 mNoInputFrames;
    /* 2afa */ u16 mBlinkFrames;
    /* 2afc */ u8 mIsPromptActive;
    /* 2afd */ u8 mIsPromptBlinking;
    /* 2afe */ u8 mBlinkToggle;
    /* 2aff */ u8 mPromptImageIndex;
    /* 2b00 */ u8 mIsMicInputSeen;
    /* 2b01 */ u8 pad_2b01[0x3];
    /* 2b04 */ MicSetup mMicSetup;
    /* 2b20 */ s32 mState;
    /* 2b24 */ s32 mMicLevel;
    /* 2b28 */ u16 mCounter;
    /* 2b2a */ u16 mEndTimer;
    /* 2b2c */ void *mMicRingBuffer;
    /* 2b30 */ void *mMicCopyBuffer;
    /* 2b34 */ u8 mUnk_2b34;
    /* 2b35 */ u8 mUnk_2b35;
    /* 2b36 */ u8 mHasEndedAtTop;
    /* 2b37 */ u8 mIsTopReached;
    /* 2b38 */ u8 mIsScrollFrozen;
    /* 2b39 */ u8 mIsPrevRowOrbit;
};

extern const s32 gObstacleOrbitStartOffsetX[];

extern const s32 gObstacleOrbitStartOffsetY[];

extern const u16 gObstacleOrbitStartAngles[];

extern const u8 gObstacleOrbitStartDirections[];

class ClimbScene;

typedef void (ClimbScene::*ClimbSceneVoidS32S32ArgFn)(s32, s32);

extern ClimbSceneVoidS32S32ArgFn gFollowerStateAdvanceFuncs[];

extern const s32 *gFollowerTargetYByCount[];

extern const s32 *gFollowerTargetXByCount[];

extern u8 *gPlayerSequenceFrameCounts[];

extern u8 gPlayerSequenceImageCounts[];

class Process;

class ClimbScene;

extern u8 *gPlayerSequenceImages[];

extern const u16 gLayerMapOffsets[];

Process *CreateClimbScene();

void WriteMicAmpGain(u32 gain);

u32 StartMicSampling();

void InitMicHardware();

void InitMicSampleAnalysisFromState();

void SetMicLimitLevel(u8 limitLevel);

void StartMicSampleAnalysis();
