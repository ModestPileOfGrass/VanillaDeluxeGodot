#include "coop.h"  // PORT: coop
#include "ov130/common.h"
#include "main/scene_hooks.h"
#include "ov130/menu_widgets.h"
#include "ov130/title_screen.h"
#include "ov130/lobby_screen.h"
#include "ov130/frame_sequence.h"
#include "ov130/model_render_default_scale.h"
#include "types.h"
#include "main/screen_oam.h"
#include "main/entry_menu_bg_data.h"
#include "main/nameplate_screen.h"
#include "main/minigames_text_screen.h"
#include "file_archive_access.h"
#include "ov130/sound_engine.h"
#include "ov130/object_archive_loading.h"
#include "ov130/mgvs_sound_ids.h"
#include "main/file_slot_loading.h"
#include "main/set_next_and_loaded_object_id.h"
#include "main/second_startup_screen.h"
#include "main/common.h"
#include "main/end_fade_process.h"
#include "main/parent_session_connection.h"
#include "main/wireless_connection_stages.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "main/remembered_game_state.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/display_and_geometry_init.h"
#include "registers.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "main/connection_callback_queue.h"
#include "autoload_3/bg_scroll_dispcnt_fades_scene_hooks.h"
#include "main/brightness_fade.h"
#include "main/main_oam_entries.h"
#include "autoload_2/process_create_delete.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/text_rendering.h"
#include "fixed_point_graphics_setup.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "main/oam_source_entry_tables.h"
#include "timing.h"

static inline BOOL IsConnectionStateFakeScan(void) {
    return gConnectionState == CONNECTION_STATE_FAKE_SCAN;
}

static inline BOOL IsConnectionStateParentSessionStep(void) {
    return gConnectionState == CONNECTION_STATE_PARENT_SESSION_STEP;
}

static inline BOOL IsConnectionLevelTwo(void) {
    return gConnectionLevel == 2;
}

static inline BOOL IsMoveStateNonzero(s32 moveState) {
    return moveState != 0;
}

Process *CreateLobbyScreen(void) {
    return new LobbyScreen();
}

s32 LobbyScreen::TryInitOnCreate() {
    BOOL startResult;
    mKind = mCreationParam;
    switch (mKind) {
        case LOBBY_SCREEN_KIND_START_PARENT:
            startResult = SetMinigamesGgidAndTryStartParent();
            mState = LOBBY_SCREEN_STATE_TAKE_START_PRESS;
            break;
        case LOBBY_SCREEN_KIND_START_FAKE_SCAN:
            startResult = SetMinigamesGgidAndTryStartFakeScan();
            mState = LOBBY_SCREEN_STATE_SLOT_PRESS;
            break;
    }
    if (coop_linked) {  // PORT: coop, connected without a search
        startResult = TryCreateMessageThread();
        mState = LOBBY_SCREEN_STATE_TAKE_START_PRESS;
    }
    if (startResult == 0) {
        mState = LOBBY_SCREEN_STATE_WAIT_FADE_CLEAR;
    }
    TryLoadArchiveSlotPositiveAlignment(21, 0);
    if (mKind == LOBBY_SCREEN_KIND_START_PARENT) {
        mUnloadsArchiveSlotList = 0;
    } else {
        TryLoadUnloadableArchiveSlotList();
        mUnloadsArchiveSlotList = 1;
    }
    DisableEachVramBankWrapper();
    GX_SetBankForBG(1);
    GX_SetBankForOBJ(2);
    GX_SetBankForSubBG(4);
    GX_SetBankForSubOBJ(8);
    GX_SetGraphicsMode(1, 0, 0);
    GXS_SetGraphicsMode(0);
    reg_GX_DISPCNT = reg_GX_DISPCNT & 0xffcfffef;
    reg_GXS_DB_DISPCNT = (reg_GXS_DB_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x7000000;
    reg_GX_DISPCNT = reg_GX_DISPCNT & ~0x38000000;
    reg_GX_POWCNT = reg_GX_POWCNT | 0x8000;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x418;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x208;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x108;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x8;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & 0x43) | 0x210;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & 0x43) | 0x8;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & 0x43) | 0x108;
    void *charFile = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_USA_D_2D_MGVS_BG_MENU_COMMON_NCG_BIN);
    u32 charDataSize = *(u32 *) charFile >> 8;
    UncompressToHalfwords(charFile, G2_GetBG3CharPtr());
    u32 *subBg3CharPtr = SUB_BG3_CHAR_U32();
    MIi_CpuCopyFast(G2_GetBG3CharPtr(), subBg3CharPtr, charDataSize);
    FreeBlockIfNotNull(charFile);
    void *paletteFile = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON_J_NCL_BIN);
    GX_LoadBGPltt(paletteFile, 0, 0x200);
    GXS_LoadBGPltt(paletteFile, 0, 0x200);
    FreeBlockIfNotNull(paletteFile);
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER_MESSAGE01_NSC_BIN, G2_GetBG1ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_D_2D_MGVS_BG_LAYER01_NSC_BIN, G2_GetBG2ScrPtr());
    void *screenFile = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_BG_MENU_COMMON01_NSC_BIN);
    u32 screenDataSize = *(u32 *) screenFile >> 8;
    UncompressToHalfwords(screenFile, G2_GetBG3ScrPtr());
    u32 *subBg3ScrPtr = SUB_BG3_SCR_U32();
    MIi_CpuCopyFast(G2_GetBG3ScrPtr(), subBg3ScrPtr, screenDataSize);
    FreeBlockIfNotNull(screenFile);
    LoadCompressedFileInto(FILE_MG_ENTRY_D_2D_MGVS_BG_LAYER08_NSC_BIN, G2S_GetBG2ScrPtr());
    LoadCompressedFileInto(FILE_MENU_COMMON_USA_D_2D_MGVS_MENU_COMMON_NCE_NCG_BIN, SUB_OBJ_VRAM_PTR);
    void *objPaletteFile = LoadFileToHeapAndStoreCache(FILE_MENU_COMMON_D_2D_MGVS_MENU_COMMON_J_NCL_BIN);
    GXS_LoadOBJPltt(objPaletteFile, 0, 0x200);
    FreeBlockIfNotNull(objPaletteFile);
    reg_G2_BG1CNT = reg_G2_BG1CNT & ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    SetMainBg0Scroll(0, 0);
    SetMainBg1Scroll(0, 0);
    SetMainBg2Scroll(0, 0);
    SetMainBg3Scroll(0, 0);
    gMainDispcntFlags = 31;
    reg_G2S_DB_BG0CNT = (reg_G2S_DB_BG0CNT & ~3) | 1;
    reg_G2S_DB_BG2CNT = (reg_G2S_DB_BG2CNT & ~3) | 2;
    reg_G2S_DB_BG3CNT = (reg_G2S_DB_BG3CNT & ~3) | 3;
    SetSubBg0Scroll(0, 0);
    SetSubBg2Scroll(0, 0);
    SetSubBg3Scroll(0, 0);
    gSubDispcntFlags = 24;
    if (mKind <= 1) {
        gSubDispcntFlags |= 5;
    }
    mLinkLevelTileIndex = 0;
    SetupTextTargetsAndClearMap(SUB_BG0_CHAR_U8(), 0, 15, SUB_BG0_SCR_U16(), 0, 32, 32);
    SetupTextTargetsAndClearMap(BG0_CHAR_U8(), 0, 15, BG0_SCR_U16(), 0, 32, 32);
    if (mKind <= 1) {
        PrintMainScreenMessage(149);
    } else {
        PrintMainScreenMessage(147);
    }
    mStartButton.InitLobbyStartButton();
    mBackButton.InitBackButton(232, 170, 1, 0);
    mBackButton.mIsShown = 1;
    for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
        mSlotButtons[slotButtonIndex].InitSlotButton(slotButtonIndex);
    }
    for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
        mEntries[entryIndex].InitSlidingPlayerNameplate(entryIndex);
    }
    mTouchedSlotIndex = 0;
    mScrollFixedX = 0;
    mIsMessageTimerActive = 0;
    mMessageTimer = 3 * FRAMES_PER_SECOND;
    mStartFrames = 0;
    mSlideInEntryCount = 0;
    mIsStartCounting = 0;
    SetIrqsPerFrame(1);
    SetMusicVolumeTargetAndIsReached(70, -0x39000);
    return 1;
}

s32 LobbyScreen::AdvanceOnExecute() {
    mScrollFixedX += 0x800;
    gMainBg1ScrollX = (mScrollFixedX >> 12) & 0x1ff;
    mStartButton.UpdateItem();
    mBackButton.UpdateItem();
    for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
        mSlotButtons[slotButtonIndex].UpdateItem();
    }
    for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
        mEntries[entryIndex].UpdateItem();
    }
    switch (mState) {
        case LOBBY_SCREEN_STATE_TAKE_START_PRESS: {
            PrintSlotEntryTexts();

            s32 playerCount = gPresentParticipantCount;
            if (coop_linked ? playerCount == coop_players  // PORT: coop, no button needed
                            : playerCount == 4 || (playerCount > 1 && mStartButton.TryTakeStartPress(0) != 0)) {
                if (mKind == LOBBY_SCREEN_KIND_START_PARENT) {
                    StartParentSessionStepTimer();
                    mState = LOBBY_SCREEN_STATE_RENEW_SOUND_PARENT;
                    mStateCounter = 0;
                    gEndFadeRequestBlocked = 1;
                } else {
                    ClearEntryResetStagesExchangeUntilLevel();
                    mIsStartCounting = 1;
                    mState = LOBBY_SCREEN_STATE_RENEW_SOUND_FRAMES;
                }
                PrintMainScreenMessage(151);
                mStartButton.mIsEnabled = 0;
                mBackButton.mIsEnabled = 0;
                mBackButton.mIsShown = 0;
                break;
            }
            if (IsMultiBootParentActive() != 0) {
                if (playerCount > 1) {
                    PrintMainScreenMessage(150);
                } else {
                    PrintMainScreenMessage(149);
                }
            }
            if (coop_linked) break;  // PORT: coop
            if (mBackButton.TryTakeBackPress(0) == 0 && mBackButton.TryTakeBackPress(-1) == 0 &&
                (u16) (gStatusBits & 4) == 0) {
                break;
            }
            if (mKind == 2) {
                PrintMainScreenMessage(147);
                mState = LOBBY_SCREEN_STATE_SLOT_PRESS_AFTER_BACK;
                for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
                    mSlotButtons[slotButtonIndex].ResetAndSlideOut();
                }
                if (mBackButton.mTouchKind >= 1) {
                    mBackButton.mIsEnabled = 1;
                }
                gSubDispcntFlags &= ~5;
            } else {
                StartShutDownConnection();
            }
            break;
        }
        case LOBBY_SCREEN_STATE_SLOT_PRESS_AFTER_BACK:
        case LOBBY_SCREEN_STATE_SLOT_PRESS: {
            if (mBackButton.TryTakeBackPress(-1) != 0) {
                StartShutDownConnection();
                break;
            }
            s32 presentCount = 0;
            for (s32 slotIndex = 0; slotIndex < 4; slotIndex++) {
                ParticipantInfo *slotRecord = GetParentEntryInfo(slotIndex);
                if (slotRecord != NULL) {
                    slotRecord->RenderTextToObjVram(1, slotIndex, 0, 0);
                    presentCount++;
                }
            }
            if (mTouchedSlotIndex != presentCount) {
                s32 rowIndex = 0;
                for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
                    if (GetParentEntryInfo(slotButtonIndex) != NULL) {
                        mSlotButtons[slotButtonIndex].StartSlideToRow(presentCount, rowIndex);
                        rowIndex++;
                    } else {
                        mSlotButtons[slotButtonIndex].StartSlideToRow(presentCount, presentCount);
                    }
                }
            }
            for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
                if (mSlotButtons[slotButtonIndex].TryTakePressUnlessMoving(-1) != 0) {
                    if (TryEntryToParent((u8) slotButtonIndex) == 0) {
                        break;
                    }
                    PrintMainScreenMessage(153);
                    mSlotButtons[slotButtonIndex].ShowAlternateImageOrFlip();
                    mSlotButtons[slotButtonIndex].mIsEnabled = 0;
                    mTouchedSlotIndex = slotButtonIndex;
                    for (s32 otherButtonIndex = 0; otherButtonIndex < 4; otherButtonIndex++) {
                        if (otherButtonIndex == slotButtonIndex) {
                            mSlotButtons[otherButtonIndex].StartSlideToRow(1, 0);
                        } else {
                            mSlotButtons[otherButtonIndex].ResetAndSlideOut();
                        }
                    }
                    StartSound(NCS_SE_SYS_TITLE_BUTTON);
                    if (mKind == LOBBY_SCREEN_KIND_START_FAKE_SCAN) {
                        mState = LOBBY_SCREEN_STATE_SLOT_PRESS_POLL;
                    } else {
                        gSubDispcntFlags |= 5;
                        mState = LOBBY_SCREEN_STATE_TAKE_START_PRESS;
                    }
                    gEndFadeRequestBlocked = 1;
                    break;
                }
            }
            break;
        }
        case LOBBY_SCREEN_STATE_SLOT_PRESS_POLL:
            if (IsFakeChildStateOneOfFour() != 0) {
                PrintMainScreenMessage(148);
                mStateCounter = 180;
                mState = LOBBY_SCREEN_STATE_COUNT_DOWN_SLOT_PRESS;
                break;
            }
            if (IsConnectionStateFakeScan() == 0) {
                mState = LOBBY_SCREEN_STATE_RENEW_SOUND_LEVEL_TWO;
                mStateCounter = 0;
                PrintMainScreenMessage(151);
                mBackButton.mIsShown = 0;
                mSlotButtons[mTouchedSlotIndex].ResetAndSlideOut();
                break;
            }
            if (IsFakeChildState11() != 0) {
                break;
            }
            if (mBackButton.TryTakeBackPress(-1) == 0) {
                break;
            }
            ResetToSlotPressState();
            mBackButton.mIsAlternateImage = 0;
            mBackButton.FlipImageAndStartTimer();
            break;
        case LOBBY_SCREEN_STATE_COUNT_DOWN_SLOT_PRESS:
            mStateCounter -= 1;
            if (mStateCounter == 0) {
                ResetToSlotPressState();
            }
            break;
        case LOBBY_SCREEN_STATE_RENEW_SOUND_PARENT:
            RenewPlayingSound();
            if (IsConnectionStateParentSessionStep() == 0) {
                mState = LOBBY_SCREEN_STATE_RENEW_SOUND_LEVEL_TWO;
                mStateCounter = 0;
                TryLoadUnloadableArchiveSlotList();
                mUnloadsArchiveSlotList = 1;
                break;
            }
            mStateCounter += 1;
            if (mStateCounter >= 0x708) {
                gStatusBits |= 0x8000;
            }
            break;
        case LOBBY_SCREEN_STATE_RENEW_SOUND_LEVEL_TWO:
            RenewPlayingSound();
            if (IsConnectionLevelTwo() != 0) {
                if (IsMultiBootParentActive() != 0) {
                    TryClearEntryFlag();
                }
                gSubDispcntFlags &= ~5;
                RequestStageUnlessInStage2(2);
                mState = LOBBY_SCREEN_STATE_RENEW_SOUND_FRAMES;
                mStateCounter = 0;
                mIsMessageTimerActive = 1;
                mIsStartCounting = 1;
                break;
            }
            mStateCounter += 1;
            if (mStateCounter >= 900) {
                gStatusBits |= 0x8000;
            }
            break;
        case LOBBY_SCREEN_STATE_RENEW_SOUND_FRAMES:
            RenewPlayingSound();
            if (mStartFrames >= 5 * FRAMES_PER_SECOND) {
                if (IsConnectionLevelTwo() != 0) {
                    StopMusic(30);
                    gIsSoundGroupSetUp = 0;
                    mState = LOBBY_SCREEN_STATE_RESTART_OUTPUT_EFFECT;
                    mStateCounter = 32;
                }
            }
            break;
        case LOBBY_SCREEN_STATE_RESTART_OUTPUT_EFFECT:
            mStateCounter -= 1;
            if (mStateCounter == 0) {
                StopAndStartOutputEffect();
                ClearUnreadSoundEngineByte();
                SetupSoundGroupWithOne(2);
                SetOwnSyncBitWrapper(0);
                mState = LOBBY_SCREEN_STATE_WAIT_ALL_SYNC_BITS;
                mStateCounter = 60;
            }
            break;
        case LOBBY_SCREEN_STATE_WAIT_ALL_SYNC_BITS:
            if (DoesAllHaveSyncBitWrapper(0) == 0) {
                mStateCounter -= 1;
                if (mStateCounter == 0) {
                    gStatusBits |= 0x8000;
                }
                break;
            }
            ClearOwnSyncBitWrapper(0);
            InitByteExchangeRandomState();
            RequestStageUnlessInStage2(1);
            gObjectIdToRequest = 0x14a;
            mState = LOBBY_SCREEN_STATE_REQUEST_OBJECT;
            break;
        case LOBBY_SCREEN_STATE_REQUEST_OBJECT:
            RequestObjectIfChangedWithValue(gObjectIdToRequest, 0, 0x7fff);
            mState = LOBBY_SCREEN_STATE_OBJECT_REQUESTED;
            break;
        case LOBBY_SCREEN_STATE_AFTER_SHUT_DOWN: {
            BOOL shutDownFlag = FALSE;
            BOOL isConnectionActive = FALSE;
            u8 connectionState = gConnectionState;
            if (connectionState != 0 && connectionState != CONNECTION_STATE_SHUT_DOWN) {
                isConnectionActive = 1;
            }
            if (isConnectionActive != 0 && connectionState != 8) {
                shutDownFlag = 1;
            }
            if (shutDownFlag == 0) {
                RequestObjectIfChangedWithValue(0x14d, 0, 0);
                mState = LOBBY_SCREEN_STATE_OBJECT_REQUESTED;
            }
            break;
        }
        case LOBBY_SCREEN_STATE_WAIT_FADE_CLEAR:
            if (gLastSetObjectFade->IsFadeClear() != 0) {
                gStatusBits |= 0x8000;
            }
            break;
    }
    if (mState >= LOBBY_SCREEN_STATE_RENEW_SOUND_FRAMES &&
        mState < LOBBY_SCREEN_STATE_RESTART_OUTPUT_EFFECT) {
        mStateCounter += 1;
        if (mStateCounter >= 0x1518) {
            gStatusBits |= 0x8000;
        }
    }
    if (mIsMessageTimerActive != 0) {
        mMessageTimer -= 1;
        if (mMessageTimer == 0) {
            PrintMainScreenMessage(152);
            mIsMessageTimerActive = 0;
        }
    }
    if (mIsStartCounting != 0) {
        mStartFrames += 1;
        if (mSlideInEntryCount < gPresentParticipantCount) {
            if (mStartFrames == 1) {
                PlaneVector unusedTarget(0x80000, 0x60000);
                {
                    PlaneVector easeTarget(0x80000, 0x60000);
                    mEntries[gOwnParticipantIndex].StartEasedMove(&easeTarget, 0x20000);
                }
                ParticipantInfo *ownParticipantInfo = &gParticipantInfos[gOwnParticipantIndex];
                if (ownParticipantInfo->mIsFilled == 0) {
                    ownParticipantInfo = NULL;
                }
                ownParticipantInfo->RenderTextToObjVram(1, gOwnParticipantIndex, 0, 0);
            } else if (mStartFrames == 3 * FRAMES_PER_SECOND) {
                mSlideInEntryCount = gPresentParticipantCount;
                for (s32 entryIndex = 0; entryIndex < mSlideInEntryCount; entryIndex++) {
                    mEntries[entryIndex].StartSlideIn();
                    mEntries[entryIndex].StartBlinkIfOwnPlayer();
                }
            }
        }
    }
    return 1;
}

s32 LobbyScreen::DrawObject() {
    mStartButton.DrawItem();
    mBackButton.DrawItem();
    for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
        mSlotButtons[slotButtonIndex].DrawItem();
    }
    if (mIsStartCounting != 0) {
        for (s32 entryIndex = 0; entryIndex < 4; entryIndex++) {
            mEntries[entryIndex].DrawItem();
        }
    }
    return 1;
}

s32 LobbyScreen::Release() {
    if (gRequestedObjectId == 0x14d) {
        if (mUnloadsArchiveSlotList != 0) {
            UnloadUnloadableArchiveSlotList();
        }
    } else if (gRequestedObjectId == 0x14a) {
        ClearFourWordTable();
        ResetNextAndLoadedObjectIdToNone();
    }
    UnloadArchiveSlot(21);
    return 1;
}

void LobbyScreen::PrintSlotEntryTexts() {
    SetTextTargets(SUB_BG0_CHAR_U8(), 0, 15, SUB_BG0_SCR_U16(), 0, 32, 32);
    u16 rowIndex = 0;
    for (s32 slotIndex = 0; slotIndex < 4; rowIndex++, slotIndex++) {
        RenderEntryTextToScreenMap(slotIndex, (rowIndex + 1) * 96 + 8, 16, 1, 0);
    }
}

void LobbyScreen::PrintMainScreenMessage(s32 textIndex) {
    SetTextTargets(BG0_CHAR_U8(), 0, 15, BG0_SCR_U16(), 612, 24, 4);
    RenderTextToScreenMap((s16) textIndex, 0, 0, 1, 0);
}

void LobbyScreen::ResetToSlotPressState() {
    ShutDownConnection();
    TryStartFakeScanConnection();
    PrintMainScreenMessage(147);
    for (s32 slotButtonIndex = 0; slotButtonIndex < 4; slotButtonIndex++) {
        mSlotButtons[slotButtonIndex].ResetAndSlideOut();
    }
    mTouchedSlotIndex = 0;
    if (mBackButton.mTouchKind >= 1) {
        mBackButton.mIsEnabled = 1;
    }
    mState = LOBBY_SCREEN_STATE_SLOT_PRESS;
    StartSound(NCS_SE_SYS_TITLE_RETBUTTON);
    gEndFadeRequestBlocked = 0;
}

void LobbyScreen::StartShutDownConnection() {
    ShutDownConnection();
    mState = LOBBY_SCREEN_STATE_AFTER_SHUT_DOWN;
}

void LobbyScreen::RenewPlayingSound() {
    mPlayingSoundId = StartOrRenewEntryId(mPlayingSoundId, 1, 55, 0);
}

LobbyStartButton::LobbyStartButton() {}

LobbyStartButton::~LobbyStartButton() {}

void LobbyStartButton::InitLobbyStartButton() {
    InitMovingWidget(1, -128, 160, 96, 28);
    mFlipTimerMax = 30;
    mIsShown = 1;
}

void LobbyStartButton::UpdateItem() {
    MovingWidget::UpdateItem();
    BOOL hadMoveState = IsMoveStateNonzero(mMoveState);
    if (mIsShown != 0 && gPresentParticipantCount > 1) {
        StartSlideToColumn(1);
        if (hadMoveState == 0) {
            if (IsMoveStateNonzero(mMoveState) != 0) {
                StartSound(NCS_SE_SYS_VSENTRY_APPENDED);
            }
        }
    } else {
        StartSlideToColumn(0);
        if (hadMoveState == 0) {
            if (IsMoveStateNonzero(mMoveState) != 0) {
                if (mIsEnabled != 0) {
                    StartSound(NCS_SE_SYS_VSENTRY_REMOVED);
                }
            }
        }
    }
    if (mIsEnabled != 0) {
        return;
    }
    if (mFlipTimer == 0) {
        mIsShown = 0;
    }
}

void LobbyStartButton::DrawItem() {
    if (IsMultiBootParentActive() == 0) {
        return;
    }
    AddOamEntriesToSecondList(gOamSourceEntryTable[mIsAlternateImage + 134], mPosX, mPosY);
}

BOOL LobbyStartButton::TryTakeStartPress(s32 slotIndex) {
    BOOL isTaken = TryTakePressUnlessMoving(slotIndex);
    if (isTaken != 0) {
        FlipImageAndStartTimer();
        mIsEnabled = 0;
        StartSound(NCS_SE_BTL_TOP_START_BUT);
    }
    return isTaken;
}

void LobbyStartButton::StartSlideToColumn(s32 sideIndex) {
    PlaneVector slideTarget(gStartButtonPosX[sideIndex] << 12, 0xa0000);
    {
        PlaneVector slideTargetCopy(slideTarget);
        StartEasedMove(&slideTargetCopy, 0x18000);
    }
}

SlotButton::SlotButton() {}

SlotButton::~SlotButton() {}

void SlotButton::InitSlotButton(s32 slotIndex) {
    InitMovingWidget(1, 128, 208, 56, 16);
    mSlotIndex = slotIndex;
    mImageIndex = slotIndex * 2 + 142;
}

void SlotButton::DrawItem() {
    AddOamEntriesToSecondList(gOamSourceEntryTable[mImageIndex + mIsAlternateImage], mPosX, mPosY);
}

void SlotButton::StartSlideToRow(s32 presentCount, s32 slotIndex) {
    if (slotIndex < 0) {
        slotIndex = mSlotIndex;
    }
    PlaneVector slideTarget(0x80000, gSlotButtonRowByCount[presentCount][slotIndex] << 12);
    {
        PlaneVector slideTargetCopy(slideTarget);
        StartEasedMove(&slideTargetCopy, 0x10000);
    }
}

void SlotButton::ResetAndSlideOut() {
    mIsAlternateImage = 0;
    if (mTouchKind >= 1) {
        mIsEnabled = 1;
    }
    StartSlideToRow(0, -1);
}

s16 gStartButtonPosX[2] = {-128, 104};

ProcessKind gKindRecord334 = {CreateLobbyScreen, 0x14e, 0x14e};

u8 gSlotButtonRowByCount[5][4] = {
    {0xd0, 0xd0, 0xd0, 0xd0}, {0x60, 0xd0, 0xd0, 0xd0}, {0x38, 0x80, 0xd0, 0xd0},
    {0x28, 0x60, 0x98, 0xd0}, {0x18, 0x48, 0x78, 0xa8},
};
