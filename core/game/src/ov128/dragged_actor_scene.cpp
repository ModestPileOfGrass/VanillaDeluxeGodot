#include "ov128/dragged_actor_scene.h"
#include "main/course_table.h"
#include "ov128/rising_target_scene.h"
#include "types.h"
#include "ov128/common.h"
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
#include "ov127/upper_entry_records.h"
#include "ov127/dragged_actor_entries.h"
#include "ov127/touch_image_entries.h"
#include "ov127/dropper_sequence_rows.h"
#include "ov127/faller_entry.h"
#include "ov127/dragged_actor_trail_sequences.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/textured_strip.h"
#include "main/common.h"
#include "registers.h"
#include "ov128/climb_scene.h"
#include "ov128/value_table_scene_state_machine.h"
#include "main/system_init_and_sleep.h"
#include "main/nameplate_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/minigames_text_screen.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "uncompress_to_halfwords.h"
#include "main/view_bounds_checks.h"
#include "main/random_init_from_ticks.h"
#include "ov127/mic_sampling.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "ov127/matrix_entry.h"
#include "vram_load_2d_graphics.h"
#include "fixed_vector_math_3.h"
#include "timing.h"

EdgeShot::EdgeShot() {}

Faller::Faller() {}

Process *CreateDraggedActorScene() {
    return new DraggedActorScene();
}

s32 gDraggedActorSceneArchiveSlots[2] = {36, 47};

KindTableRecord gKindRecord357 = {{CreateDraggedActorScene, 357, 357}, 1, 30, gDraggedActorSceneArchiveSlots};

void EdgeShot::Clear() {
    mPos.mX = 0;
    mPos.mY = 0;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mIsActive = 0;
}

void EdgeShot::Start(PlaneVector *startPos, PlaneVector *velocity) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mVelocity.mX = velocity->mX;
    mVelocity.mY = velocity->mY;
    mIsActive = 1;
}

void EdgeShot::Advance() {
    if (mIsActive == 0) {
        return;
    }
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
    if (mPos.mX < -65536 || mPos.mX >= 1179648 || mPos.mY < -131072 || mPos.mY > 917504) {
        mIsActive = 0;
    }
}

void EdgeShot::Draw() {
    if (mIsActive == 0) {
        return;
    }
    DrawEntriesOnLower(gDraggedActorSingleEntryPointer, mPos.mX / 4096, mPos.mY / 4096, -1, -1);
}

BOOL EdgeShot::IsWithinRadius(PlaneVector *targetPos) {
    PlaneVector delta = ComputePairDifference(&mPos, &targetPos->mX);
    s32 firstSquare = (((s64) delta.mX * delta.mX + 0x800) >> 12);
    s32 secondSquare = (((s64) delta.mY * delta.mY + 0x800) >> 12);
    return firstSquare + secondSquare <= 147456;
}

void DraggedActor::Reset(s32 touchIndex, PlaneVector *startPos) {
    mTouchIndex = touchIndex;
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    PlaneVector *posRef = &mPos;
    mPrevPos.mX = posRef->mX;
    mPrevPos.mY = posRef->mY;
    PlaneVector *prevPosRef = &mPrevPos;
    mHomePos.mX = prevPosRef->mX;
    mHomePos.mY = prevPosRef->mY;
    mState = DRAGGED_ACTOR_STATE_CYCLE_IMAGES;
    mImageShownFrames = 0;
    mImageIndex = 0;
    mIsDragging = 0;
    mVelocity.mX = 0;
    mVelocity.mY = 0;
    mUnk_4d = 0;
    mBlinkRemaining = 0;
    mIsMoveSoundPending = 0;
    mTouchOffset.mX = 0;
    mTouchOffset.mY = 14;
}

void DraggedActor::AdvanceMoveToTouch() {
    mUnk_4d = 0;
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    if (mBlinkRemaining > 0) {
        mBlinkRemaining--;
    }
    RefreshTouchPos();
    if (mState == DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
        if (*(volatile s32 *) &mVelocity.mX != 0 || mVelocity.mY != 0) {
            mPos.mX += mVelocity.mX;
            mPos.mY += mVelocity.mY;
            s32 velocityLength = mVelocity.ComputeLength();
            if (velocityLength - 512 < 0) {
                mVelocity.mX = 0;
                mVelocity.mY = 0;
            } else if (mVelocity.TryNormalize() == 0) {
                mVelocity.mX = 0;
                mVelocity.mY = 0;
            } else {
                mVelocity.MultiplyInPlace(velocityLength - 512);
            }
        } else if (gTouchRecords[mTouchIndex].mDown != 0) {
            PlaneVector dragDelta;
            mPos.mX = (gTouchRecords[mTouchIndex].mX - mTouchOffset.mX) << 12;
            mPos.mY = (gTouchRecords[mTouchIndex].mY - mTouchOffset.mY) << 12;
            s32 rowDelta = mPos.mY - mPrevPos.mY;
            dragDelta.mX = mPos.mX - mPrevPos.mX;
            dragDelta.mY = rowDelta;
            s32 dragDistance = dragDelta.ComputeLength();
            if (mIsDragging == 1 && dragDistance >= 65536) {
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
            } else if (dragDistance >= 16384) {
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
                s32 touchColumn = gTouchRecords[mTouchIndex].mX - mTouchOffset.mX;
                s32 touchRow = gTouchRecords[mTouchIndex].mY - mTouchOffset.mY;
                mPos.mX = touchColumn << 12;
                mPos.mY = touchRow << 12;
                mIsDragging = 1;
            }
            mIsMoveSoundPending = 1;
        }
    }
    if (mPos.mX < 65536) {
        mPos.mX = 65536;
    } else if (mPos.mX > 983040) {
        mPos.mX = 983040;
    }
    if (mPos.mY < 32768) {
        mPos.mY = 32768;
    } else if (mPos.mY > 688128) {
        mPos.mY = 688128;
    }
    AdvanceState();
}

void DraggedActor::RefreshTouchPos() {
    mPrevTouchPos.mX = mTouchPos.mX;
    mPrevTouchPos.mY = mTouchPos.mY;
    if (mIsDragging == 0) {
        s32 touchIndex = mTouchIndex;
        BOOL isNewPress = FALSE;
        if (gTouchRecords[touchIndex].mDown != 0 && gTouchRecords[touchIndex].mDownChanged != 0) {
            isNewPress = TRUE;
        }
        if (isNewPress != 0) {
            mTouchPos.mX = gTouchRecords[touchIndex].mX - mTouchOffset.mX;
            mTouchPos.mY = gTouchRecords[mTouchIndex].mY - mTouchOffset.mY;
            mPrevTouchPos.mX = mTouchPos.mX;
            mPrevTouchPos.mY = mTouchPos.mY;
        }
    } else if (gTouchRecords[mTouchIndex].mDown == 0) {
        mIsDragging = 0;
    } else {
        mTouchPos.mX = gTouchRecords[mTouchIndex].mX - mTouchOffset.mX;
        mTouchPos.mY = gTouchRecords[mTouchIndex].mY - mTouchOffset.mY;
    }
}

void DraggedActor::RefreshTouchAndAdvanceState() {
    mPrevPos.mX = mPos.mX;
    mPrevPos.mY = mPos.mY;
    RefreshTouchPos();
    AdvanceState();
}

void DraggedActor::AdvanceState() {
    switch (mState) {
        case DRAGGED_ACTOR_STATE_CYCLE_IMAGES:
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
        case DRAGGED_ACTOR_STATE_HURT_THEN_SOUND:
            mImageShownFrames++;
            if (mImageShownFrames < 12) {
                return;
            }
            mImageShownFrames = 0;
            mImageIndex = 0;
            StartSoundWithPanFromFixedX(NCS_SE_MGS_BOMBOM, mPos.mX);
            mState = DRAGGED_ACTOR_STATE_IMAGES_THEN_BLINK;
            break;
        case DRAGGED_ACTOR_STATE_IMAGES_THEN_BLINK:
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
            mBlinkRemaining = 240;
            mState = DRAGGED_ACTOR_STATE_BLINK_THEN_HOME;
            break;
        case DRAGGED_ACTOR_STATE_BLINK_THEN_HOME:
            if (mBlinkRemaining > 180) {
                return;
            }
            mPos.mX = mHomePos.mX;
            mPos.mY = mHomePos.mY;
            PlaneVector *posRef = &mPos;
            mPrevPos.mX = posRef->mX;
            mPrevPos.mY = posRef->mY;
            mState = DRAGGED_ACTOR_STATE_CYCLE_IMAGES;
            break;
    }
}

void DraggedActor::StartHurt() {
    if (mState == DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
        mImageShownFrames = 0;
        mImageIndex = 0;
        mState = DRAGGED_ACTOR_STATE_HURT_THEN_SOUND;
    }
}

void DraggedActor::Draw() {
    if ((mBlinkRemaining > 0) & (mBlinkRemaining % 10 < 5)) {
        return;
    }
    switch (mState) {
        case DRAGGED_ACTOR_STATE_BLINK_THEN_HOME:
            break;
        case DRAGGED_ACTOR_STATE_CYCLE_IMAGES:
            DrawEntriesOnLower(gImageEntriesByTouch[mImageIndex + mTouchIndex * 2], mPos.mX / 4096, mPos.mY / 4096, -1,
                               -1);
            break;
        case DRAGGED_ACTOR_STATE_HURT_THEN_SOUND:
            DrawEntriesOnLower(gDraggedActorEntries[mTouchIndex * 2 + 1], mPos.mX / 4096, mPos.mY / 4096, -1, -1);
            break;
        case DRAGGED_ACTOR_STATE_IMAGES_THEN_BLINK:
            DrawEntriesOnLower(gDraggedActorEntries[mImageIndex + 8], mPos.mX / 4096, mPos.mY / 4096, -1, -1);
            break;
    }
}

void Faller::Clear() {
    mIsActive = 0;
}

void Faller::Start(PlaneVector *startPos, s32 targetPosX, PlaneVector *velocity) {
    if (mIsActive == 1) {
        return;
    }
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    mTargetPosX = targetPosX;
    mVelocity.mX = velocity->mX;
    mVelocity.mY = velocity->mY;
    mVelocity.mX = mVelocity.mY * ((mTargetPosX - mPos.mX) / 128) / 4096;
    mAngleStep = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4096 >> 15) + 256;
    mScaleDivisor = 1024;
    mAngle = 0;
    mIsActive = 1;
}

void Faller::Advance() {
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
    } else if (mPos.mX < mTargetPosX) {
        mPos.mX = mTargetPosX;
        mVelocity.mX = 0;
    }
    mScaleDivisor += (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 256 >> 15;
    if (mScaleDivisor >= 8192) {
        mScaleDivisor = 8192;
    }
    mAngle += mAngleStep;
    if (mPos.mY >= 917504) {
        mIsActive = 0;
    }
}

void Faller::Draw() {
    if (mIsActive == 0) {
        return;
    }
    s32 scale = FX_Div(4096, mScaleDivisor);
    DrawScaledEntryByRow(gFallerEntryPointer, mPos.mX / 4096, mPos.mY / 4096, -1, 1, scale, mAngle);
}

BOOL Faller::IsWithinRadius(PlaneVector *targetPos) {
    PlaneVector delta = ComputePairDifference(&mPos, &targetPos->mX);
    s32 firstSquare = (((s64) delta.mX * delta.mX + 0x800) >> 12);
    s32 secondSquare = (((s64) delta.mY * delta.mY + 0x800) >> 12);
    return firstSquare + secondSquare <= 3211264;
}

s32 DraggedActorScene::TryInitOnCreate() {
    u8 *bg3SecondBlockPtr;
    u8 *bg2SecondBlockPtr;
    SetScreenGap(64);
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3 | 3;
    reg_G2_BG0CNT = reg_G2_BG0CNT & 0x43 | 0x1210;
    void *fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP1_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG0ScrPtr());
    FreeBlockIfNotNull(fileData);
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~3 | 2;
    reg_G2_BG2CNT = reg_G2_BG2CNT & 0x43 | 0x5410;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP2_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG2ScrPtr());
    FreeBlockIfNotNull(fileData);
    bg2SecondBlockPtr = BG2_SCR_U8() + 0x800;
    MIi_CpuClear16(0x37f, bg2SecondBlockPtr, 0x800);
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~3 | 1;
    reg_G2_BG3CNT = reg_G2_BG3CNT & 0x43 | 0x5610;
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP3_NSC_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3ScrPtr());
    FreeBlockIfNotNull(fileData);
    bg3SecondBlockPtr = BG3_SCR_U8() + 0x800;
    MIi_CpuClear16(0x37f, bg3SecondBlockPtr, 0x800);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP_NCG_BIN);
    UncompressToHalfwords(fileData, G2_GetBG3CharPtr());
    FreeBlockIfNotNull(fileData);
    fileData = LoadFileToHeapAndStoreCache(FILE_VS_ESCAPE_D_2D_MGVS_BG_ESCAPE_UP_NCL_BIN);
    FlushCacheRangeOrAll(fileData, 416);
    GX_LoadBGPltt(fileData, 96, 416);
    FreeBlockIfNotNull(fileData);
    G2x_SetBlendAlpha_(&(reg_G2_BLDCNT), 4, 1, 6, 10);
    gMainDispcntFlags |= 13;
    gSubDispcntFlags |= 8;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~3 | 3;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & 0x43 | 0x1210;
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
    ResetForStartCode(-1);
    return 1;
}

s32 DraggedActorScene::AdvanceOnExecute() {
    mDropperEntry.AdvanceImage();
    mTrailEntry.AdvanceImage();
    AdvanceDropper();
    AdvanceDropperSequence();
    AdvanceTrailState();
    for (s32 i = 0; i < 64; i++) {
        mFallers[i].Advance();
    }
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
    return 1;
}

s32 DraggedActorScene::DrawObject() {
    DrawNumberAndEntry(GetLatestValueIfLive(), 6);
    DrawEntryAndNumber(GetTopValueIfLive());
    DrawCountdown();
    mActor.Draw();
    for (s32 i = 0; i < 64; i++) {
        mEdgeShots[i].Draw();
    }
    for (s32 i = 0; i < 64; i++) {
        mFallers[i].Draw();
    }
    mTrailEntry.mPriorityOverride = 1;
    mDropperEntry.mPriorityOverride = 1;
    if (mTrailState >= 0) {
        if (mTrailState < DRAGGED_ACTOR_TRAIL_LEFT_START) {
            mTrailEntry.DrawImage(mDropperPosX / 4096 - 32, 116);
        } else {
            mTrailEntry.DrawImage(mDropperPosX / 4096 + 32, 116);
        }
    }
    mDropperEntry.DrawImage(mDropperPosX / 4096, 64);
    return 1;
}

void DraggedActorScene::DrawCountdown() {
    if (mCountdownRemaining > 240 || mCountdownRemaining <= 60) {
        return;
    }
    s32 seconds = mCountdownRemaining / 60;
    if (seconds >= 4) {
        seconds = 3;
    }
    DrawNumberWithMatrix(128, 96, seconds, -1, -1, 2048, 0);
}

void DraggedActorScene::ResetForStartCode(s32 startCode) {
    SetLatestValueAndBeatBestIfLive(0);
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        PlaneVector startPos(0x80000, 0x80000);
        mActor.Reset(0, &startPos);
    }
    for (s32 i = 0; i < 64; i++) {
        mEdgeShots[i].Clear();
    }
    for (s32 i = 0; i < 64; i++) {
        mFallers[i].Clear();
    }
    mCountdownRemaining = 0;
    mEndTimer = 0;
    mHandlerFunc = &DraggedActorScene::StartCountdown;
    mShotProgressPerCall = 10;
    mShotProgress = 0;
    mAtTargetFrames = 0;
    mNextFallerIndex = 0;
    mRoundFrames = 0;
    mPlayingFallerSoundId = 0;
    mDropperPosX = 0x80000;
    SetMainBg2Scroll(128 - mDropperPosX / 4096, 0);
    SetMainBg3Scroll(128 - mDropperPosX / 4096, 0);
    do {
        mDropperTargetPosX = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 224 >> 15) + 16 << 12;
    } while (mDropperTargetPosX > mDropperPosX - 0x20000 && mDropperTargetPosX < mDropperPosX + 0x20000);
    mDropperVelocityX = 0;
    mDropperEntry.SetupFromTable(gDropperSequenceTable, 0, 1, 1, 1);
    mDropperEntry.mIsRunning = 1;
    mDropperEntry.mScreenGap = GetScreenGap();
    mTrailEntry.SetupFromTable(gTrailSequenceTables, 0, 1, 1, 1);
    mTrailEntry.mIsRunning = 0;
    mTrailEntry.mScreenGap = GetScreenGap();
    mDropperSequenceIndex = 0;
    mTrailState = DRAGGED_ACTOR_TRAIL_NONE;
    mPlayingDropperSoundId = 0;
}

void DraggedActorScene::StartCountdown() {
    if (mBlinkCycles == 0) {
        mIsEntryEnabled = 1;
        mBlinkCycles = 1;
        mEntryBlinkFrames = 0;
    }
    mHandlerFunc = &DraggedActorScene::AdvanceCountdown;
    mCountdownRemaining = 241;
}

void DraggedActorScene::AdvanceCountdown() {
    mCountdownRemaining--;
    if (mCountdownRemaining == 60) {
        OpenButton(13, 128, 96, 0, -1, 16);
        StartSound(NCS_SE_SYS_START_COUNT_0);
    } else if (mCountdownRemaining == 120 || mCountdownRemaining == 180 || mCountdownRemaining == 240) {
        StartSound(NCS_SE_SYS_START_COUNT_1);
    } else if (mCountdownRemaining <= 0) {
        RemoveButtonsOfKind(13);
        mHandlerFunc = &DraggedActorScene::EnterRound;
    }
    mActor.RefreshTouchAndAdvanceState();
}

void DraggedActorScene::EnterRound() {
    mHandlerFunc = &DraggedActorScene::AdvanceRound;
}

void DraggedActorScene::AdvanceRound() {
    mRoundFrames++;
    if (mRoundFrames >= 999999) {
        mRoundFrames = 999999;
    }
    SetLatestValueAndBeatBestIfLive(mRoundFrames);
    mActor.AdvanceMoveToTouch();
    if (mActor.mState == DRAGGED_ACTOR_STATE_CYCLE_IMAGES && mActor.mBlinkRemaining <= 0) {
        for (s32 i = 0; i < 64; i++) {
            if (mEdgeShots[i].mIsActive != 0 && mEdgeShots[i].IsWithinRadius(&mActor.mPos) != 0) {
                mActor.StartHurt();
                break;
            }
        }
        for (s32 i = 0; i < 64; i++) {
            if (mFallers[i].mIsActive != 0 && mFallers[i].IsWithinRadius(&mActor.mPos) != 0) {
                mActor.StartHurt();
                break;
            }
        }
    }
    if (mActor.mState != DRAGGED_ACTOR_STATE_CYCLE_IMAGES) {
        mHandlerFunc = &DraggedActorScene::StartEndTimer;
    }
    mShotProgressPerCall = (mRoundFrames / 120 + 10) / 2;
    if (mShotProgressPerCall > 400) {
        mShotProgressPerCall = 400;
    }
    mShotProgress += mShotProgressPerCall;
    if (mShotProgress >= 200) {
        s32 rightEdge = 272;
        s32 bottomEdge = 208;
        s32 unusedValue = 0x8000;
        s32 firstSlot = 0;
        do {
            mShotProgress -= 200;
            s32 slotIndex = firstSlot;
            for (; slotIndex < 64; slotIndex++) {
                if (mEdgeShots[slotIndex].mIsActive == 0) {
                    s32 startColumn;
                    s32 startRow;
                    switch ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15) {
                        case DRAGGED_ACTOR_SHOT_EDGE_TOP:
                            startColumn = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 288 >> 15) - 16;
                            startRow = -16;
                            break;
                        case DRAGGED_ACTOR_SHOT_EDGE_BOTTOM:
                            startColumn = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 288 >> 15) - 16;
                            startRow = bottomEdge;
                            break;
                        case DRAGGED_ACTOR_SHOT_EDGE_LEFT:
                            startColumn = -16;
                            startRow = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 224 >> 15) - 16;
                            break;
                        case DRAGGED_ACTOR_SHOT_EDGE_RIGHT:
                            startColumn = rightEdge;
                            startRow = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 224 >> 15) - 16;
                            break;
                    }
                    startColumn <<= 12;
                    startRow <<= 12;
                    AdvanceRandomAndSetCaller();
                    s32 shotSpeed = (mRoundFrames + 6144) / 2;
                    PlaneVector shotVelocity;
                    if (shotSpeed >= 0x8000) {
                        shotSpeed = 0x8000;
                    }
                    shotVelocity.SetXY(mActor.mPos.mX - startColumn, mActor.mPos.mY - startRow);
                    if (shotVelocity.TryNormalize() != 0) {
                        shotVelocity.MultiplyInPlace(shotSpeed);
                    }
                    PlaneVector shotStartPos(startColumn, startRow);
                    mEdgeShots[slotIndex].Start(&shotStartPos, &shotVelocity);
                    break;
                }
            }
        } while (mShotProgress >= 200);
    }
    for (s32 i = 0; i < 64; i++) {
        mEdgeShots[i].Advance();
    }
}

void DraggedActorScene::StartEndTimer() {
    mIsEntryEnabled = 0;
    mHandlerFunc = &DraggedActorScene::AdvanceEndTimer;
    mEndTimer = FRAMES_PER_SECOND;
}

void DraggedActorScene::AdvanceEndTimer() {
    mEndTimer--;
    if (mEndTimer <= 0) {
        mHandlerFunc = &DraggedActorScene::EnterAdvanceActorState;
    }
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mActor.AdvanceState();
    }
}

void DraggedActorScene::EnterAdvanceActorState() {
    mHandlerFunc = &DraggedActorScene::AdvanceActorState;
    StartStateAndClearRevealIfLive(18);
}

void DraggedActorScene::AdvanceActorState() {
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mActor.AdvanceState();
    }
}

void DraggedActorScene::AdvanceDropper() {
    s32 speedMagnitude;
    s32 velocityCopy = mDropperVelocityX;
    s32 brakeDistance = 0;
    speedMagnitude = velocityCopy;
    if (velocityCopy < 0) {
        speedMagnitude = -velocityCopy;
    }
    while (speedMagnitude > 0) {
        brakeDistance += speedMagnitude;
        speedMagnitude -= 128;
    }
    if (velocityCopy != 0 || mDropperTargetPosX != mDropperPosX) {
        mPlayingDropperSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingDropperSoundId, 1, 192, 4, 0, 0,
                                                                   ComputeSoundPanFromFixedX(mDropperPosX), 0);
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
            } else if (mDropperVelocityX < 4096) {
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
            } else if (mDropperVelocityX > -4096) {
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
                    s32 dropStartRow = -128 - GetScreenGap() << 12;
                    s32 dropColumn = mDropperTargetPosX;
                    PlaneVector dropPos(dropColumn, dropStartRow);
                    PlaneVector dropVelocity(0, 12288);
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

void DraggedActorScene::AdvanceDropperSequence() {
    s32 atTargetFrames = mAtTargetFrames;
    if (atTargetFrames == 60) {
        mDropperSequenceIndex = 1;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
    } else if (atTargetFrames == 480) {
        mDropperSequenceIndex = 3;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
    } else if (mDropperSequenceIndex == 1 && mDropperEntry.mIsRunning == 0) {
        mDropperSequenceIndex = 2;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
    } else if (mDropperSequenceIndex == 3 && mDropperEntry.mIsRunning == 0) {
        mDropperSequenceIndex = 0;
        mDropperEntry.SetupFromTable(&gDropperSequenceTable[mDropperSequenceIndex], 0, 1, 1, 1);
        mDropperEntry.mIsRunning = 1;
    }
}

void DraggedActorScene::AdvanceTrailState() {
    s32 trailState = mTrailState;
    switch (trailState) {
        case DRAGGED_ACTOR_TRAIL_NONE:
            if (mDropperVelocityX == 0) {
                return;
            }
            if (mDropperVelocityX > 0) {
                mTrailState = DRAGGED_ACTOR_TRAIL_RIGHT_START;
            } else {
                mTrailState = DRAGGED_ACTOR_TRAIL_LEFT_START;
            }
            mTrailEntry.SetupFromTable(&gTrailSequenceTables[mTrailState], 0, 1, 1, 1);
            mTrailEntry.mIsRunning = 1;
            break;
        case DRAGGED_ACTOR_TRAIL_RIGHT_START:
        case DRAGGED_ACTOR_TRAIL_LEFT_START:
            if (mTrailEntry.mIsRunning != 0) {
                return;
            }
            mTrailState = trailState + 1;
            mTrailEntry.SetupFromTable(&gTrailSequenceTables[mTrailState], 0, 0, 1, 1);
            mTrailEntry.mIsRunning = 1;
            break;
        case DRAGGED_ACTOR_TRAIL_RIGHT_MOVING:
        case DRAGGED_ACTOR_TRAIL_LEFT_MOVING:
            if (mDropperVelocityX != 0) {
                return;
            }
            mTrailState = trailState + 1;
            mTrailEntry.SetupFromTable(&gTrailSequenceTables[mTrailState], 0, 1, 1, 1);
            mTrailEntry.mIsRunning = 1;
            break;
        case DRAGGED_ACTOR_TRAIL_RIGHT_ENDING:
        case DRAGGED_ACTOR_TRAIL_LEFT_ENDING:
            if (mTrailEntry.mIsRunning == 0) {
                mTrailState = DRAGGED_ACTOR_TRAIL_NONE;
            }
            break;
    }
}

Faller::~Faller() {}

EdgeShot::~EdgeShot() {}

