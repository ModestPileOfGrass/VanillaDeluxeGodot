#pragma once

#include "types.h"
#include "main/end_fade_process.h"
#include "ov130/menu_widgets.h"

struct ProcessKind;

extern ProcessKind gKindRecord334;

class Process;

class LobbyScreen;

Process *CreateLobbyScreen(void);

class LobbyStartButton : public MovingWidget {
public:
    LobbyStartButton();
    virtual ~LobbyStartButton();
    virtual void UpdateItem();
    virtual void DrawItem();
    void StartSlideToColumn(s32 sideIndex);
    BOOL TryTakeStartPress(s32 slotIndex);
    void InitLobbyStartButton();

    /* 40 */ s32 mIsShown;
};

class SlotButton : public MovingWidget {
public:
    SlotButton();
    virtual ~SlotButton();
    virtual void DrawItem();
    void ResetAndSlideOut();
    void StartSlideToRow(s32 presentCount, s32 slotIndex);
    void InitSlotButton(s32 slotIndex);

    /* 40 */ u16 mSlotIndex;
    /* 42 */ u16 mImageIndex;
};

#define LOBBY_SCREEN_STATE_TAKE_START_PRESS 1

#define LOBBY_SCREEN_STATE_SLOT_PRESS 3

#define LOBBY_SCREEN_STATE_COUNT_DOWN_SLOT_PRESS 5

#define LOBBY_SCREEN_STATE_RESTART_OUTPUT_EFFECT 8

#define LOBBY_SCREEN_STATE_SLOT_PRESS_AFTER_BACK 0

#define LOBBY_SCREEN_STATE_RENEW_SOUND_PARENT 2

#define LOBBY_SCREEN_STATE_SLOT_PRESS_POLL 4

#define LOBBY_SCREEN_STATE_RENEW_SOUND_LEVEL_TWO 6

#define LOBBY_SCREEN_STATE_RENEW_SOUND_FRAMES 7

#define LOBBY_SCREEN_STATE_WAIT_ALL_SYNC_BITS 9

#define LOBBY_SCREEN_STATE_REQUEST_OBJECT 12

#define LOBBY_SCREEN_STATE_AFTER_SHUT_DOWN 13

#define LOBBY_SCREEN_STATE_WAIT_FADE_CLEAR 14

#define LOBBY_SCREEN_STATE_OBJECT_REQUESTED 15

#define LOBBY_SCREEN_KIND_START_PARENT 0

#define LOBBY_SCREEN_KIND_START_FAKE_SCAN 3

class LobbyScreen : public EndFadeProcess {
public:
    LobbyScreen() {}
    virtual ~LobbyScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void RenewPlayingSound();
    void StartShutDownConnection();
    void ResetToSlotPressState();
    void PrintMainScreenMessage(s32 textIndex);
    void PrintSlotEntryTexts();

    /* 64 */ BackButton mBackButton;
    /* c4 */ SlidingPlayerNameplate mEntries[4];
    /* 1e4 */ SlotButton mSlotButtons[4];
    /* 2f4 */ LobbyStartButton mStartButton;
    /* 338 */ s32 mScrollFixedX;
    /* 33c */ u32 mKind;
    /* 340 */ s32 mState;
    /* 344 */ s32 mStateCounter;
    /* 348 */ s32 mTouchedSlotIndex;
    /* 34c */ s32 mPlayingSoundId;
    /* 350 */ u16 mIsMessageTimerActive;
    /* 352 */ u16 mMessageTimer;
    /* 354 */ u16 mStartFrames;
    /* 356 */ u8 mUnloadsArchiveSlotList;
    /* 357 */ u8 mSlideInEntryCount;
    /* 358 */ u8 mIsStartCounting;
    /* 359 */ u8 pad_359[0x3];
};

extern s16 gStartButtonPosX[];
extern u8 gSlotButtonRowByCount[][4];
