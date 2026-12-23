#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "ov010/three_part_quad.h"

struct AngleLineRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadMirroredLinePairFiles(void);

Process *CreateMirroredLinePair(void);

extern ProcessKindRecord gMirroredLinePairRecord;

class MirroredLinePair;

typedef void (MirroredLinePair::*MirroredLinePairFn)();

extern MirroredLinePairFn gMirroredLinePairStateEnterFuncs[6];
extern MirroredLinePairFn gMirroredLinePairStateAdvanceFuncs[6];
extern AngleLineRecord gMirroredLinePairLineRecords[2];

// Values of MirroredLinePair::mState.
#define LINE_PAIR_HOLD_AFTER_ADD_SPEED 0

#define LINE_PAIR_ANGLE_TOWARD_LIMIT 1

#define LINE_PAIR_SUBTRACT_SPEED_FROM_ANGLE 2

#define LINE_PAIR_HOLD_AFTER_SUBTRACT_SPEED 3

#define LINE_PAIR_ANGLE_TOWARD_ZERO 4

#define LINE_PAIR_ADD_SPEED_TO_ANGLE 5

// MirroredLinePair: two line records at the object angle and its negative, two three part quads drawn with flip bits 0
// and 1, and a six state table that moves the angle.
class MirroredLinePair : public ReactiveObject {
public:
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceTimerOrFlagCondition(s32 invertTimerResult);
    void MarkAttachedAndSetLineAngles();
    void AdvanceState();
    void SetState(s32 state);
    void AdvanceAddSpeedToAngle();
    void EnterAddSpeedToAngleState();
    void AdvanceAngleTowardZero();
    void NopEnterAngleTowardZeroState();
    void AdvanceHoldAfterSubtractSpeed();
    void EnterHoldAfterSubtractSpeedState();
    void AdvanceSubtractSpeedFromAngle();
    void EnterSpeedCyclesState();
    void AdvanceAngleTowardLimit();
    void NopStateHandler();
    void AdvanceHoldAfterAddSpeed();
    void EnterHoldAfterAddSpeedState();

    /* 3f4 */ AngleLine mLines[2];
    /* 4d4 */ ThreePartQuad mThreePartQuads[2];
    /* 53c */ MirroredLinePairFn mStateFunc;
    /* 544 */ s32 mState;
    /* 548 */ s32 mEnterPending;
    /* 54c */ s32 mTimer;
    /* 550 */ s32 mQuadXOffsets[2];
    /* 558 */ s32 mQuadLength;
    /* 55c */ s16 mAnglePerCall;
    /* 55e */ s16 mAngleSpeed;
    /* 560 */ s16 mSpeedAmplitude;
    /* 562 */ s16 mSpeedReductionPerCall;
    /* 564 */ s16 mAngleLimit;
    /* 566 */ u16 mCyclesRemaining;
    /* 568 */ u8 mIsFlagInverted;
    /* 569 */ u8 pad_569[3];
};
