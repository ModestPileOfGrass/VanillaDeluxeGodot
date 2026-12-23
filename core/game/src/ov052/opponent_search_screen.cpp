#include "coop.h"  // PORT: coop
#include "ov052/opponent_search_screen.h"
#include "types.h"
#include "ov052/player_panel.h"
#include "main/sub_screen_animation.h"
#include "main/touch_record.h"
#include "main/touch_state.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "main/text_panel.h"
#include "ov011/file_table_slot_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/parent_session_connection.h"
#include "main/system_init_and_sleep.h"
#include "main/remembered_game_state.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/main_oam_entries.h"
#include "main/wireless_connection_stages.h"
#include "main/sound_requests.h"
#include "main/screen_transition_process.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "main/smoothed_value.h"
#include "main/textured_strip.h"
#include "ov000/selection_rows.h"
#include "ov000/tile_map_view_display_layers.h"
#include "ov052/opponent_search_button_image_entries.h"
#include "ov052/common.h"
#include "overlay_ids.h"
#include "registers.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "scanned_parent_and_mp_flag.h"
#include "particle_system.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "flush_memcmp_raise_and_string_copy.h"
#include "main/slot_players.h"
#include "main/file_slot.h"
#include "main/second_startup_screen.h"
#include "main/input_repeat.h"
#include "timing.h"
#include "main/sound_ids.h"

ProcessKind gKindRecord6 = {CreateOpponentSearchScreen, 6, 0xe};

void StartShowingAllWins(void) {
    s32 i;
    if (gRoundScoreboard == NULL) {
        return;
    }
    for (i = 0; i < 2; i++) {
        gRoundScoreboard->mPanels[i].StartShowingWins();
    }
}

void HideAllWinMarks(void) {
    s32 i;
    if (gRoundScoreboard == NULL) {
        return;
    }
    for (i = 0; i < 2; i++) {
        gRoundScoreboard->mPanels[i].HideWinMarks();
    }
}

inline LabeledButton::LabeledButton() : mScreen(NULL) {}

Process *CreateOpponentSearchScreen(void) {
    return new OpponentSearchScreen();
}

void ReceiveSlotValueCallback(s32 slotIndex, ValueExchangeScreen *screen) {
    OpponentSearchScreen *searchScreen = (OpponentSearchScreen *) screen;
    searchScreen->ReceiveSlotValue(slotIndex);
}

void InitMainScreenThreadEntry(u32 unusedZero) {
    InitMainScreenLoadOverlaysAndFiles();
    gAreMainScreenOverlaysLoaded = TRUE;
}

s32 OpponentSearchScreen::TryInitOnCreate() {
    s32 i;
    if (coop_linked) DisableEachBank();  // PORT: coop, may start without the title before it
    LoadOverlayOrHalt((s32) SDK_OVERLAY_OV010_ID);
    LoadOverlayOrHalt((s32) SDK_OVERLAY_OV011_ID);
    LoadOverlayOrHalt((s32) SDK_OVERLAY_OV052_ID);
    TryLoadArchiveSlotPositiveAlignment(5, NULL);
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    GX_SetBankForBG(8);
    GX_SetBankForOBJ(1);
    GX_SetGraphicsMode(1, 0, 0);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x108;
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_B_D_NCG_BIN, G2_GetBG3CharPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_B_U_NSC_BIN, G2_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_B_D_NCL_BIN, BG_PLTT_PTR);
    ClearFileTableLoadedFlags();
    gObjVramLoadOffset = 0;
    LoadFileTableToObjVramOnce(0);
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_O_UD_NCL_BIN, OBJ_PLTT_PTR);
    gDispcntLayerBits = 24;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    reg_G2_BG3OFS = 0;
    reg_G2_BG3CNT = reg_G2_BG3CNT & ~0x40;
    GX_SetBankForSubBG(0x80);
    GX_SetBankForSubOBJ(0x100);
    GXS_SetGraphicsMode(0);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0xd00;
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_B_D_NCG_BIN, G2S_GetBG3CharPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_KABE_B_D_NSC_BIN, G2S_GetBG3ScrPtr());
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_B_D_NCL_BIN, SUB_BG_PLTT_PTR);
    LoadCompressedFileInto(FILE_UISTUDIO_UI_O_2P_GAME_BOOT_O_D_NCG_BIN, SUB_OBJ_VRAM_PTR);
    LoadMenuCommonSubObjGraphics();
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x10;
    LoadCompressedFileInto(FILE_UISTUDIO_D_2D_UI_O_2P_GAME_BOOT_O_UD_NCL_BIN, SUB_OBJ_PLTT_PTR);
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    reg_G2S_DB_BG3OFS = 0;
    reg_G2S_DB_BG3CNT = reg_G2S_DB_BG3CNT & ~0x40;
    mLinkLevelTileIndex = 0x9c;
    mObjPaletteIndex = 0xf;
    mNextPage = NULL;
    mSearchKind = OPPONENT_SEARCH_KIND_UNDECIDED;
    mStep = 0;
    mCounter = 0;
    mSelectedOpponentKind = 0;
    mSelectedCharacter = 0;
    mSelectedAnswer = 0;
    mIsGoingBack = 0;
    mHasLastFoundId = 0;
    mFoundIdTimer = 0;
    for (i = 0; i < 6; i++) {
        mLastFoundId[i] = 0;
    }
    mFoundIndex = 0;
    mValueExchange.SetupBuffersAndHandler(2, ReceiveSlotValueCallback, this);
    mSentValue = gButtonLayouts[0];
    mUnk_21d = gSaveCache.mSlotIndexBlock.mCaptureOutputLevel;
    mReceivedMask = 0;
    for (i = 0; i < 3; i++) {
        mActiveButtons[i] = NULL;
    }
    mButtons[2].SetPositionAndImage(0, 0, 0, 0);
    mTextPanel.LoadMessages(4);
    mSecondTextPanel.LoadMessages(2);
    SetPage(coop_linked ? &gSecondPage : &gInitialPage);  // PORT: coop, the others are already there
    mNextPageTimer = 0;
    SetIrqsPerFrame(1);
    ResetHeapAndLoadGroup(0x24);
    LoadGroupSixAndSetPlayableCountTwo();
    StartSeqUnlessCurrent(BGM_VS_SELECT, 0);
    SetFileLoadLevelToTemporaryBuffer();
    return TRUE;
}

s32 OpponentSearchScreen::AdvanceOnExecute() {
    s32 i;
    RefreshTouchState();
    for (i = 0; i < 3; i++) {
        if (mActiveButtons[i] != NULL) {
            mActiveButtons[i]->AdvancePosition();
        }
    }
    if (mNextPageTimer > 0) {
        mNextPageTimer--;
        if (mNextPageTimer <= 0) {
            SetPage(mNextPage);
        }
    } else if (mPage.mHandlerFunc) {
        (this->*mPage.mHandlerFunc)();
    }
    return TRUE;
}

s32 OpponentSearchScreen::DrawObject() {
    s32 i;
    mTextPanel.Draw();
    mSecondTextPanel.Draw();
    if (mPage.mDrawFunc) {
        (this->*mPage.mDrawFunc)();
    }
    for (i = 0; i < 3; i++) {
        if (mActiveButtons[i] != NULL) {
            mActiveButtons[i]->DrawAtPosition();
        }
    }
    return TRUE;
}

s32 OpponentSearchScreen::Release() {
    mTextPanel.ReleaseMessages();
    mSecondTextPanel.ReleaseMessages();
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV010_ID);
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV011_ID);
    DecrementOverlayCountOrHalt((s32) SDK_OVERLAY_OV052_ID);
    if (gRequestedKind == 5) {
        UnloadArchiveSlot(5);
        TryLoadArchiveSlotPositiveAlignment(9, NULL);
    } else {
        UnloadArchiveSlot(5);
        SetFileLoadLevelToStreamed();
    }
    TryDisableWirelessOutsideConnection();
    StopSeqAndClearRequest(0);
    return TRUE;
}

void OpponentSearchScreen::RequestPageAndStartTimer(Page *page, s32 timerFrameCount, s32 withSound) {
    mNextPage = page;
    mNextPageTimer = timerFrameCount;
    if (withSound) {
        if (mIsGoingBack != 0) {
            StartSoundId(SE_SYS_BACK, NULL);
        } else {
            StartSoundId(SE_SYS_DECIDE, NULL);
        }
    }
}

void OpponentSearchScreen::SetPage(Page *page) {
    s32 i;
    if (page == NULL) {
        RequestObjectAndFadeOut(4, 0);
        StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
        return;
    }
    mPage = *page;
    mIsGoingBack = 0;
    for (i = 0; i < 3; i++) {
        mActiveButtons[i] = NULL;
    }
    if (mPage.mEnterFunc) {
        (this->*mPage.mEnterFunc)();
    }
}

void OpponentSearchScreen::EnterInitialPage() {
    void *bnblFile = AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_2P_GAME_BOOT_SELECT01_D_BNBL, 0);
    SetSecondLayoutSet(NULL,
                       (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_2P_GAME_BOOT_SELECT01_D_BNCL, 0),
                       bnblFile);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (gDispcntLayerBits << 8);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
    RefreshLabels();
    TryEnableWirelessOutsideConnection();
    mLabeledButtons[0].SetPositionAndImage(1, -256, 0, 5);
    mLabeledButtons[0].StartSlideAndSetScreen(0, 0, this);
    mActiveButtons[0] = &mLabeledButtons[0];
    mLabeledButtons[1].SetPositionAndImage(2, 256, 0, 5);
    mLabeledButtons[1].StartSlideAndSetScreen(0, 0, this);
    mActiveButtons[1] = &mLabeledButtons[1];
    mTextPanel.mFirstPositionX = -256;
    mTextPanel.mFirstPositionY = 0;
    mTextPanel.mSecondPositionX = 256;
    mTextPanel.mSecondPositionY = 0;
    mButtons[2].mPaletteOffset = 0;
    mActiveButtons[2] = &mButtons[2];
    RefreshButtonPaletteOffsets(mSelectedOpponentKind);
    mStep = OPPONENT_SEARCH_CHOICE_STEP_ARRIVE;
}

void OpponentSearchScreen::AdvanceInitialPage() {
    s32 previousSelection;
    s32 pressedIndex;
    u16 pressedBits;
    if (mStep == OPPONENT_SEARCH_CHOICE_STEP_ARRIVE) {
        BOOL hasFirstArrived = mLabeledButtons[0].mState == SLIDING_BUTTON_STATE_IDLE;
        if (!hasFirstArrived) {
            return;
        }
        BOOL hasSecondArrived = mLabeledButtons[1].mState == SLIDING_BUTTON_STATE_IDLE;
        if (hasSecondArrived) {
            mStep = OPPONENT_SEARCH_CHOICE_STEP_CHOOSE;
        }
        return;
    }
    previousSelection = mSelectedOpponentKind;
    pressedIndex = -1;
    pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if (pressedBits & 1) {
        pressedIndex = previousSelection;
    } else if (pressedBits & 2) {
        pressedIndex = 2;
    } else {
        BOOL isNewTouch;
        if (gTouchDown[0] != 0 && gTouchChanged[0] != 0) {
            isNewTouch = 1;
        } else {
            isNewTouch = 0;
        }
        if (isNewTouch) {
            pressedIndex = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
        }
    }
    switch (pressedIndex) {
        case 0:
        case 1:
            mSelectedOpponentKind = pressedIndex;
            mSelectedCharacter = 0;
            mLabeledButtons[mSelectedOpponentKind].StartNudge();
            RequestPageAndStartTimer(&gSecondPage, 30, 1);
            break;
        case 2:
            mIsGoingBack = 1;
            mButtons[2].StartNudge();
            RequestPageAndStartTimer(NULL, 30, 1);
            break;
        default:
            if (mSelectedOpponentKind == 0) {
                if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_DOWN) {
                    mSelectedOpponentKind = 1;
                }
            } else {
                if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_UP) {
                    mSelectedOpponentKind = 0;
                }
            }
            if (mSelectedOpponentKind != previousSelection) {
                StartSoundId(SE_SYS_CURSOR, NULL);
            }
            break;
    }
    if (mSelectedOpponentKind == previousSelection && mNextPageTimer == 0) {
        return;
    }
    RefreshButtonPaletteOffsets(mSelectedOpponentKind);
    RefreshLabels();
}

void OpponentSearchScreen::NopDrawInitialPage() {}

void OpponentSearchScreen::EnterSecondPage() {
    void *bnblFile = AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_2P_GAME_BOOT_SELECT02_D_BNBL, 0);
    s32 messageIndex;
    SetSecondLayoutSet(NULL,
                       (LayoutFile *) AcquireHeapFileInActiveSlots(FILE_UISTUDIO_UI_O_2P_GAME_BOOT_SELECT02_D_BNCL, 0),
                       bnblFile);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x1f00) | (gDispcntLayerBits << 8);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
    messageIndex = 2;
    mTextPanel.SetupMainCanvasWithArgument(&messageIndex);
    TryEnableWirelessOutsideConnection();
    mButtons[0].SetPositionAndImage(1, -256, 0, 1);
    mButtons[0].StartSlideTo(0, 0);
    mActiveButtons[0] = &mButtons[0];
    mButtons[1].SetPositionAndImage(2, 256, 0, 2);
    mButtons[1].StartSlideTo(0, 0);
    mActiveButtons[1] = &mButtons[1];
    mButtons[2].mPaletteOffset = 0;
    mActiveButtons[2] = &mButtons[2];
    RefreshButtonPaletteOffsets(mSelectedCharacter);
    mStep = OPPONENT_SEARCH_CHOICE_STEP_ARRIVE;
}

void OpponentSearchScreen::AdvanceSecondPage() {
    s32 previousSelection;
    s32 pressedIndex;
    u16 pressedBits;
    if (mStep == OPPONENT_SEARCH_CHOICE_STEP_ARRIVE) {
        BOOL hasFirstArrived = mButtons[0].mState == SLIDING_BUTTON_STATE_IDLE;
        if (!hasFirstArrived) {
            return;
        }
        BOOL hasSecondArrived = mButtons[1].mState == SLIDING_BUTTON_STATE_IDLE;
        if (hasSecondArrived) {
            mStep = OPPONENT_SEARCH_CHOICE_STEP_CHOOSE;
        }
        return;
    }
    previousSelection = mSelectedCharacter;
    pressedIndex = -1;
    pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
    if (pressedBits & 1) {
        pressedIndex = previousSelection;
    } else if (pressedBits & 2) {
        pressedIndex = 2;
    } else {
        BOOL isNewTouch;
        if (gTouchDown[0] != 0 && gTouchChanged[0] != 0) {
            isNewTouch = 1;
        } else {
            isNewTouch = 0;
        }
        if (isNewTouch) {
            pressedIndex = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
        }
    }
    switch (pressedIndex) {
        case 0:
        case 1:
            mSelectedCharacter = pressedIndex;
            mButtons[mSelectedCharacter].StartNudge();
            if (coop_linked) {  // PORT: coop, no search
                mSearchKind = OPPONENT_SEARCH_KIND_MESSAGE_THREAD;
                TryStartSearch();
                RequestPageAndStartTimer(&gConnectPage, 30, 1);
                break;
            }
            RequestPageAndStartTimer(&gThirdPage, 30, 1);
            break;
        case 2:
            mIsGoingBack = 1;
            mButtons[2].StartNudge();
            RequestPageAndStartTimer(coop_linked ? NULL : &gInitialPage, 30, 1);  // PORT: coop
            break;
        default:
            if (mSelectedCharacter == 0) {
                if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_DOWN) {
                    mSelectedCharacter = 1;
                }
            } else {
                if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_UP) {
                    mSelectedCharacter = 0;
                }
            }
            if (mSelectedCharacter != previousSelection) {
                StartSoundId(SE_SYS_CURSOR, NULL);
            }
            break;
    }
    if (mSelectedCharacter == previousSelection && mNextPageTimer == 0) {
        return;
    }
    RefreshButtonPaletteOffsets(mSelectedCharacter);
}

void OpponentSearchScreen::DrawCenterImage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
}

void OpponentSearchScreen::EnterThirdPage() {
    s32 messageIndex;
    if (mSearchKind == OPPONENT_SEARCH_KIND_UNDECIDED) {
        if (mSelectedOpponentKind != 0) {
            mSearchKind = OPPONENT_SEARCH_KIND_PARENT_SESSION;
        } else if (mSelectedCharacter != 0) {
            mSearchKind = OPPONENT_SEARCH_KIND_FIND_ENTRY;
        } else {
            mSearchKind = OPPONENT_SEARCH_KIND_MESSAGE_THREAD;
        }
    }
    messageIndex = gSearchMessageByKind[mSearchKind];
    mTextPanel.SetupMainCanvasWithArgument(&messageIndex);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
    mButtons[2].mPaletteOffset = 0;
    mActiveButtons[2] = &mButtons[2];
    mStep = OPPONENT_SEARCH_THIRD_STEP_START_SEARCH;
}

void OpponentSearchScreen::AdvanceThirdPage() {
    ParticipantInfo *foundEntry;
    mTextPanel.AdvanceCycle();
    if (mFoundIdTimer > 0) {
        mFoundIdTimer--;
    } else {
        mHasLastFoundId = 0;
    }
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_B) != 0 ||
        ((gTouchDown[0] != 0 && gTouchChanged[0] != 0) ? (1) : (0)) &&
            RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]) == 2) {
        mIsGoingBack = 1;
        mButtons[2].StartNudge();
        RequestPageAndStartTimer(&gSecondPage, 30, 1);
        mSearchKind = OPPONENT_SEARCH_KIND_UNDECIDED;
        mHasLastFoundId = 0;
        mFoundIdTimer = 0;
        ShutDownConnection();
        mTextPanel.StopCycle();
        return;
    }
    if (mStep == OPPONENT_SEARCH_THIRD_STEP_START_SEARCH) {
        BOOL isLinkStateNotZeroEightOrNine = FALSE;
        BOOL isLinkStateNotZeroOrNine = FALSE;
        u8 linkState = gConnectionState;
        if (linkState != 0 && linkState != 9) {
            isLinkStateNotZeroOrNine = 1;
        }
        if (isLinkStateNotZeroOrNine && linkState != 8) {
            isLinkStateNotZeroEightOrNine = 1;
        }
        if (isLinkStateNotZeroEightOrNine) {
            return;
        }
        if (TryStartSearch() != 0) {
            UploadObjPltt(mLinkLevelTileIndex, mObjPaletteIndex, 0);
            mStep = OPPONENT_SEARCH_THIRD_STEP_SEARCHING;
            mTextPanel.StartCycle();
            return;
        }
        RequestPageAndStartTimer(&gStartFailedPage, 1, 1);
        return;
    }
    if (mFoundIdTimer >= 9 * FRAMES_PER_SECOND) {
        return;
    }
    foundEntry = FindEntry();
    if (foundEntry == NULL) {
        return;
    }
    RequestPageAndStartTimer(&gFourthPage, 1, 1);
    WriteText(&gArgumentSourceText, &foundEntry->mNickName, foundEntry->mNickNameLength);
    mTextPanel.StopCycle();
}

void OpponentSearchScreen::DrawThirdPageCenterImage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
}

void OpponentSearchScreen::EnterFourthPage() {
    s32 marioAppearedMessage;
    s32 luigiAppearedMessage;
    mSelectedAnswer = 0;
    if (mSelectedCharacter == 1) {
        marioAppearedMessage = 6;
        mTextPanel.SetupMainCanvasWithArgument(&marioAppearedMessage);
    } else {
        luigiAppearedMessage = 5;
        mTextPanel.SetupMainCanvasWithArgument(&luigiAppearedMessage);
    }
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
    mButtons[0].SetPositionAndImage(3, -256, 0, 3);
    mButtons[0].StartSlideTo(0, 0);
    mActiveButtons[0] = &mButtons[0];
    mButtons[1].SetPositionAndImage(4, 256, 0, 4);
    mButtons[1].StartSlideTo(0, 0);
    mActiveButtons[1] = &mButtons[1];
    RefreshButtonPaletteOffsets(mSelectedAnswer);
    mStep = OPPONENT_SEARCH_FOURTH_STEP_ARRIVE;
}

void OpponentSearchScreen::AdvanceFourthPage() {
    s32 previousSelection;
    s32 pressedIndex;
    u16 pressedBits;
    switch (mStep) {
        case OPPONENT_SEARCH_FOURTH_STEP_ARRIVE: {
            BOOL hasFirstArrived = mButtons[0].mState == SLIDING_BUTTON_STATE_IDLE;
            if (!hasFirstArrived) {
                return;
            }
            BOOL hasSecondArrived = mButtons[1].mState == SLIDING_BUTTON_STATE_IDLE;
            if (hasSecondArrived) {
                mStep = OPPONENT_SEARCH_FOURTH_STEP_ANSWER_INPUT;
            }
            return;
        }
        case OPPONENT_SEARCH_FOURTH_STEP_ANSWER_INPUT:
            if (IsMultiBootParentActive() != 0 && gPresentParticipantCount < 2) {
                StartSoundId(SE_SYS_DECIDE, 0);
                mStep = OPPONENT_SEARCH_FOURTH_STEP_TO_LEFT_PAGE;
                return;
            }
            previousSelection = mSelectedAnswer;
            pressedIndex = -1;
            pressedBits = gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits;
            if (pressedBits & 1) {
                pressedIndex = previousSelection;
            } else if (pressedBits & 2) {
                pressedIndex = 1;
            } else {
                BOOL isNewTouch;
                if (gTouchDown[0] != 0 && gTouchChanged[0] != 0) {
                    isNewTouch = 1;
                } else {
                    isNewTouch = 0;
                }
                if (isNewTouch) {
                    pressedIndex = RectTableFindContaining(gRectTables[1], gTouchX[0], gTouchY[0]);
                }
            }
            switch (pressedIndex) {
                case 0:
                    mSelectedAnswer = pressedIndex;
                    mButtons[mSelectedAnswer].StartNudge();
                    mButtons[mSelectedAnswer ^ 1].mPaletteOffset = 2;
                    if (mSearchKind == OPPONENT_SEARCH_KIND_PARENT_SESSION) {
                        StartParentSessionStepTimer();
                        mCounter = 30;
                        mStep = OPPONENT_SEARCH_FOURTH_STEP_COUNT_DOWN;
                        StartSoundId(SE_SYS_DECIDE, 0);
                    } else if (mSearchKind == OPPONENT_SEARCH_KIND_MESSAGE_THREAD) {
                        ClearEntryResetStagesExchangeUntilLevel();
                        RequestPageAndStartTimer(&gConnectPage, 30, 1);
                    } else {
                        RequestPageAndStartTimer(&gEntryRequestPage, 30, 1);
                    }
                    gIsEndFadeBitsActionEnabled = 0;
                    return;
                case 1:
                    mSelectedAnswer = pressedIndex;
                    mButtons[mSelectedAnswer].StartNudge();
                    mButtons[mSelectedAnswer ^ 1].mPaletteOffset = 2;
                    StartSoundId(SE_SYS_DECIDE, 0);
                    mStep = OPPONENT_SEARCH_FOURTH_STEP_TO_THIRD;
                    return;
                default:
                    if (mSelectedAnswer == 0) {
                        if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits &
                            DOWN_AND_PRESSED_BITS_DOWN) {
                            mSelectedAnswer = 1;
                        }
                    } else {
                        if (gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_UP) {
                            mSelectedAnswer = 0;
                        }
                    }
                    if (mSelectedAnswer != previousSelection) {
                        mActiveButtons[mSelectedAnswer]->mPaletteOffset = 0;
                        mActiveButtons[mSelectedAnswer ^ 1]->mPaletteOffset = 2;
                        StartSoundId(SE_SYS_CURSOR, NULL);
                    }
                    break;
            }
            break;
        case OPPONENT_SEARCH_FOURTH_STEP_COUNT_DOWN:
            mCounter--;
            if (mCounter > 0) {
                return;
            }
            gScreenTransitionHolder.mScreenTransition.DisableMainScreenBothSlots();
            gScreenTransitionHolder.mScreenTransition.RequestFadeOutBothSlots();
            StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
            RequestPageAndStartTimer(&gConnectPage, 33, 0);
            break;
        case OPPONENT_SEARCH_FOURTH_STEP_TO_THIRD:
            ShutDownConnection();
            RequestPageAndStartTimer(&gThirdPage, 30, 0);
            break;
        case OPPONENT_SEARCH_FOURTH_STEP_TO_LEFT_PAGE:
            ShutDownConnection();
            RequestPageAndStartTimer(&gOpponentLeftPage, 30, 0);
            break;
    }
}

void OpponentSearchScreen::DrawFourthPageCenterImage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
}

void OpponentSearchScreen::EnterEntryRequestPage() {
    s32 messageIndex;
    mStep = OPPONENT_SEARCH_ENTRY_STEP_SEND_ENTRY;
    messageIndex = 9;
    mTextPanel.SetupMainCanvasWithArgument(&messageIndex);
    mTextPanel.StartCycle();
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
    mButtons[2].mPaletteOffset = 0;
    mActiveButtons[2] = &mButtons[2];
}

void OpponentSearchScreen::AdvanceEntryRequestPage() {
    BOOL isLinkConnected;
    mTextPanel.AdvanceCycle();
    if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & DOWN_AND_PRESSED_BITS_B) != 0 ||
        ((gTouchRecords[gTouchRecordIndex].mDown != 0 && gTouchRecords[gTouchRecordIndex].mDownChanged != 0 ? 1 : 0) &&
         RectTableFindContaining(gRectTables[1], gTouchRecords[gTouchRecordIndex].mX,
                                 gTouchRecords[gTouchRecordIndex].mY) == 2)) {
        mIsGoingBack = 1;
        mButtons[2].StartNudge();
        RequestPageAndStartTimer(&gThirdPage, 30, 1);
        ShutDownConnection();
        gIsEndFadeBitsActionEnabled = 1;
        mTextPanel.StopCycle();
        return;
    }
    if (mStep == OPPONENT_SEARCH_ENTRY_STEP_SEND_ENTRY) {
        if (TryEntryToParent(mFoundIndex) != 0) {
            mStep = OPPONENT_SEARCH_ENTRY_STEP_WAIT_LINK;
            return;
        }
    } else {
        isLinkConnected = gConnectionLevel == 2;
        if (isLinkConnected) {
            RequestPageAndStartTimer(&gConnectPage, 30, 1);
            mTextPanel.StopCycle();
            return;
        }
        if ((u16) (gStatusBits & 4) == 0) {
            return;
        }
    }
    ShutDownConnection();
    RequestPageAndStartTimer(&gOpponentLeftPage, 1, 1);
    gIsEndFadeBitsActionEnabled = 1;
    mTextPanel.StopCycle();
}

void OpponentSearchScreen::DrawEntryRequestPageCenterImage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
}

void OpponentSearchScreen::EnterOpponentLeftPage() {
    s32 marioLeftMessage;
    s32 luigiLeftMessage;
    if (mSelectedCharacter == 1) {
        marioLeftMessage = 8;
        mTextPanel.SetupMainCanvasWithArgument(&marioLeftMessage);
    } else {
        luigiLeftMessage = 7;
        mTextPanel.SetupMainCanvasWithArgument(&luigiLeftMessage);
    }
    mCounter = 0x78;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
}

void OpponentSearchScreen::AdvanceOpponentLeftPage() {
    mCounter--;
    if (mCounter > 0) {
        return;
    }
    mIsGoingBack = 1;
    RequestPageAndStartTimer(&gThirdPage, 30, 1);
}

void OpponentSearchScreen::DrawOpponentLeftPageCenterImage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
}

void OpponentSearchScreen::EnterConnectPage() {
    s32 messageIndex = 9;
    mTextPanel.SetupMainCanvasWithArgument(&messageIndex);
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
    if (coop_linked) coop_link_opponent(), ClearEntryResetStagesExchangeUntilLevel();  // PORT: coop
    if ((coop_linked || mSearchKind == OPPONENT_SEARCH_KIND_PARENT_SESSION) && mSelectedCharacter == 1) {  // PORT: coop
        gParticipantCharacterIndices[0] = 1;
        gParticipantCharacterIndices[1] = 0;
    } else {
        gParticipantCharacterIndices[0] = 0;
        gParticipantCharacterIndices[1] = 1;
    }
    if (mSearchKind != OPPONENT_SEARCH_KIND_PARENT_SESSION) {
        mStep = OPPONENT_SEARCH_CONNECT_WAIT_CONNECTED;
    } else {
        mSubScreen.LoadSubScreen();
        gScreenTransitionHolder.mScreenTransition.RequestFadeInBothSlots();
        mStep = OPPONENT_SEARCH_CONNECT_WAIT_LINK_STATE;
    }
    mCounter = 0;
}

Page gInitialPage(&OpponentSearchScreen::EnterInitialPage, &OpponentSearchScreen::AdvanceInitialPage,
                  &OpponentSearchScreen::NopDrawInitialPage);
Page gSecondPage(&OpponentSearchScreen::EnterSecondPage, &OpponentSearchScreen::AdvanceSecondPage,
                 &OpponentSearchScreen::DrawCenterImage);
Page gThirdPage(&OpponentSearchScreen::EnterThirdPage, &OpponentSearchScreen::AdvanceThirdPage,
                &OpponentSearchScreen::DrawThirdPageCenterImage);
Page gFourthPage(&OpponentSearchScreen::EnterFourthPage, &OpponentSearchScreen::AdvanceFourthPage,
                 &OpponentSearchScreen::DrawFourthPageCenterImage);
Page gEntryRequestPage(&OpponentSearchScreen::EnterEntryRequestPage, &OpponentSearchScreen::AdvanceEntryRequestPage,
                       &OpponentSearchScreen::DrawEntryRequestPageCenterImage);
Page gOpponentLeftPage(&OpponentSearchScreen::EnterOpponentLeftPage, &OpponentSearchScreen::AdvanceOpponentLeftPage,
                       &OpponentSearchScreen::DrawOpponentLeftPageCenterImage);
Page gConnectPage(&OpponentSearchScreen::EnterConnectPage, &OpponentSearchScreen::AdvanceConnectPage,
                  &OpponentSearchScreen::DrawConnectPage);
Page gStartFailedPage(&OpponentSearchScreen::EnterStartFailedPage, &OpponentSearchScreen::AdvanceStartFailedPage,
                      &OpponentSearchScreen::DrawStartFailedPageCenterImage);

const s32 gSearchMessageByKind[3] = {0xe, 0x3, 0x4};

void OpponentSearchScreen::AdvanceConnectPage() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() != 0) {
        gScreenTransitionHolder.mScreenTransition.EnableMainScreenBothSlots();
    }
    switch (mStep) {
        case OPPONENT_SEARCH_CONNECT_WAIT_LINK_STATE: {
            BOOL isLinkStateOne = gConnectionState == CONNECTION_STATE_PARENT_SESSION_STEP;
            if (isLinkStateOne) {
                mCounter++;
                if (mCounter >= 0x708) {
                    gStatusBits |= 0x8000;
                }
            } else {
                mStep = OPPONENT_SEARCH_CONNECT_WAIT_CONNECTED;
                mCounter = 0;
            }
            break;
        }
        case OPPONENT_SEARCH_CONNECT_WAIT_CONNECTED: {
            BOOL isLinkConnected = gConnectionLevel == 2;
            if (isLinkConnected) {
                if (gPresentParticipantCount != 2) {
                    gStatusBits |= 0x8000;
                    break;
                }
                if (IsMultiBootParentActive() != 0) {
                    TryClearEntryFlag();
                }
                if (IsAnyParticipantMultiBootChild() == 0) {
                    gLinkSessionKind = 1;
                } else {
                    gLinkSessionKind = 2;
                }
                mStep = OPPONENT_SEARCH_CONNECT_START_THREAD;
                mCounter = 0;
            } else {
                mCounter++;
                if (mCounter >= 900) {
                    gStatusBits |= 0x8000;
                }
            }
            break;
        }
        case OPPONENT_SEARCH_CONNECT_START_THREAD:
            if (IsAnyParticipantMultiBootChild() == 0 || GetMpParameterFlag() != 0) {
                StartThreadOrRunDirectly(InitMainScreenThreadEntry, 0, 20, NULL, 0x1000);
                mStep = OPPONENT_SEARCH_CONNECT_WAIT_THREAD_END;
            }
            break;
        case OPPONENT_SEARCH_CONNECT_WAIT_THREAD_END: {
            BOOL isStillLinkConnected = gConnectionLevel == 2;
            if (!isStillLinkConnected || TryFreeThreadStackIfTerminated() == 0) {
                break;
            }
            mStep = OPPONENT_SEARCH_CONNECT_SEND_VALUE;
        }
        case OPPONENT_SEARCH_CONNECT_SEND_VALUE:
            if (mValueExchange.TrySendValue((s32 *) &mSentValue) != 0) {
                mStep = OPPONENT_SEARCH_CONNECT_WAIT_RECEIVED;
            }
            break;
        case OPPONENT_SEARCH_CONNECT_WAIT_RECEIVED: {
            u8 receivedBits = mReceivedMask;
            BOOL hasAllBits = TRUE;
            s32 slotIndex;
            for (slotIndex = 0; slotIndex < 2; slotIndex++) {
                if ((receivedBits & (1 << slotIndex)) == 0) {
                    hasAllBits = 0;
                    break;
                }
            }
            if (hasAllBits) {
                SetOwnSyncBitWrapper(0);
                mStep = OPPONENT_SEARCH_CONNECT_REQUEST_OBJECT;
            }
            break;
        }
        case OPPONENT_SEARCH_CONNECT_REQUEST_OBJECT:
            if (DoesAllHaveSyncBitWrapper(0) != 0) {
                ClearOwnSyncBitWrapper(0);
                InitByteExchangeRandomState();
                ClearSeqIdOverride();
                if (IsAnyParticipantMultiBootChild() == 0) {
                    RequestObjectAndFadeOut(5, 1);
                    StopSeqAndClearRequest(FRAMES_PER_SECOND / 2);
                } else {
                    RequestObjectAndFadeOut(5, 0);
                }
                mStep = OPPONENT_SEARCH_CONNECT_DONE;
            }
            break;
    }
    if (mStep >= OPPONENT_SEARCH_CONNECT_START_THREAD && mStep < OPPONENT_SEARCH_CONNECT_DONE) {
        mCounter++;
        if (mCounter >= 0x1518) {
            gStatusBits |= 0x8000;
        }
    }
    if (mSearchKind == OPPONENT_SEARCH_KIND_PARENT_SESSION) {
        mSubScreen.UpdateSubScreen();
    }
}

void OpponentSearchScreen::DrawConnectPage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
    if (mSearchKind == OPPONENT_SEARCH_KIND_PARENT_SESSION) {
        mSubScreen.DrawSubScreen();
    }
}

void OpponentSearchScreen::EnterStartFailedPage() {
    s32 messageIndex = 0x12;
    mSecondTextPanel.SetupMainCanvasWithArgument(&messageIndex);
    mCounter = 0x78;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & ~0x1f00) | 0x1800;
}

void OpponentSearchScreen::AdvanceStartFailedPage() {
    if (mStep == OPPONENT_SEARCH_FAILED_STEP_WAIT_CONFIRM) {
        if ((gParticipantInputBits[gOwnParticipantInputIndex].mPressedBits & 1) == 0) {
            return;
        }
        gScreenTransitionHolder.mScreenTransition.RequestFadeOutBothSlots();
        mStep = OPPONENT_SEARCH_FAILED_STEP_FADE_OUT;
    } else if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingOut() != 0) {
        UpdateSleepWhileStateThenForward(0x10100);
    }
}

void OpponentSearchScreen::DrawStartFailedPageCenterImage() {
    AddMainOamEntriesWithScale(gFileTableSlot0Tables0Entry2, 0x80, 0x60, 0, 0, 0, NULL, 0, NULL, 0);
}

void OpponentSearchScreen::RefreshButtonPaletteOffsets(s32 buttonIndex) {
    if (mIsGoingBack == 0) {
        if (mNextPageTimer == 0) {
            mActiveButtons[buttonIndex]->mPaletteOffset = 0;
        }
    }
    mActiveButtons[buttonIndex ^ 1]->mPaletteOffset = 2;
}

void OpponentSearchScreen::RefreshLabels() {
    mTextPanel.SetupTwoSubCanvases(mSelectedOpponentKind == 0, 1);
}

void OpponentSearchScreen::UpdateLabelPositions() {
    s32 firstHorizontal = mLabeledButtons[0].mPos.mX;
    s32 secondVertical = mLabeledButtons[1].mPos.mY;
    s32 secondHorizontal = mLabeledButtons[1].mPos.mX;
    s32 firstVertical = mLabeledButtons[0].mPos.mY;
    mTextPanel.mFirstPositionX = firstHorizontal >> 12;
    mTextPanel.mFirstPositionY = firstVertical >> 12;
    mTextPanel.mSecondPositionX = secondHorizontal >> 12;
    mTextPanel.mSecondPositionY = secondVertical >> 12;
}

BOOL OpponentSearchScreen::TryStartSearch() {
    BOOL started = FALSE;
    switch (mSearchKind) {
        case OPPONENT_SEARCH_KIND_MESSAGE_THREAD:
            started = SetGgidAndTryCreateMessageThread();
            break;
        case OPPONENT_SEARCH_KIND_FIND_ENTRY:
            started = SetGgidAndTryStartParentEntry();
            break;
        case OPPONENT_SEARCH_KIND_PARENT_SESSION:
            started = SetGgidAndTryStartParentSession(mSelectedCharacter);
            break;
    }
    return started;
}

ParticipantInfo *OpponentSearchScreen::FindEntry() {
    if (mSearchKind == OPPONENT_SEARCH_KIND_FIND_ENTRY) {
        s32 i;
        for (i = 0; i < 4; i++) {
            ParticipantInfo *candidateEntry = GetParentEntryInfo(i);
            if (candidateEntry != NULL) {
                u8 *candidateId = GetParentEntryId(i);
                if (mHasLastFoundId == 0 || memcmp(candidateId, mLastFoundId, 6) != 0) {
                    mFoundIndex = i;
                    MI_CpuCopy8(candidateId, mLastFoundId, sizeof(mLastFoundId));
                    mHasLastFoundId = 1;
                    mFoundIdTimer = 10 * FRAMES_PER_SECOND;
                    return candidateEntry;
                }
            }
        }
    } else if (gPresentParticipantCount == 2) {
        s32 i;
        for (i = 1; i < 4; i++) {
            ParticipantInfo *tableEntry = &gParticipantInfos[i];
            ParticipantInfo *flaggedEntry;
            if (tableEntry->mIsFilled != 0) {
                flaggedEntry = tableEntry;
            } else {
                flaggedEntry = NULL;
            }
            if (flaggedEntry != NULL) {
                return flaggedEntry;
            }
        }
    }
    return NULL;
}

void OpponentSearchScreen::ReceiveSlotValue(s32 slotIndex) {
    u8 *deliveredValue = mValueExchange.mParticipantBuffers[slotIndex];
    if (mSearchKind == OPPONENT_SEARCH_KIND_PARENT_SESSION && slotIndex != 0) {
        gButtonLayouts[slotIndex] = gButtonLayouts[0];
    } else {
        gButtonLayouts[slotIndex] = *deliveredValue;
    }
    mReceivedMask |= 1 << slotIndex;
}

void SlidingButton::AdvancePosition() {
    if (gScreenTransitionHolder.mScreenTransition.IsAnySlotNotFadingIn() == 0) {
        return;
    }
    switch (mState) {
        case SLIDING_BUTTON_STATE_SLIDE:
            mPos.ApproachTarget(&mTargetPos, 0x400, 0x30000, 0x800);
            if ((mPos.mX >> 12) == 0) {
                mState = SLIDING_BUTTON_STATE_IDLE;
            }
            break;
        case SLIDING_BUTTON_STATE_NUDGE:
            mNudgeFrames++;
            switch (mNudgeFrames) {
                case 1:
                case 3:
                    SetPos((mPos.mX >> 12) + 1, (mPos.mY >> 12) + 1);
                    break;
                case SLIDING_BUTTON_NUDGE_LAST_FRAME:
                    mState = SLIDING_BUTTON_STATE_IDLE;
                case 5:
                    SetPos((mPos.mX >> 12) - 1, (mPos.mY >> 12) - 1);
                    break;
            }
            break;
    }
}

void SlidingButton::DrawAtPosition() {
    AddSubOamEntriesAtEntryPos(mAnchorIndex, gButtonImageOamSourceEntries[mImageIndex], 0, mPaletteOffset, 0, 0, 0,
                               NULL, 0, mPos.mX >> 12, mPos.mY >> 12);
}

void SlidingButton::SetPositionAndImage(s32 anchorIndex, s32 horizontal, s32 vertical, s32 imageIndex) {
    mPos.mX = horizontal << 12;
    mPos.mY = vertical << 12;
    mAnchorIndex = anchorIndex;
    mImageIndex = imageIndex;
    mPaletteOffset = 0;
}

void SlidingButton::SetPos(s32 horizontal, s32 vertical) {
    mPos.mX = horizontal << 12;
    mPos.mY = vertical << 12;
}

void SlidingButton::StartSlideTo(s32 horizontal, s32 vertical) {
    mTargetPos.mX = horizontal << 12;
    mTargetPos.mY = vertical << 12;
    mState = SLIDING_BUTTON_STATE_SLIDE;
}

void SlidingButton::StartNudge() {
    mPaletteOffset = 1;
    mNudgeFrames = 0;
    mState = SLIDING_BUTTON_STATE_NUDGE;
}

void LabeledButton::AdvancePosition() {
    SlidingButton::AdvancePosition();
    if (mScreen != NULL) {
        mScreen->UpdateLabelPositions();
    }
}

void LabeledButton::DrawAtPosition() {
    AddSubOamEntriesAtEntryPos(mAnchorIndex, gButtonImageOamSourceEntries[mImageIndex], 0x30, mPaletteOffset, 0, 0, 0,
                               NULL, 0, mPos.mX >> 12, mPos.mY >> 12);
}

void LabeledButton::StartSlideAndSetScreen(s32 horizontal, s32 vertical, OpponentSearchScreen *screen) {
    StartSlideTo(horizontal, vertical);
    mScreen = screen;
}

LabeledButton::~LabeledButton() {}
