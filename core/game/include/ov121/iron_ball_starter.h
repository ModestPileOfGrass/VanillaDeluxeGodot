#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class Process;

Process *CreateIronBallStarter(void);

extern ProcessKindRecord gIronBallStarterRecord;

class IronBallStarter : public ReactiveObject {
public:
    virtual ~IronBallStarter() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual void NotifyEndRequested();
    virtual BOOL AdvanceNormalState();

    /* 3f4 */ u8 pad_3f4[0x4];
};
