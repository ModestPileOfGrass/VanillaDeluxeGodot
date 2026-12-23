#pragma once

#include "types.h"
#include "ov127/character.h"
#include "ov128/common.h"
#include "sound_command_requests.h"
#include "card_removal_handling.h"

struct KindTableRecord;

extern KindTableRecord gKindRecord346;

class Process;

class JumpScene;

typedef void (JumpScene::*JumpSceneFn)();

#define FIND_ROUND_SECONDS_REMAINING_START 10

#define FIND_ROUND_SECONDS_REMAINING_MAX 50

class FindScene;

typedef void (FindScene::*FindSceneIndexFn)(s32);

class NumberPopup {
public:
    NumberPopup();
    ~NumberPopup();
    void DrawPopup();
    void UpdatePopup();
    void InitAtPosition(s32 popupX, s32 popupY, s32 number);
    void RemoveFromActiveList();
    void AddToActiveList();
    void SetupPool(s32 popupCount);

    /* 00 */ NumberPopup *mNext;
    /* 04 */ PlaneVector mPos;
    /* 10 */ PlaneVector mTargetPos;
    /* 1c */ PlaneVector mSpeedPerCall;
    /* 28 */ s16 mTimer;
    /* 2a */ s16 mNumber;
    /* 2c */ s16 mIsActive;
    /* 2e */ u8 pad_2e[0x2];
};

class JumpScene : public TwoCameraScene {
public:
    JumpScene() {}
    virtual ~JumpScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void ResetForStartCode(s32 startCode);
    virtual BOOL TryAllowSceneFinish(s32 callerState);
    virtual BOOL TryContinueVBlankWrite();
    void NopHandler();
    void AdvanceSetLatestValueWhenDone();
    void AdvanceScrollThenEnterFinish();
    void EnterScrollThenFinish();
    void AdvanceScrollAndLatestValue();
    void EnterScroll();
    void AdvanceStartTimerThenEnterScroll();
    void EnterStartTimer();
    void LoadBg2();

    /* 2eac */ JumpSceneFn mHandlerFunc;
    /* 2eb4 */ Character mCharacters[3];
    /* 31e4 */ Floater mFloaters[6];
    /* 39dc */ NumberPopup mNumberPopups[16];
    /* 3cdc */ s32 mScrollY;
    /* 3ce0 */ s32 mScrollYPerCall;
    /* 3ce4 */ u32 mEmitterHandle;
    /* 3ce8 */ u8 pad_3ce8[0x4];
    /* 3cec */ s16 mTimer;
    /* 3cee */ u8 pad_3cee[0x2];
};

struct FindCircleWindow {
    /* 00 */ s32 mRadius;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u8 mIsActive;
    /* 09 */ u8 mState;
    /* 0a */ u8 pad_0a[0xa];
};

struct FindPenaltyPopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u16 mTimer;
    /* 0e */ u8 pad_0e[0x2];
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mIsVisible;
    /* 12 */ u8 mStep;
    /* 13 */ u8 pad_13[0x1];
};

struct FindCurtain {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mPlayingSoundId;
    /* 10 */ u16 mTimer;
    /* 12 */ u16 mMoveFrames;
    /* 14 */ u8 mIsActive;
    /* 15 */ u8 mIsVisible;
    /* 16 */ u8 mState;
    /* 17 */ u8 mMoveStep;
};

struct FindCorrectPopup {
    /* 00 */ s32 mPosX;
    /* 04 */ s32 mPosY;
    /* 08 */ s32 mVelocityY;
    /* 0c */ u8 pad_0c[0x3];
    /* 0f */ u8 mCounter;
    /* 10 */ u8 mIsActive;
    /* 11 */ u8 mStep;
    /* 12 */ u8 mSecondsToGive;
    /* 13 */ u8 mIsVisible;
};

struct FindRound {
    /* 000 */ u8 pad_000[0xc];
    /* 00c */ s32 mPosX[120];
    /* 1ec */ s32 mPosY[120];
    /* 3cc */ s32 mVelocityX[120];
    /* 54c */ s32 mVelocityY[120];
    /* 78c */ s32 mState;
    /* 790 */ u16 mAngleOrStep[120];
    /* 880 */ u16 mBlinkTimer[120];
    /* 970 */ u16 mKindAngles[4];
    /* 978 */ u16 mIsTargetKindShown;
    /* 97a */ u16 mTargetX;
    /* 97c */ u16 mTargetY;
    /* 97e */ u16 mResultTimer;
    /* 980 */ u16 mSecondsRemaining;
    /* 982 */ u16 mPatternIndex;
    /* 984 */ u16 mPrevPatternIndex;
    /* 986 */ u8 mIsCellTaken[13][9];
    /* 9fb */ u8 mColumnDirections[8];
    /* a03 */ u8 mRowDirections[6];
    /* a09 */ u8 mSecondFrames;
    /* a0a */ u8 mPieceState[120];
    /* a82 */ u8 mIsStarted[120];
    /* afa */ u8 mIsActive[120];
    /* b72 */ u8 mKind[120];
    /* bea */ u8 mIsVisible[120];
    /* c62 */ u8 mIsLayoutReady;
    /* c63 */ u8 mTargetNumberOrPlacedCount;
    /* c64 */ u8 mCorrectRoundCount;
    /* c65 */ u8 mUnk_c65;
    /* c66 */ u8 mIsCorrect;
    /* c67 */ u8 mTargetKind;
    /* c68 */ u8 mIsCircleWindowEnabled;
    /* c69 */ u8 pad_c69[0x3];
};

typedef void (FindScene::*FindSceneVoidNoArgFn)();

void DrawNumberPopups(void);

void UpdateNumberPopups(void);

void ClearNumberPopups(void);

void AddNumberPopup(s32 popupX, s32 popupY, s32 number);

void SetupGlobalLights(void);

Process *CreateJumpScene(void);
