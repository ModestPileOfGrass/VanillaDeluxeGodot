#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadMHoleNsbmd(void);

Process *CreateMHole(void);

extern ProcessKindRecord gMHoleRecord;

class MHole;

typedef BOOL (MHole::*MHoleFn)(s32);

#define MHOLE_CONTACT_KIND_GROUND_POUND_DIVE 2

class MHole : public ReactiveObject {
public:
    MHole() {}
    virtual ~MHole() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceDecayFromPositiveOffset(s32 funcArgument);
    BOOL AdvanceDecayFromNegativeOffset(s32 funcArgument);
    BOOL AdvanceWaveOnContact(s32 funcArgument);
    void StartSoundOnZeroCrossing();
    s32 ComputeContactKind();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(MHoleFn newFunc, s32 funcArgument);

    /* 3f4 */ MHoleFn mCurrentFunc;
    /* 3fc */ ModelRender mModel;
    /* 48c */ AngleLine mBounds;
    /* 4fc */ s32 mPitchOffset;
    /* 500 */ u16 mWaveAngle;
    /* 502 */ u16 mWaveAmplitude;
    /* 504 */ s16 mPrevPitch;
    /* 506 */ s8 mCurrentFuncStep;
    /* 507 */ u8 mHasPositiveContact;
    /* 508 */ u8 mHasFlaggedContact;
    /* 509 */ u8 mTimer;
    /* 50a */ u8 mWasKindOneContact;
    /* 50b */ u8 pad_50b[1];
};

extern const ColliderParams gMHoleColliderParams;

void FlagContact(Collider *ownerCollider, Collider *otherCollider);
