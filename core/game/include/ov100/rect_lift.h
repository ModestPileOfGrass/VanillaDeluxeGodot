#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "ov100/lift.h"

struct ProcessKindRecord;

class Process;

BOOL LoadRectLiftNsbmd(void);

Process *CreateRectLift(void);

BOOL LoadTriLiftNsbmd(void);

Process *CreateTriLift(void);

BOOL LoadSquareLiftNsbmd(void);

Process *CreateSquareLift(void);

BOOL LoadRLiftFilesAndResetNextZIndex(void);

Process *CreateRLift(void);

extern ProcessKindRecord gRectLiftRecord;

class Lift;

class RectLift : public Lift {
public:
    virtual ~RectLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 4a4 */ ModelRender mRectLiftNsbmd;
    /* 534 */ AngleLine mStopLines[4];
};
