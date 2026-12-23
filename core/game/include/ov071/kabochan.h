#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

class ModelRenderAnimation;

BOOL LoadKabochanFilesAndTexPlttBase(void);

Process *CreateKabochan(void);

extern ProcessKindRecord gKabochanRecord;

class Collider;

class Kabochan;

typedef BOOL (Kabochan::*KabochanFn)(s32);

void SetKabochanTexPlttBase(ModelRenderAnimation *model, u32 materialIndex, s32 paletteIndex);

// Kabochan: kabocha is Japanese for a pumpkin and chan is an affectionate suffix.
class Kabochan : public ReactiveObject {
public:
    Kabochan() {}
    virtual ~Kabochan() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToStomp();
    virtual BOOL TryClaimContactFromPlayer(Collider *firstCollider, Collider *secondCollider);
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *otherObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceFlipFacingAndRotateYaw(s32 funcArgument);
    BOOL AdvanceMoveUntilSideContact(s32 funcArgument);
    void DecayPulseStep();
    void UpdatePulse();
    void UpdateScaleFromPulse();
    BOOL UpdatePulseAndScale();
    void AdvanceCurrentFuncOrDefault(s32 funcArgument);
    BOOL SetCurrentFunc(KabochanFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mKabochanNsbmdAndNsbca;
    /* 49c */ AnimationHolderBase mKabochanNsbtp;
    /* 4b4 */ u8 pad_4b4[0xc];
    /* 4c0 */ KabochanFn mCurrentFunc;
    /* 4c8 */ s8 mCurrentFuncStep;
    /* 4c9 */ u8 mStompsRemaining;
    /* 4ca */ s8 mPulseTimer;
    /* 4cb */ u8 pad_4cb[1];
    /* 4cc */ s32 mPulseScale;
    /* 4d0 */ s32 mPulseStep;
    /* 4d4 */ s32 mAnimationSpeed;
};

extern const u16 gKabochanPaletteOffsetByIndex[];
extern const s16 gKabochanAngleYPerCallByFacing[];
extern const s16 gKabochanAngleYTable[];
extern const TileBoundsRecord gKabochanTopBounds;
extern const TileBoundsRecord gKabochanUndersideBounds;
extern const TileBoundsRecord gKabochanSideBounds;
extern const ColliderParams gKabochanColliderParams;
extern u16 gKabochanTexPlttBase;
