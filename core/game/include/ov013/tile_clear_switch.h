#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gTileClearSwitchRecord;

class Vector;

// mKind values that select the clearing in AdvanceClearTilesAndCameraByStep: 8 is also stored when no marker object was
// found.
#define TILE_CLEAR_SWITCH_KIND_COLUMN_FIRST 6

#define TILE_CLEAR_SWITCH_KIND_COLUMN_SECOND 7

#define TILE_CLEAR_SWITCH_KIND_ROW_RIGHT 8

// Values of mStep in AdvanceClearTilesAndCameraByStep. The steps that count mStepTimer down (START_CLEARING,
// CLEAR_TILE_COLUMN, ZOOM, SET_END_FLAG, SET_PLACEMENT, CLEAR_ROW_RIGHT) name what they do when it reaches 0.
#define TILE_CLEAR_SWITCH_CLEAR_LEFTWARD_ROW 0

#define TILE_CLEAR_SWITCH_ZOOM_AT_DEFEAT 1

#define TILE_CLEAR_SWITCH_BRANCH_ON_END_FLAG 2

#define TILE_CLEAR_SWITCH_START_CLEARING 3

#define TILE_CLEAR_SWITCH_CLEAR_TILE_COLUMN 4

#define TILE_CLEAR_SWITCH_SET_END_FLAG 5

#define TILE_CLEAR_SWITCH_UNTIL_VIEW_NEAR_GOAL 6

#define TILE_CLEAR_SWITCH_UNTIL_VIEW_CLOSER 7

#define TILE_CLEAR_SWITCH_STORE_SCROLL_LIMITS 8

#define TILE_CLEAR_SWITCH_UNTIL_END_FLAG_SET 10

#define TILE_CLEAR_SWITCH_DONE 20

#define TILE_CLEAR_SWITCH_UNTIL_END_FLAG_CLEARED 30

#define TILE_CLEAR_SWITCH_IDLE_AFTER_REQUEST 52

#define TILE_CLEAR_SWITCH_SET_PLACEMENT 31

#define TILE_CLEAR_SWITCH_ZOOM 40

#define TILE_CLEAR_SWITCH_CLEAR_ROW_RIGHT 50

#define TILE_CLEAR_SWITCH_REQUEST_PEACH_ADVANCE 51

class TileClearSwitch : public ReactiveObject {
public:
    TileClearSwitch() {}
    virtual ~TileClearSwitch() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceContactThenEnterClear(s32 handlerArg);
    BOOL AdvanceReadKindUntilContact(s32 handlerArg);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL AdvanceClearTilesAndCameraByStep(s32 handlerArg);
    void ClearTileRowRight();
    BOOL ClearNextTileDown(u32 clearTotal);

    /* 3f4 */ Bounds mBounds;
    /* 460 */ Vector mLeftwardClearPos;
    /* 470 */ Vector mClearPos;
    /* 480 */ u32 mFoundParam;
    /* 484 */ u32 mUnk_484;
    /* 488 */ s32 mKind;
    /* 48c */ s32 mCameraGoalX;
    /* 490 */ s32 mStepTimer;
    /* 494 */ s32 mUnk_494;
    /* 498 */ BOOL (TileClearSwitch::*mCurrentFunc)(s32);
    BOOL SetCurrentFunc(BOOL (TileClearSwitch::*newFunc)(s32), s32 funcArgument);
    /* 4a0 */ s16 mCurrentFuncStep;
    /* 4a2 */ s16 mStep;
    /* 4a4 */ u16 mFlagIndex;
    /* 4a6 */ u16 mUnk_4a6;
    /* 4a8 */ u16 mTimerEndCount;
    /* 4aa */ u16 mTimer;
    /* 4ac */ u16 mTilesCleared;
    /* 4ae */ u16 mIsContacted;
    /* 4b0 */ u8 mIsLeftwardRowAtOwnPos;
    /* 4b1 */ u8 pad_4b1[3];
};

void NopTileClearSwitchSideContact(void *callbackArg);

void NopTileClearSwitchUndersideContact(void *callbackArg);

void FlagContacted(TileClearSwitch *owner, ReactiveObject *other);

Process *CreateTileClearSwitch();

extern const u16 gDrawEntryIndices[];
