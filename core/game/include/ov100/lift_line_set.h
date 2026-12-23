#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/tile_follower.h"

class AngleLine;
struct StopTable;

class Lift;

// LiftLineSet: the parent of Lift; one line per StopTable record, turned with the object, and the riders on them.
class LiftLineSet : public ReactiveObject {
public:
    virtual ~LiftLineSet();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL AdvanceNormalState();
    SlotPlayer **UpdateRiders();
    void ClearLinesPointer();
    void SetupFromTable(const StopTable *table, AngleLine *line);

    /* 3f4 */ TileFollower mTileFollower;
    /* 468 */ const StopTable *mTable;
    /* 46c */ AngleLine *mLines;
    /* 470 */ SlotPlayer *mRiders[2];
    /* 478 */ u8 mRemoveFromListPending;
    /* 479 */ u8 mIsActive;
    /* 47a */ u8 pad_47a[2];
};
