#include "ov119/path_wiggler.h"
#include "types.h"
#include "ov000/reactive_object.h"
#include "ov010/common.h"
#include "ov010/path_progress_tracker.h"
#include "ov000/common.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "ov000/tile_map_view_ov000.h"
#include "ov000/tile_contact_find.h"
#include "itcm/tile_contact_itcm.h"
#include "model_set_and_texture_getters.h"
#include "heap_block_free_and_resize.h"
#include "fixed12.h"
#include "ov000/collider.h"
#include "ov011/slot_player_state.h"
#include "ov010/slot_player.h"
#include "ov010/slot_zoom.h"
#include "ov010/slot_shakes.h"
#include "main/text_reader_and_canvas.h"
#include "main/line_rider.h"
#include "main/slot_players.h"
#include "ov011/common.h"
#include "main/line_attachment.h"
#include "main/file_ids.h"
#include "autoload_3/scratch_matrix.h"
#include "main/view_bounds_checks.h"
#include "file_references_touch_and_rotation_matrices.h"

// mWaveKind and mKindHistory: the index into the wave tables, named by wave amplitude.
#define PATH_WIGGLER_WAVE_KIND_SMALL 0
#define PATH_WIGGLER_WAVE_KIND_MEDIUM 1
#define PATH_WIGGLER_WAVE_KIND_LARGE 2
#define PATH_WIGGLER_WAVE_KIND_FLAT 3

Process *CreatePathWiggler(void) {
    return new PathWiggler;
}

BOOL LoadPathWigglerFiles(void) {
    s32 i;
    for (i = 0; i < 5; i++) {
        AcquireHeapFileInActiveSlots(gSegmentModelFileIds[i], 0);
    }
    AcquireHeapFileInActiveSlots(FILE_ENEMY_T_HANACHAN_HEAD_NSBCA, 0);
    AcquireHeapFileInActiveSlots(FILE_ENEMY_T_HANACHAN_NSBTP, 0);
    return TRUE;
}

BOOL PathWiggler::TryCreateModelsOrLocateTexture() {
    s32 i;
    NNSG3dResFileHeader *modelFileData = FindSlotFileData(FILE_ENEMY_T_HEAD_NSBMD);
    if (mTHeadNsbmdAndTHanachanHeadNsbca.TryInitModelAndAnm(
            modelFileData, FindSlotFileData(FILE_ENEMY_T_HANACHAN_HEAD_NSBCA), 0, 0, 0) == 0) {
        return FALSE;
    }
    mTHeadNsbmdAndTHanachanHeadNsbca.StartAnimation(0, 0, 0x800, 0);
    if (mTHanachanNsbtp.InitAnimationObjectAndCounter(&mTHeadNsbmdAndTHanachanHeadNsbca.mRenderObject,
                                                      FindSlotFileData(FILE_ENEMY_T_HANACHAN_NSBTP), 0,
                                                      mTHeadNsbmdAndTHanachanHeadNsbca.mTextureResource) == 0) {
        return FALSE;
    }
    mTHanachanNsbtp.StartAnimation(0, 0x40000000, 0x800, 0);
    mWaitTimer = 0;
    for (i = 0; i < 4; i++) {
        if (mSegmentModels[i].InitModelRenderObject(FindSlotFileData(gSegmentModelFileIds[i + 1]), 0, 0) == 0) {
            return FALSE;
        }
    }
    return TRUE;
}

s32 PathWiggler::GetNegatedY(s32 x) {
    return -mPathFollower.mPoints->mY << 12;
}

s32 PathWiggler::TryInitOnCreate() {
    Vector unusedVector;
    s32 i;
    if (TryCreateFittedHeap(0xa0, gProcessHeap) == 0) {
        return FALSE;
    }
    mPathFollower.TryStartOnPath(mCreationParam & 0xf, &mPathPos, &mVelocity, &mMoveSpeed, 0, 0);
    mPos.x = mPathPos.x;
    mPos.y = mPathPos.y;
    mPos.z = mPathPos.z;
    mScale.x = 0x1000;
    mScale.y = 0x1000;
    mScale.z = 0x1000;
    mRotation.mAngleY = gFacingAngleY[0];
    mWaveKind = PATH_WIGGLER_WAVE_KIND_FLAT;
    mWaveCount = 0;
    mWaveAnglePerFrame = 0;
    mSecondTimer = 0;
    mHistoryIndex = 0;
    gTileMapView->StoreScrollLimit(((gViewLeft[0] + gViewWidth[0]) << 4) >> 16, 0);
    if ((u16) (mPathFollower.mPointBits & 0x100)) {
        mPathPointKind = 1;
    } else if ((u16) (mPathFollower.mPointBits & 0x200)) {
        mPathPointKind = 2;
    } else {
        mPathPointKind = 0;
    }
    for (i = 0; i < 232; i++) {
        mHeightHistory[i] = 0;
        mKindHistory[i] = PATH_WIGGLER_WAVE_KIND_FLAT;
    }
    for (i = 0; i < 29; i++) {
        mSegmentOutOfBounds[i] = 1;
        if ((i & 3) != 0) {
            mSegmentKind[i] = i & 3;
        } else if (i != 0) {
            if (i == 28) {
                mSegmentKind[i] = 4;
            } else {
                mSegmentKind[i] = 2;
            }
        } else {
            mSegmentKind[i] = 0;
        }
        mSegmentWaveCount[i] = ((AdvanceRandomAndSetCaller() & 0x7fff) * 15) >> 15;
        if (i != 0) {
            mSegmentPos[i].x = mSegmentPos[i - 1].x - gSegmentSpacing[mSegmentKind[i - 1]];
            mSegmentPos[i].y = GetNegatedY(mSegmentPos[i].x);
            mSegmentPos[i].z = mPos.z;
        } else {
            mSegmentPos[i].x = mPos.x;
            mSegmentPos[i].y = mPos.y;
            mSegmentPos[i].z = mPos.z;
            mSegmentPos[i].x += 0x2000;
        }
        mPrevSegmentPos[i].x = mSegmentPos[i].x;
        mPrevSegmentPos[i].y = mSegmentPos[i].y;
        mPrevSegmentPos[i].z = mSegmentPos[i].z;
        Vector offsetFromPos = ComputeVectorDifference(mSegmentPos[i], mPos);
        mSegmentOffset[i].x = offsetFromPos.x;
        mSegmentOffset[i].y = offsetFromPos.y;
        mSegmentOffset[i].z = offsetFromPos.z;
    }
    mPendingReactions = 1;
    return TRUE;
}

BOOL PathWiggler::AdvanceNormalState() {
    s32 scrollLimitPosX = mSegmentPos[0].x + 0x50000;
    s32 i;
    if (scrollLimitPosX < gSlotRectLeftRightFixed[0][1]) {
        if (scrollLimitPosX > gViewLeft[0] + gViewWidth[0]) {
            gTileMapView->StoreScrollLimit((scrollLimitPosX << 4) >> 16, 0);
        }
    } else {
        gTileMapView->StoreScrollLimit(0, 0);
    }
    if ((u16) (mPathFollower.mFlags & PATH_FOLLOWER_FLAG_STOPPED) == 0 && mSecondTimer == 0) {
        mWaveCount++;
        if (mWaveCount > 2) {
            mWaveCount = 0;
            if (mPathPointKind == 0) {
                mWaveKind = PATH_WIGGLER_WAVE_KIND_MEDIUM;
            } else {
                mWaveKind = PATH_WIGGLER_WAVE_KIND_SMALL;
            }
        } else {
            mWaveKind = PATH_WIGGLER_WAVE_KIND_SMALL;
        }
        mSecondTimer = gWaveTimerStart[mWaveKind];
        mWaveAnglePerFrame = gWaveAnglePerFrame[mWaveKind];
    }
    if (mPathFollower.AdvanceAlongPath(NULL)) {
        if ((u16) (mPathFollower.mPointBits & 0x400)) {
            mPathPointKind = 3;
        } else {
            mPathPointKind = 0;
        }
    }
    mPos.x = mPathPos.x;
    mPos.y = mPathPos.y;
    mPos.z = mPathPos.z;
    mWaveAngle += mWaveAnglePerFrame;
    if (mWaveAngle < 0) {
        mWaveAngle = 0;
        mWaveAnglePerFrame = 0;
    }
    if (mWaveAngle != 0) {
        mHeightHistory[mHistoryIndex] =
            MUL_FIXED12_ROUNDED(gWaveAmplitude[mWaveKind], FX_SinIdx(mWaveAngle)) >> 12;
        mKindHistory[mHistoryIndex] = mWaveKind;
    } else {
        mHeightHistory[mHistoryIndex] = 0;
        mKindHistory[mHistoryIndex] = PATH_WIGGLER_WAVE_KIND_FLAT;
    }
    for (i = 0; i < 29; i++) {
        s16 historyIndexForSegment;
        LineAttachment *rider;
        mSegmentWaveCount[i]++;
        historyIndexForSegment = mHistoryIndex - i * 8;
        if (historyIndexForSegment < 0) {
            historyIndexForSegment += 232;
        }
        if (i != 0) {
            mSegmentPos[i].x = mSegmentPos[i - 1].x - gSegmentSpacing[mSegmentKind[i - 1]];
            mSegmentPos[i].y = GetNegatedY(mSegmentPos[i].x) + (mHeightHistory[historyIndexForSegment] << 12);
        } else {
            mSegmentPos[i].x = mPos.x;
            mSegmentPos[i].y = mPathPos.y + (mHeightHistory[historyIndexForSegment] << 12);
        }
        if (mSegmentWaveCount[i] & 0x10) {
            mSegmentPos[i].y += 0x800;
        } else {
            mSegmentPos[i].y -= 0x800;
        }
        mPrevSegmentOutOfBounds[i] = mSegmentOutOfBounds[i];
        mSegmentOutOfBounds[i] = IsSegmentOutOfBounds(i);
        if (mPrevSegmentOutOfBounds[i] == 0 && mSegmentOutOfBounds[i] != 0) {
            mSegmentColliders[i].RemoveFromColliderList();
            mRiderCarryLines[i].RemoveFromList();
            if (i == 0) {
                mRiderCarryLines[29].RemoveFromList();
            }
        } else if (mPrevSegmentOutOfBounds[i] != 0 && mSegmentOutOfBounds[i] == 0) {
            mRiderCarryLines[i].SetupFromArgs(this, gSegmentExtent[mSegmentKind[i]], mSegmentOffset[i].x,
                                              mSegmentOffset[i].y, mSegmentOffset[i].x, mSegmentOffset[i].y, -0x4000, 0,
                                              0x10000, 1);
            mRiderCarryLines[i].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
            mRiderCarryLines[i].mLineFlags = 17;
            mRiderCarryLines[i].AddToList();
            if (i == 0) {
                mRiderCarryLines[29].SetupFromArgs(this, 0x12000, mSegmentOffset[i].x + 0x2e000,
                                                   mSegmentOffset[i].y - 0x2000, mSegmentOffset[i].x + 0x2e000,
                                                   mSegmentOffset[i].y - 0x2000, -0x4000, 0, 0x10000, 1);
                mRiderCarryLines[29].mTileType = POINT_LINE_TILE_TYPE_NOT_SLIDE_SLOPE;
                mRiderCarryLines[29].mLineFlags = 17;
                mRiderCarryLines[29].AddToList();
            }
            mSegmentColliders[i].SetupCollider(this, &gSegmentColliderParams, 0);
            mSegmentColliders[i].AddToColliderList();
        }
        {
            Vector segmentOffsetFromPos = ComputeVectorDifference(mSegmentPos[i], mPos);
            mSegmentOffset[i].x = segmentOffsetFromPos.x;
            mSegmentOffset[i].y = segmentOffsetFromPos.y;
            mSegmentOffset[i].z = segmentOffsetFromPos.z;
        }
        if (mSegmentOutOfBounds[i] == 0) {
            s32 offsetY = mSegmentOffset[i].y;
            s32 offsetX = mSegmentOffset[i].x;
            mRiderCarryLines[i].mOffset.mX = offsetX;
            mRiderCarryLines[i].mOffset.mY = offsetY;
            for (rider = mRiderCarryLines[i].mFirstRider; rider != NULL; rider = rider->mNextObject) {
                ColliderObject *riderOwner = rider->mOwner;
                if (riderOwner != NULL) {
                    s32 earlierIndexRaw = historyIndexForSegment - 8;
                    s32 earlierHistoryIndex = earlierIndexRaw;
                    u8 waveKindAtSegment = mKindHistory[historyIndexForSegment];
                    mRiderCarryLines[i].mLineFlags &= ~POINT_LINE_FLAG_Y_NOT_CARRIED;
                    if (earlierIndexRaw < 0) {
                        earlierHistoryIndex = earlierIndexRaw + 232;
                    }
                    BOOL isGroupOne = riderOwner->mGroup == 1 ? TRUE : FALSE;
                    if (isGroupOne) {
                        if (waveKindAtSegment == PATH_WIGGLER_WAVE_KIND_LARGE) {
                            s16 earlierHeight = mHeightHistory[earlierHistoryIndex];
                            s16 currentHeight = mHeightHistory[historyIndexForSegment];
                            if (currentHeight > earlierHeight) {
                                if (currentHeight << 12 > gWaveAmplitude[waveKindAtSegment] >> 1) {
                                    ((SlotPlayer *) riderOwner)
                                        ->TryJumpWithSpeedIgnoreJumpKey(
                                            gPathWigglerJumpSpeedByWaveKind[waveKindAtSegment],
                                            gNoGravityTimerByWaveKind[waveKindAtSegment], 0, 1, 0);
                                }
                            }
                            mRiderCarryLines[i].mLineFlags |= POINT_LINE_FLAG_Y_NOT_CARRIED;
                        }
                    } else {
                        if (waveKindAtSegment == PATH_WIGGLER_WAVE_KIND_LARGE) {
                            s16 earlierHeight = mHeightHistory[earlierHistoryIndex];
                            s16 currentHeight = mHeightHistory[historyIndexForSegment];
                            if (currentHeight > earlierHeight) {
                                if (currentHeight << 12 > gWaveAmplitude[waveKindAtSegment] >> 1) {
                                    riderOwner->mVelocity.y = gVelocityYByWaveKind[waveKindAtSegment];
                                }
                            }
                            mRiderCarryLines[i].mLineFlags |= POINT_LINE_FLAG_Y_NOT_CARRIED;
                        }
                    }
                }
            }
            mRiderCarryLines[i].RefreshPointsFromOwner();
            mRiderCarryLines[i].CarryRidersAlongLine();
            if (i == 0) {
                s32 extraLineOffsetY = mSegmentOffset[i].y - 0x2000;
                s32 extraLineOffsetX = mSegmentOffset[i].x + 0x2e000;
                mRiderCarryLines[29].mOffset.mX = extraLineOffsetX;
                mRiderCarryLines[29].mOffset.mY = extraLineOffsetY;
                for (rider = mRiderCarryLines[29].mFirstRider; rider != NULL; rider = rider->mNextObject) {
                    ColliderObject *riderOwner = rider->mOwner;
                    if (riderOwner != NULL) {
                        s32 earlierIndexRaw = historyIndexForSegment - 8;
                        s32 earlierHistoryIndex = earlierIndexRaw;
                        u8 waveKindAtSegment = mKindHistory[historyIndexForSegment];
                        mRiderCarryLines[29].mLineFlags &= ~POINT_LINE_FLAG_Y_NOT_CARRIED;
                        if (earlierIndexRaw < 0) {
                            earlierHistoryIndex = earlierIndexRaw + 232;
                        }
                        BOOL isGroupOne = riderOwner->mGroup == 1 ? TRUE : FALSE;
                        if (isGroupOne) {
                            if (waveKindAtSegment == PATH_WIGGLER_WAVE_KIND_LARGE) {
                                s16 earlierHeight = mHeightHistory[earlierHistoryIndex];
                                s16 currentHeight = mHeightHistory[historyIndexForSegment];
                                if (currentHeight > earlierHeight) {
                                    if (currentHeight << 12 > gWaveAmplitude[waveKindAtSegment] >> 1) {
                                        ((SlotPlayer *) riderOwner)
                                            ->TryJumpWithSpeedIgnoreJumpKey(
                                                gPathWigglerJumpSpeedByWaveKind[waveKindAtSegment],
                                                gNoGravityTimerByWaveKind[waveKindAtSegment], 0, 1, 0);
                                    }
                                }
                                mRiderCarryLines[29].mLineFlags |= POINT_LINE_FLAG_Y_NOT_CARRIED;
                            }
                        } else {
                            if (waveKindAtSegment == PATH_WIGGLER_WAVE_KIND_LARGE) {
                                s16 earlierHeight = mHeightHistory[earlierHistoryIndex];
                                s16 currentHeight = mHeightHistory[historyIndexForSegment];
                                if (currentHeight > earlierHeight) {
                                    if (currentHeight << 12 > gWaveAmplitude[waveKindAtSegment] >> 1) {
                                        riderOwner->mVelocity.y = gVelocityYByWaveKind[waveKindAtSegment];
                                    }
                                }
                                mRiderCarryLines[29].mLineFlags |= POINT_LINE_FLAG_Y_NOT_CARRIED;
                            }
                        }
                    }
                }
                mRiderCarryLines[29].RefreshPointsFromOwner();
                mRiderCarryLines[29].CarryRidersAlongLine();
            }
            s32 colliderOffsetY = mSegmentOffset[i].y - gSegmentExtent[mSegmentKind[i]] + 0x8000;
            s32 colliderOffsetX = mSegmentOffset[i].x;
            mSegmentColliders[i].mParams.mOffsetX = colliderOffsetX;
            mSegmentColliders[i].mParams.mOffsetY = colliderOffsetY;
            s32 segmentExtent = gSegmentExtent[mSegmentKind[i]];
            mSegmentColliders[i].mParams.mHalfWidth = segmentExtent;
            mSegmentColliders[i].mParams.mHalfHeight = segmentExtent;
            mSegmentColliders[i].ResetContactsKeepPrevBits();
        }
        mPrevSegmentPos[i].x = mSegmentPos[i].x;
        mPrevSegmentPos[i].y = mSegmentPos[i].y;
        mPrevSegmentPos[i].z = mSegmentPos[i].z;
    }
    mTHeadNsbmdAndTHanachanHeadNsbca.mFrameIndexCounter.AdvanceFrame();
    if (mWaitTimer != 0) {
        mWaitTimer--;
    } else {
        mTHanachanNsbtp.AdvanceAnimationFrame();
        if (mTHanachanNsbtp.mFrameCounter.IsAtEnd()) {
            mTHanachanNsbtp.SetFrameIndex(0);
            mWaitTimer = 0x60;
        }
    }
    mHistoryIndex++;
    if (mHistoryIndex >= 232) {
        mHistoryIndex -= 232;
    }
    return TRUE;
}

const u8 gWaveTimerStart[4] = {0x30, 0x30, 0x30, 0x30};
const s8 gNoGravityTimerByWaveKind[4] = {0, 0, 0x10, 0};
const s16 gVelocityYByWaveKind[4] = {0, 0, 0x5000, 0};
const s16 gWaveAnglePerFrame[4] = {0x400, 0x480, 0x300, 0};
const s16 gPathWigglerJumpSpeedByWaveKind[4] = {0, 0, 0x2000, 0};
const s32 gWaveAmplitude[4] = {0xe000, 0x26000, 0x3e000, 0};
const u32 gSegmentModelFileIds[5] = {FILE_ENEMY_T_HEAD_NSBMD, FILE_ENEMY_T_BODY01_NSBMD, FILE_ENEMY_T_BODY02_NSBMD,
                                     FILE_ENEMY_T_BODY03_NSBMD, FILE_ENEMY_T_BODY04_NSBMD};
const s32 gSegmentSpacing[5] = {0x32000, 0x30000, 0x2e000, 0x2e000, 0x2e000};
const s32 gSegmentExtent[5] = {0x28000, 0x22000, 0x26000, 0x22000, 0x26000};
const ColliderParams gSegmentColliderParams = {
    0, 0x8000, 0x8000, 0x8000, 4, 0, 0x93, 0, 0, (ColliderContactFn) ApplySegmentShiftToObject};

s32 PathWiggler::DrawObject() {
    Vector drawPos;
    Rotation drawRotation;
    Vector drawScale;
    s32 i;
    for (i = 0; i < 29; i++) {
        if (mSegmentHidden[i] != 0) {
            continue;
        }
        drawPos.x = mSegmentPos[i].x;
        drawPos.y = mSegmentPos[i].y;
        drawPos.z = mSegmentPos[i].z;
        drawPos.z -= i << 17;
        drawRotation.mAngleX = mRotation.mAngleX;
        drawRotation.mAngleY = mRotation.mAngleY;
        drawRotation.mAngleZ = mRotation.mAngleZ;
        CallWrapPositionFunc(&drawPos, &drawRotation, 1);
        WriteTranslationMatrix(&gScratchMatrix, drawPos.x, drawPos.y, drawPos.z);
        ConcatRotationsYXZ(&gScratchMatrix, drawRotation.mAngleX, drawRotation.mAngleY, drawRotation.mAngleZ);
        drawScale.x = mScale.x;
        drawScale.y = mScale.y;
        drawScale.z = mScale.z;
        if (mSegmentKind[i] == 0) {
            s32 enlargedScaleZ = mScale.z + 0x400;
            s32 enlargedScaleY = mScale.y + 0x400;
            s32 enlargedScaleX = mScale.x + 0x400;
            drawScale.x = enlargedScaleX;
            drawScale.y = enlargedScaleY;
            drawScale.z = enlargedScaleZ;
        } else if (mSegmentKind[i] & 1) {
            s32 enlargedScaleZ = mScale.z + 0x300;
            s32 enlargedScaleY = mScale.y + 0x300;
            s32 enlargedScaleX = mScale.x + 0x300;
            drawScale.x = enlargedScaleX;
            drawScale.y = enlargedScaleY;
            drawScale.z = enlargedScaleZ;
        }
        if (mSegmentKind[i] == 0) {
            mTHeadNsbmdAndTHanachanHeadNsbca.mDrawMatrix = gScratchMatrix;
            mTHeadNsbmdAndTHanachanHeadNsbca.DrawWithScale(&drawScale);
        } else {
            mSegmentModels[mSegmentKind[i] - 1].mDrawMatrix = gScratchMatrix;
            mSegmentModels[mSegmentKind[i] - 1].DrawWithScale(&drawScale);
        }
    }
    return TRUE;
}

void PathWiggler::NotifyEndRequested() {}

s32 PathWiggler::Release() {
    s32 i;
    for (i = 0; i < 30; i++) {
        mRiderCarryLines[i].RemoveFromList();
    }
    gIsAutoScrollActive[0] = 1;
    return TRUE;
}

BOOL PathWiggler::IsSegmentOutOfBounds(s32 segmentIndex) {
    if (gCourseSetupFlags & 2) {
        return FALSE;
    }
    BoundsRect boundsRect;
    Vector segmentPosPlusOffset;
    if (segmentIndex != 0) {
        segmentPosPlusOffset = ComputeVectorSum(mSegmentPos[segmentIndex], mSegmentOffset[segmentIndex]);
        boundsRect.mHalfWidth = gSegmentExtent[mSegmentKind[segmentIndex]] + 0x6000;
        boundsRect.mHalfHeight = gSegmentExtent[mSegmentKind[segmentIndex]] + 0x6000;
        boundsRect.mOffsetX = mSegmentOffset[segmentIndex].x;
        boundsRect.mOffsetY = mSegmentOffset[segmentIndex].y;
        if (IsBoundsOutsideEverySlotView(&mPos, &boundsRect, mContainingRectId) != 0 ||
            IsBoundsOutsideRectById(&mPos, &boundsRect, mContainingRectId) != 0) {
            return TRUE;
        }
    } else {
        segmentPosPlusOffset = ComputeVectorSum(mSegmentPos[0], mSegmentOffset[0]);
        boundsRect.mHalfWidth = gSegmentExtent[0] + 0x10000;
        boundsRect.mHalfHeight = gSegmentExtent[0] + 0x18000;
        boundsRect.mOffsetX = mSegmentOffset[0].x + 0x10000;
        boundsRect.mOffsetY = mSegmentOffset[0].y + 0x18000;
        if (IsBoundsOutsideEverySlotView(&mPos, &boundsRect, mContainingRectId) != 0 ||
            IsBoundsOutsideRectById(&mPos, &boundsRect, mContainingRectId) != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

BOOL PathWiggler::IsOutsideView() {
    BoundsRect boundsRect;
    Vector segmentPosPlusOffset;
    s32 i;
    mSegmentHidden[0] = 0;
    segmentPosPlusOffset = ComputeVectorSum(mSegmentPos[0], mSegmentOffset[0]);
    boundsRect.mHalfWidth = gSegmentExtent[0] + 0x10000;
    boundsRect.mHalfHeight = gSegmentExtent[0] + 0x18000;
    boundsRect.mOffsetX = mSegmentOffset[0].x + 0x10000;
    boundsRect.mOffsetY = mSegmentOffset[0].y + 0x18000;
    if (IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot) != 0) {
        mSegmentHidden[0] = 1;
    }
    for (i = 1; i < 29; i++) {
        mSegmentHidden[i] = 0;
        segmentPosPlusOffset = ComputeVectorSum(mSegmentPos[i], mSegmentOffset[i]);
        boundsRect.mHalfWidth = gSegmentExtent[mSegmentKind[i]] + 0x6000;
        boundsRect.mHalfHeight = gSegmentExtent[mSegmentKind[i]] + 0x6000;
        boundsRect.mOffsetX = mSegmentOffset[i].x;
        boundsRect.mOffsetY = mSegmentOffset[i].y;
        if (IsBoundsOutsideView(&mPos, &boundsRect, gCurrentSlot) != 0) {
            mSegmentHidden[i] = 1;
        }
    }
    return FALSE;
}

BOOL ApplySegmentShiftToObject(Collider *segmentCollider, Collider *otherCollider) {
    ReactiveObject *object = (ReactiveObject *) otherCollider->mOwner;
    s32 shift = segmentCollider->mHalfOverlapColumns[0];
    if (object->mGroup == 1) {
        shift = shift * 2;
        s32 allowance = otherCollider->mParams.mHalfWidth;
        s32 absShift = shift < 0 ? -shift : shift;
        if (absShift > allowance) {
            if (shift > 0) {
                shift -= allowance;
            } else {
                shift += allowance;
            }
            object->mPos.x -= shift;
            if (((shift & 0x80000000) >> 31) == object->mFacing) {
                object->mMoveSpeed = 0;
            }
        }
    }
    return TRUE;
}

inline PathWiggler::~PathWiggler() {}

ProcessKindRecord gPathWigglerRecord = {{CreatePathWiggler, 0xe0, 0xb2}, LoadPathWigglerFiles};
