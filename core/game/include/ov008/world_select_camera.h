#pragma once

#include "types.h"
#include "ov000/common.h"

class FixedOrthographicCamera;

class WorldMapCamera;

struct ProcessKind;

extern ProcessKind gWorldSelectCameraRecord;

class WorldMapScene;

extern void (WorldMapScene::*gStateHandlerTable[])();

class ScriptedCursor;

extern void (ScriptedCursor::*gScriptedCursorEnterFuncs[])();
extern void (ScriptedCursor::*gScriptedCursorStateFuncs[])();

class WorldSelectCamera : public CameraPose {
public:
    virtual ~WorldSelectCamera() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void NopStateHandler();
    void NopEnterHandler();
    void SetState(s32 newState);
    void AdvanceState();

    /* 108 */ void (WorldSelectCamera::*mStateFunc)();
    /* 110 */ s32 mState;
    /* 114 */ s32 mEnterPending;
    /* 118 */ s32 mDistance;
    /* 11c */ s16 mPitchAngle;
    /* 11e */ u8 pad_11e[0x2];
};

extern void (WorldMapCamera::*gWorldMapCameraStateEnterFuncs[])();
extern void (WorldMapCamera::*gWorldMapCameraStateAdvanceFuncs[])();
extern void (FixedOrthographicCamera::*gFixedOrthographicCameraStateFuncs[])();
extern void (FixedOrthographicCamera::*gFixedOrthographicCameraEnterFuncs[])();
