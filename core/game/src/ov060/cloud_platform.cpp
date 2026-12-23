#include "ov060/cloud_surface_drawer.h"
#include "ov060/cloud_platform.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "main/second_startup_screen.h"
#include "main/file_slot.h"
#include "main/model_render.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/display_and_geometry_init.h"
#include "main/file_slot_loading.h"
#include "main/line_attachment.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "ov010/hanging_strip.h"
#include "ov011/slot_player_state.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "heap_block_free_and_resize.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "geometry_flush_and_node_opcodes.h"

Process *CreateCloudPlatform(void) {
    return new CloudPlatform;
}

BOOL LoadIKumoNsbtxWrapper(void) {
    LoadIKumoNsbtx();
    return TRUE;
}

BOOL CloudPlatform::TryCreateModelsOrLocateTexture() {
    return mDrawer.TryLocateIKumoTexture();
}

void CloudPlatform::InitPoints() {
    MIi_CpuClear32(0, mCollisionPoints, 0x1b0);
    s32 horizontalPosition = -0x118000;
    PlaneVector *point = mCollisionPoints;
    PlaneVector *pointsEnd = mCollisionPointsEnd;
    do {
        point->mX = horizontalPosition;
        point->mY = 0x10000;
        point++;
        horizontalPosition += 0x10000;
    } while (point < pointsEnd);
    MIi_CpuCopy32(mCollisionPoints, mControlPoints, 0x1b0);
    mCollisionPoints[0].mX = -0x114000;
    point[-1].mX = horizontalPosition - 0x14000;
}

void CloudPlatform::InitSegments() {
    TwoPointLine *segment = mSegments;
    TwoPointLine *segmentsEnd = mSegmentsEnd;
    PlaneVector *point = mCollisionPoints;
    do {
        segment->SetupFromArgs(this, point[0].mX, point[0].mY, point[1].mX, point[1].mY);
        segment->mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
        segment->AddToList();
        segment++;
        point++;
    } while (segment < segmentsEnd);
}

void CloudPlatform::UpdateSinkTargets() {
    s32 segmentIndex = 0;
    SlotOnSurfaceFlags onSurface = {0};
    do {
        LineAttachment *riderNode = mSegments[segmentIndex].mFirstRider;
        while (riderNode != NULL) {
            ColliderObject *riderObject = riderNode->mOwner;
            SlotPlayerState *player = (SlotPlayerState *) riderObject;
            if (player->mGroup == 1) {
                s8 power = player->mPower;
                u32 playerFlags = player->mMotionFlags;
                BOOL isTiny = power == 4;
                u32 diveFlag = playerFlags & PLAYER_FLAG_GROUND_POUND_DIVE;
                if (isTiny == 0 || diveFlag != 0) {
                    u32 slot = player->mOwnerSlot;
                    if (slot < 2) {
                        onSurface.mFlagBySlot[slot] = 1;
                        if (mSlotOnSurface.mFlagBySlot[slot] == 0) {
                            CreateEmitterAt(0xa8, &riderObject->mPos);
                        }
                        s32 collisionIndex = segmentIndex;
                        s32 collisionEnd;
                        const s32 *collisionTable;
                        s32 controlIndex = segmentIndex;
                        s8 powerAtTable = player->mPower;
                        s32 controlEnd;
                        const s32 *controlTable;
                        BOOL isGiant = powerAtTable == 3;
                        if (isGiant != 0) {
                            collisionIndex--;
                            controlIndex--;
                            collisionTable = gGiantCollisionTargets;
                            collisionEnd = collisionIndex + 5;
                            controlTable = gGiantControlTargets;
                            controlEnd = controlIndex + 5;
                        } else {
                            BOOL isTinyForTable = powerAtTable == 4;
                            if (isTinyForTable != 0) {
                                collisionTable = gTinyCollisionTargets;
                                controlTable = gTinyControlTargets;
                                collisionEnd = segmentIndex + 2;
                                controlEnd = collisionEnd;
                            } else {
                                collisionIndex--;
                                collisionTable = gDefaultCollisionTargets;
                                controlTable = gDefaultControlTargets;
                                collisionEnd = collisionIndex + 4;
                                controlEnd = segmentIndex + 2;
                            }
                        }
                        for (; collisionIndex < collisionEnd; collisionTable++, collisionIndex++) {
                            if (collisionIndex >= 0 && collisionIndex < mLastSegmentIndex + 2) {
                                s32 targetHeight = *collisionTable;
                                mCollisionTargets[collisionIndex] = targetHeight;
                                if (diveFlag != 0) {
                                    mCollisionPoints[collisionIndex].mY = targetHeight;
                                }
                            }
                        }
                        for (; controlIndex < controlEnd; controlTable++, controlIndex++) {
                            if (controlIndex >= 0 && controlIndex < mLastSegmentIndex + 2) {
                                s32 targetHeight = *controlTable;
                                mControlTargets[controlIndex] = targetHeight;
                                if (diveFlag != 0) {
                                    mControlPoints[controlIndex].mY = targetHeight;
                                }
                            }
                        }
                    }
                }
            }
            riderNode = riderNode->mNextObject;
        }
        segmentIndex++;
    } while (segmentIndex < mLastSegmentIndex + 1);
    __builtin_memcpy(&mSlotOnSurface, &onSurface, sizeof(mSlotOnSurface));
}

void CloudPlatform::UpdateCollisionPointHeights() {
    s32 *targetPtr = mCollisionTargets;
    PlaneVector *point = mCollisionPoints;
    PlaneVector *pointsEnd = mCollisionPointsEnd;
    do {
        s32 target = *targetPtr++;
        s32 height = point->mY;
        s32 delta = target - height;
        if (delta < 0) {
            delta = (delta >> 2) - 0x200;
            if (delta < -0x4000) {
                delta = -0x4000;
            }
            height += delta;
            if (target - height > 0) {
                height = target;
            }
        } else {
            delta = (delta >> 3) + 0x200;
            if (delta > 0x4000) {
                delta = 0x4000;
            }
            height += delta;
            if (target - height < 0) {
                height = target;
            }
        }
        point->mY = height;
        point++;
    } while (point < pointsEnd);
}

void CloudPlatform::UpdateControlPointHeights() {
    s32 *targetPtr = mControlTargets;
    PlaneVector *point = mControlPoints;
    PlaneVector *pointsEnd = mControlPointsEnd;
    do {
        s32 target = *targetPtr++;
        s32 height = point->mY;
        s32 delta = target - height;
        if (delta < 0) {
            delta = (delta >> 3) - 0x100;
            if (delta < -0x2000) {
                delta = -0x2000;
            }
            height += delta;
            if (target - height > 0) {
                height = target;
            }
        } else {
            delta = (delta >> 4) + 0x100;
            if (delta > 0x2000) {
                delta = 0x2000;
            }
            height += delta;
            if (target - height < 0) {
                height = target;
            }
        }
        point->mY = height;
        point++;
    } while (point < pointsEnd);
}

void CloudPlatform::UpdateSegmentEndPoints() {
    TwoPointLine *segment = mSegments;
    TwoPointLine *segmentsEnd = mSegmentsEnd;
    PlaneVector *point = mCollisionPoints;
    do {
        segment->SortCoordinatesLeftToRight(point[0].mX, point[0].mY, point[1].mX, point[1].mY);
        segment++;
        point++;
    } while (segment < segmentsEnd);
}

void CloudPlatform::UpdateSegmentPointsFromOwner() {
    TwoPointLine *segment = mSegments;
    TwoPointLine *segmentsEnd = mSegmentsEnd;
    do {
        segment->RefreshPointsFromOwner();
        segment++;
    } while (segment < segmentsEnd);
}

s32 CloudPlatform::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mPos.z = 0x180000;
    u8 *slotOnSurface = mSlotOnSurface.mFlagBySlot;
    slotOnSurface[0] = 0;
    slotOnSurface[1] = 0;
    u32 creationLowBits = mCreationParam & 0xf;
    mDrawer.InitTextureParams();
    s32 lastSegmentIndex = (creationLowBits + 1) * 2 + 2;
    mLastSegmentIndex = lastSegmentIndex;
    mTargetByteCount = ((creationLowBits + 1) * 2 + 4) << 2;
    mCollisionPointsEnd = &mCollisionPoints[2] + lastSegmentIndex;
    mControlPointsEnd = &mControlPoints[2] + lastSegmentIndex;
    mSegmentsEnd = &mSegments[1] + lastSegmentIndex;
    InitPoints();
    InitSegments();
    s32 boundsHalfWidth = lastSegmentIndex << 15;
    mDrawer.mViewBounds.mOffsetX = boundsHalfWidth - 0x110000;
    mDrawer.mViewBounds.mOffsetY = 0;
    mDrawer.mViewBounds.mHalfWidth = boundsHalfWidth;
    mDrawer.mViewBounds.mHalfHeight = 0x10000;
    return TRUE;
}

BOOL CloudPlatform::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    MIi_CpuClear32(0x10000, mCollisionTargets, mTargetByteCount);
    MIi_CpuClear32(0x10000, mControlTargets, mTargetByteCount);
    UpdateSinkTargets();
    UpdateCollisionPointHeights();
    UpdateControlPointHeights();
    UpdateSegmentEndPoints();
    UpdateSegmentPointsFromOwner();
    return TRUE;
}

s32 CloudPlatform::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPosition(mPos);
    drawPosition.x = drawPosition.x & -0x1000;
    drawPosition.y = drawPosition.y & -0x1000;
    mDrawer.DrawSurface(&drawPosition, mControlPoints, mControlPointsEnd, mCurvePoints);
    return TRUE;
}

BOOL CloudPlatform::IsOutsideView() {
    if (mAlwaysInView != 0) {
        return FALSE;
    }
    if (mBehaviorState == BEHAVIOR_STATE_BEING_CARRIED) {
        return FALSE;
    }
    return IsBoundsOutsideView(&mPos, &mDrawer.mViewBounds, gCurrentSlot) != 0;
}

const s32 gTinyCollisionTargets[2] = {0xb000, 0xb000};
const s32 gTinyControlTargets[2] = {0xd800, 0xd800};
const s32 gDefaultControlTargets[2] = {0xb000, 0xb000};
const s32 gDefaultCollisionTargets[4] = {0x6000, 0x6000, 0x6000, 0x6000};
const s32 gGiantControlTargets[5] = {0xa000, 0xa000, 0xa000, 0xa000, 0xa000};
const s32 gGiantCollisionTargets[5] = {0x4000, 0x4000, 0x4000, 0x4000, 0x4000};

ProcessKindRecord gCloudPlatformRecord = {{CreateCloudPlatform, 0xc9, 0xf8}, LoadIKumoNsbtxWrapper};
