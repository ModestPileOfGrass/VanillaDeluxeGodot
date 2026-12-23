#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class SlotPlayer;

struct ProcessKindRecord;

extern ProcessKindRecord gGasagosoCreatorRecord;

class Process;

class GasagosoCreator;

typedef BOOL (GasagosoCreator::*GasagosoCreatorFn)();

class GasagosoCreator : public ReactiveObject {
public:
    virtual ~GasagosoCreator() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    void RequestEndIfNoPlayerInZone();
    BOOL AdvanceCreateWhileInRect();
    void CreateChildPairWhenTimerEnds(SlotPlayer *player, s32 isSecondTimer);
    Process *CreateChildPairNearPlayer(SlotPlayer *player);
    BOOL IsInsideRect(SlotPlayer *slotPlayer);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(GasagosoCreatorFn *newFuncEntry);

    /* 3f4 */ Vector mUnk_3f4;
    /* 404 */ GasagosoCreatorFn *mCurrentFuncEntry;
    /* 408 */ u16 mFirstCreateTimer;
    /* 40a */ u16 mSecondCreateTimer;
    /* 40c */ u16 mCreateCount;
    /* 40e */ u8 pad_40e;
    /* 40f */ u8 mIsSecondTimerUsed;
    /* 410 */ u8 mRectId;
    /* 411 */ u8 pad_411[2];
    /* 413 */ s8 mCurrentFuncStep;
};

extern const s32 gGasagosoCreatorSecondChildY[4];
extern const s32 gGasagosoCreatorFirstChildY[4];
extern const u16 gGasagosoCreatorCreateTimers[8];
extern GasagosoCreatorFn gGasagosoCreatorInRectFuncEntry;
