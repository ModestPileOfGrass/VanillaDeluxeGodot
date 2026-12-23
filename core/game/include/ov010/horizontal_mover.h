#pragma once

#include "types.h"
#include "ov010/nine_part_quad_object.h"

struct ProcessKindRecord;

extern ProcessKindRecord gHorizontalMoverKind166Record;

extern ProcessKindRecord gHorizontalMoverRecord;

struct BoundsRect;

class ReactiveObject;

class Process;

class VerticalMover;

typedef BOOL (VerticalMover::*VerticalMoverFn)(s32);

class HorizontalMover;

typedef BOOL (HorizontalMover::*HorizontalMoverBoolS32ArgFn)(s32);

typedef void (HorizontalMover::*HorizontalMoverVoidNoArgFn)();

class SlotPlayer;

class HorizontalMover : public NinePartQuadObject {
public:
    static void ResolveSideContact(HorizontalMover *mover, SlotPlayer *other);
    static void ResolveUndersideContact(HorizontalMover *mover, ReactiveObject *other);
    static void ResolveTopContact(HorizontalMover *mover, ReactiveObject *other);
    HorizontalMover() {}
    virtual ~HorizontalMover() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    BOOL AdvanceMovingState(s32 funcArgument);
    BOOL AdvanceHiddenState(s32 funcArgument);
    void FlushAndDraw();
    void NopDraw();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(HorizontalMoverBoolS32ArgFn newFunc, s32 funcArgument);
    HorizontalMoverVoidNoArgFn GetFlushAndDrawFromAdvanceMovingStateAndTryInitOnCreate();

    /* 4bc */ HorizontalMoverBoolS32ArgFn mCurrentFunc;
    /* 4c4 */ HorizontalMoverVoidNoArgFn mDrawFunc;
    /* 4cc */ Bounds mBounds;
    /* 538 */ BoundsRect mOverlapBox;
    /* 548 */ s32 mBoundsLength;
    /* 54c */ s32 mOffsetX;
    /* 550 */ s32 mLimitOffsetXs[2];
    /* 558 */ s32 mHalfLength;
    /* 55c */ s32 mFlagGated;
    /* 560 */ s16 mMaxSpeed;
    /* 562 */ s16 mVelocityX;
    /* 564 */ s8 mCurrentFuncStep;
    /* 565 */ u8 mStartLimitIndex;
    /* 566 */ u8 pad_566[2];
};

class KoopaTroopa;

typedef BOOL (KoopaTroopa::*KoopaTroopaFn)();

class Collider;

Process *CreateHorizontalMover(void);

Process *CreateHorizontalMoverKind166(void);

extern const s16 gHorizontalMoverMaxSpeeds[2];
