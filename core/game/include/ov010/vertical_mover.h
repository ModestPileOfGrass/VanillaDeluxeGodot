#pragma once

#include "types.h"
#include "ov010/bounded_nine_part_quad_object.h"
#include "ov010/horizontal_mover.h"

struct ProcessKindRecord;

extern ProcessKindRecord gKindRecord165;

class ReactiveObject;

class SlotPlayer;

class VerticalMover;

class BoundedNinePartQuadObject;

class Process;

class VerticalMover : public BoundedNinePartQuadObject {
public:
    static void ResolveSideContact(VerticalMover *mover, ReactiveObject *other);
    static void ResolveUndersideContact(VerticalMover *mover, SlotPlayer *other);
    static void ResolveTopContact(VerticalMover *mover, SlotPlayer *other);
    VerticalMover() {}
    virtual ~VerticalMover() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceMovingState(s32 funcArgument);
    BOOL AdvanceHiddenState(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(VerticalMoverFn newFunc, s32 funcArgument);

    /* 534 */ VerticalMoverFn mCurrentFunc;
    /* 53c */ s32 mLimitYs[2];
    /* 544 */ s32 mHomeY;
    /* 548 */ s32 mFlagGated;
    /* 54c */ s16 mMaxSpeed;
    /* 54e */ s8 mCurrentFuncStep;
    /* 54f */ u8 mLimitIndex;
    /* 550 */ u8 mStartLimitIndex;
    /* 551 */ u8 pad_551[3];
};

Process *CreateVerticalMover(void);

extern const s16 gVerticalMoverMaxSpeeds[2];
