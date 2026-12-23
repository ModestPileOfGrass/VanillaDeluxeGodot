#pragma once

#include "types.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "ov100/lift.h"

struct ProcessKindRecord;

extern ProcessKindRecord gSquareLiftRecord;

class Lift;

class SquareLift : public Lift {
public:
    virtual ~SquareLift() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();

    /* 4a4 */ ModelRender mSquareLiftNsbmd;
    /* 534 */ AngleLine mStopLines[4];
};
