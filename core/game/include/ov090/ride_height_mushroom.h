#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov090/mushroom_drawers.h"

class PlaneVector;

struct ProcessKindRecord;

class Process;

class Collider;

BOOL LoadRideHeightMushroomFiles(void);

Process *CreateRideHeightMushroom(void);

void ResolveRideHeightPlayerContact(Collider *ownCollider, Collider *otherCollider);

extern ProcessKindRecord gRideHeightMushroomRecord;

class Collider;

class RideHeightMushroom;

typedef void (RideHeightMushroom::*RideHeightMushroomVoidNoArgFn)();

typedef BOOL (RideHeightMushroom::*RideHeightMushroomFn)(s32);

extern const ColliderParams gRideHeightMushroomColliderParams;

// RideHeightMushroom: kinoko is Japanese for mushroom, as in the I_kinoko_ashib_u.nsbtx texture file.
class RideHeightMushroom : public ZIndexReactiveObject {
public:
    RideHeightMushroom() {}
    virtual ~RideHeightMushroom() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceVanishing(s32 funcArgument);
    BOOL AdvanceTowardStartHeight(s32 funcArgument);
    BOOL AdvanceTowardRiddenHeight(s32 funcArgument);
    BOOL AdvanceOneWayToRiddenHeight(s32 funcArgument);
    BOOL AdvanceUntilRidden(s32 funcArgument);
    BOOL AdvanceRemoved(s32 funcArgument);
    void StartParticlesAtTop();
    s32 GetRiderContactCode();
    void StartMoveSound();
    void AdvanceHeightToward(s32 target);
    void RefreshLines(PlaneVector *center, s32 topOffset);
    void RemoveLines();
    void AddLines();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(RideHeightMushroomFn newFunc, s32 funcArgument);
    void FlushBufferAndDrawAtPosition();
    void NopDraw();

    /* 3f4 */ AngleLine mLines[3];
    /* 544 */ RideHeightMushroomDrawer mDrawer;
    /* 578 */ RideHeightMushroomVoidNoArgFn mDrawFunc;
    /* 580 */ RideHeightMushroomFn mCurrentFunc;
    /* 588 */ s32 mHeight;
    /* 58c */ s32 mStartHeight;
    /* 590 */ s32 mRiddenHeight;
    /* 594 */ s32 mHalfWidth;
    /* 598 */ s16 mHeightSpeed;
    /* 59a */ s8 mCurrentFuncStep;
    /* 59b */ u8 mIsFlagControlled;
    /* 59c */ u8 mMovesBothWays;
    /* 59d */ u8 mTimer;
    /* 59e */ u8 mPlayerTouched;
    /* 59f */ u8 mTextureIndex;
};
