#pragma once

#include "types.h"
#include "ov129/entries_and_counters.h"
#include "ov129/common.h"
#include "ov129/live_pool.h"

class Process;

class MultiChain {
public:
    MultiChain();
    ~MultiChain();
    void DrawSegmentsInRow();
    void DrawSegments();
    void AdvanceMoveThenShrink();
    void AdvanceReactionStartTimerThenShrink();
    void AdvanceHeadAngleAndBlink();
    void AdvanceReactionStartTimerThenReact();
    void AdvanceWaveAngle();
    void UpdateSpeedAndHandlerFunc();
    BOOL IsAnySegmentNearPoint(PlaneVector *point);
    BOOL IsTouchable();
    void StartShrinkOrHeadBlinkAfterMiss();
    void StartShrinkOrHeadBlink();
    void ResetAfterReaction();
    s32 ComputeSegmentDrawArg(s32 segmentIndex);
    s32 GetSegmentImageIndex(s32 segmentIndex);
    u8 ClampAnchorPosAndGetEdges();
    void UpdateSegmentAngles();
    void RefreshSegmentsFromTail();
    void RefreshSegmentsFromAnchor();
    void WrapRowAtEdges();
    void InitInThreeColumnGrid(s32 chainIndex);
    void AdvanceTargetAngleToRandomPoint();
    void InitRandomPositions(s32 chainIndex);
    void WrapRandomRowAtEdges();
    void InitRowWithRandomTargetAngle(s32 chainIndex);
    void AdvanceHeadAngleToTargetAngle();
    void InitAtAlternatingSide(s32 chainIndex);
    void InitForMoveKind(s32 chainIndex, s32 latestValue);
    static MultiChainFn AdvanceReactionStartTimerThenShrinkFunc();  // PORT: by value, was a reference to a temporary
    static MultiChainFn AdvanceReactionStartTimerThenShrinkFunc2();  // PORT: by value, was a reference to a temporary
    static MultiChainFn AdvanceHeadAngleAndBlinkFunc();  // PORT: by value, was a reference to a temporary
    static MultiChainFn WrapRowAtEdgesFunc();  // PORT: by value, was a reference to a temporary

    /* 00 */ MultiChainFn mHandlerFunc;
    /* 08 */ MultiChainFn mMoveHandlerFunc;
    /* 10 */ MultiChainFn mResumeHandlerFunc;
    /* 18 */ PlaneVector mSegmentPos[5];
    /* 54 */ s32 mSpeed;
    /* 58 */ s32 mTargetSpeed;
    /* 5c */ s32 mStiffLevel;
    /* 60 */ s32 mSegmentLength[5];
    /* 74 */ s32 mShrinkFrames;
    /* 78 */ s32 mIndex;
    /* 7c */ s32 mPlayingSoundId;
    /* 80 */ s32 mSoundId;
    /* 84 */ s32 mIsSilent;
    union {
        u16 mAppearance;
        struct {
            /* 88 */ u16 mSecondSegmentImageOffset : 2;
            /*    */ u16 mThirdSegmentImageOffset : 2;
            /*    */ u16 mFourthSegmentImageOffset : 2;
            /*    */ u16 mFifthSegmentImageOffset : 2;
            /*    */ u16 mUnk_88e : 8;
        };
    };
    /* 8a */ s16 mTargetAngle;
    /* 8c */ s16 mTimer;
    /* 8e */ s16 mSegmentAngle[5];
    /* 98 */ s16 mWaveAngle;
    /* 9a */ s16 mWaveAnglePerCall;
    /* 9c */ s32 mUnk_9c;
    /* a0 */ s16 mReactionCount;
    /* a2 */ s16 mReactionTimer;
    /* a4 */ s16 mReactionStartTimer;
    /* a6 */ u8 mEnabled;
    /* a7 */ u8 mIsReacting;
    /* a8 */ u8 mIsStiff;
    /* a9 */ u8 mHeadImageIndex;
    /* aa */ u8 pad_aa[0x2];
};

class CounterAddToken : public PosIndexLiveItem {
public:
    CounterAddToken();
    ~CounterAddToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
};

class CounterRemoveToken : public PosIndexLiveItem {
public:
    CounterRemoveToken();
    ~CounterRemoveToken();
    virtual void UpdateLiveItem();
    virtual void DrawLiveItem();
    virtual void StartAtPosWithIndex(PlaneVector *startPos, s16 playerIndex);

    /* 20 */ s16 mPlayerIndex;
    /* 22 */ u8 pad_22[0x2];
    /* 24 */ PlaneVector mTargetPos;
};

class MultiChainScene : public LiveScene {
public:
    MultiChainScene() {}
    virtual ~MultiChainScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 resultCode);
    void NopTargetUntouchedHandler();
    void EnterNopTargetUntouchedHandler();
    void NopHandler();
    void EnterNopHandler();
    void AdvanceRevealThenEnterByTouch();
    void EnterReveal();
    void AdvanceTouchOrCountdown();
    BOOL TryTargetChainTouchByPlayer(s32 playerIndex);
    void EnterTouch();
    void AdvanceStartTimerThenEnterTouch();
    void InitChainsAndTarget();
    void LoadMainAndSubBg3();
    static MultiChainSceneFn AdvanceTouchOrCountdownFunc();  // PORT: by value, was a reference to a temporary

    /* c0 */ MultiChainSceneFn mHandlerFunc;
    /* c8 */ s32 mStartTimer;
    /* cc */ s32 mTimer;
    /* d0 */ s32 mSecondsRemaining;
    /* d4 */ s32 mSecondTimer;
    /* d8 */ s32 mPlayerMissTimers[4];
    /* e8 */ MultiChain mChains[15];
    /* afc */ MultiChain *mTargetChain;
    /* b00 */ u8 mIsTargetTouched;
    /* b01 */ u8 pad_0b01[0x3];
    /* b04 */ CounterAddToken mCounterAddTokens[4];
    /* bc4 */ CounterRemoveToken mCounterRemoveTokens[8];
    /* d44 */ LivePool mCounterAddTokenPool;
    /* e50 */ LivePool mCounterRemoveTokenPool;
    /* f5c */ EntriesAndCounters mEntriesAndCounters;
    /* 1058 */ u8 pad_1058[0x40];
};

Process *CreateMultiChainScene(void);

u32 RefreshMultiAppearance(s32 chainIndex, s32 randomMask);

void RefreshMultiSharedAppearanceIndices(s32 entryCount);

s32 ComputeMultiMoveKind(void);

struct KindTableRecord;
extern s32 gMultiChainSceneArchiveSlotList[];
extern KindTableRecord gMultiChainSceneRecord;
