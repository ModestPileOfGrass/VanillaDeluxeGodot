#pragma once

#include "types.h"
#include "main/end_fade_process.h"
#include "ov130/menu_widgets.h"

struct ProcessKind;

class Process;

class TitleScreen;

Process *CreateTitleScreen(void);

extern ProcessKind gTitleScreenRecord;

class TitleButton : public MovingWidget {
public:
    TitleButton();
    virtual ~TitleButton();
    virtual void DrawItem();
    BOOL TryTakeTitlePress();
    void InitTitleButton(s32 buttonIndex);

    /* 40 */ s32 mImageIndex;
};

class BottomMarkers : public MovingWidget {
public:
    BottomMarkers();
    virtual ~BottomMarkers();
    virtual void DrawItem();
    void InitBottomMarkers();

    /* 40 */ s32 mTimer;
    /* 44 */ s32 mDirection;
    /* 48 */ s32 mIsShown;
    /* 4c */ s32 mOffset;
};

// TitleScreen: process of kind 0x148 with two title buttons, a back button and the bottom markers.
class TitleScreen : public EndFadeProcess {
public:
    TitleScreen() {}
    virtual ~TitleScreen() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();

    /* 64 */ BackButton mBackButton;
    /* c4 */ TitleButton mFirstTitleButton;
    /* 108 */ TitleButton mSecondTitleButton;
    /* 14c */ BottomMarkers mBottomMarkers;
    /* 19c */ u8 mState;
    /* 19d */ u8 pad_19d[0x3];
};

extern u8 gIsSoundGroupSetUp;
extern const u8 gTitleButtonHalfSizes[2][2];
extern const u16 gTitleButtonImageIndices[2];
extern const s16 gTitleButtonStartPositions[2][2];
extern u8 gHasReadBlocks;
