#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

class ReactiveObject;

class PlaneVector;

struct ProcessKindRecord;

class Process;

class ModelObject : public ReactiveObject {
public:
    ModelObject() {}
    virtual ~ModelObject();
    virtual s32 DrawObject();
    virtual void NotifyBeforeDraw();
    virtual void RefreshNodePositionsAfterDraw();

    /* 3f4 */ ModelRender mModel;
    /* 484 */ PlaneVector mRotationOffset;
    /* 490 */ PlaneVector mDrawOffset;
    /* 49c */ u8 mUnk_49c;
    /* 49d */ u8 mAlpha;
    /* 49e */ u8 pad_49e[2];
};

Process *CreateSceneDriver(void);

extern ProcessKindRecord gSceneDriverRecord;

class SceneDriver : public WorldObject {
public:
    virtual ~SceneDriver() {}
    virtual s32 AdvanceOnExecute();
    virtual s32 DrawObject();
};
