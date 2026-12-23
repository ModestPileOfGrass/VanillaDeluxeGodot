#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct AngleLineRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadWMarutaNsbmd(void);

Process *CreateWMaruta(void);

BOOL LoadWaterCurrentFiles(void);

Process *CreateWaterCurrent(void);

Process *CreateThirdWaterCurrent(void);

Process *CreateSecondWaterCurrent(void);

Process *CreateFirstWaterCurrent(void);

extern ProcessKindRecord gWMarutaRecord;

// WMaruta: maruta is Japanese for a log.
class WMaruta : public ReactiveObject {
public:
    WMaruta() {}
    virtual ~WMaruta() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();

    /* 3f4 */ ModelRender mWMarutaNsbmd;
    /* 484 */ AngleLine mRiderLine;
    /* 4f4 */ s16 mSpeedSum;
    /* 4f6 */ u8 pad_4f6[2];
    /* 4f8 */ u8 mWasRidden;
    /* 4f9 */ u8 pad_4f9[3];
};

extern AngleLineRecord gWMarutaLineRecord;
