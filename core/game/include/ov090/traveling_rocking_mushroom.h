#pragma once

#include "types.h"
#include "ov010/tile_follower.h"
#include "ov090/rocking_mushroom.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

Process *CreateTravelingRockingMushroom(void);

extern ProcessKindRecord gTravelingRockingMushroomRecord;

class RockingMushroom;

class TravelingRockingMushroom;

typedef BOOL (TravelingRockingMushroom::*TravelingRockingMushroomFn)();

extern TravelingRockingMushroomFn gTravelingRockingMushroomHandler;
extern TravelingRockingMushroomFn gTravelFuncEntry;
extern const TileBoundsRecord gTravelingBounds;

class TravelingRockingMushroom : public RockingMushroom {
public:
    TravelingRockingMushroom() {}
    virtual ~TravelingRockingMushroom() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceTravel();
    BOOL AdvanceUntilRiddenThenTravel();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(TravelingRockingMushroomFn *newFuncEntry);

    /* 700 */ TravelingRockingMushroomFn *mCurrentFuncEntry;
    /* 704 */ TileFollower mTileFollower;
    /* 778 */ s32 mTargetSpeedByFacing[2];
    /* 780 */ s32 mSpeedMultiplier;
    /* 784 */ s32 mFollowsTiles;
    /* 788 */ u16 mInitialAngleAmplitude;
    /* 78a */ u16 mDoubledAngleAmplitude;
    /* 78c */ u16 mUnk_78c;
    /* 78e */ u16 mGrowingAngleAmplitude;
    /* 790 */ u8 mAmplitudeStep;
    /* 791 */ u8 mGrowingHeightAmplitudeInteger;
    /* 792 */ u8 mInitialHeightAmplitudeInteger;
    /* 793 */ u8 mIsPositiveHalf;
    /* 794 */ s8 mCurrentFuncStep;
    /* 795 */ u8 pad_795[3];
};
