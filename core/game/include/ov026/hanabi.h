#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Hanabi;

typedef BOOL (Hanabi::*HanabiFn)();

class Collider;

class Hanabi : public ReactiveObject {
public:
    Hanabi() {}
    virtual ~Hanabi() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual void ReactToProjectile();
    virtual void ReactToStomp();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);
    BOOL TryResolveContactAndReflect(SlotPlayer *reactiveObject);
    BOOL AdvanceBurstEnlargeColliderThenEnd();
    BOOL AdvanceRiseAndRotateYaw();
    BOOL AdvanceIgnitedStandUntilTimerEnds();
    BOOL AdvanceIgnitedMoveUntilFlipOrTimer();
    BOOL AdvanceIgnitedJumpUntilLanded();
    BOOL IgniteAndTryJump();
    BOOL AdvanceFlipFacingAndRotateYaw();
    BOOL AdvanceMoveUntilTopLostOrSide();
    void AdvanceCurrentFunc();
    void SetCurrentFunc(HanabiFn newFunc);

    /* 3f4 */ ModelRenderAnimation mHanabiNsbmdAndNsbca;
    /* 49c */ AnimationHolderBase mHanabiNsbtp;
    /* 4b4 */ u8 pad_4b4[8];
    /* 4bc */ HanabiFn mCurrentFunc;
    /* 4c4 */ HanabiFn mPrevFunc;
    /* 4cc */ Vector mNode2Position;
    /* 4dc */ u32 mEmitter175Handle;
    /* 4e0 */ u32 mEmitter176Handle;
    /* 4e4 */ u32 mEmitter177Handle;
    /* 4e8 */ s32 mUnk_4e8;
    /* 4ec */ u16 mTimer;
    /* 4ee */ s16 mReflectAngleY;
    /* 4f0 */ u8 mIsIgnited;
    /* 4f1 */ u8 mUnk_4f1;
    /* 4f2 */ s8 mTargetSlot;
    /* 4f3 */ s8 mCurrentFuncStep;
    /* 4f4 */ u8 mIsOutsideView;
    /* 4f5 */ u8 pad_4f5[3];
};

template <class T> static inline BOOL IsFuncEqual(T *firstFunc, T secondFunc) {
    return *firstFunc == secondFunc;
}

void ResolveHanabiContact(Collider *ownCollider, Collider *otherCollider);
BOOL LoadHanabiFiles(void);
Process *CreateHanabi(void);

extern const s16 gHanabiIgnitedVelocityXByFacing[2];
extern const s16 gHanabiMoveVelocityXByFacing[2];
extern const TileBoundsRecord gHanabiTopBounds;
extern const TileBoundsRecord gHanabiSideBounds;
extern const ColliderParams gHanabiColliderParams;

extern ProcessKindRecord gHanabiRecord;
