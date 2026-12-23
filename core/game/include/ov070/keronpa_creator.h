#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class SlotPlayer;

struct ProcessKindRecord;

class Process;

BOOL LoadKeronpaFilesWrapper(void);

Process *CreateKeronpaCreator(void);

BOOL LoadKeronpaAndKeronpaBodyFiles(void);

extern ProcessKindRecord gKeronpaCreatorRecord;

class Keronpa;

class KeronpaCreator;

typedef BOOL (KeronpaCreator::*KeronpaCreatorFn)(s32);

// KeronpaCreator: creates kind 0x6c (Keronpa) at the right edge of the view while the slot object is in its rect.
class KeronpaCreator : public ReactiveObject {
public:
    virtual ~KeronpaCreator() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    BOOL AdvanceCreateWhileInRect(s32 funcArgument);
    s32 CreateChildAtRightEdge(SlotPlayer *slotObject);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(KeronpaCreatorFn newFunc, s32 funcArgument);

    /* 3f4 */ KeronpaCreatorFn mCurrentFunc;
    /* 3fc */ s32 mChildId;
    /* 400 */ u16 mCreateTimer;
    /* 402 */ s8 mCurrentFuncStep;
    /* 403 */ u8 mRectId;
};
