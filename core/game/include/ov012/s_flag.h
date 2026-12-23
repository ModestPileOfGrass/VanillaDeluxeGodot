#pragma once

#include "types.h"
#include "main/model_render.h"
#include "main/slot_players.h"

struct ProcessKindRecord;

extern ProcessKindRecord gSFlagRecord;

class Process;

BOOL TryCreateSFlag(void);

BOOL LoadSFlagFiles(void);

Process *CreateSFlag(void);

class SFlag;

typedef BOOL (SFlag::*SFlagFn)(s32);

extern s32 gIsGoalPoleRunDone;

class SFlag : public WorldObject {
public:
    SFlag();
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual ~SFlag();

    BOOL AdvanceUntilPoleRunDoneThenRise(s32 funcArgument);
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(SFlagFn newFunc, s32 funcArgument);

    /* 120 */ ModelRenderAnimation mSFlagNsbmdAndNsbca;
    /* 1c8 */ SFlagFn mCurrentFunc;
    /* 1d0 */ SFlagFn mPrevFunc;
    /* 1d8 */ s32 mDrawOffsetY;
    /* 1dc */ s8 mCurrentFuncStep;
    /* 1dd */ u8 pad_1dd[0x3];
};
