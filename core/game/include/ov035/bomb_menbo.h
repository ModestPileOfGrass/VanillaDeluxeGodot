#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class BombMenbo;
class Bakudan;

typedef BOOL (BombMenbo::*BombMenboFn)();
typedef BOOL (Bakudan::*BakudanFn)(s32);

class Collider;

class BombMenbo : public ReactiveObject {
public:
    BombMenbo() {}
    virtual ~BombMenbo() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual s32 ReactToHazard();
    virtual void ReactToEnemyContact();
    virtual void ReactToProjectile();
    virtual void ReactToPlayerAttack();
    virtual void ReactToGiantContact();
    virtual void ReactToRecordedContact();
    virtual void ReactToStomp();
    virtual void ReactToBlueShellSlide();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    SlotPlayer *FindNearestSlotObjectAndOffsets(s32 *outOffsetX, s32 *outOffsetY);
    BOOL AdvanceCreateBakudanThenPickNextFunc();
    BOOL AdvanceFlipFacingYawThenEnterState();
    BOOL AdvanceMoveThenPickNextFunc();
    BOOL AdvanceCurrentFunc();
    BOOL SetCurrentFunc(BombMenboFn newFunc);

    /* 3f4 */ ModelRenderAnimation mBombMenboNsbmdAndNsbca;
    /* 49c */ BombMenboFn mCurrentFunc;
    /* 4a4 */ Vector mNode1Position;
    /* 4b4 */ u8 mUnk_4b4;
    /* 4b5 */ u8 mHitSideContact;
    /* 4b6 */ u8 mTimer;
    /* 4b7 */ u8 pad_4b7;
    /* 4b8 */ u8 mIsOutsideEndBounds;
    /* 4b9 */ s8 mCurrentFuncStep;
    /* 4ba */ u8 pad_4ba[2];
};

class Collider;

// Bakudan is Japanese for a bomb.
class Bakudan : public ReactiveObject {
public:
    Bakudan() {}
    virtual ~Bakudan() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual s32 TryPassDrawGate();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL AdvanceDefeatedFlightState();
    virtual s32 ReactToHazard();
    virtual void ReactToStomp();
    virtual void ResolveEnemyContact(Collider *collider, ReactiveObject *reactiveObject);
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void StartDefeatedFlight(s32 velocityX, s32 velocityY, s32 verticalAcceleration, u8 unreadStoredByte);
    void RequestEndWithEmitters121And122();
    void ApproachFallVelocityLimit();
    BOOL AdvanceFallWithRipple(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(BakudanFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mBakudanNsbmdAndNsbca;
    /* 49c */ AnimationHolderBase mBakudanNsbtp;
    /* 4b4 */ u8 pad_4b4[8];
    /* 4bc */ BakudanFn mCurrentFunc;
    /* 4c4 */ s32 mUnk_4c4;
    /* 4c8 */ s16 mCurrentFuncStep;
    /* 4ca */ u8 pad_4ca[2];
    /* 4cc */ u8 mUnk_4cc;
    /* 4cd */ s8 mEmitterStage;
    /* 4ce */ s8 mDrawGatePassed;
    /* 4cf */ u8 pad_4cf;
};

BOOL LoadBakudanFiles(void);
Process *CreateBakudan(void);
BOOL LoadBombMenboFiles(void);
Process *CreateBombMenbo(void);

extern const s32 gBombMenboInViewStartVelocityXByFacing[];
extern const s32 gBombMenboOutsideViewStartVelocityXByFacing[];
extern const TileBoundsRecord gBombMenboBoundsRecord;
extern const ColliderParams gBombMenboColliderParams;
extern const TileBoundsRecord gBakudanBoundsRecord;
extern const ColliderParams gBakudanColliderParams;

extern ProcessKindRecord gBombMenboRecord;
