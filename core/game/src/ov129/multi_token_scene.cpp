#include "ov129/multi_ribbon.h"
#include "main/course_table.h"
#include "ov129/multi_token_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/pen_markers.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "autoload_3/transition_view_and_toon_state.h"
#include "main/connection_callback_queue.h"
#include "main/minigames_text_screen.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov129/live_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "timing.h"
#include "ov127/correct_figure_frame_entries.h"
#include "ov127/lane_edge_entries.h"
#include "ov127/token_entries.h"

static inline void SetPlaneVector(PlaneVector *planeVector, s32 x, s32 y) {
    planeVector->mX = x;
    planeVector->mY = y;
}

static inline s32 AbsoluteValue(s32 value) {
    return value < 0 ? -value : value;
}

static inline s32 IsLineNotTouchingInk(MultiTokenScene *multiTokenScene, PlaneVector *firstPoint,
                                              PlaneVector *secondPoint) {
    PlaneVector firstCopy;
    firstCopy.mX = firstPoint->mX;
    firstCopy.mY = firstPoint->mY;
    PlaneVector secondCopy;
    secondCopy.mX = secondPoint->mX;
    secondCopy.mY = secondPoint->mY;
    return multiTokenScene->DoesLineTouchInk(&firstCopy, &secondCopy) == 0;
}

template <class T> static inline BOOL IsLineTouchingInk(T *scene, PlaneVector *firstPoint, PlaneVector *secondPoint) {
    PlaneVector firstPointCopy;
    firstPointCopy.mX = firstPoint->mX;
    firstPointCopy.mY = firstPoint->mY;
    PlaneVector secondPointCopy;
    secondPointCopy.mX = secondPoint->mX;
    secondPointCopy.mY = secondPoint->mY;
    return scene->DoesLineTouchInk(&firstPointCopy, &secondPointCopy) == 1;
}

static inline BOOL IsTouchDownAndChanged(s32 touchIndex) {
    if (gTouchRecords[touchIndex].mDown != 0) {
        if (gTouchRecords[touchIndex].mDownChanged != 0) {
            return TRUE;
        }
    }
    return FALSE;
}

const MultiWrongFigureFrameOrder gMultiWrongFigureFrameOrder = {0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0};
s32 gMultiTokenSceneArchiveSlots[2] = {0x22, 0x2f};
s32 gMultiTokenSceneArchiveSlotList[2] = {0x22, 0x2f};
KindTableRecord gKindRecord363 = {{CreateMultiTokenScene, 0x16b, 0x16b}, 1, 0xa, gMultiTokenSceneArchiveSlotList};
KindTableRecord gKindRecord362 = {{CreateMultiTokenSceneKind362, 0x16a, 0x16a}, 1, 0xa, gMultiTokenSceneArchiveSlots};

Process *CreateMultiTokenSceneKind362() {
    return new MultiTokenScene();
}

Process *CreateMultiTokenScene() {
    return new MultiTokenScene();
}

void MultiTokenScene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        FreeToCurrentHeap(mStrokeMap);
        FreeToCurrentHeap(mInkMap);
    }
    LiveScene::ProcessDeleteResult(deleteResult);
}

s32 MultiTokenScene::TryInitOnCreate() {
    mStrokeMap = (u8 *) AllocFromCurrentHeap(0x15000);
    mInkMap = (u8 *) AllocFromCurrentHeap(0x15000);
    mBottomY = 152;
    mTopY = -184;
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        if (i % 2 == 0) {
            mIsMirroredByPlayer[i] = 0;
        } else {
            mIsMirroredByPlayer[i] = 1;
        }
    }
    mCurrentPlayer = 0;
    mLineColor = 2;
    SetIrqsPerFrame(1);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x2c18;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG0OFS = 0;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    MIi_CpuClear16(0, G2_GetBG0CharPtr(), 0x6000);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x2c18;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    MIi_CpuClear16(0, G2S_GetBG0CharPtr(), 0x6000);
    ResetDrawingBg(1, 0, 2);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0xe08;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCG_BIN, G2_GetBG3CharPtr());
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCL_BIN);
    FlushCacheRangeOrAll(loadedFile, 0x1a0);
    GX_LoadBGPltt(loadedFile, 0x60, 0x1a0);
    FreeBlockIfNotNull(loadedFile);
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_UP_NSC_BIN, G2_GetBG3ScrPtr());
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0xe08;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCG_BIN, G2S_GetBG3CharPtr());
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCL_BIN);
    GXS_LoadBGPltt(loadedFile, 0x60, 0x1a0);
    FreeBlockIfNotNull(loadedFile);
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_DOWN_NSC_BIN, G2S_GetBG3ScrPtr());
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    gMainDispcntFlags = gMainDispcntFlags | 9;
    gSubDispcntFlags = gSubDispcntFlags | 9;
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_AMIDA_NCG_BIN, OBJ_VRAM_PTR);
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_AMIDA_NCG_BIN, SUB_OBJ_VRAM_PTR);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_VS_AMIDA_D_2D_MGVS_AMIDA_NCL_BIN);
    GX_LoadOBJPltt(loadedFile, 0, 0x100);
    GXS_LoadOBJPltt(loadedFile, 0, 0x100);
    FreeBlockIfNotNull(loadedFile);
    mUnk_358 = mRoundIndex * 5;
    mPenMarkers.ResetMarkers();
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        if (i % 2 == gOwnParticipantIndex % 2) {
            mPenMarkers.SetFollowPen(i);
        } else {
            mPenMarkers.SetFollowPenMirrored(i);
        }
    }
    SetupLayout();
    return 1;
}

void MultiTokenScene::ResetForStartCode(s32 startCode) {
    mUnk_358 = 0;
    mRoundIndex = 0;
    if ((u32) mRoundIndex > 9998) {
        mRoundIndex = 9998;
    }
    mPenMarkers.ClearPositionsAndFlagsWrapper();
    SetupLayout();
}

s32 MultiTokenScene::AdvanceOnExecute() {
    switch (mState) {
        case TOKEN_SCENE_STATE_SETUP_THEN_MOVE_TOKENS:
            SetupLayout();
            mState = TOKEN_SCENE_STATE_MOVE_AND_DRAW_BRIDGES;
        case TOKEN_SCENE_STATE_MOVE_AND_DRAW_BRIDGES: {
            RefreshSpeedUpFromTouch();
            AdvanceBridgeDrawing();
            if (mFailed == 1) {
                mEndTimer = FRAMES_PER_SECOND;
                mState = TOKEN_SCENE_STATE_END_TIMER;
            }
            for (s32 i = 0; i < mTokenCount; i++) {
                if (mIsTokenSpeedUp[i] == 1) {
                    mTokenSpeedRemainders[i] = mTokenSpeedRemainders[i] + 200;
                } else {
                    mTokenSpeedRemainders[i] = mTokenSpeedRemainders[i] + mTokenSpeedPerCall[i];
                }
                s32 stepCount = mTokenSpeedRemainders[i] / 32;
                mTokenSpeedRemainders[i] = mTokenSpeedRemainders[i] & 31;
                for (s32 j = 0; j < stepCount; j++) {
                    if (mState != TOKEN_SCENE_STATE_MOVE_AND_DRAW_BRIDGES) {
                        break;
                    }
                    AdvanceToken(i);
                }
            }
            if (mStartTimer > 0) {
                mStartTimer = mStartTimer - 1;
            }
            break;
        }
        case TOKEN_SCENE_STATE_END_TIMER:
            for (s32 i = 0; i < 4; i++) {
                mIsTokenSpeedUp[i] = 0;
            }
            if (mEndTimer > 0) {
                mEndTimer = mEndTimer - 1;
            }
            if (mEndTimer == 0) {
                if (mIsFailureAtViewTop == 1) {
                    StartLiveSceneState(9);
                } else {
                    StartLiveSceneState(11);
                }
                mState = TOKEN_SCENE_STATE_COUNT_DOWN_AFTER_END;
            }
            break;
        case TOKEN_SCENE_STATE_COUNT_DOWN_AFTER_END:
            if (mUnk_32c > 0) {
                mUnk_32c = mUnk_32c - 1;
            }
            break;
    }
    mPenMarkers.AdvanceFollowPensWrapper();
    return 1;
}

s32 MultiTokenScene::DrawObject() {
    mPenMarkers.DrawMarkers();
    gMainDispcntFlags = gMainDispcntFlags | 1;
    gSubDispcntFlags = gSubDispcntFlags | 1;
    DrawLanesAndTokens();
    return 1;
}

void MultiTokenScene::DrawLanesAndTokens() {
    mCorrectFigureShownFrames = mCorrectFigureShownFrames + 1;
    if (mCorrectFigureShownFrames >= 6) {
        mCorrectFigureShownFrames = 0;
        mCorrectFigureFrameIndex = mCorrectFigureFrameIndex + 1;
        if (mCorrectFigureFrameIndex >= 14) {
            mCorrectFigureFrameIndex = 0;
        }
    }
    for (s32 i = 0; i < 2; i++) {
        for (s32 j = 0; j < 4; j++) {
            if (mCorrectLanesByEnd[j][i] == 0) {
                if (mLaneMissed[j][i] == 0) {
                    mWrongFigureShownFrames[j][i] = mWrongFigureShownFrames[j][i] + 1;
                    if (mWrongFigureFrameIndex[j][i] >= 12) {
                        if (mWrongFigureShownFrames[j][i] >= 6) {
                            mWrongFigureShownFrames[j][i] = 0;
                            mWrongFigureFrameIndex[j][i] = 0;
                        }
                    } else if (mWrongFigureShownFrames[j][i] >= 4) {
                        mWrongFigureShownFrames[j][i] = 0;
                        mWrongFigureFrameIndex[j][i] = mWrongFigureFrameIndex[j][i] + 1;
                    }
                } else {
                    mWrongFigureShownFrames[j][i] = mWrongFigureShownFrames[j][i] + 1;
                    if (mWrongFigureFrameIndex[j][i] >= 12) {
                        if (mWrongFigureShownFrames[j][i] >= 5) {
                            mWrongFigureShownFrames[j][i] = 0;
                            mWrongFigureFrameIndex[j][i] = 0;
                        }
                    } else if (mWrongFigureShownFrames[j][i] >= 2) {
                        mWrongFigureShownFrames[j][i] = 0;
                        mWrongFigureFrameIndex[j][i] = mWrongFigureFrameIndex[j][i] + 1;
                    }
                }
            }
        }
    }
    MultiWrongFigureFrameOrder frameOrderCopy;
    MultiWrongFigureFrameOrder frameOrder = gMultiWrongFigureFrameOrder;
    for (s32 i = 0; i < 2; i++) {
        for (s32 j = 0; j < 4; j++) {
            if (mCorrectLanesByEnd[j][i] != 0) {
                s32 isLocalMirrored = mIsMirroredByPlayer[gOwnParticipantIndex];
                s32 figureColumn;
                if (isLocalMirrored == 1) {
                    figureColumn = 255 - (mFigurePositions[j][i].mX >> 12);
                } else {
                    figureColumn = mFigurePositions[j][i].mX >> 12;
                }
                s32 figureRow;
                if ((isLocalMirrored == 1 && i == 0) || (isLocalMirrored == 0 && i == 1)) {
                    figureRow = (mFigurePositions[j][1].mY >> 12) + 4;
                } else {
                    figureRow = (mFigurePositions[j][0].mY >> 12) - 4;
                }
                DrawEntriesOnBoth(gCorrectFigureFrameEntries[mCorrectFigureFrameIndex], figureColumn, figureRow, -1, 0);
            } else {
                frameOrderCopy = frameOrder;
                s32 isLocalMirroredForWrong = mIsMirroredByPlayer[gOwnParticipantIndex];
                s32 wrongFigureColumn;
                if (isLocalMirroredForWrong == 1) {
                    wrongFigureColumn = 255 - (mFigurePositions[j][i].mX >> 12);
                } else {
                    wrongFigureColumn = mFigurePositions[j][i].mX >> 12;
                }
                if ((isLocalMirroredForWrong == 1 && i == 0) || (isLocalMirroredForWrong == 0 && i == 1)) {
                    DrawEntriesOnBoth(
                        gUpperWrongFigureImages[frameOrderCopy.mImageIndices[mWrongFigureFrameIndex[j][i]]],
                        wrongFigureColumn, -200, -1, 0);
                } else {
                    DrawEntriesOnBoth(
                        gLowerWrongFigureImages[frameOrderCopy.mImageIndices[mWrongFigureFrameIndex[j][i]]],
                        wrongFigureColumn, 184, -1, 0);
                }
            }
        }
    }
    for (s32 i = 0; i < mTokenCount; i++) {
        s32 tokenDrawColumn;
        s32 tokenDrawRow;
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            tokenDrawColumn = 255 - mTokens[i].mX;
            tokenDrawRow = -32 - mTokens[i].mY;
        } else {
            tokenDrawColumn = mTokens[i].mX;
            tokenDrawRow = mTokens[i].mY;
        }
        DrawEntriesOnBoth(gTokenEntriesPointer, tokenDrawColumn, tokenDrawRow, -1, 0);
    }
    DrawEntriesOnBoth(gLaneEdgeEntriesPtr, 8, 96, -1, 0);
    DrawEntriesOnBoth(gLaneEdgeEntriesPtr, 248, 96, -1, 0);
}

void MultiTokenScene::SetupLayout() {
    mCurrentPlayer = 0;
    mFailed = 0;
    if (mUnk_358 > 9999) {
        mUnk_358 = 9999;
    }
    mUnk_330 = 0;
    s32 level = gSelectedLevel;
    if (level == 0) {
        mTokenCount = 1;
    } else if (level == 1) {
        mTokenCount = 1;
    } else {
        mTokenCount = 2;
    }
    for (s32 i = 0; i < 4; i++) {
        if (level == 0) {
            mTokenSpeedPerCall[i] = 27;
        } else if (level == 1) {
            mTokenSpeedPerCall[i] = 32;
        } else {
            mTokenSpeedPerCall[i] = 42;
        }
    }
    MIi_CpuClear16(0, G2_GetBG0CharPtr(), 0x6000);
    MIi_CpuClear16(0, G2S_GetBG0CharPtr(), 0x6000);
    for (s32 i = 0; i < gPresentParticipantCount; i++) {
        mBridgeFirstPoints[i].mX = -1;
        mBridgeFirstPoints[i].mY = -1;
        mBridgeSecondPoints[i].mX = -1;
        mBridgeSecondPoints[i].mY = -1;
        mLastTouchPoints[i].mX = -1;
        mLastTouchPoints[i].mY = -1;
        mStrokeStarts[i].mX = -1;
        mStrokeStarts[i].mY = -1;
        mHasBridgeFirstByPlayer[i] = 0;
        mHasBridgeSecondByPlayer[i] = 0;
        mIsTouchStillByPlayer[i] = 0;
    }
    mIsProbingLine = 0;
    mProbeTouchedInk = 0;
    mPlayingSoundId = 0;
    for (s32 i = 0; i < 4; i++) {
        mTokenLanes[i] = i;
    }
    ShuffleLanesAndResetTokens();
    SetupCorrectLanes(mTokenCount);
    SetScreenGap(32);
    mIsDrawingLayout = 1;
    mInkId = 1;
    for (s32 i = 0; i < 256; i++) {
        for (s32 j = 0; j < 336; j++) {
            (mStrokeMap + i * 336)[j] = 0;
            (mInkMap + i * 336)[j] = 0;
        }
    }
    DrawLine(32, mTopY, 32, mBottomY, mLineColor, 1);
    DrawLine(96, mTopY, 96, mBottomY, mLineColor, 1);
    DrawLine(160, mTopY, 160, mBottomY, mLineColor, 1);
    DrawLine(224, mTopY, 224, mBottomY, mLineColor, 1);
    mInkId = 3;
    DrawLine(96, 45, 160, 45, mLineColor, 1);
    if (level == 2) {
        DrawLine(32, 90, 96, 90, mLineColor, 1);
        DrawLine(160, 90, 224, 90, mLineColor, 1);
    }
    mInkId = mInkId + 1;
    DrawLine(96, -77, 160, -77, mLineColor, 1);
    if (level == 2) {
        DrawLine(32, -122, 96, -122, mLineColor, 1);
        DrawLine(160, -122, 224, -122, mLineColor, 1);
    }
    mIsDrawingLayout = 0;
    mInkId = mInkId + 1;
    for (s32 i = 0; i < 256; i++) {
        for (s32 j = 0; j < 336; j++) {
            (mStrokeMap + i * 336)[j] = 0;
        }
    }
    SaveSubBg0Chars();
    SaveMainBg0Chars();
    mUnk_2c4 = 1;
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    mStartTimer = FRAMES_PER_SECOND;
    mState = TOKEN_SCENE_STATE_MOVE_AND_DRAW_BRIDGES;
    for (s32 i = 0; i < 2; i++) {
        for (s32 j = 0; j < 4; j++) {
            mWrongFigureShownFrames[j][i] = 0;
            mWrongFigureFrameIndex[j][i] = 0;
            mLaneMissed[j][i] = 0;
        }
    }
    mCorrectFigureShownFrames = 0;
    mCorrectFigureFrameIndex = 0;
    mUnk_318 = 0;
    mUnk_32c = 0;
    for (s32 i = 0; i < 4; i++) {
        mSpeedUpHoldFramesByPlayer[i] = 0;
        mIsTouchInSpeedZoneByPlayer[i] = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        mIsTokenSpeedUp[i] = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        s32 laneFixedX = (i * 64 + 32) << 12;
        mFigurePositions[i][0].mX = laneFixedX;
        mFigurePositions[i][0].mY = 0xb0000;
        mFigurePositions[i][1].mX = laneFixedX;
        mFigurePositions[i][1].mY = -0xd0000;
    }
    mPenMarkers.ShowMarkers(-1);
}

void MultiTokenScene::ShuffleLanesAndResetTokens() {
    if (mTokenCount == 1) {
        s32 swapIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
        s32 swapValue = mTokenLanes[0];
        mTokenLanes[0] = mTokenLanes[swapIndex];
        mTokenLanes[swapIndex] = swapValue;
    } else {
        s32 laneIndex;
        for (laneIndex = 0; laneIndex < 4; laneIndex++) {
            mTokenLanes[laneIndex] = laneIndex;
        }
        for (laneIndex = 0; laneIndex < 4; laneIndex++) {
            s32 shuffleIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
            s32 shuffleValue = mTokenLanes[laneIndex];
            mTokenLanes[laneIndex] = mTokenLanes[shuffleIndex];
            mTokenLanes[shuffleIndex] = shuffleValue;
        }
    }
    for (s32 i = 0; i < 4; i++) {
        mTokenStartTimers[i] = 0;
        mTokens[i].mX = mTokenLanes[i] * 64 + 32;
        if (i % 2 == 0) {
            mTokens[i].mY = -212;
            mIsTokenMovingUp[i] = 0;
        } else {
            mTokens[i].mY = 180;
            mIsTokenMovingUp[i] = 1;
        }
        mTokenDirections[i] = -1;
        mTokenInkIds[i] = 0;
    }
    mUnk_350 = 0;
}

void MultiTokenScene::SaveBg0CharsOfCurrentPlayer() {
    if (mIsMirroredByPlayer[mCurrentPlayer] == 1) {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            SaveSubBg0Chars();
        } else {
            SaveMainBg0Chars();
        }
    } else {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            SaveMainBg0Chars();
        } else {
            SaveSubBg0Chars();
        }
    }
}

void MultiTokenScene::SaveSubBg0Chars() {
    u8 *savedChars = SUB_BG0_CHAR_U8() + 0x6000;
    MIi_CpuCopy16(G2S_GetBG0CharPtr(), savedChars, 0x6000);
}

void MultiTokenScene::SaveMainBg0Chars() {
    u8 *savedChars = BG0_CHAR_U8() + 0xc000;
    MIi_CpuCopy16(G2_GetBG0CharPtr(), savedChars, 0x6000);
}

void MultiTokenScene::RestoreBg0CharsOfCurrentPlayer() {
    if (mIsMirroredByPlayer[mCurrentPlayer] == 1) {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            RestoreSubBg0Chars();
        } else {
            RestoreMainBg0Chars();
        }
    } else {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            RestoreMainBg0Chars();
        } else {
            RestoreSubBg0Chars();
        }
    }
}

void MultiTokenScene::RestoreSubBg0Chars() {
    u8 *bg0Chars = SUB_BG0_CHAR_U8();
    MIi_CpuCopy16(SUB_BG0_CHAR_U8() + 0x6000, bg0Chars, 0x6000);
}

void MultiTokenScene::RestoreMainBg0Chars() {
    u8 *bg0Chars = BG0_CHAR_U8();
    MIi_CpuCopy16(BG0_CHAR_U8() + 0xc000, bg0Chars, 0x6000);
}

void MultiTokenScene::AdvanceToken(s32 tokenIndex) {
    if (mTokenStartTimers[tokenIndex] > 0) {
        mTokenStartTimers[tokenIndex]--;
    }
    if (mTokenStartTimers[tokenIndex] > 0) {
        return;
    }
    if (mIsTokenMovingUp[tokenIndex] == 0 && mTokens[tokenIndex].mY > mBottomY) {
        BOOL isCorrectLaneAtBottom = FALSE;
        if (mTokens[tokenIndex].mX % 64 == 32) {
            if (mCorrectLanesByEnd[mTokens[tokenIndex].mX / 64][0] == 1) {
                isCorrectLaneAtBottom = TRUE;
            } else {
                mLaneMissed[mTokens[tokenIndex].mX / 64][0] = 1;
            }
        }
        if (isCorrectLaneAtBottom == TRUE) {
            StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_OK, mTokens[tokenIndex].mX << 12);
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MVJOY6, mTokens[tokenIndex].mX << 12);
            mIsTokenMovingUp[tokenIndex] = 1;
            for (s32 i = 0; i < 4; i++) {
                mTokenSpeedPerCall[i] += 3;
                if (mTokenSpeedPerCall[i] > 200) {
                    mTokenSpeedPerCall[i] = 200;
                }
            }
            ShuffleCorrectLanesOfEnd(0, ComputeLaneFromX(mTokens[tokenIndex].mX));
            return;
        }
        SetLowMusicTargetBigStepFlagOn();
        StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_NG, mTokens[tokenIndex].mX << 12);
        mEndTimer = FRAMES_PER_SECOND;
        mState = TOKEN_SCENE_STATE_END_TIMER;
        mFailed = 1;
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            mIsFailureAtViewTop = 1;
        } else {
            mIsFailureAtViewTop = 0;
        }
        return;
    }
    if (mIsTokenMovingUp[tokenIndex] == 1 && mTokens[tokenIndex].mY < mTopY) {
        BOOL isCorrectLaneAtTop = FALSE;
        if (mTokens[tokenIndex].mX % 64 == 32) {
            if (mCorrectLanesByEnd[mTokens[tokenIndex].mX / 64][1] == 1) {
                isCorrectLaneAtTop = TRUE;
            } else {
                mLaneMissed[mTokens[tokenIndex].mX / 64][1] = 1;
            }
        }
        if (isCorrectLaneAtTop == TRUE) {
            StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_OK, mTokens[tokenIndex].mX << 12);
            StartSoundWithPanFromFixedX(NCS_SE_MGS_MVJOY6, mTokens[tokenIndex].mX << 12);
            mIsTokenMovingUp[tokenIndex] = 0;
            for (s32 i = 0; i < 4; i++) {
                mTokenSpeedPerCall[i] += 3;
                if (mTokenSpeedPerCall[i] > 200) {
                    mTokenSpeedPerCall[i] = 200;
                }
            }
            ShuffleCorrectLanesOfEnd(1, ComputeLaneFromX(mTokens[tokenIndex].mX));
            return;
        }
        SetLowMusicTargetBigStepFlagOn();
        StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_NG, mTokens[tokenIndex].mX << 12);
        mEndTimer = FRAMES_PER_SECOND;
        mState = TOKEN_SCENE_STATE_END_TIMER;
        mFailed = 1;
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            mIsFailureAtViewTop = 0;
        } else {
            mIsFailureAtViewTop = 1;
        }
        return;
    }
    s32 tokenRow = mTokens[tokenIndex].mY;
    if (tokenRow < -184 || tokenRow >= 152) {
        if (mIsTokenMovingUp[tokenIndex] == 1) {
            mTokens[tokenIndex].mY--;
        } else {
            mTokens[tokenIndex].mY++;
        }
        return;
    }
    if (mTokenInkIds[tokenIndex] <= 1) {
        if (mIsTokenMovingUp[tokenIndex] == 1) {
            mTokens[tokenIndex].mY = tokenRow - 1;
        } else {
            mTokens[tokenIndex].mY = tokenRow + 1;
        }
        if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X)) {
            return;
        }
        TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X);
        return;
    }
    s32 scaledRow = 500 * (mTokens[tokenIndex].mY + 212) / (mBottomY + 212);
    switch (mTokenDirections[tokenIndex]) {
        case TOKEN_DIRECTION_MINUS_X_MINUS_Y:
            if (mTokens[tokenIndex].mX == 33 || mTokens[tokenIndex].mX == 97 || mTokens[tokenIndex].mX == 161 ||
                mTokens[tokenIndex].mX == 225) {
                mTokens[tokenIndex].mX--;
                if (mIsTokenMovingUp[tokenIndex] == 1) {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_Y;
                } else {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
                }
                mTokenInkIds[tokenIndex] = 1;
                StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, scaledRow,
                                         ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_PLUS_Y)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_MINUS_Y)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_X_PLUS_Y;
            }
            return;
        case TOKEN_DIRECTION_MINUS_Y:
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
            }
            return;
        case TOKEN_DIRECTION_PLUS_X_MINUS_Y:
            if (mTokens[tokenIndex].mX == 31 || mTokens[tokenIndex].mX == 95 || mTokens[tokenIndex].mX == 159 ||
                mTokens[tokenIndex].mX == 223) {
                mTokens[tokenIndex].mX++;
                if (mIsTokenMovingUp[tokenIndex] == 1) {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_Y;
                } else {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
                }
                mTokenInkIds[tokenIndex] = 1;
                StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, scaledRow,
                                         ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_MINUS_Y)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_PLUS_Y)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_X_PLUS_Y;
            }
            return;
        case TOKEN_DIRECTION_MINUS_X:
            if (mTokens[tokenIndex].mX == 33 || mTokens[tokenIndex].mX == 97 || mTokens[tokenIndex].mX == 161 ||
                mTokens[tokenIndex].mX == 225) {
                mTokens[tokenIndex].mX--;
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
                mTokenInkIds[tokenIndex] = 1;
                StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, scaledRow,
                                         ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_Y)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_Y)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_X;
            }
            return;
        case TOKEN_DIRECTION_PLUS_X:
            if (mTokens[tokenIndex].mX == 31 || mTokens[tokenIndex].mX == 95 || mTokens[tokenIndex].mX == 159 ||
                mTokens[tokenIndex].mX == 223) {
                mTokens[tokenIndex].mX++;
                if (mIsTokenMovingUp[tokenIndex] == 1) {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_Y;
                } else {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
                }
                mTokenInkIds[tokenIndex] = 1;
                StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, scaledRow,
                                         ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_MINUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_Y)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_Y)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_X;
            }
            return;
        case TOKEN_DIRECTION_MINUS_X_PLUS_Y:
            if (mTokens[tokenIndex].mX == 33 || mTokens[tokenIndex].mX == 97 || mTokens[tokenIndex].mX == 161 ||
                mTokens[tokenIndex].mX == 225) {
                mTokens[tokenIndex].mX--;
                if (mIsTokenMovingUp[tokenIndex] == 1) {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_Y;
                } else {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
                }
                mTokenInkIds[tokenIndex] = 1;
                StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, scaledRow,
                                         ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_MINUS_Y)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_PLUS_Y)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_X_MINUS_Y;
            }
            return;
        case TOKEN_DIRECTION_PLUS_Y:
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_Y;
            }
            return;
        case TOKEN_DIRECTION_PLUS_X_PLUS_Y:
            if (mTokens[tokenIndex].mX == 31 || mTokens[tokenIndex].mX == 95 || mTokens[tokenIndex].mX == 159 ||
                mTokens[tokenIndex].mX == 223) {
                mTokens[tokenIndex].mX++;
                if (mIsTokenMovingUp[tokenIndex] == 1) {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_Y;
                } else {
                    mTokenDirections[tokenIndex] = TOKEN_DIRECTION_PLUS_Y;
                }
                mTokenInkIds[tokenIndex] = 1;
                StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, scaledRow,
                                         ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_Y)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X)) {
                return;
            }
            if (TryStepToken(tokenIndex, TOKEN_DIRECTION_MINUS_X_PLUS_Y)) {
                return;
            }
            if (!TryStepToken(tokenIndex, TOKEN_DIRECTION_PLUS_X_MINUS_Y)) {
                mTokenDirections[tokenIndex] = TOKEN_DIRECTION_MINUS_X_MINUS_Y;
            }
            return;
    }
}

BOOL MultiTokenScene::TryStepToken(s32 tokenIndex, s32 direction) {
    s32 column = mTokens[tokenIndex].mX;
    s32 mapRow = mTokens[tokenIndex].mY + 184;
    switch (direction) {
        case TOKEN_DIRECTION_MINUS_X_MINUS_Y:
            column--;
            mapRow--;
            break;
        case TOKEN_DIRECTION_MINUS_Y:
            mapRow--;
            break;
        case TOKEN_DIRECTION_PLUS_X_MINUS_Y:
            column++;
            mapRow--;
            break;
        case TOKEN_DIRECTION_MINUS_X:
            column--;
            break;
        case TOKEN_DIRECTION_PLUS_X:
            column++;
            break;
        case TOKEN_DIRECTION_MINUS_X_PLUS_Y:
            column--;
            mapRow++;
            break;
        case TOKEN_DIRECTION_PLUS_Y:
            mapRow++;
            break;
        case TOKEN_DIRECTION_PLUS_X_PLUS_Y:
            column++;
            mapRow++;
            break;
        default:
            return FALSE;
    }
    if (mTokenInkIds[tokenIndex] >= 2) {
        if ((mInkMap + column * 336)[mapRow] != mTokenInkIds[tokenIndex]) {
            return FALSE;
        }
        mTokenDirections[tokenIndex] = direction;
        mTokens[tokenIndex].mX = column;
        mTokens[tokenIndex].mY = mapRow - 184;
        return TRUE;
    }
    if ((mInkMap + column * 336)[mapRow] >= 2) {
        mTokenDirections[tokenIndex] = direction;
        mTokenInkIds[tokenIndex] = (mInkMap + column * 336)[mapRow];
        mTokens[tokenIndex].mX = column;
        mTokens[tokenIndex].mY = mapRow - 184;
        s32 scaledRow = 500 * (mTokens[tokenIndex].mY + 212) / (mBottomY + 212);
        StartSoundAndSetupTracks(NCS_SE_MGS_TURN1, 6, 0, scaledRow,
                                 ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
        return TRUE;
    }
    return FALSE;
}

BOOL MultiTokenScene::DoesLineTouchInk(PlaneVector *firstPoint, PlaneVector *secondPoint) {
    mProbeTouchedInk = 0;
    mIsProbingLine = 1;
    SetPlaneVector(&mLastProbePoint, firstPoint->mX, firstPoint->mY);
    DrawLine(firstPoint->mX, firstPoint->mY, secondPoint->mX, secondPoint->mY, mLineColor, 1);
    mIsProbingLine = 0;
    return mProbeTouchedInk;
}

void MultiTokenScene::AdvanceBridgeDrawing() {
    if (mInkId >= 255) {
        return;
    }
    s32 i;
    for (i = 0; i < gPresentParticipantCount; i++) {
        mCurrentPlayer = i;
        s32 previousColumn = mLastTouchPoints[i].mX;
        s32 previousRow = mLastTouchPoints[i].mY;
        if (gTouchRecords[i].mDown != 0) {
            s32 touchColumn;
            s32 touchRow;
            if (mIsMirroredByPlayer[i] != 1) {
                touchColumn = gTouchRecords[i].mX;
                touchRow = gTouchRecords[i].mY;
            } else {
                touchColumn = 255 - gTouchRecords[i].mX;
                touchRow = -32 - gTouchRecords[i].mY;
            }
            if (touchColumn >= 0 && touchColumn < 256 && touchRow > -184 && touchRow < 152 &&
                mIsTouchInSpeedZoneByPlayer[i] == 0) {
                mLastTouchPoints[i].mX = touchColumn;
                mLastTouchPoints[i].mY = touchRow;
                if (mStrokeStarts[i].mX == -1 || mStrokeStarts[i].mY == -1) {
                    mStrokeStarts[i].mX = touchColumn;
                    mStrokeStarts[i].mY = touchRow;
                    StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_DRAW, mStrokeStarts[i].mX << 12);
                }
                if (previousColumn == -1 && previousRow == -1) {
                    continue;
                }
                if (previousColumn == mLastTouchPoints[i].mX && previousRow == mLastTouchPoints[i].mY) {
                    mIsTouchStillByPlayer[i] = 1;
                    continue;
                }
                DrawLine(previousColumn, previousRow, mLastTouchPoints[i].mX, mLastTouchPoints[i].mY, mLineColor, 1);
                if (mIsTouchStillByPlayer[i] == 1) {
                    mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(
                        mPlayingSoundId, 1, 109, 4, 0, 0, ComputeSoundPanFromFixedX(mLastTouchPoints[i].mX << 12), 0);
                } else {
                    mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(
                        mPlayingSoundId, 1, 108, 4, 0, 0, ComputeSoundPanFromFixedX(mLastTouchPoints[i].mX << 12), 0);
                }
            }
            continue;
        }
        BOOL isReleased;
        if (gTouchRecords[i].mDown == 0 && gTouchRecords[i].mDownChanged != 0) {
            isReleased = TRUE;
        } else {
            isReleased = FALSE;
        }
        if (isReleased != 0) {
            if (mStrokeStarts[i].mX != -1 && mStrokeStarts[i].mY != -1 && previousColumn != -1 && previousRow != -1) {
                if (mHasBridgeFirstByPlayer[i] == 0) {
                    if (AbsoluteValue(previousColumn - mStrokeStarts[i].mX) >= 16 ||
                        AbsoluteValue(previousRow - mStrokeStarts[i].mY) >= 16) {
                        if (previousColumn >= 33 && previousColumn <= 63) {
                            if (mStrokeStarts[i].mX >= 65 && mStrokeStarts[i].mX <= 95) {
                                mBridgeFirstPoints[i].mX = 96;
                                mBridgeFirstPoints[i].mY = mStrokeStarts[i].mY;
                                mBridgeSecondPoints[i].mX = 32;
                                mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                            }
                        } else if (previousColumn >= 65 && previousColumn <= 95) {
                            if (mStrokeStarts[i].mX >= 33 && mStrokeStarts[i].mX <= 63) {
                                mBridgeFirstPoints[i].mX = 32;
                                mBridgeFirstPoints[i].mY = mStrokeStarts[i].mY;
                                mBridgeSecondPoints[i].mX = 96;
                                mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                            }
                        } else if (previousColumn >= 97 && previousColumn <= 127) {
                            if (mStrokeStarts[i].mX >= 129 && mStrokeStarts[i].mX <= 159) {
                                mBridgeFirstPoints[i].mX = 160;
                                mBridgeFirstPoints[i].mY = mStrokeStarts[i].mY;
                                mBridgeSecondPoints[i].mX = 96;
                                mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                            }
                        } else if (previousColumn >= 129 && previousColumn <= 159) {
                            if (mStrokeStarts[i].mX >= 97 && mStrokeStarts[i].mX <= 127) {
                                mBridgeFirstPoints[i].mX = 96;
                                mBridgeFirstPoints[i].mY = mStrokeStarts[i].mY;
                                mBridgeSecondPoints[i].mX = 160;
                                mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                            }
                        } else if (previousColumn >= 161 && previousColumn <= 191) {
                            if (mStrokeStarts[i].mX >= 193 && mStrokeStarts[i].mX <= 223) {
                                mBridgeFirstPoints[i].mX = 224;
                                mBridgeFirstPoints[i].mY = mStrokeStarts[i].mY;
                                mBridgeSecondPoints[i].mX = 160;
                                mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                            }
                        } else if (previousColumn >= 193 && previousColumn <= 223) {
                            if (mStrokeStarts[i].mX >= 161 && mStrokeStarts[i].mX <= 191) {
                                mBridgeFirstPoints[i].mX = 160;
                                mBridgeFirstPoints[i].mY = mStrokeStarts[i].mY;
                                mBridgeSecondPoints[i].mX = 224;
                                mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                            }
                        }
                        if (mBridgeFirstPoints[i].mX >= 0 && mBridgeSecondPoints[i].mX >= 0) {
                            if (IsLineNotTouchingInk(this, &mBridgeFirstPoints[i], &mBridgeSecondPoints[i]) !=
                                0) {
                                mHasBridgeFirstByPlayer[i] = 1;
                                mHasBridgeSecondByPlayer[i] = 1;
                            }
                        }
                    }
                } else if (mHasBridgeSecondByPlayer[i] == 0) {
                    s32 lastColumnDistance = AbsoluteValue(previousColumn - mBridgeFirstPoints[i].mX);
                    s32 startColumnDistance =
                        AbsoluteValue(mStrokeStarts[i].mX - mBridgeFirstPoints[i].mX);
                    if (lastColumnDistance >= startColumnDistance) {
                        if (AbsoluteValue(previousColumn - mBridgeFirstPoints[i].mX) >= 32) {
                            if (previousColumn < mBridgeFirstPoints[i].mX) {
                                mBridgeSecondPoints[i].mX = mBridgeFirstPoints[i].mX - 64;
                            } else {
                                mBridgeSecondPoints[i].mX = mBridgeFirstPoints[i].mX + 64;
                            }
                            mBridgeFirstPoints[i].mY = mBridgeSecondPoints[i].mY;
                            mBridgeSecondPoints[i].mY = mLastTouchPoints[i].mY;
                        }
                    } else {
                        if (AbsoluteValue(mStrokeStarts[i].mX - mBridgeFirstPoints[i].mX) >= 32) {
                            if (mStrokeStarts[i].mX < mBridgeFirstPoints[i].mX) {
                                mBridgeSecondPoints[i].mX = mBridgeFirstPoints[i].mX - 64;
                            } else {
                                mBridgeSecondPoints[i].mX = mBridgeFirstPoints[i].mX + 64;
                            }
                            mBridgeSecondPoints[i].mY = mStrokeStarts[i].mY;
                        }
                    }
                    if (mBridgeFirstPoints[i].mX >= 0 && mBridgeSecondPoints[i].mX >= 0) {
                        if (IsLineNotTouchingInk(this, &mBridgeFirstPoints[i], &mBridgeSecondPoints[i]) != 0) {
                            mHasBridgeSecondByPlayer[i] = 1;
                        }
                    }
                }
            }
        l_719c:
            if (mHasBridgeFirstByPlayer[i] == 0 || mHasBridgeSecondByPlayer[i] == 0) {
                if (mIsTouchInSpeedZoneByPlayer[i] == 0) {
                    StartSound(NCS_SE_SYS_BUZZER);
                }
                CancelStroke();
                mBridgeFirstPoints[i].mX = -1;
                mBridgeFirstPoints[i].mY = -1;
                mBridgeSecondPoints[i].mX = -1;
                mBridgeSecondPoints[i].mY = -1;
                return;
            }
            if (mBridgeSecondPoints[i].mX == mBridgeFirstPoints[i].mX) {
                RestoreBg0CharsOfCurrentPlayer();
                s32 j;
                for (j = 0; j < 256; j++) {
                    s32 k;
                    for (k = 0; k < 336; k++) {
                        (mStrokeMap + j * 336)[k] = 0;
                    }
                }
            } else {
                PlaneVector insetFirstPoint;
                PlaneVector insetSecondPoint;
                insetFirstPoint.mX = mBridgeFirstPoints[i].mX;
                insetFirstPoint.mY = mBridgeFirstPoints[i].mY;
                insetSecondPoint.mX = mBridgeSecondPoints[i].mX;
                insetSecondPoint.mY = mBridgeSecondPoints[i].mY;
                if (insetFirstPoint.mX < insetSecondPoint.mX) {
                    insetFirstPoint.mX += 2;
                    insetSecondPoint.mX -= 2;
                } else {
                    insetFirstPoint.mX -= 2;
                    insetSecondPoint.mX += 2;
                }
                if (IsLineTouchingInk(this, &insetFirstPoint, &insetSecondPoint) != 0) {
                    if (mIsTouchInSpeedZoneByPlayer[i] == 0) {
                        StartSound(NCS_SE_SYS_BUZZER);
                    }
                    CancelStroke();
                    mBridgeFirstPoints[i].mX = -1;
                    mBridgeFirstPoints[i].mY = -1;
                    mBridgeSecondPoints[i].mX = -1;
                    mBridgeSecondPoints[i].mY = -1;
                    return;
                }
                s32 adjacentInkId;
                if (mBridgeFirstPoints[i].mX < mBridgeSecondPoints[i].mX) {
                    adjacentInkId = (mInkMap + mBridgeSecondPoints[i].mX * 336 + mBridgeSecondPoints[i].mY)[520];
                    if (adjacentInkId == 0) {
                        adjacentInkId = (mInkMap + mBridgeFirstPoints[i].mX * 336 + mBridgeFirstPoints[i].mY)[-152];
                    }
                } else {
                    adjacentInkId = (mInkMap + mBridgeSecondPoints[i].mX * 336 + mBridgeSecondPoints[i].mY)[-152];
                    if (adjacentInkId == 0) {
                        adjacentInkId = (mInkMap + mBridgeFirstPoints[i].mX * 336 + mBridgeFirstPoints[i].mY)[520];
                    }
                }
                if (adjacentInkId == 0) {
                    CancelStroke();
                    mIsWritingInk = 1;
                    DrawLine(insetFirstPoint.mX, insetFirstPoint.mY, insetSecondPoint.mX, insetSecondPoint.mY,
                             mLineColor, 1);
                    if (insetFirstPoint.mX < insetSecondPoint.mX) {
                        DrawLine(insetFirstPoint.mX - 1, insetFirstPoint.mY, insetFirstPoint.mX - 1, insetFirstPoint.mY,
                                 mLineColor, 1);
                        DrawLine(insetSecondPoint.mX + 1, insetSecondPoint.mY, insetSecondPoint.mX + 1,
                                 insetSecondPoint.mY, mLineColor, 1);
                    } else {
                        DrawLine(insetFirstPoint.mX + 1, insetFirstPoint.mY, insetFirstPoint.mX + 1, insetFirstPoint.mY,
                                 mLineColor, 1);
                        DrawLine(insetSecondPoint.mX - 1, insetSecondPoint.mY, insetSecondPoint.mX - 1,
                                 insetSecondPoint.mY, mLineColor, 1);
                    }
                    mIsWritingInk = 0;
                    SaveBg0CharsOfCurrentPlayer();
                    mInkId++;
                    StartSound2(NCS_SE_MGT_AMIDA_LINE);
                } else {
                    if (mIsTouchInSpeedZoneByPlayer[i] == 0) {
                        StartSound(NCS_SE_SYS_BUZZER);
                    }
                    CancelStroke();
                    mBridgeFirstPoints[i].mX = -1;
                    mBridgeFirstPoints[i].mY = -1;
                    mBridgeSecondPoints[i].mX = -1;
                    mBridgeSecondPoints[i].mY = -1;
                    return;
                }
            }
        }
        mLastTouchPoints[i].mX = -1;
        mLastTouchPoints[i].mY = -1;
        mStrokeStarts[i].mX = -1;
        mStrokeStarts[i].mY = -1;
        mHasBridgeFirstByPlayer[i] = 0;
        mHasBridgeSecondByPlayer[i] = 0;
        mIsTouchStillByPlayer[i] = 0;
    }
}

void MultiTokenScene::RefreshSpeedUpFromTouch() {
    s32 i;
    s32 j;
    s32 tokenIndex;
    for (j = 0; j < 4; j++) {
        mIsTokenSpeedUp[j] = 0;
    }

    for (i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) == 0) {
            continue;
        }
        if (IsTouchDownAndChanged((s64) i) != 0) {
            mIsTouchInSpeedZoneByPlayer[i] = 0;
            mSpeedUpHoldFramesByPlayer[i] = 0;
        }
        if (gTouchRecords[i].mDown != 0) {
            s32 penColumn = gTouchRecords[i].mX;
            s32 penRow = gTouchRecords[i].mY;
            if (penColumn >= 0 && penColumn < 16 && penRow >= 64 && penRow < 128 ||
                penColumn >= 240 && penColumn < 256 && penRow >= 64 && penRow < 128) {
                if (mSpeedUpHoldFramesByPlayer[i] < 5) {
                    mSpeedUpHoldFramesByPlayer[i]++;
                } else {
                    for (tokenIndex = 0; tokenIndex < 4; tokenIndex++) {
                        if (mTokens[tokenIndex].mY < -16) {
                            if (mIsMirroredByPlayer[i] == 1) {
                                mIsTokenSpeedUp[tokenIndex] = 1;
                            }
                        } else {
                            if (mIsMirroredByPlayer[i] == 0) {
                                mIsTokenSpeedUp[tokenIndex] = 1;
                            }
                        }
                    }
                }
                mIsTouchInSpeedZoneByPlayer[i] = 1;
            } else {
                mIsTouchInSpeedZoneByPlayer[i] = 0;
                mSpeedUpHoldFramesByPlayer[i] = 0;
            }
        } else {
            mSpeedUpHoldFramesByPlayer[i] = 0;
        }
    }
}

void MultiTokenScene::StampLinePoint(s32 column, s32 row, s32 color, s32 size) {
    if (mIsProbingLine == 1) {
        s32 columnStart = column * 336;
        if ((mInkMap + columnStart)[row + 184] >= 3) {
            mProbeTouchedInk = 1;
        }
        if (column != mLastProbePoint.mX || row != mLastProbePoint.mY) {
            if (column == mLastProbePoint.mX - 1 && row == mLastProbePoint.mY - 1) {
                if ((mInkMap + (column + 1) * 336)[row + 184] >= 3) {
                    mProbeTouchedInk = 1;
                } else if ((mInkMap + columnStart)[row + 185] >= 3) {
                    mProbeTouchedInk = 1;
                }
            } else if (column == mLastProbePoint.mX + 1 && row == mLastProbePoint.mY - 1) {
                if ((mInkMap + (column - 1) * 336)[row + 184] >= 3) {
                    mProbeTouchedInk = 1;
                } else if ((mInkMap + columnStart)[row + 185] >= 3) {
                    mProbeTouchedInk = 1;
                }
            } else if (column == mLastProbePoint.mX - 1 && row == mLastProbePoint.mY + 1) {
                if ((mInkMap + (column + 1) * 336)[row + 184] >= 3) {
                    mProbeTouchedInk = 1;
                } else if ((mInkMap + columnStart)[row + 183] >= 3) {
                    mProbeTouchedInk = 1;
                }
            } else if (column == mLastProbePoint.mX + 1 && row == mLastProbePoint.mY + 1) {
                if ((mInkMap + (column - 1) * 336)[row + 184] >= 3) {
                    mProbeTouchedInk = 1;
                } else if ((mInkMap + columnStart)[row + 183] >= 3) {
                    mProbeTouchedInk = 1;
                }
            }
        }
        mLastProbePoint.mX = column;
        mLastProbePoint.mY = row;
        return;
    }
    if (mIsWritingInk == 1) {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            Scene::StampLinePoint(255 - column, -32 - row, color, 4);
        } else {
            Scene::StampLinePoint(column, row, color, 4);
        }
        if (column < 0 || column >= 256 || row < -184 || row >= 152) {
            return;
        }
        (mInkMap + column * 336)[row + 184] = mInkId;
        return;
    }
    if (mHasBridgeSecondByPlayer[mCurrentPlayer] == 1) {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            Scene::StampLinePoint(255 - column, -32 - row, color, 2);
        } else {
            Scene::StampLinePoint(column, row, color, 2);
        }
        return;
    }
    s32 mapRow = row + 184;
    if (mIsDrawingLayout != 0) {
        if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
            Scene::StampLinePoint(255 - column, -32 - row, color, 4);
        } else {
            Scene::StampLinePoint(column, row, color, 4);
        }
        if (column >= 0 && column < 256 && mapRow >= 0 && mapRow < 336) {
            (mInkMap + column * 336)[mapRow] = mInkId;
        }
    } else {
        if (column < 0 || column >= 256 || mapRow < 0 || mapRow >= 336) {
            if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
                Scene::StampLinePoint(255 - column, -32 - row, color, 4);
            } else {
                Scene::StampLinePoint(column, row, color, 4);
            }
            return;
        }
        if (column == 32 || column == 96 || column == 160 || column == 224) {
            if (mHasBridgeFirstByPlayer[mCurrentPlayer] == 0) {
                mHasBridgeFirstByPlayer[mCurrentPlayer] = 1;
                (&mBridgeFirstPoints[mCurrentPlayer])->mX = column;
                (&mBridgeFirstPoints[mCurrentPlayer])->mY = row;
                (&mBridgeSecondPoints[mCurrentPlayer])->mX = column;
                (&mBridgeSecondPoints[mCurrentPlayer])->mY = row;
                return;
            }
            if (mHasBridgeSecondByPlayer[mCurrentPlayer] != 0) {
                return;
            }
            if (column == mBridgeFirstPoints[mCurrentPlayer].mX) {
                mBridgeSecondPoints[mCurrentPlayer].mY = row;
                return;
            }
            mHasBridgeSecondByPlayer[mCurrentPlayer] = 1;
            (&mBridgeSecondPoints[mCurrentPlayer])->mX = column;
            (&mBridgeSecondPoints[mCurrentPlayer])->mY = row;
            return;
        }
        if (mHasBridgeFirstByPlayer[mCurrentPlayer] == 0) {
            if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
                Scene::StampLinePoint(255 - column, -32 - row, color, 2);
            } else {
                Scene::StampLinePoint(column, row, color, 2);
            }
            return;
        }
        u8 existingInkId = (mStrokeMap + column * 336)[mapRow];
        if ((existingInkId != 0 && mInkId != existingInkId) ||
            ((existingInkId = (mInkMap + column * 336)[mapRow]) != 0 && mInkId != existingInkId)) {
            mHasBridgeFirstByPlayer[mCurrentPlayer] = 0;
            mHasBridgeSecondByPlayer[mCurrentPlayer] = 1;
            return;
        }
    }
    if (mIsMirroredByPlayer[gOwnParticipantIndex] == 1) {
        Scene::StampLinePoint(255 - column, -32 - row, color, 2);
    } else {
        Scene::StampLinePoint(column, row, color, 2);
    }
    (mStrokeMap + column * 336)[mapRow] = mInkId;
}

void MultiTokenScene::CancelStroke() {
    if (mIsMirroredByPlayer[mCurrentPlayer] == 1) {
        for (s32 i = 0; i < 256; i++) {
            for (s32 j = 0; j < 168; j++) {
                if ((mStrokeMap + i * 336)[j] != 0) {
                    (mStrokeMap + i * 336)[j] = 0;
                }
            }
        }
    } else {
        for (s32 i = 0; i < 256; i++) {
            for (s32 j = 168; j < 336; j++) {
                if ((mStrokeMap + i * 336)[j] != 0) {
                    (mStrokeMap + i * 336)[j] = 0;
                }
            }
        }
    }
    RestoreBg0CharsOfCurrentPlayer();
    mHasBridgeFirstByPlayer[mCurrentPlayer] = 0;
}

void MultiTokenScene::SetupCorrectLanes(s32 correctCount) {
    s32 i = 0;
    while (i < 2) {
        if (correctCount > 4) {
            correctCount = 4;
        }
        s32 j;
        for (j = 0; j < correctCount; j++) {
            mCorrectLanesByEnd[j][i] = 1;
        }
        for (j = correctCount; j < 4; j++) {
            mCorrectLanesByEnd[j][i] = 0;
        }
        for (j = 0; j < 4; j++) {
            s32 swapIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
            s32 swapValue = mCorrectLanesByEnd[j][i];
            mCorrectLanesByEnd[j][i] = mCorrectLanesByEnd[swapIndex][i];
            mCorrectLanesByEnd[swapIndex][i] = swapValue;
        }
        if (i != 0) {
            for (j = 0; j < 4; j++) {
                if (mCorrectLanesByEnd[j][0] != mCorrectLanesByEnd[j][1]) {
                    i++;
                    break;
                }
            }
        } else {
            i++;
        }
    }
}

s32 MultiTokenScene::ComputeLaneFromX(s32 column) {
    switch (column) {
        case 32:
            return 0;
        case 96:
            return 1;
        case 160:
            return 2;
        case 224:
            return 3;
        default:
            return -1;
    }
}

void MultiTokenScene::ShuffleCorrectLanesOfEnd(s32 endIndex, s32 laneIndex) {
    if (mTokenCount == 2) {
        s32 wrongLaneNumber = ((AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 2 >> 15) + 1;
        s32 wrongLaneIndex = 0;
        s32 wrongLaneCount = 0;
        s32 j = 0;
        for (; j < 4; j++, wrongLaneIndex++) {
            if (mCorrectLanesByEnd[j][endIndex] == 0) {
                wrongLaneCount++;
                if (wrongLaneCount >= wrongLaneNumber) {
                    break;
                }
            }
        }
        s32 swapValue = mCorrectLanesByEnd[laneIndex][endIndex];
        mCorrectLanesByEnd[laneIndex][endIndex] = mCorrectLanesByEnd[wrongLaneIndex][endIndex];
        mCorrectLanesByEnd[wrongLaneIndex][endIndex] = swapValue;
    } else {
        s32 previousFlags[4];
        s32 j;
        for (j = 0; j < 4; j++) {
            previousFlags[j] = mCorrectLanesByEnd[j][endIndex];
        }
        do {
            for (j = 0; j < 4; j++) {
                s32 swapIndex = (AdvanceRandomAndSetCaller() >> 16 & 0x7fff) * 4 >> 15;
                s32 shuffleValue = mCorrectLanesByEnd[j][endIndex];
                mCorrectLanesByEnd[j][endIndex] = mCorrectLanesByEnd[swapIndex][endIndex];
                mCorrectLanesByEnd[swapIndex][endIndex] = shuffleValue;
            }
            for (j = 0; j < 4; j++) {
                if (previousFlags[j] != mCorrectLanesByEnd[j][endIndex]) {
                    return;
                }
            }
        } while (1);
    }
}

void MultiTokenScene::func_v32() {}

s32 MultiTokenScene::func_v33() {
    return (u8) mCreationParam == 1;
}

