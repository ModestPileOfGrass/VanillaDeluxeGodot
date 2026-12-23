#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern const u16 gFlagTileRectTileValues[6];
extern ProcessKindRecord gFlagTileRectRecord;

class Process;

Process *CreateFlagTileRect(void);

class FlagTileRect;

typedef BOOL (FlagTileRect::*FlagTileRectFn)();

extern FlagTileRectFn gFlagTileRectTrackFlagFuncEntry;

class FlagTileRect : public ReactiveObject {
public:
    virtual ~FlagTileRect() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceTrackFlag();
    void RefreshTiles(s32 useTableValue, s32 skipEffects);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(FlagTileRectFn *newFuncEntry);

    /* 3f4 */ FlagTileRectFn *mCurrentFuncEntry;
    /* 3f8 */ u64 mPrevFlagBits;
    /* 400 */ u32 mColumnCount;
    /* 404 */ u32 mRowCount;
    /* 408 */ s32 mIsInverted;
    /* 40c */ u32 mTileIndex;
    /* 410 */ u32 mEndsAfterChange;
    /* 414 */ u32 mPattern;
    /* 418 */ u16 mIsFilled;
    /* 41a */ s8 mCurrentFuncStep;
};
