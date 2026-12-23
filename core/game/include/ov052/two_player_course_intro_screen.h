#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

struct ProcessKind;

class TwoPlayerCourseIntroScreen : public ScreenTransitionProcess {
public:
    TwoPlayerCourseIntroScreen();
    virtual ~TwoPlayerCourseIntroScreen();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 64 */ s32 mShownFrames;
};

Process *CreateTwoPlayerCourseIntroScreen(void);
void ReleaseMainScreenOverlaysAndFiles(void);
void ReleaseAlternateFilesAndResetTempo(void);

void NopCourseScene(void);
void DeleteArchiveHeap(void);
void LoadEntryArchiveSlot(void);

extern u16 gBackgroundPalette[2];

extern ProcessKind gTwoPlayerCourseIntroScreenKind;
