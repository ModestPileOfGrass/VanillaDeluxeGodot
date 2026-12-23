#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"
#include "ov010/path_progress_tracker.h"

struct ProcessKindRecord;

extern ProcessKindRecord gCheckpointFlagOffsetYRecord;
extern ProcessKindRecord gCheckpointFlagOffsetXRecord;

class Process;

class CheckpointFlag;

class EfWater;

BOOL LoadSFlagNsbmdAndNsbca(void);

Process *CreateCheckpointFlagOffsetY(void);

Process *CreateCheckpointFlag(void);

class CheckpointFlagFlight {
public:
    CheckpointFlagFlight();
    void DrawModel();
    BOOL AdvanceFlight();

    /* 00 */ ModelRenderAnimation *mModel;
    /* 04 */ TargetPath mPath;
    /* 30 */ Vector mViewPos;
    /* 40 */ Vector mScale;
    /* 50 */ s32 mFollowTimer;
    /* 54 */ u16 mAngleZ;
    /* 56 */ u8 mIsVisible;
    /* 57 */ u8 pad_57;
    /* 58 */ u8 mIsShrinking;
    /* 59 */ u8 pad_59[3];
};

class CheckpointFlag;

class CheckpointFlag : public ReactiveObject {
public:
    virtual ~CheckpointFlag() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL IsPlayerOnOtherSide();

    /* 3f4 */ ModelRenderAnimation mSFlagNsbmdAndNsbca;
    /* 49c */ PathProgressTracker mPathProgressTracker;
    /* 4bc */ CheckpointFlagFlight mFlight;
    /* 518 */ u8 mInitialSide;
    /* 519 */ u8 mIsReached;
};
