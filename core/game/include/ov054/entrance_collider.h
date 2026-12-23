#pragma once

#include "types.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

struct ColliderParams;

extern const ColliderParams gEntranceColliderParams;
extern ProcessKindRecord gEntranceColliderRecord;

class Process;

Process *CreateEntranceCollider(void);

class SlotPlayer;

class EntranceCollider;

typedef BOOL (EntranceCollider::*EntranceColliderFn)();

extern EntranceColliderFn gEntranceColliderFuncEntry;

class EntranceCollider : public ReactiveObject {
public:
    virtual ~EntranceCollider() {}
    virtual s32 TryInitOnCreate();
    virtual s32 DrawObject();
    virtual BOOL AdvanceNormalState();
    BOOL AdvanceContactThenStartEntrance();
    BOOL TryStartOnPlayerContact();
    void StartEntrance(SlotPlayer *slotPlayer);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(EntranceColliderFn *newFuncEntry);

    /* 3f4 */ s32 mColliderRect[4];
    /* 404 */ SlotPlayer *mContactPlayer;
    /* 408 */ EntranceColliderFn *mCurrentFuncEntry;
    /* 40c */ s32 mAllowsGiant;
    /* 410 */ u8 mEntryId;
    /* 411 */ u8 mItemHandle;
    /* 412 */ u16 mWidthTiles;
    /* 414 */ u16 mHeightTiles;
    /* 416 */ u16 mConditionKind;
    /* 418 */ u16 mOverridesTransitionShape;
    /* 41a */ u16 mTimer;
    /* 41c */ u16 mTimerKind;
    /* 41e */ u16 mIsImmediateStart;
    /* 420 */ u16 mStep;
    /* 422 */ s8 mCurrentFuncStep;
};
