#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

struct ProcessKind;

class SoundStartScene : public ScreenTransitionProcess {
public:
    SoundStartScene() {}
    virtual ~SoundStartScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 64 */ s32 mSelectedIndex;
    /* 68 */ s32 mFirstIndex;
    /* 6c */ s32 mSecondIndex;
};

Process *CreateSoundStartScene(void);

extern ProcessKind gSoundStartSceneRecord;
