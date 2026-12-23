#pragma once

#include "types.h"
#include "main/file_slot.h"

class Kinoji;

struct ProcessKindRecord;

extern ProcessKindRecord gKinojiRecord;

class Process;

BOOL LoadKinojiFiles(void);

void ResetTitleKinoji(Kinoji *kinoji);

Process *CreateKinoji(void);

void AddCosineScaledToValue(s32 *value, s32 factor, s16 angle);
void AddSineScaledToValue(s32 *value, s32 factor, s16 angle);

class KinojiEntry;

class Kinoji;

extern Kinoji *gKinoji;

typedef void (KinojiEntry::*KinojiEntryFn)();

extern KinojiEntryFn gKinojiEntryStateHandlers[];

typedef struct KinojiEntryTableRow {
    /* 00 */ u8 mStartX;
    /* 01 */ u8 pad_01;
    /* 02 */ s16 mStartY;
    /* 04 */ u8 mTargetX;
    /* 05 */ u8 pad_05;
    /* 06 */ s16 mLandingY;
    /* 08 */ s8 mSpeedPercent;
    /* 09 */ u8 pad_09;
} KinojiEntryTableRow;

extern const KinojiEntryTableRow gKinojiEntryTable[];

#define KINOJI_ENTRY_MOTION_KIND_VERTICAL_ONLY 0

#define KINOJI_ENTRY_MOTION_KIND_COSINE_X 1

#define KINOJI_ENTRY_MOTION_KIND_SINE_X_COSINE_Y 2

#define KINOJI_ENTRY_MOTION_KIND_SINE_X 3

#define KINOJI_ENTRY_MOTION_KIND_SINE_X_SWAY 4

#define KINOJI_ENTRY_MOTION_KIND_TOWARD_POINT 5

class KinojiEntry {
public:
    KinojiEntry();
    ~KinojiEntry();
    void InitFromTable(s32 tableIndex);
    void ClampPosYToArea();
    void ClampPosX();
    void StartRandomMotion(s32 motionKind, s32 otherMotionKind, s32 linearCoefficient, u8 pickDirection);
    void StartMotion(s32 motionKind, s32 linearCoefficient);
    BOOL AdvanceVerticalMotion();
    s16 ComputeAngleToPoint(Vector *fromPoint, Vector *toPoint);
    void AdvanceTowardPoint();
    void AdvanceRandomMotion();
    void AdvanceJumpToTarget();
    void StartJumpAfterFrames();
    void AdvanceState();

    /* 00 */ u8 mState;
    /* 01 */ u8 mTableIndex;
    /* 02 */ u16 mWaitLimit;
    /* 04 */ s16 mAngle;
    /* 06 */ s16 mAngleZ;
    /* 08 */ s16 mAngleZTarget;
    /* 0a */ s16 mTargetAngle;
    /* 0c */ u8 mMotionKind;
    /* 0d */ s8 mDirectionSign;
    /* 0e */ u8 pad_0e[2];
    /* 10 */ s32 mWaitFrames;
    /* 14 */ s32 mMotionFrames;
    /* 18 */ s32 mScale;
    /* 1c */ s32 mMotionLinearCoefficient;
    /* 20 */ s32 mLandingY;
    /* 24 */ s32 mMotionQuadraticCoefficient;
    /* 28 */ Vector mPos;
};
