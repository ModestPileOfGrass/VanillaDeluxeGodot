#pragma once

#include "types.h"
#include "ov010/tiled_part_quad_bar.h"

#pragma once













class Process;

struct ProcessKindRecord;

BOOL LoadKaitenWakuFiles(void);

Process *CreateKaitenAmi(void);

Process *CreateKaitenWaku(void);

extern ProcessKindRecord gKaitenWakuRecord;
extern ProcessKindRecord gKaitenAmiRecord;

class KaitenWaku;

typedef BOOL (KaitenWaku::*KaitenWakuFn)();

// KaitenWaku: kaiten waku is Japanese for rotating frame.
class KaitenWaku : public ReactiveObject {
public:
    virtual ~KaitenWaku() {}
    virtual s32 TryInitOnCreate();
    virtual s32 Release();
    virtual s32 AdvanceOnExecute();
    virtual BOOL TryPassExecuteGate();
    virtual s32 DrawObject();
    virtual void NotifyEndRequested();
    virtual BOOL TryCreateModelsOrLocateTexture();
    BOOL AdvanceFlip();
    void EndPlayerRotations();
    void UpdatePlayerPositions();
    void EndCarry(s32 angle);
    void UpdateCarriedObjects(s32 angle);
    void UpdateCarriedObject(s32 angle, s32 carriedIndex);
    BOOL AdvanceUntilTriggered();
    s32 GetPerspectiveScale(s32 offset, s16 angle);
    void StartFlip();
    void AttachPlayer(s32 slot);
    void AdvanceCurrentFuncOrDefault();
    BOOL SetCurrentFunc(KaitenWakuFn *newFuncEntry);

    /* 3f4 */ RotatedStrip mStrip;
    /* 42c */ ModelRender mIWakuSNsbmd;
    /* 4bc */ ModelRender mBackModel;
    /* 54c */ KaitenWakuFn *mCurrentFuncEntry;
    /* 550 */ s32 mContactObjectIds[16];
    /* 590 */ s32 mCarriedObjectIds[16];
    /* 5d0 */ Vector mBackPos;
    /* 5e0 */ Vector mRotationCenter;
    /* 5f0 */ s32 mPlayerOffsetX[2];
    /* 5f8 */ s32 mPlayerOffsetY[2];
    /* 600 */ s32 mPlayerOffsetZ[2];
    /* 608 */ s32 mCarriedOffsetX[16];
    /* 648 */ s32 mCarriedOffsetY[16];
    /* 688 */ s32 mCarriedOffsetZ[16];
    /* 6c8 */ s16 mCarriedAngleY[16];
    /* 6e8 */ u8 pad_6e8[4];
    /* 6ec */ s32 mIsStripKind;
    /* 6f0 */ s32 mAngleTraveled;
    /* 6f4 */ s16 mFlipAngle;
    /* 6f6 */ u16 mContactObjectCount;
    /* 6f8 */ u16 mDirection;
    /* 6fa */ u16 mIsTriggered;
    /* 6fc */ u8 mIsPlayerAttached[2];
    /* 6fe */ s8 mContactSlots[2];
    /* 700 */ s8 mCurrentFuncStep;
    /* 701 */ u8 pad_701[3];
};

// KaitenAmi: kaiten ami is Japanese for rotating net.
class KaitenAmi : public KaitenWaku {
public:
    virtual ~KaitenAmi() {}
};

extern const ColliderParams gKaitenWakuColliderParams;
extern const ColliderParams gKaitenAmiColliderParams;

void FlagKaitenWakuContact(Collider *wakuCollider, Collider *otherCollider);

extern const s16 gKaitenAmiRotationSteps[2];
extern const s16 gKaitenWakuRotationSteps[2];
extern const s32 gCarriedDepths[2];
extern KaitenWakuFn gFlipFuncEntry;
extern KaitenWakuFn gKaitenWakuHandler;
