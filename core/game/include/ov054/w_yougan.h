#pragma once

#include "types.h"
#include "main/model_render.h"
#include "ov000/reactive_object.h"

struct ProcessKindRecord;

struct TileBoundsRecord;

extern const s32 gSlotVelocityY[3];
extern const TileBoundsRecord gWYouganKindMaskClearTopBounds;
extern const TileBoundsRecord gWYouganKindMaskSetTopBounds;
extern const u8 gSlotVelocityIndices[3][10];
extern const u8 gSlotKinds[100] __attribute__((aligned(4)));
extern const u16 gSlotOffsetX[60];
extern const s16 gSlotVelocityX[10];
extern ProcessKindRecord gWYouganRecord;

BOOL LoadWYouganNsbmdAndObjVramFiles(void);

class Process;

struct ColliderParams;

class Collider;

class WYougan;

extern const ColliderParams gWYouganColliderParams;

BOOL ResolveWYouganContact(Collider *slotCollider, Collider *otherCollider);

Process *CreateWYougan(void);

class Collider;

class WYougan;

typedef BOOL (WYougan::*WYouganFn)();

// WYougan: yougan is Japanese for lava.
class WYougan : public ReactiveObject {
public:
    virtual ~WYougan() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    virtual BOOL AdvanceNormalState();
    virtual BOOL IsOutsideView();
    virtual s32 ReactToHazard();
    virtual void RequestEndOnEvent(SlotPlayer *reactiveObject);
    s32 GetColliderSlotIndex(Collider *collider);
    void AddTransientAtSlot(s32 slotIndex);
    BOOL AdvanceDropFromViewTop();
    void SetupSlotAtOffset(s32 slotIndex);
    BOOL AdvanceStartTimerThenStartDrop();
    BOOL AdvanceLaunchFromOwner();
    void SetupSlotAtOwner(s32 slotIndex);
    s32 GetFreeSlotIndex();
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(WYouganFn newFunc);

    /* 3f4 */ ModelRender mWYouganNsbmd;
    /* 484 */ WYouganFn mCurrentFunc;
    /* 48c */ Collider mSlotColliders[10];
    /* b6c */ PlaneVector mSlotPositions[10];
    /* be4 */ PlaneVector mSlotVelocities[10];
    /* c5c */ PlaneVector mSlotScales[10];
    /* cd4 */ Rotation mSlotAngles[10];
    /* d4c */ u16 mKindMask;
    /* d4e */ u16 mPresentMask;
    /* d50 */ u16 mHiddenMask;
    /* d52 */ u16 mContactMask;
    /* d54 */ u16 mBlockedMask;
    /* d56 */ u8 mTimer;
    /* d57 */ u8 mUnk_d57;
    /* d58 */ u8 mOffsetIndex;
    /* d59 */ u8 mKindIndex;
    /* d5a */ u8 mFastDropsRemaining;
    /* d5b */ s8 mViewSlot;
    /* d5c */ u8 mSlotDrawFlags[10];
    /* d66 */ u8 mSlotTimers[10];
    /* d70 */ s8 mCurrentFuncStep;
    /* d71 */ u8 pad_d71[3];
};
