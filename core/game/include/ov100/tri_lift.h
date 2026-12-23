#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "ov100/lift.h"

struct ProcessKindRecord;

extern ProcessKindRecord gTriLiftRecord;

class Lift;

class TriLift : public Lift {
public:
    virtual ~TriLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 4a4 */ ModelRender mTriLiftNsbmd;
    /* 534 */ AngleLine mStopLines[3];
};
