#include "ov128/ribbon_scene.h"
#include "main/course_table.h"
#include "ov130/mgvs_sound_ids.h"
#include "autoload_2/sine_table.h"
#include "ov128/common.h"
#include "types.h"
#include "ov128/roamer_trap_scene.h"
#include "ov128/roamer_start_kind_by_pattern.h"
#include "ov128/ribbon_scene_side_blink_oam_entries.h"
#include "ov128/ribbon.h"
#include "ov128/ribbon_set.h"
#include "ov128/ribbon_character.h"
#include "ov128/jump_scene.h"
#include "ov128/find_scene.h"
#include "ov128/chain.h"
#include "ov128/dasher_image_entries.h"
#include "ov128/roamer_trap_scene_dasher_end_pose_images.h"
#include "ov128/grid_scene.h"
#include "autoload_2/vector.h"
#include "ov127/upper_entry_records.h"
#include "ov127/fall_out_marker_indicator_entries.h"
#include "ov127/fall_outs_remaining_entries.h"
#include "ov128/shot_scene_catchers.h"
#include "main/touch_record.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/s16_point_xy.h"
#include "main/sub_screen_animation.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/file_loading.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov127/fall_marker.h"
#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "registers.h"
#include "background_pointer_getters.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "fixed_vector_math_3.h"
#include "ov128/oam_source_entries.h"
#include "fixed12.h"
#include "timing.h"

static inline s32 MultiplyFx32Rounded(s32 multiplicand, s32 multiplier) {
    return ((s64) multiplicand * multiplier + 0x800) >> 12;
}

Process *CreateRibbonScene(void) {
    return new RibbonScene();
}

s32 gObjectFadeLatch = 1;
const u16 gDrawingBgColors[16] = {0, 0, 32767};
const s32 gSideImageY[2] = {-48, 120};

void RibbonScene::LoadBgAndObjGraphics() {
    void *bg2CharData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_BG_TRAMPOLINE_NCG_BIN);
    void *bg2ScreenData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MG_BG_TRAMPOLINE_NSC_BIN);
    void *bgPaletteData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_BG_TRAMPOLINE_NCL_BIN);
    void *objCharData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_US_D_2D_MGVS_TRAMPOLINE_NCG_BIN);
    void *objPaletteData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_TRAMPOLINE_NCL_BIN);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x9110;
    reg_G2_BG2CNT &= ~0x40;
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x4000);
    UncompressToHalfwords(bg2CharData, BG2_CHAR_U8() + 0x4c00);
    UncompressToHalfwords(bg2ScreenData, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(bgPaletteData, 288, 224);
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1318;
    reg_G2_BG3CNT &= ~0x40;
    UncompressToHalfwords(objCharData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteData, 0, 96);
    FreeBlockIfNotNull(bg2CharData);
    FreeBlockIfNotNull(bg2ScreenData);
    FreeBlockIfNotNull(bgPaletteData);
    FreeBlockIfNotNull(objCharData);
    FreeBlockIfNotNull(objPaletteData);
    InitDrawingBg(3);
}

s32 RibbonScene::TryInitOnCreate() {
    mScrollY = 32;
    mTargetScrollY = mScrollY;
    LoadBgAndObjGraphics();
    gMainDispcntFlags = 29;
    G3X_SetFog(0, 0, 2, 4096);
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    s32 cameraZ = FX_Div(0xc0000, FX_SinCosTable_[0x100]);
    mCameras[0].mCamTarget.x = 0;
    mCameras[0].mCamTarget.y = -0x64000;
    mCameras[0].mCamTarget.z = 0;
    mCameras[0].mCamPos.x = 0;
    mCameras[0].mCamPos.y = 0;
    mCameras[0].mCamPos.z = cameraZ;
    mCameras[0].mFovAngle = 1024;
    mCameras[0].RefreshMatrices();
    mCameras[1].mCamTarget.x = 0;
    mCameras[1].mCamTarget.y = 0x82000;
    mCameras[1].mCamTarget.z = 0;
    mCameras[1].mCamPos.x = 0;
    mCameras[1].mCamPos.y = 0;
    mCameras[1].mCamPos.z = cameraZ;
    mCameras[1].mFovAngle = 1024;
    mCameras[1].RefreshMatrices();
    if (mSlots->TryInitArray(4) == 0) {
        return 0;
    }
    mStackedPopups->SetupPool(5);
    UploadRibbonTexture();
    SetScreenGap(16);
    ResetForStartCode(-1);
    return 1;
}

inline RibbonScene::RibbonScene() {
    mSideBlink.ClearActiveAndShown2();
}

void RibbonScene::ResetForStartCode(s32 startCode) {
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 62, 16, 16);
    mSwipeStartPos.mPosX = gZeroPoint.x;
    mSwipeStartPos.mPosY = gZeroPoint.y;
    mTouchPos.mPosX = gZeroPoint.x;
    mTouchPos.mPosY = gZeroPoint.y;
    UnblockSideSwap();
    mRoundIndex = 0;
    if ((u32) mRoundIndex > 9998) {
        mRoundIndex = 9998;
    }
    s32 roundInCycle = mRoundIndex % 5;
    s32 roundBlend = (roundInCycle << 12) / 4;
    mScrollY = (s32) (((s64) (4096 - roundBlend) * 32 + 0x800) >> 12) + MUL_FIXED12_ROUNDED(roundBlend, 80);
    mTargetScrollY = mScrollY;
    mJitterRemaining = 0;
    ResetArrayAndSpeeds(mRoundIndex, mScrollY);
    ClearRibbonStatusesExceptLast(mRoundIndex);
    ClearStackedPopups();
    ResetFallMarkers(0, gFallOutMarkerImages);
    mSideBlink.ClearActiveAndShown();
    mTouchEnabled = 0;
    mIsFinished = 0;
    mSideSwapRemaining = (AdvanceRandomAndSetCallerShifted() * 720 >> 12) + 720;
    mBlinkRemaining = 0;
    mBlinkFlag = 1;
    mFirstImageOffsetX = 0;
    mSecondImageOffsetX = 0;
    SetSide(0);
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0x6000);
    EnterScriptedSwipe();
}

BOOL RibbonScene::TryAllowSceneFinish(s32 callerState) {
    ResetFallMarkers(0, gFallOutMarkerImages);
    return TRUE;
}

void RibbonScene::EnterScriptedSwipe() {
    mTimer = 90;
    mSwipeStartPos.mPosX = gScriptedSwipeStartX[0];
    mSwipeStartPos.mPosY = gScriptedSwipeY[0];
    mTouchPos.mPosX = gScriptedSwipeStartX[0];
    mTouchPos.mPosY = gScriptedSwipeY[0];
    mPlayingSoundId = 0;
    mHandlerFunc = &RibbonScene::AdvanceScriptedSwipe;
}

void RibbonScene::AdvanceScriptedSwipe() {
    AdvanceRibbons();
    mTimer--;
    if (mTimer == 0) {
        if (mBlinkCycles == 0) {
            mIsEntryEnabled = 1;
            mBlinkCycles = 1;
            mEntryBlinkFrames = 0;
        }
        MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0x6000);
        SetupFixedRibbon();
        StartSoundWithPanFromFixedX(NCS_SE_MGS_TRPOL2, 0x8000);
        EnterSlotsSideSwapAndEnd();
        return;
    }
    s32 remainingRatio = FX_Div(mTimer << 12, 368640);
    TouchPoint prevPoint = mTouchPos;
    s32 blendedColumn = gScriptedSwipeStartX[0] * remainingRatio + gScriptedSwipeEndX[0] * (4096 - remainingRatio);
    mTouchPos.mPosX = blendedColumn >> 12;
    mTouchPos.mPosY = gScriptedSwipeY[0];
    mTouchPos.mPosY += (AdvanceRandomAndSetCallerShifted() - 2048) * 4 >> 12;
    DrawLine(prevPoint.mPosX, prevPoint.mPosY, mTouchPos.mPosX, mTouchPos.mPosY, 2, 12);
    mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, 319, 2, 0,
                                                        ComputeSoundPanFromFixedX(blendedColumn), 0, 0);
}

void RibbonScene::EnterSlotsSideSwapAndEnd() {
    mTimer = FRAMES_PER_SECOND / 2;
    mTouchEnabled = 1;
    mSideBlink.StartBlink(mSide);
    mPlayingSoundId = 0;
    StartSound2(NCS_SE_MGS_GOLDOR);
    mHandlerFunc = &RibbonScene::AdvanceSlotsSideSwapAndEnd;
}

void RibbonScene::AdvanceScrollTargetAndJitter() {
    s32 valueTens = gOffscreenCount / 10;
    s32 prevTens = mRoundIndex;
    RefreshHeightByRow(mScrollY);
    RefreshSpeedsFromSquared((valueTens << 8) + 4096);
    if (prevTens != valueTens) {
        mRoundIndex = valueTens;
        if ((u32) mRoundIndex > 9998) {
            mRoundIndex = 9998;
        }
        if (mTargetScrollY < 80) {
            mJitterRemaining = 120;
            StartSound2(NCS_SE_MGS_TGRNDUP);
        }
    }
    if (ApproachTargetValue(&mJitterRemaining, 0, 1)) {
        if (mScrollY == mTargetScrollY) {
            mTargetScrollY = valueTens * 8 + 32;
            s32 cappedTarget = mTargetScrollY;
            if (cappedTarget > 80) {
                cappedTarget = 80;
            }
            mTargetScrollY = cappedTarget;
        }
        ApproachTargetValue(&mScrollY, mTargetScrollY, 2);
        mJitterY = 0;
        return;
    }
    mJitterY = (mJitterRemaining & 2) >> 1;
}

void RibbonScene::AdvanceSlotsSideSwapAndEnd() {
    s32 prevValue = gOffscreenCount;
    s32 i;
    AdvanceRibbons();
    AdvanceArray();
    if (gOffscreenCount > prevValue) {
        if (gOffscreenCount == 3) {
            mIsEntryEnabled = 0;
        }
    }
    AdvanceScrollTargetAndJitter();
    if (gFallOutsRemaining == 0) {
        mTouchEnabled = 0;
        EnterEndTimer();
    } else if (ApproachTargetValue(&mTimer, 0, 1)) {
        if (gOffscreenCount >= 5 || gActiveCount < 3) {
            for (i = 0; i < 4; i++) {
                if (mSlots[i].IsAtStart()) {
                    mSlots[i].StartMoveRight();
                    break;
                }
            }
        }
        mTimer = 6 * FRAMES_PER_SECOND;
        s32 timerReduction = gOffscreenCount * 2;
        if (timerReduction > 180) {
            timerReduction = 180;
        }
        mTimer -= timerReduction;
    }
    if (gSideSwapBlocked == 0 && ApproachTargetValueHalfword(&mSideSwapRemaining, 0, 1)) {
        if (GetSide() != 0) {
            SetSide(0);
            mSideBlink.StartBlink(mSide);
        } else {
            SetSide(1);
            mSideBlink.StartBlink(mSide);
        }
        StartSound2(NCS_SE_MGS_GOLDOR);
        mSideSwapRemaining = ((AdvanceRandomAndSetCallerShifted() * 720) >> 12) + 720;
        mBlinkRemaining = 0;
        mBlinkFlag = 1;
    }
    if (mSideSwapRemaining <= 60 && ApproachTargetValueHalfword(&mBlinkRemaining, 0, 1)) {
        mBlinkRemaining = 10;
        if (mBlinkFlag != 0) {
            mBlinkFlag = 0;
        } else {
            mBlinkFlag = 1;
        }
    }
    if (mSide != 0) {
        ApproachTargetValue(&mFirstImageOffsetX, 0, 1);
        ApproachTargetValue(&mSecondImageOffsetX, 32, 1);
        return;
    }
    ApproachTargetValue(&mFirstImageOffsetX, 32, 1);
    ApproachTargetValue(&mSecondImageOffsetX, 0, 1);
}

void RibbonScene::EnterEndTimer() {
    StartArrayLaunchUp();
    mTimer = 90;
    mHandlerFunc = &RibbonScene::AdvanceEndTimerThenTimerOrTouch;
}

void RibbonScene::AdvanceEndTimerThenTimerOrTouch() {
    AdvanceArray();
    if (ApproachTargetValue(&mTimer, 0, 1) == 0) {
        return;
    }
    if (IsEveryArrayEntryAtStart() == 0) {
        return;
    }
    StartStateAndClearRevealIfLive(18);
    mIsEntryEnabled = 0;
    mTimer = 3 * FRAMES_PER_SECOND;
    mHandlerFunc = &RibbonScene::AdvanceUntilTimerOrTouch;
}

void RibbonScene::AdvanceUntilTimerOrTouch() {
    ApproachTargetValue(&mTimer, 0, 1);
    if (mTimer >= 2 * FRAMES_PER_SECOND) {
        return;
    }
    if (mTimer != 0) {
        BOOL isNewTouch = FALSE;
        if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
            if (gTouchRecords[gTouchRecordIndex].mDownChanged != 0) {
                isNewTouch = TRUE;
            }
        }
        if (isNewTouch == FALSE) {
            return;
        }
    }
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0x6000);
    mIsFinished = 1;
    mHandlerFunc = &RibbonScene::NopHandler;
}

void RibbonScene::NopHandler() {}

s16 RibbonScene::GetSide() {
    return mSide;
}

void RibbonScene::SetSide(s16 side) {
    gOffscreenRow = side;
    mSide = side;
}

void RibbonScene::BlockSideSwap() {
    gSideSwapBlocked = 1;
}

void RibbonScene::UnblockSideSwap() {
    gSideSwapBlocked = 0;
}

void RibbonScene::AdvanceSwipe() {
    if (mTouchEnabled == 0) {
        mIsSwiping = 0;
        return;
    }
    BOOL isNewTouch = FALSE;
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        if (gTouchRecords[gTouchRecordIndex].mDownChanged != 0) {
            isNewTouch = TRUE;
        }
    }
    if (isNewTouch != FALSE) {
        mTouchPos.mPosX = gTouchRecords[gTouchRecordIndex].mX;
        mSwipeStartPos.mPosX = mTouchPos.mPosX;
        mTouchPos.mPosY = gTouchRecords[gTouchRecordIndex].mY;
        mSwipeStartPos.mPosY = mTouchPos.mPosY;
        mIsSwiping = 1;
        mPlayingSoundId = 0;
    }
    if (mIsSwiping != 1) {
        return;
    }
    if (gTouchRecords[gTouchRecordIndex].mDown != 0) {
        DrawLine(mTouchPos.mPosX, mTouchPos.mPosY, gTouchRecords[gTouchRecordIndex].mX,
                 gTouchRecords[gTouchRecordIndex].mY, 2, 4);
        mTouchPos.mPosX = gTouchRecords[gTouchRecordIndex].mX;
        mTouchPos.mPosY = gTouchRecords[gTouchRecordIndex].mY;
        mPlayingSoundId = StartOrRenewEntryIdAndSetupTracks(mPlayingSoundId, 1, 319, 2, 0,
                                                            ComputeSoundPanFromFixedX(mTouchPos.mPosX << 12), 0, 0);
        return;
    }
    s32 isTouchEnded =
        gTouchRecords[gTouchRecordIndex].mDown == 0 && gTouchRecords[gTouchRecordIndex].mDownChanged != 0;
    if (isTouchEnded != 0) {
        mSwipeFinished = 1;
    }
}

s32 RibbonScene::AdvanceOnExecute() {
    s32 previousOffscreenCount = gOffscreenCount;
    AdvanceStackedPopups();
    (this->*mHandlerFunc)();
    AdvanceSwipe();
    mSideBlink.AdvanceBlink();
    if (previousOffscreenCount != gOffscreenCount) {
        SetLatestValueAndBeatBestIfLive(gOffscreenCount);
    }
    return 1;
}

s32 RibbonScene::DrawObject() {
    mSideBlink.DrawBlink(mScrollY);
    DrawStackedPopups();
    if (gCurrentCameraIndex == 1) {
        s32 fallOutsRemaining = gFallOutsRemaining;
        s32 y;
        s32 i;
        for (y = 110, i = 0; i < 3; i++, y += 18) {
            if (i >= fallOutsRemaining) {
                DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[1], y, 12, NULL);
            } else {
                DrawEntriesOnUpper(gFallOutsRemainingEntries, y, 12, -1, -1);
            }
        }
    }
    DrawNumberAndEntry(gOffscreenCount, 4);
    s32 firstImageIndex = 1;
    s32 secondImageIndex = 1;
    if (mSide == 0) {
        if (mBlinkFlag != 0) {
            firstImageIndex = 0;
        }
    }
    if (mSide != 0) {
        if (mBlinkFlag != 0) {
            secondImageIndex = 0;
        }
    }
    s32 imageRow = gSideImageY[0] - (mScrollY + mJitterY);
    DrawEntriesOnBoth(gRibbonSceneOamEntry, mFirstImageOffsetX + 248, imageRow, -1, 2);
    DrawEntriesOnBoth(gRibbonSceneOamEntryTable[firstImageIndex], 240, imageRow - 32, -1, 2);
    imageRow = gSideImageY[1] - (mScrollY + mJitterY);
    DrawEntriesOnBoth(gRibbonSceneOamEntry, mSecondImageOffsetX + 248, imageRow, -1, 2);
    DrawEntriesOnBoth(gRibbonSceneOamEntryTable[secondImageIndex], 240, imageRow - 32, -1, 2);
    if (mIsFinished == 0) {
        WriteLightsAndDrawArrayAndMarkers();
        DrawRibbons();
    }
    return 1;
}

s32 RibbonScene::Release() {
    AddToTableIfLive();
    return 1;
}

BOOL RibbonScene::TryContinueVBlankWrite() {
    if (TwoCameraScene::TryContinueVBlankWrite() == 0) {
        return FALSE;
    }
    if (GetOpenCount() == 0) {
        if (gCurrentCameraIndex == 0) {
            gMainDispcntFlags &= ~8;
            SetMainBg2Scroll(0, mScrollY + mJitterY);
            reg_G2_BG2OFS = (mScrollY + mJitterY << 16) & 0x1ff0000;
        } else {
            gMainDispcntFlags |= 8;
            SetMainBg2Scroll(0, mScrollY + 192 + mJitterY + GetScreenGap());
            reg_G2_BG2OFS = (mScrollY + 192 + mJitterY + GetScreenGap() << 16) & 0x1ff0000;
        }
    }
    return TRUE;
}

s32 RibbonScene::UpdateOnVBlank() {
    return TwoCameraScene::UpdateOnVBlank() != 0;
}

BOOL RibbonScene::TryContinueFrameStart() {
    if (ValueTableScene::TryContinueFrameStart() == 0) {
        return FALSE;
    }
    if (gLastSetObjectFade->IsFadeClear() != 0) {
        gObjectFadeLatch = 0;
    } else if (gLastSetObjectFade->IsFading() != 0) {
        gObjectFadeLatch = 1;
    }
    if (gObjectFadeLatch != 0) {
        return FALSE;
    }
    if (GetOpenCount() != 0) {
        return FALSE;
    }
    if (mSwipeFinished != 0) {
        if ((mSwipeStartPos.mPosX < 36 && mTouchPos.mPosX < 36) ||
            (mSwipeStartPos.mPosX > 212 && mTouchPos.mPosX > 212)) {
            StartSound(NCS_SE_SYS_BUZZER);
        } else {
            TouchPoint startPoint = mSwipeStartPos;
            TouchPoint endPoint = mTouchPos;
            if (TryAllocRibbonFromPoints(&startPoint, &endPoint) != NULL) {
                StartSoundWithPanFromFixedX(NCS_SE_MGS_TRPOL2, (mSwipeStartPos.mPosX + mTouchPos.mPosX) << 11);
            } else {
                StartSound(NCS_SE_SYS_BUZZER);
            }
        }
        MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0x6000);
        mIsSwiping = 0;
        mSwipeFinished = 0;
    }
    return TRUE;
}

void RibbonScene::InitDrawingBg(s32 bgIndex) {
    u16 screenEntry = 0x7000;
    u8 *screenPtr;
    u8 *charPtr;
    s32 i;
    mIsMainDrawn = 1;
    mDrawingBgIndex = bgIndex;
    switch (mDrawingBgIndex) {
        case 0:
            screenPtr = BG0_SCR_U8();
            charPtr = BG0_CHAR_U8();
            break;
        case 1:
            screenPtr = BG1_SCR_U8();
            charPtr = BG1_CHAR_U8();
            break;
        case 2:
            screenPtr = BG2_SCR_U8();
            charPtr = BG2_CHAR_U8();
            break;
        case 3:
            screenPtr = BG3_SCR_U8();
            charPtr = BG3_CHAR_U8();
            break;
        default:
            return;
    }
    for (i = 0; i < 768; i++) {
        MIi_CpuClear16(screenEntry, screenPtr, 2);
        screenEntry++;
        screenPtr += 2;
    }
    MIi_CpuClear16(0, charPtr, 0x6000);
    GX_LoadBGPltt(gDrawingBgColors, 224, 32);
}

void RibbonScene::StampLinePoint(s32 centerColumn, s32 centerRow, s32 color, s32 size) {
    s32 halfSize;
    s32 i;
    s32 x;
    s32 y;
    u32 *rowPtr;
    s32 j;
    u8 *charBase;
    halfSize = size / 2;
    for (i = 0; i < size; i++) {
        for (j = 0; j < size; j++) {
            x = centerColumn - halfSize + j;
            y = centerRow - halfSize + i;
            if (x >= 0 && x < 256 && y >= 0 && y < 192) {
                switch (mDrawingBgIndex) {
                    case 0:
                        charBase = BG0_CHAR_U8();
                        break;
                    case 1:
                        charBase = BG1_CHAR_U8();
                        break;
                    case 2:
                        charBase = BG2_CHAR_U8();
                        break;
                    case 3:
                        charBase = BG3_CHAR_U8();
                        break;
                    default:
                        return;
                }
                rowPtr = (u32 *) (charBase + (x / 8 + y / 8 * 32) * 32) + (y & 7);
                MIi_CpuCopy32(rowPtr, &gPixelRowScratch, 4);
                gPixelRowScratch = (gPixelRowScratch & (-1 ^ (15 << (x & 7) * 4))) | (color << (x & 7) * 4);
                MIi_CpuCopy32(&gPixelRowScratch, rowPtr, 4);
            }
        }
    }
}

void StackedNumberPopup::SetupPool(s32 popupCount) {
    gStackedPopups = this;
    gStackedPopupCount = popupCount;
}

void AddStackedPopup(s32 row, s32 number) {
    s32 i;
    for (i = gStackedPopupCount - 1; i >= 0; i--) {
        if (gStackedPopups[i].mIsActive == 0) {
            gStackedPopups[i].Start(row, number);
            return;
        }
    }
}

void ClearStackedPopups(void) {
    s32 i;
    for (i = 0; i < gStackedPopupCount; i++) {
        gStackedPopups[i].mIsActive = 0;
    }
    gActiveStackedPopupHead = NULL;
}

void AdvanceStackedPopups(void) {
    s32 i;
    for (i = 0; i < gStackedPopupCount; i++) {
        gStackedPopups[i].Advance();
    }
}

void DrawStackedPopups(void) {
    StackedNumberPopup *node = gActiveStackedPopupHead;
    if (node == NULL) {
        return;
    }
    do {
        node->Draw();
        node = node->mNext;
    } while (node != NULL);
}

void StackedNumberPopup::AddToActiveList() {
    mNext = gActiveStackedPopupHead;
    gActiveStackedPopupHead = this;
    StackedNumberPopup *olderPopup = mNext;
    s32 targetRow = mPos.mY - 65536;
    if (olderPopup == NULL) {
        return;
    }
    do {
        olderPopup->mTargetPos.mY = targetRow;
        olderPopup = olderPopup->mNext;
        targetRow -= 65536;
    } while (olderPopup != NULL);
}

void StackedNumberPopup::RemoveFromActiveList() {
    StackedNumberPopup *prevNode = gActiveStackedPopupHead;
    if (prevNode == this) {
        gActiveStackedPopupHead = mNext;
        return;
    }
    StackedNumberPopup *node = prevNode->mNext;
    while (node != NULL) {
        if (node == this) {
            prevNode->mNext = mNext;
            return;
        }
        prevNode = node;
        node = node->mNext;
    }
}

void StackedNumberPopup::Start(s32 row, s32 number) {
    mPos.mX = 0x110000;
    mPos.mY = row;
    mSpeedPerCall.mX = -16384;
    mSpeedPerCall.mY = 0;
    mTargetPos.mX = 0xc0000;
    mTargetPos.mY = row;
    mTimer = 128;
    mIsActive = 1;
    mNumber = number;
    AddToActiveList();
}

void StackedNumberPopup::Advance() {
    if (mIsActive == 0) {
        return;
    }
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        RemoveFromActiveList();
        mIsActive = 0;
    }
    mPos.mX += mSpeedPerCall.mX;
    ApproachTargetValue(&mPos.mY, mTargetPos.mY, 6144);
    mSpeedPerCall.MultiplyInPlace(3840);
}

void StackedNumberPopup::Draw() {
    if (mIsActive == 0) {
        return;
    }
    DrawNumberUncapped(mPos.mX >> 12, mPos.mY >> 12, mNumber, -1, -1, 0, 0);
}

void SideBlink::ClearActiveAndShown2() {
    mIsActive = 0;
    mIsShown = 0;
}

void SideBlink::ClearActiveAndShown() {
    mIsActive = 0;
    mIsShown = 0;
}

void SideBlink::StartBlink(s16 side) {
    mSide = side;
    mBlinkRemaining = 60;
    mIsShown = 1;
    mIsActive = 1;
    StartSound2(NCS_SE_MGS_GOLSIG);
}

void SideBlink::AdvanceBlink() {
    if (mIsActive == 0) {
        return;
    }
    if (ApproachTargetValueHalfword(&mBlinkRemaining, 0, 1)) {
        mIsActive = 0;
    }
    if ((mBlinkRemaining / 10 & 1) != 0) {
        mIsShown = 0;
    } else {
        mIsShown = 1;
    }
}

void SideBlink::DrawBlink(s32 scrollY) {
    if (mIsActive == 0) {
        return;
    }
    if (mIsShown == 0) {
        return;
    }
    DrawEntriesOnBoth(gSideBlinkOamEntry, 208, gSideImageY[mSide] - scrollY - 8, -1, -1);
}

StackedNumberPopup *gActiveStackedPopupHead;
s32 gStackedPopupCount;
StackedNumberPopup *gStackedPopups;
u32 gPixelRowScratch;
s32 gSideSwapBlocked;

s32 gRibbonSceneArchiveSlots[3] = {19, 26, 47};
KindTableRecord gRibbonSceneRecord = {{CreateRibbonScene, 352, 352}, 1, 13, gRibbonSceneArchiveSlots};
