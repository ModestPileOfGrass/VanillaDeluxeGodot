#include "coop.h"  // PORT: coop
#include "main/view_bounds_checks.h"
#include "ov001/startup_screen.h"
#include "types.h"
#include "ov001/no_level_fade.h"
#include "ov001/main_bg0_char_data.h"
#include "ov001/main_bg_palette.h"
#include "ov001/main_bg0_scr_data.h"
#include "ov001/sub_bg2_char_data.h"
#include "ov001/sub_bg_palette.h"
#include "ov001/sub_bg2_scr_data.h"
#include "main/system_init_and_sleep.h"
#include "main/touch_record.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "autoload_2/process_create_delete.h"
#include "main/second_startup_screen.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/archive_slots.h"
#include "main/sound_requests.h"
#include "main/textured_strip.h"
#include "ov001/common.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "uncompress_to_halfwords.h"
#include "main/input_repeat.h"
#include "timing.h"
#include "main/sound_ids.h"

u8 gStartupThreadDone;

ProcessKind gStartupScreenRecord = {CreateStartupScreen, 0, 7};

void InitFileIdRangeFromBuildtime(void) {
    SetFileIdCount(FILE_TABLE_ENTRY_END_FILE_ID);
    u16 buildtimeFileId = GetFileIdByPath((const u8 *) "/BUILDTIME");
    u32 fileIdOffset = buildtimeFileId - 1;
    RefreshFileIdOffset(1, buildtimeFileId);
    for (u32 i = 0; i < FILE_TABLE_ENTRY_END_FILE_ID; i++) {
        RefreshFileIdOffset(i, (u16) (i + fileIdOffset));
    }
}

Process *CreateStartupScreen(void) {
    return new StartupScreen();
}

s32 StartupScreen::TryInitOnCreate() {
    gScreenTransitionHolder.mScreenTransition.SetupTransition(SCREEN_TRANSITION_MODE_BRIGHTNESS_BLEND, 1, 0);
    if (GetStartupScreenValue() == 0) {
        ::DisableEachBank();
        GX_SetBankForBG(1);
        GX_SetBankForOBJ(2);
        GX_SetBankForSubBG(4);
        GX_SetBankForSubOBJ(8);
        reg_GX_DISPCNT = reg_GX_DISPCNT & 0xffcfffef;
        reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT & 0xffcfffef;
        GX_SetGraphicsMode(1, 0, 0);
        GXS_SetGraphicsMode(0);
        reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
        reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
        GX_DispOn();
        reg_GXS_DB_DISPCNT = reg_GXS_DB_DISPCNT | 0x10000;
        reg_G2_BG0CNT = (reg_G2_BG0CNT & ~3) | 1;
        reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x1700;
        reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
        reg_G2_BG0OFS = 0;
        UncompressToHalfwords(gMainBg0CharData, G2_GetBG0CharPtr());
        GX_LoadBGPltt(gMainBgPalette, 0, 0x200);
        UncompressToHalfwords(gMainBg0ScrData, G2_GetBG0ScrPtr());
        reg_G2_BG3CNT = reg_G2_BG3CNT & ~3;
        reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x1100;
        reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
        reg_G2_BG3OFS = 0;
        reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~3;
        reg_G2S_DB_BG0CNT = reg_G2S_DB_BG0CNT & ~0x40;
        reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x18;
        reg_G2_BG0OFS = 0;
        reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~3;
        reg_G2S_DB_BG1CNT = reg_G2S_DB_BG1CNT & ~0x40;
        reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x118;
        reg_G2_BG1OFS = 0;
        reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~3;
        reg_G2S_DB_BG2CNT = reg_G2S_DB_BG2CNT & ~0x40;
        reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x310;
        reg_G2_BG2OFS = 0;
        UncompressToHalfwords(gSubBg2CharData, G2S_GetBG2CharPtr());
        GXS_LoadBGPltt(gSubBgPalette, 0, 0x20);
        UncompressToHalfwords(gSubBg2ScrData, G2S_GetBG2ScrPtr());
        gDispcntLayerBits = 1;
        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x400;
    }
    if (GetStartupScreenValue() == 0) {
        mTimer = STARTUP_SCREEN_FIRST_CHECK_DELAY_FRAMES;
    } else {
        mTimer = 0;
    }
    mState = 0;
    mSelectionOffTimer = 0;
    mStateHoldTimer = 0;
    SetIrqsPerFrame(1);
    if (GetStartupScreenValue() == 0) {
        ResetHeapAndLoadSeqAndGroupZero(-1);
        StartSoundId(SE_SYS_NINTENDO_LOGO, NULL);
    }
    gStartupThreadDone =
        StartThreadOrRunDirectly((void (*)(u32)) InitSoundLoadOverlayFilesAndHooks, 0, 0xf, NULL, 0x1000);
    if (GetStartupScreenValue() == 0) {
        gScreenTransitionHolder.mScreenTransition.mLevel[0] = 0x1000;
        gScreenTransitionHolder.mScreenTransition.mLevel[1] = 0x1000;
    }
    return 1;
}

s32 StartupScreen::Release() {
    return 1;
}

void StartupScreen::NotifyEndRequested() {}

s32 StartupScreen::DrawObject() {
    return 1;
}

static inline BOOL IsTouchRecordDownChanged(u8 i) {
    return gTouchRecords[i].mDown != 0 && gTouchRecords[i].mDownChanged != 0;
}

s32 StartupScreen::AdvanceOnExecute() {
    u32 pressedBits;
    s32 timerStep;
    timerStep = gIrqsPerFrame;
    pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    DecrementHalfwordUnlessZero(&mTimer);
    if (gStartupThreadDone == 0) {
        gStartupThreadDone = TryFreeThreadStackIfTerminated();
        if (gStartupThreadDone == 0) {
            return 1;
        }
        InitTextRendering();
    }
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() != 0) {
        if (mSelectionOffTimer != 0) {
            mSelectionOffTimer -= timerStep;
            if (mSelectionOffTimer == 0) {
                RefreshSelectionTiles();
            }
        }
        if (mStateHoldTimer != 0) {
            mStateHoldTimer -= timerStep;
            return 1;
        }
        switch (mState) {
            case 0:
            case STARTUP_SCREEN_STATE_TIMER_CHECK_RESULTS:
                if (mTimer == 0) {
                    RefreshResultMasks();
                    if (mResultMasks[1] != 0) {
                        RequestSaveResetSceneAndClearFlag(6);
                    } else if (mResultMasks[3] != 0) {
                        RequestSaveResetSceneAndClearFlag(8);
                    } else if (mResultMasks[2] != 0) {
                        if (mResultMasks[2] & 0x1000) {
                            RequestSaveResetSceneAndClearFlag(mResultMasks[2] | 7);
                        } else {
                            RequestSaveResetSceneAndClearFlag(mResultMasks[2] | 5);
                        }
                    } else {
                        gButtonLayouts[0] = gSaveCache.mSlotIndexBlock.mButtonLayout;
                        SetCaptureOutputLevel(gSaveCache.mSlotIndexBlock.mCaptureOutputLevel);
                        if (gParticipantInputBits[gOwnParticipantInputIndex].mDownBits == 0xf03) {
                            RequestSaveResetSceneAndClearFlag(11);
                        } else {
                            RequestObjectAndFadeOut(coop_first_kind(), 0);  // PORT: coop, was 4
                        }
                    }
                    gScreenTransitionHolder.mScreenTransition.mUnk_5c4 = 0;
                    gScreenTransitionHolder.mScreenTransition.mFullLevelBrightness = -16;
                }
                break;
            case STARTUP_SCREEN_STATE_UNTIL_SELECTION:
            case STARTUP_SCREEN_STATE_UNTIL_RESELECTION: {
                s32 isTouchActive = IsTouchRecordDownChanged(gTouchRecordIndex);
                if (isTouchActive == 0 && (pressedBits & 0x39) == 0) {
                    break;
                }
                if ((IsTouchRecordDownChanged(gTouchRecordIndex) &&
                     (u8) (gTouchRecords[gTouchRecordIndex].mX - 0x28) < 0x50 &&
                     (u8) (gTouchRecords[gTouchRecordIndex].mY - 0x98) < 0x20) ||
                    (pressedBits & 0x20) != 0) {
                    if (mSelectedIndex == 0) {
                        mSelectionOffTimer = STARTUP_SCREEN_SELECTION_OFF_FRAMES;
                    }
                    mSelectedIndex = 0;
                    RefreshSelectionTiles();
                    StartSoundId(SE_SYS_CURSOR, NULL);
                    if ((u8) (gTouchRecords[gTouchRecordIndex].mX - 0x28) < 0x50 &&
                        (u8) (gTouchRecords[gTouchRecordIndex].mY - 0x98) < 0x20) {
                        mStateHoldTimer = STARTUP_SCREEN_HOLD_DELAY_FRAMES;
                        if (mState == STARTUP_SCREEN_STATE_UNTIL_SELECTION) {
                            mState = STARTUP_SCREEN_STATE_SELECT_SECOND_INDEX;
                        } else {
                            mState = STARTUP_SCREEN_STATE_BACKGROUND_CONTROL;
                        }
                    }
                } else if ((IsTouchRecordDownChanged(gTouchRecordIndex) &&
                            (u8) (gTouchRecords[gTouchRecordIndex].mX - 0x88) < 0x50 &&
                            (u8) (gTouchRecords[gTouchRecordIndex].mY - 0x98) < 0x20) ||
                           (pressedBits & 0x10) != 0) {
                    if (mSelectedIndex == 1) {
                        mSelectionOffTimer = STARTUP_SCREEN_SELECTION_OFF_FRAMES;
                    }
                    mSelectedIndex = 1;
                    RefreshSelectionTiles();
                    StartSoundId(SE_SYS_CURSOR, NULL);
                    if ((u8) (gTouchRecords[gTouchRecordIndex].mX - 0x88) < 0x50 &&
                        (u8) (gTouchRecords[gTouchRecordIndex].mY - 0x98) < 0x20) {
                        mStateHoldTimer = STARTUP_SCREEN_HOLD_DELAY_FRAMES;
                        mState = STARTUP_SCREEN_STATE_SET_LAYER_BITS;
                    }
                } else if ((pressedBits & 9) != 0) {
                    mSelectionOffTimer = STARTUP_SCREEN_SELECTION_OFF_FRAMES;
                    mStateHoldTimer = STARTUP_SCREEN_HOLD_DELAY_FRAMES;
                    RefreshSelectionTiles();
                    StartSoundId(SE_SYS_CURSOR, NULL);
                    if (mSelectedIndex == 0) {
                        if (mState == STARTUP_SCREEN_STATE_UNTIL_SELECTION) {
                            mState = STARTUP_SCREEN_STATE_SELECT_SECOND_INDEX;
                        } else {
                            mState = STARTUP_SCREEN_STATE_BACKGROUND_CONTROL;
                        }
                    } else {
                        mState = STARTUP_SCREEN_STATE_SET_LAYER_BITS;
                    }
                }
                break;
            }
            case STARTUP_SCREEN_STATE_SELECT_SECOND_INDEX:
                mSelectedIndex = 1;
                RefreshSelectionTiles();
                mState = STARTUP_SCREEN_STATE_UNTIL_RESELECTION;
                break;
            case STARTUP_SCREEN_STATE_BACKGROUND_CONTROL: {
                reg_G2S_DB_BG1CNT = (reg_G2S_DB_BG1CNT & 0x43) | 0x218;
                mDispcntTimer = 2 * FRAMES_PER_SECOND;
                mState = STARTUP_SCREEN_STATE_UNTIL_DISPCNT_TIMER;
                break;
            }
            case STARTUP_SCREEN_STATE_UNTIL_DISPCNT_TIMER:
                if (mDispcntTimer != 0) {
                    mDispcntTimer -= timerStep;
                    if (mDispcntTimer != FRAMES_PER_SECOND && mDispcntTimer == 0) {
                        u32 layerBits = (reg_GXS_DB_DISPCNT & 0x1f00) >> 8;
                        layerBits &= ~3;
                        layerBits |= 4;
                        reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (layerBits << 8);
                        mTimer = FRAMES_PER_SECOND;
                        mState = STARTUP_SCREEN_STATE_TIMER_CHECK_RESULTS;
                    }
                }
                break;
            case STARTUP_SCREEN_STATE_SET_LAYER_BITS: {
                u32 layerBitsAgain = (reg_GXS_DB_DISPCNT & 0x1f00) >> 8;
                layerBitsAgain &= ~3;
                layerBitsAgain |= 4;
                reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | (layerBitsAgain << 8);
                mTimer = FRAMES_PER_SECOND;
                mState = 0;
                break;
            }
            case STARTUP_SCREEN_STATE_RESET_WRITE_BLOCKS:
                mTimer -= timerStep;
                if (mTimer == 0) {
                    if (TryResetAndWriteSlotAndValueBlocks() == 0) {
                        mState = STARTUP_SCREEN_STATE_WRITE_FAILED;
                    } else {
                        gScreenTransitionHolder.mScreenTransition.mUnk_5c4 = 0;
                        gScreenTransitionHolder.mScreenTransition.mFullLevelBrightness = -16;
                        RequestObjectAndFadeOut(4, 0);
                    }
                }
                break;
            case STARTUP_SCREEN_STATE_WRITE_FAILED:
                break;
        }
    }
    return 1;
}

void StartupScreen::RefreshSelectionTiles() {
    s32 i;
    for (i = 0; i < 2; i++) {
        u16 paletteBits = (i == mSelectedIndex && mSelectionOffTimer == 0) ? (0x2000) : (0x1000);
        u16 *rowPtr = SUB_BG1_SCR_U16() + 0x260 + i * 16;
        s32 j;
        for (j = 0; j < 16; j++) {
            rowPtr[j] = paletteBits + (rowPtr[j] & 0x3ff);
            u16 *entryPtr = rowPtr + (u32) j;
            entryPtr[0x20] = paletteBits + (entryPtr[0x20] & 0x3ff);
            entryPtr[0x40] = paletteBits + (entryPtr[0x40] & 0x3ff);
            entryPtr[0x60] = paletteBits + (entryPtr[0x60] & 0x3ff);
        }
    }
}

void StartupScreen::RefreshResultMasks() {
    s32 i;
    for (i = 0; i < 5; i++) {
        mResultMasks[i] = 0;
    }
    for (i = 0; i < 3; i++) {
        s32 slotResult = StoreIndexAndReadSlotSaveBlock(i, &gSaveCache);
        if (slotResult == 0) {
            mResultMasks[0] |= 0x100 << i;
        } else if (slotResult == BACKUP_READ_RESULT_RESET_AND_WRITE) {
            if (TryResetAndWriteSlotSaveBlock(gSaveCache.mSlotIndexBlock.mSlotIndex, &gSaveCache) == 0) {
                mResultMasks[3] |= 0x100 << i;
            } else {
                mResultMasks[0] |= 0x100 << i;
            }
        } else if (slotResult == 2) {
            mResultMasks[2] |= 0x100 << i;
        } else {
            mResultMasks[1] |= 0x100 << i;
        }
    }
    s32 firstExtraResult = ReadValueTableBlock(&gSaveCache.mValueTableBlock);
    if (firstExtraResult == 0) {
        mResultMasks[0] |= 0x800;
    } else if (firstExtraResult == BACKUP_READ_RESULT_RESET_AND_WRITE) {
        if (TryResetAndWriteMarkedValueTable() == 0) {
            mResultMasks[3] |= 0x800;
        } else {
            mResultMasks[0] |= 0x800;
        }
    } else if (firstExtraResult == 2) {
        mResultMasks[2] |= 0x800;
    } else {
        mResultMasks[1] |= 0x800;
    }
    s32 secondExtraResult = ReadSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
    if (secondExtraResult == 0) {
        mResultMasks[0] |= 0x1000;
    } else if (secondExtraResult == BACKUP_READ_RESULT_RESET_AND_WRITE) {
        if (TryResetAndWriteMarkedSlotIndex() == 0) {
            mResultMasks[3] |= 0x1000;
        } else {
            mResultMasks[0] |= 0x1000;
        }
    } else if (secondExtraResult == 2) {
        mResultMasks[2] |= 0x1000;
    } else {
        mResultMasks[1] |= 0x1000;
    }
}
