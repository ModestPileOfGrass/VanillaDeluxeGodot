#include "ov000/world_object.h"
#include "ov000/course_scene.h"
#include "fixed12.h"
#include "types.h"
#include "main/sound_requests.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "registers.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "ov000/reactive_object.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "ov011/common.h"
#include "main/display_and_geometry_init.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/remembered_game_state.h"
#include "ov000/tile_contact_find.h"

SlotPlayer *(*gNearestFinderTable[3])(s32 goalColumn, s32 goalRow, void *outColumn, void *outRow) = {  // PORT: C++ linkage, as in the header
    (SlotPlayer * (*) (s32, s32, void *, void *) ) FindNearest,
    (SlotPlayer * (*) (s32, s32, void *, void *) ) FindNearestWrapped,
    (SlotPlayer * (*) (s32, s32, void *, void *) ) FindNearestWrapped,
};
u8 (*gLessFuncTable[3])(s32 leftValue, s32 rightValue) = {  // PORT: C++ linkage, as in the header
    (u8(*)(s32, s32)) IsLess,
    (u8(*)(s32, s32)) IsLessWrapped,
    (u8(*)(s32, s32)) IsLessWrapped,
};

static inline void CopyVector(Vector *destination, Vector *source) {
    destination->x = source->x;
    destination->y = source->y;
    destination->z = source->z;
}

static inline void CopyRotation(Rotation *destination, Rotation *source) {
    destination->mAngleX = source->mAngleX;
    destination->mAngleY = source->mAngleY;
    destination->mAngleZ = source->mAngleZ;
}

BOOL ReactiveObject::IsAnySlotObjectInSameRect() {
    for (s32 slot = 0; slot < 2; slot++) {
        SlotPlayer *objectInSlot = GetObjectBySlot(slot);
        if (objectInSlot != NULL && objectInSlot->mContainingRectId == mContainingRectId) {
            return TRUE;
        }
    }
    return FALSE;
}

WorldObject::WorldObject() {
    if (gStartPosition != NULL) {
        CopyVector(&mPos, gStartPosition);
        CopyVector(&mPrevPos, gStartPosition);
        mMoveDelta.x = 0;
        mMoveDelta.y = 0;
        mMoveDelta.z = 0;
    }
    if (gStartRotation != NULL) {
        CopyRotation(&mRotation, gStartRotation);
        CopyRotation(&mMoveRotation, gStartRotation);
    }
    if (gStartScale != NULL) {
        s32 scaleValue = *gStartScale;
        mScale.x = scaleValue;
        mScale.y = scaleValue;
        mScale.z = scaleValue;
    } else {
        mScale.x = 0x1000;
        mScale.y = 0x1000;
        mScale.z = 0x1000;
    }
    if (gStartOwnerSlot != NULL) {
        SetOwnerSlot(*gStartOwnerSlot);
    } else {
        SetOwnerSlot(-1);
    }
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    mVisible = 1;
    mGroup = 0;
    mGroupMask = 1 << mGroup | 0x80;
    mExtraVelocity.x = 0;
    mExtraVelocity.y = 0;
    mExtraVelocity.z = 0;
    mVelocityLimit.x = 0x8000;
    mVelocityLimit.y = 0x8000;
    mVelocityLimit.z = 0x8000;
    mGroupMask = 0x80;
}

WorldObject::~WorldObject() {}

BOOL WorldObject::TryPassCreateGate() {
    return Process::TryPassCreateGate() != 0;
}

void WorldObject::ProcessCreateResult(s32 createResult) {
    EndOnFailedCreateProcess::ProcessCreateResult(createResult);
}

BOOL WorldObject::TryPassDeleteGate() {
    return Process::TryPassDeleteGate() != 0;
}

void WorldObject::ProcessDeleteResult(s32 deleteResult) {
    Process::ProcessDeleteResult(deleteResult);
}

BOOL WorldObject::TryPassExecuteGate() {
    if (this->Process::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if (gExecuteBlockedMask & mGroupMask) {
        return FALSE;
    }
    {
        Vector moveDelta = ComputeVectorDifference(mPos, mPrevPos);
        mMoveDelta.x = moveDelta.x;
        mMoveDelta.y = moveDelta.y;
        mMoveDelta.z = moveDelta.z;
    }
    mPrevPos.x = mPos.x;
    mPrevPos.y = mPos.y;
    mPrevPos.z = mPos.z;
    return TRUE;
}

void WorldObject::ProcessExecuteResult(s32 result) {
    Process::ProcessExecuteResult(result);
}

s32 WorldObject::TryPassDrawGate() {
    if (!this->Process::TryPassDrawGate() || (u8) (gDrawBlockedMask & (u8) ((1 << mGroup) | 0x80)) != 0) {
        return 0;
    }
    if (mVisible == 0) {
        return 0;
    }
    return 1;
}

void WorldObject::ProcessDrawResult(s32 result) {
    Process::ProcessDrawResult(result);
}

s32 CountByRegisteredId(void *unused, s32 registeredId) {
    s32 count = 0;
    Process *object = FindNextObjectOfKind(registeredId, NULL);

    while (object != NULL) {
        count++;
        object = FindNextObjectOfKind(registeredId, object);
    }
    return count;
}

void SetInitialValueInputs(Vector *position, Rotation *rotation, s32 *scale, s8 *ownerSlot) {
    gStartPosition = position;
    gStartRotation = rotation;
    gStartScale = scale;
    gStartOwnerSlot = ownerSlot;
}

Process *CreateWithStartValues(u16 kind, u32 param, Vector *position, Rotation *rotation, s32 *scale, s8 *ownerSlot) {
    SetInitialValueInputs(position, rotation, scale, ownerSlot);
    return CreateChildOrNullIfEndRequested(kind, FindNextObjectOfKind(gCurrentKind, NULL), param, 2);
}

void WorldObject::SetOwnerSlot(s32 ownerSlot) {
    mOwnerSlot = ownerSlot;
}

Vector WorldObject::ComputeClampedMovement(Vector *velocityPtr) {
    Vector movement;

    movement.x = velocityPtr->x + mExtraVelocity.x;
    if (movement.x < 0) {
        if (movement.x < -mVelocityLimit.x) {
            movement.x = -mVelocityLimit.x;
        }
    } else if (movement.x > mVelocityLimit.x) {
        movement.x = mVelocityLimit.x;
    }
    movement.y = velocityPtr->y + mExtraVelocity.y;
    if (movement.y < 0) {
        if (movement.y < -mVelocityLimit.y) {
            movement.y = -mVelocityLimit.y;
        }
    } else if (movement.y > mVelocityLimit.y) {
        movement.y = mVelocityLimit.y;
    }
    movement.z = velocityPtr->z;
    return movement;
}

void WorldObject::AddPosVector(Vector *step) {
    mPos += *step;
}

void WorldObject::AdvancePosByVelocity() {
    Vector movement = ComputeClampedMovement(&mVelocity);
    AddPosVector(&movement);
}

void WorldObject::AdvancePosAlongAngle(u32 angle) {
    Vector velocity;
    s32 tableIndex = (u16) angle >> 4;
    s32 horizontalMagnitude = mVelocity.x;

    if (horizontalMagnitude < 0) {
        horizontalMagnitude = -horizontalMagnitude;
    }
    velocity.x = MUL_FIXED12_ROUNDED(horizontalMagnitude, FX_SinCosTable_[tableIndex * 2 + 1]);
    velocity.y = mVelocity.y + MUL_FIXED12_ROUNDED(horizontalMagnitude, FX_SinCosTable_[tableIndex * 2]);
    velocity.z = mVelocity.z;
    Vector movement = ComputeClampedMovement(&velocity);
    AddPosVector(&movement);
}

void WorldObject::RefreshVelocityFromSpeed() {
    s32 speed = mMoveSpeed;
    s32 verticalFloor = mVerticalTarget;
    s32 verticalSum;
    s32 depthValue;
    s32 angleIndex = ((u16) mMoveRotation.mAngleY >> 4) * 2;
    depthValue = ((s64) speed * FX_SinCosTable_[angleIndex + 1] + 0x800 >> 12);
    verticalSum = mVelocity.y + mVerticalAcceleration;
    if (verticalSum >= verticalFloor) {
        verticalFloor = verticalSum;
    }
    mVelocity.x = ((s64) speed * FX_SinCosTable_[angleIndex] + 0x800 >> 12);
    mVelocity.y = verticalFloor;
    mVelocity.z = depthValue;
}

void WorldObject::ApproachTargetVelocityX() {
    s32 horizontalVelocity = mVelocity.x;
    s32 targetHorizontal = mTargetVelocity.x;

    if (horizontalVelocity < targetHorizontal) {
        horizontalVelocity += mSpeedPerCall;
        if (horizontalVelocity > targetHorizontal) {
            horizontalVelocity = targetHorizontal;
        }
    } else if (horizontalVelocity > targetHorizontal) {
        horizontalVelocity -= mSpeedPerCall;
        if (horizontalVelocity < targetHorizontal) {
            horizontalVelocity = targetHorizontal;
        }
    }
    mVelocity.x = horizontalVelocity;
}

void WorldObject::AdvanceVelocityY() {
    s32 verticalVelocity = mVelocity.y + mVerticalAcceleration;

    if (verticalVelocity < mTargetVelocity.y) {
        verticalVelocity = mTargetVelocity.y;
    }
    mVelocity.y = verticalVelocity;
}

void WorldObject::ApproachTargetVelocityY() {
    s32 target = mVerticalTarget;
    s32 current = mVelocity.y;

    if (current < target) {
        s32 stepped = current - mVerticalAcceleration;
        if (stepped <= target) {
            target = stepped;
        }
        mVelocity.y = target;
        return;
    }
    if (current > target) {
        s32 stepped = current + mVerticalAcceleration;
        if (stepped >= target) {
            target = stepped;
        }
        mVelocity.y = target;
    }
}

void WorldObject::ApproachTargetSpeed() {
    s32 target = mTargetSpeed;
    s32 current = mMoveSpeed;

    if (current < target) {
        s32 stepped = current + mSpeedPerCall;
        if (stepped <= target) {
            target = stepped;
        }
        mMoveSpeed = target;
        return;
    }
    if (current > target) {
        s32 stepped = current - mSpeedPerCall;
        if (stepped >= target) {
            target = stepped;
        }
        mMoveSpeed = target;
    }
}

void WorldObject::ApproachSpeedAndVelocityY() {
    ApproachTargetSpeed();
    mVelocity.x = mMoveSpeed;
    ApproachTargetVelocityY();
}

void WorldObject::AdvancePosFromSpeed(s32 unused) {
    RefreshVelocityFromSpeed();
    AdvancePosByVelocity();
}

void WorldObject::DecayExtraVelocity() {
    ApproachTargetValueByFraction(&mExtraVelocity.x, 0, 0x200, 0x4000, 0x100);
    ApproachTargetValueByFraction(&mExtraVelocity.y, 0, 0x200, 0x4000, 0x100);
    ApproachTargetValueByFraction(&mExtraVelocity.z, 0, 0x200, 0x4000, 0x100);
}

Vector WorldObject::ComputeCenterPos() {
    Vector center;
    s32 positionHorizontal = mPos.x;
    s32 offsetHorizontal = mCenterOffset.x;
    s32 positionDepth = mPos.z;
    s32 offsetDepth = mCenterOffset.z;
    s32 positionVertical = mPos.y;
    s32 offsetVertical = mCenterOffset.y;

    center.x = positionHorizontal + offsetHorizontal;
    center.y = positionVertical + offsetVertical;
    center.z = positionDepth + offsetDepth;
    return center;
}

BOOL WorldObject::IsBelowViewBottom(BoundsRect *bounds, u32 viewIndex) {
    s32 boundsOffsetY = bounds->mOffsetY;
    s32 viewBottom = gViewTop[viewIndex] + gViewHeight[viewIndex];
    s32 sumY = mPos.y + boundsOffsetY + 0x18000;

    return sumY + bounds->mHalfHeight < -viewBottom;
}

SlotPlayer *ReactiveObject::FindNearestSlotObject(void *horizontalOut, void *verticalOut) {
    return gNearestFinder((mPos.x + mCenterOffset.x) >> 12, (mPos.y + mCenterOffset.y) >> 12, horizontalOut,
                          verticalOut);
}

SlotPlayer *FindNearest(s32 goalColumn, s32 goalRow, s32 *outColumn, s32 *outRow) {
    s32 i;
    s32 smallestDistanceSquared = 0x7fffffff;
    SlotPlayer *nearest = NULL;
    for (i = 0; i < GetSlotCount(); i++) {
        SlotPlayer *object = GetObjectBySlot(i);
        if (object != NULL) {
            s32 x = (object->mPos.x + object->mCenterOffset.x >> 12) - goalColumn;
            s32 y = (object->mPos.y + object->mCenterOffset.y >> 12) - goalRow;
            s32 distanceSquared = x * x + y * y;
            if (smallestDistanceSquared > distanceSquared) {
                if (outColumn != NULL) {
                    *outColumn = x;
                }
                nearest = object;
                if (outRow != NULL) {
                    *outRow = y;
                }
                smallestDistanceSquared = distanceSquared;
            }
        }
    }

    return nearest;
}

SlotPlayer *FindNearestWrapped(s32 goalColumn, s32 goalRow, s32 *outColumn, s32 *outRow) {
    s32 i;
    s32 y;
    s32 halfPeriod;
    SlotPlayer *object;
    s32 wrapMask;
    s32 smallestDistanceSquared;
    s32 x;
    s32 distanceSquared;

    i = 0;
    SlotPlayer *nearest = NULL;

    goalColumn &= ((s32) gWrapMask) >> 12;
    smallestDistanceSquared = 0x7fffffff;
    for (i = 0; i < GetSlotCount(); i++) {
        object = GetObjectBySlot(i);
        if (object != NULL) {
            wrapMask = gWrapMask;
            y = (object->mPos.y + object->mCenterOffset.y) >> 12;
            halfPeriod = (wrapMask + 1) / 2 >> 12;
            x = object->mPos.x + object->mCenterOffset.x;
            x = (x & wrapMask) >> 12;
            x -= goalColumn;
            if (x < 0) {
                if (x < -halfPeriod) {
                    x += halfPeriod * 2;
                }
            } else if (x > halfPeriod) {
                x = -(halfPeriod * 2 - x);
            }
            y -= goalRow;
            distanceSquared = x * x + y * y;
            if (smallestDistanceSquared > distanceSquared) {
                if (outColumn != NULL) {
                    *outColumn = x;
                }
                nearest = object;
                if (outRow != NULL) {
                    *outRow = y;
                }
                smallestDistanceSquared = distanceSquared;
            }
        }
    }
    return nearest;
}

void SetNearestFinder(u32 wrapLevel) {
    gNearestFinder = gNearestFinderTable[wrapLevel];
}

void CallWrapPositionFunc(void *position, void *rotation, s32 addPeriodBelowLimit) {
    gWrapPositionFunc(position, addPeriodBelowLimit);
}

void SetWrapPositionFuncWrapper(u32 wrapLevel) {
    SetWrapPositionFunc(wrapLevel);
}

u8 ReactiveObject::IsLeftOfOther(WorldObject *other) {
    return gLessFunc(mPos.x + mCenterOffset.x, other->mPos.x + other->mCenterOffset.x);
}

u8 ReactiveObject::IsRightOfOther(WorldObject *other) {
    return gLessFunc(other->mPos.x + other->mCenterOffset.x, mPos.x + mCenterOffset.x);
}

BOOL IsLess(s32 leftValue, s32 rightValue) {
    return leftValue < rightValue;
}

BOOL IsLessWrapped(s32 leftValue, s32 rightValue) {
    s32 wrapMask = gWrapMask;
    s32 difference = (leftValue & wrapMask) - (rightValue & wrapMask);
    s32 halfPeriod = (wrapMask + 1) / 2;
    if (difference < 0) {
        return difference >= -halfPeriod;
    }
    return difference > halfPeriod;
}

void SetLessFunc(u32 wrapLevel) {
    gLessFunc = gLessFuncTable[wrapLevel];
}

void SetWrapLevel(u32 wrapLevel) {
    SetWrapPositionFuncWrapper(wrapLevel);
    SetNearestFinder(wrapLevel);
    SetLessFunc(wrapLevel);
}

u8 gExecuteBlockedMask;
u8 gDrawBlockedMask;
Rotation *gStartRotation;
Vector *gStartPosition;
s32 *gStartScale;
s8 *gStartOwnerSlot;
u8 (*gLessFunc)(s32 leftValue, s32 rightValue);
SlotPlayer *(*gNearestFinder)(s32 goalColumn, s32 goalRow, void *outColumn, void *outRow);
