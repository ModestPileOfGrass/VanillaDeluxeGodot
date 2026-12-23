#pragma once
#include "types.h"
#include "main/slot_players.h"
#include "main/text_reader_and_canvas.h"

struct ProcessKindRecord;

extern ProcessKindRecord gGameOverScreenRecord;

class DropSlot {
public:
    DropSlot();
    ~DropSlot();
    void AdvanceFallAndCountCrossings();
    void NopStateHandler();
    void StartFall();
    void AdvanceState();
    void DrawByState();

    /* 00 */ u8 mState;
    /* 01 */ u8 mCrossingCount;
    /* 02 */ u8 pad_02[2];
    /* 04 */ s32 mFramesSinceCrossing;
    /* 08 */ s32 mY;
    /* 0c */ s32 mYFixed;
    /* 10 */ s32 mPrevYFixed;
    /* 14 */ s32 mX;
    /* 18 */ s32 mTargetY;
    /* 1c */ u8 mSlotIndex;
    /* 1d */ u8 pad_1d[3];
};

#define GAME_OVER_SCREEN_STATE_DROP_SLOTS 0

#define GAME_OVER_SCREEN_STATE_CHOOSE_OPTION 1

#define GAME_OVER_SCREEN_STATE_LEAVING 2

class GameOverScreen : public WorldObject {
public:
    GameOverScreen();
    virtual ~GameOverScreen();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void AdvanceSelection();
    void AdvanceSlotsAndTimers();

    /* 120 */ DropSlot mSlots[8];
    /* 220 */ ChoicePanel mChoicePanel;
    /* 298 */ s32 mState;
    /* 29c */ s32 mStateTimer;
    /* 2a0 */ s32 mSelectedIndex;
    /* 2a4 */ s32 mMusicStartTimer;
};
