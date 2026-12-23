#pragma once
#include "types.h"
#include "main/second_startup_screen.h"
#include "main/end_fade_process.h"
#include "ov001/no_level_fade.h"

struct ProcessKind;

#define STARTUP_SCREEN_STATE_UNTIL_SELECTION 1

#define STARTUP_SCREEN_STATE_SELECT_SECOND_INDEX 2

#define STARTUP_SCREEN_STATE_UNTIL_RESELECTION 3

#define STARTUP_SCREEN_STATE_BACKGROUND_CONTROL 4

#define STARTUP_SCREEN_STATE_UNTIL_DISPCNT_TIMER 5

#define STARTUP_SCREEN_STATE_SET_LAYER_BITS 6

#define STARTUP_SCREEN_STATE_TIMER_CHECK_RESULTS 7

#define STARTUP_SCREEN_STATE_RESET_WRITE_BLOCKS 8

#define STARTUP_SCREEN_STATE_WRITE_FAILED 9

#define STARTUP_SCREEN_FIRST_CHECK_DELAY_FRAMES (2 * FRAMES_PER_SECOND)

#define STARTUP_SCREEN_SELECTION_OFF_FRAMES 16

#define STARTUP_SCREEN_HOLD_DELAY_FRAMES 32

class StartupScreen : public ScreenTransitionProcess {
public:
    StartupScreen() {}
    virtual ~StartupScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void RefreshResultMasks();
    void RefreshSelectionTiles();

    /* 64 */ u32 mResultMasks[5];
    /* 78 */ u16 mTimer;
    /* 7a */ u8 mState;
    /* 7b */ u8 mSelectedIndex;
    /* 7c */ u8 mSelectionOffTimer;
    /* 7d */ u8 mStateHoldTimer;
    /* 7e */ u8 mDispcntTimer;
    /* 7f */ u8 pad_7f;
};

extern ProcessKind gStartupScreenRecord;

Process *CreateStartupScreen(void);

extern "C" {
void InitFileIdRangeFromBuildtime(void);
}

class SecondStartupScreen : public EndFadeProcess {
public:
    SecondStartupScreen() {}
    virtual s32 TryInitOnCreate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual s32 AdvanceOnExecute();

    /* 64 */ u16 mTimer;
    /* 66 */ u16 mUnk_66;
    /* 68 */ u8 pad_68[0x4];
    /* 6c */ u8 mState;
    /* 6d */ u8 pad_6d[0x3];
    /* 70 */ NoLevelFade mFade;
};

extern u8 gStartupThreadDone;
