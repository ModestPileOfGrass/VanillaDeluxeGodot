#include "ov130/entry_screen.h"
#include "main/scene_hooks.h"
#include "ov130/roulette_screen.h"
#include "types.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/minigames_text_screen.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "vram_load_2d_graphics.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/wireless_connection_stages.h"
#include "main/nameplate_screen.h"
#include "main/common.h"
#include "main/frame_counter.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/second_startup_screen.h"
#include "main/textured_strip.h"
#include "vram_bank_display_setup_4.h"
#include "background_pointer_getters.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "autoload_2/vector.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/end_fade_process.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/remembered_game_state.h"
#include "main/file_loading.h"
#include "main/text_rendering.h"
#include "ov130/common.h"
#include "ov130/entry_cell_tables.h"
#include "ov130/window_fade.h"
#include "ov130/hub_screen.h"
#include "ov130/quaternion.h"
#include "registers.h"
#include "vram_bank_display_setup.h"
#include "main/oam_source_entry_tables.h"
#include "timing.h"

Process *CreateRouletteScreen(void) {
    return new RouletteScreen();
}

s32 RouletteScreen::TryInitOnCreate() {
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetGraphicsMode(1, 0, 0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    mEntryIndex = GetStoredEntryIndex();
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x218;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x110;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x10;
    SetupTextTargetsAndClearMap(BG1_CHAR_U8(), 0, 15, BG1_SCR_U16(), 612, 24, 4);
    mRoundIndex = GetRoundIndex();
    if (mEntryIndex == 4) {
        if (mRoundIndex != 0) {
            RenderTextToScreenMap(132, 0, 0, 1, 0);
        } else {
            RenderTextToScreenMap(131, 0, 0, 1, 0);
        }
    } else {
        if (mRoundIndex != 0) {
            RenderTextToScreenMap(128, 0, 0, 1, 0);
            StartMusicOrStopIfNegative(18);
        } else {
            RenderTextToScreenMap(127, 0, 0, 1, 0);
        }
    }
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2_GetBG2CharPtr());
    void *fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER02_NSC_BIN, G2_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GX_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x4710;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0xc318;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x4110;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x10;
    reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
    reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 1;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 1;
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MGICONS_NCG_BIN, G2S_GetBG1CharPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN, G2S_GetBG3CharPtr());
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GXS_LoadBGPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    LoadSubBgPaletteByEntry();
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON05_NSC_BIN, G2S_GetBG0ScrPtr());
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_ICON01_NSC_BIN, G2S_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MG_MENU_COMMON_D_2D_MGVS_BG_LAYER_ICON_FRAME01_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    fileData = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(fileData, 0, 0x200);
    FreeBlockIfNotNull(fileData);
    mState = 0;
    mSequenceFrames = 0;
    mSequenceIndex = 0;
    mCursorIndex = GetCursorIndex();
    for (s32 playerIndex = 0; playerIndex < gPresentParticipantCount; playerIndex++) {
        mPlayerRows[playerIndex].InitPlayerRow(playerIndex, 0, mRoundIndex);
    }
    mRoundIndex = mRoundIndex + 1;
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    gMainDispcntFlags = 30;
    if (mEntryIndex != 4) {
        RefreshSubScreenScroll();
    }
    SetSubBg0Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    if (mEntryIndex == 4) {
        gSubDispcntFlags = 31;
    } else {
        gSubDispcntFlags = 30;
    }
    SetActiveObjectFade(&gWindowFade);
    gWindowFade.RequestFadeKind(0);
    SetIrqsPerFrame(1);
    if (mEntryIndex == 4) {
        StartMusicOrStopIfNegative(31);
    } else {
        StartMusicOrStopIfNegative(19);
    }
    return 1;
}

s32 RouletteScreen::AdvanceOnExecute() {
    u8 lastCellIndex;
    u8 entryCount;
    u32 recordCount;
    u16 objectId;
    u8 *usedFlagPtr;
    lastCellIndex = mEntryIndex == 3 ? 7 : 5;
    switch (mState) {
        case 0:
            if (AdvanceRandomSeedSyncWrapper() != 0) {
                mState = ROULETTE_SCREEN_STATE_WAIT_FADE_CLEAR;
            }
            break;
        case ROULETTE_SCREEN_STATE_WAIT_FADE_CLEAR:
            if (gLastSetObjectFade->IsFadeClear() != 0) {
                if (mEntryIndex != 4) {
                    mSpinFrameCount = (AdvanceRandomAndSetCaller() >> 16) % 120 + 120;
                    mSpinFrames = 0;
                    mMoveFrames = 0;
                    mLapCount = 0;
                    mMoveFrameCount = 6;
                    mState = ROULETTE_SCREEN_STATE_MOVE_CURSOR;
                } else {
                    mSpinFrameCount = 90;
                    mSpinFrames = 0;
                    mMoveFrames = 0;
                    mLapCount = 0;
                    mMoveFrameCount = 6;
                    mRandomEntryIndex = 0;
                    mPrevRandomEntryIndex = 5;
                    mState = ROULETTE_SCREEN_STATE_RANDOM_ENTRY_SPIN;
                }
            }
            break;
        case ROULETTE_SCREEN_STATE_RANDOM_ENTRY_SPIN:
            entryCount = gPresentParticipantCount != 2 ? 3 : 4;
            mSpinFrames = mSpinFrames + 1;
            mMoveFrames = mMoveFrames + 1;
            if (mSpinFrames < mSpinFrameCount) {
                if (mMoveFrames == mMoveFrameCount) {
                    mMoveFrames = 0;
                    mLapCount = mLapCount + 1;
                    mRandomEntryIndex = (AdvanceRandomAndSetCaller() >> 18) % entryCount;
                    if (mPrevRandomEntryIndex == mRandomEntryIndex) {
                        mRandomEntryIndex++;
                        if (mRandomEntryIndex == entryCount) {
                            mRandomEntryIndex = 0;
                        }
                    }
                    mPrevRandomEntryIndex = mRandomEntryIndex;
                    NopOnCycleStep();
                    if (mLapCount >= 1) {
                        if (mMoveFrameCount < 19) {
                            mMoveFrameCount = mMoveFrameCount + 2;
                        }
                    }
                    StartSound(NCS_SE_VS_MENU_GAMESELECT);
                }
            } else if (mMoveFrames == mMoveFrameCount) {
                mMoveFrames = 0;
                mRandomEntryIndex = (AdvanceRandomAndSetCaller() >> 18) % entryCount;
                if (mPrevRandomEntryIndex == mRandomEntryIndex) {
                    mRandomEntryIndex++;
                    if (mRandomEntryIndex == entryCount) {
                        mRandomEntryIndex = 0;
                    }
                }
                mPrevRandomEntryIndex = mRandomEntryIndex;
                NopOnCycleStep();
                mEntryIndex = mRandomEntryIndex;
                LoadSubBgPaletteByEntry();
                RefreshSubScreenScroll();
                StartSound(NCS_SE_VS_MENU_GAMEDECISION);
                StartMusicOrStopIfNegative(32);
                mTimer = 2 * FRAMES_PER_SECOND;
                mCycleFrames = 0;
                mCycleIndex = 0;
                NopOnCycleStep();
                mState = ROULETTE_SCREEN_STATE_CYCLE_UNTIL_TIMER;
            }
            break;
        case ROULETTE_SCREEN_STATE_CYCLE_UNTIL_TIMER:
            mCycleFrames = mCycleFrames + 1;
            if (mCycleFrames >= 8) {
                mCycleFrames = 0;
                mCycleIndex = mCycleIndex + 1;
                if (mCycleIndex >= 6) {
                    mCycleIndex = 0;
                }
                NopOnCycleStep();
            }
            mTimer = mTimer - 1;
            if (mTimer == 0) {
                mState = ROULETTE_SCREEN_STATE_SCROLL_SUB_BG0;
            }
            break;
        case ROULETTE_SCREEN_STATE_SCROLL_SUB_BG0:
            mCycleFrames = mCycleFrames + 1;
            if (mCycleFrames >= 8) {
                mCycleFrames = 0;
                mCycleIndex = mCycleIndex + 1;
                if (mCycleIndex >= 6) {
                    mCycleIndex = 0;
                }
                NopOnCycleStep();
            }
            SetSubBg0Scroll(gSubBg0ScrollX - 32, 0);
            if (gSubBg0ScrollX > -256) {
                break;
            }
            SetSubBg0Scroll(-256, 0);
            if (mRoundIndex - 1 != 0) {
                RenderTextToScreenMap(128, 0, 0, 1, 0);
                StartMusicOrStopIfNegative(18);
            } else {
                RenderTextToScreenMap(127, 0, 0, 1, 0);
            }
            StartMusicOrStopIfNegative(19);
            mState = ROULETTE_SCREEN_STATE_WAIT_FADE_CLEAR;
            break;
        case ROULETTE_SCREEN_STATE_MOVE_CURSOR:
            mSpinFrames = mSpinFrames + 1;
            mMoveFrames = mMoveFrames + 1;
            if (mSpinFrames < mSpinFrameCount) {
                if (mMoveFrames == mMoveFrameCount) {
                    mMoveFrames = 0;
                    mCursorIndex = mCursorIndex - 1;
                    if (mCursorIndex == 255) {
                        mCursorIndex = lastCellIndex;
                        mLapCount = mLapCount + 1;
                    }
                    if (mLapCount >= 1) {
                        if (mMoveFrameCount < 21) {
                            mMoveFrameCount = mMoveFrameCount + 2;
                        }
                    }
                    StartSound(NCS_SE_VS_MENU_GAMESELECT);
                }
            } else if (mMoveFrames == mMoveFrameCount) {
                mMoveFrames = 0;
                mCursorIndex = mCursorIndex - 1;
                if (mCursorIndex == 255) {
                    mCursorIndex = lastCellIndex;
                }
                usedFlagPtr = &gCellUsedFlags[mCursorIndex];
                switch (*usedFlagPtr) {
                    case 0:
                        *usedFlagPtr = 1;
                        StartSound(NCS_SE_VS_MENU_GAMEDECISION);
                        mSpinFrameCount = 90;
                        mSpinFrames = 0;
                        objectId = gObjectIdByEntryAndCell[mEntryIndex * 6 + mCursorIndex];
                        recordCount = (u32) gEntryCellRecordsByteSize / 10;
                        if (recordCount != 0) {
                            s32 recordIndex = 0;
                            do {
                                if (objectId == gEntryCellRecords[recordIndex].mObjectId) {
                                    gPickedRecordIndex = recordIndex;
                                    gNextObjectId = gEntryCellRecords[recordIndex].mObjectId;
                                    QueueNextObjectArchiveLoad();
                                    gPickedObjectId = gEntryCellRecords[recordIndex].mObjectId;
                                    gFirstTextIndex = gEntryCellRecords[recordIndex].mFirstTextIndex;
                                    gSecondTextIndex = gEntryCellRecords[recordIndex].mSecondTextIndex;
                                    gPickedTableIndex = gEntryCellRecords[recordIndex].mTableIndex;
                                    gPickedLevelImageGroupPlusOne =
                                        gEntryCellRecords[recordIndex].mLevelImageGroupPlusOne;
                                    break;
                                }
                                recordIndex = recordIndex + 1;
                            } while (recordIndex < recordCount);
                        }
                        LoadCursorCellPalette(0);
                        gRouletteNumberIndex = 0;
                        RenderTextToScreenMap(129, 0, 0, 1, 0);
                        mPlayingSoundId = 0;
                        mTimer = 90;
                        mState = ROULETTE_SCREEN_STATE_SECOND_PALETTE;
                        break;
                    default:
                        StartSound(NCS_SE_VS_MENU_GAMESELECT);
                        break;
                }
            }
            break;
        case ROULETTE_SCREEN_STATE_SECOND_PALETTE:
            if (mTimer != 0) {
                mTimer = mTimer - 1;
                if (mTimer == 0) {
                    LoadCursorCellPalette(1);
                    mState = ROULETTE_SCREEN_STATE_SPIN_UNTIL_FRAMES;
                }
            }
            break;
        case ROULETTE_SCREEN_STATE_SPIN_UNTIL_FRAMES:
            mSpinFrames = mSpinFrames + 1;
            if (mSpinFrames != mSpinFrameCount) {
                mPlayingSoundId = StartOrRenewSoundEntryId(mPlayingSoundId, 132, 0);
            } else {
                if (mRoundIndex == GetRoundCount()) {
                    if (GetRoundCount() < 3) {
                        gRouletteNumberIndex = (AdvanceRandomAndSetCaller() >> 16) % 3;
                    } else if (GetRoundCount() < 5) {
                        gRouletteNumberIndex = ((AdvanceRandomAndSetCaller() >> 16) & 3) + 4;
                    } else {
                        gRouletteNumberIndex = (AdvanceRandomAndSetCaller() >> 16) % 5 + 5;
                    }
                } else if (GetRoundCount() > 2) {
                    gRouletteNumberIndex = (AdvanceRandomAndSetCaller() >> 16) % 3 + 1;
                } else {
                    gRouletteNumberIndex = (AdvanceRandomAndSetCaller() >> 16) % 3;
                }
                StartSound(NCS_SE_VS_MENU_STARDECISION);
                RenderTextToScreenMap(130, 0, 0, 1, 0);
                StartMusicOrStopIfNegative(20);
                mTimer = 2 * FRAMES_PER_SECOND;
                mState = ROULETTE_SCREEN_STATE_SET_ROUND_INDEX;
            }
            break;
        case ROULETTE_SCREEN_STATE_SET_ROUND_INDEX:
            if (mTimer != 0) {
                mTimer = mTimer - 1;
            }
            if (mTimer == 0) {
                SetRoundIndex(mRoundIndex);
                SetCursorIndex(mCursorIndex);
                SetActiveObjectFade(&gWindowFade);
                gWindowFade.RequestFadeKind(0);
                RequestObjectIfChangedWithValue(0x151, 0, 0);
                gIsWindowFadePending = 1;
            }
            break;
    }
    return 1;
}

s32 RouletteScreen::DrawObject() {
    for (s32 orderIndex = gPresentParticipantCount - 1; orderIndex >= 0; orderIndex--) {
        mPlayerRows[gPlayerByOrder[orderIndex & 0xff]].DrawItem();
    }
    DrawRandomEntryAndRoundNumbers();
    DrawCursor();
    DrawRevealedNumber();
    DrawRoundNumbers(1);
    return 1;
}

s32 RouletteScreen::Release() {
    return 1;
}

void RouletteScreen::RefreshSubScreenScroll() {
    SetSubBg1Scroll(gSubBgScrollXByEntry[mEntryIndex], gSubBgScrollYByEntry[mEntryIndex]);
    if (mEntryIndex == 3) {
        SetSubBg2Scroll(256, 0);
    } else {
        SetSubBg2Scroll(0, 0);
    }
}

u8 GetRouletteNumber(void) {
    return gRouletteNumberIndex;
}

void RouletteScreen::LoadSubBgPaletteByEntry() {
    u16 *paletteData;
    if (mEntryIndex != 4) {
        paletteData = (u16 *) LoadFileToHeapAndStoreCache(gPaletteFileIdByEntry[mEntryIndex]);
        s32 rowCount;
        if (mEntryIndex == 3) {
            rowCount = 8;
        } else {
            rowCount = 6;
        }
        for (s32 rowIndex = 0; rowIndex < rowCount; rowIndex++) {
            GXS_LoadBGPltt(paletteData + rowIndex * 32, (rowIndex + 7) * 32, 32);
        }
    } else {
        paletteData = (u16 *) LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
        GXS_LoadBGPltt(paletteData + 192, 96, 96);
    }
    FreeBlockIfNotNull(paletteData);
}

void RouletteScreen::LoadCursorCellPalette(s32 useEvenRow) {
    u8 *paletteData = (u8 *) LoadFileToHeapAndStoreCache(gPaletteFileIdByEntry[mEntryIndex]);
    if (useEvenRow == 0) {
        GXS_LoadBGPltt(paletteData + (mCursorIndex * 2 + 1) * 32, (mCursorIndex + 7) * 32, 32);
    } else {
        GXS_LoadBGPltt(paletteData + mCursorIndex * 64, (mCursorIndex + 7) * 32, 32);
    }
    FreeBlockIfNotNull(paletteData);
}

void RouletteScreen::NopOnCycleStep() {}

void RouletteScreen::DrawRandomEntryAndRoundNumbers() {
    if (GetStoredEntryIndex() != 4) {
        return;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[mRandomEntryIndex + 218], 128 - gSubBg0ScrollX, 112);
    DrawRoundNumbers(0);
}

void RouletteScreen::DrawCursor() {
    s32 cellTableOffset;
    if (mEntryIndex == 3) {
        cellTableOffset = 6;
    } else {
        cellTableOffset = 0;
    }
    if (mState >= ROULETTE_SCREEN_STATE_SECOND_PALETTE) {
        mSequenceFrames = mSequenceFrames + 1;
        if ((mSequenceFrames & 7) == 0) {
            mSequenceIndex = mSequenceIndex + 1;
            mSequenceIndex = mSequenceIndex & 3;
        }
    }
    if (mState == ROULETTE_SCREEN_STATE_WAIT_FADE_CLEAR) {
        return;
    }
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[gCursorImageSequence[mSequenceIndex]],
                                gCursorCellPosX[mCursorIndex + cellTableOffset],
                                gCursorCellPosY[mCursorIndex + cellTableOffset], -1, 1);
}

void RouletteScreen::DrawRevealedNumber() {
    u8 randomNumber;
    u8 numberColumn;
    if (mState < ROULETTE_SCREEN_STATE_SPIN_UNTIL_FRAMES) {
        return;
    }
    if (mState < ROULETTE_SCREEN_STATE_SET_ROUND_INDEX) {
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[52], 104, 112, -1, 1);
        randomNumber = AdvanceRandomAndSetCaller() % 100;
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[randomNumber / 10 + 34], 136, 112, -1, 1);
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[randomNumber % 10 + 34], 152, 112, -1, 1);
        return;
    }
    if (gRouletteNumberIndex + 1 == 10) {
        numberColumn = 100;
    } else {
        numberColumn = 104;
    }
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[52], numberColumn, 112, -1, 1);
    if (gRouletteNumberIndex + 1 == 10) {
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[35], (u8) (numberColumn + 24), 112, -1, 1);
        numberColumn = numberColumn + 40;
    } else {
        numberColumn = numberColumn + 32;
    }
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[(gRouletteNumberIndex + 1) % 10 + 34], numberColumn, 112, -1, 1);
    AddOamEntriesToSecondListEx(gOamSourceEntryTable[34], (u8) (numberColumn + 16), 112, -1, 1);
}

void RouletteScreen::DrawRoundNumbers(s32 isFixed) {
    s32 fixedFlag;
    s32 scrollOffset;
    if (isFixed != 0) {
        fixedFlag = 1;
        scrollOffset = 0;
    } else {
        fixedFlag = 0;
        scrollOffset = gSubBg0ScrollX;
    }
    if (mRoundIndex != GetRoundCount()) {
        s32 imageColumn = 152 - scrollOffset;
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[50], imageColumn, 72, -1, fixedFlag);
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[mRoundIndex + 24], imageColumn, 72, -1, fixedFlag);
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[GetRoundCount() + 24], 176 - scrollOffset, 80, -1, fixedFlag);
    } else {
        AddOamEntriesToSecondListEx(gOamSourceEntryTable[151], 124 - scrollOffset, 76, -1, fixedFlag);
    }
}

u8 gCursorImageSequence[4] = {0x43, 0x44, 0x45, 0x44};

ProcessKind gKindRecord332 = {CreateRouletteScreen, 0x14c, 0x14c};

u8 gCursorCellPosX[14] = {0x20, 0x58, 0xa8, 0xe0, 0xa8, 0x58, 0x20, 0x20, 0x60, 0xa0, 0xe0, 0xe0, 0xa0, 0x60};

u8 gCursorCellPosY[14] = {0x60, 0xa0, 0xa0, 0x60, 0x20, 0x20, 0x40, 0x80, 0xa0, 0xa0, 0x80, 0x40, 0x20, 0x20};

u16 gObjectIdByEntryAndCell[26] = {
    0x169, 0x172, 0x17a, 0x179, 0x17d, 0x17e, 0x180, 0x166, 0x173, 0x177, 0x16c, 0x16d, 0x175,
    0x16e, 0x174, 0x17b, 0x176, 0x17c, 0x16a, 0x16f, 0x168, 0x171, 0x167, 0x178, 0x170, 0x17f,
};

const u32 gSubBgScrollYByEntry[4] = {0, 0, 0x100, 0x100};

const u32 gPaletteFileIdByEntry[4] = {0xd816, 0xd818, 0xd819, 0xd815};

u8 gRouletteNumberIndex;

const u32 gSubBgScrollXByEntry[4] = {0, 0x100, 0, 0x100};
