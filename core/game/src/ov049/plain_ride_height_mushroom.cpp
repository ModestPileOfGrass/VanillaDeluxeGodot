#include "ov049/plain_ride_height_drawer.h"
#include "main/smoothed_value.h"
#include "ov049/common.h"
#include "ov049/plain_ride_height_mushroom.h"
#include "ov000/reactive_object.h"
#include "autoload_2/process_create_delete.h"
#include "types.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/plane_vector.h"
#include "main/emitter_managers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "geometry_flush_and_node_opcodes.h"
#include "func_step.h"

// Not read. An 8-byte object defined before every other object of this file gives its member-pointer
// constants their order; the values are made up.
static const s32 sUnreadPair[2] = {1, 2};
ProcessKindRecord gPlainRideHeightMushroomRecord = {{CreatePlainRideHeightMushroom, 0xc0, 0xee},
                                                    LoadPlainRideHeightMushroomFiles};

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreatePlainRideHeightMushroom(void) {
    return new PlainRideHeightMushroom();
}

BOOL LoadPlainRideHeightMushroomFiles(void) {
    LoadPlainRideHeightDrawerFiles();
    return ResetNextZIndex();
}

BOOL PlainRideHeightMushroom::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateTextures();
}

void PlainRideHeightMushroom::NopDraw() {}

void PlainRideHeightMushroom::FlushBufferAndDrawAtPosition() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mDrawer.DrawAtPosition(&mPos);
}

BOOL PlainRideHeightMushroom::SetCurrentFunc(PlainRideHeightMushroomFn newFunc, s32 funcArgument) {
    if (mCurrentFunc != newFunc) {
        if (mCurrentFunc != 0) {
            mCurrentFuncStep = FUNC_STEP_EXIT;
            (this->*mCurrentFunc)(funcArgument);
        }
        mCurrentFunc = newFunc;
        mCurrentFuncStep = FUNC_STEP_ENTER;
        (this->*mCurrentFunc)(funcArgument);
    }
    return TRUE;
}

void PlainRideHeightMushroom::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void ResolvePlainRideHeightPlayerContact(Collider *ownCollider, Collider *otherCollider) {
    WorldObject *otherOwner = otherCollider->mOwner;
    ReactiveObject *ownOwner = (ReactiveObject *) ownCollider->mOwner;
    if (otherOwner->mGroup == 1) {
        ownOwner->ResolveContactWithPlayer(ownCollider, (SlotPlayer *) otherOwner);
    }
}

void PlainRideHeightMushroom::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    mPlayerTouched = 1;
}

void PlainRideHeightMushroom::AddLines() {
    AngleLine *lines = mLines;
    lines[0].AddToList();
    lines[1].AddToList();
    lines[2].AddToList();
}

void PlainRideHeightMushroom::RemoveLines() {
    AngleLine *lines = mLines;
    lines[0].RemoveFromList();
    lines[1].RemoveFromList();
    lines[2].RemoveFromList();
}

void PlainRideHeightMushroom::RefreshLines(PlaneVector *center, s32 topOffset) {
    AngleLine *lines = mLines;
    PlaneVector sidePoint;
    lines[0].mSideOffset = topOffset;
    lines[0].mOffset.mX = center->mX;
    lines[0].mOffset.mY = center->mY;
    sidePoint.mX = mHalfWidth + center->mX;
    sidePoint.mY = topOffset + center->mY;
    lines[1].mOffset.mX = sidePoint.mX;
    lines[1].mOffset.mY = sidePoint.mY;
    lines[2].mOffset.mX = -sidePoint.mX;
    lines[2].mOffset.mY = sidePoint.mY;
}

void PlainRideHeightMushroom::AdvanceHeightToward(s32 target) {
    s32 distance = target - mHeight;
    s32 newSpeed = distance >> 2;
    s32 currentSpeed = mHeightSpeed;
    if (distance < 0) {
        if (newSpeed < currentSpeed) {
            newSpeed = currentSpeed - 0x400;
            if (newSpeed < -0x2000) {
                newSpeed = -0x2000;
            }
            mHeightSpeed = newSpeed;
        } else if (newSpeed > -0x400) {
            mHeight = target;
            mHeightSpeed = 0;
            return;
        } else {
            mHeightSpeed = newSpeed;
        }
    } else {
        if (newSpeed > currentSpeed) {
            newSpeed = currentSpeed + 0x400;
            if (newSpeed > 0x2000) {
                newSpeed = 0x2000;
            }
            mHeightSpeed = newSpeed;
        } else if (newSpeed < 0x400) {
            mHeight = target;
            newSpeed = 0;
            mHeightSpeed = 0;
        } else {
            mHeightSpeed = newSpeed;
        }
    }
    s32 newHeight = mHeight + newSpeed;
    s32 halfHeight = newHeight >> 1;
    mHeight = newHeight;
    PlaneVector center;
    center.mX = 0;
    center.mY = halfHeight;
    RefreshLines(&center, halfHeight + 0x21000);
}

s32 PlainRideHeightMushroom::GetRiderContactCode() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        LineAttachment *attachment = line->mFirstRider;
        while (attachment != NULL) {
            ColliderObject *owner = attachment->mOwner;
            if (owner->mGroup == 1) {
                if ((owner->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) != 0) {
                    return 1;
                }
                return 2;
            }
            attachment = attachment->mNextObject;
        }
        line++;
    } while (line < linesEnd);
    return 0;
}

void PlainRideHeightMushroom::StartParticlesAtTop() {
    Vector particlePos(mPos);
    particlePos.y = particlePos.y + mHeight;
    particlePos.y = particlePos.y + 0x18000;
    CreateSecondEmitterAt(0x10, particlePos);
    CreateSecondEmitterAt(0x11, particlePos);
}

BOOL PlainRideHeightMushroom::TryEnterRemovedState() {
    if (mIsFlagControlled != 0) {
        if ((gFlags & mFlagMask) == 0) {
            StartParticlesAtTop();
            SetCurrentFunc(&PlainRideHeightMushroom::AdvanceRemoved, 0);
            return TRUE;
        }
    }
    return FALSE;
}

BOOL PlainRideHeightMushroom::AdvanceRemoved(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mCollider.RemoveFromColliderList();
        RemoveLines();
        mDrawFunc = &PlainRideHeightMushroom::NopDraw;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            if (mMovesBothWays != 0) {
                mHeight = mStartHeight;
                mHeightSpeed = 0;
                mCollider.AddToColliderList();
                StartParticlesAtTop();
                SetCurrentFunc(&PlainRideHeightMushroom::AdvanceTowardStartHeight, 0);
            } else {
                SetCurrentFunc(&PlainRideHeightMushroom::AdvanceUntilRidden, 0);
            }
        }
    }
    return TRUE;
}

BOOL PlainRideHeightMushroom::AdvanceUntilRidden(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mHeight = mStartHeight;
        mHeightSpeed = 0;
        AddLines();
        if (mIsFlagControlled != 0) {
            StartParticlesAtTop();
        }
        mDrawFunc = &PlainRideHeightMushroom::FlushBufferAndDrawAtPosition;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEnterRemovedState() == 0) {
            if (GetRiderContactCode() != 0) {
                SetCurrentFunc(&PlainRideHeightMushroom::AdvanceOneWayToRiddenHeight, 0);
            }
        }
    }
    return TRUE;
}

BOOL PlainRideHeightMushroom::AdvanceOneWayToRiddenHeight(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEnterRemovedState() == 0) {
            AdvanceHeightToward(mRiddenHeight);
        }
    }
    return TRUE;
}

BOOL PlainRideHeightMushroom::AdvanceTowardRiddenHeight(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mCollider.AddToColliderList();
        AddLines();
        mDrawFunc = &PlainRideHeightMushroom::FlushBufferAndDrawAtPosition;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEnterRemovedState() == 0) {
            if (GetRiderContactCode() != 0) {
                AdvanceHeightToward(mRiddenHeight);
            } else if (mPlayerTouched != 0) {
                mHeightSpeed = 0;
            } else {
                SetCurrentFunc(&PlainRideHeightMushroom::AdvanceTowardStartHeight, 0);
            }
        }
        mPlayerTouched = 0;
        mCollider.mParams.mOffsetY = mHeight + 0x1d000;
    }
    return TRUE;
}

BOOL PlainRideHeightMushroom::AdvanceTowardStartHeight(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mCollider.AddToColliderList();
        AddLines();
        mDrawFunc = &PlainRideHeightMushroom::FlushBufferAndDrawAtPosition;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (TryEnterRemovedState() == 0) {
            if (GetRiderContactCode() != 0) {
                SetCurrentFunc(&PlainRideHeightMushroom::AdvanceTowardRiddenHeight, 0);
            } else {
                AdvanceHeightToward(mStartHeight);
            }
        }
        mPlayerTouched = 0;
        mCollider.mParams.mOffsetY = mHeight + 0x1d000;
    }
    return TRUE;
}

const ColliderParams gPlainRideHeightColliderParams = {0, 0, 0, 0x8000, 4,
                                                       0, 1, 0, 0,      ResolvePlainRideHeightPlayerContact};

s32 PlainRideHeightMushroom::TryInitOnCreate() {
    s32 halfStartHeight;
    AngleLine *lines;
    u32 creationValue;
    s32 halfWidth;
    s32 startHeight;
    s32 riddenHeight;
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    creationValue = mCreationParam;
    lines = mLines;
    s32 startSize = ((creationValue & 0xf0) >> 4) + 1;
    startHeight = startSize << 16;
    mStartHeight = startHeight;
    mHeight = startHeight;
    s32 riddenSize = ((creationValue & 0xf00) >> 8) + 1;
    mPos.y -= startHeight;
    riddenHeight = (riddenSize << 16) - 0x1000;
    halfStartHeight = startHeight >> 1;
    s32 widthBits = creationValue & 0xf;
    halfWidth = widthBits << 15;
    mRiddenHeight = riddenHeight;
    mHalfWidth = halfWidth;
    lines[0].SetupFromArgs(this, 0, halfStartHeight, halfStartHeight + 0x21000, halfWidth, -halfWidth, 0, 0, NULL);
    lines[0].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[0].mLineFlags = POINT_LINE_FLAG_START_BLOCKED | POINT_LINE_FLAG_END_BLOCKED;
    lines[0].mCarryByMovement = 1;
    lines[0].mLineFlags = lines[0].mLineFlags | 0x4c00;
    lines[1].SetupFromArgs(this, 0, 0, 0, 0x17f47, 0, -0x12e4, 0, NULL);
    lines[1].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[1].mLineFlags = POINT_LINE_FLAG_START_BLOCKED;
    lines[1].mCarryByMovement = 1;
    lines[1].mLineFlags = lines[1].mLineFlags | 0x4800;
    lines[2].SetupFromArgs(this, 0, 0, 0, 0, -0x17f47, 0x12e4, 0, NULL);
    lines[2].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[2].mLineFlags = POINT_LINE_FLAG_END_BLOCKED;
    lines[2].mCarryByMovement = 1;
    lines[2].mLineFlags = lines[2].mLineFlags | 0x4400;
    {
        PlaneVector centerPos(0, halfStartHeight);
        RefreshLines(&centerPos, halfStartHeight + 0x21000);
    }
    s32 largerHeight = riddenHeight > startHeight ? riddenHeight : startHeight;
    mDrawer.InitSizes(largerHeight, (u32) startSize << 16, widthBits);
    mHeightSpeed = 0;
    mCollider.SetupCollider(this, &gPlainRideHeightColliderParams, 0);
    if (riddenHeight > (s32) ((u32) startSize << 16)) {
        mCollider.mParams.mHalfWidth = halfWidth + 0x9000;
    } else {
        mCollider.mParams.mHalfWidth = halfWidth + 0x11000;
    }
    mCollider.mParams.mOffsetY = startHeight + 0x1d000;
    mPlayerTouched = 0;
    mMovesBothWays = ((creationValue & 0x1000) >> 12);
    mDrawFunc = &PlainRideHeightMushroom::FlushBufferAndDrawAtPosition;
    mCurrentFunc = 0;
    if (gCreationFlagMask != 0) {
        mIsFlagControlled = 1;
        SetCurrentFunc(&PlainRideHeightMushroom::AdvanceRemoved, 0);
    } else {
        mIsFlagControlled = 0;
        if (((creationValue & 0x1000) >> 12) != 0) {
            SetCurrentFunc(&PlainRideHeightMushroom::AdvanceTowardStartHeight, 0);
        } else {
            SetCurrentFunc(&PlainRideHeightMushroom::AdvanceUntilRidden, 0);
        }
    }
    return TRUE;
}

BOOL PlainRideHeightMushroom::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    AdvanceCurrentFunc(0);
    mDrawer.SetHeight(mHeight);
    AngleLine *lines = mLines;
    lines[0].RefreshPointsFromOwner();
    lines[1].RefreshPointsFromOwner();
    lines[2].RefreshPointsFromOwner();
    return TRUE;
}

s32 PlainRideHeightMushroom::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 PlainRideHeightMushroom::Release() {
    RemoveLines();
    return TRUE;
}
