#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct TileBoundsRecord;

struct ProcessKindRecord;

class Process;

BOOL LoadGabonFilesAndIYukidamaNsbmd(void);

Process *CreateGabon(void);

extern ProcessKindRecord gGabonRecord;

class Collider;

class Gabon;

typedef BOOL (Gabon::*GabonFn)();

// Gabon: gabon is the stem of its model and animation files.
class Gabon : public ReactiveObject {
public:
    Gabon() {}
    virtual ~Gabon() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual void AdvanceVisualsAfterMove();
    virtual void ReactToStomp();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    BOOL RequestEndIfEveryPartOutside();
    BOOL TryResolveContactAndReflect(SlotPlayer *other);
    BOOL AdvanceThrowProjectileState();
    BOOL AdvanceCarryProjectileState();
    BOOL AdvanceProjectileFlightState();
    BOOL AdvanceTurnState();
    BOOL AdvanceHoldThenProjectileFlight();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(GabonFn newFunc);

    /* 3f4 */ ModelRenderAnimation mModel;
    /* 49c */ ModelRender mProjectileModel;
    /* 52c */ GabonFn mCurrentFunc;
    /* 534 */ GabonFn mPrevFunc;
    /* 53c */ Vector mThrowNodePos;
    /* 54c */ Vector mCarriedNodePos;
    /* 55c */ Vector mProjectilePos;
    /* 56c */ Vector mUnk_56c;
    /* 57c */ Vector mProjectileScale;
    /* 58c */ PlaneVector mProjectileVelocity;
    /* 598 */ s16 mReflectAngleY;
    /* 59a */ u8 mIsOutsideView;
    /* 59b */ u8 mIsProjectileShown;
    /* 59c */ s8 mCurrentFuncStep;
    /* 59d */ u8 pad_59d[3];
};

extern const s16 gGabonYawByFacing[2];
extern const s32 gGabonCarriedNodeByFacing[2];
extern const s32 gGabonFlightVelocityXByFacing[2];
extern const s32 gGabonThrowVelocityXByFacing[2];
extern const Vec3 gGabonCarriedNodeOffset;
extern const TileBoundsRecord gGabonUndersideBounds;
extern const TileBoundsRecord gGabonTopBounds;
extern const TileBoundsRecord gGabonSideBounds;
extern const ColliderParams gGabonColliderParams;
