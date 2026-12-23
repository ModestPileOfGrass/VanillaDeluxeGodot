#include "ov129/multi_rising_target_scene.h"
#include "main/course_table.h"
#include "ov129/multi_pair_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov129/entries_and_counters.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "ov127/upper_entry_records.h"
#include "ov127/entries_by_kind_and_rising_gain_entries.h"
#include "ov127/rising_penalty_entries.h"
#include "ov127/rising_target_particle_entries.h"
#include "ov127/pile_target_entries.h"
#include "ov127/pile_entries_by_index_mod4.h"
#include "ov129/multi_piece_scene.h"
#include "ov127/dealer.h"
#include "ov127/common.h"
#include "ov130/model_render_default_scale.h"
#include "main/model_render.h"
#include "particle_system.h"
#include "main/frame_counter.h"
#include "animation_lookup.h"
#include "render_object_resources_5.h"
#include "model_draw_state.h"
#include "main/file_slot.h"
#include "main/slot_players.h"
#include "main/second_startup_screen.h"
#include "main/common.h"
#include "ov129/multi_flyer_shot_scene.h"
#include "ov129/bonus_spark_images.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/bonus_puff_images.h"
#include "ov129/thrown_shot_rotated_entries.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/line_attachment.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "fixed12.h"
#include "timing.h"

s32 gMultiRisingTargetSceneArchiveSlots[3] = {0x26, 0x2e, 0x2f};
KindTableRecord gMultiRisingTargetSceneRecord = {
    {CreateMultiRisingTargetScene, 0x179, 0x179}, 1, 0xb, gMultiRisingTargetSceneArchiveSlots};
s32 gMultiPenaltyTouchCount;

MultiRisingTarget::MultiRisingTarget() {}

MultiPile::MultiPile() {}

Process *CreateMultiRisingTargetScene(void) {
    return new MultiRisingTargetScene();
}

void MultiRisingTarget::Reset(PlaneVector *homePos) {
    mHomePos.mX = homePos->mX;
    mHomePos.mY = homePos->mY;
    mOffset.mX = 0;
    mOffset.mY = 131072;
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
    mPlayerIndex = 0;
    mScoreChange = 0;
    mLowerTimer = 0;
    mIsFast = 0;
}

void MultiRisingTarget::StartParticlesAndScorePopup(s32 playerIndex, s32 scoreChange) {
    for (s32 i = 0; i < 3; i++) {
        u16 angle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) << 1;
        u16 speedAngle = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) >> 1;
        s32 columnDirection = FX_CosIdx(angle);
        s32 speedFactor = FX_CosIdx(speedAngle);
        mParticlePositions[i].mX =
            (s32) (((s64) speedFactor * MUL_FIXED12_ROUNDED(columnDirection, 0x8000) + 0x800) >> 12);
        s32 rowDirection = FX_SinIdx(angle);
        mParticlePositions[i].mY =
            (s32) (((s64) speedFactor * MUL_FIXED12_ROUNDED(rowDirection, 0x8000) + 0x800) >> 12);
        s32 columnVelocity = (s32) (((s64) speedFactor * MUL_FIXED12_ROUNDED(columnDirection, 0x4000) + 0x800) >> 12);
        mParticlePositions[i].mX += mHomePos.mX;
        s32 rowVelocity = (s32) (((s64) speedFactor * MUL_FIXED12_ROUNDED(rowDirection, 0x4000) + 0x800) >> 12);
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
    mPlayerIndex = playerIndex;
    mScoreChange = scoreChange;
}

void MultiRisingTarget::StartRise(s32 kind) {
    if (kind != 0) {
        if (mState != 0) {
            return;
        }
    }
    mIsFast = 0;
    if (kind == 2) {
        mState = 1;
        mIsFast = 1;
    } else if (kind == 5) {
        mState = MULTI_RISING_TARGET_STATE_PENALTY_RISE;
        mIsFast = 1;
    } else {
        mState = kind;
    }
    if (mState == 1 || mState == MULTI_RISING_TARGET_STATE_PENALTY_RISE) {
        mOffset.mY = 131072;
    }
    mStateFrames = 0;
}

void MultiRisingTarget::Advance() {
    if (mState == 1 || mState == MULTI_RISING_TARGET_STATE_PENALTY_RISE) {
        s32 level = gSelectedLevel;
        mStateFrames++;
        if (mIsFast == 1) {
            if ((u32) level <= 1) {
                if (mStateFrames <= 64) {
                    mOffset.mY -= 3072;
                    if (mOffset.mY <= 0) {
                        mOffset.mY = 0;
                        mStateFrames = 65;
                    }
                } else if (mStateFrames > 96) {
                    mOffset.mY += 3072;
                }
            } else {
                if (mStateFrames <= 32) {
                    mOffset.mY -= 6144;
                    if (mOffset.mY <= 0) {
                        mOffset.mY = 0;
                        mStateFrames = 33;
                    }
                } else if (mStateFrames > 48) {
                    mOffset.mY += 6144;
                }
            }
        } else {
            if ((u32) level <= 1) {
                if (mStateFrames <= 64) {
                    mOffset.mY -= 2048;
                } else if (mStateFrames > 96) {
                    mOffset.mY += 2048;
                }
            } else {
                if (mStateFrames <= 32) {
                    mOffset.mY -= 4096;
                } else if (mStateFrames > 48) {
                    mOffset.mY += 4096;
                }
            }
        }
        if (mOffset.mY >= 131072) {
            mOffset.mY = 131072;
            mState = 0;
            mStateFrames = 0;
        }
    } else if (mState == MULTI_RISING_TARGET_STATE_GAIN_LOWER ||
               mState == MULTI_RISING_TARGET_STATE_PENALTY_LOWER) {
        if (mLowerTimer > 0) {
            mLowerTimer--;
        } else {
            mOffset.mY += 4096;
            if (mOffset.mY >= 32768) {
                mOffset.mY = 32768;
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
        if (mScorePopupFramesRemaining < 32) {
            return;
        }
        if (mScoreChange >= 0) {
            mScorePopupPos.mY -= 8192;
            return;
        }
        mScorePopupPos.mY += 8192;
        if (mScorePopupPos.mY >= 720896) {
            mScorePopupPos.mY = 720896;
        }
    }
}

void MultiRisingTarget::Draw() {
    if (mParticleFramesRemaining > 0) {
        for (s32 i = 0; i < 3; i++) {
            DrawEntriesOnLower(gRisingTargetParticleEntries[0], mParticlePositions[i].mX >> 12,
                               mParticlePositions[i].mY >> 12, -1, 0);
        }
    }
    if (mScorePopupFramesRemaining > 0) {
        DrawEntryByIndex(mPlayerIndex, mScorePopupPos.mX >> 12, (mScorePopupPos.mY >> 12) - 8, 0, 1);
        if (mScoreChange > 0) {
            DrawMatrixEntryOnLower(gMultiEntryLists[mPlayerIndex + 8], (mScorePopupPos.mX >> 12) - 8,
                                   (mScorePopupPos.mY >> 12) + 8, -1, 1, NULL);
            s32 glyphBase;
            switch (mPlayerIndex) {
                case 0:
                    glyphBase = 20;
                    break;

                case 1:
                    glyphBase = 80;
                    break;

                case 2:
                    glyphBase = 0;
                    break;

                case 3:
                    glyphBase = 40;
                    break;

                default:
                    glyphBase = 60;
                    break;
            }

            DrawNumberByDivision((mScorePopupPos.mX >> 12) + 8, (mScorePopupPos.mY >> 12) + 8, mScoreChange, 0, 1,
                                 NUMBER_ALIGNMENT_CENTERED_ON_X, glyphBase);
        } else if (mScoreChange < 0) {
            DrawMatrixEntryOnLower(gMultiEntryLists[mPlayerIndex + 14], (mScorePopupPos.mX >> 12) - 8,
                                   (mScorePopupPos.mY >> 12) + 8, -1, 1, NULL);
            s32 glyphBase;
            switch (mPlayerIndex) {
                case 0:
                    glyphBase = 20;
                    break;

                case 1:
                    glyphBase = 80;
                    break;

                case 2:
                    glyphBase = 0;
                    break;

                case 3:
                    glyphBase = 40;
                    break;

                default:
                    glyphBase = 60;
                    break;
            }

            DrawNumberByDivision((mScorePopupPos.mX >> 12) + 8, (mScorePopupPos.mY >> 12) + 8, -mScoreChange, 0, 1,
                                 NUMBER_ALIGNMENT_CENTERED_ON_X, glyphBase);
        }
    }
    switch (mState) {
        case 1: {
            s32 offsetRow = mOffset.mY;
            if (offsetRow >= 0x18000) {
                break;
            }
            if (offsetRow >= 0x10000) {
                DrawEntriesOnLower(gRisingGainEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 3);
                break;
            }
            if (offsetRow >= 0x8000) {
                DrawEntriesOnLower(gRisingGainEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 2);
                break;
            }
            DrawEntriesOnLower(gRisingGainEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 2);
            DrawEntriesOnLower(gRisingGainEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            break;
        }

        case MULTI_RISING_TARGET_STATE_GAIN_LOWER: {
            if (mPlayerIndex != gOwnParticipantIndex) {
                DrawMatrixEntryOnLower(gMultiEntryLists[30], (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                       (mHomePos.mY >> 12) + (mOffset.mY >> 12) - 20, -1, 0, NULL);
            }
            DrawEntriesOnLower(gRisingGainEntries.mPressedFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 2);
            s32 offsetRow = mOffset.mY;
            if (offsetRow >= 0x8000) {
                break;
            }
            DrawEntriesOnLower(gRisingGainEntries.mPressedSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 3);
            break;
        }

        case MULTI_RISING_TARGET_STATE_PENALTY_RISE: {
            s32 offsetRow = mOffset.mY;
            if (offsetRow >= 0x18000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 3);
                break;
            }
            if (offsetRow >= 0x10000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 3);
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                break;
            }
            if (offsetRow >= 0x8000) {
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 1);
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                DrawEntriesOnLower(gRisingPenaltyEntries.mRiseThirdEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                   (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
                break;
            }
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 1);
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 2);
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseThirdEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            DrawEntriesOnLower(gRisingPenaltyEntries.mRiseFourthEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            break;
        }

        case MULTI_RISING_TARGET_STATE_PENALTY_LOWER: {
            if (mPlayerIndex != gOwnParticipantIndex) {
                DrawMatrixEntryOnLower(gMultiEntryLists[30], (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                                       (mHomePos.mY >> 12) + (mOffset.mY >> 12) - 28, -1, 0, NULL);
            }
            DrawEntriesOnLower(gRisingPenaltyEntries.mPressedFirstEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 1);
            DrawEntriesOnLower(gRisingPenaltyEntries.mPressedSecondEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            s32 offsetRow = mOffset.mY;
            if (offsetRow >= 0x8000) {
                break;
            }
            DrawEntriesOnLower(gRisingPenaltyEntries.mPressedThirdEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (offsetRow >> 12), -1, 3);
            DrawEntriesOnLower(gRisingPenaltyEntries.mPressedFourthEntries, (mHomePos.mX >> 12) + (mOffset.mX >> 12),
                               (mHomePos.mY >> 12) + (mOffset.mY >> 12), -1, 3);
            break;
        }
    }
}

BOOL MultiRisingTarget::IsPressedWithinRadius(s32 playerIndex) {
    BOOL isNewPress = FALSE;
    if (gTouchRecords[playerIndex].mDown != 0) {
        if (gTouchRecords[playerIndex].mDownChanged != 0) {
            isNewPress = TRUE;
        }
    }
    if (isNewPress == 0) {
        return FALSE;
    }
    if (mOffset.mY >= 0x18000) {
        return FALSE;
    }
    s32 horizontalDelta = gTouchRecords[playerIndex].mX - (mHomePos.mX >> 12);
    s32 verticalDelta = gTouchRecords[playerIndex].mY - (mHomePos.mY >> 12);
    s32 squaredDistance = horizontalDelta * horizontalDelta + verticalDelta * verticalDelta;
    return squaredDistance <= 256;
}

BOOL MultiRisingTarget::IsGainPressed(s32 playerIndex) {
    if (mState != 1) {
        return FALSE;
    }
    return IsPressedWithinRadius(playerIndex);
}

BOOL MultiRisingTarget::IsPenaltyPressed(s32 playerIndex) {
    if (mState != MULTI_RISING_TARGET_STATE_PENALTY_RISE) {
        return FALSE;
    }
    return IsPressedWithinRadius(playerIndex);
}

void MultiRisingTarget::EnterPressedState() {
    if (mState == 1) {
        mState = MULTI_RISING_TARGET_STATE_GAIN_LOWER;
        StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_CHOROHIT, mHomePos.mX);
        mLowerTimer = 20;
    } else if (mState == MULTI_RISING_TARGET_STATE_PENALTY_RISE) {
        mState = MULTI_RISING_TARGET_STATE_PENALTY_LOWER;
        gMultiPenaltyTouchCount++;
        if (gMultiPenaltyTouchCount < 10) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_0, mHomePos.mX);
        } else if (gMultiPenaltyTouchCount < 20) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_1, mHomePos.mX);
        } else if (gMultiPenaltyTouchCount < 30) {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_2, mHomePos.mX);
        } else {
            StartSoundWithPanFromFixedX(NCS_SE_VS_MOG_LUIGIHIT_3, mHomePos.mX);
            gMultiPenaltyTouchCount = 0;
        }
        mLowerTimer = 20;
    }
}

void MultiPile::Clear() {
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
        mDropOrderBySlot[i] = 0;
    }
    mDropCount = 0;
}

void MultiPile::Advance() {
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

void MultiPile::Draw() {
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

void MultiPile::AddDrop() {
    mDropCount++;
    s32 dropCountOrSlotIndex = mDropCount;
    s32 landingRow;
    if (dropCountOrSlotIndex <= 5) {
        landingRow = (152 - dropCountOrSlotIndex * 9) << 12;
    } else if (dropCountOrSlotIndex <= 15) {
        landingRow = (152 - ((dropCountOrSlotIndex - 5) / 2 + 5) * 9) << 12;
    } else if (dropCountOrSlotIndex <= 30) {
        landingRow = (152 - ((dropCountOrSlotIndex - 15) / 3 + 10) * 9) << 12;
    } else {
        landingRow = -552808;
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
            mDropOrderBySlot[i] = mDropCount;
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

void MultiPile::SetDropPosX(s32 dropColumn) {
    mDropPosX = dropColumn;
}

void MultiPlayerPiles::ClearPiles() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPiles[i].Clear();
        }
    }
}

void MultiPlayerPiles::AdvancePiles() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPiles[i].Advance();
        }
    }
}

void MultiPlayerPiles::DrawPiles() {
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            mPiles[i].Draw();
        }
    }
}

void MultiPlayerPiles::AddDropForPlayer(s32 playerIndex) {
    mPiles[playerIndex].AddDrop();
}

void MultiPlayerPiles::SetDropPosXForPlayer(s32 playerIndex, s32 dropColumn) {
    mPiles[playerIndex].SetDropPosX(dropColumn);
}

void MultiParticlePool::Clear() {
    for (s32 i = 0; i < 40; i++) {
        mActiveFlags[i] = 0;
        mLifeFrames[i] = 0;
    }
}

void MultiParticlePool::AddBurst(PlaneVector *burstPos) {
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

void MultiParticlePool::Advance() {
    for (s32 i = 0; i < 40; i++) {
        if (mActiveFlags[i] != 0) {
            mPositions[i].mX += mVelocities[i].mX;
            mPositions[i].mY += mVelocities[i].mY;
            s32 reducedLength = (s64) ((*((&mVelocities[i]))).ComputeLength() * 6 / 8);
            if (((&mVelocities[i]))->TryNormalize() != 0) {
                ((&mVelocities[i]))->MultiplyInPlace(reducedLength);
            }
            mLifeFrames[i]++;
            if (mLifeFrames[i] >= 15) {
                mActiveFlags[i] = 0;
                mLifeFrames[i] = 0;
            }
        }
    }
}

void MultiParticlePool::Draw() {
    for (s32 i = 0; i < 40; i++) {
        if (mActiveFlags[i] != 0) {
            DrawScaledEntryOnUpper(gParticlePoolEntriesByImage[mImageIndices[i]], mPositions[i].mX >> 12,
                                   mPositions[i].mY >> 12, -1, 0, 0x1000, mAngles[i]);
        }
    }
}

s32 MultiRisingTargetScene::TryInitOnCreate() {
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
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.PlaceEntriesAndCountersAtFixedY();
    mEntriesAndCounters.mIsSigned = 1;
    ResetForStartCode(-1);
    return 1;
}

s32 MultiRisingTargetScene::AdvanceOnExecute() {
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mPlayerPiles.AdvancePiles();
    return 1;
}

s32 MultiRisingTargetScene::DrawObject() {
    mEntriesAndCounters.DrawEntriesAndCounters();
    DrawCountdown();
    DrawSecondsRemaining();
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Draw();
    }
    mPlayerPiles.DrawPiles();
    return 1;
}

void MultiRisingTargetScene::DrawCountdown() {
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
    DrawFourDigitNumberWithMatrix(128, 96, seconds, -1, -1, 2048, 0, 0);
}

void MultiRisingTargetScene::DrawSecondsRemaining() {
    if (mRoundFramesRemaining < 0) {
        return;
    }
    DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[3], 128, 16, NULL);
    if (mRoundFramesRemaining == 0) {
        DrawFourDigitNumberWithMatrix(128, 40, 0, 1, 0, 2048, 0, 0);
    } else {
        DrawFourDigitNumberWithMatrix(128, 40, (mRoundFramesRemaining - 1) / 60 + 1, 1, 0, 2048, 0, 0);
    }
}

void MultiRisingTargetScene::ResetForStartCode(s32 startCode) {
    gMultiPenaltyTouchCount = 0;
    mEntriesAndCounters.ClearBlinkValuesAndOffset();
    for (s32 i = 0; i < 20; i++) {
        PlaneVector homePos((i % 5 * 42 + 44) << 12, (i / 5 + 1) * 40 << 12);
        mTargets[i].Reset(&homePos);
    }
    mPlayerPiles.ClearPiles();
    for (s32 j = 0; j < gPresentParticipantCount; j++) {
        mPlayerPiles.SetDropPosXForPlayer(j, mEntriesAndCounters.mOffset.mX + mEntriesAndCounters.mEntries[j].mPosX);
    }
    mCountdownRemaining = 0;
    mRoundFramesRemaining = -1;
    mEndTimer = 0;
    mHandlerFunc = &MultiRisingTargetScene::StartCountdown;
    mResultTimer = 0;
    gThirdKindX = 128;
    gThirdKindY = 160;
}

void MultiRisingTargetScene::StartCountdown() {
    mHandlerFunc = &MultiRisingTargetScene::AdvanceCountdown;
    mCountdownRemaining = 241;
}

void MultiRisingTargetScene::AdvanceCountdown() {
    mCountdownRemaining--;
    if (mCountdownRemaining == 60) {
        OpenButton(13, 128, 96, 0, -1, 16);
        StartSound(NCS_SE_SYS_START_COUNT_0);
    } else if (mCountdownRemaining == 120 || mCountdownRemaining == 180 || mCountdownRemaining == 240) {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    } else if (mCountdownRemaining <= 0) {
        RemoveButtonsOfKind(13);
        mHandlerFunc = &MultiRisingTargetScene::StartRound;
    }
}

void MultiRisingTargetScene::StartRound() {
    mRoundFramesRemaining = 1800;
    mHandlerFunc = &MultiRisingTargetScene::AdvanceRound;
}

void MultiRisingTargetScene::AdvanceRound() {
    u32 randomValue = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * (mRoundFramesRemaining / 96 * 3 + 10) >> 15;
    s32 riseKind = 0;
    if (gSelectedLevel == 0) {
        if (randomValue - 1 <= 2) {
            riseKind = 1;
        }
    } else if (gSelectedLevel == 1) {
        if (randomValue - 1 <= 1) {
            riseKind = 1;
        } else if (randomValue == 3) {
            riseKind = 4;
        }
    } else if (randomValue - 1 <= 2) {
        if (((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) == 0) {
            riseKind = 1;
        } else {
            riseKind = 4;
        }
    }
    if (mRoundFramesRemaining < 600) {
        if (riseKind == 1) {
            riseKind = 2;
        } else if (riseKind == 4) {
            riseKind = 5;
        }
    }
    if (riseKind != 0) {
        mTargets[(AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 20 >> 15].StartRise(riseKind);
    }
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
        for (s32 j = 0; j < gPresentParticipantCount; j++) {
            s32 playerIndex = GetPlayerInOrder(j);
            if (mTargets[i].IsGainPressed(playerIndex) != 0) {
                mTargets[i].EnterPressedState();
                AddToCounterIfLive(playerIndex, 1);
                mTargets[i].StartParticlesAndScorePopup(playerIndex, 1);
                mPlayerPiles.AddDropForPlayer(playerIndex);
            } else if (mTargets[i].IsPenaltyPressed(playerIndex) != 0) {
                mTargets[i].EnterPressedState();
                RemoveFromCounterIfLive(playerIndex, 3);
                mTargets[i].StartParticlesAndScorePopup(playerIndex, -3);
            }
        }
    }
    if (mRoundFramesRemaining > 0) {
        mRoundFramesRemaining--;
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
    } else {
        mHandlerFunc = &MultiRisingTargetScene::StartEndTimer;
    }
}

void MultiRisingTargetScene::StartEndTimer() {
    SetLowMusicTargetBigStepFlagOn();
    mHandlerFunc = &MultiRisingTargetScene::AdvanceEndTimer;
    mEndTimer = FRAMES_PER_SECOND;
}

void MultiRisingTargetScene::AdvanceEndTimer() {
    mEndTimer--;
    if (mEndTimer <= 0) {
        mHandlerFunc = &MultiRisingTargetScene::StartResultTimer;
        mRoundFramesRemaining = -1;
    }
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
    }
}

void MultiRisingTargetScene::StartResultTimer() {
    mEntriesAndCounters.StartOffsetMove(163840);
    mResultTimer = 44;
    mHandlerFunc = &MultiRisingTargetScene::AdvanceResultTimer;
}

void MultiRisingTargetScene::AdvanceResultTimer() {
    if (mResultTimer > 0) {
        mResultTimer--;
    } else {
        mHandlerFunc = &MultiRisingTargetScene::ShowRankAndEnterAdvanceTargets;
    }
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
    }
}

void MultiRisingTargetScene::ShowRankAndEnterAdvanceTargets() {
    mHandlerFunc = &MultiRisingTargetScene::AdvanceTargets;
    if (mEntriesAndCounters.DoCounterValuesMatch() == 1) {
        StartLiveSceneState(12);
        return;
    }
    StartLiveSceneState(ComputeCounterRankIfLive(GetOwnParticipantIndex()) + 13);
}

void MultiRisingTargetScene::AdvanceTargets() {
    for (s32 i = 0; i < 20; i++) {
        mTargets[i].Advance();
    }
}

MultiPile::~MultiPile() {}

MultiRisingTarget::~MultiRisingTarget() {}

