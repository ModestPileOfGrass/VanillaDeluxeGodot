#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

struct WaveSegmentSigns {
    /* 0 */ s8 mSpeedSign;
    /* 1 */ s8 mOffsetSign;
};

extern const WaveSegmentSigns gWaveSegmentSigns[6];
extern ProcessKindRecord gQuadSurfaceRecord;
extern ProcessKindRecord gPoisonSurfaceRecord;
extern ProcessKindRecord gWaterSurfaceRecord;
extern ProcessKindRecord gLavaSurfaceRecord;

class Process;

class Surface;

BOOL LoadPoisonSurfaceFiles(void);

BOOL LoadQuadSurfaceFiles(void);

BOOL LoadLavaSurfaceFiles(void);

BOOL LoadWaterSurfaceFiles(void);

Process *CreatePoisonSurface(void);

Process *CreateQuadSurface(void);

Process *CreateLavaSurface(void);

Process *CreateSurface(void);

class Surface;

typedef void (Surface::*SurfaceFn)();

typedef struct SurfaceStateEntry {
    /* 00 */ SurfaceFn mEnterFunc;
    /* 08 */ SurfaceFn mHandlerFunc;
    /* 10 */ SurfaceFn mExitFunc;
} SurfaceStateEntry;

extern SurfaceStateEntry gStateEntries[];

// Surface: its kinds load mizu (water), yougan (lava) and dokunuma (poison) texture files, and the quad kind loads the
// junglekusa texture file.
#define SURFACE_STATE_MOVE_BY_FLAGS 0

#define SURFACE_STATE_MOVE_CLAMPED_TO_VIEW 1

#define SURFACE_STATE_WAVE 2

class Surface : public ReactiveObject {
public:
    Surface();
    virtual ~Surface() {}
    virtual s32 TryInitOnCreate();
    virtual BOOL TryPassExecuteGate();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    void AdvanceMoveClampedToView();
    BOOL TryInitQuad();
    BOOL TryInitPoison();
    BOOL TryInitLava();
    BOOL TryInitWater();
    void InitSurface();
    void DrawIfSetAndNotBelowBound();
    void DrawQuadIfInRange();
    BOOL SetDrawFunc(SurfaceFn drawFunc);
    void UpdateHorizontalPos();
    void AdvanceState();
    BOOL SetState(s32 stateNumber);
    void AdvanceWave();
    void RefreshHoldFrameCounts();
    void AdvanceMoveByFlags();
    void DrawByDrawFunc();

    /* 3f4 */ u8 pad_3f4[4];
    /* 3f8 */ TextureHolder mTextureAnimation;
    /* 400 */ SurfaceFn mDrawFunc;
    /* 408 */ SurfaceStateEntry *mStateEntry;
    /* 40c */ Vector mOffsetPosition;
    /* 41c */ u32 mTexImageParam;
    /* 420 */ u32 mTexPlttBase;
    /* 424 */ u32 mFirstEmitterHandle;
    /* 428 */ u32 mSecondEmitterHandle;
    /* 42c */ s32 mSpeedPerCall;
    /* 430 */ s32 mOffsetY;
    /* 434 */ s32 mAlpha;
    /* 438 */ s32 mPrevReferenceX;
    /* 43c */ s32 mSurfaceDrop;
    /* 440 */ s32 mViewLeft;
    /* 444 */ s32 mTextureScroll;
    /* 448 */ s16 mStep;
    /* 44a */ u8 pad_44a[2];
    /* 44c */ s32 mWaveCycleIndex;
    /* 450 */ s32 mAmplitude;
    /* 454 */ s32 mWaveSpeed;
    /* 458 */ s32 mOffsetLimit;
    /* 45c */ s32 mPrevViewLeft;
    /* 460 */ u64 mFirstFlagBit;
    /* 468 */ u64 mFlagBitCursor;
    /* 470 */ u64 mRaisedFlagBits;
    /* 478 */ s8 mStateNumber;
    /* 479 */ u8 mHasSurfaceLevel;
    /* 47a */ s8 mUnk_47a;
    /* 47b */ u8 pad_47b[3];
    /* 47e */ u16 mHoldTimer;
    /* 480 */ u16 mUnk_480;
    /* 482 */ u16 mHomeHoldFrameCounts;
};
