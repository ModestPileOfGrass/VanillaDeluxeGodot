#pragma once

#include "types.h"
#include "main/slot_players.h"

struct ProcessKindRecord;

extern ProcessKindRecord gCountdownTimerRecord;

class Process;

Process *CreateCountdownTimer(void);

class CountdownTimer : public ExecuteGatedObject {
public:
    virtual ~CountdownTimer() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();

    /* 121 */ u8 pad_121[7];
    /* 128 */ u16 mTimer;
    /* 12a */ u8 pad_12a[0x2];
};
