#pragma once

#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_slot.h"

struct BoundsRect;

struct NNSG3dResMatData;
class SlotPlayer;

class Vector;

class Rotation;

extern const u16 gSlotPlayerObjectIds[2];

extern u8 gLivesLevel;

u32 ComputeTextureOffset(NNSG3dResMatData *material);

s32 ComputePaletteOffset(NNSG3dResMatData *material);

void SetLifeRemovalCount(s32 slotIndex, s32 count);

s32 RemoveLifeFromSlot(u32 slotIndex);

void AddLifeToSlot(u32 slotIndex);

s32 GetSlotLivesRemaining(s32 slotIndex);

void SetLivesRemaining(s32 slotIndex, s32 lives);

void CreateSlotObject(u32 slotIndex, u32 character, u32 paramUpperBits, Vector *position, Rotation *rotation);

SlotPlayer *GetCurrentSlotObject(void);

void ResetAllSlots(void);

s32 LoadSlotPlayerFiles(void);

s32 LoadLuigiMatTextureParams(void);

s32 LoadMarioMatTextureParams(void);

void ResumeAndStartSeqAtNormalTempo(s32 sequenceId);

SlotPlayer *GetObjectBySlot(u32 slot);

class WorldObject;

class Vector;

inline Rotation::Rotation() {}

#define WORLD_OBJECT_GROUP_REACTIVE_OBJECT 2

class WorldObject : public EndOnFailedCreateProcess {
public:
    WorldObject();
    virtual ~WorldObject();
    virtual BOOL TryPassCreateGate();
    virtual void ProcessCreateResult(s32 createResult);
    virtual BOOL TryPassDeleteGate();
    virtual void ProcessDeleteResult(s32 deleteResult);
    virtual BOOL TryPassExecuteGate();
    virtual void ProcessExecuteResult(s32 result);
    virtual s32 TryPassDrawGate();
    virtual void ProcessDrawResult(s32 result);
    virtual void SetPosX(s32 posX);
    virtual void AddPosX(s32 amount);
    void SetOwnerSlot(s32 ownerSlot);
    void AdvanceVelocityY();
    void ApproachTargetVelocityX();
    void AdvancePosByVelocity();
    BOOL IsBelowViewBottom(BoundsRect *bounds, u32 viewIndex);
    Vector ComputeCenterPos();
    void DecayExtraVelocity();
    void AdvancePosFromSpeed(s32 unused);
    void ApproachSpeedAndVelocityY();
    void ApproachTargetSpeed();
    void ApproachTargetVelocityY();
    void RefreshVelocityFromSpeed();
    void AdvancePosAlongAngle(u32 angle);
    void AddPosVector(Vector *step);
    Vector ComputeClampedMovement(Vector *velocityPtr);
    BOOL IsGroupOne() {
        if (mGroup == 1) {
            return TRUE;
        }
        return FALSE;
    }
    BOOL IsReactiveObjectGroup() {
        if (mGroup == WORLD_OBJECT_GROUP_REACTIVE_OBJECT) {
            return TRUE;
        }
        return FALSE;
    }

    /* 5c */ Vector mPos;
    /* 6c */ Vector mPrevPos;
    /* 7c */ Vector mMoveDelta;
    /* 8c */ Vector mCenterOffset;
    /* 9c */ Rotation mRotation;
    /* a8 */ Rotation mMoveRotation;
    /* b4 */ s32 mMoveSpeed;
    /* b8 */ s32 mTargetSpeed;
    /* bc */ s32 mVerticalAcceleration;
    /* c0 */ s32 mVerticalTarget;
    /* c4 */ s32 mSpeedPerCall;
    /* c8 */ s32 mUnk_c8;
    /* cc */ Vector mVelocity;
    /* dc */ Vector mTargetVelocity;
    /* ec */ Vector mScale;
    /* fc */ Vector mExtraVelocity;
    /* 10c */ Vector mVelocityLimit;
    /* 11c */ u8 mGroup;
    /* 11d */ u8 mVisible;
    /* 11e */ s8 mOwnerSlot;
    /* 11f */ u8 mGroupMask;
};

class ExecuteGatedObject : public WorldObject {
public:
    ExecuteGatedObject();
    virtual ~ExecuteGatedObject() {}
    virtual BOOL TryPassExecuteGate();

    /* 120 */ u8 mIgnoresExecuteGateFlag;
};
