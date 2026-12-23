#pragma once
#include "types.h"

// StopRecord: side offset, end distance, start distance and angle of one line; Lift also steps through them as stops.
struct StopRecord {
    /* 00 */ s32 mSideOffset;
    /* 04 */ s32 mEndDistance;
    /* 08 */ s32 mStartDistance;
    /* 0c */ s16 mAngle;
    /* 0e */ u8 pad_0e[2];
};

// StopTable: the records a LiftLineSet sets up its lines from and Lift steps through as stops, and their count.
struct StopTable {
    /* 00 */ const StopRecord *mRecords;
    /* 04 */ u8 mCount;
    /* 05 */ u8 pad_05[3];
};

class Lift;

extern const StopTable gLiftLineSetEmptyStopTable;

class KaitenWaku;

BOOL ResetNextZIndex(void);

void LoadIKaitenAmiNsbtx(void);

extern const StopTable gRectLiftStopTable;
extern const StopTable gTriLiftStopTable;
extern const StopTable gSquareLiftStopTable;
extern const StopRecord gRectLiftStopRecords[4];
extern const StopRecord gTriLiftStopRecords[3];
extern const StopRecord gSquareLiftStopRecords[4];
