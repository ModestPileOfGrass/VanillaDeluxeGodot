#include "ov128/rising_target_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/common.h"
#include "ov128/ball_scene.h"
#include "types.h"
#include "ov128/ball_scene_ball_progress_and_fixed_decor_entries.h"
#include "ov128/thrown_shot_piece_frame_entries.h"
#include "ov128/ball_scene_not_upper_piece_entries.h"
#include "ov128/ball_scene_decor_entries.h"
#include "ov128/ball_scene_drifter_particle_images.h"
#include "ov127/upper_entry_records.h"
#include "ov127/entries_by_kind_and_rising_gain_entries.h"
#include "ov127/rising_penalty_entries.h"
#include "ov127/rising_target_particle_entries.h"
#include "ov127/pile_target_entries.h"
#include "ov127/pile_entries_by_index_mod4.h"
#include "ov128/dragged_actor_scene.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_rider.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "ov128/oam_source_entries.h"
#include "fixed12.h"
#include "timing.h"

static inline void ClearHalfwords(void *dest, u16 value, u32 size) {
    MIi_CpuClear16(value, dest, size);
}

RisingTarget::RisingTarget() {}

Process *CreateRisingTargetScene() {
    return new RisingTargetScene;
}

s32 gRisingTargetSceneArchiveSlots[3] = {38, 46, 47};

KindTableRecord gRisingTargetSceneRecord = {{CreateRisingTargetScene, 356, 356}, 1, 11, gRisingTargetSceneArchiveSlots};

s32 gGainStartsAvailable;
s32 gPenaltyTouchCount;

void RisingTarget::Reset(PlaneVector *homePos) {
    mHomePos.mX = homePos->mX;
    mHomePos.mY = homePos->mY;
    mOffset.mX = 0;
    mOffset.mY = 0x20000;
    mState = 0;
    mStateFrames = 0;
    for (s32 i = 0; i < 3; i++) {
        mParticlePositions[i].mX = 0;
        mParticlePositions[i].mY = 0;
        mParticleVelocities[i].mX = 0;
        mParticleVelocities[i].mY = 0;
    }
    mParticleFramesRemaining = 0;
    mScorePopupPos.mX = 0;
    mScorePopupPos.mY = 0;
    mScorePopupFramesRemaining = 0;
    mUnk_7c = 0;
    mScoreChange = 0;
    mLowerTimer = 0;
    mIsFast = 0;
}

void RisingTarget::StartParticlesAndScorePopup(s32 touchIndex, s32 scoreChange) {
    for (s32 i = 0; i < 3; i++) {
        u16 angle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 1;
        s32 speedAngle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 15 >> 16;
        s32 columnDirection = FX_CosIdx(angle);
        s32 speedFactor = FX_CosIdx(speedAngle);
        s32 rowDirection = FX_SinIdx(angle);
        s32 columnReach = MUL_FIXED12_ROUNDED(columnDirection, 0x8000);
        mParticlePositions[i].mX = MUL_FIXED12_ROUNDED(speedFactor, columnReach);
        s32 rowReach = MUL_FIXED12_ROUNDED(rowDirection, 0x8000);
        mParticlePositions[i].mY = MUL_FIXED12_ROUNDED(speedFactor, rowReach);
        s32 columnVelocityBase = MUL_FIXED12_ROUNDED(columnDirection, 0x4000);
        s32 columnVelocity = MUL_FIXED12_ROUNDED(speedFactor, columnVelocityBase);
        mParticlePositions[i].mX += mHomePos.mX;
        s32 rowVelocityBase = MUL_FIXED12_ROUNDED(rowDirection, 0x4000);
        s32 rowVelocity = MUL_FIXED12_ROUNDED(speedFactor, rowVelocityBase);
        mParticlePositions[i].mY += mHomePos.mY;
        mParticleVelocities[i].mX = columnVelocity;
        mParticleVelocities[i].mY = rowVelocity;
    }
    mParticleFramesRemaining = 16;
    s32 homeRow = mHomePos.mY;
    s32 homeColumn = mHomePos.mX;
    mScorePopupPos.mX = homeColumn;
    mScorePopupPos.mY = homeRow;
    mScorePopupFramesRemaining = 48;
    mUnk_7c = touchIndex;
    mScoreChange = scoreChange;
}

BOOL RisingTarget::TryStartRise(s32 kind) {
    if (kind != 0 && mState != 0) {
        return FALSE;
    }
    mIsFast = 0;
    if (kind == 2) {
        mState = RISING_TARGET_STATE_GAIN_RISE;
        mIsFast = 1;
    } else if (kind == 5) {
        mState = RISING_TARGET_STATE_PENALTY_RISE;
        mIsFast = 1;
    } else {
        mState = kind;
    }
    if (mState == RISING_TARGET_STATE_GAIN_RISE || mState == RISING_TARGET_STATE_PENALTY_RISE) {
        mOffset.mY = 0x20000;
    }
    mStateFrames = 0;
    return TRUE;
}

void RisingTarget::Advance() {
    if (mState == RISING_TARGET_STATE_GAIN_RISE || mState == RISING_TARGET_STATE_PENALTY_RISE) {
        mStateFrames++;
        if (mIsFast == 1) {
            if (mStateFrames <= 64) {
                mOffset.mY -= 3072;
                if (mOffset.mY <= 0) {
                    mOffset.mY = 0;
                    mStateFrames = 65;
                }
            } else if (mStateFrames > 96) {
                mOffset.mY += 3072;
            }
        } else if (mStateFrames <= 64) {
            mOffset.mY -= 2048;
        } else if (mStateFrames > 96) {
            mOffset.mY += 2048;
        }
        if (mOffset.mY >= 0x20000) {
            mOffset.mY = 0x20000;
            if (mState == RISING_TARGET_STATE_GAIN_RISE) {
                gGainStartsAvailable++;
            }
            mState = 0;
            mStateFrames = 0;
        }
    } else if (mState == RISING_TARGET_STATE_GAIN_PRESSED || mState == RISING_TARGET_STATE_PENALTY_PRESSED) {
        if (mLowerTimer > 0) {
            mLowerTimer--;
        } else {
            mOffset.mY += 4096;
            if (mOffset.mY >= 0x8000) {
                mOffset.mY = 0x8000;
                mState = 0;
                mStateFrames = 0;
            }
        }
    }
    if (mParticleFramesRemaining > 0) {
        mParticleFramesRemaining--;
        for (s32 i = 0; i < 3; i++) {
            mParticlePositions[i].mX += mParticleVelocities[i].mX;
            mParticlePositions[i].mY += mParticleVelocities[i].mY;
            s32 reducedLength = mParticleVelocities[i].ComputeLength() * 6 / 8;
            if (mParticleVelocities[i].TryNormalize() != 0) {
                mParticleVelocities[i].MultiplyInPlace(reducedLength);
            }
        }
    }
    if (mScorePopupFramesRemaining > 0) {
        mScorePopupFramesRemaining--;
        if (mScorePopupFramesRemaining >= 32) {
            if (mScoreChange >= 0) {
                mScorePopupPos.mY -= 0x2000;
                return;
            }
            mScorePopupPos.mY += 0x2000;
            if (mScorePopupPos.mY >= 0xb0000) {
                mScorePopupPos.mY = 0xb0000;
            }
        }
    }
}

void RisingTarget::Draw() {
    if (mParticleFramesRemaining > 0) {
        for (s32 i = 0; i < 3; i++) {
            DrawEntriesOnLower(gRisingTargetParticleEntries[0], mParticlePositions[i].mX >> 12,
                               mParticlePositions[i].mY >> 12, -1, 0);
        }
    }
    if (mScorePopupFramesRemaining > 0) {
        if (mScoreChange > 0) {
            DrawMatrixEntryOnLower(gOamSourceEntries[10], (mScorePopupPos.mX >> 12) - 8, (mScorePopupPos.mY >> 12) + 8,
                                   -1, 1, NULL);
            DrawNumberUncapped((mScorePopupPos.mX >> 12) + 8, (mScorePopupPos.mY >> 12) + 8, mScoreChange, 0, 1, 0, 20);
        } else if (mScoreChange < 0) {
            DrawMatrixEntryOnLower(gOamSourceEntries[11], (mScorePopupPos.mX >> 12) - 8, (mScorePopupPos.mY >> 12) + 8,
                                   -1, 1, NULL);
            DrawNumberUncapped((mScorePopupPos.mX >> 12) + 8, (mScorePopupPos.mY >> 12) + 8, -mScoreChange, 0, 1, 0,
                               40);
        }
    }
    switch (mState) {
        case RISING_TARGET_STATE_GAIN_RISE:
            if (mOffset.mY >= 0x18000) {
                return;
            }
            if (mOffset.mY >= 0x10000) {
                DrawEntriesOnLower(gRisingGainEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                return;
            }
            if (mOffset.mY >= 0x8000) {
                DrawEntriesOnLower(gRisingGainEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 2);
                return;
            }
            DrawEntriesOnLower(gRisingGainEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 2);
            DrawEntriesOnLower(gRisingGainEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            return;
        case RISING_TARGET_STATE_GAIN_PRESSED:
            DrawEntriesOnLower(gRisingGainEntries.mPressedFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 2);
            if (mOffset.mY >= 0x8000) {
                return;
            }
            DrawEntriesOnLower(gRisingGainEntries.mPressedSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            return;
        case RISING_TARGET_STATE_PENALTY_RISE:
            if (mOffset.mY >= 0x18000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                return;
            }
            if (mOffset.mY >= 0x10000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                return;
            }
            if (mOffset.mY >= 0x8000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 1);
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseThirdEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                return;
            }
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 1);
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 2);
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseThirdEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFourthEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            return;
        case RISING_TARGET_STATE_PENALTY_PRESSED:
            DrawEntriesOnLower(gRisingPenaltyEntries.mPressedFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 1);
            DrawEntriesOnLower(gRisingPenaltyEntries.mPressedSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            if (mOffset.mY < 0x8000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mPressedThirdEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                DrawEntriesOnLower(gRisingPenaltyEntries.mPressedFourthEntries,
                                   (mHomePos.mX >> 12) + (mOffset.mX >> 12), (mHomePos.mY >> 12) + (mOffset.mY >> 12),
                                   -1, 3);
            }
            return;
    }
}

BOOL RisingTarget::IsPressedWithinRadius(s32 touchIndex) {
    BOOL isNewPress = FALSE;
    if (gTouchRecords[touchIndex].mDown != 0 && gTouchRecords[touchIndex].mDownChanged != 0) {
        isNewPress = 1;
    }
    if (isNewPress == 0) {
        return FALSE;
    }
    if (mOffset.mY >= 0x18000) {
        return FALSE;
    }
    s32 firstDelta = gTouchRecords[touchIndex].mX - (mHomePos.mX >> 12);
    s32 secondDelta = gTouchRecords[touchIndex].mY - (mHomePos.mY >> 12);
    return firstDelta * firstDelta + secondDelta * secondDelta <= 256;
}

BOOL RisingTarget::IsGainPressed(s32 touchIndex) {
    if (mState != RISING_TARGET_STATE_GAIN_RISE) {
        return FALSE;
    }
    return IsPressedWithinRadius(touchIndex);
}

BOOL RisingTarget::IsPenaltyPressed(s32 touchIndex) {
    if (mState != RISING_TARGET_STATE_PENALTY_RISE) {
        return FALSE;
    }
    return IsPressedWithinRadius(touchIndex);
}

void RisingTarget::EnterPressedState() {
    if (mState == RISING_TARGET_STATE_GAIN_RISE) {
        mState = RISING_TARGET_STATE_GAIN_PRESSED;
        gGainStartsAvailable++;
        StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_CHOROHIT, mHomePos.mX);
        mLowerTimer = 20;
    } else if (mState == RISING_TARGET_STATE_PENALTY_RISE) {
        mState = RISING_TARGET_STATE_PENALTY_PRESSED;
        gPenaltyTouchCount++;
        if (gPenaltyTouchCount < 10) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_0, mHomePos.mX);
        } else if (gPenaltyTouchCount < 20) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_1, mHomePos.mX);
        } else if (gPenaltyTouchCount < 30) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_2, mHomePos.mX);
        } else {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_3, mHomePos.mX);
            gPenaltyTouchCount = 0;
        }
        mLowerTimer = 20;
    }
}

void Pile::Clear() {
    mParticlePool.Clear();
    for (s32 i = 0; i < 40; i++) {
        mPositions[i].mX = 0;
        mPositions[i].mY = 0;
        mTargetPositions[i].mX = 0;
        mTargetPositions[i].mY = 0;
        mVelocities[i].mX = 0;
        mVelocities[i].mY = 0;
        mActiveFlags[i] = 0;
        mLandedFlags[i] = 0;
        mVanishFlags[i] = 0;
        mUnk_5a0[i] = 0;
    }
    mDropCount = 0;
}

void Pile::Advance() {
    mParticlePool.Advance();
    for (s32 i = 0; i < 40; i++) {
        if (mActiveFlags[i] != 0 && mLandedFlags[i] != 1) {
            mVelocities[i].mY += 512;
            mPositions[i].mX += mVelocities[i].mX;
            mPositions[i].mY += mVelocities[i].mY;
            if (mPositions[i].mY >= mTargetPositions[i].mY) {
                mVelocities[i].mX = 0;
                mVelocities[i].mY = 0;
                mPositions[i].mY = mTargetPositions[i].mY;
                mLandedFlags[i] = 1;
                mParticlePool.AddBurst(&mPositions[i]);
                if (mVanishFlags[i] == 1) {
                    mActiveFlags[i] = 0;
                    mLandedFlags[i] = 0;
                    mVanishFlags[i] = 0;
                }
            }
        }
    }
}

void Pile::Draw() {
    mParticlePool.Draw();
    for (s32 i = 39; i >= 0; i--) {
        if (mActiveFlags[i] != 0) {
            DrawEntriesOnUpper(gPileEntriesByIndexMod4[i % 4], mPositions[i].mX >> 12, mPositions[i].mY >> 12, -1, -1);
        }
    }
    if (mDropCount > 0) {
        DrawEntriesOnUpper(gPileTargetEntries, mTargetPositions[0].mX >> 12, mTargetPositions[0].mY >> 12, -1, -1);
    }
}

void Pile::AddDrop() {
    mDropCount++;
    s32 dropCountOrSlotIndex = mDropCount;
    s32 landingRow;
    if (dropCountOrSlotIndex <= 5) {
        landingRow = (176 - dropCountOrSlotIndex * 9) << 12;
    } else if (dropCountOrSlotIndex <= 15) {
        landingRow = (176 - ((dropCountOrSlotIndex - 5) / 2 + 5) * 9) << 12;
    } else if (dropCountOrSlotIndex <= 30) {
        landingRow = (176 - ((dropCountOrSlotIndex - 15) / 3 + 10) * 9) << 12;
    } else {
        landingRow = -552784;
    }
    dropCountOrSlotIndex--;
    for (s32 i = 0; i < 40; i++) {
        if (mActiveFlags[i] == 1) {
            continue;
        }
        if (i > 30 || i == dropCountOrSlotIndex) {
            mPositions[i].mX = mDropPosX;
            mPositions[i].mY = -0x20000;
            mTargetPositions[i].mX = mDropPosX;
            mTargetPositions[i].mY = landingRow;
            mVelocities[i].mX = 0;
            mVelocities[i].mY = 0;
            mActiveFlags[i] = 1;
            mVanishFlags[i] = 0;
            mUnk_5a0[i] = mDropCount;
            s32 dropCountCopy = mDropCount;
            if (dropCountCopy > 5) {
                if (dropCountCopy <= 15) {
                    if ((dropCountCopy - 5) % 2 != 0) {
                        mVanishFlags[i] = 1;
                    }
                } else if (dropCountCopy <= 30) {
                    if ((dropCountCopy - 15) % 3 != 0) {
                        mVanishFlags[i] = 1;
                    }
                } else {
                    mVanishFlags[i] = 1;
                }
            }
            return;
        }
    }
}

void Pile::SetDropPosX(s32 dropColumn) {
    mDropPosX = dropColumn;
}

void ParticlePool::Clear() {
    for (s32 i = 0; i < 40; i++) {
        mActiveFlags[i] = 0;
        mLifeFrames[i] = 0;
    }
}

void ParticlePool::AddBurst(PlaneVector *burstPos) {
    for (s32 i = 0; i < 8; i++) {
        for (s32 j = 0; j < 40; j++) {
            if (mActiveFlags[j] == 1) {
                continue;
            }
            mPositions[j].mX = burstPos->mX;
            mPositions[j].mY = burstPos->mY;
            u16 angle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 1;
            u16 speedAngle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 1;
            s32 speedFactor = FX_CosIdx(speedAngle);
            s32 columnDirection = FX_CosIdx(angle);
            s32 columnVelocityBase = MUL_FIXED12_ROUNDED(columnDirection, 0x4000);
            mVelocities[j].mX = MUL_FIXED12_ROUNDED(speedFactor, columnVelocityBase);
            s32 rowDirection = FX_SinIdx(angle);
            s32 rowVelocityBase = MUL_FIXED12_ROUNDED(rowDirection, 0x2000);
            mVelocities[j].mY = MUL_FIXED12_ROUNDED(speedFactor, rowVelocityBase);
            mActiveFlags[j] = 1;
            mLifeFrames[j] = 0;
            mAngles[j] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 16 >> 15;
            mImageIndices[j] = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 2 >> 15;
            break;
        }
    }
}

void ParticlePool::Advance() {
    for (s32 i = 0; i < 40; i++) {
        if (mActiveFlags[i] != 0) {
            mPositions[i].mX += mVelocities[i].mX;
            mPositions[i].mY += mVelocities[i].mY;
            s32 reducedLength = (s64) (mVelocities[i].ComputeLength() * 6 / 8);
            if (mVelocities[i].TryNormalize() != 0) {
                mVelocities[i].MultiplyInPlace(reducedLength);
            }
            mLifeFrames[i]++;
            if (mLifeFrames[i] >= 15) {
                mActiveFlags[i] = 0;
                mLifeFrames[i] = 0;
            }
        }
    }
}

void ParticlePool::Draw() {
    for (s32 i = 0; i < 40; i++) {
        if (mActiveFlags[i] != 0) {
            DrawScaledEntryOnUpper(gParticlePoolEntriesByImage[mImageIndices[i]], mPositions[i].mX >> 12,
                                   mPositions[i].mY >> 12, -1, 0, 0x1000, mAngles[i]);
        }
    }
}

s32 RisingTargetScene::TryInitOnCreate() {
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1210;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_UP_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_UP_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_UP_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 416);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    gMainDispcntFlags |= 8;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 1;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x1010;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1810;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_DOWN_NCG_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2CharPtr());
    UncompressToHalfwords(fileData, G2S_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_DOWN02_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_DOWN01_NSC_BIN);
    UncompressToHalfwords(fileData, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_BG_MOGURA_DOWN_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 416);
    GXS_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    gSubDispcntFlags |= 12;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_MOGURA_NCG_BIN);
    UncompressToHalfwords(fileData, OBJ_VRAM_PTR);
    UncompressToHalfwords(fileData, SUB_OBJ_VRAM_PTR);
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_MOGURA_D_2D_MGVS_MOGURA_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 256);
    GX_LoadOBJPltt(fileData, 0, 256);
    GXS_LoadOBJPltt(fileData, 0, 256);
    FreeBlockIfNotNull(fileData);
    ResetForStartCode(-1);
    return 1;
}

s32 RisingTargetScene::AdvanceOnExecute() {
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
    mPile.Advance();
    return 1;
}

s32 RisingTargetScene::DrawObject() {
    DrawNumberAndEntry(mScore, 6);
    DrawEntryAndNumber(mShownTopValue);
    DrawCountdown();
    DrawSecondsRemaining();
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Draw();
    }
    mPile.Draw();
    return 1;
}

void RisingTargetScene::DrawCountdown() {
    s32 countdown = mCountdownRemaining;
    if (countdown > 240) {
        return;
    }
    if (countdown <= 60) {
        return;
    }
    s32 seconds = countdown / 60;
    if (seconds >= 4) {
        seconds = 3;
    }
    DrawNumberWithMatrix(128, 96, seconds, -1, -1, 2048, 0);
}

void RisingTargetScene::DrawSecondsRemaining() {
    if (mRoundFramesRemaining < 0) {
        return;
    }
    DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[3], 128, 16, NULL);
    if (mRoundFramesRemaining == 0) {
        DrawNumberWithMatrix(128, 40, 0, 1, 0, 2048, 0);
    } else {
        DrawNumberWithMatrix(128, 40, (mRoundFramesRemaining - 1) / 60 + 1, 1, 0, 2048, 0);
    }
}

void RisingTargetScene::ResetForStartCode(s32 startCode) {
    gGainStartsAvailable = 1;
    gPenaltyTouchCount = 0;
    mScore = 0;
    mShownTopValue = GetTopValueIfLive();
    SetLatestValueAndBeatBestIfLive(0);
    for (s32 i = 0; i < 20; i++) {
        PlaneVector homePos((i % 5 * 42 + 44) << 12, (i / 5 + 1) * 40 << 12);
        mTargets[i].Reset(&homePos);
    }
    mPile.Clear();
    mPile.SetDropPosX(0x80000);
    mCountdownRemaining = 0;
    mRoundFramesRemaining = -1;
    mEndTimer = 0;
    mHandlerFunc = &RisingTargetScene::StartCountdown;
    mResultTimer = 0;
}

void RisingTargetScene::StartCountdown() {
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    mHandlerFunc = &RisingTargetScene::AdvanceCountdown;
    mCountdownRemaining = 241;
}

void RisingTargetScene::AdvanceCountdown() {
    mCountdownRemaining--;
    if (mCountdownRemaining == 60) {
        OpenButton(13, 128, 96, 0, -1, 16);
        StartSound(NCS_SE_SYS_START_COUNT_0);
    } else if (mCountdownRemaining == 120 || mCountdownRemaining == 180 || mCountdownRemaining == 240) {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    } else if (mCountdownRemaining <= 0) {
        RemoveButtonsOfKind(13);
        mHandlerFunc = &RisingTargetScene::StartRound;
    }
}

void RisingTargetScene::StartRound() {
    mRoundFramesRemaining = 1800;
    mHandlerFunc = &RisingTargetScene::AdvanceRound;
}

void RisingTargetScene::AdvanceRound() {
    for (s32 i = 0; i < 10; i++) {
        if (gGainStartsAvailable <= 0) {
            break;
        }
        if (mRoundFramesRemaining < 600) {
            if (mTargets[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15].TryStartRise(2) != 0) {
                gGainStartsAvailable--;
            }
        } else {
            if (mTargets[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15].TryStartRise(1) != 0) {
                gGainStartsAvailable--;
            }
        }
    }
    s32 framesRemaining = mRoundFramesRemaining;
    if (framesRemaining == 60 || framesRemaining == 120 || framesRemaining == 180 || framesRemaining == 240 ||
        framesRemaining == 300 || framesRemaining == 420 || framesRemaining == 660 || framesRemaining == 900 ||
        framesRemaining == 1200 || framesRemaining == 1560) {
        gGainStartsAvailable++;
    }
    s32 framesRemainingBeforeStep = mRoundFramesRemaining;
    s32 randomValue = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * (framesRemainingBeforeStep / 96 * 3 + 10) >> 15;
    switch (randomValue) {
        case 1:
            break;
        case 2:
            break;
        case 3:
            if (framesRemainingBeforeStep < 600) {
                mTargets[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15].TryStartRise(5);
            } else {
                mTargets[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15].TryStartRise(4);
            }
            break;
    }
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
        for (s32 j = 0; j < gPresentParticipantCount; j++) {
            if (mTargets[i].IsGainPressed(j) != 0) {
                mTargets[i].EnterPressedState();
                mTargets[i].StartParticlesAndScorePopup(j, 1);
                mScore++;
                mPile.AddDrop();
                if (mScore >= mShownTopValue) {
                    mShownTopValue = mScore;
                }
            } else if (mTargets[i].IsPenaltyPressed(j) != 0) {
                mTargets[i].EnterPressedState();
                mTargets[i].StartParticlesAndScorePopup(j, -3);
                mScore -= 3;
                if (mScore < 0) {
                    mScore = 0;
                }
                if (mScore < mShownTopValue) {
                    mShownTopValue = mScore;
                }
                if ((s32) GetTopValueIfLive() > mShownTopValue) {
                    mShownTopValue = GetTopValueIfLive();
                }
            }
        }
    }
    if (mRoundFramesRemaining > 0) {
        mRoundFramesRemaining--;
    } else {
        mHandlerFunc = &RisingTargetScene::StartEndTimer;
    }
    s32 framesRemainingAfterStep = mRoundFramesRemaining;
    if (framesRemainingAfterStep % 60 != 0) {
        return;
    }
    if (framesRemainingAfterStep < 0) {
        return;
    }
    if (framesRemainingAfterStep == 0) {
        StartSound(NCS_SE_VS_TIMEUP_A);
    } else if (framesRemainingAfterStep <= 180) {
        StartSound(NCS_SE_VS_COUNT_A0);
    } else if (framesRemainingAfterStep <= 360) {
        StartSound(NCS_SE_VS_COUNT_A1);
    } else if (framesRemainingAfterStep <= 600) {
        StartSound(NCS_SE_VS_COUNT_A2);
    }
}

void RisingTargetScene::StartEndTimer() {
    mIsEntryEnabled = 0;
    mHandlerFunc = &RisingTargetScene::AdvanceEndTimer;
    mEndTimer = FRAMES_PER_SECOND;
}

void RisingTargetScene::AdvanceEndTimer() {
    mEndTimer--;
    if (mEndTimer <= 0) {
        mHandlerFunc = &RisingTargetScene::StartResultTimer;
        mRoundFramesRemaining = -1;
    }
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
    }
}

void RisingTargetScene::StartResultTimer() {
    mResultTimer = 44;
    mHandlerFunc = &RisingTargetScene::AdvanceResultTimer;
}

void RisingTargetScene::AdvanceResultTimer() {
    if (mResultTimer > 0) {
        mResultTimer--;
    } else {
        mHandlerFunc = &RisingTargetScene::ReportScoreAndEnterAdvanceTargets;
    }
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
    }
}

void RisingTargetScene::ReportScoreAndEnterAdvanceTargets() {
    mHandlerFunc = &RisingTargetScene::AdvanceTargets;
    SetLatestValueAndBeatBestIfLive(mScore);
    if (mScore >= mShownTopValue) {
        mShownTopValue = mScore;
    }
    StartStateAndClearRevealIfLive(16);
}

void RisingTargetScene::AdvanceTargets() {
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
    }
}

RisingTarget::~RisingTarget() {}
