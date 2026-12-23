#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

struct ProcessKind;

extern ProcessKind gWorldSelectSceneRecord;

class WorldSelectScene : public ScreenTransitionProcess {
public:
    WorldSelectScene() {}
    virtual ~WorldSelectScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 64 */ u8 pad_64[0x4];
};
