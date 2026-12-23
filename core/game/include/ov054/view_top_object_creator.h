#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern const u16 gViewTopObjectKinds[2];
extern const u16 gViewTopOnceObjectKinds[2];
extern const s32 gViewTopOffsetXByIndex[3];
extern const s32 gViewTopOffsetXByCount[5];
extern ProcessKindRecord gViewTopObjectCreatorRecord;

class Process;

Process *CreateViewTopObjectCreator(void);

class SlotPlayer;

class ViewTopObjectCreator;

typedef BOOL (ViewTopObjectCreator::*ViewTopObjectCreatorFn)();

extern ViewTopObjectCreatorFn gViewTopOnceFuncEntry;
extern ViewTopObjectCreatorFn gViewTopInRectFuncEntry;

class ViewTopObjectCreator : public ReactiveObject {
public:
    virtual ~ViewTopObjectCreator() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    void RequestEndIfNoPlayerInZone();
    BOOL AdvanceCreateOnce();
    BOOL AdvanceCreateInRect();
    void StartCreatingFor(SlotPlayer *slotPlayer);
    void CreateObjectAtViewTop(s8 slotIndex);
    s32 GetEmptyChildIndex();
    BOOL IsInsideRect(SlotPlayer *slotPlayer);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(ViewTopObjectCreatorFn *newFuncEntry);
    static BOOL NopLoadFiles();

    /* 3f4 */ s32 mChildIds[8];
    /* 414 */ u16 mObjectKinds[2];
    /* 418 */ ViewTopObjectCreatorFn *mCurrentFuncEntry;
    /* 41c */ SlotPlayer *mPlayers[2];
    /* 424 */ u8 mKindIndex;
    /* 425 */ u8 mIsOneShot;
    /* 426 */ u8 mCreateRemaining[2];
    /* 428 */ u8 pad_428;
    /* 429 */ u8 mRectId;
    /* 42a */ s8 mCurrentFuncStep;
};
