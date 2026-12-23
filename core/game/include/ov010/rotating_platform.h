#pragma once

#include "types.h"
#include "ov010/model_object.h"
#include "ov010/coin.h"

struct ProcessKindRecord;

extern ProcessKindRecord gRotatingPlatformRecord;

extern ProcessKindRecord gRotatingPlatformKind255Record;

extern ProcessKindRecord gRotatingPlatformKind256Record;

class ReactiveObject;

class Vector;

class RotatingPlatform;

struct BoundsRecord;

class Process;

class RotatingPlatform : public ModelObject {
public:
    static void RecordSlotAndStartTimer(RotatingPlatform *platform, ReactiveObject *otherObject);
    RotatingPlatform() {}
    virtual ~RotatingPlatform() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void SetRenderObjectCallback(NNSG3dSbcCallBackFunc callback);
    void SetCallbackUser(void *user);
    BOOL AdvanceMotion();
    void AdvanceNodeOffsetAndBounds();
    void AdvanceAngle();
    BOOL AdvanceAngleToTarget(s16 *anglePtr, s16 targetAngle, s16 angleStep);
    BOOL PlaceEachSlotObject();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(RotatingPlatformFn *newEntry);

    /* 4a0 */ Bounds mBounds;
    /* 50c */ BoundsRecord mBoundsRecord;
    /* 528 */ RotatingPlatformFn *mCurrentFuncEntry;
    /* 52c */ Vector mBoundsScale;
    /* 53c */ Vec3 mNodeTranslation;
    /* 548 */ s32 mAnglePerCallRamp;
    /* 54c */ s32 mNodeOffsetY;
    /* 550 */ s32 mAnglePerCall;
    /* 554 */ u8 mAngleToTargetPending;
    /* 555 */ s8 mRecordedSlots[2];
    /* 557 */ s8 mSlotTimers[2];
    /* 559 */ s8 mCurrentFuncStep;
    /* 55a */ u8 pad_55a[2];
};

struct LoadedFile;

class RotatingPlatformKind255 : public RotatingPlatform {
public:
    RotatingPlatformKind255() {}
    virtual ~RotatingPlatformKind255() {}
};

class RotatingPlatformKind256 : public RotatingPlatform {
public:
    RotatingPlatformKind256() {}
    virtual ~RotatingPlatformKind256() {}
};

void WriteNodeTranslation(NNSG3dRS *renderState);

BOOL LoadRotatingPlatformModel(void);

void NopRotatingPlatformBoundsCallback(void *platform, void *otherObject);

Process *CreateRotatingPlatformKind256(void);

Process *CreateRotatingPlatformKind255(void);

Process *CreateRotatingPlatform(void);

extern RotatingPlatformFn gRotatingPlatformDefaultFuncEntry;
