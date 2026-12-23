#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class SlotPlayer;

struct ProcessKindRecord;

extern ProcessKindRecord gHojiroCreatorRecord;

class Process;

BOOL LoadHojiroFilesWrapper();

Process *CreateHojiroCreator();

class HojiroCreator;

typedef BOOL (HojiroCreator::*HojiroCreatorFn)();

class HojiroCreator : public ReactiveObject {
public:
    HojiroCreator() {}
    virtual ~HojiroCreator() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    void RequestEndIfNoPlayerInZone();
    BOOL AdvanceCreateWhileInRect();
    void CreateChildPairWhenTimerEnds(SlotPlayer *player, s32 slotIndex);
    Process *CreateChildPairAtRightEdge(SlotPlayer *player);
    void CreateNextRemainingChild();
    BOOL IsInsideRect(SlotPlayer *slotPlayer);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(HojiroCreatorFn *newFuncEntry);

    /* 3f4 */ Vector mCreateBasePos;
    /* 404 */ HojiroCreatorFn *mCurrentFuncEntry;
    /* 408 */ u8 pad_408[8];
    /* 410 */ s32 mUnk_410;
    /* 414 */ s32 mUnk_414;
    /* 418 */ u16 mFirstCreateTimer;
    /* 41a */ u16 mSecondCreateTimer;
    /* 41c */ u16 mCreateCount;
    /* 41e */ u8 mPickedRow;
    /* 41f */ u8 mCreateRemaining;
    /* 420 */ u8 mRemainingOffsetYIndex;
    /* 421 */ u8 mUnk_421;
    /* 422 */ u8 mCreatePerSlot;
    /* 423 */ u8 mRectId;
    /* 424 */ u8 pad_424[2];
    /* 426 */ s8 mCurrentFuncStep;
    /* 427 */ u8 pad_427;
};

extern HojiroCreatorFn gHojiroCreatorInRectFuncEntry;
extern const s32 gSecondChildOffsetYByRow[3];
extern const s32 gRemainingOffsetYByIndex[3];
extern const s32 gRemainingOffsetXByIndex[3];
extern const s32 gChildStartYByRow[3];
extern const u16 gCreateTimerValues[8];
