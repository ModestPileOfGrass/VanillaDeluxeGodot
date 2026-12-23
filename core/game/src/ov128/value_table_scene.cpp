#include "ov128/value_table_scene.h"
#include "ov128/two_camera_scene.h"
#include "types.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "ov128/common.h"
#include "ov128/value_table_scene_state_machine.h"
#include "autoload_2/sine_table.h"
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/text_rendering.h"
#include "main/course_table.h"
#include "main/common.h"
#include "ov127/matrix_entry.h"
#include "ov130/common.h"
#include "ov130/window_fade.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "cpu_copy_clear_16.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "main/input_repeat.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "ov128/oam_source_entries.h"
#include "ov130/value_table_obj_palette.h"
#include "timing.h"
#include "main/display_and_geometry_init.h"
#include "main/sub_oam_entries.h"

ValueTableScene *gLiveObject;
s32 gScaleCycleRemaining;
s16 gNeverWrittenValue;

static inline void *GetObjVram() {
    return OBJ_VRAM_PTR;
}

static inline u8 *GetObjPlttCopy(ValueTableScene *scene) {
    return scene->mObjPlttCopy;
}

static inline s16 ComputeAbsoluteShort(s16 value) {
    if (value < 0) {
        value = -value;
    }
    return value;
}

const s32 gMaxByDigitCount[7] = {0, 9, 99, 999, 9999, 99999, 999999};

ValueTableScene::ValueTableScene() {
    mOpenCount = 0;
    mPrevOpenCount = 0;
    mUnk_24f0 = 0;
    mSecondButtonLatch = 0;
    gLiveObject = this;
    mRoundIndex = gPickedPlainEntryCell.mInitialRoundIndex;
    mUnk_251e = gNeverWrittenValue;
    mCreationParam &= 0xffff;
    mPrevTallyCount = 0;
    mTallyRiseFrames = 0;
    if (mKindNumber == 0x155 || mKindNumber == PROCESS_KIND_CHAIN_SCENE) {
        mTallyRiseFrameCount = 60;
    } else {
        mTallyRiseFrameCount = 120;
    }
    mRevealFrames = 0;
    mLatestValue = 0;
    mBestValue = 0;
    mBestValueCopy = 0;
    mInsertIndex = -1;
    SetTopValueIfLive(UnpackTableValue(GetTableSlot(), 0));
    TryLoadArchiveSlotList(gKindRecordsByNumber[mKindNumber]->mArchiveSlotList, 0, 0);
}

ValueTableScene::~ValueTableScene() {
    gLiveObject = NULL;
}

void ValueTableScene::NotifyKindButtonOpening() {}

void ValueTableScene::SetupAfterCreateGate() {}

void ValueTableScene::SetupTextAndLoadSubObjChars(s32 unusedArgument) {
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x4f00;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    SetMainBg1Scroll(0, 200);
    gMainDispcntFlags = gMainDispcntFlags & ~2;
    MIi_CpuClearFast(0, G2_GetBG1CharPtr(), 32);
    MIi_CpuClearFast(0, G2_GetBG1ScrPtr(), 2048);
    u8 *backgroundChars = BG1_CHAR_U8();
    u16 *backgroundScreen = BG1_SCR_U16();
    SetupTextTargetsAndClearMap(backgroundChars, 128, 0, backgroundScreen + 1024, 100, 24, 12);
    RenderTextToScreenMap(161, 0, 0, 1, 0);
    MIi_CpuClear16(0xffff, BG_PLTT_U8 + 0x1e, 2);
    mSavedSubObjBank = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(256);
    LoadCompressedFileInto(FILE_MG_COMMON_US_D_2D_MGVS_MENU_1P_COMMON_NCG_BIN, SUB_OBJ_VRAM_PTR);
    UploadObjPltt(222, mObjPaletteIndex, 0);
    GX_SetBankForSubOBJ(mSavedSubObjBank);
}

void ValueTableScene::SetupBanksAndLoadObjFiles() {
    gScreenGap = 0;
    reg_GXS_DB_DISPCNT |= 0x10000;
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & 0xffcfffef;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    DisableAllVramBanks();
    ClearBgScrolls();
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    GX_SetBankForBG(3);
    GX_SetBankForOBJ(16);
    gMainDispcntFlags = 16;
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    void *loadedFile = LoadFileToHeapAndStoreCache(FILE_MG_COMMON_US_D_2D_MG_COMMON_NCG_BIN);
    u16 *mainObjVram = OBJ_VRAM_U16;
    u16 *subObjVram = SUB_OBJ_VRAM_U16;
    UncompressToHalfwords(loadedFile, mainObjVram + 0x2000);
    UncompressToHalfwords(loadedFile, subObjVram + 0x2000);
    FreeBlockIfNotNull(loadedFile);
    loadedFile = LoadFileToHeapAndStoreCache(FILE_MG_COMMON_D_2D_MG_COMMON_NCL_BIN);
    FlushCacheRangeOrAll(loadedFile, 256);
    GX_LoadOBJPltt(loadedFile, 256, 256);
    GXS_LoadOBJPltt(loadedFile, 256, 256);
    FreeBlockIfNotNull(loadedFile);
    gSubDispcntFlags = 16;
    ResetButtonsParticlesAndTileSlots();
    RemoveButtonsOfKind(47);
    SetIrqsPerFrame(1);
}

void ValueTableScene::DrawTally(s32 unusedA, s32 unusedB, s32 unusedC) {
    DrawTallyForCount(mTallyCount);
}

void ValueTableScene::DrawShownAmount(s32 drawX, s32 drawY, s32 drawMode) {
    DrawFixedEntryOnScreen(drawX, drawY, drawMode, -1);
    if (mShownAmount < 100) {
        DrawNumberUncapped(drawX + 18, drawY, mShownAmount, drawMode, -1, 2, 0);
    } else {
        DrawNumber(drawX + 12, drawY, mShownAmount, drawMode, -1, 2, 50);
    }
}

void ValueTableScene::AddToTargetAmount(s32 amount) {
    s32 newAmount = mTargetAmount + amount;
    if (newAmount < 0) {
        newAmount = 0;
    } else if (newAmount > 9999) {
        newAmount = 9999;
    }
    mTargetAmount = newAmount;
}

void ValueTableScene::RemoveFromTargetAmount(s32 amount) {
    s32 newAmount = mTargetAmount - amount;
    if (newAmount < 0) {
        newAmount = 0;
    } else if (newAmount > 9999) {
        newAmount = 9999;
    }
    mTargetAmount = newAmount;
}

void AddToTargetAmountIfLive(s32 amount) {
    if (gLiveObject == NULL) {
        return;
    }
    gLiveObject->AddToTargetAmount(amount);
}

void RemoveFromTargetAmountIfLive(s32 amount) {
    if (gLiveObject == NULL) {
        return;
    }
    gLiveObject->RemoveFromTargetAmount(amount);
}

void DrawNumberAndEntry(s32 value, s32 digitCount) {
    s32 column = 244;
    if (value >= gMaxByDigitCount[digitCount]) {
        value = gMaxByDigitCount[digitCount];
    }
    DrawNumber(column, 12, value, 1, -1, 1, 10);
    DrawEntriesOnUpper(gOamSourceEntries[4], column -= (68 - ((6 - digitCount) << 3)), 12, -1, -1);
}

void DrawEntryAndNumber(s32 value) {
    DrawEntriesOnUpper(gOamSourceEntries[8], 32, 12, -1, -1);
    DrawNumber(72, 12, value, 1, -1, 2, 10);
}

void ValueTableScene::DrawValueByKind(s32 drawX, s32 drawY, s32 value) {
    s32 cappedNumber = 0;
    if (gPickedPlainEntryCell.mKind == PLAIN_ENTRY_KIND_SIXTIETHS_ROWS) {
        if (value < 0) {
            return;
        }
        DrawNumber(drawX - 24, drawY, value / 60, cappedNumber, -1, 1, 10);
        DrawEntriesOnLower(gOamSourceEntries[7], drawX - 16, drawY, -1, -1);
        DrawNumber(drawX - 8, drawY, (value % 60) * 100 / 600, 0, -1, 1, 10);
        DrawNumber(drawX, drawY, (value % 60) * 100 / 60 % 10, 0, -1, 1, 10);
        return;
    }
    if (gPickedPlainEntryCell.mKind == PLAIN_ENTRY_KIND_CAPPED_ROWS) {
        cappedNumber = 1;
    }
    switch (gPickedPlainEntryCell.mKind) {
        case PLAIN_ENTRY_KIND_PREFIXED_ROWS:
            DrawEntriesOnLower(gOamSourceEntries[9], 88, drawY, -1, -1);
            DrawEntriesOnLower(gOamSourceEntries[1], 104, drawY, -1, -1);
            break;
        case PLAIN_ENTRY_KIND_SINGLE_ROW:
            DrawEntriesOnLower(gOamSourceEntries[2], 88, drawY, -1, -1);
            DrawEntriesOnLower(gOamSourceEntries[1], 104, drawY, -1, -1);
            break;
        case PLAIN_ENTRY_KIND_CAPPED_ROWS:
            cappedNumber = 1;
            break;
    }
    if (cappedNumber == 1) {
        drawX -= 4;
    }
    if (value < 0) {
        return;
    }
    if (cappedNumber == 1) {
        DrawNumber(drawX, drawY, value, 0, -1, 1, 10);
    } else {
        DrawNumberUncapped(drawX, drawY, value, 0, -1, 1, 0);
    }
}

void ValueTableScene::DrawValueTable() {
    s32 rowY = 40;
    s32 insertIndex;
    s32 row;
    mRevealFrames++;
    if (mRevealFrames >= 140) {
        mRevealFrames = 100;
    }
    insertIndex = GetInsertIndex(mBestValueCopy);
    if (insertIndex >= 0) {
        for (row = 0; row < insertIndex; row++) {
            if (mRevealFrames >= (5 - row) * 20) {
                DrawValueByKind(168, rowY, UnpackTableValue(GetTableSlot(), row));
            }
            rowY += 24;
        }
        if (mRevealFrames >= (5 - insertIndex) * 20) {
            if (mRevealFrames < 100 || mRevealFrames - 100 < 20) {
                DrawValueByKind(168, rowY, mBestValueCopy);
            } else {
                DrawValueByKind(168, rowY, -1);
            }
        }
        row = insertIndex + 1;
        rowY += 24;
        for (; row < 5; row++) {
            if (mRevealFrames >= (5 - row) * 20) {
                DrawValueByKind(168, rowY, UnpackTableValue(GetTableSlot(), row));
            }
            rowY += 24;
        }
        return;
    }
    for (row = 0; row < 5; row++) {
        if (mRevealFrames >= (5 - row) * 20) {
            DrawValueByKind(168, rowY, UnpackTableValue(GetTableSlot(), row));
        }
        rowY += 24;
    }
    if (mRevealFrames < 100) {
        return;
    }
    if (mRevealFrames - 100 < 20) {
        DrawValueByKind(168, rowY + 16, -1);
    } else {
        DrawValueByKind(168, rowY + 16, mBestValueCopy);
    }
}

void ValueTableScene::DrawTallyForCount(s32 count) {
    s32 drawY;
    if (mPrevTallyCount < count) {
        mTallyRiseFrames = 1;
        mPrevTallyCount = count;
        StartSound(NCS_SE_MGS_STAR2);
    } else if (mPrevTallyCount > count) {
        mTallyRiseFrames = 0;
        mPrevTallyCount = count;
    } else if (mTallyRiseFrames > 0) {
        if (GetScreenMode() == 2) {
            mTallyRiseFrames += 2;
        } else {
            mTallyRiseFrames += 1;
        }
    }
    drawY = 168;
    if (count < 5) {
        drawY -= 8;
        for (s32 markIndex = 0; markIndex < count; markIndex++) {
            if (markIndex == count - 1 && mTallyRiseFrames > 0 && mTallyRiseFrames % 60 >= 30) {
                break;
            }
            DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
            drawY -= 16;
        }

        if (mTallyRiseFrames >= mTallyRiseFrameCount) {
            mTallyRiseFrames = 0;
        }
        return;
    }
    if (count == 5) {
        if (mTallyRiseFrames == 0) {
            DrawNumber(240, drawY, 5, 1, 0, 0, 20);
            DrawEntriesOnUpper(gOamSourceEntries[20], 240, drawY, -1, -1);
        } else if (mTallyRiseFrames < mTallyRiseFrameCount) {
            drawY -= 8;
            for (s32 markIndex = 0; markIndex < 4; markIndex++) {
                DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
                drawY -= 16;
            }

            if (mTallyRiseFrames % 60 < 30) {
                DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
            }
        } else {
            drawY -= (mTallyRiseFrameCount + 32 - mTallyRiseFrames) / 4;
            for (s32 markIndex = 0; markIndex < 5; markIndex++) {
                DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
                drawY -= (mTallyRiseFrameCount + 32 - mTallyRiseFrames) / 2;
            }
        }
        if (GetScreenMode() == 2) {
            if (mTallyRiseFrames == mTallyRiseFrameCount || mTallyRiseFrames == mTallyRiseFrameCount + 1) {
                StartSound(NCS_SE_MGS_STAR1);
            }
        } else if (mTallyRiseFrames == mTallyRiseFrameCount) {
            StartSound(NCS_SE_MGS_STAR1);
        }
        if (mTallyRiseFrames >= mTallyRiseFrameCount + 32) {
            mTallyRiseFrames = 0;
        }
        return;
    }
    if (count % 5 == 0) {
        if (mTallyRiseFrames == 0) {
            DrawNumber(240, drawY, count, 1, 0, 0, 20);
            DrawEntriesOnUpper(gOamSourceEntries[20], 240, drawY, -1, -1);
        } else if (mTallyRiseFrames < mTallyRiseFrameCount) {
            DrawNumber(240, drawY, count - 5, 1, 0, 0, 20);
            DrawEntriesOnUpper(gOamSourceEntries[20], 240, drawY, -1, -1);
            drawY -= 24;
            for (s32 markIndex = 0; markIndex < 5; markIndex++) {
                if (markIndex == 4 && mTallyRiseFrames > 0 && mTallyRiseFrames % 60 >= 30) {
                    break;
                }
                DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
                drawY -= 16;
            }

        } else {
            DrawNumber(240, drawY, count - 5, 1, 0, 0, 20);
            DrawEntriesOnUpper(gOamSourceEntries[20], 240, drawY, -1, -1);
            drawY -= (mTallyRiseFrameCount + 32 - mTallyRiseFrames) / 4;
            for (s32 markIndex = 0; markIndex < 5; markIndex++) {
                drawY -= (mTallyRiseFrameCount + 32 - mTallyRiseFrames) / 2;
                DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
            }
        }
        if (GetScreenMode() == 2) {
            if (mTallyRiseFrames == mTallyRiseFrameCount || mTallyRiseFrames == mTallyRiseFrameCount + 1) {
                StartSound(NCS_SE_MGS_STAR1);
            }
        } else if (mTallyRiseFrames == mTallyRiseFrameCount) {
            StartSound(NCS_SE_MGS_STAR1);
        }
        if (mTallyRiseFrames >= mTallyRiseFrameCount + 32) {
            mTallyRiseFrames = 0;
        }
        return;
    }
    DrawNumber(240, drawY, count / 5 * 5, 1, 0, 0, 20);
    DrawEntriesOnUpper(gOamSourceEntries[20], 240, drawY, -1, -1);
    drawY -= 24;
    for (s32 markIndex = 0; markIndex < count % 5; markIndex++) {
        if (markIndex == count % 5 - 1 && mTallyRiseFrames > 0 && mTallyRiseFrames % 60 >= 30) {
            break;
        }
        DrawEntriesOnUpper(gOamSourceEntries[9], 240, drawY, -1, -1);
        drawY -= 16;
    }

    if (mTallyRiseFrames >= mTallyRiseFrameCount) {
        mTallyRiseFrames = 0;
    }
}

void ValueTableScene::DrawBlinkingEntries() {
    if (mIsEntryEnabled == 0) {
        return;
    }
    if (mBlinkCycles < 4) {
        mEntryBlinkFrames++;
        if (mEntryBlinkFrames >= 48) {
            mEntryBlinkFrames = 0;
            mBlinkCycles++;
        }
        if (mEntryBlinkFrames >= 24) {
            return;
        }
    }
    DrawEntriesOnUpper(gOamSourceEntries[16], 192, 176, -1, -1);
}

void StartStateAndClearRevealIfLive(s32 state) {
    if (gLiveObject == NULL) {
        return;
    }
    gLiveObject->mStateMachine.StartState(state);
    gLiveObject->mRevealFrames = 0;
}

BOOL ValueTableScene::TryPassCreateGate() {
    if (EndFadeProcess::TryPassCreateGate() == 0) {
        return FALSE;
    }
    if (GetScreenMode() == 0) {
        FlushAndDisableG3x();
    } else {
        FlushAndEnableG3x();
    }
    if (gLiveObject != NULL) {
        gLiveObject->mUnk_a4 = 0;
    }
    mTallyCount = 0;
    mHighestTallyCount = 0;
    mTopValueBeaten = 0;
    ResetCoordsAndOverrideKind();
    SetupBanksAndLoadObjFiles();
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(0);
    gMainDispcntBits13to15 = 0;
    gSubDispcntBits13to15 = 0;
    SetupAfterCreateGate();
    mLinkLevelTileIndex = 512;
    mObjPaletteIndex = 14;
    return TRUE;
}

void ValueTableScene::ProcessCreateResult(s32 result) {
    SetupTextAndLoadSubObjChars(result);
    StopMusicIfKindZeroElseStart();
    Scene::ProcessCreateResult(result);
}

void ValueTableScene::ProcessDeleteResult(s32 result) {
    if (result == 2) {
        AddToTableIfLive();
        RemoveButtonsOfKind(47);
        if (mOpenCount != 0) {
            RestoreSavedVolumeTargets();
            StopMusic(1);
        }
        UnloadArchiveSlotList(gKindRecordsByNumber[mKindNumber]->mArchiveSlotList);
    }
    Scene::ProcessDeleteResult(result);
}

BOOL ValueTableScene::TryPassExecuteGate() {
    if (EndFadeProcess::TryPassExecuteGate() == 0) {
        return FALSE;
    }
    if (gLastSetObjectFade->IsFadeClear() != 0) {
        if (TryFindPressedParticipant(NULL, 8) != 0 || TryFindPressedParticipant(NULL, 4) != 0 ||
            TryFindPressedParticipant(NULL, 1) != 0 || TryFindPressedParticipant(NULL, 2) != 0) {
            if (GetOpenCount() != 0) {
                if (mButtonChoice < 0) {
                    CloseButtonPanel();
                }
            } else if (TryGetDownTouchIndex(NULL) == 0 && gWasKindOneOrTwoPressed == 0) {
                OpenButtonPanel();
            }
        }
    }
    if (GetOpenCount() != 0) {
        AdvanceButtons();
        return FALSE;
    }
    if (mPrevOpenCount != 0) {
        return FALSE;
    }
    if (mStateMachine.mStopped == 0) {
        mStateMachine.AdvanceTimerAndHandlerFunc();
        AdvanceTouchButtons();
    }
    AdvanceParticlePool();
    if (mIsFadeClearSkipped == 0) {
        if (gLastSetObjectFade->IsFadeClear() == 0) {
            return FALSE;
        }
    }
    ApproachTargetValue(&mShownAmount, mTargetAmount, gIrqsPerFrame);
    mEntryAlternateTimer++;
    if (mEntryAlternateTimer >= 40) {
        mEntryAlternateTimer = 0;
    }
    return TRUE;
}

s32 ValueTableScene::AdvanceOnExecute() {
    return 1;
}

s32 ValueTableScene::TryPassDrawGate() {
    if (EndFadeProcess::TryPassDrawGate() == 0) {
        return 0;
    }
    if (GetOpenCount() != 0) {
        DrawButtonsAndScaledEntries();
        return 0;
    }
    if (mStateMachine.mStopped == 0) {
        DrawTouchButtons();
        mStateMachine.DrawByDrawFunc();
    }
    DrawParticlePool();
    DrawBlinkingEntries();
    return 1;
}

s32 ValueTableScene::DrawObject() {
    return 1;
}

void ValueTableScene::NotifyEndRequested() {}

// Screen mode: 0 leaves 3D rendering off, 1 turns it on, 2 also keeps one tile slot table (see TwoCameraScene).
s32 ValueTableScene::GetScreenMode() {
    return 0;
}

s32 ValueTableScene::GetOpenCount() {
    return mOpenCount;
}

void ValueTableScene::OpenButtonPanel() {
    mOpenCount++;
    if (mOpenCount != 1) {
        return;
    }
    SaveAndEqualizeVolumeTargets();
    mFirstButtonPos.mPosX = -128;
    mFirstButtonPos.mPosY = 64;
    mSecondButtonPos.mPosX = 384;
    mSecondButtonPos.mPosY = 128;
    mThirdButtonPos.mPosX = 128;
    mThirdButtonPos.mPosY = 240;
    mIsEntryEnabled = 0;
    mButtonChoice = -1;
    mButtonChoiceProgress = 0;
}

void ValueTableScene::SaveDisplayAndUploadPanelGraphics() {
    if (GetScreenMode()) {
        FlushAndDisableG3x();
    }
    mSavedPowcntFlag = (reg_GX_POWCNT & 0x8000) >> 15;
    mSavedMainDispcntBits = gMainDispcntFlags;
    mSavedSubDispcntBits = gSubDispcntFlags;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    gMainDispcntFlags = 0;
    gSubDispcntFlags = 0;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x1f00;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0x1f00;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0xe000;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0xe000;
    mSavedSubObjBank = GX_GetBankForSubOBJ();
    GX_SetBankForSubOBJ(256);
    MIi_CpuCopy32(OBJ_PLTT_U8 + 0x20, mObjPlttCopy, 480);
    MIi_CpuCopy32(SUB_OBJ_PLTT_PTR, GetObjPlttCopy(this) + 0x300, 64);
    GX_LoadOBJPltt(gValueTableObjPltt, 32, 160);
    GXS_LoadOBJPltt(gSubObjPalette, 0, 64);
    MIi_CpuClear16(0, BG_PLTT_PTR, 2);
    MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    void *const objVram = GetObjVram();
    MIi_CpuCopy32(objVram, mObjVramCopy, 4096);
    UncompressToHalfwords(gValueTableCompressedObjHalfwords, objVram);
    FlushCacheRangeOrAll(mObjVramCopy, 4096);
    FlushCacheRangeOrAll(mObjPlttCopy, 1024);
    gMainDispcntFlags = 18;
    gSubDispcntFlags = 16;
}

void ValueTableScene::CloseButtonPanel() {
    mOpenCount--;
    if (mOpenCount == 0) {
        RestoreSavedVolumeTargets();
        if (GetScreenMode()) {
            FlushAndEnableG3x();
        }
    }
}

void ValueTableScene::RestoreDisplayAndObjCopies() {
    gMainDispcntFlags = 0;
    gSubDispcntFlags = 0;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x1f00;
    reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & ~0x1f00;
    reg_GX_POWCNT = (mSavedPowcntFlag << 15) | (reg_GX_POWCNT & ~0x8000);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0xe000) | (gMainDispcntBits13to15 << 13);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0xe000) | (gSubDispcntBits13to15 << 13);
    GX_SetBankForSubOBJ(mSavedSubObjBank);
    GX_LoadOBJPltt(mObjPlttCopy, 32, 480);
    GXS_LoadOBJPltt(GetObjPlttCopy(this) + 0x300, 0, 64);
    MIi_CpuCopy32(mObjVramCopy, OBJ_VRAM_PTR, 4096);
    gMainDispcntFlags = mSavedMainDispcntBits;
    gSubDispcntFlags = mSavedSubDispcntBits;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (gMainDispcntFlags << 8);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (gSubDispcntFlags << 8);
}

void ValueTableScene::AdvanceButtons() {
    u32 touchIndex;
    TouchPoint touchPos;
    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 0x40) || (pressedBits & 0x80) || (pressedBits & 0x20) || (pressedBits & 0x10)) {
        StartSound(NCS_SE_SYS_BUZZER);
    }
    ApproachTargetValueHalfword(&mFirstButtonPos.mPosX, 128, 16);
    ApproachTargetValueHalfword(&mSecondButtonPos.mPosX, 128, 16);
    ApproachTargetValueHalfword(&mThirdButtonPos.mPosY, 144, 5);
    touchIndex = gOwnParticipantIndex;
    if (TryGetChangedDownTouchIndex(&touchIndex) && mButtonChoice < 0) {
        touchPos.mPosX = gTouchRecords[touchIndex].mX;
        touchPos.mPosY = gTouchRecords[touchIndex].mY;
        TouchPoint firstOffset = touchPos.ComputeDifference(&mFirstButtonPos);
        TouchPoint secondOffset = touchPos.ComputeDifference(&mSecondButtonPos);
        TouchPoint thirdOffset = touchPos.ComputeDifference(&mThirdButtonPos);
        if (ComputeAbsoluteShort(firstOffset.mPosX) < 96 && ComputeAbsoluteShort(firstOffset.mPosY) < 24) {
            StartSound(NCS_SE_SYS_TITLE_BUTTON);
            mButtonChoice = 0;
            mButtonChoiceRemaining = 16;
        } else if (ComputeAbsoluteShort(secondOffset.mPosX) < 64 && ComputeAbsoluteShort(secondOffset.mPosY) < 19) {
            StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
            mButtonChoice = 1;
            mButtonChoiceRemaining = 0;
        }
    }
    if (mButtonChoice < 0) {
        return;
    }
    if (!ApproachTargetValue(&mButtonChoiceProgress, 0x10000, 0x1000)) {
        return;
    }
    if (!ApproachTargetValueHalfword(&mButtonChoiceRemaining, 0, 1)) {
        return;
    }
    switch (mButtonChoice) {
        case 0:
            CloseButtonPanel();
            break;
        case 1:
            SetActiveObjectFade(&gWindowFade);
            gWindowFade.RequestFadeKind(1);
            RequestNextScene();
            if (mSecondButtonLatch == 0) {
                StopSeqsOfFivePlayers(FRAMES_PER_SECOND);
                mSecondButtonLatch = 1;
            }
            break;
        default:
            CloseButtonPanel();
            break;
    }
}

void ValueTableScene::DrawButtonsAndScaledEntries() {
    TouchPoint *buttonPos[3];
    s32 i;
    OamSourceEntry *entry;
    s32 wavePosition;
    s32 scale;
    buttonPos[0] = &mFirstButtonPos;
    buttonPos[1] = &mSecondButtonPos;
    buttonPos[2] = &mThirdButtonPos;
    for (i = 0; i < 2; i++) {
        if (i == mButtonChoice) {
            DrawEachEntryOnLowerWithMatrix(gValueTableSceneOamEntryTable[i * 2 + 1], buttonPos[i]->mPosX,
                                           buttonPos[i]->mPosY, NULL);
        } else {
            DrawEachEntryOnLowerWithMatrix(gValueTableSceneOamEntryTable[i * 2], buttonPos[i]->mPosX,
                                           buttonPos[i]->mPosY, NULL);
        }
    }
    entry = gValueTableSceneScaledOamEntries;
    wavePosition = gScaleCycleRemaining >> 1;
    for (;;) {
        if (wavePosition >= 0 && wavePosition < 4) {
            scale = 4096 - (wavePosition << 8);
        } else if (wavePosition >= 4 && wavePosition < 8) {
            scale = 4096 - ((8 - wavePosition) << 8);
        } else {
            scale = 4096;
        }
        AddOamEntryWithScaleAndAngle(0, entry, 128, 96, -1, -1, scale, 0);
        if (entry->mUnk_06 == 0xffff) {
            break;
        }
        entry++;
        wavePosition -= 4;
    }
    gScaleCycleRemaining--;
    if (gScaleCycleRemaining < 0) {
        gScaleCycleRemaining = 50;
    }
}

s32 GetKindIfLive(void) {
    if (gLiveObject != NULL) {
        return gPickedPlainEntryCell.mKind;
    }
    return -1;
}

s32 ValueTableScene::TryContinueFrameStart() {
    return 1;
}

BOOL ValueTableScene::UpdateBeforeGeometryFlush() {
    return TRUE;
}

BOOL ValueTableScene::TryContinueVBlankWrite() {
    if (mPrevOpenCount != GetOpenCount()) {
        if (GetOpenCount() == 0) {
            RestoreDisplayAndObjCopies();
        } else if (GetOpenCount() == 1 && mPrevOpenCount == 0) {
            SaveDisplayAndUploadPanelGraphics();
        }
        mPrevOpenCount = GetOpenCount();
    }
    return TRUE;
}

s32 ValueTableScene::UpdateOnVBlank() {
    return GetOpenCount() == 0;
}

void ValueTableScene::StartNextSceneRequest() {
    RequestObjectIfChangedWithValue(0x153, 0, 0);
}

u32 ValueTableScene::GetTableSlot() {
    return (mCreationParam & 0xff00) >> 8;
}

u32 GetTopValueIfLive(void) {
    if (gLiveObject != NULL) {
        return gLiveObject->mTopValue;
    }
    return 0;
}

void SetTopValueIfLive(s32 value) {
    if (gLiveObject != NULL) {
        gLiveObject->mTopValue = value;
    }
}

u8 IsTopValueBeatenIfLive(void) {
    if (gLiveObject != NULL) {
        return gLiveObject->mTopValueBeaten;
    }
    return 0;
}

s32 GetLatestValueIfLive(void) {
    if (gLiveObject != NULL) {
        return gLiveObject->mLatestValue;
    }
    return 0;
}

void SetLatestValueAndBeatBestIfLive(u32 value) {
    u32 cap;
    if (gLiveObject == NULL) {
        return;
    }
    if (gPickedPlainEntryCell.mKind == PLAIN_ENTRY_KIND_SIXTIETHS_ROWS) {
        gLiveObject->mLatestValue = value;
        if (GetBestValueIfLive() != 0) {
            if (value >= GetBestValueIfLive()) {
                return;
            }
        }
        SetBestValueAndBeatTopIfLive(value);
    } else {
        cap = gPickedPlainEntryCell.mValueCap;
        if (cap != 0) {
            if (value > cap) {
                value = cap;
            }
        }
        gLiveObject->mLatestValue = value;
        if (value <= GetBestValueIfLive()) {
            return;
        }
        SetBestValueAndBeatTopIfLive(value);
    }
}

s32 GetBestValueIfLive(void) {
    if (gLiveObject != NULL) {
        return gLiveObject->mBestValue;
    }
    return 0;
}

void SetBestValueAndBeatTopIfLive(u32 value) {
    if (gLiveObject == NULL) {
        return;
    }
    gLiveObject->mBestValue = value;
    if (gPickedPlainEntryCell.mKind == PLAIN_ENTRY_KIND_SIXTIETHS_ROWS) {
        if (value == 0) {
            return;
        }
        if (GetTopValueIfLive() != 0) {
            if (value >= GetTopValueIfLive()) {
                return;
            }
        }
        SetTopValueIfLive(value);
        gLiveObject->mTopValueBeaten = 1;
    } else {
        if (value <= GetTopValueIfLive()) {
            return;
        }
        SetTopValueIfLive(value);
        gLiveObject->mTopValueBeaten = 1;
    }
}

void ClearTopValueBeatenIfLive(void) {
    if (gLiveObject != NULL) {
        gLiveObject->mTopValueBeaten = 0;
    }
}

void ValueTableScene::AddToTable() {
    s32 i;
    if (gPickedPlainEntryCell.mIsTableAddSkipped != 0) {
        return;
    }
    mInsertIndex = GetInsertIndexForValue(GetBestValueIfLive());
    if (mInsertIndex < 0) {
        ClearTopValueBeatenIfLive();
        mBestValueCopy = GetBestValueIfLive();
        SetBestValueAndBeatTopIfLive(0);
        return;
    }
    for (i = 4; i > mInsertIndex; i--) {
        PackTableValue(GetTableSlot(), i, UnpackTableValue(GetTableSlot(), i - 1));
    }
    PackTableValue(GetTableSlot(), mInsertIndex, GetLatestValueIfLive());
    gIsValueTableWriteRequested = 1;
    ClearTopValueBeatenIfLive();
    mBestValueCopy = GetBestValueIfLive();
    SetBestValueAndBeatTopIfLive(0);
}

void AddToTableIfLive(void) {
    if (gLiveObject == NULL) {
        return;
    }
    gLiveObject->AddToTable();
}

s32 GetTableFirstOrDefaultIfLive(void) {
    u32 first;
    if (gLiveObject != NULL) {
        first = UnpackTableValue(gLiveObject->GetTableSlot(), 0);
        if (first == 0) {
            first = gPickedPlainEntryCell.mDefaultValues[0];
        }
        return first;
    }
    return 0;
}

s32 GetTableSecondIfLive(void) {
    if (gLiveObject == NULL) {
        return 0;
    }
    return UnpackTableValue(gLiveObject->GetTableSlot(), 1);
}

void SetTableFirstTwoIfLive(s32 firstValue, s32 secondValue) {
    if (gLiveObject == NULL) {
        return;
    }
    if (firstValue <= 0) {
        firstValue = gPickedPlainEntryCell.mDefaultValues[0];
        secondValue = gPickedPlainEntryCell.mDefaultValues[1];
    } else if (firstValue > 9999) {
        firstValue = 9999;
    }
    if (secondValue <= 0) {
        secondValue = gPickedPlainEntryCell.mDefaultValues[1];
    } else if (secondValue > 9999) {
        secondValue = 9999;
    }
    if (firstValue == GetTableFirstOrDefaultIfLive() && secondValue == GetTableSecondIfLive()) {
        return;
    }
    PackTableValue(gLiveObject->GetTableSlot(), 0, firstValue);
    PackTableValue(gLiveObject->GetTableSlot(), 1, secondValue);
    gIsValueTableWriteRequested = 1;
}

s32 ValueTableScene::GetInsertIndexForValue(s32 value) {
    s32 i;
    if (gPickedPlainEntryCell.mKind == PLAIN_ENTRY_KIND_SIXTIETHS_ROWS) {
        if (value <= 0) {
            return -1;
        }
        for (i = 0; i < 5; i++) {
            if (UnpackTableValue(GetTableSlot(), i) > value) {
                return i;
            }
        }
    } else {
        for (i = 0; i < 5; i++) {
            if (UnpackTableValue(GetTableSlot(), i) < value) {
                return i;
            }
        }
    }
    return -1;
}

s32 ValueTableScene::GetInsertIndex(s32 unused) {
    return mInsertIndex;
}

void DrawFixedEntryOnScreen(s32 column, s32 row, s32 screen, s32 priority) {
    DrawEntryOnScreenWithNullMatrix(gOamSourceEntries[2], column, row, screen, priority);
}

void DrawCenteredNumberAndEntry(s32 value) {
    DrawNumberUncapped(128, 12, value, 1, -1, 0, 0);
    DrawMatrixEntryOnUpperAsIs(gOamSourceEntries[3], 96, 12, NULL);
}

void ValueTableScene::DrawAlternatingEntry(s32 drawX, s32 drawY) {
    s32 i;
    if (mEntryAlternateTimer < 20) {
        i = 14;
    } else {
        i = 15;
    }
    DrawEntriesOnLower(gOamSourceEntries[i], drawX, drawY, -1, -1);
}

void DrawNumberUncapped(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase) {
    u32 rest = value;
    s32 digitCount;
    s32 offset;
    digitCount = 0;
    while (rest != 0) {
        rest /= 10;
        digitCount++;
    }
    offset = 0;
    switch (alignment) {
        case 0:
            offset = digitCount * 8 - 8;
            break;
        case 1:
            break;
        case 2:
            offset = digitCount * 16 - 16;
            break;
    }
    if (value == 0) {
        DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[glyphBase], drawX, drawY, drawMode, drawArg);
        return;
    }
    while (value > 0) {
        DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[value % 10 + glyphBase], drawX + offset, drawY, drawMode,
                                        drawArg);
        value /= 10;
        offset -= 16;
    }
}

void DrawNumberWithMatrix(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 scale, u16 angle) {
    s32 tens;
    s32 hundreds;
    s32 thousands;
    s32 matrix[4];
    if (value >= 9999) {
        value = 9999;
    }
    thousands = 0;
    hundreds = 0;
    tens = 0;
    while (value >= 1000) {
        value -= 1000;
        thousands++;
    }
    while (value >= 100) {
        value -= 100;
        hundreds++;
    }
    while (value >= 10) {
        value -= 10;
        tens++;
    }
    WriteScaledRotationMatrix(matrix, angle, scale);
    if (thousands != 0) {
        DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[thousands], drawX - 48, drawY, drawMode, drawArg, matrix);
        DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[hundreds], drawX - 16, drawY, drawMode, drawArg, matrix);
        DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[tens], drawX + 16, drawY, drawMode, drawArg, matrix);
        drawX += 48;
    } else if (hundreds != 0) {
        DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[hundreds], drawX - 32, drawY, drawMode, drawArg, matrix);
        DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[tens], drawX, drawY, drawMode, drawArg, matrix);
        drawX += 32;
    } else if (tens != 0) {
        DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[tens], drawX - 16, drawY, drawMode, drawArg, matrix);
        drawX += 16;
    }
    DrawMatrixEntryOnScreen(gDigitGlyphEntryLists[value], drawX, drawY, drawMode, drawArg, matrix);
}

void DrawNumber(s32 drawX, s32 drawY, s32 value, s32 drawMode, s32 drawArg, s32 alignment, s32 glyphBase) {
    s32 digits[6];
    s32 i;
    s32 j;
    if (value >= 999999) {
        value = 999999;
    }
    for (i = 0; i < 6; i++) {
        digits[i] = 0;
    }
    digits[0] = value;
    while (digits[0] >= 100000) {
        digits[5]++;
        digits[0] -= 100000;
    }
    while (digits[0] >= 10000) {
        digits[4]++;
        digits[0] -= 10000;
    }
    while (digits[0] >= 1000) {
        digits[3]++;
        digits[0] -= 1000;
    }
    while (digits[0] >= 100) {
        digits[2]++;
        digits[0] -= 100;
    }
    while (digits[0] >= 10) {
        digits[1]++;
        digits[0] -= 10;
    }
    if (glyphBase == 0) {
        glyphBase = 10;
    } else if (glyphBase == 0) {
        glyphBase = 10;
    } else if (glyphBase == 20) {
        glyphBase = 30;
    } else if (glyphBase == 10) {
        glyphBase = 10;
    }
    if (digits[5] != 0) {
        if (alignment == 0) {
            drawX -= 20;
        } else if (alignment == 1) {
            drawX -= 40;
        }
        for (j = 5, i = 0; i < 5; i++, j--) {
            DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[glyphBase + digits[j]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[4] != 0) {
        if (alignment == 0) {
            drawX -= 16;
        } else if (alignment == 1) {
            drawX -= 32;
        }
        for (i = 4, j = 0; j < 4; j++, i--) {
            DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[glyphBase + digits[i]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[3] != 0) {
        if (alignment == 0) {
            drawX -= 12;
        } else if (alignment == 1) {
            drawX -= 24;
        }
        for (i = 3, j = 0; j < 3; j++, i--) {
            DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[glyphBase + digits[i]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[2] != 0) {
        if (alignment == 0) {
            drawX -= 8;
        } else if (alignment == 1) {
            drawX -= 16;
        }
        for (i = 2, j = 0; j < 2; j++, i--) {
            DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[glyphBase + digits[i]], drawX, drawY, drawMode,
                                            drawArg);
            drawX += 8;
        }
    } else if (digits[1] != 0) {
        if (alignment == 0) {
            drawX -= 4;
        } else if (alignment == 1) {
            drawX -= 8;
        }
        DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[glyphBase + digits[1]], drawX, drawY, drawMode, drawArg);
        drawX += 8;
    }
    DrawEntryOnScreenWithNullMatrix(gDigitGlyphEntryLists[digits[0] + glyphBase], drawX, drawY, drawMode, drawArg);
}

BOOL ValueTableScene::func_v37() {
    return (mCreationParam & 0xff) != 0;
}
