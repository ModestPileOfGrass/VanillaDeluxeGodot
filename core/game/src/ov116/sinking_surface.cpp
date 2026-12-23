#include "ov116/surface_drawer.h"
#include "fixed12.h"
#include "ov116/mominoki.h"
#include "registers.h"
#include "ov000/reactive_object.h"
#include "ov010/hanging_strip.h"
#include "ov010/rotating_platform.h"
#include "ov010/three_part_quad.h"
#include "ov010/tile_follower_platform_scale.h"
#include "ov010/rotated_strip.h"
#include "ov010/coin.h"
#include "types.h"
#include "autoload_2/process_create_delete.h"
#include "ov010/tiled_part_quad_bar.h"
#include "ov011/slot_player_state.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "file_references_touch_and_rotation_matrices.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "model_material_set.h"
#include "geometry_flush_and_node_opcodes.h"
#include "background_pointer_getters.h"
#include "ov116/common.h"
#include "ov116/sinking_surface.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/path_progress_tracker.h"
#include "ov010/slot_shakes.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "ov011/common.h"
#include "main/sound_requests.h"
#include "main/smoothed_value.h"
#include "main/emitter_managers.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "neighbor_slope_rules.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/line_attachment.h"
#include "heap_block_free_and_resize.h"

Process *CreateSinkingSurface(void) {
    return new SinkingSurface;
}

BOOL LoadIYukiYukaNsbtxWrapper(void) {
    LoadIYukiYukaNsbtx();
    return TRUE;
}

BOOL SinkingSurface::TryCreateModelsOrLocateTexture() {
    return ((SurfaceDrawer *) &mDrawer)->TryLocateIYukiYukaTexture();
}

void SinkingSurface::InitPoints() {
    MIi_CpuClear32(0, mSurfacePoints, 0x198);
    s32 columnPosition = -0x84000;
    PlaneVector *pointPtr = mSurfacePoints;
    PlaneVector *pointsEndPtr = mSurfacePointsEnd;
    do {
        pointPtr->mX = columnPosition;
        pointPtr->mY = 0x10000;
        pointPtr++;
        columnPosition += 0x8000;
    } while (pointPtr < pointsEndPtr);
    MIi_CpuCopy32(mSurfacePoints, mDrawPoints, 0x198);
}

void SinkingSurface::InitSegments() {
    TwoPointLine *segmentPtr = mSegments;
    TwoPointLine *segmentsEndPtr = mSegmentsEnd;
    PlaneVector *pointPtr = mSurfacePoints;
    do {
        segmentPtr->SetupFromArgs(this, pointPtr->mX, pointPtr->mY, pointPtr[1].mX, pointPtr[1].mY);
        segmentPtr->mLineFlags |= 1;
        segmentPtr->mTileType = 12;
        segmentPtr->AddToList();
        segmentPtr++;
        pointPtr++;
    } while (segmentPtr < segmentsEndPtr);
}

void SinkingSurface::ClearSlopedFlags() {
    TwoPointLine *segmentPtr = mSegments;
    TwoPointLine *segmentsEndPtr = mSegmentsEnd;
    do {
        segmentPtr->mLineFlags &= ~POINT_LINE_FLAG_SLOPED;
        segmentPtr++;
    } while (segmentPtr < segmentsEndPtr);
}

void SinkingSurface::UpdateTargetsFromRiders() {
    u8 slotPresence[2] = {0, 0};
    s32 segmentIndex = 0;
    do {
        for (LineAttachment *riderLink = mSegments[segmentIndex].mFirstRider; riderLink != NULL;
             riderLink = riderLink->mNextObject) {
            SlotPlayer *rider = (SlotPlayer *) riderLink->mOwner;
            if (rider->mGroup != 1) {
                continue;
            }
            s32 powerBefore = rider->mPower;
            u32 groundPoundDive = rider->mMotionFlags & PLAYER_FLAG_GROUND_POUND_DIVE;
            if ((powerBefore == 4 ? 1 : 0) && groundPoundDive == 0) {
                rider->mExtraFlags |= PLAYER_FLAG_TINY_ON_SINKING_SURFACE;
                continue;
            }
            s32 ownerSlot = rider->mOwnerSlot;
            if ((u32) ownerSlot >= 2) {
                continue;
            }
            slotPresence[ownerSlot] = 1;
            if (mSlotOnSurface[ownerSlot] == 0) {
                rider->CreateEmitterPair();
            }
            s32 power = rider->mPower;
            s32 surfaceColumn = segmentIndex;
            s32 surfaceEndColumn;
            const s32 *surfaceProfilePtr;
            s32 drawColumn = segmentIndex;
            s32 drawEndColumn;
            const s32 *drawProfilePtr;
            if (power == 3 ? 1 : 0) {
                surfaceColumn -= 2;
                drawColumn -= 1;
                surfaceProfilePtr = gSurfaceTargetsPowerGiant;
                surfaceEndColumn = surfaceColumn + 7;
                drawProfilePtr = gDrawTargetsPowerGiant;
                drawEndColumn = drawColumn + 7;
            } else if (power == 4 ? 1 : 0) {
                surfaceEndColumn = segmentIndex + 2;
                surfaceProfilePtr = gSurfaceTargetsPowerTiny;
                drawProfilePtr = gDrawTargetsPowerTiny;
                drawEndColumn = surfaceEndColumn;
            } else if (power == 0 ? 1 : 0) {
                surfaceColumn -= 1;
                surfaceProfilePtr = gSurfaceTargetsPower0;
                drawProfilePtr = gDrawTargetsPower0;
                surfaceEndColumn = surfaceColumn + 3;
                drawEndColumn = segmentIndex + 2;
            } else {
                surfaceColumn -= 2;
                surfaceProfilePtr = gSurfaceTargetsPowerOther;
                surfaceEndColumn = surfaceColumn + 5;
                drawProfilePtr = gDrawTargetsPowerOther;
                drawEndColumn = segmentIndex + 2;
            }
            for (; surfaceColumn < surfaceEndColumn; surfaceProfilePtr++, surfaceColumn++) {
                if (surfaceColumn > 2 && surfaceColumn < mLastSegmentIndex - 1) {
                    s32 surfaceTarget = *surfaceProfilePtr;
                    mSurfaceTargets[surfaceColumn] = surfaceTarget;
                    if (groundPoundDive != 0) {
                        mSurfacePoints[surfaceColumn].mY = surfaceTarget;
                    }
                }
            }
            for (; drawColumn < drawEndColumn; drawProfilePtr++, drawColumn++) {
                if (drawColumn > 2 && drawColumn < mLastSegmentIndex - 1) {
                    s32 drawTarget = *drawProfilePtr;
                    mDrawTargets[drawColumn] = drawTarget;
                    if (groundPoundDive != 0) {
                        mDrawPoints[drawColumn].mY = drawTarget;
                    }
                }
            }
        }
        segmentIndex++;
    } while (segmentIndex < mLastSegmentIndex + 1);
    __builtin_memcpy(mSlotOnSurface, slotPresence, sizeof(mSlotOnSurface));
}

void SinkingSurface::ClampTargetsToSlope() {
    s32 leftBound = 0x10000;
    u32 leftIndex = 3;
    u32 leftEnd = mLastSegmentIndex - 3;
    while (leftIndex < leftEnd) {
        leftBound -= 0xa000;
        if (mSurfaceTargets[leftIndex] < leftBound) {
            mSurfaceTargets[leftIndex] = leftBound;
        }
        leftIndex++;
    }
    s32 rightBound = 0x10000;
    for (u32 rightIndex = mLastSegmentIndex - 2; rightIndex > 3; rightIndex--) {
        rightBound -= 0xa000;
        if (mSurfaceTargets[rightIndex] < rightBound) {
            mSurfaceTargets[rightIndex] = rightBound;
        }
    }
}

void SinkingSurface::UpdateSurfaceHeights() {
    s32 *targetPtr = mSurfaceTargets;
    PlaneVector *pointPtr = mSurfacePoints;
    PlaneVector *pointsEndPtr = mSurfacePointsEnd;
    do {
        s32 target = *targetPtr++;
        s32 height = pointPtr->mY;
        s32 gap = target - height;
        if (gap < 0) {
            s32 movement = MUL_FIXED12_ROUNDED(gap, 0xc00);
            if (movement > -0x200) {
                movement = -0x200;
            } else if (movement < -0x4000) {
                movement = -0x4000;
            }
            height += movement;
            if (target - height > 0) {
                height = target;
            }
        } else {
            s32 movement = gap >> 5;
            if (movement < 0x200) {
                movement = 0x200;
            }
            height += movement;
            if (target - height < 0) {
                height = target;
            }
        }
        pointPtr->mY = height;
        pointPtr++;
    } while (pointPtr < pointsEndPtr);
}

void SinkingSurface::UpdateDrawHeights() {
    s32 *targetPtr = mDrawTargets;
    PlaneVector *pointPtr = mDrawPoints;
    PlaneVector *pointsEndPtr = mDrawPointsEnd;
    do {
        s32 target = *targetPtr++;
        s32 height = pointPtr->mY;
        s32 gap = target - height;
        if (gap < 0) {
            s32 movement = MUL_FIXED12_ROUNDED(gap, 0x300) - 0x80;
            if (movement < -0x1000) {
                movement = -0x1000;
            }
            height += movement;
            if (target - height > 0) {
                height = target;
            }
        } else {
            s32 movement = (gap >> 5) + 0x80;
            if (movement > 0x1000) {
                movement = 0x1000;
            }
            height += movement;
            if (target - height < 0) {
                height = target;
            }
        }
        pointPtr->mY = height;
        pointPtr++;
    } while (pointPtr < pointsEndPtr);
}

void SinkingSurface::UpdateSegments() {
    TwoPointLine *segmentPtr = mSegments;
    TwoPointLine *lastSegmentPtr = mSegmentsEnd - 1;
    PlaneVector *pointPtr = mSurfacePoints;
    do {
        segmentPtr->SortCoordinatesLeftToRight(pointPtr->mX, pointPtr->mY, pointPtr[1].mX, pointPtr[1].mY);
        if (pointPtr->mY != pointPtr[1].mY) {
            segmentPtr->mLineFlags |= POINT_LINE_FLAG_SLOPED;
            segmentPtr[1].mLineFlags |= POINT_LINE_FLAG_SLOPED;
        }
        segmentPtr++;
        pointPtr++;
    } while (segmentPtr < lastSegmentPtr);
    segmentPtr->SortCoordinatesLeftToRight(pointPtr->mX, pointPtr->mY, pointPtr[1].mX, pointPtr[1].mY);
    if (pointPtr->mY != pointPtr[1].mY) {
        segmentPtr->mLineFlags |= POINT_LINE_FLAG_SLOPED;
    }
}

void SinkingSurface::UpdateSegmentPointsFromOwner() {
    TwoPointLine *segmentPtr = mSegments;
    TwoPointLine *segmentsEndPtr = mSegmentsEnd;
    do {
        segmentPtr->RefreshPointsFromOwner();
        segmentPtr++;
    } while (segmentPtr < segmentsEndPtr);
}

s32 SinkingSurface::TryInitOnCreate() {
    if (TryCreateFittedHeap(0x40, gProcessHeap) == 0) {
        return FALSE;
    }
    mPendingReactions = 1;
    mPos.z = 0x180000;
    u8 *slotFlagPtr = mSlotOnSurface;
    slotFlagPtr[0] = 0;
    slotFlagPtr[1] = 0;
    s32 widthParam = mCreationParam & 0xf;
    ((SurfaceDrawer *) &mDrawer)->InitTextureParams();
    s32 lastSegmentIndex = (widthParam + 1) * 2;
    mLastSegmentIndex = lastSegmentIndex;
    mTargetByteCount = (lastSegmentIndex + 2) << 2;
    mSurfacePointsEnd = &mSurfacePoints[2] + lastSegmentIndex;
    mDrawPointsEnd = &mDrawPoints[2] + lastSegmentIndex;
    mSegmentsEnd = &mSegments[1] + lastSegmentIndex;
    InitPoints();
    InitSegments();
    return TRUE;
}

BOOL SinkingSurface::AdvanceNormalState() {
    if (RequestEndIfOutOfBounds(0) != 0) {
        return TRUE;
    }
    MIi_CpuClear32(0x10000, mSurfaceTargets, mTargetByteCount);
    MIi_CpuClear32(0x10000, mDrawTargets, mTargetByteCount);
    ClearSlopedFlags();
    UpdateTargetsFromRiders();
    ClampTargetsToSlope();
    UpdateSurfaceHeights();
    UpdateDrawHeights();
    UpdateSegments();
    UpdateSegmentPointsFromOwner();
    return TRUE;
}

s32 SinkingSurface::DrawObject() {
    NNS_G3dGeFlushBuffer();
    G3_LoadMtx43(&gViewMatrix);
    Vector drawPos(mPos);
    drawPos.x &= -0x1000;
    drawPos.y &= -0x1000;
    ((SurfaceDrawer *) &mDrawer)->DrawSurface(&drawPos, mDrawPoints, mDrawPointsEnd, mCurvePoints);
    return TRUE;
}

ProcessKindRecord gSinkingSurfaceRecord = {{CreateSinkingSurface, 0xc8, 0xf7}, LoadIYukiYukaNsbtxWrapper};
const s32 gDrawTargetsPower0[2] = {0xd800, 0xd800};
const s32 gDrawTargetsPowerOther[2] = {0xb000, 0xb000};
const s32 gSurfaceTargetsPowerTiny[2] = {0xb000, 0xb000};
const s32 gDrawTargetsPowerTiny[2] = {0xec00, 0xec00};
const s32 gSurfaceTargetsPower0[3] = {0x6000, 0x6000, 0x6000};
const s32 gSurfaceTargetsPowerOther[5] = {0x6000, -0x4000, -0x4000, -0x4000, 0x6000};
const s32 gSurfaceTargetsPowerGiant[7] = {0x6000, -0x4000, -0x4000, -0x4000, -0x4000, -0x4000, 0x6000};
const s32 gDrawTargetsPowerGiant[7] = {0xd800, 0xb000, 0xb000, 0xb000, 0xb000, 0xb000, 0xd800};
