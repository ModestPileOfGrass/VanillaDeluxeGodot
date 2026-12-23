#include "ov090/ride_height_mushroom.h"
#include "main/smoothed_value.h"
#include "ov090/mushroom_drawers.h"
#include "types.h"
#include "registers.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/quad_grid.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov000/tile_contact_find.h"
#include "main/file_slot_loading.h"
#include "ov000/reactive_object.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/display_and_geometry_init.h"
#include "geometry_flush_and_node_opcodes.h"
#include "signed_word_pair.h"
#include "background_pointer_getters.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "ov011/slot_player_state.h"
#include "main/file_slot.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sub_screen_animation.h"
#include "ov000/collider.h"
#include "main/emitter_managers.h"
#include "main/sound_requests.h"
#include "matrix_concat_and_fixed_division.h"
#include "fixed_vector_math_3.h"
#include "neighbor_slope_rules.h"
#include "main/frame_counter.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "main/textured_strip.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "ov090/common.h"
#include "heap_block_free_and_resize.h"
#include "timing.h"
#include "main/sound_ids.h"
#include "func_step.h"

// Not read. An 8-byte object defined before every other object of this file gives its member-pointer
// constants their order; the values are made up.
static const s32 sUnreadPair[2] = {1, 2};
ProcessKindRecord gRideHeightMushroomRecord = {{CreateRideHeightMushroom, 0xbf, 0xed}, LoadRideHeightMushroomFiles};

inline ZIndexReactiveObject::~ZIndexReactiveObject() {}

Process *CreateRideHeightMushroom(void) {
    return new RideHeightMushroom;
}

BOOL LoadRideHeightMushroomFiles(void) {
    LoadRideHeightMushroomDrawerFiles();
    return ResetNextZIndex();
}

BOOL RideHeightMushroom::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateTextures(mTextureIndex);
}

void RideHeightMushroom::NopDraw() {}

void RideHeightMushroom::FlushBufferAndDrawAtPosition() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    mDrawer.DrawAtPosition(&mPos);
}

BOOL RideHeightMushroom::SetCurrentFunc(RideHeightMushroomFn newFunc, s32 funcArgument) {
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

void RideHeightMushroom::AdvanceCurrentFunc(s32 funcArgument) {
    (this->*mCurrentFunc)(funcArgument);
}

void ResolveRideHeightPlayerContact(Collider *ownCollider, Collider *otherCollider) {
    WorldObject *otherOwner = otherCollider->mOwner;
    ReactiveObject *ownOwner = (ReactiveObject *) ownCollider->mOwner;
    if ((otherOwner)->mGroup == 1) {
        ownOwner->ResolveContactWithPlayer(ownCollider, (SlotPlayer *) otherOwner);
    }
}

void RideHeightMushroom::ResolveContactWithPlayer(Collider *collider, SlotPlayer *reactiveObject) {
    mPlayerTouched = 1;
}

void RideHeightMushroom::AddLines() {
    AngleLine *lines = mLines;
    lines[0].AddToList();
    lines[1].AddToList();
    lines[2].AddToList();
}

void RideHeightMushroom::RemoveLines() {
    AngleLine *lines = mLines;
    lines[0].RemoveFromList();
    lines[1].RemoveFromList();
    lines[2].RemoveFromList();
}

void RideHeightMushroom::RefreshLines(PlaneVector *center, s32 topOffset) {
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

void RideHeightMushroom::AdvanceHeightToward(s32 target) {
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

void RideHeightMushroom::StartMoveSound() {
    Vector soundPos = mPos;
    soundPos.y = soundPos.y + mHeight;
    if (mHeightSpeed < 0) {
        StartSoundIdUnlessRunning(SE_OBJ_TATE_KINO_DOWN, &soundPos);
    } else if (mHeightSpeed > 0) {
        StartSoundIdUnlessRunning(SE_OBJ_TATE_KINO_UP, &soundPos);
    }
}

s32 RideHeightMushroom::GetRiderContactCode() {
    AngleLine *line = mLines;
    AngleLine *linesEnd = line + 3;
    do {
        LineAttachment *attachment = line->mFirstRider;
        while (attachment != NULL) {
            ColliderObject *owner = attachment->mOwner;
            if (owner->mGroup == 1) {
                if ((owner)->mMainTileContact.mContactFlags & TILE_CONTACT_TOP_MASK) {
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

void RideHeightMushroom::StartParticlesAtTop() {
    Vector particlePos = mPos;
    particlePos.y = particlePos.y + mHeight;
    particlePos.y = particlePos.y + 0x18000;
    CreateEmitters118To120At(particlePos);
}

BOOL RideHeightMushroom::AdvanceRemoved(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mCollider.RemoveFromColliderList();
        RemoveLines();
        mDrawFunc = &RideHeightMushroom::NopDraw;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if ((gFlags & mFlagMask) != 0) {
            if (mMovesBothWays != 0) {
                mHeight = mStartHeight;
                mHeightSpeed = 0;
                mCollider.AddToColliderList();
                StartParticlesAtTop();
                SetCurrentFunc(&RideHeightMushroom::AdvanceTowardStartHeight, 0);
            } else {
                SetCurrentFunc(&RideHeightMushroom::AdvanceUntilRidden, 0);
            }
        }
    }
    return TRUE;
}

BOOL RideHeightMushroom::AdvanceUntilRidden(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mHeight = mStartHeight;
        mHeightSpeed = 0;
        AddLines();
        if (mIsFlagControlled != 0) {
            StartParticlesAtTop();
        }
        mDrawFunc = &RideHeightMushroom::FlushBufferAndDrawAtPosition;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mIsFlagControlled != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceVanishing, 0);
        } else if (GetRiderContactCode() != 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceOneWayToRiddenHeight, 0);
        }
    }
    return TRUE;
}

BOOL RideHeightMushroom::AdvanceOneWayToRiddenHeight(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mIsFlagControlled != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceVanishing, 0);
        } else {
            AdvanceHeightToward(mRiddenHeight);
            StartMoveSound();
        }
    }
    return TRUE;
}

BOOL RideHeightMushroom::AdvanceTowardRiddenHeight(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mCollider.AddToColliderList();
        AddLines();
        mDrawFunc = &RideHeightMushroom::FlushBufferAndDrawAtPosition;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mIsFlagControlled != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceVanishing, 0);
        } else if (GetRiderContactCode() != 0) {
            AdvanceHeightToward(mRiddenHeight);
            StartMoveSound();
        } else if (mPlayerTouched != 0) {
            mHeightSpeed = 0;
        } else {
            SetCurrentFunc(&RideHeightMushroom::AdvanceTowardStartHeight, 0);
        }
        mPlayerTouched = 0;
        mCollider.mParams.mOffsetY = mHeight + 0x1d000;
    }
    return TRUE;
}

BOOL RideHeightMushroom::AdvanceTowardStartHeight(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mCollider.AddToColliderList();
        AddLines();
        mDrawFunc = &RideHeightMushroom::FlushBufferAndDrawAtPosition;
    } else if (funcStep != FUNC_STEP_EXIT) {
        if (mIsFlagControlled != 0 && (gFlags & mFlagMask) == 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceVanishing, 0);
        } else if (GetRiderContactCode() != 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceTowardRiddenHeight, 0);
        } else {
            AdvanceHeightToward(mStartHeight);
            StartMoveSound();
        }
        mPlayerTouched = 0;
        mCollider.mParams.mOffsetY = mHeight + 0x1d000;
    }
    return TRUE;
}

BOOL RideHeightMushroom::AdvanceVanishing(s32 funcArgument) {
    s8 funcStep = mCurrentFuncStep;
    if (funcStep == FUNC_STEP_ENTER) {
        mCurrentFuncStep = funcStep + 1;
        mTimer = 16;
        StartParticlesAtTop();
    } else if (funcStep != FUNC_STEP_EXIT) {
        mTimer = mTimer - 1;
        if (mTimer == 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceRemoved, 0);
        }
    }
    return TRUE;
}

const ColliderParams gRideHeightMushroomColliderParams = {0, 0, 0, 0x8000, 4,
                                                          0, 1, 0, 0,      ResolveRideHeightPlayerContact};

s32 RideHeightMushroom::TryInitOnCreate() {
    s32 startSize;
    s32 halfStartHeight;
    AngleLine *lines;
    u32 creationValue;
    s32 startHeight;
    s32 riddenHeight;
    creationValue = mCreationParam;
    u32 startIndex = (creationValue & 0xf0) >> 4;
    u32 riddenIndex = (creationValue & 0xf00) >> 8;
    if (riddenIndex < startIndex) {
        mTextureIndex = 1;
    } else {
        mTextureIndex = 0;
    }
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    if (ZIndexReactiveObject::TryInitOnCreate() == 0) {
        return FALSE;
    }
    startSize = startIndex + 1;
    startHeight = startSize << 16;
    mStartHeight = startHeight;
    mHeight = startHeight;
    mPos.y -= startHeight;
    riddenHeight = ((riddenIndex + 1) << 16) - 0x1000;
    s32 widthBits = creationValue & 0xf;
    s32 widthExtent = widthBits << 15;
    mRiddenHeight = riddenHeight;
    halfStartHeight = startHeight >> 1;
    s32 halfWidth = widthExtent + 0x6000;
    mHalfWidth = halfWidth;
    lines = mLines;
    lines[0].SetupFromArgs(this, 0, halfStartHeight, halfStartHeight + 0x21000, halfWidth, -halfWidth, 0, 0, NULL);
    lines[0].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[0].mLineFlags = POINT_LINE_FLAG_END_BLOCKED | POINT_LINE_FLAG_START_BLOCKED;
    lines[0].mCarryByMovement = 1;
    lines[0].mLineFlags = lines[0].mLineFlags | (POINT_LINE_FLAG_NO_END_EXTENSION | POINT_LINE_FLAG_NO_START_EXTENSION);
    lines[1].SetupFromArgs(this, 0, 0, 0, 0x1138c, 0, -0x12e4, 0, NULL);
    lines[1].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[1].mLineFlags = POINT_LINE_FLAG_START_BLOCKED;
    lines[1].mCarryByMovement = 1;
    lines[1].mLineFlags = lines[1].mLineFlags | POINT_LINE_FLAG_NO_START_EXTENSION;
    lines[2].SetupFromArgs(this, 0, 0, 0, 0, -0x1138c, 0x12e4, 0, NULL);
    lines[2].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
    lines[2].mLineFlags = POINT_LINE_FLAG_END_BLOCKED;
    lines[2].mCarryByMovement = 1;
    lines[2].mLineFlags = lines[2].mLineFlags | POINT_LINE_FLAG_NO_END_EXTENSION;
    {
        PlaneVector centerPos(0, halfStartHeight);
        RefreshLines(&centerPos, halfStartHeight + 0x21000);
    }
    mDrawer.InitSizes(riddenHeight > startHeight ? riddenHeight : startHeight, (u32) startSize << 16, widthBits);
    mHeightSpeed = 0;
    mCollider.SetupCollider(this, &gRideHeightMushroomColliderParams, 0);
    if (riddenHeight > (s32) ((u32) startSize << 16)) {
        mCollider.mParams.mHalfWidth = widthExtent + 0x9000;
    } else {
        mCollider.mParams.mHalfWidth = widthExtent + 0x11000;
    }
    mCollider.mParams.mOffsetY = startHeight + 0x1d000;
    u32 movesBothWays = (creationValue & 0x1000) >> 12;
    mPlayerTouched = 0;
    mMovesBothWays = movesBothWays;
    mDrawFunc = &RideHeightMushroom::FlushBufferAndDrawAtPosition;
    mCurrentFunc = 0;
    if (gCreationFlagMask != 0) {
        mIsFlagControlled = 1;
        SetCurrentFunc(&RideHeightMushroom::AdvanceRemoved, 0);
    } else {
        mIsFlagControlled = 0;
        if (movesBothWays != 0) {
            SetCurrentFunc(&RideHeightMushroom::AdvanceTowardStartHeight, 0);
        } else {
            SetCurrentFunc(&RideHeightMushroom::AdvanceUntilRidden, 0);
        }
    }
    return TRUE;
}

BOOL RideHeightMushroom::AdvanceNormalState() {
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

s32 RideHeightMushroom::DrawObject() {
    (this->*mDrawFunc)();
    return TRUE;
}

s32 RideHeightMushroom::Release() {
    RemoveLines();
    return TRUE;
}
