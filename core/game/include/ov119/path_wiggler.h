#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/path_progress_tracker.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

extern ProcessKindRecord gPathWigglerRecord;

class Process;

BOOL LoadPathWigglerFiles(void);

Process *CreatePathWiggler(void);

extern const u32 gSegmentModelFileIds[5];
extern const s32 gSegmentSpacing[5];
extern const s32 gSegmentExtent[5];
extern const u8 gWaveTimerStart[4];
extern const s8 gNoGravityTimerByWaveKind[4];
extern const s16 gWaveAnglePerFrame[4];
extern const s16 gVelocityYByWaveKind[4];
extern const s16 gPathWigglerJumpSpeedByWaveKind[4];
extern const s32 gWaveAmplitude[4];
extern const ColliderParams gSegmentColliderParams;

BOOL ApplySegmentShiftToObject(Collider *segmentCollider, Collider *otherCollider);

class PathWiggler : public ReactiveObject {
public:
    PathWiggler() {}
    virtual ~PathWiggler();
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    s32 GetNegatedY(s32 x);
    BOOL IsSegmentOutOfBounds(s32 segmentIndex);

    /* 3f4 */ PathFollower mPathFollower;
    /* 424 */ Vector mPathPos;
    /* 434 */ s16 mWaveAngle;
    /* 436 */ s16 mWaveAnglePerFrame;
    /* 438 */ u16 mHistoryIndex;
    /* 43a */ u8 pad_43a[2];
    /* 43c */ u8 mWaveKind;
    /* 43d */ u8 mWaveCount;
    /* 43e */ u8 mPathPointKind;
    /* 43f */ u8 mWaitTimer;
    /* 440 */ ModelRenderAnimation mTHeadNsbmdAndTHanachanHeadNsbca;
    /* 4e8 */ ModelRender mSegmentModels[4];
    /* 728 */ AnimationHolder mTHanachanNsbtp;
    /* 754 */ u8 pad_754[0x83c - 0x754];
    /* 83c */ Vector mSegmentPos[29];
    /* a0c */ Vector mPrevSegmentPos[29];
    /* bdc */ CircleLine mRiderCarryLines[30];
    /* 1c44 */ Collider mSegmentColliders[29];
    /* 3034 */ Vector mSegmentOffset[29];
    /* 3204 */ s16 mHeightHistory[232];
    /* 33d4 */ u8 mKindHistory[232];
    /* 34bc */ u8 mSegmentOutOfBounds[29];
    /* 34d9 */ u8 mPrevSegmentOutOfBounds[29];
    /* 34f6 */ u8 mSegmentHidden[29];
    /* 3513 */ u8 mSegmentWaveCount[29];
    /* 3530 */ u8 mSegmentKind[29];
    /* 354d */ u8 pad_354d[0x356c - 0x354d];
};
