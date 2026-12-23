#pragma once

#include "types.h"
#include "ov000/camera_process.h"
#include "main/file_slot.h"

struct ProcessKind;

extern ProcessKind gOrthographicCameraRecord;

class Process;

Process *CreateOrthographicCamera(void);

class LookAtCameraProcess : public CameraProcess {
public:
    virtual ~LookAtCameraProcess() {}

    /* cc */ Vector mCamTarget;
    /* dc */ Vector mCamPos;
    /* ec */ Vector mCamUp;
    /* fc */ Rotation mRotation;
};

class OrthographicCamera : public LookAtCameraProcess {
public:
    virtual ~OrthographicCamera() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void SetOrthoProjection(s32 top, s32 bottom, s32 left, s32 right);
};
