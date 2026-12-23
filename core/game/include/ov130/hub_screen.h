#pragma once

#include "types.h"
#include "main/end_fade_process.h"
#include "ov130/menu_widgets.h"

struct ProcessKind;

extern ProcessKind gHubScreenRecord;

class Process;

class PickedEntryScreen;

class HubScreen;

void ResetPlayerTables(void);

Process *CreateHubScreen(void);

class HubButton : public MovingWidget {
public:
    HubButton();
    virtual ~HubButton();
    BOOL TryTakeHubPress();
    void DrawParentOrChildImage(s32 buttonIndex);
    void InitHubButton(s32 buttonIndex);
};

#define HUB_SCREEN_STATE_UNTIL_FADE_CLEAR 0

#define HUB_SCREEN_STATE_BUTTON_DELAY_TIMER 1

#define HUB_SCREEN_STATE_TAKE_HUB_PRESS 2

#define HUB_SCREEN_STATE_OBJECT_REQUESTED 3

// HubScreen: process of kind 0x14a with four player rows and two hub buttons.
class HubScreen : public EndFadeProcess {
public:
    HubScreen() {}
    virtual ~HubScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();

    /* 64 */ PlayerRow mPlayerRows[4];
    /* 1a4 */ HubButton mHubButtons[2];
    /* 224 */ s32 mUnk_224;
    /* 228 */ s32 mUnk_228;
    /* 22c */ u16 mButtonDelayTimer;
    /* 22e */ u8 mState;
    /* 22f */ u8 pad_22f[0x1];
};

extern u8 gMessageCycleCount;
extern u8 gMessageCycleIndex;
extern u16 gMessageFirstTextIndex;
extern u16 gMessageCycleTimer;
extern u8 gPlayerByOrder[4];
extern u8 gPlayerRanks[4];
extern u16 gPlayerCounts[4];

void StorePlayerRankOrLast(u8 playerIndex, u8 rank);
void AdvanceMessageCycle(void);
void StartMessageCycle(s32 textIndex, s32 count);

extern u8 gHubButtonRows[];
extern u8 gHubButtonImageIndices[];
extern s16 gHubButtonStartColumns[];
extern u8 gPlayerRemainingCounts[4];
