#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadSwingNsbmd(void);

Process *CreateSwing(void);

extern ProcessKindRecord gSwingRecord;

class Swing : public ReactiveObject {
public:
    virtual ~Swing() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();

    /* 3f4 */ ModelRender mSwingNsbmd;
    /* 484 */ AngleLine mLine;
    /* 4f4 */ s32 mAngleAmplitude;
    /* 4f8 */ u16 mWaveAngle;
    /* 4fa */ u16 mWaveAnglePerCall;
};
