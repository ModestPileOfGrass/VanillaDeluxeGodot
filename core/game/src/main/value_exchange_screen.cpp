#include "main/second_startup_screen.h"
#include "types.h"
#include "main/kind_overlays.h"
#include "main/main_oam_entries.h"
#include "main/system_init_and_sleep.h"
#include "main/smoothed_value.h"
#include "registers.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "main/save_blocks.h"
#include "overlay_ids.h"
#include "main/text_panel.h"
#include "main/remembered_game_state.h"
#include "autoload_2/process_create_delete.h"
#include "main/screen_transition.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/wireless_connection_stages.h"
#include "main/sound_requests.h"
#include "main/line_rider.h"
#include "main/plane_vector.h"
#include "vram_load_2d_graphics.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "main/screen_transition_process.h"
#include "timing.h"

BOOL gIsSubScreenUpdateEnabled = TRUE;
ProcessKind gValueExchangeScreenRecord = {CreateValueExchangeScreen, 1, 8};

Process *CreateValueExchangeScreen(void) {
    return new ValueExchangeScreen;
}

void LoadOverlaysArchivesAndSoundGroup(s32 unusedArgument) {
    TryLoadArchiveSlotPositiveAlignment(9, NULL);
    TryLoadArchiveSlotPositiveAlignment(5, NULL);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV011_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV010_ID);
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV052_ID);
    InitMainScreenLoadOverlaysAndFiles();
    SetCurrentSoundArchiveToZero();
    LoadGroupSixAndSetPlayableCountTwo();
    UnloadArchiveSlot(5);
}

void RunStartupThenLoadOverlays(s32 unusedArgument) {
    InitSoundLoadOverlayFilesAndHooks(0);
    LoadOverlaysArchivesAndSoundGroup(0);
    gAreMainScreenOverlaysLoaded = TRUE;
}

static inline BOOL func_020032c8_inline(u8 value) {
    return value == 2;
}

void ReceiveSlotValueWrapper(s32 slotIndex, ValueExchangeScreen *screen) {
    screen->ReceiveSlotValue(slotIndex);
}

void ValueExchangeScreen::SetupMainAndSubScreens() {
    DisableEachBank();
    GX_SetBankForOBJ(1);
    GX_SetBankForSubBG(0x80);
    GX_SetBankForSubOBJ(0x100);
    GX_SetGraphicsMode(1, 5, 1);
    reg_GX_DISPCNT = (reg_GX_DISPCNT & 0xffcfffef) | 0x200010;
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT = (reg_GX_DISPCNT & ~0x38000000) | 0x8000000;
    reg_GX_POWCNT |= 0x8000;
    reg_G2_BG0CNT = (reg_G2_BG0CNT & 0x43) | 0x418;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & 0x43) | 0x4208;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & 0x43) | 0x108;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & 0x43) | 0x8;
    reg_G2_BG1CNT &= ~3;
    reg_G2_BG1CNT = (reg_G2_BG1CNT & ~3) | 1;
    reg_G2_BG2CNT = (reg_G2_BG2CNT & ~3) | 2;
    reg_G2_BG3CNT = (reg_G2_BG3CNT & ~3) | 3;
    reg_G2_BG0OFS = 0;
    reg_G2_BG1OFS = 0;
    reg_G2_BG2OFS = 0;
    reg_G2_BG3OFS = 0;
    reg_GX_DISPCNT &= ~0x1f00;
    gDispcntLayerBits = 16;
    reg_GX_POWCNT = (reg_GX_POWCNT & 0xfffffdf1) | 0x20e;
    GX_DispOn();
    reg_GXS_DB_DISPCNT |= 0x10000;
    mLinkLevelTileIndex = 0x3de;
    if (gMultiBootDataBytes[1] == 1) {
        gParticipantCharacterIndices[0] = 1;
        gParticipantCharacterIndices[1] = 0;
    } else {
        gParticipantCharacterIndices[0] = 0;
        gParticipantCharacterIndices[1] = 1;
    }
    mSubScreenAnimation.LoadSubScreen();
}

s32 ValueExchangeScreen::TryInitOnCreate() {
    u16 paletteEntry;

    paletteEntry = 0;
    gScreenTransitionHolder.mScreenTransition.SetupTransition(SCREEN_TRANSITION_MODE_BRIGHTNESS_BLEND, 1, 0);
    GX_LoadBGPltt(&paletteEntry, 0, 2);
    gIsEndFadeBitsActionEnabled = 0;
    SetupMainAndSubScreens();
    RegisterMessageScreenCallbacks();
    SetGgidAndTryStartParentEntry();
    mState = VALUE_EXCHANGE_STATE_START_CALLBACK;
    SetIrqsPerFrame(1);
    mElapsedFrames = 0;
    gScreenTransitionHolder.mScreenTransition.mLevel[0] = 0x1000;
    gScreenTransitionHolder.mScreenTransition.mLevel[1] = 0x1000;
    gLinkSessionKind = 2;
    mValueExchange.SetupBuffersAndHandler(2, ReceiveSlotValueWrapper, this);
    mReceivedMask = 0;
    SetFileLoadLevelToTemporaryBuffer();
    return TRUE;
}

s32 ValueExchangeScreen::AdvanceOnExecute() {
    s32 value;
    s32 allReceived;
    s32 i;
    ParticipantInfo *participantInfo;

    if (gIsSubScreenUpdateEnabled != 0) {
        mSubScreenAnimation.UpdateSubScreen();
    }
    switch (mState) {
        case VALUE_EXCHANGE_STATE_START_CALLBACK:
            if (func_020032c8_inline(gConnectionLevel)) {
                RunOrQueueCallbackWithStage(RunStartupThenLoadOverlays, 0, 90, 2);
                mState = VALUE_EXCHANGE_STATE_UNTIL_CALLBACK_DONE;
                mElapsedFrames = 0;
            } else {
                mElapsedFrames = mElapsedFrames + 1;
                if (mElapsedFrames >= 15 * FRAMES_PER_SECOND) {
                    gStatusBits |= 0x8000;
                }
            }
            break;
        case VALUE_EXCHANGE_STATE_UNTIL_CALLBACK_DONE:
            if (IsQueuedCallbackDone(-1) == 0) {
                break;
            }
            mState = VALUE_EXCHANGE_STATE_SEND_VALUE;
        case VALUE_EXCHANGE_STATE_SEND_VALUE:
            if (mValueExchange.TrySendValue(&value) != 0) {
                mState = VALUE_EXCHANGE_STATE_UNTIL_ALL_RECEIVED;
            }
            break;
        case VALUE_EXCHANGE_STATE_UNTIL_ALL_RECEIVED:
            allReceived = 1;
            for (i = 0; i < 2; i++) {
                if ((mReceivedMask & (1 << i)) == 0) {
                    allReceived = 0;
                    break;
                }
            }
            if (allReceived != 0) {
                SetOwnSyncBitWrapper(0);
                mState = VALUE_EXCHANGE_STATE_UNTIL_ALL_SYNCED;
            }
            break;
        case VALUE_EXCHANGE_STATE_UNTIL_ALL_SYNCED:
            if (DoesAllHaveSyncBitWrapper(0) != 0) {
                ClearOwnSyncBitWrapper(0);
                InitByteExchangeRandomState();
                ClearSeqIdOverride();
                participantInfo = gParticipantInfos;
                if (participantInfo->mIsFilled == 0) {
                    participantInfo = NULL;
                }
                WriteText(&gArgumentSourceText, &participantInfo->mNickName, participantInfo->mNickNameLength);
                gScreenTransitionHolder.mScreenTransition.mUnk_5c4 = 0;
                gScreenTransitionHolder.mScreenTransition.mFullLevelBrightness = -16;
                RequestObjectAndFadeOut(5, 0);
                mState = VALUE_EXCHANGE_STATE_FADE_OUT_REQUESTED;
            }
            break;
    }
    if (mState >= VALUE_EXCHANGE_STATE_UNTIL_CALLBACK_DONE &&
        mState < VALUE_EXCHANGE_STATE_FADE_OUT_REQUESTED) {
        mElapsedFrames = mElapsedFrames + 1;
        if (mElapsedFrames >= 0x1518) {
            gStatusBits |= 0x8000;
        }
    }
    return TRUE;
}

s32 ValueExchangeScreen::DrawObject() {
    mSubScreenAnimation.DrawSubScreen();
    return TRUE;
}

s32 ValueExchangeScreen::Release() {
    return TRUE;
}

void ValueExchangeScreen::ReceiveSlotValue(s32 slotIndex) {
    u8 *deliveredValue;

    if (slotIndex == 0) {
        deliveredValue = mValueExchange.mParticipantBuffers[slotIndex];
        gButtonLayouts[0] = deliveredValue[0];
        gButtonLayouts[1] = deliveredValue[0];
        SetCaptureOutputLevel(deliveredValue[1]);
    }
    mReceivedMask |= 1 << slotIndex;
}
