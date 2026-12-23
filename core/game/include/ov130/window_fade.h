#pragma once

#include "types.h"
#include "main/end_fade_process.h"

extern u8 gKindChars0[848];

class Process;

class EntryCodeMenu;

void StopAndResetWindowFade(void);
void HBlankWindowHandler(void);
void WriteFirstWindowRow(void);

class WindowFade;

extern WindowFade gWindowFade;

#define WINDOW_FADE_STATE_FADING_IN 1

#define WINDOW_FADE_STATE_CLEAR 2

#define WINDOW_FADE_STATE_FADING_OUT 3

#define WINDOW_FADE_STATE_FADED 4

class WindowFade : public BlendBrightnessFade {
public:
    WindowFade();
    virtual ~WindowFade();
    virtual void UpdateFade();
    virtual s32 StartFadeIn(s32 stepDivisor, s32 unusedArgument);
    virtual s32 StartFadeOut(s32 stepDivisor, s32 unusedArgument);
    virtual BOOL IsFadeClear();
    virtual BOOL IsFaded();
    virtual BOOL IsFading();
    virtual void SetFaded();
    virtual void SetFadeClear();
    void RequestFadeKind(s32 fadeKind);
    void ResetFade();
    void RefreshCircleTable();
    void RefreshCurveTable();
    void RefreshWindowTable();
    void ResetWindows();
    void StopHBlankWindows();

    /* 0e */ u8 mUnk_0e;
    /* 0f */ u8 mIsHBlankActive;
    /* 10 */ s32 mState;
    /* 14 */ s32 mFadeKind;
    /* 18 */ s32 mPendingFadeKind;
    /* 1c */ s32 mFadeLevel;
    /* 20 */ s32 mSpeedPerCall;
    /* 24 */ s32 mAccelerationPerCall;
    /* 28 */ u8 mHasPendingFadeKind;
};

extern volatile u8 gWindowFirstRowWritten;
extern u16 gFadeInColorKind2;
extern u16 gFadeOutColorKind2;
extern u16 gFadeOutColorDefault;
extern u16 gFadeInColorDefault;
