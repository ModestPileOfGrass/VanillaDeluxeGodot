#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class SlotPlayer;

struct ProcessKindRecord;

class Process;

BOOL LoadPukupukuFilesWrapper(void);

Process *CreatePukupukuCreator(void);

extern ProcessKindRecord gPukupukuCreatorRecord;

class Pukupuku;

class PukupukuCreator;

typedef BOOL (PukupukuCreator::*PukupukuCreatorFn)();

// PukupukuCreator: not visible; it creates objects of kind 0x1c (Pukupuku) outside the views of the player slots.
// It creates, or starts a run of creations, only when a player is inside the zone rectangle of its creation word.
class PukupukuCreator : public ReactiveObject {
public:
    PukupukuCreator() {}
    virtual ~PukupukuCreator() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    void RequestEndIfNoPlayerInZone();
    BOOL AdvanceCreateRuns();
    void AddPlayerTravelInRect();
    void CreateChildAtFacingEdge(SlotPlayer *player, SlotPlayer *otherPlayer, u8 offsetIndex);
    void CreateNextRunChild(SlotPlayer *player);
    BOOL AdvanceCreateWhileInRect();
    s32 FindEmptyChildIndexAndClearEnded();
    void CreateChildAtRightEdge(SlotPlayer *player, s32 childIndex);
    BOOL IsInsideRect(SlotPlayer *player);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(PukupukuCreatorFn *newFuncEntry);

    /* 3f4 */ s32 mChildIds[2];
    /* 3fc */ PukupukuCreatorFn *mCurrentFuncEntry;
    /* 400 */ Vector mPrevFirstPlayerPos;
    /* 410 */ Vector mPrevSecondPlayerPos;
    /* 420 */ s32 mTravelDistance;
    /* 424 */ u8 pad_424[4];
    /* 428 */ u16 mCreateRemaining;
    /* 42a */ u16 mUsedThirdPickMask;
    /* 42c */ u16 mRunParity;
    /* 42e */ u16 mUsedColumnMask;
    /* 430 */ u16 mUsedRowMask;
    /* 432 */ u16 mTimer;
    /* 434 */ u16 mRunCount;
    /* 436 */ u16 mLastCreateTimer;
    /* 438 */ u8 mPrevRow;
    /* 439 */ u8 mHeightKind;
    /* 43a */ u8 mRectId;
    /* 43b */ u8 mChildKind;
    /* 43c */ s8 mCurrentFuncStep;
    /* 43d */ u8 pad_43d[3];
};

extern const u8 gPukupukuCreatorChildKinds[];
extern const u16 gPukupukuCreatorLastCreateTimers[];
extern const u32 gPukupukuCreatorCreateYOffsets[];
extern PukupukuCreatorFn gPukupukuCreatorInRectFuncEntry;
extern PukupukuCreatorFn gPukupukuCreatorRunsFuncEntry;
