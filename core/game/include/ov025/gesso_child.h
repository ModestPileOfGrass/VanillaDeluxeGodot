#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

class GessoChild;

typedef BOOL (GessoChild::*GessoChildFn)();

class GessoChild : public ReactiveObject {
public:
    GessoChild() {}
    virtual ~GessoChild() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadStoredByte);
    BOOL AdvanceLifetimeMoveAndAnimation();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(GessoChildFn newFunc);

    /* 3f4 */ ModelRenderAnimation mGessoNsbmdAndNsbca;
    /* 49c */ GessoChildFn mCurrentFunc;
    /* 4a4 */ s16 mReversalCountX;
    /* 4a6 */ s16 mReversalCountY;
    /* 4a8 */ s8 mCurrentFuncStep;
    /* 4a9 */ u8 mLifetimeRemaining;
    /* 4aa */ u8 pad_4aa[2];
};

extern const u8 gGessoChildBobOffsetByFrame[];
extern const s8 gGessoChildVelocitySigns[];
extern const u8 gGessoChildReversalCountYByFacing[];
extern const u8 gGessoChildReversalCountXByFacing[];
extern const s8 gGessoChildStartVelocityYNegated[];
extern const s8 gGessoChildStartVelocityXByFacing[];
extern const s32 gGessoChildVelocityTargets[];
extern const ColliderParams gGessoChildColliderParams;

Process *CreateGessoChild(void);

extern ProcessKindRecord gGessoChildRecord;
