#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "main/text_reader_and_canvas.h"

struct ProcessKind;

#define SAVE_RESET_SCENE_ENTRY_SLOT_SAVE_FIRST 0x100
#define SAVE_RESET_SCENE_ENTRY_VALUE_TABLE 0x800
#define SAVE_RESET_SCENE_ENTRY_SLOT_INDEX 0x1000
#define SAVE_RESET_SCENE_ENTRY_SLOTS_VALUE_TABLE 0xf00
#define SAVE_RESET_SCENE_ENTRY_ALL 0x1f00
// Values of SaveResetScene::mState.
#define SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD 0
#define SAVE_RESET_STATE_ENABLE_LCD_AND_HALT 1
#define SAVE_RESET_STATE_TIMER_BEFORE_PRESS 2
#define SAVE_RESET_STATE_UNTIL_PRESS 3
#define SAVE_RESET_STATE_TIMER_BEFORE_RESET 4
#define SAVE_RESET_STATE_RESET 5
#define SAVE_RESET_STATE_CHOICE_FIRST 6
#define SAVE_RESET_STATE_CHOICE_SECOND 7
#define SAVE_RESET_STATE_TIMER_AFTER_RESET 8
#define SAVE_RESET_STATE_UNTIL_PRESS_AFTER_RESET 9
#define SAVE_RESET_STATE_TIMER_BEFORE_NEXT_ENTRY 10
#define SAVE_RESET_STATE_UNTIL_PRESS_NEXT_ENTRY 11

class SaveResetScene : public ScreenTransitionProcess {
public:
    SaveResetScene();
    virtual ~SaveResetScene();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    void RefreshLineOffsetForBitCount();
    void ReadArgumentTextsForCheckMask();
    void SetupMessage(s32 messageIndex);
    u32 TryResetAndWriteBlocksForCheckMask();
    void AdvanceChoiceState();
    void AdvanceResetState();
    void AdvanceUntilPressed();
    void AdvanceStateTimer();
    void AdvanceEnableLcdAndHalt();

    /* 64 */ ChoicePanel mChoicePanel;
    /* dc */ void *mMessages;
    /* e0 */ s32 mMessageIndex;
    /* e4 */ s32 mState;
    /* e8 */ s32 mTimer;
    /* ec */ u32 mEntryMask;
    /* f0 */ s32 mEntryCount;
    /* f4 */ s32 mSelectedIndex;
};

Process *CreateSaveResetScene(void);

extern const u32 gEntryMaskBits[4];
extern const s32 gEntryValues[4];

extern ProcessKind gSaveResetSceneRecord;
