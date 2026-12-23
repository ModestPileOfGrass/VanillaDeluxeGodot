#include "ov129/multi_drop_bin_scene.h"
#include "main/course_table.h"
#include "ov129/multi_ring_piece_scene.h"
#include "ov129/ring_piece_sequence_tables.h"
#include "ov129/ring_piece_next_player_box_entries.h"
#include "ov129/ring_piece_taken_count_entries.h"
#include "ov129/ring_piece_center_image_entries.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/multi_scene_state_machine.h"
#include "ov127/part_dropper.h"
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
#include "ov129/player_cycle.h"
#include "ov129/entries_and_counters.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/second_startup_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/minigames_text_screen.h"
#include "autoload_2/vector_arithmetic.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "uncompress_to_halfwords.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/line_attachment.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "autoload_2/sine_table.h"
#include "file_archive_access.h"
#include "ov129/multi_character.h"
#include "ov127/floater.h"
#include "main/slot_players.h"
#include "main/nameplate_screen.h"
#include "main/textured_strip.h"
#include "ov127/touch_button.h"
#include "cpu_copy_clear_16.h"
#include "timing.h"

enum {
    HANDLER_START_NEXT_PLAYER_AFTER_NEXT_PLAYER_BOX_PRESSED,
    HANDLER_START_RESULT_TIMER_AND_ADJUST_COUNTERS,
};

inline MultiRingPieceSceneFn MultiRingPieceScene::HandlerFor(s32 use) {  // PORT: by value, was a reference to a temporary
    return use == HANDLER_START_NEXT_PLAYER_AFTER_NEXT_PLAYER_BOX_PRESSED ? &MultiRingPieceScene::StartNextPlayer
           : &MultiRingPieceScene::StartResultTimerAndAdjustCounters;
}

RingPiece::RingPiece() {}

Process *CreateMultiRingPieceScene(void) {
    return new MultiRingPieceScene();
}

s32 MultiRingPieceScene::TryInitOnCreate() {
    SetIrqsPerFrame(1);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x1414;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG2OFS = 0;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 3;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x1414;
    reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 3;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x1414;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    void *mainBgChars = LoadFileToHeapAndStoreCache(FILE_MG_FLOWER_D_2D_MG_BG_FLOWER_UP_NCG_BIN);
    UncompressToHalfwords(mainBgChars, G2_GetBG2CharPtr());
    FreeBlockIfNotNull(mainBgChars);
    void *subBgChars = LoadFileToHeapAndStoreCache(FILE_MG_FLOWER_D_2D_MG_BG_FLOWER_DOWN_NCG_BIN);
    UncompressToHalfwords(subBgChars, G2S_GetBG2CharPtr());
    FreeBlockIfNotNull(subBgChars);
    void *mainBgScreen = LoadFileToHeapAndStoreCache(FILE_MG_FLOWER_D_2D_MG_BG_FLOWER_UP_NSC_BIN);
    UncompressToHalfwords(mainBgScreen, G2_GetBG2ScrPtr());
    FreeBlockIfNotNull(mainBgScreen);
    void *subBgScreen = LoadFileToHeapAndStoreCache(FILE_MG_FLOWER_D_2D_MG_BG_FLOWER_DOWN_NSC_BIN);
    UncompressToHalfwords(subBgScreen, G2S_GetBG2ScrPtr());
    UncompressToHalfwords(subBgScreen, G2S_GetBG3ScrPtr());
    FreeBlockIfNotNull(subBgScreen);
    void *mainBgPalette = LoadFileToHeapAndStoreCache(FILE_MG_FLOWER_D_2D_MG_BG_FLOWER_UP_NCL_BIN);
    FlushCacheRangeOrAll(mainBgPalette, 416);
    GX_LoadBGPltt(mainBgPalette, 96, 416);
    FreeBlockIfNotNull(mainBgPalette);
    void *subBgPalette = LoadFileToHeapAndStoreCache(FILE_MG_FLOWER_D_2D_MG_BG_FLOWER_DOWN_NCL_BIN);
    FlushCacheRangeOrAll(subBgPalette, 416);
    GXS_LoadBGPltt(subBgPalette, 96, 416);
    FreeBlockIfNotNull(subBgPalette);
    reg_G2_BLDCNT = 0;
    G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 4, 8, 6, 10);
    gMainDispcntFlags |= 4;
    gSubDispcntFlags |= 12;
    void *objChars = LoadFileToHeapAndStoreCache(FILE_VS_FLOWER_US_D_2D_MGVS_FLOWER_NCG_BIN);
    UncompressToHalfwords(objChars, OBJ_VRAM_PTR);
    UncompressToHalfwords(objChars, SUB_OBJ_VRAM_PTR);
    FreeBlockIfNotNull(objChars);
    void *objPalette = LoadFileToHeapAndStoreCache(FILE_VS_FLOWER_D_2D_MGVS_FLOWER_NCL_BIN);
    FlushCacheRangeOrAll(objPalette, 256);
    GX_LoadOBJPltt(objPalette, 0, 256);
    GXS_LoadOBJPltt(objPalette, 0, 256);
    FreeBlockIfNotNull(objPalette);
    mEntriesAndCounters.ResetAll();
    mEntriesAndCounters.SetEntryPosYAndDrawMode(655360, 1, -1);
    mEntriesAndCounters.SetCounterPosYAndDrawMode(720896, 1, -1);
    mEntriesAndCounters.mIsSigned = 1;
    mEntriesAndCounters.ClearBlinkValuesAndOffset();
    ResetForStartCode(-1);
    gMainDispcntFlags |= 1;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    mPartDropper.InitModelAndFallingParts();
    mCamera.ResetFallingPartsView();
    gThirdKindX = 128;
    gThirdKindY = 160;
    return TRUE;
}

s32 MultiRingPieceScene::AdvanceOnExecute() {
    mEntriesAndCounters.AdvanceBlinkingAndOffsetMove();
    mPlayerCycle.AdvanceCycleToTargetPlayer();
    mFirstPieceSequence.AdvanceImage();
    mSecondPieceSequence.AdvanceImage();
    if (mCenterImageTimer > 0) {
        if (mDraggedPieceIndex == -1) {
            mCenterImageTimer -= 1;
            if (mCenterImageTimer <= 0) {
                if (mPiecesRemaining >= 1) {
                    mCenterImageIndex = 2;
                    mFirstPieceSequence.TryStartFirstImage();
                    mSecondPieceSequence.TryStartFirstImage();
                }
            }
        } else {
            mCenterImageTimer = FRAMES_PER_SECOND;
        }
    }
    if (mHandlerFunc != 0) {
        (this->*mHandlerFunc)();
    }
    mPartDropper.AdvanceHandlerAndFallingParts();
    return 1;
}

s32 MultiRingPieceScene::DrawObject() {
    mPlayerCycle.DrawCurrentPlayer();
    mEntriesAndCounters.DrawEntriesAndCounters();
    if (mIsRoundShown == 1) {
        DrawNumberPlusOneAndEntry(mRoundIndex, 222, 60, -1, 1);
    }
    if (mIsCurrentPlayerStarted == 1) {
        if (mCurrentPlayer == gOwnParticipantIndex) {
            if (mIsNextPlayerBoxOn == 1) {
                DrawEntriesOnBoth(gNextPlayerBoxEntries[0], gRegionCode == REGION_CODE_J ? 24 : 38,
                                  gRegionCode == REGION_CODE_J ? 96 : 160, -1, 1);
            } else {
                DrawEntriesOnBoth(gNextPlayerBoxEntries[1], gRegionCode == REGION_CODE_J ? 24 : 38,
                                  gRegionCode == REGION_CODE_J ? 96 : 160, -1, 1);
            }
        }
        DrawEntriesOnBoth(gTakenCountEntries[mPiecesTakenCount], 24, 64, -1, 1);
    }
    if (mIsResultShown == 1) {
        DrawEntryByIndex(mCurrentPlayer, 128, 144, -1, -1);
        s32 glyphBase;
        if (mIsTakeCountOdd == 1) {
            DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[mCurrentPlayer + 8], 120, 160, NULL);
            switch (mCurrentPlayer) {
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
            DrawNumberByDivision(136, 160, 1, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, glyphBase);
        } else {
            DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[mCurrentPlayer + 14], 120, 160, NULL);
            switch (mCurrentPlayer) {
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
            DrawNumberByDivision(136, 160, 1, 0, 0, NUMBER_ALIGNMENT_LAST_DIGIT_AT_X, glyphBase);
        }
    }
    mWaveAngle += 192;
    SetSubBg2Scroll((FX_SinIdx(mWaveAngle) + 128) / 256,
                    (FX_SinIdx(mWaveAngle) + 128) / 256 + 8);
    SetSubBg3Scroll((128 - FX_SinIdx(mWaveAngle)) / 256,
                    (128 - FX_SinIdx(mWaveAngle)) / 256);
    DrawEntriesOnBoth(gCenterImageEntries[mCenterImageIndex], 128, 96, -1, 1);
    for (s32 i = 0; i < 21; i++) {
        if (mPieces[i].mIsActive != 0) {
            u8 isNotDragged = 1;
            if (mDraggedPieceIndex == i) {
                isNotDragged = 0;
            }
            if (mPieceSequenceIndex == 0) {
                mFirstPieceSequence.mIsEntryTransformKept = 0;
                mFirstPieceSequence.mPriorityOverride = isNotDragged;
                mFirstPieceSequence.mAngle = mPieces[i].mAngle + 0x8000;
                mFirstPieceSequence.DrawImage(mPieces[i].mPos.mX >> 12, mPieces[i].mPos.mY >> 12);
            } else {
                mSecondPieceSequence.mIsEntryTransformKept = 0;
                mSecondPieceSequence.mPriorityOverride = isNotDragged;
                mSecondPieceSequence.mAngle = mPieces[i].mAngle + 0x8000;
                mSecondPieceSequence.DrawImage(mPieces[i].mPos.mX >> 12, mPieces[i].mPos.mY >> 12);
            }
        }
    }
    mCamera.ResetFallingPartsView();
    mPartDropper.DrawModelAndFallingParts();
    return 1;
}

void MultiRingPieceScene::ResetForStartCode(s32 restartArg) {
    if (restartArg == -1) {
        mCycleCount = 0;
        mRoundIndex = 0;
        mIsRoundShown = 1;
    } else {
        ReplaceShownKind(-1);
        mPartDropper.ClearFallingPartsAndEnterReady();
        mRoundIndex += 1;
    }
    mPlayerCycle.StartCycleToTargetPlayer(mFirstPlayer);
    mFirstPieceSequence.SetupFromTable(&gFirstPieceSequenceTable, 1, 1, 1, 1);
    mFirstPieceSequence.mIsRunning = 0;
    mFirstPieceSequence.mScreenGap = GetScreenGap();
    mSecondPieceSequence.SetupFromTable(&gMultiRingPieceSceneSequenceTable, 1, 1, 1, 1);
    mSecondPieceSequence.mIsRunning = 0;
    mSecondPieceSequence.mScreenGap = GetScreenGap();
    mFirstPieceSequence.TryStartImage(3);
    mPieceSequenceIndex = -1;
    {
        PlaneVector zeroPos(0, 0);
        mTouchPos.mX = zeroPos.mX;
        mTouchPos.mY = zeroPos.mY;
    }
    mPrevTouchPos.mX = mTouchPos.mX;
    mPrevTouchPos.mY = mTouchPos.mY;
    SetScreenGap(32);
    for (s32 i = 0; i < 21; i++) {
        mPieces[i].mIsActive = 0;
        mPieces[i].mIsDragged = 0;
        mPieces[i].mIsReleased = 0;
        mPieces[i].mIsTaken = 0;
        mPieces[i].mPlayerIndex = -1;
        mPieces[i].mPos.mX = 0;
        mPieces[i].mPos.mY = 0;
        mPieces[i].mDragTouchPos.mX = 0;
        mPieces[i].mDragTouchPos.mY = 0;
        mPieces[i].mVelocity.mX = 0;
        mPieces[i].mVelocity.mY = 0;
    }
    mPiecesRemaining = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 9 >> 15) + 12;
    u16 randomValue = AdvanceRandomAndSetCaller() >> 16 & 0x7fff;
    s32 ringStartAngle = randomValue << 1;
    s32 i;
    for (i = 0; i < mPiecesRemaining; i++) {
        mPieces[i].mAngle = ringStartAngle + (i * 65536) / mPiecesRemaining;
        mPieces[i].mPos.mX = 0;
        mPieces[i].mPos.mY = 196608;
        mPieces[i].mPos.Rotate(mPieces[i].mAngle);
        mPieces[i].mPos.mX += 524288;
        mPieces[i].mPos.mY += 393216;
        mPieces[i].mIsActive = 1;
    }
    for (s32 j = 0; j < mPiecesRemaining; j++) {
        s32 swapIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * mPiecesRemaining >> 15;
        if (swapIndex != j) {
            u16 savedAngle = mPieces[j].mAngle;
            mPieces[j].mAngle = mPieces[swapIndex].mAngle;
            mPieces[swapIndex].mAngle = savedAngle;
            s32 savedPosHorizontal = mPieces[j].mPos.mX;
            s32 savedPosVertical = mPieces[j].mPos.mY;
            mPieces[j].mPos.mX = mPieces[swapIndex].mPos.mX;
            mPieces[j].mPos.mY = mPieces[swapIndex].mPos.mY;
            mPieces[swapIndex].mPos.mX = savedPosHorizontal;
            mPieces[swapIndex].mPos.mY = savedPosVertical;
        }
    }
    mCurrentPlayer = -1;
    mDraggedPieceIndex = -1;
    mIsTakeCountOdd = 0;
    mHandlerFunc = &MultiRingPieceScene::EnterUntilCycleDone;
    mCenterImageTimer = 0;
    mResultTimer = 0;
    mCenterImageIndex = 2;
    mAreAllPiecesGone = 0;
    mWaveAngle = 0;
    reg_G2_BLDCNT = 0;
    G2x_SetBlendAlpha_(&reg_G2S_DB_BLDCNT, 4, 8, 6, 10);
    for (i = 0; i < 4; i++) {
        mUnk_2444[i] = 0;
        mUnk_2434[i] = 0;
    }
    mShownKind = -1;
    mPiecesTakenCount = 0;
    mResultKind = 0;
    mIsNextPlayerBoxOn = 0;
    mIsCurrentPlayerStarted = 0;
    mIsResultShown = 0;
    mNextPlayerTimer = 0;
}

void MultiRingPieceScene::AdvanceFallingPieces() {
    mAreAllPiecesGone = 1;
    for (s32 i = 0; i < 21; i++) {
        if (mPieces[i].mIsActive == 0) {
            continue;
        }
        if (mPieces[i].mIsDragged == 1) {
            mAreAllPiecesGone = 0;
            continue;
        }
        if (mPieces[i].mIsReleased == 0) {
            mAreAllPiecesGone = 0;
            continue;
        }
        if (i == mDraggedPieceIndex) {
            continue;
        }
        mPieces[i].mVelocity.mY += 256;
        if (mPieces[i].mVelocity.mY >= 16384) {
            mPieces[i].mVelocity.mY = 16384;
        }
        mPieces[i].mPos.mX += mPieces[i].mVelocity.mX;
        mPieces[i].mPos.mY += mPieces[i].mVelocity.mY;
        if (mPieces[i].mPos.mY >= 0x100000) {
            mPieces[i].mIsActive = 0;
        } else {
            mAreAllPiecesGone = 0;
        }
    }
}

void MultiRingPieceScene::ReplaceShownKind(s32 kind) {
    if (mShownKind >= 0) {
        RemoveButtonsOfKind(mShownKind);
    }
    mShownKind = kind;
    if (mShownKind < 0) {
        return;
    }
    OpenButton(mShownKind, 128, 24, 0, -1, 16);
}

BOOL MultiRingPieceScene::IsTouchPressedInNextPlayerBox() {
    if (mPiecesRemaining <= 0) {
        return FALSE;
    }
    if (mPiecesTakenCount <= 0) {
        return FALSE;
    }
    if (mPiecesTakenCount >= 3) {
        return FALSE;
    }
    s32 playerIndex = mCurrentPlayer;
    BOOL isTouchPressed = FALSE;
    if (gTouchRecords[playerIndex].mDown != 0) {
        if (gTouchRecords[playerIndex].mDownChanged != 0) {
            isTouchPressed = TRUE;
        }
    }
    if (isTouchPressed == 0) {
        return FALSE;
    }
    s32 regionCode = gRegionCode;
    PlaneVector touchPos(gTouchRecords[playerIndex].mX, gTouchRecords[playerIndex].mY);
    if (regionCode == 74) {
        if (touchPos.mX >= 0 && touchPos.mX <= 48 && touchPos.mY >= 80 && touchPos.mY <= 111) {
            return TRUE;
        }
    } else {
        if (touchPos.mX >= 0 && touchPos.mX <= 70 && touchPos.mY >= 144 && touchPos.mY <= 176) {
            return TRUE;
        }
    }
    return FALSE;
}

void MultiRingPieceScene::EnterUntilCycleDone() {
    mCycleCount += 1;
    mHandlerFunc = &MultiRingPieceScene::AdvanceUntilCycleDone;
}

void MultiRingPieceScene::AdvanceUntilCycleDone() {
    BOOL isCycleDone = mPlayerCycle.mTimer < 0;
    if (isCycleDone) {
        mHandlerFunc = &MultiRingPieceScene::StartNextPlayer;
    }
}

void MultiRingPieceScene::StartNextPlayer() {
    if (mPiecesTakenCount > 0) {
        mIsNextPlayerBoxOn = 0;
    }
    mPiecesTakenCount = 0;
    if (mCurrentPlayer >= 0) {
        RemoveButtonsOfKind(mCurrentPlayer + 28);
    }
    if (mCurrentPlayer < 0) {
        mCurrentPlayer = mFirstPlayer;
    } else {
        mCurrentPlayer += 1;
    }
    if (mCurrentPlayer >= gPresentParticipantCount) {
        mCurrentPlayer = 0;
    }
    OpenButton(mCurrentPlayer + TOUCH_BUTTON_KIND_PARTICIPANT_FIRST, 128, 184, 0, -1, 4);
    mIsCurrentPlayerStarted = 1;
    mHandlerFunc = &MultiRingPieceScene::AdvanceDraggingAndTakePieces;
}

s32 gMultiRingPieceSceneArchiveSlots[4] = {0x16, 0x25, 0xf, 0x2f};

void MultiRingPieceScene::AdvanceDraggingAndTakePieces() {
    u8 touchPixelTop;
    if (mNextPlayerTimer > 0) {
        mNextPlayerTimer -= 1;
        if (mNextPlayerTimer <= 0) {
            mHandlerFunc = &MultiRingPieceScene::StartNextPlayer;
        }
        AdvanceFallingPieces();
        return;
    }
    mPrevTouchPos.mX = mTouchPos.mX;
    mPrevTouchPos.mY = mTouchPos.mY;
    s32 touchPlayer = mCurrentPlayer;
    if (gTouchRecords[touchPlayer].mDown != 0) {
        touchPixelTop = gTouchRecords[touchPlayer].mY;
        touchPixelTop = (u16) touchPixelTop;
        mTouchPos.mX = gTouchRecords[touchPlayer].mX << 12;
        mTouchPos.mY = touchPixelTop << 12;
    }
    s32 draggedIndex = mDraggedPieceIndex;
    if (draggedIndex < 0) {
        if (IsTouchPressedInNextPlayerBox()) {
            StartSound2(NCS_SE_VS_PLAYER_PASS);
            mHandlerFunc = HandlerFor(HANDLER_START_NEXT_PLAYER_AFTER_NEXT_PLAYER_BOX_PRESSED);
        } else {
            BOOL isPressed = FALSE;
            if (gTouchRecords[mCurrentPlayer].mDown != 0) {
                if (gTouchRecords[mCurrentPlayer].mDownChanged != 0) {
                    isPressed = TRUE;
                }
            }
            if (isPressed) {
                for (s32 i = 0; i < 21; i++) {
                    if (mPieces[i].mIsActive != 0 && mPieces[i].mIsDragged != 1 && mPieces[i].mIsReleased != 1) {
                        BOOL isNearPiece;
                        {
                            PlaneVector offsetToPiece = ComputePairDifference((&mPieces[i].mPos), &mTouchPos.mX);
                            isNearPiece = offsetToPiece.ComputeLength() < 0x18000;
                        }
                        if (isNearPiece) {
                            StartSound2(NCS_SE_MGH_HANA_CHIGIRU);
                            mPieces[i].mIsDragged = 1;
                            mPieces[i].mVelocity.mX = 0;
                            mPieces[i].mVelocity.mY = 0;
                            mDraggedPieceIndex = i;
                            mPieces[i].mDragTouchPos.mX = mTouchPos.mX;
                            mPieces[i].mDragTouchPos.mY = mTouchPos.mY;
                            ReplaceShownKind(-1);
                            mCenterImageIndex = 2;
                            mFirstPieceSequence.TryStartFirstImage();
                            mSecondPieceSequence.TryStartFirstImage();
                            break;
                        }
                    }
                }

                if (mDraggedPieceIndex < 0) {
                    for (s32 i = 0; i < 21; i++) {
                        if (mPieces[i].mIsActive != 0 && mPieces[i].mIsDragged != 1 &&
                            mCurrentPlayer == mPieces[i].mPlayerIndex) {
                            BOOL isNearOwnPiece;
                            {
                                PlaneVector offsetToOwnPiece = ComputePairDifference((&mPieces[i].mPos), &mTouchPos.mX);
                                isNearOwnPiece = offsetToOwnPiece.ComputeLength() < 0x18000;
                            }
                            if (isNearOwnPiece) {
                                mPieces[i].mIsDragged = 1;
                                mPieces[i].mVelocity.mX = 0;
                                mPieces[i].mVelocity.mY = 0;
                                mDraggedPieceIndex = i;
                                mPieces[i].mDragTouchPos.mX = mTouchPos.mX;
                                mPieces[i].mDragTouchPos.mY = mTouchPos.mY;
                                break;
                            }
                        }
                    }
                }
            }
        }
    } else {
        BOOL isNewlyTaken = FALSE;
        if (gTouchRecords[mCurrentPlayer].mDown != 0) {
            PlaneVector dragDelta = ComputePairDifference((&mTouchPos), &mPrevTouchPos.mX);
            PlaneVector *draggedPos = &mPieces[mDraggedPieceIndex].mPos;
            draggedPos->mX += dragDelta.mX;
            draggedPos->mY += dragDelta.mY;
        } else {
            if (mPieces[draggedIndex].mIsReleased == 0) {
                mPieces[draggedIndex].mIsReleased = 1;
                if (mPieces[mDraggedPieceIndex].mIsTaken == 0) {
                    isNewlyTaken = TRUE;
                    mPieces[mDraggedPieceIndex].mIsTaken = 1;
                    mPartDropper.StartDropPart();
                }
            }
            mPieces[mDraggedPieceIndex].mIsDragged = 0;
            mDraggedPieceIndex = -1;
        }
        if (isNewlyTaken) {
            mPiecesRemaining -= 1;
            mPiecesTakenCount += 1;
            if (mPiecesRemaining > 0) {
                if (mPiecesTakenCount == 1) {
                    if (mCurrentPlayer == gOwnParticipantIndex) {
                        mIsNextPlayerBoxOn = 1;
                    }
                } else if (mPiecesTakenCount >= 3) {
                    mIsNextPlayerBoxOn = 0;
                    mNextPlayerTimer = FRAMES_PER_SECOND / 2;
                }
            } else {
                SetLowMusicTargetBigStepFlagOn();
                mIsNextPlayerBoxOn = 0;
            }
            if (mIsTakeCountOdd == 1) {
                mIsTakeCountOdd = 0;
                if (mPiecesRemaining >= 1) {
                    ReplaceShownKind(19);
                    mCenterImageIndex = 3;
                    if (mPieceSequenceIndex >= 0) {
                        mSecondPieceSequence.TryStartFirstImage();
                        mSecondPieceSequence.mIsRunning = 1;
                    }
                    mPieceSequenceIndex = 1;
                    StartSound2(NCS_SE_MGH_HANA_REL_KIRAI);
                }
            } else {
                mIsTakeCountOdd = 1;
                if (mPiecesRemaining >= 1) {
                    ReplaceShownKind(16);
                    mCenterImageIndex = 1;
                    StartSound2(NCS_SE_MGH_HANA_REL_SUKI);
                    mFirstPieceSequence.TryStartFirstImage();
                    mFirstPieceSequence.mIsRunning = 1;
                    mPieceSequenceIndex = 0;
                }
            }
            mCenterImageTimer = FRAMES_PER_SECOND;
        }
    }
    if (mPiecesRemaining <= 0 && mAreAllPiecesGone == 1) {
        if (mResultTimer > 0) {
            mResultTimer -= 1;
            if (mResultTimer <= 0) {
                mHandlerFunc = HandlerFor(HANDLER_START_RESULT_TIMER_AND_ADJUST_COUNTERS);
            }
        } else {
            RemoveButtonsOfKind(47);
            mShownKind = -1;
            if (mIsTakeCountOdd == 1) {
                mCenterImageIndex = 0;
                ReplaceShownKind(18);
                StartSound2(NCS_SE_MGH_HANA_SUKI);
                mResultKind = 2;
            } else {
                mCenterImageIndex = 4;
                ReplaceShownKind(17);
                StartSound2(NCS_SE_MGH_HANA_KIRAI2);
                mResultKind = 3;
            }
            mResultTimer = FRAMES_PER_SECOND;
        }
    }
    AdvanceFallingPieces();
}

KindTableRecord gMultiRingPieceSceneRecord = {
    {CreateMultiRingPieceScene, 0x16c, 0x16c}, 2, 0xf, gMultiRingPieceSceneArchiveSlots};

void MultiRingPieceScene::StartResultTimerAndAdjustCounters() {
    mResultTimer = 2 * FRAMES_PER_SECOND;
    mIsCurrentPlayerStarted = 0;
    mIsResultShown = 1;
    mHandlerFunc = &MultiRingPieceScene::AdvanceTimerThenNextRoundOrEnd;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mIsTakeCountOdd == 1) {
                if (mCurrentPlayer != i) {
                    mUnk_2434[i] = 0;
                } else {
                    mUnk_2434[i] = 1;
                    AddToCounterIfLive(i, 1);
                }
            } else {
                if (mCurrentPlayer != i) {
                    mUnk_2434[i] = 1;
                } else {
                    mUnk_2434[i] = 0;
                    AddToCounterIfLive(i, -1);
                }
            }
        }
    }
}

void MultiRingPieceScene::AdvanceTimerThenNextRoundOrEnd() {
    u32 randomValue;
    if (mResultTimer > 0) {
        mResultTimer -= 1;
        if (mResultTimer == 0) {
            if (DoesAnotherRoundRemain()) {
                u8 playerCount = gPresentParticipantCount;
                randomValue = AdvanceRandomAndSetCaller() >> 16;
                mFirstPlayer = (randomValue & 0x7fff) * playerCount >> 15;
                StartLiveSceneState(4);
                return;
            }
            mIsRoundShown = 0;
            mHandlerFunc = &MultiRingPieceScene::StartRankMessage;
        }
    }
    AdvanceFallingPieces();
}

void MultiRingPieceScene::StartRankMessage() {
    mIsResultShown = 0;
    mEntriesAndCounters.StartOffsetMove(163840);
    ReplaceShownKind(-1);
    gFirstKindX = 128;
    gFirstKindY = 128;
    gSecondKindX = 128;
    gSecondKindY = 128;
    if (mEntriesAndCounters.DoCounterValuesMatch() == 1) {
        StartLiveSceneState(12);
    } else {
        StartLiveSceneState(ComputeCounterRankIfLive(GetOwnParticipantIndex()) + 13);
        if (ComputeCounterRankIfLive(GetOwnParticipantIndex()) == 0) {
            mPartDropper.StartLikeFileAnm();
            mCenterImageIndex = 0;
        } else {
            mPartDropper.StartHateFileAnm();
            mCenterImageIndex = 4;
        }
    }
    mHandlerFunc = &MultiRingPieceScene::NopHandler;
}

void MultiRingPieceScene::NopHandler() {}

BOOL MultiRingPieceScene::DoesAnotherRoundRemain() {
    u32 roundLimit = 3;
    switch (gSelectedLevel) {
        case 1:
            roundLimit = 5;
            break;
        case 2:
            roundLimit = 7;
            break;
    }
    return mCycleCount < roundLimit;
}

RingPiece::~RingPiece() {}
