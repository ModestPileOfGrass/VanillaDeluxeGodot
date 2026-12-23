#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/three_part_quad.h"

struct LoadedFile;

LoadedFile *LoadFileById(u32 fileId);

BOOL LoadFileAndResetNextZIndex(void);

class ZIndexReactiveObject : public ReactiveObject {
public:
    virtual ~ZIndexReactiveObject();
    virtual s32 TryInitOnCreate();
};

class ThreePartQuadObject : public ZIndexReactiveObject {
public:
    virtual ~ThreePartQuadObject();
    virtual s32 TryInitOnCreate();
    virtual BOOL TryCreateModelsOrLocateTexture();
    void SetScaleFull();
    void StartScaleShrink();
    void StartScaleWave();
    void AdvanceScale();
    void ResetScale();

    /* 3f4 */ ThreePartQuad mThreePartQuad;
    /* 428 */ s16 mScaleValue;
    /* 42a */ s16 mAmplitude;
    /* 42c */ u16 mWaveAngle;
    /* 42e */ u8 mScaleState;
    /* 42f */ u8 pad_42f;
};
