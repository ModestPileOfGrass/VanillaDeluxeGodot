#include "ov128/lane_bridge_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/common.h"
#include "types.h"
#include "registers.h"
#include "ov128/piece_zone_scene.h"
#include "main/view_bounds_checks.h"
#include "main/textured_strip.h"
#include "main/touch_record.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/random_init_from_ticks.h"
#include "main/display_and_geometry_init.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov128/value_table_scene.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "fixed12.h"
#include "timing.h"
#include "ov127/correct_figure_frame_entries.h"
#include "ov127/lane_edge_entries.h"
#include "ov127/token_entries.h"

static inline s32 MultiplyFixed12Rounded(s32 multiplicand, s32 multiplier) {
    return ((s64) multiplicand * multiplier + 0x800) >> 12;
}

static inline s32 ComputeAbsoluteInt(s32 value) {
    return value < 0 ? -value : value;
}

static inline BOOL IsTouchRecordUpAndChanged(TouchRecord *touchRecord) {
    if (touchRecord->mDown == 0 && touchRecord->mDownChanged != 0) {
        return TRUE;
    }
    return FALSE;
}

static inline BOOL IsLineClearOfInk(LaneBridgeScene *scene, PlaneVector *firstPoint, PlaneVector *secondPoint) {
    PlaneVector firstPointCopy;
    firstPointCopy.mX = firstPoint->mX;
    firstPointCopy.mY = firstPoint->mY;
    PlaneVector secondPointCopy;
    secondPointCopy.mX = secondPoint->mX;
    secondPointCopy.mY = secondPoint->mY;
    return scene->DoesLineTouchInk(&firstPointCopy, &secondPointCopy) == 0;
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

s32 gLaneBridgeSceneArchiveSlots[2] = {34, 47};
KindTableRecord gLaneBridgeSceneRecord = {{CreateLaneBridgeScene, 345, 345}, 1, 10, gLaneBridgeSceneArchiveSlots};

LaneBridgeParticle::LaneBridgeParticle() {}

Process *CreateLaneBridgeScene(void) {
    return new LaneBridgeScene();
}

const WrongFigureFrameOrder gWrongFigureFrameOrder = {{0, 1, 2, 3, 2, 1, 0, 1, 2, 3, 2, 1, 0}};
const FigureShownFrameLimits gFigureShownFrameLimits = {{2, 1, 1, 1, 2, 2, 2, 2, 2, 2, 2, 1, 1, 1}};
const BridgeLayout gLayouts[10] = {
    {1, 1, 1, 1, 0, 0, 1}, {1, 1, 3, 2, 0, 0, 1}, {2, 2, 1, 1, 0, 3, 1}, {1, 1, 4, 2, 1, 0, 0}, {3, 3, 3, 1, 0, 2, 1},
    {2, 2, 3, 2, 0, 2, 1}, {1, 1, 6, 2, 1, 0, 1}, {3, 3, 4, 1, 0, 1, 1}, {2, 1, 1, 1, 0, 3, 1}, {3, 2, 4, 2, 0, 4, 0}};

void LaneBridgeScene::ProcessDeleteResult(s32 deleteResult) {
    if (deleteResult == 2) {
        FreeToCurrentHeap(mStrokeMap);
        FreeToCurrentHeap(mInkMap);
        ValueTableScene::ProcessDeleteResult(deleteResult);
    }
}

s32 LaneBridgeScene::TryInitOnCreate() {
    mStrokeMap = (u8(*)[344]) AllocFromCurrentHeap(88064);
    mInkMap = (u8(*)[344]) AllocFromCurrentHeap(88064);
    mBottomY = 152;
    mLineColor = 2;
    SetIrqsPerFrame(1);
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x2c18;
    reg_G2_BG0CNT &= ~0x40;
    reg_G2_BG0OFS = 0;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    MIi_CpuClear16(0, G2_GetBG0CharPtr(), 0x6000);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x2c18;
    reg_G2S_DB_BG0CNT &= ~0x40;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    MIi_CpuClear16(0, G2S_GetBG0CharPtr(), 0x6000);
    ResetDrawingBg(1, 0, 2);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0xe10;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCG_BIN, G2_GetBG3CharPtr());
    void *paletteData = LoadFileToHeapAndStoreCache(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCL_BIN);
    FlushCacheRangeOrAll(paletteData, 416);
    GX_LoadBGPltt(paletteData, 96, 416);
    FreeBlockIfNotNull(paletteData);
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_UP_NSC_BIN, G2_GetBG3ScrPtr());
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0xe10;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCG_BIN, G2S_GetBG3CharPtr());
    paletteData = LoadFileToHeapAndStoreCache(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_NCL_BIN);
    GXS_LoadBGPltt(paletteData, 96, 416);
    FreeBlockIfNotNull(paletteData);
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_BG_AMIDA_DOWN_NSC_BIN, G2S_GetBG3ScrPtr());
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    gMainDispcntFlags |= 9;
    gSubDispcntFlags |= 9;
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_AMIDA_NCG_BIN, OBJ_VRAM_PTR);
    LoadCompressedFileInto(FILE_VS_AMIDA_D_2D_MGVS_AMIDA_NCG_BIN, SUB_OBJ_VRAM_PTR);
    paletteData = LoadFileToHeapAndStoreCache(FILE_VS_AMIDA_D_2D_MGVS_AMIDA_NCL_BIN);
    GX_LoadOBJPltt(paletteData, 0, 256);
    GXS_LoadOBJPltt(paletteData, 0, 256);
    FreeBlockIfNotNull(paletteData);
    mLayoutIndex = 0;
    mCurrentValue = mRoundIndex * 5;
    SetupLayout();
    return 1;
}

void LaneBridgeScene::ResetForStartCode(s32 startCode) {
    if (startCode == 0) {
        if ((u32) mRoundIndex < 0x7cf) {
            mRoundIndex++;
            if ((u32) mRoundIndex > 0x270e) {
                mRoundIndex = 0x270e;
            }
        }
    } else {
        mCurrentValue = 0;
        mRoundIndex = 0;
        if ((u32) mRoundIndex > 0x270e) {
            mRoundIndex = 0x270e;
        }
        SetLatestValueAndBeatBestIfLive(mCurrentValue);
        mTallyCount = mCurrentValue;
    }
    SetupLayout();
}

s32 LaneBridgeScene::AdvanceOnExecute() {
    switch (mState) {
        case LANE_BRIDGE_STATE_SETUP_THEN_PLAY:
            if (mAllSolved == 1) {
                SetupLayout();
            } else if (mFailed == 1) {
                SetupLayout();
            } else {
                ShuffleLanesAndResetTokens();
            }
            mState = LANE_BRIDGE_STATE_PLAY;

        case LANE_BRIDGE_STATE_PLAY: {
            RefreshSpeedUpFromTouch();
            AdvanceBridgeDrawing();
            if (mIsSpeedUp == 1) {
                mSpeedRemainder += 100;
            } else {
                mSpeedRemainder += mSpeedPerFrame;
            }
            s32 speedTotal = mSpeedRemainder;
            mSpeedRemainder = speedTotal & 15;
            s32 stepCount = speedTotal / 16;
            if (mPlayEndCountdown > 0) {
                mPlayEndCountdown--;
                if (mPlayEndCountdown == 0) {
                    if (mFailed == 1) {
                        mEndTimer = FRAMES_PER_SECOND;
                        mState = LANE_BRIDGE_STATE_END_TIMER;
                    } else if (mSolvedCount < 5) {
                        mState = LANE_BRIDGE_STATE_SETUP_THEN_PLAY;
                    } else {
                        mEndTimer = FRAMES_PER_SECOND;
                        mState = LANE_BRIDGE_STATE_END_TIMER;
                        mAllSolved = 1;
                    }
                }
            }
            s32 stepIndex;
            for (stepIndex = 0; stepIndex < stepCount; stepIndex++) {
                if (mState != LANE_BRIDGE_STATE_PLAY) {
                    break;
                }
                AdvanceTokens();
            }

            if (mStartTimer > 0) {
                mStartTimer--;
                if (mStartTimer <= 0) {
                    RemoveButtonsOfKind(14);
                    if (mBlinkCycles == 0) {
                        mIsEntryEnabled = 1;
                        mBlinkCycles = 1;
                        mEntryBlinkFrames = 0;
                    }
                }
            }
            SetLatestValueAndBeatBestIfLive(mCurrentValue);
            mTallyCount = mCurrentValue;
            break;
        }

        case LANE_BRIDGE_STATE_END_TIMER:
            mIsSpeedUp = 0;
            if (mEndTimer > 0) {
                mEndTimer--;
            }
            if (mEndTimer == 0) {
                mIsEntryEnabled = 0;
                if (mAllSolved == 1) {
                    mState = LANE_BRIDGE_STATE_RESULT_TIMER;
                    StartStateAndClearRevealIfLive(0);
                } else {
                    mState = LANE_BRIDGE_STATE_RESULT_TIMER;
                    StartStateAndClearRevealIfLive(18);
                    mResultTimer = 3 * FRAMES_PER_SECOND;
                    mUnk_2668 = 0;
                }
            }
            break;

        case LANE_BRIDGE_STATE_RESULT_TIMER: {
            if (mResultTimer > 0) {
                mResultTimer--;
            }
            if (mResultTimer < 2 * FRAMES_PER_SECOND) {
                BOOL isNewTouch = FALSE;
                if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
                    if (gTouchRecords[gTouchRecordIndex].mDownChanged != 0) {
                        isNewTouch = TRUE;
                    }
                }
                if (isNewTouch) {
                    mResultTimer = 0;
                }
            }
            if (mAllSolved == 1) {
                mUnk_2668++;
                s32 figureIndex;
                for (figureIndex = 0; figureIndex < 4; figureIndex++) {
                    mFigureVelocities[figureIndex].mY -= 256;
                    mFigurePositions[figureIndex].mX += mFigureVelocities[figureIndex].mX;
                    mFigurePositions[figureIndex].mY += mFigureVelocities[figureIndex].mY;
                }

                s32 particleIndex;
                for (particleIndex = 0; particleIndex < 128; particleIndex++) {
                    if (mParticles[particleIndex].mIsActive != 0) {
                        mParticles[particleIndex].mPos.mX += mParticles[particleIndex].mVelocity.mX;
                        mParticles[particleIndex].mPos.mY += mParticles[particleIndex].mVelocity.mY;
                        s32 dampedLength = (s64) (mParticles[particleIndex].mVelocity.ComputeLength() * 7 / 8);
                        if (mParticles[particleIndex].mVelocity.TryNormalize()) {
                            mParticles[particleIndex].mVelocity.MultiplyInPlace(dampedLength);
                        }
                        mParticles[particleIndex].mAgeFrames++;
                        if (mParticles[particleIndex].mAgeFrames >= 16) {
                            mParticles[particleIndex].mIsActive = 0;
                        }
                    }
                }

                s32 laneIndex;
                for (laneIndex = 0; laneIndex < 4; laneIndex++) {
                    if (mCorrectLanes[laneIndex] != 0) {
                        s32 particleSlot;
                        for (particleSlot = 0; particleSlot < 128; particleSlot++) {
                            if (mParticles[particleSlot].mIsActive != 1) {
                                u32 firstRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
                                u32 secondRandom = AdvanceRandomState(&gTickSeededRandomState.mStateWord);
                                s32 tableScale =
                                    FX_CosIdx((s32) ((secondRandom >> 16 & 0x7fff) << 15 >> 16));
                                s32 tableIndex = ((u16) ((firstRandom >> 16 & 0x7fff) * 2) >> 4) * 2;
                                s32 tableValueX = FX_SinCosTable_[tableIndex + 1];
                                s32 tableValueY = FX_SinCosTable_[tableIndex];
                                mParticles[particleSlot].mPos.mX =
                                    ((s64) tableScale * MUL_FIXED12_ROUNDED(tableValueX, 0x8000) + 0x800 >> 12);
                                mParticles[particleSlot].mPos.mY =
                                    ((s64) tableScale * MUL_FIXED12_ROUNDED(tableValueY, 0x8000) + 0x800 >> 12);
                                mParticles[particleSlot].mPos.mX += mFigurePositions[laneIndex].mX;
                                mParticles[particleSlot].mPos.mY += mFigurePositions[laneIndex].mY;
                                mParticles[particleSlot].mVelocity.mX =
                                    ((s64) tableScale * MUL_FIXED12_ROUNDED(tableValueX, 0x1000) + 0x800 >> 12);
                                mParticles[particleSlot].mVelocity.mY =
                                    ((s64) tableScale * MUL_FIXED12_ROUNDED(tableValueY, 0x1000) + 0x800 >> 12);
                                mParticles[particleSlot].mVelocity.mY -= 1024;
                                mParticles[particleSlot].mIsActive = 1;
                                mParticles[particleSlot].mAgeFrames = 0;
                                break;
                            }
                        }
                    }
                }
            }
            break;
        }
    }

    return 1;
}

s32 LaneBridgeScene::DrawObject() {
    FigureShownFrameLimits shownFrameLimits;
    DrawTally(224, 20, 1);
    if (mState == LANE_BRIDGE_STATE_RESULT_TIMER && mResultTimer == 0) {
        gMainDispcntFlags &= ~1;
        gSubDispcntFlags &= ~1;
        if (mAllSolved == 1) {
            FigureShownFrameLimits figureShownFrameLimits = gFigureShownFrameLimits;
            for (s32 laneIndex = 0; laneIndex < 4; laneIndex++) {
                if (mCorrectLanes[laneIndex] != 0) {
                    mCorrectFigureShownFrames[laneIndex]++;
                    shownFrameLimits = figureShownFrameLimits;
                    if (mCorrectFigureShownFrames[laneIndex] >= shownFrameLimits.mShownFrameLimits[laneIndex]) {
                        mCorrectFigureShownFrames[laneIndex] = 0;
                        mCorrectFigureFrameIndex[laneIndex]++;
                        if (mCorrectFigureFrameIndex[laneIndex] >= 14) {
                            mCorrectFigureFrameIndex[laneIndex] = 0;
                        }
                    }
                    DrawEntriesOnBoth(gCorrectFigureFrameEntries[mCorrectFigureFrameIndex[laneIndex]],
                                      mFigurePositions[laneIndex].mX >> 12, (mFigurePositions[laneIndex].mY >> 12) - 4,
                                      -1, 0);
                }
            }
            for (s32 particleIndex = 0; particleIndex < 128; particleIndex++) {
                if (mParticles[particleIndex].mIsActive != 0) {
                    DrawEntriesOnBoth(gParticleOamEntriesByAge[mParticles[particleIndex].mAgeFrames / 4],
                                      mParticles[particleIndex].mPos.mX >> 12, mParticles[particleIndex].mPos.mY >> 12,
                                      -1, 0);
                }
            }
        }
        return 1;
    }
    gMainDispcntFlags |= 1;
    gSubDispcntFlags |= 1;
    DrawLanesAndTokens();
    return 1;
}

void LaneBridgeScene::DrawLanesAndTokens() {
    WrongFigureFrameOrder wrongFrameOrder;
    WrongFigureFrameOrder wrongFigureFrameOrder = gWrongFigureFrameOrder;
    for (s32 laneIndex = 0; laneIndex < 4; laneIndex++) {
        if (mCorrectLanes[laneIndex] != 0) {
            mCorrectFigureShownFrames[laneIndex]++;
            if (mCorrectFigureShownFrames[laneIndex] >= 6) {
                mCorrectFigureShownFrames[laneIndex] = 0;
                mCorrectFigureFrameIndex[laneIndex]++;
                if (mCorrectFigureFrameIndex[laneIndex] >= 14) {
                    mCorrectFigureFrameIndex[laneIndex] = 0;
                }
            }
            DrawEntriesOnBoth(gCorrectFigureFrameEntries[mCorrectFigureFrameIndex[laneIndex]],
                              mFigurePositions[laneIndex].mX >> 12, (mFigurePositions[laneIndex].mY >> 12) - 4, -1, 0);
        } else {
            if (mLaneMissed[laneIndex] == 0) {
                mWrongFigureShownFrames[laneIndex]++;
                if (mWrongFigureFrameIndex[laneIndex] >= 12) {
                    if (mWrongFigureShownFrames[laneIndex] >= 6) {
                        mWrongFigureShownFrames[laneIndex] = 0;
                        mWrongFigureFrameIndex[laneIndex] = 0;
                    }
                } else if (mWrongFigureShownFrames[laneIndex] >= 4) {
                    mWrongFigureShownFrames[laneIndex] = 0;
                    mWrongFigureFrameIndex[laneIndex]++;
                }
            } else {
                mWrongFigureShownFrames[laneIndex]++;
                if (mWrongFigureFrameIndex[laneIndex] >= 12) {
                    if (mWrongFigureShownFrames[laneIndex] >= 5) {
                        mWrongFigureShownFrames[laneIndex] = 0;
                        mWrongFigureFrameIndex[laneIndex] = 0;
                    }
                } else if (mWrongFigureShownFrames[laneIndex] >= 2) {
                    mWrongFigureShownFrames[laneIndex] = 0;
                    mWrongFigureFrameIndex[laneIndex]++;
                }
            }
            wrongFrameOrder = wrongFigureFrameOrder;
            DrawEntriesOnBoth(
                gWrongFigureOamEntriesByImage[wrongFrameOrder.mImageIndices[mWrongFigureFrameIndex[laneIndex]]],
                laneIndex * 64 + 32, 184, -1, 0);
        }
    }
    for (s32 tokenIndex = 0; tokenIndex < mTokenCount; tokenIndex++) {
        DrawEntriesOnBoth(gTokenEntriesPointer, mTokens[tokenIndex].mX, mTokens[tokenIndex].mY, -1, 0);
    }
    DrawEntriesOnBoth(gLaneEdgeEntriesPtr, 8, 96, -1, 0);
    DrawEntriesOnBoth(gLaneEdgeEntriesPtr, 248, 96, -1, 0);
}

void LaneBridgeScene::SetupLayout() {
    mAllSolved = 0;
    mFailed = 0;
    if (mCurrentValue > LANE_BRIDGE_SCENE_CURRENT_VALUE_MAX) {
        mCurrentValue = LANE_BRIDGE_SCENE_CURRENT_VALUE_MAX;
    }
    BOOL isRandomLayout = FALSE;
    s32 layoutIndex = mRoundIndex;
    if (layoutIndex >= 10) {
        isRandomLayout = TRUE;
        layoutIndex = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15) + 4;
        if (layoutIndex == mLayoutIndex) {
            layoutIndex = 9;
        }
    }
    mLayoutIndex = layoutIndex;
    mTokenCount = gLayouts[mLayoutIndex].mTokenCount;
    mSpeedPerFrame = (gLayouts[mLayoutIndex].mSpeedMultiplier - 1) * 5 + 11;
    u32 roundIndex = mRoundIndex;
    if (roundIndex >= 19) {
        mSpeedPerFrame = mSpeedPerFrame + (roundIndex / 10 - 1) * 5;
        if (mSpeedPerFrame > 100) {
            mSpeedPerFrame = 100;
        }
    }
    MIi_CpuClear16(0, G2_GetBG0CharPtr(), 0x6000);
    MIi_CpuClear16(0, G2S_GetBG0CharPtr(), 0x6000);
    mBridgeFirstPoint.mX = -1;
    mBridgeFirstPoint.mY = -1;
    mBridgeSecondPoint.mX = -1;
    mBridgeSecondPoint.mY = -1;
    mLastTouchPoint.mX = -1;
    mLastTouchPoint.mY = -1;
    mStrokeStart.mX = -1;
    mStrokeStart.mY = -1;
    mHasBridgeFirst = 0;
    mHasBridgeSecond = 0;
    mIsProbingLine = 0;
    mProbeTouchedInk = 0;
    mIsTouchStill = 0;
    mPlayingSoundId = 0;
    s32 laneIndex;
    for (laneIndex = 0; laneIndex < 4; laneIndex++) {
        mTokenLanes[laneIndex] = laneIndex;
    }
    mSolvedCount = 0;
    ShuffleLanesAndResetTokens();
    SetupCorrectLanes(gLayouts[mLayoutIndex].mCorrectLaneCount);
    SetScreenGap(32);
    mIsDrawingLayout = 1;
    mInkId = 1;
    s32 column;
    for (column = 0; column < 256; column++) {
        s32 row;
        for (row = 0; row < 344; row++) {
            mStrokeMap[column][row] = 0;
            mInkMap[column][row] = 0;
        }
    }
    DrawLine(32, -212, 32, mBottomY, mLineColor, 1);
    DrawLine(96, -212, 96, mBottomY, mLineColor, 1);
    DrawLine(160, -212, 160, mBottomY, mLineColor, 1);
    DrawLine(224, -212, 224, mBottomY, mLineColor, 1);
    mInkId++;
    s32 bridgePositions[11][2] = {{32, -135}, {160, -135}, {96, -90}, {32, -45},  {160, -45}, {96, -120},
                                  {32, -105}, {160, -105}, {32, -75}, {160, -75}, {96, -60}};
    s32 skipFlags[11];
    s32 i;
    for (i = 0; i < 11; i++) {
        skipFlags[i] = 0;
    }
    if (isRandomLayout == TRUE) {
        switch (gLayouts[mLayoutIndex].mUpperBridgeKind) {
            case BRIDGE_LAYOUT_UPPER_NONE:
                break;
            case BRIDGE_LAYOUT_UPPER_FIVE_RANDOM_SKIP:
                skipFlags[(AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 5 >> 15] = 1;
                break;
            case BRIDGE_LAYOUT_UPPER_ALL_RANDOM_SKIPS: {
                s32 skipCount = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15) + 1;
                s32 skipIndex;
                for (skipIndex = 0; skipIndex < skipCount; skipIndex++) {
                    skipFlags[(AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 11 >> 15] = 1;
                }
                break;
            }
        }
    }
    switch (gLayouts[mLayoutIndex].mUpperBridgeKind) {
        case BRIDGE_LAYOUT_UPPER_NONE:
            break;
        case BRIDGE_LAYOUT_UPPER_FIVE_RANDOM_SKIP: {
            s32 bridgeIndex;
            for (bridgeIndex = 0; bridgeIndex < 5; bridgeIndex++) {
                if (skipFlags[bridgeIndex] == 0) {
                    DrawLine(bridgePositions[bridgeIndex][0], bridgePositions[bridgeIndex][1] - 32,
                             bridgePositions[bridgeIndex][0] + 64, bridgePositions[bridgeIndex][1] - 32, mLineColor, 1);
                }
            }
            break;
        }
        case BRIDGE_LAYOUT_UPPER_ALL_RANDOM_SKIPS:
        case BRIDGE_LAYOUT_UPPER_ALL: {
            s32 bridgeIndex;
            for (bridgeIndex = 0; bridgeIndex < 11; bridgeIndex++) {
                if (skipFlags[bridgeIndex] == 0) {
                    DrawLine(bridgePositions[bridgeIndex][0], bridgePositions[bridgeIndex][1] - 32,
                             bridgePositions[bridgeIndex][0] + 64, bridgePositions[bridgeIndex][1] - 32, mLineColor, 1);
                }
            }
            break;
        }
    }
    mInkId++;
    switch (gLayouts[mLayoutIndex].mLowerBridgeKind) {
        case BRIDGE_LAYOUT_LOWER_NONE:
            break;
        case BRIDGE_LAYOUT_LOWER_THREE:
            DrawLine(96, 45, 160, 45, mLineColor, 1);
            DrawLine(32, 90, 96, 90, mLineColor, 1);
            DrawLine(160, 90, 224, 90, mLineColor, 1);
            break;
    }
    mIsDrawingLayout = 0;
    mInkId++;
    s32 strokeColumn;
    for (strokeColumn = 0; strokeColumn < 256; strokeColumn++) {
        s32 row;
        for (row = 0; row < 344; row++) {
            mStrokeMap[strokeColumn][row] = 0;
        }
    }
    SaveBg0Chars();
    mUnk_3674 = 1;
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    OpenButton(14, 128, 96, 1, -1, 16);
    mStartTimer = FRAMES_PER_SECOND;
    mState = LANE_BRIDGE_STATE_PLAY;
    s32 perLaneIndex;
    for (perLaneIndex = 0; perLaneIndex < 4; perLaneIndex++) {
        mWrongFigureShownFrames[perLaneIndex] = 0;
        mWrongFigureFrameIndex[perLaneIndex] = 0;
        mLaneMissed[perLaneIndex] = 0;
        mCorrectFigureShownFrames[perLaneIndex] = 0;
        mCorrectFigureFrameIndex[perLaneIndex] = 0;
    }
    mUnk_36c0 = 0;
    mResultTimer = 0;
    mSpeedUpHoldFrames = 0;
    mIsSpeedUp = 0;
    mUnk_36e1 = 0;
    mIsTouchInSpeedZone = 0;
    s32 figureIndex;
    for (figureIndex = 0; figureIndex < 4; figureIndex++) {
        mFigurePositions[figureIndex].mX = (figureIndex * 64 + 32) << 12;
        mFigurePositions[figureIndex].mY = 0xb0000;
        mFigureVelocities[figureIndex].mX = 0;
        mFigureVelocities[figureIndex].mY = 0;
    }
    mUnk_2668 = 0;
    s32 particleIndex;
    for (particleIndex = 0; particleIndex < 128; particleIndex++) {
        mParticles[particleIndex].mIsActive = 0;
        mParticles[particleIndex].mAgeFrames = 0;
    }
}

void LaneBridgeScene::ShuffleLanesAndResetTokens() {
    mUnk_36e1 = 0;
    if (mTokenCount == 1) {
        if (mSolvedCount == 0) {
            s32 swapIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
            s32 swappedLane = mTokenLanes[0];
            mTokenLanes[0] = mTokenLanes[swapIndex];
            mTokenLanes[swapIndex] = swappedLane;
        } else {
            s32 swapIndex = ((AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 3 >> 15) + 1;
            s32 swappedLane = mTokenLanes[0];
            mTokenLanes[0] = mTokenLanes[swapIndex];
            mTokenLanes[swapIndex] = swappedLane;
        }
    } else {
        u8 newLaneUsed[4];
        u8 previousLaneUsed[4];
        s32 repeatShuffle = 1;
        s32 loopIndex;
        for (loopIndex = 0; loopIndex < 4; loopIndex++) {
            previousLaneUsed[loopIndex] = 0;
        }
        for (loopIndex = 0; loopIndex < mTokenCount; loopIndex++) {
            previousLaneUsed[mTokenLanes[loopIndex]] = 1;
        }
        do {
            for (s32 laneIndex = 0; laneIndex < 4; laneIndex++) {
                newLaneUsed[laneIndex] = 0;
            }
            for (s32 h = 0; h < 4; h++) {
                mTokenLanes[h] = h;
            }
            for (s32 j = 0; j < 4; j++) {
                s32 k = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
                s32 tokenLane = mTokenLanes[j];
                mTokenLanes[j] = mTokenLanes[k];
                mTokenLanes[k] = tokenLane;
            }
            for (s32 tokenIndex = 0; tokenIndex < mTokenCount; tokenIndex++) {
                newLaneUsed[mTokenLanes[tokenIndex]] = 1;
            }
            if (mSolvedCount == 0) {
                repeatShuffle = 0;
            } else {
                for (s32 laneIndex = 0; laneIndex < 4; laneIndex++) {
                    if (newLaneUsed[laneIndex] != previousLaneUsed[laneIndex]) {
                        repeatShuffle = 0;
                        break;
                    }
                }
            }
        } while (repeatShuffle == 1);
    }
    for (s32 i = 0; i < 4; i++) {
        mTokenStartTimers[i] = i * gLayouts[mLayoutIndex].mTokenStartGapSeconds * 60;
        mTokens[i].mX = mTokenLanes[i] * 64 + 32;
        mTokens[i].mY = -212;
        mTokenDirections[i] = -1;
        mTokenInkIds[i] = 0;
        mTokenArrived[i] = 0;
    }
    mArrivedCount = 0;
    mPlayEndCountdown = 0;
}

void LaneBridgeScene::SaveBg0Chars() {
    u8 *mainSaved = BG0_CHAR_U8() + 0xc000;
    MIi_CpuCopy16(G2_GetBG0CharPtr(), mainSaved, 0x6000);
    u8 *subSaved = SUB_BG0_CHAR_U8() + 0x6000;
    MIi_CpuCopy16(G2S_GetBG0CharPtr(), subSaved, 0x6000);
}

void LaneBridgeScene::RestoreBg0Chars() {
    u8 *mainChars = BG0_CHAR_U8();
    MIi_CpuCopy16(BG0_CHAR_U8() + 0xc000, mainChars, 0x6000);
    u8 *subChars = SUB_BG0_CHAR_U8();
    MIi_CpuCopy16(SUB_BG0_CHAR_U8() + 0x6000, subChars, 0x6000);
}

void LaneBridgeScene::AdvanceTokens() {
    s32 timerIndex;
    for (timerIndex = 0; timerIndex < mTokenCount; timerIndex++) {
        if (mTokenStartTimers[timerIndex] > 0) {
            mTokenStartTimers[timerIndex]--;
        }
    }
    s32 tokenIndex;
    for (tokenIndex = 0; tokenIndex < mTokenCount; tokenIndex++) {
        if (mTokenStartTimers[tokenIndex] > 0) {
            continue;
        }
        s32 tokenY = mTokens[tokenIndex].mY;
        if (tokenY > mBottomY) {
            if (mTokenArrived[tokenIndex] == 1) {
                continue;
            }
            s32 isCorrectLane = 0;
            switch (mTokens[tokenIndex].mX) {
                case 32:
                    if (mCorrectLanes[0] == 1) {
                        isCorrectLane = 1;
                    } else {
                        mLaneMissed[0] = 1;
                    }
                    break;
                case 96:
                    if (mCorrectLanes[1] == 1) {
                        isCorrectLane = 1;
                    } else {
                        mLaneMissed[1] = 1;
                    }
                    break;
                case 160:
                    if (mCorrectLanes[2] == 1) {
                        isCorrectLane = 1;
                    } else {
                        mLaneMissed[2] = 1;
                    }
                    break;
                case 224:
                    if (mCorrectLanes[3] == 1) {
                        isCorrectLane = 1;
                    } else {
                        mLaneMissed[3] = 1;
                    }
                    break;
            }
            switch (isCorrectLane) {
                case 1:
                    StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_OK, mTokens[tokenIndex].mX << 12);
                    StartSoundWithPanFromFixedX(NCS_SE_MGS_MVJOY6, mTokens[tokenIndex].mX << 12);
                    mTokenArrived[tokenIndex] = 1;
                    mArrivedCount++;
                    if (mArrivedCount < mTokenCount) {
                        continue;
                    }
                    mSolvedCount++;
                    mCurrentValue++;
                    if (mCurrentValue > LANE_BRIDGE_SCENE_CURRENT_VALUE_MAX) {
                        mCurrentValue = LANE_BRIDGE_SCENE_CURRENT_VALUE_MAX;
                    }
                    switch (gLayouts[mLayoutIndex].mSolvedSpeedUpKind) {
                        case BRIDGE_LAYOUT_SPEED_UP_NONE:
                            break;
                        case BRIDGE_LAYOUT_SPEED_UP_EVERY_OTHER:
                            if (mSolvedCount % 2 == 0) {
                                mSpeedPerFrame += 5;
                            }
                            break;
                        case BRIDGE_LAYOUT_SPEED_UP_EVERY:
                            mSpeedPerFrame += 5;
                            break;
                    }
                    if (mSpeedPerFrame > 100) {
                        mSpeedPerFrame = 100;
                    }
                    if (mSolvedCount >= 5) {
                        mEndTimer = FRAMES_PER_SECOND;
                        mState = LANE_BRIDGE_STATE_END_TIMER;
                        mAllSolved = 1;
                        return;
                    }
                    mState = LANE_BRIDGE_STATE_SETUP_THEN_PLAY;
                    break;
                default:
                    StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_NG, mTokens[tokenIndex].mX << 12);
                    mEndTimer = FRAMES_PER_SECOND;
                    mState = LANE_BRIDGE_STATE_END_TIMER;
                    mFailed = 1;
                    break;
            }
            return;
        }
        if (tokenY < -192 || tokenY >= 152) {
            mTokens[tokenIndex].mY++;
            continue;
        }
        if (mTokenInkIds[tokenIndex] <= 1) {
            mTokens[tokenIndex].mY = tokenY + 1;
            if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X)) {
                TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X);
            }
            continue;
        }
        s32 depthScaled = (tokenY + 212) * 500 / (mBottomY + 212);
        switch (mTokenDirections[tokenIndex]) {
            case LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y:
                if (mTokens[tokenIndex].mX == 33 || mTokens[tokenIndex].mX == 97 || mTokens[tokenIndex].mX == 161 ||
                    mTokens[tokenIndex].mX == 225) {
                    mTokens[tokenIndex].mX--;
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                    mTokenInkIds[tokenIndex] = 1;
                    StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, depthScaled,
                                             ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                } else if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y;
                }
                break;
            case LANE_BRIDGE_DIRECTION_MINUS_Y:
                if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_Y) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                }
                break;
            case LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y:
                if (mTokens[tokenIndex].mX == 31 || mTokens[tokenIndex].mX == 95 || mTokens[tokenIndex].mX == 159 ||
                    mTokens[tokenIndex].mX == 223) {
                    mTokens[tokenIndex].mX++;
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                    mTokenInkIds[tokenIndex] = 1;
                    StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, depthScaled,
                                             ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                } else if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y;
                }
                break;
            case LANE_BRIDGE_DIRECTION_MINUS_X:
                if (mTokens[tokenIndex].mX == 33 || mTokens[tokenIndex].mX == 97 || mTokens[tokenIndex].mX == 161 ||
                    mTokens[tokenIndex].mX == 225) {
                    mTokens[tokenIndex].mX--;
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                    mTokenInkIds[tokenIndex] = 1;
                    StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, depthScaled,
                                             ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                } else if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_Y)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_X;
                }
                break;
            case LANE_BRIDGE_DIRECTION_PLUS_X:
                if (mTokens[tokenIndex].mX == 31 || mTokens[tokenIndex].mX == 95 || mTokens[tokenIndex].mX == 159 ||
                    mTokens[tokenIndex].mX == 223) {
                    mTokens[tokenIndex].mX++;
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                    mTokenInkIds[tokenIndex] = 1;
                    StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, depthScaled,
                                             ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                } else if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_Y)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_MINUS_X;
                }
                break;
            case LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y:
                if (mTokens[tokenIndex].mX == 33 || mTokens[tokenIndex].mX == 97 || mTokens[tokenIndex].mX == 161 ||
                    mTokens[tokenIndex].mX == 225) {
                    mTokens[tokenIndex].mX--;
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                    mTokenInkIds[tokenIndex] = 1;
                    StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, depthScaled,
                                             ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                } else if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y;
                }
                break;
            case LANE_BRIDGE_DIRECTION_PLUS_Y:
                if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_Y) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X) &&
                    !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_MINUS_Y;
                }
                break;
            case LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y:
                if (mTokens[tokenIndex].mX == 31 || mTokens[tokenIndex].mX == 95 || mTokens[tokenIndex].mX == 159 ||
                    mTokens[tokenIndex].mX == 223) {
                    mTokens[tokenIndex].mX++;
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_PLUS_Y;
                    mTokenInkIds[tokenIndex] = 1;
                    StartSoundAndSetupTracks(NCS_SE_MGS_TURN2, 6, 0, depthScaled,
                                             ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
                } else if (!TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y) &&
                           !TryStepToken(tokenIndex, LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y)) {
                    mTokenDirections[tokenIndex] = LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y;
                }
                break;
        }
    }
}

BOOL LaneBridgeScene::TryStepToken(s32 tokenIndex, s32 direction) {
    s32 cellX = mTokens[tokenIndex].mX;
    s32 cellY = mTokens[tokenIndex].mY + 192;
    switch (direction) {
        case LANE_BRIDGE_DIRECTION_MINUS_X_MINUS_Y:
            cellX--;
            cellY--;
            break;
        case LANE_BRIDGE_DIRECTION_MINUS_Y:
            cellY--;
            break;
        case LANE_BRIDGE_DIRECTION_PLUS_X_MINUS_Y:
            cellX++;
            cellY--;
            break;
        case LANE_BRIDGE_DIRECTION_MINUS_X:
            cellX--;
            break;
        case LANE_BRIDGE_DIRECTION_PLUS_X:
            cellX++;
            break;
        case LANE_BRIDGE_DIRECTION_MINUS_X_PLUS_Y:
            cellX--;
            cellY++;
            break;
        case LANE_BRIDGE_DIRECTION_PLUS_Y:
            cellY++;
            break;
        case LANE_BRIDGE_DIRECTION_PLUS_X_PLUS_Y:
            cellX++;
            cellY++;
            break;
        default:
            return FALSE;
    }
    if (mTokenInkIds[tokenIndex] >= 2) {
        if (mInkMap[cellX][cellY] != mTokenInkIds[tokenIndex]) {
            return FALSE;
        }
        mTokenDirections[tokenIndex] = direction;
        mTokens[tokenIndex].mX = cellX;
        mTokens[tokenIndex].mY = cellY - 192;
        return TRUE;
    }
    if (mInkMap[cellX][cellY] >= 2) {
        mTokenDirections[tokenIndex] = direction;
        mTokenInkIds[tokenIndex] = mInkMap[cellX][cellY];
        mTokens[tokenIndex].mX = cellX;
        mTokens[tokenIndex].mY = cellY - 192;
        s32 soundPitch = 500 * (mTokens[tokenIndex].mY + 212) / (mBottomY + 212);
        StartSoundAndSetupTracks(NCS_SE_MGS_TURN1, 6, 0, soundPitch,
                                 ComputeSoundPanFromFixedX(mTokens[tokenIndex].mX << 12));
        return TRUE;
    }
    return FALSE;
}

BOOL LaneBridgeScene::DoesLineTouchInk(PlaneVector *firstPoint, PlaneVector *secondPoint) {
    mProbeTouchedInk = 0;
    mIsProbingLine = 1;
    mLastProbePoint.SetXY(firstPoint->mX, firstPoint->mY);
    DrawLine(firstPoint->mX, firstPoint->mY, secondPoint->mX, secondPoint->mY, mLineColor, 1);
    mIsProbingLine = 0;
    return mProbeTouchedInk;
}

void LaneBridgeScene::AdvanceBridgeDrawing() {
    if (mInkId >= 255) {
        return;
    }
    if (mUnk_36e1 == 1) {
        return;
    }
    u8 touchIndex = gTouchRecordIndex;
    s32 lastX = mLastTouchPoint.mX;
    s32 lastY = mLastTouchPoint.mY;
    if (gTouchRecords[touchIndex].mDown != 0) {
        s32 touchX = gTouchRecords[touchIndex].mX;
        s32 touchY = gTouchRecords[touchIndex].mY;
        if (touchX < 0) {
            return;
        }
        if (touchX >= 256) {
            return;
        }
        if (touchY < 0) {
            return;
        }
        if (touchY >= mBottomY) {
            return;
        }
        if (mIsTouchInSpeedZone != 0) {
            return;
        }
        mLastTouchPoint.mX = touchX;
        mLastTouchPoint.mY = touchY;
        if (mStrokeStart.mX == -1 || mStrokeStart.mY == -1) {
            mStrokeStart.mX = touchX;
            mStrokeStart.mY = touchY;
            StartSoundWithPanFromFixedX(NCS_SE_MGT_AMIDA_DRAW, mStrokeStart.mX << 12);
        }
        if (lastX == -1 && lastY == -1) {
            return;
        }
        if (lastX == mLastTouchPoint.mX && lastY == mLastTouchPoint.mY) {
            mIsTouchStill = 1;
            return;
        }
        DrawLine(lastX, lastY, mLastTouchPoint.mX, mLastTouchPoint.mY, mLineColor, 1);
        if (mIsTouchStill == 1) {
            mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, 109, 4, 0, 0,
                                                                ComputeSoundPanFromFixedX(mLastTouchPoint.mX << 12), 0);
        } else {
            mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, 108, 4, 0, 0,
                                                                ComputeSoundPanFromFixedX(mLastTouchPoint.mX << 12), 0);
        }
        return;
    } else if (IsTouchRecordUpAndChanged(&gTouchRecords[touchIndex])) {
        if (mStrokeStart.mX != -1 && mStrokeStart.mY != -1 && lastX != -1 && lastY != -1) {
            if (mHasBridgeFirst == 0) {
                if (ComputeAbsoluteInt(lastX - mStrokeStart.mX) >= 16 ||
                    ComputeAbsoluteInt(lastY - mStrokeStart.mY) >= 16) {
                    if (lastX >= 33 && lastX <= 63) {
                        if (mStrokeStart.mX >= 65 && mStrokeStart.mX <= 95) {
                            mBridgeFirstPoint.mX = 96;
                            mBridgeFirstPoint.mY = mStrokeStart.mY;
                            mBridgeSecondPoint.mX = 32;
                            mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                        }
                    } else if (lastX >= 65 && lastX <= 95) {
                        if (mStrokeStart.mX >= 33 && mStrokeStart.mX <= 63) {
                            mBridgeFirstPoint.mX = 32;
                            mBridgeFirstPoint.mY = mStrokeStart.mY;
                            mBridgeSecondPoint.mX = 96;
                            mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                        }
                    } else if (lastX >= 97 && lastX <= 127) {
                        if (mStrokeStart.mX >= 129 && mStrokeStart.mX <= 159) {
                            mBridgeFirstPoint.mX = 160;
                            mBridgeFirstPoint.mY = mStrokeStart.mY;
                            mBridgeSecondPoint.mX = 96;
                            mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                        }
                    } else if (lastX >= 129 && lastX <= 159) {
                        if (mStrokeStart.mX >= 97 && mStrokeStart.mX <= 127) {
                            mBridgeFirstPoint.mX = 96;
                            mBridgeFirstPoint.mY = mStrokeStart.mY;
                            mBridgeSecondPoint.mX = 160;
                            mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                        }
                    } else if (lastX >= 161 && lastX <= 191) {
                        if (mStrokeStart.mX >= 193 && mStrokeStart.mX <= 223) {
                            mBridgeFirstPoint.mX = 224;
                            mBridgeFirstPoint.mY = mStrokeStart.mY;
                            mBridgeSecondPoint.mX = 160;
                            mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                        }
                    } else if (lastX >= 193 && lastX <= 223) {
                        if (mStrokeStart.mX >= 161 && mStrokeStart.mX <= 191) {
                            mBridgeFirstPoint.mX = 160;
                            mBridgeFirstPoint.mY = mStrokeStart.mY;
                            mBridgeSecondPoint.mX = 224;
                            mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                        }
                    }
                    if (mBridgeFirstPoint.mX >= 0) {
                        if (mBridgeSecondPoint.mX >= 0) {
                            if (IsLineClearOfInk(this, &mBridgeFirstPoint, &mBridgeSecondPoint)) {
                                mHasBridgeFirst = 1;
                                mHasBridgeSecond = 1;
                            }
                        }
                    }
                }
            } else if (mHasBridgeSecond == 0) {
                s32 i = mBridgeFirstPoint.mX;
                s32 lastDistance = ComputeAbsoluteInt(lastX - i);
                s32 startDistance = ComputeAbsoluteInt(mStrokeStart.mX - i);
                if (lastDistance >= startDistance) {
                    if (ComputeAbsoluteInt(lastX - i) >= 32) {
                        if (lastX < i) {
                            mBridgeSecondPoint.mX = i - 64;
                        } else {
                            mBridgeSecondPoint.mX = i + 64;
                        }
                        mBridgeFirstPoint.mY = mBridgeSecondPoint.mY;
                        mBridgeSecondPoint.mY = mLastTouchPoint.mY;
                    }
                } else {
                    if (ComputeAbsoluteInt(mStrokeStart.mX - i) >= 32) {
                        if (mStrokeStart.mX < i) {
                            mBridgeSecondPoint.mX = i - 64;
                        } else {
                            mBridgeSecondPoint.mX = i + 64;
                        }
                        mBridgeSecondPoint.mY = mStrokeStart.mY;
                    }
                }
                if (mBridgeFirstPoint.mX >= 0 && mBridgeSecondPoint.mX >= 0) {
                    if (IsLineClearOfInk(this, &mBridgeFirstPoint, &mBridgeSecondPoint)) {
                        mHasBridgeSecond = 1;
                    }
                }
            }
        }
        if (mHasBridgeFirst == 0 || mHasBridgeSecond == 0) {
            if (mIsTouchInSpeedZone == 0 && mUnk_36e1 == 0) {
                StartSound(NCS_SE_SYS_BUZZER);
            }
            CancelStroke();
            mBridgeFirstPoint.mX = -1;
            mBridgeFirstPoint.mY = -1;
            mBridgeSecondPoint.mX = -1;
            mBridgeSecondPoint.mY = -1;
            return;
        }
        if (mBridgeSecondPoint.mX == mBridgeFirstPoint.mX) {
            RestoreBg0Chars();
            for (s32 column = 0; column < 256; column++) {
                for (s32 row = 0; row < 344; row++) {
                    mStrokeMap[column][row] = 0;
                }
            }
        } else {
            PlaneVector trimmedFirst;
            PlaneVector trimmedSecond;
            trimmedFirst.mX = mBridgeFirstPoint.mX;
            trimmedFirst.mY = mBridgeFirstPoint.mY;
            trimmedSecond.mX = mBridgeSecondPoint.mX;
            trimmedSecond.mY = mBridgeSecondPoint.mY;
            if (trimmedFirst.mX < trimmedSecond.mX) {
                trimmedFirst.mX += 2;
                trimmedSecond.mX -= 2;
            } else {
                trimmedFirst.mX -= 2;
                trimmedSecond.mX += 2;
            }
            if (IsLineTouchingInk(this, &trimmedFirst, &trimmedSecond)) {
                if (mIsTouchInSpeedZone == 0 && mUnk_36e1 == 0) {
                    StartSound(NCS_SE_SYS_BUZZER);
                }
                CancelStroke();
                mBridgeFirstPoint.mX = -1;
                mBridgeFirstPoint.mY = -1;
                mBridgeSecondPoint.mX = -1;
                mBridgeSecondPoint.mY = -1;
                return;
            }
            u8 neighbourInk;
            if (mBridgeFirstPoint.mX < mBridgeSecondPoint.mX) {
                neighbourInk = (mInkMap[mBridgeSecondPoint.mX] + mBridgeSecondPoint.mY)[536];
                if (neighbourInk == 0) {
                    neighbourInk = (mInkMap[mBridgeFirstPoint.mX] + mBridgeFirstPoint.mY)[-152];
                }
            } else {
                neighbourInk = (mInkMap[mBridgeSecondPoint.mX] + mBridgeSecondPoint.mY)[-152];
                if (neighbourInk == 0) {
                    neighbourInk = (mInkMap[mBridgeFirstPoint.mX] + mBridgeFirstPoint.mY)[536];
                }
            }
            if (neighbourInk == 0) {
                CancelStroke();
                mIsWritingInk = 1;
                DrawLine(trimmedFirst.mX, trimmedFirst.mY, trimmedSecond.mX, trimmedSecond.mY, mLineColor, 1);
                if (trimmedFirst.mX < trimmedSecond.mX) {
                    DrawLine(trimmedFirst.mX - 1, trimmedFirst.mY, trimmedFirst.mX - 1, trimmedFirst.mY, mLineColor, 1);
                    DrawLine(trimmedSecond.mX + 1, trimmedSecond.mY, trimmedSecond.mX + 1, trimmedSecond.mY, mLineColor,
                             1);
                } else {
                    DrawLine(trimmedFirst.mX + 1, trimmedFirst.mY, trimmedFirst.mX + 1, trimmedFirst.mY, mLineColor, 1);
                    DrawLine(trimmedSecond.mX - 1, trimmedSecond.mY, trimmedSecond.mX - 1, trimmedSecond.mY, mLineColor,
                             1);
                }
                mIsWritingInk = 0;
                SaveBg0Chars();
                mInkId++;
                StartSound2(NCS_SE_MGT_AMIDA_LINE);
            } else {
                if (mIsTouchInSpeedZone == 0 && mUnk_36e1 == 0) {
                    StartSound(NCS_SE_SYS_BUZZER);
                }
                CancelStroke();
                mBridgeFirstPoint.mX = -1;
                mBridgeFirstPoint.mY = -1;
                mBridgeSecondPoint.mX = -1;
                mBridgeSecondPoint.mY = -1;
                return;
            }
        }
    }
    mLastTouchPoint.mX = -1;
    mLastTouchPoint.mY = -1;
    mStrokeStart.mX = -1;
    mStrokeStart.mY = -1;
    mHasBridgeFirst = 0;
    mHasBridgeSecond = 0;
    mIsTouchStill = 0;
}

void LaneBridgeScene::RefreshSpeedUpFromTouch() {
    BOOL isNewTouch = FALSE;
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        if (gTouchRecords[gTouchRecordIndex].mDownChanged != 0) {
            isNewTouch = TRUE;
        }
    }
    if (isNewTouch != FALSE) {
        mIsTouchInSpeedZone = 0;
        mSpeedUpHoldFrames = 0;
    }
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        s32 touchX = gTouchRecords[gTouchRecordIndex].mX;
        s32 touchY = gTouchRecords[gTouchRecordIndex].mY;
        if ((touchX >= 0 && touchX < 16 && touchY >= 64 && touchY < 128) ||
            (touchX >= 240 && touchX < 256 && touchY >= 64 && touchY < 128)) {
            if (mSpeedUpHoldFrames < 5) {
                mSpeedUpHoldFrames++;
                mIsSpeedUp = 0;
            } else {
                mIsSpeedUp = 1;
            }
            mIsTouchInSpeedZone = 1;
        } else {
            mIsSpeedUp = 0;
            mIsTouchInSpeedZone = 0;
            mSpeedUpHoldFrames = 0;
        }
    } else {
        mIsSpeedUp = 0;
        mSpeedUpHoldFrames = 0;
    }
}

void LaneBridgeScene::StampLinePoint(s32 column, s32 row, s32 color, s32 size) {
    s32 lastProbeXPlusOne;
    if (mIsProbingLine == 1) {
        if (mInkMap[column][row + 192] >= 3) {
            mProbeTouchedInk = 1;
        }
        s32 lastProbeX = mLastProbePoint.mX;
        if (column != lastProbeX || row != mLastProbePoint.mY) {
            s32 lastProbeXMinusOne = lastProbeX - 1;
            if (column == lastProbeXMinusOne && row == mLastProbePoint.mY - 1) {
                if (mInkMap[column + 1][row + 192] >= 3) {
                    mProbeTouchedInk = 1;
                } else if (mInkMap[column][row + 193] >= 3) {
                    mProbeTouchedInk = 1;
                }
            } else {
                lastProbeXPlusOne = lastProbeX + 1;
                lastProbeXPlusOne = (s32) lastProbeXPlusOne;
                if (column == lastProbeXPlusOne && row == mLastProbePoint.mY - 1) {
                    if (mInkMap[column - 1][row + 192] >= 3) {
                        mProbeTouchedInk = 1;
                    } else if (mInkMap[column][row + 193] >= 3) {
                        mProbeTouchedInk = 1;
                    }
                } else if (column == lastProbeXMinusOne && row == mLastProbePoint.mY + 1) {
                    if (mInkMap[column + 1][row + 192] >= 3) {
                        mProbeTouchedInk = 1;
                    } else if (mInkMap[column][row + 191] >= 3) {
                        mProbeTouchedInk = 1;
                    }
                } else if (column == lastProbeXPlusOne && row == mLastProbePoint.mY + 1) {
                    if (mInkMap[column - 1][row + 192] >= 3) {
                        mProbeTouchedInk = 1;
                    } else if (mInkMap[column][row + 191] >= 3) {
                        mProbeTouchedInk = 1;
                    }
                }
            }
        }
        mLastProbePoint.mX = column;
        mLastProbePoint.mY = row;
        return;
    }
    if (mIsWritingInk == 1) {
        Scene::StampLinePoint(column, row, color, 4);
        if (column < 0 || column >= 256 || row < -192 || row >= 152) {
            return;
        }
        mInkMap[column][row + 192] = mInkId;
        return;
    }
    if (mHasBridgeSecond == 1) {
        Scene::StampLinePoint(column, row, color, 2);
        return;
    }
    s32 mapRow = row + 192;
    if (mIsDrawingLayout != 0) {
        Scene::StampLinePoint(column, row, color, 4);
        if (column >= 0 && column < 256 && mapRow >= 0 && mapRow < 344) {
            mInkMap[column][mapRow] = mInkId;
        }
    } else {
        if (column < 0 || column >= 256 || mapRow < 0 || mapRow >= 344) {
            Scene::StampLinePoint(column, row, color, 4);
            return;
        }
        if (column == 32 || column == 96 || column == 160 || column == 224) {
            if (mHasBridgeFirst == 0) {
                mHasBridgeFirst = 1;
                mBridgeFirstPoint.mX = column;
                mBridgeFirstPoint.mY = row;
                mBridgeSecondPoint.mX = column;
                mBridgeSecondPoint.mY = row;
                return;
            }
            if (mHasBridgeSecond != 0) {
                return;
            }
            if (column == mBridgeFirstPoint.mX) {
                mBridgeSecondPoint.mY = row;
            } else {
                mHasBridgeSecond = 1;
                mBridgeSecondPoint.mX = column;
                mBridgeSecondPoint.mY = row;
            }
            return;
        }
        if (mHasBridgeFirst == 0) {
            Scene::StampLinePoint(column, row, color, 2);
            return;
        }
        u8 strokeMapValue = mStrokeMap[column][mapRow];
        u8 inkMapValue;
        if (strokeMapValue != 0 && mInkId != strokeMapValue ||
            (inkMapValue = mInkMap[column][mapRow]) != 0 && mInkId != inkMapValue) {
            mHasBridgeFirst = 0;
            mHasBridgeSecond = 1;
            return;
        }
    }
    Scene::StampLinePoint(column, row, color, 2);
    mStrokeMap[column][mapRow] = mInkId;
}

void LaneBridgeScene::CancelStroke() {
    for (s32 column = 0; column < 256; column++) {
        for (s32 row = 0; row < 344; row++) {
            if (mStrokeMap[column][row] != 0) {
                mStrokeMap[column][row] = 0;
            }
        }
    }
    RestoreBg0Chars();
    mHasBridgeFirst = 0;
}

void LaneBridgeScene::SetupCorrectLanes(s32 correctCount) {
    if (correctCount > 4) {
        correctCount = 4;
    }
    s32 index;
    for (index = 0; index < correctCount; index++) {
        mCorrectLanes[index] = 1;
    }
    for (; correctCount < 4; correctCount++) {
        mCorrectLanes[correctCount] = 0;
    }
    for (s32 i = 0; i < 4; i++) {
        s32 swapIndex = (AdvanceRandomState(&gTickSeededRandomState.mStateWord) >> 16 & 0x7fff) * 4 >> 15;
        s32 laneValue = mCorrectLanes[i];
        mCorrectLanes[i] = mCorrectLanes[swapIndex];
        mCorrectLanes[swapIndex] = laneValue;
    }
}

void LaneBridgeScene::SetupAfterCreateGate() {}

BOOL LaneBridgeScene::func_v37() {
    return (mCreationParam & 0xff) == 1;
}

LaneBridgeParticle::~LaneBridgeParticle() {}

