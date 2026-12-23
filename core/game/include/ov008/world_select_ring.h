#pragma once

#include "types.h"
#include "main/slot_players.h"
#include "main/model_render.h"

struct ProcessKindRecord;

extern ProcessKindRecord gWorldSelectRingRecord;

class Process;

Process *CreateWorldSelectRing(void);

#define WORLD_SELECT_RING_STATE_SELECTION 0

#define WORLD_SELECT_RING_STATE_SLIDE_OFFSET 1

class WorldSelectRing : public WorldObject {
public:
    virtual ~WorldSelectRing() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void AdvanceState();
    void SetState(s32 stateNumber);
    void AdvanceSlideOffsetAndSelectedIndex();
    void EnterSlideOffsetAndSelectedIndex();
    void AdvanceSelection();
    void NopEnterSelection();

    /* 120 */ ModelRender mWorldNsbmd[8];
    /* 5a0 */ void (WorldSelectRing::*mStateFunc)();
    /* 5a8 */ s32 mStateNumber;
    /* 5ac */ s32 mEnterPending;
    /* 5b0 */ s32 mTimer;
    /* 5b4 */ s32 mRadius;
    /* 5b8 */ s16 mAngle;
    /* 5ba */ u8 mIsSlideReversed;
    /* 5bb */ u8 mSelectedIndex;
};
