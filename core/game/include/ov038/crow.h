#pragma once

#include "types.h"
#include "ov000/reactive_object.h"
#include "main/model_render.h"

struct ProcessKindRecord;

class Process;

BOOL LoadCrowFiles(void);

Process *CreateCrow(void);

BOOL LoadCrowFilesWrapper(void);

Process *CreateCrowCreator(void);

extern ProcessKindRecord gCrowRecord;

class Collider;

class Crow;

typedef BOOL (Crow::*CrowFn)();

class Crow : public ReactiveObject {
public:
    Crow() {}
    virtual ~Crow() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual void ReactToStomp();
    virtual void ReactToGroundPoundDive();
    virtual void ResolveContactWithPlayer(Collider *collider, SlotPlayer *otherObject);
    virtual void StartDefeatedFlight(s32 horizontalVelocity, s32 verticalVelocity, s32 verticalAcceleration,
                                     u8 unreadValue);
    BOOL AdvanceArcCapped();
    BOOL AdvanceApproachVelocityTargets();
    BOOL AdvanceDiveState();
    BOOL AdvanceArcThenPickDiveOrArcCapped();
    BOOL AdvanceMoveUntilPastViewCenter();
    void AdvanceCurrentFunc();
    BOOL SetCurrentFunc(CrowFn newFunc);

    /* 3f4 */ ModelRenderAnimation mCrowNsbmdAndNsbca;
    /* 49c */ CrowFn mCurrentFunc;
    /* 4a4 */ CrowFn mPrevFunc;
    /* 4ac */ ColliderParams mColliderParams;
    /* 4c8 */ Vector mTargetPos;
    /* 4d8 */ u32 mMoveAngle;
    /* 4dc */ u32 mDiveVelocityYAngle;
    /* 4e0 */ s32 mAngleZTurnRemaining;
    /* 4e4 */ u16 mDiveTableIndex;
    /* 4e6 */ s8 mTargetSlot;
    /* 4e7 */ s8 mCurrentFuncStep;
};

extern const s16 gCrowAngleYByFacing[];
extern const s32 gCrowTargetVelocityXByFacing[];
extern const s32 gVelocityXOrMoveSpeedByFacing[];
extern const s32 gMoveSpeedOrTargetByFacing[];
extern const s16 gCrowDiveSpeedY[];
extern const s16 gCrowDiveAnglePerCall[];
extern const s16 gCrowDiveVelocityYAnglePerCall[];
extern const ColliderParams gCrowColliderParams;
