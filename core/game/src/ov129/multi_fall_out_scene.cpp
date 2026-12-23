#include "ov129/multi_roamer_trap_scene.h"
#include "main/course_table.h"
#include "ov129/reflecting_image_entries.h"
#include "ov129/extra_entries_by_image_index.h"
#include "ov129/multi_dragged_actor_scene.h"
#include "types.h"
#include "ov129/common.h"
#include "ov129/live_scene.h"
#include "ov129/pen_markers.h"
#include "ov129/entries_and_counters.h"
#include "main/common.h"
#include "main/byte_exchange.h"
#include "ov127/upper_entry_records.h"
#include "ov127/fall_out_marker_indicator_entries.h"
#include "ov127/fall_outs_remaining_entries.h"
#include "autoload_2/vector_arithmetic.h"
#include "main/plane_vector.h"
#include "autoload_2/object_lists.h"
#include "autoload_2/approach_target_values.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_2/process_kinds.h"
#include "itcm/irq_wake.h"
#include "main/file_slot.h"
#include "ov129/roamer_burst_contact_spark_images.h"
#include "ov129/multi_fall_out_scene.h"
#include "ov129/live_pool.h"
#include "ov129/multi_ribbon_character.h"
#include "ov129/multi_ribbon.h"
#include "autoload_2/vector.h"
#include "main/s16_point_xy.h"
#include "main/sub_screen_animation.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "main/touch_record.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/sine_table.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/file_loading.h"
#include "main/minigames_text_screen.h"
#include "ov127/matrix_entry.h"
#include "ov129/multi_token_scene.h"
#include "registers.h"
#include "geometry_clear_fog_and_matrix_stack.h"
#include "linked_list_ops.h"
#include "fixed_vector_math_3.h"
#include "fixed12.h"
#include "timing.h"

const u16 gMultiDrawingBgColors[16] = {0, 0, 0x7fff, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0};

static inline s16 GetVolatileShort(volatile s16 *sourcePtr) {
    return *sourcePtr;
}

static inline BOOL IsTouchDownAndChangedByUnsignedIndex(u32 touchIndex) {
    if (gTouchRecords[touchIndex].mDown != 0 && gTouchRecords[touchIndex].mDownChanged != 0) {
        return TRUE;
    }
    return FALSE;
}

static inline const s16 *GetSineTableEntryPtr(s32 i) {
    return &FX_SinCosTable_[i];
}

MultiRibbon::MultiRibbon() {
    mStatus = 0;
}

FallOutMarker::FallOutMarker() {}

Process *CreateMultiFallOutScene() {
    return new MultiFallOutScene();
}

void MultiFallOutScene::LoadBgAndObjGraphics() {
    void *objCharData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_US_D_2D_MGVS_TRAMPOLINE_NCG_BIN);
    void *objPaletteData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_TRAMPOLINE_NCL_BIN);
    void *backgroundCharData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_BG_TRAMPOLINE_NCG_BIN);
    void *backgroundScreenData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_BG_TRAMPOLINE_NSC_BIN);
    void *backgroundPaletteData = LoadFileToHeapAndStoreCache(FILE_MG_TRAMPOLINE_D_2D_MGVS_BG_TRAMPOLINE_NCL_BIN);
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x8008;
    reg_G2_BG2CNT &= ~0x40;
    MIi_CpuClear16(0, G2_GetBG2CharPtr(), 0x4c00);
    UncompressToHalfwords(backgroundCharData, BG2_CHAR_U8() + 0x4c00);
    UncompressToHalfwords(backgroundScreenData, G2_GetBG2ScrPtr());
    GX_LoadBGPltt(backgroundPaletteData, 288, 224);
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x410;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x618;
    reg_G2_BG3CNT &= ~0x40;
    UncompressToHalfwords(objCharData, OBJ_VRAM_PTR);
    GX_LoadOBJPltt(objPaletteData, 0, 96);
    FreeBlockIfNotNull(backgroundCharData);
    FreeBlockIfNotNull(backgroundScreenData);
    FreeBlockIfNotNull(backgroundPaletteData);
    FreeBlockIfNotNull(objCharData);
    FreeBlockIfNotNull(objPaletteData);
    InitDrawingBgs();
}

s32 MultiFallOutScene::TryInitOnCreate() {
    LoadBgAndObjGraphics();
    gMainDispcntFlags = 29;
    G3X_SetFog(0, 0, 2, 0x1000);
    reg_G3X_DISP3DCNT = (reg_G3X_DISP3DCNT & ~0x3000) | 8;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
    s32 cameraDepth = FX_Div(0xc0000, FX_SinCosTable_[0x100]);
    s32 firstCameraUpZero = 0;
    s32 secondCameraUpZero = 0;
    s32 firstCameraZero = 0;
    s32 upMagnitude = 0x1000;
    s32 flippedUpValue = -upMagnitude;
    s32 fovAngle = 0x400;
    s32 secondCameraZero = 0;
    s32 targetHeight = 0x86000;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            Camera *firstCamera;
            Camera *secondCamera;
            if ((u8) i == 255) {
                firstCamera = gFirstCamera;
            } else {
                MultiCameraScene *scene = (MultiCameraScene *) gLiveScene;
                firstCamera = &scene->mCameras[(u8) i * 2];
            }
            if ((u8) i == 255) {
                secondCamera = gSecondCamera;
            } else {
                MultiCameraScene *scene = (MultiCameraScene *) gLiveScene;
                secondCamera = &scene->mCameras[(u8) i * 2 + 1];
            }
            if (GetPlayerSide(i) == 0) {
                firstCamera->mCamTarget.x = firstCameraZero;
                firstCamera->mCamTarget.y = -targetHeight;
                firstCamera->mCamTarget.z = firstCameraZero;
                firstCamera->mCamPos.x = firstCameraZero;
                firstCamera->mCamPos.y = firstCameraZero;
                firstCamera->mCamPos.z = cameraDepth;
                firstCamera->mFovAngle = fovAngle;
                firstCamera->RefreshMatrices();
                secondCamera->mCamTarget.x = secondCameraZero;
                secondCamera->mCamTarget.y = targetHeight;
                secondCamera->mCamTarget.z = secondCameraZero;
                secondCamera->mCamPos.x = secondCameraZero;
                secondCamera->mCamPos.y = secondCameraZero;
                secondCamera->mCamPos.z = cameraDepth;
                secondCamera->mFovAngle = fovAngle;
                secondCamera->RefreshMatrices();
            } else {
                firstCamera->mCamTarget.x = firstCameraUpZero;
                firstCamera->mCamTarget.y = targetHeight;
                firstCamera->mCamTarget.z = firstCameraUpZero;
                firstCamera->mCamPos.x = firstCameraUpZero;
                firstCamera->mCamPos.y = firstCameraUpZero;
                firstCamera->mCamPos.z = cameraDepth;
                firstCamera->mFovAngle = fovAngle;
                firstCamera->mCamUp.x = firstCameraUpZero;
                firstCamera->mCamUp.y = flippedUpValue;
                firstCamera->mCamUp.z = firstCameraUpZero;
                firstCamera->RefreshMatrices();
                secondCamera->mCamTarget.x = secondCameraUpZero;
                secondCamera->mCamTarget.y = -targetHeight;
                secondCamera->mCamTarget.z = secondCameraUpZero;
                secondCamera->mCamPos.x = secondCameraUpZero;
                secondCamera->mCamPos.y = secondCameraUpZero;
                secondCamera->mCamPos.z = cameraDepth;
                secondCamera->mFovAngle = fovAngle;
                secondCamera->mCamUp.x = secondCameraUpZero;
                secondCamera->mCamUp.y = flippedUpValue;
                secondCamera->mCamUp.z = secondCameraUpZero;
                secondCamera->RefreshMatrices();
            }
        }
    }
    if (mSlots->TryInitArray(3) == 0) {
        return 0;
    }
    InitMultiRibbons(mRibbons, 6);
    mMarkerPool.InitSlots(mMarkers, 72, 8);
    SetScreenGap(16);
    ResetForStartCode(-1);
    return 1;
}

void MultiFallOutScene::ResetForStartCode(s32 startCode) {
    G2x_SetBlendAlpha_(&reg_G2_BLDCNT, 1, 46, 16, 16);
    for (s32 i = 0; i < 4; i++) {
        mSwipeStartPos[i].x = 0;
        mSwipeStartPos[i].y = 0;
        mTouchPos[i].x = 0;
        mTouchPos[i].y = 0;
        mIsSwiping[i] = 0;
        mSwipeFinished[i] = 0;
    }
    mRoundIndex = 0;
    if ((u32) mRoundIndex > 9998) {
        mRoundIndex = 9998;
    }
    ResetEachObjectAndCounters(mRoundIndex);
    gObjectCount = 1;
    ClearMultiRibbonStatusesAndCounts(mRoundIndex);
    mMarkerPool.ClearSlots();
    mTouchEnabled = 0;
    mIsObjectDrawHidden = 0;
    MIi_CpuClear16(0, G2_GetBG3CharPtr(), 0xc000);
    EnterIntroTimer();
}

BOOL MultiFallOutScene::TryAllowSceneFinish(s32 callerState) {
    return TRUE;
}

void MultiFallOutScene::EnterIntroTimer() {
    mTimer = 90;
    mUnk_29f4 = 0x1000;
    mHandlerFunc = &MultiFallOutScene::AdvanceIntroTimer;
}

void MultiFallOutScene::AdvanceIntroTimer() {
    mTimer -= 1;
    if (mTimer != 0) {
        return;
    }
    EnterLaunchObjects();
}

void MultiFallOutScene::EnterLaunchObjects() {
    mTimer = 10 * FRAMES_PER_SECOND;
    mTouchEnabled = 1;
    StartSpreadLaunchTimers();
    mHandlerFunc = &MultiFallOutScene::AdvanceObjectsUntilFallOutsUsedUp;
}

void MultiFallOutScene::AdvanceObjectsUntilFallOutsUsedUp() {
    AdvanceMultiRibbons();
    AdvanceEachObject();
    if (ApproachTargetValue(&mTimer, 0, 1) != 0 && gObjectCount < 3) {
        AddObjectAndStartTimer();
        mTimer = 10 * FRAMES_PER_SECOND;
    }
    if (gFallOutsRemainingBySide[1] != 0 && gFallOutsRemainingBySide[0] != 0) {
        return;
    }
    mTouchEnabled = 0;
    EnterEndLaunchUp();
}

void MultiFallOutScene::EnterEndLaunchUp() {
    StartEachObjectLaunchUp();
    SetLowMusicTargetBigStepFlagOn();
    mTimer = 90;
    mHandlerFunc = &MultiFallOutScene::AdvanceEndTimerThenShowResult;
}

void MultiFallOutScene::AdvanceEndTimerThenShowResult() {
    AdvanceEachObject();
    if (ApproachTargetValue(&mTimer, 0, 1) == 0) {
        return;
    }
    if (DoesEveryObjectHaveClearPosYHandler() == 0) {
        return;
    }
    if (GetPlayerSide(gOwnParticipantIndex) != 0) {
        if (gFallOutsRemainingBySide[1] != 0) {
            StartLiveSceneState(9);
        } else {
            StartLiveSceneState(11);
        }
    } else {
        if (gFallOutsRemainingBySide[0] != 0) {
            StartLiveSceneState(9);
        } else {
            StartLiveSceneState(11);
        }
    }
    mHandlerFunc = &MultiFallOutScene::NopHandler;
}

void MultiFallOutScene::NopHandler() {}

void MultiFallOutScene::AdvanceSwipe() {
    if (mTouchEnabled == 0) {
        return;
    }
    s32 i;
    for (i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0) {
            if (mSwipeFinished[i] != 0) {
                mIsSwiping[i] = 0;
                continue;
            }
            BOOL isNewPress = IsTouchDownAndChangedByUnsignedIndex(i);
            if (isNewPress != 0) {
                mTouchPos[i].x = gTouchRecords[i].mX;
                mSwipeStartPos[i].x = mTouchPos[i].x;
                mTouchPos[i].y = gTouchRecords[i].mY;
                mSwipeStartPos[i].y = mTouchPos[i].y;
                mIsSwiping[i] = 1;
                mSwipeSoundHandle = 0;
            }
            if (mIsSwiping[i] == 1) {
                if (gTouchRecords[i].mDown != 0) {
                    s32 touchColumn = gTouchRecords[i].mX;
                    s32 touchRow = gTouchRecords[i].mY;
                    s32 startColumn;
                    s32 startRow;
                    s32 endColumn;
                    s32 endRow;
                    if (IsPlayerOnOtherSide(i) != 0) {
                        startColumn = (s16) (255 - mTouchPos[i].x);
                        startRow = (s16) (-1 - mTouchPos[i].y);
                        endColumn = (s16) (255 - touchColumn);
                        endRow = (s16) (-1 - touchRow);
                    } else {
                        startColumn = mTouchPos[i].x;
                        startRow = mTouchPos[i].y;
                        endColumn = touchColumn;
                        endRow = touchRow;
                    }
                    DrawLine(startColumn, startRow, endColumn, endRow, 2, 4);
                    mTouchPos[i].x = touchColumn;
                    mTouchPos[i].y = touchRow;
                    mSwipeSoundHandle = StartOrRenewEntryIdAndSetupTracks(
                        mSwipeSoundHandle, 1, 319, 2, 0, ComputeSoundPanFromFixedX(mTouchPos[i].x << 12), 0, 0);
                } else {
                    BOOL isReleased = gTouchRecords[i].mDown == 0 && gTouchRecords[i].mDownChanged != 0;
                    if (isReleased != 0) {
                        mSwipeFinished[i] = 1;
                    }
                }
            }
        }
    }
}

s32 MultiFallOutScene::AdvanceOnExecute() {
    mMarkerPool.UpdateLiveItems();
    (this->*mHandlerFunc)();
    AdvanceSwipe();
    return 1;
}

s32 gMultiFallOutSceneArchiveSlots[3] = {0x13, 0x1a, 0x2f};
s32 gIsFrameStartBlockedByFade = 1;

s32 MultiFallOutScene::DrawObject() {
    mMarkerPool.DrawLiveItems();
    Vector lightDirection;
    lightDirection.x = 0;
    lightDirection.y = 0;
    lightDirection.z = -4088;
    lightDirection.RotateYZ(-0x4000);
    reg_G3_LIGHT_VECTOR = ((s16) lightDirection.x >> 3 & 0x3ff) | (((s16) lightDirection.y >> 3 & 0x3ff) << 10) |
                          (((s16) lightDirection.z >> 3 & 0x3ff) << 20);
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_LIGHT_COLOR = 0x40007fff;
    if (gCurrentCameraIndex == 1) {
        s32 upperMarkerColumn = 110;
        s32 upperRemaining;
        if (GetPlayerSide(gOwnParticipantIndex) != 0) {
            upperRemaining = gFallOutsRemainingBySide[0];
        } else {
            upperRemaining = gFallOutsRemainingBySide[1];
        }
        for (s32 i = 0; i < 3; i++) {
            if (i >= upperRemaining) {
                DrawMatrixEntryOnUpperAsIs(gMultiEntryLists[1], upperMarkerColumn, 12, NULL);
            } else {
                DrawEntriesOnUpper(gFallOutsRemainingEntries, upperMarkerColumn, 12, -1, -1);
            }
            upperMarkerColumn += 18;
        }
    } else {
        s32 lowerMarkerColumn = 110;
        s32 lowerRemaining;
        if (GetPlayerSide(gOwnParticipantIndex) != 0) {
            lowerRemaining = gFallOutsRemainingBySide[1];
        } else {
            lowerRemaining = gFallOutsRemainingBySide[0];
        }
        for (s32 i = 0; i < 3; i++) {
            if (i >= lowerRemaining) {
                DrawMatrixEntryOnLowerAsIs(gMultiEntryLists[1], lowerMarkerColumn, 180, NULL);
            } else {
                DrawEntriesOnLower(gFallOutsRemainingEntries, lowerMarkerColumn, 180, -1, -1);
            }
            lowerMarkerColumn += 18;
        }
    }
    if (mIsObjectDrawHidden == 0) {
        WriteLightsAndDrawEachObject();
        DrawMultiRibbons();
    }
    return 1;
}

s32 MultiFallOutScene::Release() {
    return 1;
}

KindTableRecord gMultiFallOutSceneRecord = {
    {CreateMultiFallOutScene, 0x178, 0x178}, 1, 0xd, gMultiFallOutSceneArchiveSlots};

u32 gMultiPixelRowScratch;

BOOL MultiFallOutScene::TryAllocRibbonForPlayer(TouchPoint *startPoint, TouchPoint *endPoint, s32 player) {
    startPoint->mPosY += 36;
    endPoint->mPosY += 36;
    BOOL isMirrored = FALSE;
    if (GetPlayerSide(player) != 0) {
        isMirrored = TRUE;
        startPoint->mPosX = 256 - startPoint->mPosX;
        startPoint->mPosY = -startPoint->mPosY;
        endPoint->mPosX = 256 - endPoint->mPosX;
        endPoint->mPosY = -endPoint->mPosY;
    }
    TouchPoint mirroredStart;
    TouchPoint mirroredEnd;
    mirroredStart.mPosX = startPoint->mPosX;
    mirroredStart.mPosY = startPoint->mPosY;
    mirroredEnd.mPosX = endPoint->mPosX;
    mirroredEnd.mPosY = endPoint->mPosY;
    return TryAllocMultiRibbonFromPoints(&mirroredStart, &mirroredEnd, isMirrored) != NULL;
}

BOOL MultiFallOutScene::TryContinueVBlankWrite() {
    if (MultiCameraScene::TryContinueVBlankWrite() == 0) {
        return FALSE;
    }
    if (gCurrentCameraIndex == 0) {
        gMainDispcntFlags |= 2;
        gMainDispcntFlags &= ~8;
        SetMainBg2Scroll(0, 0);
        reg_G2_BG2OFS = 0;
    } else {
        gMainDispcntFlags &= ~2;
        gMainDispcntFlags |= 8;
        SetMainBg2Scroll(0, 192);
        reg_G2_BG2OFS = 0xc00000;
    }
    return TRUE;
}

s32 MultiFallOutScene::UpdateOnVBlank() {
    return MultiCameraScene::UpdateOnVBlank() != 0;
}

BOOL MultiFallOutScene::TryContinueFrameStart() {
    if (LiveScene::TryContinueFrameStart() == 0) {
        return FALSE;
    }
    if (gLastSetObjectFade->IsFadeClear() != 0) {
        gIsFrameStartBlockedByFade = 0;
    } else if (gLastSetObjectFade->IsFading() != 0) {
        gIsFrameStartBlockedByFade = 1;
    }
    if (gIsFrameStartBlockedByFade != 0) {
        return FALSE;
    }
    s32 bg1ClearValue = 0;
    s32 bg3ClearValue = 0;
    s32 swipeClearedFlag = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((gParticipantFlags[i] & 2) != 0 && mSwipeFinished[i] != 0) {
            if (mSwipeStartPos[i].x < 24 && mTouchPos[i].x < 24 || mSwipeStartPos[i].x > 232 && mTouchPos[i].x > 232) {
                StartSound(NCS_SE_SYS_BUZZER);
            } else {
                TouchPoint startPoint;
                TouchPoint endPoint;
                startPoint.mPosX = GetVolatileShort(&mSwipeStartPos[i].x);
                startPoint.mPosY = mSwipeStartPos[i].y;
                endPoint.mPosX = mTouchPos[i].x;
                endPoint.mPosY = mTouchPos[i].y;
                if (TryAllocRibbonForPlayer(&startPoint, &endPoint, i) != 0) {
                    s32 startColumn = mSwipeStartPos[i].x;
                    s32 endColumn = mTouchPos[i].x;
                    mUnk_29f4 += 128;
                    StartSoundWithPanFromFixedX(NCS_SE_MGS_TRPOL2, (startColumn + endColumn) << 11);
                } else {
                    StartSound(NCS_SE_SYS_BUZZER);
                }
            }
            if (IsPlayerOnOtherSide(i) != 0) {
                MIi_CpuClear16(bg1ClearValue, G2_GetBG1CharPtr(), 0x6000);
            } else {
                MIi_CpuClear16(bg3ClearValue, G2_GetBG3CharPtr(), 0x6000);
            }
            mIsSwiping[i] = swipeClearedFlag;
            mSwipeFinished[i] = swipeClearedFlag;
        }
    }
    return TRUE;
}

void MultiFallOutScene::InitDrawingBgs() {
    mIsMainDrawn = 1;
    mDrawingBgIndex = 1;
    u16 screenEntry = 0x1000;
    u8 *lowerCharPtr;
    u8 *upperCharPtr;
    s32 entryIndex;
    u16 *lowerScreenPtr = BG3_SCR_U16();
    u16 *upperScreenPtr = BG1_SCR_U16();
    lowerCharPtr = BG3_CHAR_U8();
    upperCharPtr = BG1_CHAR_U8();
    for (entryIndex = 0; entryIndex < 768; entryIndex++) {
        MIi_CpuClear16(screenEntry, lowerScreenPtr, 2);
        MIi_CpuClear16(screenEntry, upperScreenPtr, 2);
        screenEntry = screenEntry + 1;
        lowerScreenPtr++;
        upperScreenPtr++;
    }
    MIi_CpuClear16(0, lowerCharPtr, 0x6000);
    MIi_CpuClear16(0, upperCharPtr, 0x6000);
    GX_LoadBGPltt(gMultiDrawingBgColors, 32, 32);
}

void MultiFallOutScene::StampLinePoint(s32 centerColumn, s32 centerRow, s32 color, s32 size) {
    u8 *charBase;
    s32 halfSize = size / 2;
    u8 *rowPtr;
    if (centerRow < 0) {
        charBase = BG1_CHAR_U8();
        centerRow += 192;
    } else {
        charBase = BG3_CHAR_U8();
    }
    s32 pixelColumn;
    s32 pixelRow;
    u32 *rowWordPtr;
    s32 j;
    s32 i;
    i = 0;
    pixelRow = centerRow - halfSize;
    if (i < size) {
        pixelRow = centerRow - halfSize;
        do {
            j = 0;
            if (size > 0) {
                while (j < size) {
                    pixelColumn = j;
                    pixelColumn += centerColumn - halfSize;
                    if (pixelColumn >= 0 && pixelColumn < 256 && pixelRow >= 0 && pixelRow < 192) {
                        rowPtr = charBase + (pixelRow / 8 * 32 + pixelColumn / 8) * 32;
                        rowPtr += (pixelRow & 7) * 4;
                        MIi_CpuCopy32(rowWordPtr = (u32 *) rowPtr, &gMultiPixelRowScratch, 4);
                        s32 nibbleShift = (pixelColumn & 7) * 4;
                        gMultiPixelRowScratch =
                            gMultiPixelRowScratch & (-1 ^ 0xf << nibbleShift) | color << nibbleShift;
                        MIi_CpuCopy32(&gMultiPixelRowScratch, rowWordPtr, 4);
                    }
                    j += 1;
                }
            }
            i++;
            pixelRow++;
        } while (i < size);
    }
}

s32 GetPlayerSide(s32 player) {
    return player & 1;
}

BOOL IsPlayerOnOtherSide(s32 player) {
    if ((gOwnParticipantIndex & 1) != 0) {
        return (player & 1) == 0;
    }
    return (player & 1) != 0;
}

void FallOutMarker::StartAtPosWithIndex(PlaneVector *startPos, s16 imageIndex) {
    mPos.mX = startPos->mX;
    mPos.mY = startPos->mY;
    s32 clampedColumn = mPos.mX;
    if (clampedColumn < 0x20000) {
        clampedColumn = 0x20000;
    } else if (clampedColumn > 0xe0000) {
        clampedColumn = 0xe0000;
    }
    mPos.mX = clampedColumn;
    if (mPos.mY > 0) {
        mVelocity.mX = 0;
        mVelocity.mY = -0x400;
    } else {
        mVelocity.mX = 0;
        mVelocity.mY = 0x400;
    }
    mSwayAngle = 0;
    mSwayAmplitudeFactor = 0x1000;
    mSwayAmplitude = 0x30000;
    mImageIndex = imageIndex;
    mIsActive = 1;
    mTimer = 0x5a;
}

void FallOutMarker::UpdateLiveItem() {
    if (ApproachTargetValueHalfword(&mTimer, 0, 1)) {
        if (mImageIndex == 2) {
            return;
        }
        RemoveFromOwnerList();
        mIsActive = 0;
        return;
    }
    mSwayAngle += 0x200;
    mSwayAmplitude = MUL_FIXED12_ROUNDED(mSwayAmplitude, mSwayAmplitudeFactor);
    if (mPos.mY > 0) {
        mVelocity.mY -= 0x40;
    } else {
        mVelocity.mY += 0x40;
    }
    ApproachTargetValue(&mSwayAmplitudeFactor, 0x800, 16);
    mPos.mX += mVelocity.mX;
    mPos.mY += mVelocity.mY;
}

void FallOutMarker::DrawLiveItem() {
    s32 swayedColumn =
        mPos.mX + (s32) (((s64) mSwayAmplitude * FX_SinIdx((u16) mSwayAngle) + 0x800) >> 12);
    DrawEntriesOnBoth(gFallOutMarkerImages[mImageIndex], (swayedColumn >> 12) + 23, mPos.mY >> 12, -1, -1);
}

void StartFallOutMarker(PlaneVector &startPos, s16 markerIndex) {
    PlaneVector posCopy;
    posCopy.mX = startPos.mX;
    posCopy.mY = startPos.mY;
    MultiFallOutScene *scene = (MultiFallOutScene *) gLiveScene;
    scene->mMarkerPool.StartFirstFreeSlotAtPos(&posCopy, markerIndex);
}

FallOutMarker::~FallOutMarker() {}

MultiRibbon::~MultiRibbon() {}

inline MultiRoamerTrapScene::MultiRoamerTrapScene() {}
