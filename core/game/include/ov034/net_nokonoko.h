#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ColliderParams;

class Process;

class NetNokonoko;

class ModelRenderAnimation;

BOOL LoadNetNokonokoFiles(void);

void LoadNetNokonokoNsbmdAndTexPlttBase(void);

Process *CreateNetNokonoko(void);

void SetNetNokonokoTexPlttBase(ModelRenderAnimation *model, u32 materialIndex, u32 paletteIndex);

class Collider;

struct ProcessKindRecord;

class NetNokonoko;

typedef BOOL (NetNokonoko::*NetNokonokoFn)(s32);

class NetNokonoko : public ReactiveObject {
public:
    NetNokonoko() {}
    virtual ~NetNokonoko() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual s32 ReactToHazard();
    virtual void ReactToStomp();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);
    s32 GetFlaggedTileValueAtBounds(const TileBoundsRecord *tileBounds);
    BOOL AdvanceJumpRotateYawAndLand(s32 funcArgument);
    BOOL AdvanceFlipFacingAndAnimate(s32 funcArgument);
    BOOL AdvanceRotateToOtherDepth(s32 funcArgument);
    BOOL AdvanceMoveAlongYUntilNoFlaggedTile(s32 funcArgument);
    BOOL AdvanceMoveAlongXUntilNoFlaggedTile(s32 funcArgument);
    void AdvanceCurrentFunc(s32 funcArgument);
    BOOL SetCurrentFunc(NetNokonokoFn newFunc, s32 funcArgument);

    /* 3f4 */ ModelRenderAnimation mNetNokonokoNsbmdAndNsbca;
    /* 49c */ NetNokonokoFn mCurrentFunc;
    /* 4a4 */ NetNokonokoFn mPrevFunc;
    /* 4ac */ s32 mTravelledDistanceX;
    /* 4b0 */ s32 mJumpStartY;
    /* 4b4 */ u8 mIsMovingAlongY;
    /* 4b5 */ s8 mCurrentFuncStep;
    /* 4b6 */ u8 pad_4b6[2];
};

extern u16 gNetNokonokoTexPlttBase;
extern const u16 gNetNokonokoPaletteOffsetByIndex[];
extern const s16 gNetNokonokoVelocityByFacing[];
extern const s16 gNetNokonokoFastVelocityByFacing[];
extern const s16 gAngleYByDepthIndex[];
extern const TileBoundsRecord gNetNokonokoSideBounds;
extern const TileBoundsRecord gNetNokonokoUndersideBounds;
extern const TileBoundsRecord gNetNokonokoTopBounds;
extern const ColliderParams gNetNokonokoColliderParams;
extern ProcessKindRecord gNetNokonokoRecord;

void ResolveNetNokonokoContact(Collider *ownCollider, Collider *otherCollider);
