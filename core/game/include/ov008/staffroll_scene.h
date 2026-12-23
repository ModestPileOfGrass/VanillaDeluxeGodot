#pragma once

#include "types.h"
#include "main/second_startup_screen.h"

class StaffrollAndEnd;

struct ProcessKind;

class Process;

// StaffrollScene: loads the staffroll files, creates the StaffrollAndEnd object and advances the sub screen and fade.
class StaffrollScene : public ScreenTransitionProcess {
public:
    StaffrollScene() {}
    virtual ~StaffrollScene() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 64 */ u8 pad_64[0x4];
};

extern u32 gStaffrollSceneGroupList[2];

extern u32 gStaffrollSceneSeqList[2];

extern ProcessKind gStaffrollSceneRecord;

Process *CreateStaffrollScene(void);
