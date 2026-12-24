#include "main/key_history_main_loop.h"
#include "main/save_blocks.h"
#include "main/start_sleep_sounds_not_child.h"
#include "main/scene_hooks.h"
#include "main/random_init_from_ticks.h"
#include "main/emitter_managers.h"
#include "types.h"
#include "main/textured_strip.h"
#include "particle_system.h"
#include "main/end_fade_process.h"
#include "main/screen_oam.h"
#include "main/sub_screen_animation.h"
#include "main/file_slot.h"
#include "arm_fifo_messaging.h"
#include "registers.h"
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "autoload_3/sound_engine_flags.h"
#include "main/display_and_geometry_init.h"
#include "main/connection_callback_queue.h"
#include "overlay_ids.h"
#include "itcm/irq_wake.h"
#include "main/system_init_and_sleep.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/file_loading.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/kind_overlays.h"
#include "main/sub_oam_entries.h"
#include "main/course_table.h"
#include "vram_bank_display_setup_2.h"
#include "background_pointer_getters.h"
#include "interrupt_control.h"
#include "interrupt_table_init.h"
#include "heap_block_free_and_resize.h"
#include "dma_copy_fill_wait_5.h"
#include "main/input_repeat.h"

#pragma thumb on
u8 gBackupString[8] = "Mario2d";  // PORT: C++ linkage, as in the header

s32 MuteAndClearSeqCounts(void) {
    gIsVolumeMuted = 1;
    ClearPlayableSeqCounts();
    return 0;
}

s32 StartSoundUnlessState9(s32 soundId, s32 returnValue) {
    BOOL isConnectionShutDown = gConnectionState == CONNECTION_STATE_SHUT_DOWN ? 1 : 0;
    if (isConnectionShutDown == 0) {
        StartSound(soundId);
        return returnValue;
    }
    return 0;
}

s32 StartSleepInSoundFrameCountChild(void) {
    return StartSoundUnlessState9(12, 60);
}

s32 StartSleepOutSoundFrameCountChild(void) {
    return StartSoundUnlessState9(13, 120);
}

s32 UnmuteAndSetSeqCounts(void) {
    gIsVolumeMuted = 0;
    SetPlayableSeqCounts();
    return 0;
}

s32 AdvanceSoundIfReady(void) {
    if (gIsSoundEngineReady != 0) {
        AdvanceSound();
    }
    return 0;
}

void InitSystemBeforeMainLoop(void) {
    u32 isMultiBootChild;
    OS_InitIrqTable();
    ResetIrqQueuesAndSetCountHandler();
    OS_EnableIrqMask(1);
    reg_OS_IME;
    reg_OS_IME = 1;
    OS_EnableInterrupts();
    GX_VBlankIntr(1);
    isMultiBootChild = ConnectionMB_IsMultiBootChild();
    InitTick();
    GetScaledTick();
    NopBeforeResetDisplayRegisters();
    ResetDisplayRegisters();
    PXI_Init();
    InitTouchAndClearSourcePointers();
    InitConnectionState(4);
    InitBackupAndStoreString(0xd01, gBackupString);
    InitFileSystem();
    LoadStartupArchiveSlotList();
    if (isMultiBootChild != 0) {
        OS_DisableIrqMask(0x100000);
    }
    if (isMultiBootChild == 0) {
        LoadBuildtimeText();
    }
    CreateProcessHeap(0x5b000, NULL);  // PORT: was 0x3b000
    InitDisplayAndG3x();
    ClearElapsedFramesAndWord();
    gKindRecordsByNumber = (KindTableRecord **) gKindRecordTable;
    InitRandomFromTicks();
    StartDisplayAndRequestObject();
    reg_G3_LIGHT_VECTOR = 0x296a5800;
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_DIF_AMB = 0x7fff;
    reg_G3_SPE_EMI = 0;
    SetupKindOverlayHooks();
    gWrapMask = -1;
    InitScreenOamBuffers();
    NopAfterSystemInit();
}

void KeyHistoryMainLoop(void) {
    u32 downBits;
    u8 writeIndex;
    G2x_SetBlendBrightness_(&reg_G2_BLDCNT, 63, -16);
    G2x_SetBlendBrightness_(&reg_G2S_DB_BLDCNT, 63, -16);
    while (1) {
        gMainLoopStage = 11;
        UpdateSleep();
        gMainLoopStage = 2;
        ResetFrameAndUpdateFades();
        gMainLoopStage = 22;
        UpdateTouchRecords();
        gMainLoopStage = 23;
        UpdateInputAndRepeatBits();
        downBits = gParticipantInputBits[gOwnParticipantInputIndex].mDownBits;
        gLatestDownBits = downBits;
        writeIndex = gKeyHistoryWriteIndex;
        gKeyHistory[writeIndex] = downBits;
        gKeyHistoryWriteIndex = (writeIndex + 1) & 0x1f;
        UpdateEndFadeRequest();
        gMainLoopStage = 3;
        CreateRequestedObjectIfPending();
        gMainLoopStage = 4;
        UpdateObjectLists();
        WriteOwnRecordAndExchangeBytes();
        gMainLoopStage = 5;
        UpdateSceneHooksBeforeFlush();
        gElapsedFrames++;
        gMainLoopStage = 6;
        OS_DisableIrqMask(1);
        FlushAndSwapBuffersIfEnabled();
        gMainLoopStage = 7;
        SuspendUntilIrqCountThenCallback();
        gMainLoopStage = 21;
        AdvanceConnection();
        SetIrqCount(0);
        gMainLoopStage = 9;
        if (gIsSoundEngineReady != 0) {
            AdvanceSound();
        }
    }
}

void InitAndRunMainLoop(void) {
    InitTickAlarmThreadThenSetHandler();
    ExchangeHeapGroupId(gMainHeap, 2);
    InitSystemBeforeMainLoop();
    ExchangeHeapGroupId(gMainHeap, 3);
    KeyHistoryMainLoop();
}

void LoadOverlayAndSetHandlers(u32 unusedZero) {
    u32 isMultiBootChild;
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV130_ID);
    gIsOverlay130Loaded = 1;
    isMultiBootChild = ConnectionMB_IsMultiBootChild();
    InitSoundEngineWithZero();
    if (isMultiBootChild != 0) {
        SetCaptureOutputFromLevel((u8) gSaveCache.mSlotIndexBlock.mCaptureOutputLevel);
    }
    InitFileIdRangeInsideOverlay(isMultiBootChild);
    if (isMultiBootChild == 0) {
        SetupSoundGroupWithOne(0);
    }
    SetMgvsEmitterResourceFile((LoadedFile *) LoadFileToHeapAndStoreCache(FILE_PARTICLE_MGVS_SPL_SPA));
    gSleepStartHook = (void (*)(void)) MuteAndClearSeqCounts;
    if (ConnectionMB_IsMultiBootChild() != 0) {
        gSleepInHook = StartSleepInSoundFrameCountChild;
        gSleepOutHook = StartSleepOutSoundFrameCountChild;
    } else {
        gSleepInHook = StartSleepInSoundFrameCountNotChild;
        gSleepOutHook = StartSleepOutSoundFrameCountNotChild;
    }
    gSleepEndHook = (void (*)(void)) UnmuteAndSetSeqCounts;
    gAfterIrqWaitHook = AdvanceSoundIfReady;
}

BOOL IsOverlay130Loaded(void) {
    return gIsOverlay130Loaded;
}
#pragma thumb off

u8 gIsOverlay130Loaded;
u8 gKeyHistoryWriteIndex;
u32 gLatestDownBits;
s32 gMainLoopStage;
u16 gKeyHistory[32];
