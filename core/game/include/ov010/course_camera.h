#pragma once

#include "types.h"
#include "ov000/common.h"

class Vector;

class Process;

#define POINT_VALUE_FLAG_TABLE_INDEX_UNUSED 0xffff

struct PointValue {
    /* 00 */ u16 mFlagTableIndex;
    /* 02 */ u16 mX;
    /* 04 */ u16 mY;
    /* 06 */ u16 mValue;
};

struct CameraLevelParams {
    /* 00 */ s32 mHalfWidth;
    /* 04 */ s32 mHeightOffset;
    /* 08 */ s16 mTiltAngle;
    /* 0a */ s16 mUnk_0a;
};

Process *CreateCourseCamera(void);

void ApplyRectLighting(u32 rectId);
void ApplyRectLightingIfCurrentSlot(u32 slotIndex);
void SetLightAndMaterialFromTable(u32 tableIndex);

extern s32 gUnreadCameraInitFirst;
extern s32 gUnreadCameraInitSecond;
extern ProcessKind gCourseCameraRecord;
extern CameraLevelParams gCameraLevelParams[4];

class CourseCamera : public CameraPose {
public:
    virtual ~CourseCamera() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void SetOrthoProjection(s32 top, s32 bottom, s32 left, s32 right, s32 zoom);
    Vector ComputeWrappedPosition(s32 horizontal, s32 vertical, s32 depth);
    void AdvanceState();
    void SetState(s32 state);
    void AdvanceFollowState();
    void EnterFollowState();
    void AdvanceViewState();
    void NopHandler();

    /* 108 */ void (CourseCamera::*mStateFunc)();
    /* 110 */ Vector mFocusPos;
    /* 120 */ s32 mState;
    /* 124 */ s32 mEnterPending;
    /* 128 */ s32 mHalfWidth;
    /* 12c */ s32 mGoalHalfWidth;
    /* 130 */ s32 mTiltAngle;
    /* 134 */ u8 pad_134[0x4];
};

extern void (CourseCamera::*gCameraStateEnterFuncs[])();
extern void (CourseCamera::*gCameraStateAdvanceFuncs[])();
