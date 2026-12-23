#pragma once

#include "types.h"
#include "ov129/player_counter_tally.h"
#include "ov129/common.h"

class AnimationFile;
class MissileTarget;
class ModelFile;
struct KindTableRecord;

class LiveItemStartRecord;

class Vector;

struct ScreenPoint;

extern SupplyFn gAdvanceTouchNearInMissileFunc;
extern SupplyFn gSupplyNopHandlerFunc;
extern SupplyFn gSupplyNopAfterBurstFunc;
extern SupplyFn gSupplyNopAfterBurstCheckFunc;
extern SupplyFn gAdvanceTouchNearInPushFunc;
extern ThrowerFn gAdvanceRotationToFrontFunc;
extern ThrowerFn gAdvanceRunToTargetInClampFunc;
extern ThrowerFn gNopHandlerInClampFunc;
extern SupplyFn gAdvanceScaleUpInDrawFunc;
extern ThrowerFn gAdvanceRotationToFrontInLoserFunc;
extern SupplyFn gAdvanceScaleUpFunc;
extern ThrowerFn gNopHandlerInContactFunc;
extern ThrowerFn gAdvanceThrowFunc;
extern SupplyFn gAdvanceTouchNearThenEnterBurstFunc;
extern ThrowerFn gAdvanceStruckFunc;
extern ThrowerFn gAdvanceRunTowardTouchFunc;
extern ThrowerFn gAdvanceTouchFunc;
extern ThrowerFn gAdvanceRunToTargetFunc;
extern ThrowerFn gNopHandlerInStandFunc;
extern SupplyFn gAdvanceScaleDownThenEnterReadyFunc;

class Process;

class ScoreTokenBase : public LiveItem {
public:
    virtual void StartFromRecord(LiveItemStartRecord *tokenRequestPtr);
    virtual void UpdateLiveItem() = 0;
    virtual void DrawLiveItem() = 0;
    virtual void StartAtPosWithAmount(PlaneVector *startPos, s16 playerIndex, s16 amount) = 0;
};

class ScoreToken : public ScoreTokenBase {
public:
    ScoreToken();
    ~ScoreToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithAmount(PlaneVector *posPtr, s16 playerIndex, s16 amount);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
    /* 30 */ s16 mAmount;
    /* 32 */ u8 pad_32[0x2];
};

class TeamRoulette;

typedef void (TeamRoulette::*TeamRouletteFn)();

extern TeamRouletteFn gAdvanceSlideAndTickFunc;
extern TeamRouletteFn gAdvanceHoldThenStartPlayersFunc;
extern TeamRouletteFn gAdvanceTickThenEnterHoldStateFunc;
extern TeamRouletteFn gAdvanceSlideAndTickInDrawFunc;

class TeamRoulette {
public:
    TeamRoulette() {}
    BOOL TryDrawTeamLineup();
    BOOL AdvanceHandlerFuncUntilFinished();
    void AdvanceHoldThenStartPlayers();
    void EnterHoldState();
    void AdvanceTickThenEnterHoldState();
    void EnterTickState();
    void AdvanceSlideAndTick();
    void EnterSlideState();
    BOOL TryFinishTicks();
    void StartWithTeamTableIndex(s32 teamTableIndex);

    /* 00 */ TeamRouletteFn mHandlerFunc;
    /* 08 */ PlaneVector mPos;
    /* 14 */ s32 mTickFramesRemaining;
    /* 18 */ s32 mTicksRemaining;
    /* 1c */ s32 mTeamTableIndex;
};

class MultiMissileScene;

typedef void (MultiMissileScene::*MultiMissileSceneFn)();

extern MultiMissileSceneFn gAdvanceRouletteFunc;
extern MultiMissileSceneFn gNopHandlerAfterResultFunc;
extern MultiMissileSceneFn gAdvanceSecondsThenEnterEndFunc;
extern MultiMissileSceneFn gAdvanceEndTimerThenEnterResultFunc;
extern MultiMissileSceneFn gAdvanceCountdownThenEnterMainFunc;

class MultiMissileScene : public MultiCameraScene {
public:
    void LoadBgAndObjGraphics();
    virtual ~MultiMissileScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual BOOL TryContinueVBlankWrite();
    void NopHandler();
    void EnterResultState();
    void AdvanceEndTimerThenEnterResult();
    void EnterEndState();
    void AdvanceSecondsThenEnterEnd();
    void EnterMainState();
    void AdvanceCountdownThenEnterMain();
    void EnterCountdownState();
    void AdvanceRouletteThenEnterCountdown();
    void EnterRouletteOrCountdownState();

    /* f04 */ MultiMissileSceneFn mHandlerFunc;
    /* f0c */ s32 mTeamTableIndex;
    /* f10 */ s16 mSecondsRemaining;
    /* f12 */ s16 mSecondFramesRemaining;
    /* f14 */ s16 mCountdownRemaining;
    /* f16 */ s16 mIsBannerClearPending;
    /* f18 */ TeamRoulette mRoulette;
    /* f38 */ Thrower mPlayers[4];
    /* 19d8 */ Missile mMissiles[32];
    /* 23d8 */ Supply mSupplies[6];
    /* 27e0 */ TeamScore mTeamScores[2];
    /* 2818 */ ScoreToken mScoreTokens[8];
    /* 29b8 */ LivePool mScoreTokenPool;
};

extern const s32 gTeamRowsThreePlayers[][4];
extern const s32 gTeamRowsFourPlayers[][4];

void EnterRunToTargetStateForPlayers();
void AddTeamScore(s32 playerIndex, s32 amount);

extern const Vec3 gMissileScale;

s32 GetTeamOfPlayer(s32 playerIndex);

void MirrorPointForSecondTeam(s32 playerIndex, ScreenPoint *screenPointPtr);
void ConvertTeamPointToWorld(s32 playerIndex, ScreenPoint *screenPointPtr, Vector *worldPosPtr);
void ConvertWorldToTeamPoint(s32 playerIndex, Vector *worldPosPtr, ScreenPoint *screenPointPtr);
void MirrorPointForOpponent(s32 playerIndex, ScreenPoint *screenPointPtr);

BOOL IsPlayerOnOpposingTeam(s32 playerIndex);

void EnterNopStateForSupplies();
void EnterReadyStateForSupplies();
void HideHintOnLocalSideSupplies();
void ShowHintOnLocalSideSupplies();
void DrawSupplies();
void UpdateSupplies();
void ResetSupplies();
void DrawMissiles();
void UpdateMissiles();
void ClearMissiles();

class Thrower;

void DrawPlayers();
void UpdatePlayers();
void EnterStandStateForPlayers();
void EnterReadyStateForPlayers();
void ResetPlayers();
void InitPlayers(Thrower *throwerPtr, s32 playerCount);

struct HalfScaleMatrix {
    /* 00 */ s32 mElements[4];
};

struct PoseOrder {
    /* 00 */ s16 mPoseIndices[3];
};

struct LoserPoseOrders {
    /* 00 */ PoseOrder mPoseOrders[2];
};

extern const s32 gPlayerTexPlttOffsets[];
extern const HalfScaleMatrix gHalfScaleMatrix;
extern const LoserPoseOrders gLoserPoseOrders;

void SetRenderCallbacks(NNSG3dRS *renderState);
void SetMaterialPaletteWrapper(NNSG3dRS *renderState);
void ApplyNodeScale(NNSG3dRS *renderState);
void ConvertToScreenPoint(Vector *worldPosPtr, ScreenPoint *screenPointPtr);
void MirrorPointForSecondTeam2(s32 playerIndex, ScreenPoint *screenPointPtr);

extern const s32 gTeamRowTwoPlayers[];

Process *CreateMultiMissileScene();

class Thrower;

class Supply;

class Missile;

void InitMissiles(Missile *missilePtr, s32 missileCount);

extern s32 gMultiMissileSceneArchiveSlots[];
extern KindTableRecord gMultiMissileSceneRecord;
extern AnimationFile gWinnerAnmFile;
extern AnimationFile gLoserFirstAnmFile;
extern AnimationFile gLoserSecondAnmFile;
extern AnimationFile gStruckAnmFile;
extern ModelFile gMissileModelFile;
extern AnimationFile gLoserThirdAnmFile;
extern AnimationFile gRunAnmFile;
extern ModelFile gBodyModelFile;
extern AnimationFile gHeadAnmFile;
extern AnimationFile gStandAnmFile;
extern ModelFile gHeadModelFile;
extern AnimationFile gThrowAnmFile;
extern s32 gScreenOffset;
extern Thrower *gPlayers;
extern s32 gPlayerCount;
extern s32 gMissileCount;
extern Supply *gSupplies;
extern s32 gModelTexPltt;
extern Missile *gMissiles;
extern s32 gIsHintActive;
extern s32 gSupplyCount;
extern MissileTarget *gTargetListHead;
extern const s32 *gTeamRow;
extern Vec3 gTeamStartPositions[];
extern const Vec3 gPlayerModelScale;
extern const u16 gShadowVertices[];
