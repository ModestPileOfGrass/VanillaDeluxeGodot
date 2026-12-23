#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov090/mushroom_drawers.h"

struct ProcessKindRecord;

class Process;

BOOL LoadPulsingMushroomFiles(void);

Process *CreatePulsingMushroom(void);

extern ProcessKindRecord gPulsingMushroomRecord;

class PulsingMushroom;

typedef BOOL (PulsingMushroom::*PulsingMushroomFn)();

extern const s32 gExtraWidthAmplitudes[];

// PulsingMushroom: kinoko is Japanese for mushroom, as in the I_kinoko_ashib_y.nsbtx texture file.
class PulsingMushroom : public ZIndexReactiveObject {
public:
    PulsingMushroom() {}
    virtual ~PulsingMushroom() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceHoldAfterQuiverNarrowed();
    BOOL AdvanceQuiverNarrowed();
    BOOL AdvanceHoldNarrowed();
    BOOL AdvanceNarrow();
    BOOL AdvanceHoldAfterQuiverWidened();
    BOOL AdvanceQuiverWidened();
    BOOL AdvanceHoldWidened();
    BOOL AdvanceWiden();
    void EnterStateByCyclePosition();
    void RefreshLinesAndRescaleRiders();
    void RescaleRiderDistances();
    void RefreshLines();
    BOOL IsOwnerReactiveObjectInSlideState(LineAttachment *lineAttachment);
    s32 ComputeExtraWidthAndSetCapThickness(u16 widthAngle);
    void AdvanceCurrentFunc(s32 funcArg);
    BOOL SetCurrentFunc(PulsingMushroomFn newFunc, s32 funcArg);

    /* 3f4 */ AngleLine mLines[3];
    /* 544 */ PulsingMushroomDrawer mDrawer;
    /* 6d8 */ Vector mUnk_6d8;
    /* 6e8 */ PulsingMushroomFn mCurrentFunc;
    /* 6f0 */ s32 mExtraWidthAmplitude;
    /* 6f4 */ s32 mExtraWidth;
    /* 6f8 */ s32 mDrawExtraWidth;
    /* 6fc */ s32 mPrevExtraWidth;
    /* 700 */ s32 mCapThicknessAmplitude;
    /* 704 */ s32 mHeight;
    /* 708 */ s16 mWidthAngle;
    /* 70a */ u16 mQuiverAngle;
    /* 70c */ s8 mCurrentFuncStep;
    /* 70d */ u8 mTimer;
    /* 70e */ u8 pad_70e[2];
};
