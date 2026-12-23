#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadWRiftFiles(void);

Process *CreateWRift(void);

extern ProcessKindRecord gWRiftRecord;

class WRift;

typedef BOOL (WRift::*WRiftFn)(s32);

extern const u16 gWRiftTiltAngleLimits[4];

// WRift: the stem of the file W_rift.nsbmd, the model of this object that is drawn rotated by its tilt angle.
class WRift : public ReactiveObject {
public:
    WRift() {}
    virtual ~WRift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void WriteLeftAndRightX(s32 *leftX, s32 *rightX);
    BOOL AdvanceTiltState(s32 funcArgument);
    void UpdateOffsetAndPosY();
    void DecayOffsetSpeedAndOffsetTowardZero();
    void DecayAngleSpeedAndTiltTowardZero();
    void UpdateAccelerationsFromRiders();
    s32 ComputeRestoringAcceleration();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(WRiftFn newFunc, s32 funcArgument);

    /* 3f4 */ WRiftFn mCurrentFunc;
// Slot 0 is the W_kusari model, slot 1 the W_rift model.
    /* 3fc */ ModelRender mModels[2];
    /* 51c */ AngleLine mLine;
    /* 58c */ s32 mHomeY;
    /* 590 */ s32 mOffsetY;
    /* 594 */ s32 mOffsetSpeedY;
    /* 598 */ s32 mOffsetAccelerationY;
    /* 59c */ s16 mTiltAngle;
    /* 59e */ u16 mTiltAngleLimit;
    /* 5a0 */ s8 mCurrentFuncStep;
    /* 5a1 */ s8 mAngleAcceleration;
    /* 5a2 */ s8 mAngleSpeed;
    /* 5a3 */ u8 pad_5a3;
};
