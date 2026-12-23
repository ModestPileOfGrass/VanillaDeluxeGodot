#include "ov130/entry_pick_screen.h"
#include "ov127/common.h"
#include "types.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/minigames_text_screen.h"
#include "main/nameplate_screen.h"
#include "main/second_startup_screen.h"
#include "main/common.h"
#include "autoload_2/approach_target_values.h"
#include "file_archive_access.h"
#include "ov130/picked_entry_screen.h"
#include "ov130/entry_screen.h"
#include "ov130/roulette_screen.h"
#include "main/save_blocks.h"
#include "main/frame_counter.h"
#include "main/wireless_connection_stages.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/textured_strip.h"
#include "main/set_next_and_loaded_object_id.h"
#include "ov130/common.h"
#include "ov130/window_fade.h"
#include "ov130/entry_menu_screen.h"
#include "ov130/hub_screen.h"
#include "ov130/quaternion.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "registers.h"
#include "vram_bank_display_setup_4.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "main/display_and_geometry_init.h"
#include "main/emitter_managers.h"
#include "particle_system.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/touch_record.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "autoload_2/process_create_delete.h"
#include "main/text_rendering.h"
#include "vram_bank_display_setup.h"
#include "main/oam_source_entry_tables.h"
#include "timing.h"

static inline BOOL IsMoveStateNonzero(s32 moveState) {
    return moveState != 0;
}

static inline BOOL IsTouchDownAndChanged(s32 recordIndex) {
    BOOL isDownAndChanged = FALSE;
    if (gTouchRecords[recordIndex].mDown != 0) {
        if (gTouchRecords[recordIndex].mDownChanged != 0) {
            isDownAndChanged = TRUE;
        }
    }
    return isDownAndChanged;
}

static inline BOOL IsConnectionLevelTwo(void) {
    return gConnectionLevel == 2;
}

static inline BOOL IsBackButtonMoveStateNonzero(s32 moveState) {
    return moveState != 0;
}

inline EntryMenuScreen::~EntryMenuScreen() {}

Process *CreatePickedEntryScreen(void) {
    return new PickedEntryScreen();
}

PickedEntryScreen::PickedEntryScreen() {
    mInitLatch = 0;
}

s32 PickedEntryScreen::TryInitOnCreate() {
    u8 playerIndex;
    s32 orderIndex;
    u8 ownPlayerIndex;
    void *paletteData;
    if (mInitLatch == 0) {
        gIsSubBgCaptureSetUp = 0;
        DisableEachVramBankWrapper();
        GX_SetBankForBG(1);
        GX_SetBankForOBJ(2);
        GX_SetBankForSubBG(4);
        GX_SetBankForSubOBJ(8);
        reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
        GX_SetGraphicsMode(1, 0, 0);
        reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
        reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x318;
        reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x210;
        reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x4010;
        ownPlayerIndex = gOwnParticipantIndex;
        LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
        paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
        GX_LoadBGPltt(paletteData, 0, 0x200);
        FreeBlockIfNotNull(paletteData);
        LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER03_NSC_BIN, G2_GetBG2ScrPtr());
        LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG3ScrPtr());
        LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, BG3_SCR_U8() + 0x800);
        LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
        paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
        GX_LoadOBJPltt(paletteData, 0, 0x200);
        FreeBlockIfNotNull(paletteData);
        reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0xc818;
        reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x410;
        reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x210;
        reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x4010;
        if (GetMenuLevel() == 2) {
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER14_NSC_BIN, G2S_GetBG2ScrPtr());
        } else {
            if (gPickedPlainEntryKind != PLAIN_ENTRY_KIND_SINGLE_ROW) {
                LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER09_NSC_BIN, G2S_GetBG2ScrPtr());
            } else {
                LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER10_NSC_BIN, G2S_GetBG2ScrPtr());
            }
            LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON03_NSC_BIN, SUB_BG3_SCR_U8() + 0x800);
            LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER12_NSC_BIN, G2S_GetBG1ScrPtr());
        }
        LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
        LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
        paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
        GXS_LoadBGPltt(paletteData, 0, 0x200);
        FreeBlockIfNotNull(paletteData);
        LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
        paletteData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
        GXS_LoadOBJPltt(paletteData, 0, 0x200);
        FreeBlockIfNotNull(paletteData);
        SetMainBg1Scroll(0, 0);
        SetMainBg2Scroll(0, 0);
        SetMainBg3Scroll(0, 0);
        gMainDispcntFlags = 30;
        SetSubBg0Scroll(0, 0);
        SetSubBg1Scroll(0, 0);
        SetSubBg2Scroll(0, 0);
        SetSubBg3Scroll(0, 0);
        gSubDispcntFlags = 28;
        SetIrqsPerFrame(1);
        SetupTextTargetsAndClearMap(BG1_CHAR_U8(), 0, 15, BG1_SCR_U16(), 34, 28, 2);
        RenderTextToScreenMap(gFirstTextIndex, 0, 0, 1, 0);
        SetScreenMapTarget(BG1_SCR_U16(), 0xc2, 28, 12);
        RenderTextToScreenMap(gSecondTextIndex, gTileCursor, 0, 0, 0);
        SetupTextTargetsAndClearMap(SUB_BG0_CHAR_U8(), 0, 0, SUB_BG0_SCR_U16(), 0, 32, 32);
        if (GetMenuLevel() == 2) {
            for (playerIndex = 0; playerIndex < gPresentParticipantCount; playerIndex++) {
                orderIndex = 0;
                while (playerIndex != gPlayerByOrder[orderIndex]) {
                    orderIndex = (u8) (orderIndex + 1);
                }
                mCountColumns[playerIndex].InitCountColumn(playerIndex, orderIndex, gPlayerCounts[playerIndex]);
            }
            if (GetPressedEntry() == 1) {
                mRankBanner.InitRankBanner(ownPlayerIndex, gPlayerRanks[ownPlayerIndex]);
            } else {
                mNumber = 4;
                gRouletteNumberIndex = mNumber;
                mIncreaseNumberButton.InitNumberAdjustButton(1);
                mDecreaseNumberButton.InitNumberAdjustButton(0);
            }
            mNumberCaption.ResetForNumber(GetRouletteNumber());
            mTensNumber.ResetForNumber(GetRouletteNumber());
            mProceedButton.InitProceedButton();
            if (gPickedLevelImageGroupPlusOne != 0) {
                mIncreaseLevelButton.InitLevelAdjustButton(1);
                mDecreaseLevelButton.InitLevelAdjustButton(0);
                mCycleLevelButton.InitLevelCycleButton(gPickedLevelImageGroupPlusOne - 1);
            }
            mBackButton.InitBackButton(232, 170, IsChoiceOwnIndex(), 0);
        } else {
            RefreshValueDigits();
            mBackButton.InitBackButton(232, 170, 1, 0);
            mBackButtonLatch = 0;
        }
        mSelectedIndex = 1;
        if (GetMenuLevel() == 2) {
            mTimer = 2 * FRAMES_PER_SECOND;
        } else {
            mTimer = 1;
        }
        mCycle = 0;
        mIsStartReady = FALSE;
        mIsControlsShown = 0;
        mTimeoutTimer = (60 / gIrqsPerFrame) * 40;
        mInitLatch = 1;
        BOOL isConnectionStateNotZeroEightOrNine = FALSE;
        BOOL isConnectionStateNotZeroOrNine = FALSE;
        if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
            isConnectionStateNotZeroOrNine = TRUE;
        }
        if (isConnectionStateNotZeroOrNine && gConnectionState != CONNECTION_STATE_NOP_HANDLER) {
            isConnectionStateNotZeroEightOrNine = TRUE;
        }
        if (isConnectionStateNotZeroEightOrNine) {
            mIsQueuedCallbackDone = FALSE;
            mStartDelayTimer = 2;
        } else {
            LoadNextObjectArchivesAndSoundGroup(0);
            mIsQueuedCallbackDone = TRUE;
            mStartDelayTimer = 2;
        }
    }
    SetActiveObjectFade(&gWindowFade);
    return 1;
}

void PickedEntryScreen::NotifyEndRequested() {
    ClearOwnSyncBitWrapper(0);
}

s32 PickedEntryScreen::Release() {
    return 1;
}

s32 PickedEntryScreen::AdvanceOnExecute() {
    if (mStartDelayTimer > 0) {
        mStartDelayTimer--;
        if (mStartDelayTimer <= 0) {
            StartMusicOrStopIfNegative(21);
            BOOL isConnectionStateNotZeroEightOrNine = FALSE;
            BOOL isConnectionStateNotZeroOrNine = FALSE;
            if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
                isConnectionStateNotZeroOrNine = TRUE;
            }
            if (isConnectionStateNotZeroOrNine && gConnectionState != CONNECTION_STATE_NOP_HANDLER) {
                isConnectionStateNotZeroEightOrNine = TRUE;
            }
            if (isConnectionStateNotZeroEightOrNine) {
                RequestSecondStageFromFirst();
            }
        } else {
            return 1;
        }
    }
    if (mTimer != 0) {
        mTimer--;
    }
    if (!mIsStartReady) {
        BOOL isConnectionStateNotZeroEightOrNine = FALSE;
        BOOL isConnectionStateNotZeroOrNine = FALSE;
        if (gConnectionState != 0 && gConnectionState != CONNECTION_STATE_SHUT_DOWN) {
            isConnectionStateNotZeroOrNine = TRUE;
        }
        if (isConnectionStateNotZeroOrNine && gConnectionState != CONNECTION_STATE_NOP_HANDLER) {
            isConnectionStateNotZeroEightOrNine = TRUE;
        }
        if (isConnectionStateNotZeroEightOrNine) {
            if (!mIsQueuedCallbackDone) {
                mIsQueuedCallbackDone = IsQueuedCallbackDone(-1);
            }
            if (!mIsQueuedCallbackDone || !IsConnectionLevelTwo()) {
                mTimeoutTimer--;
                if (mTimeoutTimer <= 0) {
                    gStatusBits |= 0x8000;
                }
                return 1;
            }
        }
        mIsStartReady = TRUE;
    }
    if (gWindowFade.IsFading() != 0 || gWindowFade.IsFadeClear() == 0) {
        return 1;
    }
    mBackButton.UpdateItem();
    if (GetMenuLevel() == 2) {
        if (mTimer != 0) {
            return 1;
        }
        if (mIsControlsShown == 0) {
            if (DoesAllHaveSyncBitWrapper(0) == 0) {
                SetOwnSyncBitWrapper(0);
                return 1;
            }
            ClearOwnSyncBitWrapper(0);
            mIsControlsShown = 1;
            if (gPickedLevelImageGroupPlusOne != 0) {
                mIncreaseLevelButton.StartSlideIn();
                mDecreaseLevelButton.StartSlideIn();
                mCycleLevelButton.StartSlideIn();
            }
            mProceedButton.StartSlideIn();
            if (GetPressedEntry() == 2) {
                mBackButton.mIsShown = 1;
            }
        }
        s32 slotIndex;
        if (GetPressedEntry() == 1) {
            slotIndex = 0;
        } else {
            slotIndex = GetChoiceIndex();
        }
        mProceedButton.UpdateItem();
        if (gPickedLevelImageGroupPlusOne != 0) {
            mIncreaseLevelButton.UpdateItem();
            mDecreaseLevelButton.UpdateItem();
            mCycleLevelButton.UpdateItem();
            if (mCycleLevelButton.TryTakePressUnlessMoving(slotIndex) != 0) {
                mSelectedIndex++;
                if (mSelectedIndex >= 3) {
                    mSelectedIndex = 0;
                }
                mUnk_4c9 = 8;
                mUnk_4ca = 1;
                mCycleLevelButton.FlipImageAndStartTimer();
                StartSound(NCS_SE_SYS_CURSOR);
            } else if (mSelectedIndex < 2 && mIncreaseLevelButton.TryTakePressUnlessMoving(slotIndex) != 0) {
                mSelectedIndex++;
                mUnk_4c9 = 8;
                mUnk_4ca = 1;
                mIncreaseLevelButton.FlipImageAndStartTimer();
                StartSound(NCS_SE_SYS_CURSOR);
            } else if (mSelectedIndex != 0 && mDecreaseLevelButton.TryTakePressUnlessMoving(slotIndex) != 0) {
                mSelectedIndex--;
                mUnk_4c9 = 8;
                mUnk_4ca = 2;
                mDecreaseLevelButton.FlipImageAndStartTimer();
                StartSound(NCS_SE_SYS_CURSOR);
            }
        }
        if (GetPressedEntry() == 2) {
            mIncreaseNumberButton.UpdateItem();
            mDecreaseNumberButton.UpdateItem();
            if (mNumber < 9 && mIncreaseNumberButton.TryTakePressUnlessMoving(slotIndex) != 0) {
                mNumber++;
                mNumberCaption.ResetForNumber(mNumber);
                mTensNumber.ResetForNumber(mNumber);
                mIncreaseNumberButton.FlipImageAndStartTimer();
                StartSound(NCS_SE_SYS_CURSOR);
            } else if (mNumber > 2 && mDecreaseNumberButton.TryTakePressUnlessMoving(slotIndex) != 0) {
                mNumber--;
                mNumberCaption.ResetForNumber(mNumber);
                mTensNumber.ResetForNumber(mNumber);
                mDecreaseNumberButton.FlipImageAndStartTimer();
                StartSound(NCS_SE_SYS_CURSOR);
            }
        }
        if (!(IsMoveStateNonzero(mIncreaseLevelButton.mMoveState) ||
              IsMoveStateNonzero(mDecreaseLevelButton.mMoveState) ||
              IsMoveStateNonzero(mCycleLevelButton.mMoveState) ||
              IsMoveStateNonzero(mProceedButton.mMoveState) ||
              IsMoveStateNonzero(mBackButton.mMoveState))) {
            if (mProceedButton.TryTakeProceedPress(slotIndex) != 0) {
                if (GetPressedEntry() == 2) {
                    gRouletteNumberIndex = mNumber;
                }
                gSelectedLevel = mSelectedIndex;
                SetActiveObjectFade(&gWindowFade);
                gWindowFade.RequestFadeKind(0);
                RequestObjectIfChangedWithValue(gNextObjectId, 0, 0);
                StartSound(NCS_SE_SYS_DECIDE);
            } else if (mBackButton.TryTakeBackPress(slotIndex) != 0) {
                SetActiveObjectFade(&gWindowFade);
                gWindowFade.RequestFadeKind(1);
                RequestObjectIfChangedWithValue(0x150, 0, 0);
                StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
            }
        }
    } else {
        if (mTimer != 0) {
            return 1;
        }
        if (mBackButtonLatch == 0) {
            mBackButton.mIsShown = 1;
            mBackButtonLatch = 1;
            return 1;
        }
        BOOL isBackButtonNotMoving = !IsMoveStateNonzero(mBackButton.mMoveState);
        if (isBackButtonNotMoving != 0) {
            mIsControlsShown = 1;
            mCycle++;
            if (mCycle >= 40) {
                mCycle = 0;
            }
            if (mBackButton.TryTakeBackPress(-1) != 0) {
                SetActiveObjectFade(&gWindowFade);
                gWindowFade.RequestFadeKind(1);
                RequestObjectIfChangedWithValue(0x153, 0, 0);
                StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
            } else {
                BOOL isTouchStarted = IsTouchDownAndChanged(gTouchRecordIndex);
                if (isTouchStarted != 0) {
                    SetActiveObjectFade(&gWindowFade);
                    gWindowFade.RequestFadeKind(0);
                    RequestObjectIfChangedWithValue(
                        gPickedPlainEntryCell.mObjectId,
                        (gPickedPlainEntryCell.mTableIndex << 8) | gPickedPlainEntryCell.mObjectArgumentLowByte, 0);
                    StartSound(NCS_SE_SYS_DECIDE);
                }
            }
        }
    }
    return 1;
}

s32 PickedEntryScreen::DrawObject() {
    if (GetMenuLevel() == 2) {
        for (s32 playerIndex = 0; playerIndex < gPresentParticipantCount; playerIndex++) {
            mCountColumns[playerIndex].DrawItem();
        }
        mNumberCaption.DrawItem();
        mTensNumber.DrawItem();
        if (mIsControlsShown == 1) {
            if (gPickedLevelImageGroupPlusOne != 0) {
                if (mSelectedIndex < 2) {
                    mIncreaseLevelButton.DrawItem();
                }
                if (mSelectedIndex != 0) {
                    mDecreaseLevelButton.DrawItem();
                }
                mCycleLevelButton.DrawLevelImage(mSelectedIndex);
            }
            if (GetPressedEntry() == 2) {
                if (mNumber < 9) {
                    mIncreaseNumberButton.DrawItem();
                }
                if (mNumber > 2) {
                    mDecreaseNumberButton.DrawItem();
                }
            }
            mProceedButton.DrawItem();
        }
    } else {
        DrawValueDigitsAndImages();
        if (mIsControlsShown != 0) {
            BOOL isBackButtonNotMoving = !IsBackButtonMoveStateNonzero(mBackButton.mMoveState);
            if (isBackButtonNotMoving != 0) {
                DrawCornerIcon();
            }
        }
    }
    mBackButton.DrawItem();
    return 1;
}

void PickedEntryScreen::DrawCornerIcon() {
    s32 imageIndex;
    if (mCycle < 20) {
        imageIndex = 48;
    } else {
        imageIndex = 49;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[imageIndex], 24, 160);
}

void PickedEntryScreen::RefreshValueDigits() {
    switch (gPickedPlainEntryKind) {
        case PLAIN_ENTRY_KIND_PREFIXED_ROWS: {
            for (s32 rowIndex = 0; rowIndex < 5; rowIndex++) {
                u32 tableValue = UnpackTableValue(gPickedTableIndex, rowIndex);
                s32 digitIndex = 0;
                u32 divisor = 100000;
                for (; digitIndex < 6; digitIndex++) {
                    mValues[rowIndex][digitIndex] = tableValue / divisor;
                    tableValue = tableValue % divisor;
                    divisor = divisor / 10;
                }
            }

            break;
        }

        case PLAIN_ENTRY_KIND_SINGLE_ROW: {
            u32 tableValue = UnpackTableValue(gPickedTableIndex, 0);
            u32 divisor = 100000;
            for (s32 digitIndex = 0; digitIndex < 6; digitIndex++) {
                mValues[0][digitIndex] = tableValue / divisor;
                tableValue = tableValue % divisor;
                divisor = divisor / 10;
            }

            break;
        }

        case PLAIN_ENTRY_KIND_CAPPED_ROWS: {
            for (s32 rowIndex = 0; rowIndex < 5; rowIndex++) {
                u32 tableValue = UnpackTableValue(gPickedTableIndex, rowIndex);
                u32 divisor = 100000;
                for (s32 digitIndex = 0; digitIndex < 6; digitIndex++) {
                    mValues[rowIndex][digitIndex] = tableValue / divisor;
                    tableValue = tableValue % divisor;
                    divisor = divisor / 10;
                }
            }

            break;
        }

        case PLAIN_ENTRY_KIND_SIXTIETHS_ROWS: {
            for (s32 rowIndex = 0; rowIndex < 5; rowIndex++) {
                u32 tableValue = UnpackTableValue(gPickedTableIndex, rowIndex);
                u32 quotient = tableValue / 60;
                u32 divisor = 1000;
                s32 digitIndex;
                for (digitIndex = 0; digitIndex < 4; digitIndex++) {
                    mValues[rowIndex][digitIndex] = quotient / divisor;
                    quotient = quotient % divisor;
                    divisor = divisor / 10;
                }

                u32 scaledRemainder = tableValue % 60 * 100 / 60;
                mValues[rowIndex][digitIndex] = scaledRemainder / 10;
                mValues[rowIndex][digitIndex + 1] = scaledRemainder % 10;
            }

            break;
        }
    }
}

void PickedEntryScreen::DrawValueDigitsAndImages() {
    switch (gPickedPlainEntryKind) {
        case PLAIN_ENTRY_KIND_PREFIXED_ROWS: {
            s32 rowIndex;
            s32 digitIndex;
            s32 hasShownDigit;
            s32 rowY;
            s32 columnX;
            rowY = 56;
            for (rowIndex = 0; rowIndex < 5; rowIndex++) {
                columnX = 103;
                AddOamEntriesToSecondList(gOamSourceEntryTable[51], columnX, rowY);
                AddOamEntriesToSecondList(gOamSourceEntryTable[46], columnX + 16, rowY);
                columnX += 33;
                hasShownDigit = 0;
                for (digitIndex = 0; digitIndex < 6; digitIndex++, columnX += 8) {
                    if (hasShownDigit != 0 || mValues[rowIndex][digitIndex] != 0 || digitIndex == 5) {
                        hasShownDigit = 1;
                        AddOamEntriesToSecondList(gOamSourceEntryTable[mValues[rowIndex][digitIndex] + 4], columnX,
                                                  rowY);
                    }
                }
                rowY += 24;
            }
            break;
        }
        case PLAIN_ENTRY_KIND_SINGLE_ROW: {
            s32 hasShownDigit;
            s32 columnX = 96;
            AddOamEntriesToSecondList(gOamSourceEntryTable[60], columnX, 64);
            columnX += 24;
            AddOamEntriesToSecondListEx(gOamSourceEntryTable[46], columnX, 64, 0, -1);
            hasShownDigit = 0;
            for (s32 digitIndex = 0; digitIndex < 6; digitIndex++, columnX += 8) {
                if (hasShownDigit != 0 || mValues[0][digitIndex] != 0 || digitIndex == 5) {
                    hasShownDigit = 1;
                    AddOamEntriesToSecondList(gOamSourceEntryTable[mValues[0][digitIndex] + 4], columnX, 64);
                }
            }
            break;
        }
        case PLAIN_ENTRY_KIND_CAPPED_ROWS: {
            s32 hasShownDigit;
            s32 rowIndex;
            s32 rowY;
            s32 columnX;
            rowY = 56;
            for (rowIndex = 0; rowIndex < 5; rowIndex++) {
                columnX = 136;
                hasShownDigit = 0;
                for (s32 digitIndex = 0; digitIndex < 6; digitIndex++, columnX += 8) {
                    if (hasShownDigit != 0 || mValues[rowIndex][digitIndex] != 0 || digitIndex == 5) {
                        hasShownDigit = 1;
                        AddOamEntriesToSecondList(gOamSourceEntryTable[mValues[rowIndex][digitIndex] + 4], columnX,
                                                  rowY);
                    }
                }
                rowY += 24;
            }
            break;
        }
        case PLAIN_ENTRY_KIND_SIXTIETHS_ROWS: {
            s32 hasShownDigit;
            s32 rowIndex;
            s32 rowY;
            s32 columnX;
            rowY = 56;
            for (rowIndex = 0; rowIndex < 5; rowIndex++) {
                columnX = 128;
                hasShownDigit = 0;
                for (s32 digitIndex = 0; digitIndex < 6; digitIndex++) {
                    if (hasShownDigit != 0 || mValues[rowIndex][digitIndex] != 0 || digitIndex == 5) {
                        hasShownDigit = 1;
                        AddOamEntriesToSecondList(gOamSourceEntryTable[mValues[rowIndex][digitIndex] + 4], columnX,
                                                  rowY);
                    }
                    columnX += 8;
                    if (digitIndex == 1 && hasShownDigit != 0) {
                        AddOamEntriesToSecondList(gOamSourceEntryTable[44], columnX, rowY);
                        columnX += 8;
                    } else if (digitIndex == 3 && hasShownDigit != 0) {
                        AddOamEntriesToSecondList(gOamSourceEntryTable[45], columnX, rowY);
                        columnX += 8;
                    }
                }
                rowY += 24;
            }
            break;
        }
    }
}

u8 LookupRemainingCountForRank(s32 rank) {
    if (rank >= gPresentParticipantCount - 1) {
        return gRemainingCountTable[GetRouletteNumber() * 4 + 3];
    }
    return gRemainingCountTable[rank + GetRouletteNumber() * 4];
}

CountColumn::CountColumn() {}

CountColumn::~CountColumn() {}

void CountColumn::InitCountColumn(s32 playerIndex, s32 orderIndex, s32 count) {
    InitMovingWidget(0, gCountColumnPosXByOrderIndex[orderIndex], 184, 0, 0);
    mIndex = playerIndex;
    mOrderIndex = orderIndex;
    mCount = count;
    if (playerIndex != gOwnParticipantIndex) {
        mIsOwnPlayer = 0;
    } else {
        mIsOwnPlayer = 1;
    }
    mCycle = 0;
}

void CountColumn::DrawItem() {
    s32 upperField;
    s32 countValue = mCount;
    BOOL hasHundreds = FALSE;
    if (mIsOwnPlayer != 0) {
        mCycle++;
        if (mCycle >= 60) {
            mCycle = 0;
        }
        if (mCycle >= 36) {
            upperField = 5;
        } else {
            upperField = 6;
        }
    } else {
        upperField = -1;
    }
    if (countValue >= 100) {
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[countValue / 100 + 4], mPosX - 16, mPosY, -1, -1, 0x1000,
                                       0x1000, 0, -1);
        countValue = countValue % 100;
        hasHundreds = TRUE;
    }
    if (hasHundreds != 0 || countValue >= 10) {
        AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[countValue / 10 + 4], mPosX - 8, mPosY, -1, -1, 0x1000,
                                       0x1000, 0, -1);
        countValue = countValue % 10;
    }
    AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[countValue % 10 + 4], mPosX, mPosY, -1, -1, 0x1000, 0x1000,
                                   0, -1);
    AddOamEntriesWithScaleAndAngle(0, gOamSourceEntryTable[mIndex + 63], mPosX, mPosY, upperField, -1, 0x1000, 0x1000,
                                   0, -1);
}

RankBanner::RankBanner() {}

RankBanner::~RankBanner() {}

void RankBanner::InitRankBanner(s32 nameImageIndex, s32 rank) {
    InitMovingWidget(0, 128, 32, 0, 0);
    mNameImageIndex = nameImageIndex;
    if (rank > gPresentParticipantCount - 1) {
        mRank = gPresentParticipantCount - 1;
    } else {
        mRank = rank;
    }
}

void RankBanner::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mRank + 53], mPosX - 88, mPosY + 8);
    AddOamEntriesToSecondList(gOamSourceEntryTable[mNameImageIndex], mPosX, mPosY);
}

NumberCaption::NumberCaption() {}

NumberCaption::~NumberCaption() {}

void NumberCaption::ResetForNumber(s32 numberIndex) {
    InitMovingWidget(0, (s16) (numberIndex == 9 ? 104 : 112), 68, 0, 0);
}

void NumberCaption::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[51], mPosX, mPosY);
}

TensNumber::TensNumber() {}

TensNumber::~TensNumber() {}

void TensNumber::ResetForNumber(s32 numberIndex) {
    InitMovingWidget(0, (s16) (numberIndex == 9 ? 124 : 128), 68, 0, 0);
    mNumberIndex = numberIndex;
}

void TensNumber::DrawItem() {
    s32 columnOffset;
    if (mNumberIndex == 9) {
        AddOamEntriesToSecondList(gOamSourceEntryTable[35], mPosX, mPosY);
        columnOffset = 16;
    } else {
        columnOffset = 0;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[(mNumberIndex + 1) % 10 + 34], mPosX + columnOffset, mPosY);
    AddOamEntriesToSecondList(gOamSourceEntryTable[34], mPosX + columnOffset + 16, mPosY);
}

LevelAdjustButton::LevelAdjustButton() {}

LevelAdjustButton::~LevelAdjustButton() {}

void LevelAdjustButton::InitLevelAdjustButton(s32 buttonIndex) {
    s16 column = gLevelAdjustButtonColumns[buttonIndex];
    mSlideTargetFixedPos.mX = column << 12;
    mSlideTargetFixedPos.mY = 0x6c000;
    InitMovingWidget(1, (s16) (column - 256), 108, 12, 16);
    mButtonIndex = buttonIndex;
}

void LevelAdjustButton::StartSlideIn() {
    PlaneVector targetPos;
    targetPos.mX = mSlideTargetFixedPos.mX;
    targetPos.mY = mSlideTargetFixedPos.mY;
    StartLinearMove(&targetPos, 0x20000);
}

void LevelAdjustButton::DrawItem() {
    if ((GetPressedEntry() == 2 && IsChoiceOwnIndex() != 0) ||
        (GetPressedEntry() == 1 && IsMultiBootParentActive() != 0)) {
        AddOamEntriesToSecondList(
            gOamSourceEntryTable[gLevelAdjustButtonImageIndices[mButtonIndex] + mIsAlternateImage], mPosX, mPosY);
    }
}

LevelCycleButton::LevelCycleButton() {}

LevelCycleButton::~LevelCycleButton() {}

void LevelCycleButton::InitLevelCycleButton(s32 imageGroup) {
    mSlideTargetFixedPos.mX = 0x80000;
    mSlideTargetFixedPos.mY = 0x68000;
    InitMovingWidget(1, -128, 104, 80, 12);
    mImageGroup = imageGroup;
}

void LevelCycleButton::StartSlideIn() {
    PlaneVector targetPos;
    targetPos.mX = mSlideTargetFixedPos.mX;
    targetPos.mY = mSlideTargetFixedPos.mY;
    StartLinearMove(&targetPos, 0x20000);
}

void LevelCycleButton::DrawLevelImage(s32 level) {
    s32 imageIndex;
    if (GetPressedEntry() == 1) {
        if (IsMultiBootParentActive() != 0) {
            imageIndex = (mImageGroup * 3 + level) * 2 + 96;
        } else {
            imageIndex = (mImageGroup * 3 + level) * 2 + 173;
        }
    } else {
        if (IsChoiceOwnIndex() != 0) {
            imageIndex = (mImageGroup * 3 + level) * 2 + 96;
        } else {
            imageIndex = (mImageGroup * 3 + level) * 2 + 173;
        }
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[imageIndex + mIsAlternateImage], mPosX, mPosY);
}

ProceedButton::ProceedButton() {}

ProceedButton::~ProceedButton() {}

void ProceedButton::InitProceedButton() {
    s32 column;
    if (GetPressedEntry() == 1) {
        column = 128;
    } else {
        column = 104;
    }
    mSlideTargetFixedPos.mX = column << 12;
    mSlideTargetFixedPos.mY = 0xa8000;
    InitMovingWidget(1, column, 216, 96, 24);
}

void ProceedButton::StartSlideIn() {
    PlaneVector targetPos;
    targetPos.mX = mSlideTargetFixedPos.mX;
    targetPos.mY = mSlideTargetFixedPos.mY;
    StartLinearMove(&targetPos, 0x8000);
}

BOOL ProceedButton::TryTakeProceedPress(s32 slotIndex) {
    BOOL isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        ShowAlternateImageOrFlip();
        mIsEnabled = 0;
    }
    return isTaken;
}

void ProceedButton::DrawItem() {
    s32 imageTableIndex;
    if (GetPressedEntry() == 1) {
        imageTableIndex = IsMultiBootParentActive() == 0;
    } else {
        imageTableIndex = IsChoiceOwnIndex() == 0;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[gProceedButtonImageIndices[imageTableIndex] + mIsAlternateImage],
                              mPosX, mPosY);
}

NumberAdjustButton::NumberAdjustButton() {}

NumberAdjustButton::~NumberAdjustButton() {}

void NumberAdjustButton::InitNumberAdjustButton(s32 buttonIndex) {
    InitMovingWidget(1, gNumberAdjustButtonColumns[buttonIndex], 65, 12, 16);
    mImageIndex = gNumberAdjustButtonImageIndices[buttonIndex];
    mButtonIndex = buttonIndex;
}

void NumberAdjustButton::DrawItem() {
    if (IsChoiceOwnIndex() == 0) {
        return;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

u8 gProceedButtonImageIndices[2] = {0x88, 0xc5};

u8 gNumberAdjustButtonColumns[2] = {0x48, 0xb6};

u8 gNumberAdjustButtonImageIndices[2] = {0x48, 0x4a};

u8 gLevelAdjustButtonImageIndices[2] = {0x48, 0x4a};

u8 gCountColumnPosXByOrderIndex[4] = {0x28, 0x60, 0x98, 0xd0};

s16 gLevelAdjustButtonColumns[2] = {0x22, 0xde};

ProcessKind gPickedEntryScreenRecord = {CreatePickedEntryScreen, 0x151, 0x151};

u8 gRemainingCountTable[40] = {
    0xa,  5,    2,   0, 0x14, 0xa,  5,    0, 0x1e, 0xf,  7,    0, 0x28, 0x14, 0xa,  0, 0x32, 0x19, 0xc,  0,
    0x3c, 0x1e, 0xf, 0, 0x46, 0x23, 0x11, 0, 0x50, 0x28, 0x14, 0, 0x5a, 0x2d, 0x16, 0, 0x64, 0x32, 0x19, 0,
};
