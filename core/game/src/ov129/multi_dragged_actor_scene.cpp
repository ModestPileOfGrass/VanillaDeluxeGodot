#include "autoload_2/sine_table.h"
#include "ov129/supply_sequence_images.h"
#include "main/course_table.h"
#include "ov129/multi_missile_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov130/model_render_default_scale.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "ov129/life_icon_entries.h"
#include "ov129/participant_kind_entries.h"
#include "ov129/entries_and_counters.h"
#include "ov127/upper_entry_records.h"
#include "ov127/dragged_actor_entries.h"
#include "ov127/touch_image_entries.h"
#include "ov127/dropper_sequence_rows.h"
#include "ov127/faller_entry.h"
#include "ov127/dragged_actor_trail_sequences.h"
#include "ov129/run_marker_sequence_images.h"
#include "ov129/aim_marker_sequence_entries.h"
#include "ov129/multi_missile_scene_entries.h"
#include "autoload_2/vector.h"
#include "registers.h"
#include "main/nameplate_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/emitter_managers.h"
#include "geometry_buffer_op_write.h"
#include "main/common.h"
#include "ov129/player_counter_tally.h"
#include "autoload_3/scratch_matrix.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "vram_load_2d_graphics.h"
#include "autoload_2/vector_arithmetic.h"
#include "ov129/multi_roamer_trap_scene.h"
#include "ov129/reflecting_image_entries.h"
#include "ov129/extra_entries_by_image_index.h"
#include "ov129/pen_markers.h"
#include "main/byte_exchange.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/multi_fall_out_scene.h"
#include "ov129/live_pool.h"
#include "ov129/multi_ribbon_character.h"
#include "ov129/multi_ribbon.h"
#include "main/s16_point_xy.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "main/touch_record.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "ov129/multi_find_scene.h"
#include "ov129/multi_jump_scene.h"
#include "timing.h"
// MultiDraggedActor.mPos: clamped to these limits in AdvanceMoveToTouch.
#define MULTI_DRAGGED_ACTOR_MIN_POS_X 0x10000
// MultiDraggedActor.mPos: clamped to these limits in AdvanceMoveToTouch.
#define MULTI_DRAGGED_ACTOR_MAX_POS_X 0xf0000
// MultiDraggedActor.mPos: clamped to these limits in AdvanceMoveToTouch.
#define MULTI_DRAGGED_ACTOR_MIN_POS_Y 0x8000
// MultiDraggedActor.mPos: clamped to these limits in AdvanceMoveToTouch.
#define MULTI_DRAGGED_ACTOR_MAX_POS_Y 0xa8000
#include "fixed_vector_math_3.h"
#include "fixed12.h"

static inline const s16 *GetSineTableEntryPtr(s32 i) {
    return &FX_SinCosTable_[i];
}

static inline PlaneVector *GetPosPtr(MultiDraggedActor *multiDraggedActor) {
    return &multiDraggedActor->mPos;
}

static inline void SubtractVectorInPlace(Vector *minuend, const Vec3 &subtrahend) {
    VEC_Subtract(minuend, &subtrahend, minuend);
}

static inline void WriteGeBufferOp1bTriple(s32 x, s32 y, s32 z) {
    s32 geVector[3];
    geVector[0] = x;
    geVector[1] = y;
    geVector[2] = z;
    NNS_G3dGeBufferOP_N(0x1b, geVector, 3);
}

inline MultiRoamerTrapScene::MultiRoamerTrapScene() {}
s32 gMultiDraggedActorSceneArchiveSlots[2] = {0x24, 0x2f};
KindTableRecord gMultiDraggedActorSceneRecord = {
    {CreateMultiDraggedActorScene, 0x17a, 0x17a}, 1, 0x1e, gMultiDraggedActorSceneArchiveSlots};

MultiDraggedActor::MultiDraggedActor() {}

MultiEdgeShot::MultiEdgeShot() {}

MultiFaller::MultiFaller() {}

Process *CreateMultiDraggedActorScene() {
    return new MultiDraggedActorScene();
}

void MultiEdgeShot::Clear() {
    mPos.mX = 0;
    mPos.mY = 0;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mIsActive = 0;
}

void MultiEdgeShot::Start(PlaneVector *startPos, PlaneVector *velocity) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mVelocity.mX = velocity->mX;
    mVelocity.mY = velocity->mY;
    mIsActive = 1;
}

void MultiEdgeShot::Advance() {
    if (mIsActive == 0) {
        return;
    }
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
    if (mPos.mX < -0x10000 || mPos.mX >= 0x120000 || mPos.mY < -0x20000 || mPos.mY > 0xe0000) {
        mIsActive = 0;
    }
}

void MultiEdgeShot::Draw() {
    if (mIsActive == 0) {
        return;
    }
    DrawEntriesOnLower(gDraggedActorSingleEntryPointer, mPos.mX / 4096, mPos.mY / 4096, -1, -1);
}

BOOL MultiEdgeShot::IsWithinRadius(PlaneVector *targetPos) {
    PlaneVector delta = ComputePairDifference(&mPos, &targetPos->mX);
    s32 verticalDelta = delta.mY;
    s32 horizontalDelta = delta.mX;
    s32 verticalSquare = MUL_FIXED12_ROUNDED(verticalDelta, verticalDelta);
    s32 horizontalSquare = MUL_FIXED12_ROUNDED(horizontalDelta, horizontalDelta);
    return horizontalSquare + verticalSquare <= 0x24000;
}

void MultiDraggedActor::Reset(s32 touchIndex, PlaneVector *startPos) {
    mTouchIndex = touchIndex;
    PlaneVector *posRef = &mPos;
    PlaneVector *prevPosRef = &mPrevPos;
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mPrevPos.mX = posRef->mX;
    mPrevPos.mY = posRef->mY;
    mHomePos.mX = prevPosRef->mX;
    mHomePos.mY = prevPosRef->mY;
    mState = MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES;
    mImageShownFrames = 0;
    mImageIndex = 0;
    mIsDragging = 0;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mIsPushedThisCall = 0;
    mBlinkRemaining = 0;
    mIsMoveSoundPending = 0;
    mLivesRemaining = 3;
    mTouchOffset.mX = 0;
    mTouchOffset.mY = 14;
}

void MultiDraggedActor::AdvanceMoveToTouch() {
    mIsMoveSoundPending = 0;
    mIsPushedThisCall = 0;
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    if (mBlinkRemaining > 0) {
        mBlinkRemaining--;
    }
    RefreshTouchPos();
    if (mState == MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
        if (*(volatile s32 *) &mVelocity.mX != 0 || mVelocity.mY != 0) {
            mPos.mX += mVelocity.mX;
            mPos.mY += mVelocity.mY;
            s32 velocityLength = mVelocity.ComputeLength();
            if (velocityLength - 0x200 < 0) {
                mVelocity.mX = 0;
                mVelocity.mY = 0;
            } else if (mVelocity.TryNormalize() == 0) {
                mVelocity.mX = 0;
                mVelocity.mY = 0;
            } else {
                mVelocity.MultiplyInPlace(velocityLength - 0x200);
            }
        } else if (gTouchRecords[mTouchIndex].mDown != 0) {
            PlaneVector dragDelta;
            mPos.mX = (gTouchRecords[mTouchIndex].mX - mTouchOffset.mX) << 12;
            mPos.mY = (gTouchRecords[mTouchIndex].mY - mTouchOffset.mY) << 12;
            dragDelta.SetXY(mPos.mX - mPrevPos.mX, mPos.mY - mPrevPos.mY);
            s32 dragDistance = dragDelta.ComputeLength();
            if (mIsDragging == 1 && dragDistance >= 0x10000) {
                if (dragDelta.TryNormalize() != 0) {
                    mPos.mX = mPrevPos.mX;
                    mPos.mY = mPrevPos.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                }
            } else if (dragDistance >= 0x4000) {
                if (dragDelta.TryNormalize() != 0) {
                    mPos.mX = mPrevPos.mX;
                    mPos.mY = mPrevPos.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                    mPos.mX += dragDelta.mX;
                    mPos.mY += dragDelta.mY;
                }
            } else {
                s32 touchColumn = (gTouchRecords[mTouchIndex].mX - mTouchOffset.mX) << 12;
                s32 touchRow = (gTouchRecords[mTouchIndex].mY - mTouchOffset.mY) << 12;
                mPos.mX = touchColumn;
                mPos.mY = touchRow;
                mIsDragging = 1;
            }
            mIsMoveSoundPending = 1;
        }
    }
    if (mPos.mX < MULTI_DRAGGED_ACTOR_MIN_POS_X) {
        mPos.mX = MULTI_DRAGGED_ACTOR_MIN_POS_X;
    } else if (mPos.mX > MULTI_DRAGGED_ACTOR_MAX_POS_X) {
        mPos.mX = MULTI_DRAGGED_ACTOR_MAX_POS_X;
    }
    if (mPos.mY < MULTI_DRAGGED_ACTOR_MIN_POS_Y) {
        mPos.mY = MULTI_DRAGGED_ACTOR_MIN_POS_Y;
    } else if (mPos.mY > MULTI_DRAGGED_ACTOR_MAX_POS_Y) {
        mPos.mY = MULTI_DRAGGED_ACTOR_MAX_POS_Y;
    }
    AdvanceState();
}

void MultiDraggedActor::AdvanceBlinkAndState() {
    if (mBlinkRemaining > 0) {
        mBlinkRemaining--;
    }
    AdvanceState();
}

void MultiDraggedActor::RefreshTouchPos() {
    mPrevTouchPos.mX = mTouchPos.mX;
    mPrevTouchPos.mY = mTouchPos.mY;
    if (mIsDragging == 0) {
        BOOL isNewPress = FALSE;
        if (gTouchRecords[mTouchIndex].mDown != 0) {
            if (gTouchRecords[mTouchIndex].mDownChanged != 0) {
                isNewPress = TRUE;
            }
        }
        if (isNewPress == 0) {
            return;
        }
        mTouchPos.mX = gTouchRecords[mTouchIndex].mX - mTouchOffset.mX;
        mTouchPos.mY = gTouchRecords[mTouchIndex].mY - mTouchOffset.mY;
        mPrevTouchPos.mX = mTouchPos.mX;
        mPrevTouchPos.mY = mTouchPos.mY;
    } else {
        if (gTouchRecords[mTouchIndex].mDown == 0) {
            mIsDragging = 0;
            return;
        }
        mTouchPos.mX = gTouchRecords[mTouchIndex].mX - mTouchOffset.mX;
        mTouchPos.mY = gTouchRecords[mTouchIndex].mY - mTouchOffset.mY;
    }
}

void MultiDraggedActor::RefreshTouchAndAdvanceState() {
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    RefreshTouchPos();
    AdvanceState();
}

void MultiDraggedActor::StartPushedAwayFrom(PlaneVector *otherPosBeforeSeparation,
                                            PlaneVector *otherPosAfterSeparation) {
    if (mIsPushedThisCall == 1) {
        return;
    }
    mIsPushedThisCall = 1;
    PlaneVector awayDirection = ComputePairDifference(&mPos, &otherPosAfterSeparation->mX);
    awayDirection.ComputeLength();
    PlaneVector toOtherDelta(otherPosBeforeSeparation->mX - mPrevPos.mX, otherPosBeforeSeparation->mY - mPrevPos.mY);
    if (awayDirection.TryNormalize() != 0) {
        if (toOtherDelta.TryNormalize() != 0) {
            s16 angleDifference = ComputeAngleFromComponents(toOtherDelta.mY, toOtherDelta.mX) -
                                  ComputeAngleFromComponents(awayDirection.mY, awayDirection.mX);
            if (angleDifference < 0) {
                angleDifference = -angleDifference;
            }
            s32 verticalAway = awayDirection.mY;
            s32 horizontalAway = awayDirection.mX;
            mVelocity.mX = horizontalAway;
            mVelocity.mY = verticalAway;
            if (angleDifference >= 0x6000) {
                mVelocity.MultiplyInPlace(0x1000);
            } else if (angleDifference >= 0x4000) {
                mVelocity.MultiplyInPlace(0x1660);
            } else {
                mVelocity.MultiplyInPlace(0x2000);
            }
        } else {
            s32 verticalAway = awayDirection.mY;
            s32 horizontalAway = awayDirection.mX;
            mVelocity.mX = horizontalAway;
            mVelocity.mY = verticalAway;
            mVelocity.MultiplyInPlace(0x2000);
        }
    }
}

void MultiDraggedActor::AdvanceState() {
    switch (mState) {
        case MULTI_DRAGGED_ACTOR_STATE_NO_LIVES:
            break;
        case MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES:
            mImageShownFrames++;
            if (mImageShownFrames < 8) {
                return;
            }
            mImageShownFrames = 0;
            mImageIndex++;
            if (mIsMoveSoundPending == 1) {
                StartSoundWithPanFromFixedX(NCS_SE_VS_YOKE_BOMBSTEP, mPos.mX);
                mIsMoveSoundPending = 0;
            }
            if (mImageIndex >= 2) {
                mImageIndex = 0;
            }
            break;
        case MULTI_DRAGGED_ACTOR_STATE_HURT_SOUND:
            mImageShownFrames++;
            if (mImageShownFrames < 12) {
                return;
            }
            mImageShownFrames = 0;
            mImageIndex = 0;
            StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMBOM, mPos.mX);
            mState = MULTI_DRAGGED_ACTOR_STATE_HURT_IMAGES;
            break;
        case MULTI_DRAGGED_ACTOR_STATE_HURT_IMAGES:
            mImageShownFrames++;
            if (mImageShownFrames < 6) {
                return;
            }
            mImageShownFrames = 0;
            mImageIndex++;
            if (mImageIndex < 5) {
                return;
            }
            mImageShownFrames = 0;
            mImageIndex = 0;
            if (mLivesRemaining <= 0) {
                mBlinkRemaining = 0;
                mState = MULTI_DRAGGED_ACTOR_STATE_NO_LIVES;
            } else {
                mBlinkRemaining = 240;
                mState = MULTI_DRAGGED_ACTOR_STATE_HIDDEN_TO_HOME;
            }
            break;
        case MULTI_DRAGGED_ACTOR_STATE_HIDDEN_TO_HOME:
            if (mBlinkRemaining > 180) {
                return;
            }
            mPos.mX = mHomePos.mX;
            mPos.mY = mHomePos.mY;
            {
                PlaneVector *posRef = &mPos;
                mPrevPos.mX = posRef->mX;
                mPrevPos.mY = posRef->mY;
            }
            mState = MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES;
            break;
    }
}

BOOL MultiDraggedActor::TrySeparateFrom(MultiDraggedActor *otherActor) {
    PlaneVector separation;
    s32 verticalDelta = mPos.mY - otherActor->mPos.mY;
    s32 horizontalDelta = mPos.mX - otherActor->mPos.mX;
    s32 distanceSquared =
        MUL_FIXED12_ROUNDED(horizontalDelta, horizontalDelta) + MUL_FIXED12_ROUNDED(verticalDelta, verticalDelta);
    separation.mX = horizontalDelta;
    separation.mY = verticalDelta;
    if (distanceSquared <= 0x100000) {
        s32 overlap = 0x10000 - separation.ComputeLength();
        if (separation.TryNormalize() != 0) {
            if (overlap - 16 <= 0) {
                return FALSE;
            }
            separation.MultiplyInPlace(overlap - 16);
            OffsetPos(PlaneVector(separation.mX, separation.mY));
            otherActor->OffsetPos(PlaneVector(-separation.mX, -separation.mY));
        } else {
            OffsetPos(PlaneVector(0x8000, 0));
            otherActor->OffsetPos(PlaneVector(-0x8000, 0));
        }
        return TRUE;
    }
    return FALSE;
}

void MultiDraggedActor::OffsetPos(const PlaneVector &offset) {
    mPos.mX += offset.mX;
    mPos.mY += offset.mY;
}

void MultiDraggedActor::StartHurt() {
    if (mState != MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
        return;
    }
    mLivesRemaining--;
    mImageShownFrames = 0;
    mImageIndex = 0;
    mState = MULTI_DRAGGED_ACTOR_STATE_HURT_SOUND;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
}

void MultiDraggedActor::Draw() {
    if ((mBlinkRemaining > 0) & (mBlinkRemaining % 10 < 5)) {
        return;
    }
    switch (mState) {
        case MULTI_DRAGGED_ACTOR_STATE_HIDDEN_TO_HOME:
        case MULTI_DRAGGED_ACTOR_STATE_NO_LIVES:
            break;
        case MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES:
            DrawEntriesOnLower(gImageEntriesByTouch[mImageIndex + mTouchIndex * 2], mPos.mX / 4096, mPos.mY / 4096, -1,
                               -1);
            break;
        case MULTI_DRAGGED_ACTOR_STATE_HURT_SOUND:
            DrawEntriesOnLower(gDraggedActorEntries[mTouchIndex * 2 + 1], mPos.mX / 4096, mPos.mY / 4096, -1, -1);
            break;
        case MULTI_DRAGGED_ACTOR_STATE_HURT_IMAGES:
            DrawEntriesOnLower(gDraggedActorEntries[mImageIndex + 8], mPos.mX / 4096, mPos.mY / 4096, -1, -1);
            break;
    }
}

u8 MultiDraggedActor::IsDragging() {
    return mIsDragging;
}

void MultiFaller::Clear() {
    mIsActive = 0;
}

void MultiFaller::Start(PlaneVector *startPos, s32 targetPosX, PlaneVector *velocity) {
    if (mIsActive == 1) {
        return;
    }
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPosX = targetPosX;
    mVelocity.mX = velocity->mX;
    mVelocity.mY = velocity->mY;
    mVelocity.mX = mVelocity.mY * ((mTargetPosX - mPos.mX) / 128) / 4096;
    mAngleStep = (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 12) >> 15) + 256;
    mScaleDivisor = 0x400;
    mAngle = 0;
    mIsActive = 1;
}

void MultiFaller::Advance() {
    if (mIsActive == 0) {
        return;
    }
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
    if (mVelocity.mX >= 0) {
        if (mPos.mX > mTargetPosX) {
            mPos.mX = mTargetPosX;
            mVelocity.mX = 0;
        }
    } else {
        if (mPos.mX < mTargetPosX) {
            mPos.mX = mTargetPosX;
            mVelocity.mX = 0;
        }
    }
    mScaleDivisor += ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 8) >> 15;
    if (mScaleDivisor >= 0x2000) {
        mScaleDivisor = 0x2000;
    }
    mAngle += mAngleStep;
    s32 bottomLimit;
    if (gSelectedLevel == 0) {
        bottomLimit = 0x20000;
    } else {
        bottomLimit = 0xe0000;
    }
    if (mPos.mY >= bottomLimit) {
        mIsActive = 0;
    }
}

void MultiFaller::Draw() {
    if (mIsActive == 0) {
        return;
    }
    if (gSelectedLevel == 0) {
        s32 verticalOffset = GetScreenGap();
        DrawScaledEntryOnUpper(gFallerEntryPointer, mPos.mX / 4096, mPos.mY / 4096 + 192 + verticalOffset, -1, 1,
                               FX_Div(0x1000, mScaleDivisor), mAngle);
    } else {
        DrawScaledEntryByRow(gFallerEntryPointer, mPos.mX / 4096, mPos.mY / 4096, -1, 1, FX_Div(0x1000, mScaleDivisor),
                             mAngle);
    }
}

BOOL MultiFaller::IsWithinRadius(PlaneVector *targetPos) {
    if (gSelectedLevel == 0) {
        return FALSE;
    }
    PlaneVector delta = ComputePairDifference(&mPos, &targetPos->mX);
    s32 verticalSquare = MUL_FIXED12_ROUNDED(delta.mY, delta.mY);
    s32 horizontalSquare = MUL_FIXED12_ROUNDED(delta.mX, delta.mX);
    return horizontalSquare + verticalSquare <= 0x310000;
}

s32 MultiDraggedActorScene::TryInitOnCreate() {
    u8 *bg3Scr;
    u8 *bg2Scr;
    SetScreenGap(64);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 3;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x1210;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP1_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x5410;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP2_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    bg2Scr = BG2_SCR_U8() + 0x800;
    MIi_CpuClear16(0x37f, bg2Scr, 0x800);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x5610;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP3_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    bg3Scr = BG3_SCR_U8() + 0x800;
    MIi_CpuClear16(0x37f, bg3Scr, 0x800);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 416);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 4, 1, 6, 10);
    gMainDispcntFlags |= 13;
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1210;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_DOWN_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_DOWN_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_DOWN_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 416);
    GXS_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_ESCAPE_NCG_BIN);
    UncompressToHalfwords(fileData, OBJ_VRAM_PTR);
    UncompressToHalfwords(fileData, SUB_OBJ_VRAM_PTR);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_ESCAPE_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 256);
    GX_LoadOBJPltt(fileData, 0, 256);
    GXS_LoadOBJPltt(fileData, 0, 256);
    FreeBlockIfNotNull(fileData);
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.PlaceEntriesAndCountersAtFixedY();
    ResetForStartCode(-1);
    return 1;
}

s32 MultiDraggedActorScene::AdvanceOnExecute() {
    mDropperEntry.AdvanceImage();
    mTrailEntry.AdvanceImage();
    AdvanceDropper();
    AdvanceDropperSequence();
    AdvanceTrailState();
    for (s32 i = 0; i < 64; i++) {
        mFallers[i].Advance();
    }
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    if (mHandlerFunc) {
        (this->*mHandlerFunc)();
    }
    if (mIsOwnEntryShown == 1) {
        if (mActors[gOwnParticipantIndex].IsDragging()) {
            mIsOwnEntryShown = 0;
        }
    }
    return 1;
}

s32 MultiDraggedActorScene::DrawObject() {
    mEntriesAndCounters.DrawEntriesAndCounters();
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        for (s32 j = 0; j < 3; j++) {
            s32 lifeIconHorizontalPos =
                j * 16 + (mEntriesAndCounters.mOffset.mX + mEntriesAndCounters.mCounters[i].mPosX) / 4096 - 16;
            s32 lifeIconVerticalPos = mEntriesAndCounters.ComputeCounterPosY(i) / 4096 - 192 - GetScreenGap();
            if (j < mActors[i].mLivesRemaining) {
                DrawEntriesOnBoth(gLifeIconEntryLists[i], lifeIconHorizontalPos, lifeIconVerticalPos, -1, 0);
            } else {
                DrawEntriesOnBoth(gMultiEntryLists[1], lifeIconHorizontalPos, lifeIconVerticalPos, -1, 0);
            }
        }
    }
    DrawCountdown();
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mActors[i].Draw();
        if (i == gOwnParticipantIndex && mActors[i].mState == MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES &&
            mIsOwnEntryShown == 1) {
            DrawEntryByIndex(gOwnParticipantIndex, mActors[i].mPos.mX / 4096, mActors[i].mPos.mY / 4096 - 32, -1, -1);
            DrawEntriesOnBoth(gParticipantEntries[i], mActors[i].mPos.mX / 4096, mActors[i].mPos.mY / 4096 - 24, -1, 0);
        }
    }
    for (s32 i = 0; i < 64; i++) {
        mEdgeShots[i].Draw();
    }
    for (s32 i = 0; i < 64; i++) {
        mFallers[i].Draw();
    }
    mTrailEntry.mPriorityOverride = 1;
    mDropperEntry.mPriorityOverride = 1;
    if (mTrailState >= 0) {
        if (mTrailState < MULTI_DRAGGED_ACTOR_TRAIL_LEFT_START) {
            mTrailEntry.DrawImage(mDropperPosX / 4096 - 32, 116);
        } else {
            mTrailEntry.DrawImage(mDropperPosX / 4096 + 32, 116);
        }
    }
    mDropperEntry.DrawImage(mDropperPosX / 4096, 64);
    return 1;
}

void MultiDraggedActorScene::DrawCountdown() {
    if (mCountdownRemaining > 240) {
        return;
    }
    if (mCountdownRemaining <= 60) {
        return;
    }
    s32 seconds = mCountdownRemaining / 60;
    if (seconds >= 4) {
        seconds = 3;
    }
    DrawFourDigitNumberWithMatrix(128, 96, seconds, -1, -1, 0x800, 0, 0);
}

void MultiDraggedActorScene::ResetForStartCode(s32 startCode) {
    mEntriesAndCounters.ClearBlinkValuesAndOffset();
    mEntriesAndCounters.SetSixDigitDrawAndGlyphBases();
    HideCounterIfLive(-1);
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        PlaneVector startPos(((i % 2) * 128 + 64) << 12, ((i / 2) * 64 + 64) << 12);
        mActors[i].Reset(i, &startPos);
    }
    for (s32 i = 0; i < 64; i++) {
        mEdgeShots[i].Clear();
    }
    for (s32 i = 0; i < 64; i++) {
        mFallers[i].Clear();
    }
    mCountdownRemaining = 0;
    mEndTimer = 0;
    mHandlerFunc = &MultiDraggedActorScene::StartCountdown;
    mRoundFrames = 0;
    mShotProgressPerCall = 10;
    mShotProgress = 0;
    mAtTargetFrames = 0;
    mNextFallerIndex = 0;
    mIsOwnEntryShown = 1;
    mPlayingFallerSoundId = 0;
    mDropperPosX = 0x80000;
    SetMainBg2Scroll(128 - mDropperPosX / 4096, 0);
    SetMainBg3Scroll(128 - mDropperPosX / 4096, 0);
    do {
        mDropperTargetPosX = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 224 >> 15) + 16 << 12;
    } while (mDropperTargetPosX > mDropperPosX - 0x10000 && mDropperTargetPosX < mDropperPosX + 0x10000);
    mDropperVelocityX = 0;
    gThirdKindX = 128;
    gThirdKindY = 160;
    mDropperEntry.SetupFromTable(gDropperSequenceTable, 0, 1, 1, 1);
    mDropperEntry.mIsRunning = 1;
    mDropperEntry.mScreenGap = GetScreenGap();
    mTrailEntry.SetupFromTable(gTrailSequenceTables, 0, 1, 1, 1);
    mTrailEntry.mIsRunning = 0;
    mTrailEntry.mScreenGap = GetScreenGap();
    mDropperSequenceIndex = 0;
    mTrailState = MULTI_DRAGGED_ACTOR_TRAIL_NONE;
    mPlayingDropperSoundId = 0;
}

void MultiDraggedActorScene::StartCountdown() {
    mHandlerFunc = &MultiDraggedActorScene::AdvanceCountdown;
    mCountdownRemaining = 241;
}

void MultiDraggedActorScene::AdvanceCountdown() {
    mCountdownRemaining--;
    if (mCountdownRemaining == 60) {
        OpenButton(13, 128, 96, 0, -1, 16);
        StartSound(NCS_SE_SYS_START_COUNT_0);
    } else if (mCountdownRemaining == 120 || mCountdownRemaining == 180 || mCountdownRemaining == 240) {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    } else if (mCountdownRemaining <= 0) {
        RemoveButtonsOfKind(13);
        mHandlerFunc = &MultiDraggedActorScene::EnterRound;
    }
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mActors[i].RefreshTouchAndAdvanceState();
    }
}

void MultiDraggedActorScene::EnterRound() {
    mHandlerFunc = &MultiDraggedActorScene::AdvanceRound;
}

void MultiDraggedActorScene::AdvanceRound() {
    mRoundFrames++;
    if (mRoundFrames >= 0xf423f) {
        mRoundFrames = 0xf423f;
    }
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        MultiDraggedActor *actor = &mActors[i];
        actor->AdvanceMoveToTouch();
        if (mActors[i].mState == MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES && mActors[i].mBlinkRemaining <= 0) {
            for (s32 j = 0; j < 64; j++) {
                if (mEdgeShots[j].mIsActive != 0 && mEdgeShots[j].IsWithinRadius(&actor->mPos)) {
                    actor->StartHurt();
                }
            }
            for (s32 j = 0; j < 64; j++) {
                if (mFallers[j].mIsActive != 0 && mFallers[j].IsWithinRadius(&actor->mPos)) {
                    actor->StartHurt();
                }
            }
            if (mActors[i].mState == MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
                AddToCounterIfLive(i, 1);
            }
        }
    }
    s32 level = gSelectedLevel;
    if (level == 0) {
        mShotProgressPerCall = (mRoundFrames / 120 + 10) / 4;
    } else if (level == 1) {
        mShotProgressPerCall = (mRoundFrames / 120 + 10) / 2;
    } else {
        mShotProgressPerCall = (mRoundFrames / 120 + 10) * 4 / 5;
    }
    if (mShotProgressPerCall > 400) {
        mShotProgressPerCall = 400;
    }
    mShotProgress += mShotProgressPerCall;
    while (mShotProgress >= 200) {
        mShotProgress -= 200;
        for (s32 j = 0; j < 64; j++) {
            if (mEdgeShots[j].mIsActive == 0) {
                s32 shotStartColumn;
                s32 shotStartRow;
                switch ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15) {
                    case MULTI_DRAGGED_ACTOR_SHOT_EDGE_TOP:
                        shotStartColumn = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 0x120 >> 15;
                        shotStartColumn -= 16;
                        shotStartRow = -16;
                        break;
                    case MULTI_DRAGGED_ACTOR_SHOT_EDGE_BOTTOM:
                        shotStartColumn = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 0x120 >> 15;
                        shotStartColumn -= 16;
                        shotStartRow = 0xd0;
                        break;
                    case MULTI_DRAGGED_ACTOR_SHOT_EDGE_LEFT:
                        shotStartColumn = -16;
                        shotStartRow = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 0xe0 >> 15;
                        shotStartRow -= 16;
                        break;
                    case MULTI_DRAGGED_ACTOR_SHOT_EDGE_RIGHT:
                        shotStartColumn = 0x110;
                        shotStartRow = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 0xe0 >> 15;
                        shotStartRow -= 16;
                        break;
                }
                shotStartColumn <<= 12;
                s32 factor = gPresentParticipantCount;
                shotStartRow <<= 12;
                u32 word = AdvanceRandomAndSetCaller();
                s32 targetActorIndex = (word >> 16 & 0x7fff) * factor >> 15;
                AdvanceRandomAndSetCaller();
                s32 shotSpeed = mRoundFrames + 0x1800;
                if (level == 0) {
                    shotSpeed /= 4;
                } else if (level == 1) {
                    shotSpeed /= 2;
                }
                PlaneVector shotVelocity;
                if (shotSpeed >= 0x8000) {
                    shotSpeed = 0x8000;
                }
                s32 verticalDelta = mActors[targetActorIndex].mPos.mY - shotStartRow;
                shotVelocity.mX = mActors[targetActorIndex].mPos.mX - shotStartColumn;
                shotVelocity.mY = verticalDelta;
                if (shotVelocity.TryNormalize()) {
                    shotVelocity.MultiplyInPlace(shotSpeed);
                }
                mEdgeShots[j].Start(&PlaneVector(shotStartColumn, shotStartRow), &shotVelocity);
                break;
            }
        }
    }
    for (s32 j = 0; j < 64; j++) {
        mEdgeShots[j].Advance();
    }
    s32 outOfLivesCount = 0;
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        if (mActors[i].mLivesRemaining <= 0) {
            outOfLivesCount++;
        }
        if (outOfLivesCount >= gPresentParticipantCount - 1) {
            mHandlerFunc = &MultiDraggedActorScene::StartEndTimer;
        }
    }
    s32 isAnyPairTouching = 0;
    s32 soundHorizontalPos;
    s32 wasSeparated;
    do {
        wasSeparated = 0;
        for (s32 i = 0; i < gPresentParticipantCount - 1; i++) {
            if (mActors[i].mState == MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
                for (s32 j = i + 1; j < gPresentParticipantCount; j++) {
                    if (mActors[j].mState == MULTI_DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
                        MultiDraggedActor *otherActor = &mActors[j];
                        PlaneVector otherPosCopy = *GetPosPtr(otherActor);
                        PlaneVector otherPosSecondCopy = *GetPosPtr(otherActor);
                        if (mActors[i].TrySeparateFrom(otherActor)) {
                            isAnyPairTouching = 1;
                            soundHorizontalPos = (otherPosCopy.mX + otherPosSecondCopy.mX) / 2;
                            mActors[i].StartPushedAwayFrom(&PlaneVector(otherPosCopy),
                                                           &PlaneVector(*GetPosPtr(otherActor)));
                            otherActor->StartPushedAwayFrom(&PlaneVector(otherPosSecondCopy),
                                                            &PlaneVector(*GetPosPtr(&mActors[i])));
                            wasSeparated = 1;
                        }
                    }
                }
            }
        }
    } while (wasSeparated != 0);
    if (isAnyPairTouching == 1) {
        StartSoundWithPanFromFixedX(NCS_SE_VS_YOKE_FLIP, soundHorizontalPos);
    }
}

void MultiDraggedActorScene::StartEndTimer() {
    SetLowMusicTargetBigStepFlagOn();
    mHandlerFunc = &MultiDraggedActorScene::AdvanceEndTimer;
    mEntriesAndCounters.StartOffsetMove(0x28000);
    mEndTimer = FRAMES_PER_SECOND;
    mIsOwnEntryShown = 0;
}

void MultiDraggedActorScene::AdvanceEndTimer() {
    mEndTimer--;
    if (mEndTimer <= 0) {
        mHandlerFunc = &MultiDraggedActorScene::StartRankMessage;
    }
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mActors[i].AdvanceBlinkAndState();
    }
}

void MultiDraggedActorScene::StartRankMessage() {
    mHandlerFunc = &MultiDraggedActorScene::AdvanceActorState;
    s16 highestValue = GetCounterValueIfLive(0);
    s32 isAllEqual = 1;
    s32 zeroWhenCounterBelow = 0;
    s32 zeroWhenCounterAbove = 0;
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        if (highestValue < GetCounterValueIfLive(i)) {
            highestValue = GetCounterValueIfLive(i);
            isAllEqual = zeroWhenCounterAbove;
        } else if (highestValue > GetCounterValueIfLive(i)) {
            isAllEqual = zeroWhenCounterBelow;
        }
    }
    if (isAllEqual == 1) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(ComputeCounterRankIfLive(gOwnParticipantIndex) + 13);
    }
}

void MultiDraggedActorScene::AdvanceActorState() {
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mActors[i].AdvanceBlinkAndState();
    }
}

void MultiDraggedActorScene::AdvanceDropper() {
    if (gSelectedLevel == 0) {
        return;
    }
    s32 velocityCopy = mDropperVelocityX;
    s32 brakeDistance = 0;
    s32 speedMagnitude = mDropperVelocityX;
    if (velocityCopy < 0) {
        speedMagnitude = -velocityCopy;
    }
    for (; speedMagnitude > 0; speedMagnitude -= 128) {
        brakeDistance += speedMagnitude;
    }
    if (velocityCopy != 0 || mDropperTargetPosX != mDropperPosX) {
        s32 soundParam = ComputeSoundPanFromFixedX(mDropperPosX);
        mPlayingDropperSoundId =
            StartOrRenewEntryIdAndSetupTracks(mPlayingDropperSoundId, 1, 192, 4, 0, 0, soundParam, 0);
        if (mDropperPosX == mDropperTargetPosX) {
            if (mDropperVelocityX > 0) {
                mDropperVelocityX -= 128;
                if (mDropperVelocityX <= 0) {
                    mDropperVelocityX = 0;
                }
            } else {
                mDropperVelocityX += 128;
                if (mDropperVelocityX >= 0) {
                    mDropperVelocityX = 0;
                }
            }
            mDropperPosX += mDropperVelocityX;
            mDropperTargetPosX = mDropperPosX;
        } else if (mDropperPosX < mDropperTargetPosX) {
            if (mDropperTargetPosX - mDropperPosX <= brakeDistance) {
                mDropperVelocityX -= 128;
            } else if (mDropperVelocityX < 0x1000) {
                mDropperVelocityX += 128;
            }
            mDropperPosX += mDropperVelocityX;
            if (mDropperPosX >= mDropperTargetPosX) {
                mDropperPosX = mDropperTargetPosX;
                if (mDropperVelocityX <= 0) {
                    mDropperVelocityX = 0;
                }
            }
        } else {
            if (mDropperTargetPosX - mDropperPosX >= -brakeDistance) {
                mDropperVelocityX += 128;
            } else if (mDropperVelocityX > -0x1000) {
                mDropperVelocityX -= 128;
            }
            mDropperPosX += mDropperVelocityX;
            if (mDropperPosX <= mDropperTargetPosX) {
                mDropperPosX = mDropperTargetPosX;
                if (mDropperVelocityX >= 0) {
                    mDropperVelocityX = 0;
                }
            }
        }
    } else {
        mAtTargetFrames++;
        if (mAtTargetFrames >= 15 * FRAMES_PER_SECOND) {
            mAtTargetFrames = 0;
            do {
                mDropperTargetPosX = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 224 >> 15) + 16 << 12;
            } while (mDropperTargetPosX > mDropperPosX - 0x20000 && mDropperTargetPosX < mDropperPosX + 0x20000);
        } else if (mAtTargetFrames >= 3 * FRAMES_PER_SECOND && mAtTargetFrames < 8 * FRAMES_PER_SECOND) {
            mPlayingFallerSoundId = StartOrRenewEntryId(mPlayingFallerSoundId, 1, 191, 0);
            if (mAtTargetFrames % 10 == 0) {
                {
                    PlaneVector dropPos(mDropperTargetPosX, -128 - GetScreenGap() << 12);
                    PlaneVector dropVelocity(0, 0x3000);
                    mFallers[mNextFallerIndex].Start(&dropPos, mDropperTargetPosX, &dropVelocity);
                }
                mNextFallerIndex++;
                if (mNextFallerIndex >= 64) {
                    mNextFallerIndex = 0;
                }
            }
        } else if (mAtTargetFrames == 75) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_YOKE_KUPPA_MOUTH, mDropperPosX);
        }
    }
    SetMainBg2Scroll(128 - mDropperPosX / 4096, 0);
    SetMainBg3Scroll(128 - mDropperPosX / 4096, 0);
}

void MultiDraggedActorScene::AdvanceDropperSequence() {
    if (mAtTargetFrames == FRAMES_PER_SECOND) {
        mDropperSequenceIndex = 1;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
        return;
    }
    if (mAtTargetFrames == 8 * FRAMES_PER_SECOND) {
        mDropperSequenceIndex = 3;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
        return;
    }
    if (mDropperSequenceIndex == 1 && mDropperEntry.mIsRunning == 0) {
        mDropperSequenceIndex = 2;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
        return;
    }
    if (mDropperSequenceIndex == 3 && mDropperEntry.mIsRunning == 0) {
        mDropperSequenceIndex = 0;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
    }
}

void MultiDraggedActorScene::AdvanceTrailState() {
    switch (mTrailState) {
        case MULTI_DRAGGED_ACTOR_TRAIL_NONE:
            if (mDropperVelocityX == 0) {
                return;
            }
            if (mDropperVelocityX > 0) {
                mTrailState = MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_START;
            } else {
                mTrailState = MULTI_DRAGGED_ACTOR_TRAIL_LEFT_START;
            }
            mTrailEntry.SetupFromTable(&gTrailSequenceTables[mTrailState], 0, 1, 1, 1);
            mTrailEntry.mIsRunning = 1;
            break;
        case MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_START:
        case MULTI_DRAGGED_ACTOR_TRAIL_LEFT_START:
            if (mTrailEntry.mIsRunning != 0) {
                return;
            }
            mTrailState++;
            mTrailEntry.SetupFromTable(&gTrailSequenceTables[mTrailState], 0, 0, 1, 1);
            mTrailEntry.mIsRunning = 1;
            break;
        case MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_MOVING:
        case MULTI_DRAGGED_ACTOR_TRAIL_LEFT_MOVING:
            if (mDropperVelocityX != 0) {
                return;
            }
            mTrailState++;
            mTrailEntry.SetupFromTable(&gTrailSequenceTables[mTrailState], 0, 1, 1, 1);
            mTrailEntry.mIsRunning = 1;
            break;
        case MULTI_DRAGGED_ACTOR_TRAIL_RIGHT_ENDING:
        case MULTI_DRAGGED_ACTOR_TRAIL_LEFT_ENDING:
            if (mTrailEntry.mIsRunning == 0) {
                mTrailState = MULTI_DRAGGED_ACTOR_TRAIL_NONE;
            }
            break;
    }
}

MultiFaller::~MultiFaller() {}

MultiEdgeShot::~MultiEdgeShot() {}

MultiDraggedActor::~MultiDraggedActor() {}
