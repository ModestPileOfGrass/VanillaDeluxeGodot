#pragma once

#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_character.h"
#include "ov129/pen_markers.h"
#include "ov129/live_pool.h"

struct KindTableRecord;

class RiseSwayMarker : public PosIndexLiveItem {
public:
    RiseSwayMarker();
    ~RiseSwayMarker();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mUnk_24;
    /* 30 */ PlaneVector mVelocity;
    /* 3c */ s32 mSwayAmplitudeFactor;
    /* 40 */ s32 mSwayAmplitude;
    /* 44 */ s16 mSwayAngle;
    /* 46 */ u8 pad_46[0x2];
};

class MultiLivesScene;

typedef void (MultiLivesScene::*MultiLivesSceneHandlerFn)();

class MultiLivesScene : public MultiCameraScene {
public:
    MultiLivesScene() {}
    virtual ~MultiLivesScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 restartArg);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual BOOL TryContinueVBlankWrite();
    void EnterUntilAtMostOneHasLives();
    void AdvanceBottomRaiseThenStartLaunch();
    void ResetScrollAndTimers();
    void LoadMainBg1ToBg3();
    void DrawLifeIcons();
    void AdvanceLifeLostTimersAndIcons();
    void NopHandler();
    void AdvanceUntilAllHiddenThenShowResult();
    void AdvanceFinishTimerThenEnterResult();
    void StartOffscreenAndEnterFinishTimer();
    void AdvanceUntilAtMostOneHasLives();
    void AddGravityToCharactersAndScroll();

    /* f04 */ MultiLivesSceneHandlerFn mHandlerFunc;
    /* f0c */ MultiCharacter mCharacters[4];
    /* 136c */ RiseSwayMarker mMarkers[8];
    /* 15ac */ LivePool mMarkerPool;
    /* 16b8 */ PenMarkers mPenMarkers;
    /* 16f8 */ s32 mScrollY;
    /* 16fc */ s32 mUnk_16fc;
    /* 1700 */ s32 mUnk_1700;
    /* 1704 */ s32 mLaunchGravityScale;
    /* 1708 */ u8 pad_1708[0x4];
    /* 170c */ s32 mBottomRaise;
    /* 1710 */ s32 mBottomRaiseTarget;
    /* 1714 */ s16 mTimer;
    /* 1716 */ s16 mUnk_1716;
    /* 1718 */ s16 mLaunchScaleFrames;
    /* 171a */ s16 mBottomRaiseTimer;
    /* 171c */ s16 mLivesRemaining[4];
    /* 1724 */ s16 mLifeLostTimers[4][3];
    /* 173c */ s32 mIconOffsetY;
    /* 1740 */ s32 mIconOffsetYPerCall;
    /* 1744 */ s32 mTileCycleCounter;
};

void SetGlobalLight(void);

class Process;

class MultiCharacter;

Process *CreateMultiLivesScene(void);

void RemoveLifeAndStartMarkerOfCharacter(MultiCharacter *character);

extern s32 gMultiLivesSceneArchiveSlots[];
extern KindTableRecord gMultiLivesSceneRecord;
