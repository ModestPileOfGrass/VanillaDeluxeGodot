#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

class Process;

struct ProcessKindRecord;

struct PlatformVelocityRecord {
    /* 00 */ s32 mStartOffsetX;
    /* 04 */ s32 mStartOffsetY;
    /* 08 */ s32 mVelocityX;
    /* 0c */ s32 mVelocityY;
};

extern const PlatformVelocityRecord gPlatformVelocityRecords[];

Process *CreateStraightQuadPlatformCreator(void);

Process *CreateStraightQuadPlatform(void);

extern ProcessKindRecord gStraightQuadPlatformCreatorRecord;

struct PlatformCreationRecord {
    /* 00 */ u32 mCreationValue;
    /* 04 */ u8 mVelocityIndex;
    /* 05 */ u8 pad_05[3];
};

extern const PlatformCreationRecord gPlatformCreationRecords[];

class StraightQuadPlatformCreator : public ReactiveObject {
public:
    StraightQuadPlatformCreator() {}
    virtual ~StraightQuadPlatformCreator() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL AdvanceNormalState();

    /* 3f4 */ const PlatformCreationRecord *mCreationRecord;
    /* 3f8 */ u16 mTimer;
    /* 3fa */ u8 mIsEndIfOutOfBoundsSkipped;
    /* 3fb */ u8 pad_3fb[0x1];
};
