#include "ov005/save_reset_scene.h"
#include "autoload_2/process_create_delete.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "types.h"
#include "main/file_slot_loading.h"
#include "main/halt_snapshot.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/view_bounds_checks.h"
#include "main/sound_requests.h"
#include "main/text_reader_and_canvas.h"
#include "main/system_init_and_sleep.h"
#include "texture_vram_key_and_range_save.h"
#include "main/file_slot.h"
#include "main/sub_oam_entries.h"
#include "registers.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "main/input_repeat.h"
#include "main/screen_transition_process.h"
#include "timing.h"
#include "main/sound_ids.h"

const s32 gEntryValues[4] = {1, 2, 3, 4};
const u32 gEntryMaskBits[4] = {SAVE_RESET_SCENE_ENTRY_SLOT_SAVE_FIRST, 0x200, 0x400,
                               SAVE_RESET_SCENE_ENTRY_VALUE_TABLE};

Process *CreateSaveResetScene(void) {
    return new SaveResetScene();
}

ProcessKind gSaveResetSceneRecord = {CreateSaveResetScene, 0x0b, 0x12};

SaveResetScene::SaveResetScene() {}

SaveResetScene::~SaveResetScene() {}

s32 SaveResetScene::TryInitOnCreate() {
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    GX_ResetBankForBG();
    GX_ResetBankForOBJ();
    GX_ResetBankForBGExtPltt();
    GX_ResetBankForOBJExtPltt();
    GX_ResetBankForTex();
    GX_ResetBankForTexPltt();
    GX_ResetBankForClearImage();
    GX_ResetBankForSubBG();
    GX_ResetBankForSubOBJ();
    GX_ResetBankForSubBGExtPltt();
    GX_ResetBankForSubOBJExtPltt();
    GX_SetBankForTex(6);
    GX_SetBankForBG(8);
    GX_SetBankForTexPltt(0x10);
    GX_SetBankForOBJ(1);
    GX_SetBankForBGExtPltt(0x40);
    GX_SetBankForOBJExtPltt(0x20);
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~0x40;
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~0x40;
    reg_G2_BG2CNT = reg_G2_BG2CNT & ~0x40;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffbfff9f) | 0x20;
    NNS_GfdInitFrmTexVramManager(2, 1);
    NNS_GfdInitFrmPlttVramManager(0x10000, 1);
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | 0x1000;
    gDispcntLayerBits = 16;
    reg_G2_BG0CNT = reg_G2_BG0CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 3;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 1;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 2;
    gIsAlternateFileSlotsActive = 0;
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = 0;
    LoadFileTableToObjVramOnce(0);
    LoadMainObjPalette(0x75c, 0, 1);
    mMessages = LoadFileToHeapAndStoreCache(GetMessageFileId(2));
    mChoicePanel.HidePanel();
    mChoicePanel.CreateOptionTexts();
    u32 messageIndex = mCreationParam & 0xff;
    mEntryMask = mCreationParam & SAVE_RESET_SCENE_ENTRY_SLOTS_VALUE_TABLE;
    switch (messageIndex) {
        case 6:
        case 8:
        case 15:
        case 16:
        case 17:
            mState = SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD;
            break;
        case 5:
            mState = SAVE_RESET_STATE_TIMER_BEFORE_PRESS;
            mTimer = 2 * FRAMES_PER_SECOND;
            if (mEntryMask != SAVE_RESET_SCENE_ENTRY_SLOTS_VALUE_TABLE) {
                messageIndex = 0;
                ReadArgumentTextsForCheckMask();
            }
            break;
        case 0:
            mState = SAVE_RESET_STATE_TIMER_BEFORE_PRESS;
            mTimer = 2 * FRAMES_PER_SECOND;
            ReadArgumentTextsForCheckMask();
            break;
        case 7:
            mState = SAVE_RESET_STATE_TIMER_BEFORE_PRESS;
            mTimer = 2 * FRAMES_PER_SECOND;
            mEntryMask = SAVE_RESET_SCENE_ENTRY_SLOT_INDEX;
            break;
        case 11:
            mState = SAVE_RESET_STATE_CHOICE_FIRST;
            mEntryMask = SAVE_RESET_SCENE_ENTRY_ALL;
            break;
        default:
            mState = SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD;
            break;
    }
    SetupMessage(messageIndex);
    if (messageIndex == 0) {
        RefreshLineOffsetForBitCount();
    }
    StartSoundId(SE_SYS_WARNING, NULL);
    gScreenTransitionHolder.mScreenTransition.DisableSubScreenBothSlots();
    gIsEndFadeBitsActionEnabled = 0;
    return 1;
}

s32 SaveResetScene::Release() {
    FreeBlockIfNotNull(mMessages);
    ReleaseAllSlotFilesInBothSets();
    gScreenTransitionHolder.mScreenTransition.EnableSubScreenBothSlots();
    gIsEndFadeBitsActionEnabled = 1;
    return 1;
}

void SaveResetScene::NotifyEndRequested() {}

s32 SaveResetScene::DrawObject() {
    switch (mState) {
        case SAVE_RESET_STATE_CHOICE_FIRST:
        case SAVE_RESET_STATE_CHOICE_SECOND:
            mChoicePanel.DrawSelectedEdges(mSelectedIndex, 0, 0);
            break;
        case SAVE_RESET_STATE_UNTIL_PRESS:
        case SAVE_RESET_STATE_UNTIL_PRESS_AFTER_RESET:
        case SAVE_RESET_STATE_UNTIL_PRESS_NEXT_ENTRY:
            AddShiftedOamEntry(0, 0);
            break;
    }
    mChoicePanel.DrawLinesAndOptions(0, 0);
    AddShiftedOamTableWithScale(0, 0, NULL);
    return 1;
}

s32 SaveResetScene::AdvanceOnExecute() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return 1;
    }
    switch (mState) {
        case SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD:
            mState = SAVE_RESET_STATE_ENABLE_LCD_AND_HALT;
            break;
        case SAVE_RESET_STATE_ENABLE_LCD_AND_HALT:
            AdvanceEnableLcdAndHalt();
            break;
        case SAVE_RESET_STATE_TIMER_BEFORE_PRESS:
        case SAVE_RESET_STATE_TIMER_BEFORE_RESET:
        case SAVE_RESET_STATE_TIMER_AFTER_RESET:
        case SAVE_RESET_STATE_TIMER_BEFORE_NEXT_ENTRY:
            AdvanceStateTimer();
            break;
        case SAVE_RESET_STATE_UNTIL_PRESS:
        case SAVE_RESET_STATE_UNTIL_PRESS_AFTER_RESET:
        case SAVE_RESET_STATE_UNTIL_PRESS_NEXT_ENTRY:
            AdvanceUntilPressed();
            break;
        case SAVE_RESET_STATE_RESET:
            AdvanceResetState();
            break;
        case SAVE_RESET_STATE_CHOICE_FIRST:
        case SAVE_RESET_STATE_CHOICE_SECOND:
            AdvanceChoiceState();
            break;
    }
    return 1;
}

void SaveResetScene::AdvanceEnableLcdAndHalt() {
    EnableLcdPowerAndRestoreBacklight();
    HaltSkippingHaltScreen();
}

void SaveResetScene::AdvanceStateTimer() {
    if (mTimer > 0) {
        mTimer = mTimer - 1;
    } else {
        mState = mState + 1;
    }
}

void SaveResetScene::AdvanceUntilPressed() {
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) == 0) {
        return;
    }
    StartSoundId(SE_SYS_DECIDE, NULL);
    switch (mState) {
        case SAVE_RESET_STATE_UNTIL_PRESS:
            SetupMessage(9);
            mState = SAVE_RESET_STATE_TIMER_BEFORE_RESET;
            mTimer = 2 * FRAMES_PER_SECOND;
            gSleepFlags = gSleepFlags | 0x10;
            break;
        case SAVE_RESET_STATE_UNTIL_PRESS_AFTER_RESET:
            mState = SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD;
            RequestObjectAndFadeOut(4, 0);
            break;
        case SAVE_RESET_STATE_UNTIL_PRESS_NEXT_ENTRY:
            if (mEntryMask == SAVE_RESET_SCENE_ENTRY_SLOTS_VALUE_TABLE) {
                SetupMessage(5);
            } else {
                ReadArgumentTextsForCheckMask();
                SetupMessage(0);
                RefreshLineOffsetForBitCount();
            }
            mState = SAVE_RESET_STATE_TIMER_BEFORE_PRESS;
            mTimer = 2 * FRAMES_PER_SECOND;
            break;
        default:
            mState = mState + 1;
            break;
    }
}

void SaveResetScene::AdvanceResetState() {
    if (TryResetAndWriteBlocksForCheckMask() != 0) {
        u32 paramEntryMask = mCreationParam & SAVE_RESET_SCENE_ENTRY_SLOTS_VALUE_TABLE;
        if (mEntryMask == SAVE_RESET_SCENE_ENTRY_SLOT_INDEX && paramEntryMask != 0) {
            mState = SAVE_RESET_STATE_TIMER_BEFORE_NEXT_ENTRY;
            mEntryMask = paramEntryMask;
        } else {
            mState = SAVE_RESET_STATE_TIMER_AFTER_RESET;
        }
        SetupMessage(10);
        mTimer = 2 * FRAMES_PER_SECOND;
        gButtonLayouts[0] = gSaveCache.mSlotIndexBlock.mButtonLayout;
        SetCaptureOutputLevel(gSaveCache.mSlotIndexBlock.mCaptureOutputLevel);
    } else {
        SetupMessage(8);
        mState = SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD;
    }
    gSleepFlags = gSleepFlags & ~0x10;
}

void SaveResetScene::AdvanceChoiceState() {
    u16 pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if ((pressedBits & 0x20) != 0) {
        if (mSelectedIndex > 0) {
            mSelectedIndex = mSelectedIndex - 1;
            StartSoundId(SE_SYS_CURSOR, NULL);
        }
    } else if ((pressedBits & 0x10) != 0) {
        if (mSelectedIndex < 1) {
            mSelectedIndex = mSelectedIndex + 1;
            StartSoundId(SE_SYS_CURSOR, NULL);
        }
    } else if ((pressedBits & 1) != 0) {
        StartSoundId(SE_SYS_DECIDE, NULL);
        if (mSelectedIndex != 0) {
            RequestObjectAndFadeOut(4, 0);
            mState = SAVE_RESET_STATE_WAIT_TO_ENABLE_LCD;
        } else {
            switch (mState) {
                case SAVE_RESET_STATE_CHOICE_FIRST:
                    mState = SAVE_RESET_STATE_CHOICE_SECOND;
                    SetupMessage(14);
                    break;
                case SAVE_RESET_STATE_CHOICE_SECOND:
                    SetupMessage(9);
                    mState = SAVE_RESET_STATE_TIMER_BEFORE_RESET;
                    mTimer = 2 * FRAMES_PER_SECOND;
                    gSleepFlags = gSleepFlags | 0x10;
                    break;
            }
        }
    }
}

u32 SaveResetScene::TryResetAndWriteBlocksForCheckMask() {
    s32 i;
    u32 result = 1;
    if ((mEntryMask & SAVE_RESET_SCENE_ENTRY_SLOT_INDEX) != 0) {
        result = result & TryResetAndWriteSlotIndexBlock(&gSaveCache.mSlotIndexBlock);
        if (mEntryMask == SAVE_RESET_SCENE_ENTRY_SLOT_INDEX) {
            return result;
        }
    }
    for (i = 0; i < 3; i++) {
        if ((mEntryMask & (SAVE_RESET_SCENE_ENTRY_SLOT_SAVE_FIRST << i)) != 0) {
            result = result & TryResetAndWriteSlotSaveBlock(i, &gSaveCache);
        }
    }
    if ((mEntryMask & SAVE_RESET_SCENE_ENTRY_VALUE_TABLE) != 0) {
        ResetValueTableBlock(&gSaveCache.mValueTableBlock);
        result = result & TryWriteValueTableBlock(&gSaveCache.mValueTableBlock);
    }
    return result;
}

void SaveResetScene::SetupMessage(s32 messageIndex) {
    mMessageIndex = messageIndex;
    if (mMessageIndex == 11 || mMessageIndex == 14) {
        mSelectedIndex = 1;
        mChoicePanel.SetupOptionsLayout();
    } else {
        mChoicePanel.SetupLinesLayout();
    }
    s32 entryIndex = mMessageIndex;
    mChoicePanel.CreateLinesCanvas(mMessages, &entryIndex);
}

void SaveResetScene::ReadArgumentTextsForCheckMask() {
    s32 count = 0;
    GetTextRenderer()->ClearArgumentTexts(4);
    s32 entryValue = -1;
    s32 position = 0;
    for (s32 i = 0; i < 4; i++) {
        if ((mEntryMask & gEntryMaskBits[i]) != 0) {
            entryValue = gEntryValues[i];
            ReadEntryToArgumentText(GetTextRenderer(), position, mMessages, &entryValue);
            position = position + 1;
            count = count + 1;
        }
    }
    mEntryCount = count;
}

void SaveResetScene::RefreshLineOffsetForBitCount() {
    if (mEntryCount != 3) {
        u32 lineOffset = mChoicePanel.GetLineCount();
        lineOffset = (u32) (mEntryCount + lineOffset);
        lineOffset = (u32) (lineOffset - 3);
        mChoicePanel.RefreshLineOffsetY(lineOffset);
    }
}
