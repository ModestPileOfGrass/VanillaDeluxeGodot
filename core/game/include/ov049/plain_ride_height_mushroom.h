#pragma once

#include "types.h"
#include "ov010/horizontal_quad_mover.h"
#include "ov049/plain_ride_height_drawer.h"

class PlaneVector;

struct ProcessKindRecord;

extern ProcessKindRecord gPlainRideHeightMushroomRecord;

class Collider;

class PlainRideHeightMushroom;

typedef BOOL (PlainRideHeightMushroom::*PlainRideHeightMushroomFn)(s32);

typedef void (PlainRideHeightMushroom::*PlainRideHeightMushroomVoidNoArgFn)();

extern const ColliderParams gPlainRideHeightColliderParams;

// PlainRideHeightMushroom: kinoko is Japanese for mushroom, as in the I_kinoko_ashib3u.nsbtx texture file.
class PlainRideHeightMushroom : public ZIndexReactiveObject {
public:
    PlainRideHeightMushroom() {}
    virtual ~PlainRideHeightMushroom() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    BOOL AdvanceTowardStartHeight(s32 funcArgument);
    BOOL AdvanceTowardRiddenHeight(s32 funcArgument);
    BOOL AdvanceOneWayToRiddenHeight(s32 funcArgument);
    BOOL AdvanceUntilRidden(s32 funcArgument);
    BOOL AdvanceRemoved(s32 funcArgument);
    BOOL TryEnterRemovedState();
    void StartParticlesAtTop();
    s32 GetRiderContactCode();
    void AdvanceHeightToward(s32 target);
    void RefreshLines(PlaneVector *center, s32 topOffset);
    void RemoveLines();
    void AddLines();
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(PlainRideHeightMushroomFn newFunc, s32 funcArgument);
    void FlushBufferAndDrawAtPosition();
    void NopDraw();

    /* 3f4 */ AngleLine mLines[3];
    /* 544 */ PlainRideHeightDrawer mDrawer;
    /* 578 */ PlainRideHeightMushroomVoidNoArgFn mDrawFunc;
    /* 580 */ PlainRideHeightMushroomFn mCurrentFunc;
    /* 588 */ s32 mHeight;
    /* 58c */ s32 mStartHeight;
    /* 590 */ s32 mRiddenHeight;
    /* 594 */ s32 mHalfWidth;
    /* 598 */ s16 mHeightSpeed;
    /* 59a */ s8 mCurrentFuncStep;
    /* 59b */ u8 mIsFlagControlled;
    /* 59c */ u8 mMovesBothWays;
    /* 59d */ u8 mPlayerTouched;
    /* 59e */ u8 pad_59e[2];
};
