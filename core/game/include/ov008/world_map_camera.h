#pragma once

#include "types.h"
#include "ov000/common.h"

class Vector;

struct ProcessKind;

extern ProcessKind gWorldMapCameraRecord;

class Process;

class WorldMap;

class WorldMapScene;

class WorldMapCamera;

extern s32 gWorldMapCameraShakeDirections[8][2];
extern s32 gSineByDegree[450];

Process *CreateWorldMapCamera(void);

void CreateBuildingEmitter(WorldMap *worldMap, s32 buildingIndex);

BOOL LoadWorldMapFiles(void);

void SetNodeKindFromNode(WorldMap *unusedArgument, s32 nodeIndex);

#define WORLD_MAP_CAMERA_STATE_FOLLOW_SCROLL 0

class WorldMapCamera : public CameraPose {
public:
    virtual ~WorldMapCamera() {}
    virtual s32 TryInitOnCreate();
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
    void AdvanceState();
    void SetState(s32 state);
    void AdvanceEaseToView();
    void EnterToggleViewState();
    void AdvanceFollowScrollTarget();
    void NopHandler();

    /* 108 */ void (WorldMapCamera::*mStateFunc)();
    /* 110 */ s32 mState;
    /* 114 */ s32 mEnterPending;
    /* 118 */ Vector mViewOffset;
    /* 128 */ Vector mLightDirection;
    /* 138 */ Vector mTargetPos;
    /* 148 */ s32 mViewIndex;
    /* 14c */ s32 mAngleDegrees;
    /* 150 */ s32 mTargetMinHorizontal;
    /* 154 */ s32 mTargetMaxHorizontal;
    /* 158 */ u8 pad_158[0xc];
    /* 164 */ s32 mEaseFrames;
};
