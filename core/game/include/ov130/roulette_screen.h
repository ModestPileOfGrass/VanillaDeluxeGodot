#pragma once

#include "types.h"
#include "main/end_fade_process.h"
#include "ov130/menu_widgets.h"

struct ProcessKind;

extern ProcessKind gKindRecord332;

u8 GetRouletteNumber(void);

class Process;

class RouletteScreen;

Process *CreateRouletteScreen(void);

#define ROULETTE_SCREEN_STATE_WAIT_FADE_CLEAR 1

#define ROULETTE_SCREEN_STATE_RANDOM_ENTRY_SPIN 2

#define ROULETTE_SCREEN_STATE_CYCLE_UNTIL_TIMER 3

#define ROULETTE_SCREEN_STATE_SECOND_PALETTE 6

#define ROULETTE_SCREEN_STATE_SPIN_UNTIL_FRAMES 7

#define ROULETTE_SCREEN_STATE_SET_ROUND_INDEX 8

#define ROULETTE_SCREEN_STATE_SCROLL_SUB_BG0 4

#define ROULETTE_SCREEN_STATE_MOVE_CURSOR 5

class RouletteScreen : public EndFadeProcess {
public:
    RouletteScreen() {}
    virtual ~RouletteScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void DrawRoundNumbers(s32 isFixed);
    void DrawRevealedNumber();
    void DrawCursor();
    void DrawRandomEntryAndRoundNumbers();
    void NopOnCycleStep();
    void LoadCursorCellPalette(s32 useEvenRow);
    void LoadSubBgPaletteByEntry();
    void RefreshSubScreenScroll();

    /* 64 */ PlayerRow mPlayerRows[4];
    /* 1a4 */ s32 mPlayingSoundId;
    /* 1a8 */ s32 mSpinFrames;
    /* 1ac */ s32 mSpinFrameCount;
    /* 1b0 */ s32 mTimer;
    /* 1b4 */ s32 mMoveFrames;
    /* 1b8 */ s32 mMoveFrameCount;
    /* 1bc */ s32 mSequenceFrames;
    /* 1c0 */ s32 mSequenceIndex;
    /* 1c4 */ u8 mLapCount;
    /* 1c5 */ u8 mState;
    /* 1c6 */ u8 mCursorIndex;
    /* 1c7 */ u8 pad_1c7[0x1];
    /* 1c8 */ u8 mRoundIndex;
    /* 1c9 */ u8 mRandomEntryIndex;
    /* 1ca */ u8 mPrevRandomEntryIndex;
    /* 1cb */ u8 mCycleIndex;
    /* 1cc */ u8 mCycleFrames;
    /* 1cd */ u8 mEntryIndex;
    /* 1ce */ u8 pad_1ce[0x2];
};

extern u8 gRouletteNumberIndex;
extern u8 gCursorImageSequence[];
extern u8 gCursorCellPosY[];
extern u8 gCursorCellPosX[];
extern u16 gObjectIdByEntryAndCell[];
extern const u32 gPaletteFileIdByEntry[4];
extern const u32 gSubBgScrollXByEntry[4];
extern const u32 gSubBgScrollYByEntry[4];
