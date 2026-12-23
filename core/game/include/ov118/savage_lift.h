#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadSavageLiftNsbmd(void);

Process *CreateSavageLift(void);

extern ProcessKindRecord gSavageLiftRecord;

class SavageLift;

typedef BOOL (SavageLift::*SavageLiftFn)(s32);

class SavageLift : public ReactiveObject {
public:
    SavageLift() {}
    virtual ~SavageLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void ClearLineFlagBits(s32 flagBits);
    void CombineLineFlags(s32 flagBits);
    void SetLineAngle(s32 angle);
    void InitAngleLine();
    void AdvanceCurrentFuncWithArgument();
    BOOL AdvanceStopped(s32 funcArgument);
    BOOL AdvanceWaitTimer(s32 waitFrames);
    BOOL AdvanceTiltWithSineHeight(s32 argument);
    BOOL AdvanceVelocityUntilDistance(s32 argument);
    BOOL AdvanceVelocityToZeroThenSineWave(s32 funcArgument);
    BOOL AdvanceLowerThenRise(s32 funcArgument);
    BOOL AdvanceUntilRidden(s32 funcArgument);
    BOOL IsRiddenByGroupOne();
    void SetCurrentFunc(SavageLiftFn newFunc, s32 argument);
    void AdvanceSequence();

    /* 3f4 */ ModelRender mSavageLiftNsbmd;
    /* 484 */ AngleLine mLine;
    /* 4f4 */ SavageLiftFn mCurrentFunc;
    /* 4fc */ s16 mCurrentFuncStep;
    /* 4fe */ s16 mSequenceTableIndex;
    /* 500 */ s32 mHomeY;
    /* 504 */ s32 mVelocityYPerFrame;
    /* 508 */ u8 mTiltsRemaining;
    /* 509 */ u8 pad_509;
    /* 50a */ s16 mWaitTimer;
    /* 50c */ u8 pad_50c[4];
    /* 510 */ s32 mTiltAnglePerFrame;
    /* 514 */ s32 mAmplitude;
    /* 518 */ s32 mAmplitudePerFrame;
    /* 51c */ s32 mSineAngle;
    /* 520 */ s32 mSineAnglePerFrame;
    /* 524 */ u8 pad_524[4];
};

struct SequenceTableEntry {
    /* 00 */ u8 mKind;
    /* 04 */ s32 mFuncArgument;
};

extern const SequenceTableEntry gSequenceTable[14];
