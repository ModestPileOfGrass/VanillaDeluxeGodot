#include "coop.h"  // PORT: coop
#include "main/system_init_and_sleep.h"
#include "main/file_slot.h"
#include "main/sound_requests.h"
#include "registers.h"
#include "autoload_3/halt_thread_state.h"
#include "autoload_3/sound_player_state_and_kind_records.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "main/display_and_geometry_init.h"
#include "main/save_blocks.h"
#include "types.h"
#include "main/connection_callback_queue.h"
#include "overlay_ids.h"
#include "itcm/irq_wake.h"
#include "main/halt_snapshot.h"
#include "main/halt_screen_and_irq_wait.h"
#include "main/archive_slots.h"
#include "main/file_slot_loading.h"
#include "main/text_reader_and_canvas.h"
#include "texture_vram_key_and_range_save.h"
#include "main/sub_oam_entries.h"
#include "main/course_table.h"
#include "fixed_point_graphics_setup.h"
#include "vram_bank_display_setup_2.h"
#include "background_pointer_getters.h"
#include "cpu_copy_clear_16.h"
#include "interrupt_control.h"
#include "interrupt_table_init.h"
#include "heap_block_free_and_resize.h"
#include "file_archive_access.h"
#include "vram_bank_display_setup.h"
#include "hblank_interrupt_and_texture_palette_size.h"
#include "vram_bank_display_setup_4.h"
#include "arena_cache_init_2.h"
#include "exception_handler_and_timer_setup.h"
#include "tick_alarm_and_reset_init.h"
#include "power_management_commands.h"
#include "card_removal_handling.h"
#include "geometry_flush_and_node_opcodes.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/main_thread_and_idle_thread_stack.h"

const s32 gIdentityAffineMatrix[4] = {0x1000, 0x0, 0x0, 0x1000};

u8 gMario2dBackupString[8] = {'M', 'a', 'r', 'i', 'o', '2', 'd', '\0'};

void EnableLcdPowerAndRestoreBacklight(void) {
    s32 lcdPowerOn;

    lcdPowerOn = 1;
    while (PM_GetLCDPower() != 1 && PM_SetLCDPower(lcdPowerOn) != 1) {
        SuspendUntilNextIrq();
    }
    RestoreBacklightOrHalt();
    gSleepState = 7;
}

void ClearSleepStateDelayedUpdateLoop(void) {
    s32 delayRemaining;
    delayRemaining = 180;
    if (gSleepState == 7) {
        gSleepState = 0;
    }
    while (1) {
        s32 sleepIrqsPerFrame = gSleepIrqsPerFrame;
        if (delayRemaining > 0) {
            delayRemaining -= sleepIrqsPerFrame;
        } else {
            UpdateSleep();
        }
        SuspendUntilIrqCountThenCallback();
        gAfterIrqWaitHook();
    }
}

void UpdateSleepWhileStateThenForward(u32 startupWord) {
    while (gSleepState != 0) {
        UpdateSleep();
        SuspendUntilIrqCountThenCallback();
        gAfterIrqWaitHook();
    }
    StopDmaSendPxiThenWaitForReset(startupWord);
}

u8 IsRecentlySlept(void) {
    return gIsRecentlySlept;
}

static inline BOOL IsConnectionStateShutDown(u8 connectionState) {
    return connectionState == 9;
}

s32 StartSoundGetFrameCountUnlessState9(u32 soundId, u32 returnValue) {
    if (IsConnectionStateShutDown(gConnectionState)) {
        return 0;
    }
    StartSoundId(soundId, NULL);
    return returnValue;
}

s32 StartSleepInSoundGetFrameCount(void) {
    return StartSoundGetFrameCountUnlessState9(239, 60);
}

s32 StartSleepOutSoundGetFrameCount(void) {
    return StartSoundGetFrameCountUnlessState9(240, 120);
}

s32 UpdateSoundRequestWrapper(void) {
    UpdateSoundRequest();
    return 0;
}

void NopAfterOsInit(void) {}

BOOL StopAllDma(void) {
    u32 i;

    for (i = 0; i < 4; i++) {
        MI_StopDma(i);
    }
    return TRUE;
}

void InitSystem(void) {
    u32 isMultiBootChild;
    u16 masterEnableValue;

    OS_InitIrqTable();
    ResetIrqQueuesAndSetWakeHandler();
    OS_EnableIrqMask(1);
    masterEnableValue = reg_OS_IME;
    reg_OS_IME = 1;
    ((void (*)(u32)) OS_EnableInterrupts)(1);
    GX_VBlankIntr(1);
    isMultiBootChild = ConnectionMB_IsMultiBootChild();
    NopBeforeResetDisplayRegisters();
    ResetDisplayRegisters();
    PM_Init();
    InitBackupAndStoreString(0xd01, gMario2dBackupString);
    ClearSaveCache();
    InitFileSystem();
    LoadStartupArchiveSlotList();
    if (isMultiBootChild != 0) {
        OS_DisableIrqMask(0x100000);
    }
    if (isMultiBootChild == 0) {
        LoadBuildtimeText();
    }
    InitTouchAndClearSourcePointers();
    InitConnectionState(2);
    InitTick();
    CreateProcessHeap(coop_campaign() ? 0x58000 : 0x38000, NULL);  // PORT: coop, twice the players and more awake things
    InitSlotInput();
    InitGlobalDefaults();
    NopAfterInitGlobalDefaults();
    InitDisplay();
    if (isMultiBootChild != 0) {
        InitSoundArchiveOnMemory();
    } else {
        InitSoundHeapAndCapture();
    }
    ClearElapsedFramesAndWord();
    gKindRecordsByNumber = (KindTableRecord **) gKindRecordTable;
    ClearTouchState();
    SetupScreenTransitionAndFirstKind();
    NNS_G3dGeFlushBuffer();
    GX_SetBankForTex(3);
    reg_G3_LIGHT_VECTOR = 0x296a5800;
    reg_G3_LIGHT_COLOR = 0x7fff;
    reg_G3_DIF_AMB = 0x7fff;
    reg_G3_SPE_EMI = 0;
    SetupKindOverlayHooks();
    reg_GX_POWCNT |= 0x8000;
    LoadFontsAndResetTextSources();
    NopAfterLoadFonts();
    NopAfterSystemInit();
}

void MainLoop(void) {
    SuspendUntilNextIrq();
    GX_DispOn();
    while (1) {
        UpdateSleep();
        UpdateTouchRecords();
        UpdateInputAndRepeatBits();
        ResetOamBuffersWrapper();
        if (ResetGeometryAndUpdateTransition() != 0) {
            CreateMainLoopRequestedObject();
            UpdateObjectLists();
            RenderTextCanvases();
        }
        gElapsedFrames++;
        NNS_G3dGeFlushBuffer();
        reg_G3_SWAP_BUFFERS = (gSwapBuffersBit1 << 1) | gSwapBuffersBit0;
        WriteOwnRecordAndExchangeBytes();
        SuspendUntilIrqCountThenCallback();
        AdvanceConnection();
        FlushTextCanvases();
        WriteBgScrollThenBuildAndUploadOam();
        UpdateSoundRequest();
    }
}

void InitTickAlarmThreadThenSetHandler(void) {
    OS_InitTick();
    OS_InitAlarm();
    OS_InitThread();
    SetUserExceptionHandlerAndArg((u32) StoreSnapshotAndRunHaltScreen, (u32) &OSi_LauncherThread);
}

void InitTickThenSystemAndMainLoop(void) {
    InitTickAlarmThreadThenSetHandler();
    InitSystem();
    MainLoop();
}

void InitOsCardCallbackAndMainHeap(void) {
    OS_Init();
    NopAfterOsInit();
    CARD_SetPulledOutCallback((s32(*)(s32)) StopAllDma);
    gHeapOptionFlags = 1;
    CreateMainHeapAndHookThreadSwitch();
    NopAfterMainHeapCreate();
}

void InitFileIdRangeInsideOverlay(u32 unusedArg) {
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV001_ID);
    InitFileIdRangeFromBuildtime();
    DecrementOverlayCountOrHalt((u32) SDK_OVERLAY_OV001_ID);
}

void InitSoundLoadOverlayFilesAndHooks(s32 unusedZero) {
    u32 isMultiBootChild;

    isMultiBootChild = ConnectionMB_IsMultiBootChild();
    if (isMultiBootChild != 0) {
        InitSoundHeapAndCapture();
    }
    LoadOverlayOrHalt((u32) SDK_OVERLAY_OV000_ID);
    InitFileIdRangeInsideOverlay(isMultiBootChild);
    AssignFileSlotIndices();
    gSleepInHook = StartSleepInSoundGetFrameCount;
    gSleepOutHook = StartSleepOutSoundGetFrameCount;
    gAfterIrqWaitHook = UpdateSoundRequestWrapper;
}

BOOL StartThreadOrRunDirectly(void (*threadFunction)(u32), u32 threadArgument, u32 priority, void *stackBlock,
                              u32 stackSize) {
    if (gThreadCreated != 0) {
        threadFunction(threadArgument);
        return TRUE;
    }
    gThreadCreated = 1;
    s32 signedStackSize = stackSize;
    if (stackBlock == NULL) {
        gThreadStackHeap = gProcessHeap;
        stackBlock = AllocFromHeapExWrapper(gProcessHeap, signedStackSize, -4);
        gThreadStackBlock = stackBlock;
    }
    OS_CreateThread(&gThread, threadFunction, threadArgument, (u8 *) stackBlock + signedStackSize, signedStackSize,
                    priority);
    OS_SetThreadStackWarningOffset(&gThread, 0x400);
    SetThreadHeap(&gThread, gCurrentHeap);
    OS_WakeupThreadDirect(&gThread);
    return FALSE;
}

BOOL TryFreeThreadStackIfTerminated(void) {
    if (gThreadCreated == 0) {
        return TRUE;
    }
    if (OS_IsThreadTerminated(&gThread) == 0) {
        return FALSE;
    }
    if (gThreadStackBlock != NULL) {
        FreeToHeapWrapper(gThreadStackHeap, gThreadStackBlock);
        gThreadStackBlock = NULL;
    }
    gThreadCreated = 0;
    return TRUE;
}

void RunInitFunctionByIndex(void) {
    RunMainInitFunction();
}

void DisableEachVramBank(void) {
    GX_DisableBankForLCDC();
    GX_DisableBankForBG();
    GX_DisableBankForOBJ();
    GX_DisableBankForARM7();
    GX_DisableBankForTex();
    GX_DisableBankForTexPltt();
    GX_DisableBankForClearImage();
    GX_DisableBankForBGExtPltt();
    GX_DisableBankForOBJExtPltt();
    GX_DisableBankForSubBG();
    GX_DisableBankForSubOBJ();
    GX_DisableBankForSubBGExtPltt();
    GX_DisableBankForSubOBJExtPltt();
}

void ResetDisplayRegisters(void) {
    if (GetStartupScreenValue() == 0 || GetMainFunctionIndex() == 1) {
        MIi_CpuClear16(0xffff, BG_PLTT_PTR, 2);
        MIi_CpuClear16(0xffff, SUB_BG_PLTT_PTR, 2);
    } else {
        MIi_CpuClear16(0, BG_PLTT_PTR, 2);
        MIi_CpuClear16(0, SUB_BG_PLTT_PTR, 2);
    }
    reg_GX_POWCNT |= 0x8000;
    reg_GX_POWCNT = (reg_GX_POWCNT & ~0x20e) | 0x20e;
    DisableEachVramBank();
    GX_HBlankIntr(0);
    GX_VBlankIntr(1);
    GX_SetGraphicsMode(1, 0, 0);
    reg_GX_DISPCNT &= ~0x1f00;
    reg_GX_DISPCNT &= ~0xe000;
    reg_GX_DISPCNT &= ~0x38000000;
    reg_GX_DISPCNT &= ~0x7000000;
    reg_GX_DISPCNT &= 0xffcfffef;
    reg_GX_DISPCNT &= 0xffbfff9f;
    reg_GX_DISPCNT &= ~0x800000;
    reg_GX_DISPCAPCNT = 0x80000000;
    reg_G2_BG0CNT &= 0x43;
    reg_G2_BG1CNT &= 0x43;
    reg_G2_BG2CNT &= 0x43;
    reg_G2_BG3CNT &= 0x43;
    reg_G2_BG0CNT &= ~0x40;
    reg_G2_BG1CNT &= ~0x40;
    reg_G2_BG2CNT &= ~0x40;
    reg_G2_BG3CNT &= ~0x40;
    reg_G2_BG0CNT &= ~3;
    reg_G2_BG1CNT &= ~3;
    reg_G2_BG2CNT &= ~3;
    reg_G2_BG3CNT &= ~3;
    reg_G2_BG0OFS = 0;
    reg_G2_BG1OFS = 0;
    reg_G2_BG2OFS = 0;
    reg_G2_BG3OFS = 0;
    G2x_SetBGyAffine_(&reg_G2_BG2PA, gIdentityAffineMatrix, 0, 0, 0, 0);
    G2x_SetBGyAffine_(&reg_G2_BG3PA, gIdentityAffineMatrix, 0, 0, 0, 0);
    reg_G2_WININ &= ~0x3f;
    reg_G2_WININ &= ~0x3f00;
    reg_G2_WINOUT &= ~0x3f;
    reg_G2_WINOUT &= ~0x3f00;
    reg_G2_WIN0H = 0;
    reg_G2_WIN0V = 0;
    reg_G2_WIN1H = 0;
    reg_G2_WIN1V = 0;
    ((vu8 *) &reg_G2_MOSAIC)[0] = 0;
    ((vu8 *) &reg_G2_MOSAIC)[1] = 0;
    GXx_SetMasterBrightness_(&reg_GX_MASTER_BRIGHT, 0);
    GXS_SetGraphicsMode(0);
    reg_GXS_DB_DISPCNT &= ~0x1f00;
    reg_GXS_DB_DISPCNT &= ~0xe000;
    reg_GXS_DB_DISPCNT &= 0xffcfffef;
    reg_GXS_DB_DISPCNT &= ~0x60;
    reg_GXS_DB_DISPCNT &= ~0x800000;
    reg_G2S_DB_BG0CNT &= 0x43;
    reg_G2S_DB_BG1CNT &= 0x43;
    reg_G2S_DB_BG2CNT &= 0x43;
    reg_G2S_DB_BG3CNT &= 0x43;
    reg_G2S_DB_BG0CNT &= ~0x40;
    reg_G2S_DB_BG1CNT &= ~0x40;
    reg_G2S_DB_BG2CNT &= ~0x40;
    reg_G2S_DB_BG3CNT &= ~0x40;
    reg_G2S_DB_BG0CNT &= ~3;
    reg_G2S_DB_BG1CNT &= ~3;
    reg_G2S_DB_BG2CNT &= ~3;
    reg_G2S_DB_BG3CNT &= ~3;
    reg_G2S_DB_BG0OFS = 0;
    reg_G2S_DB_BG1OFS = 0;
    reg_G2S_DB_BG2OFS = 0;
    reg_G2S_DB_BG3OFS = 0;
    G2x_SetBGyAffine_(&reg_G2S_DB_BG2PA, gIdentityAffineMatrix, 0, 0, 0, 0);
    G2x_SetBGyAffine_(&reg_G2S_DB_BG3PA, gIdentityAffineMatrix, 0, 0, 0, 0);
    reg_G2S_DB_WININ &= ~0x3f;
    reg_G2S_DB_WININ &= ~0x3f00;
    reg_G2S_DB_WINOUT &= ~0x3f;
    reg_G2S_DB_WINOUT &= ~0x3f00;
    reg_G2S_DB_WIN0H = 0;
    reg_G2S_DB_WIN0V = 0;
    reg_G2S_DB_WIN1H = 0;
    reg_G2S_DB_WIN1V = 0;
    ((vu8 *) &reg_G2S_DB_MOSAIC)[0] = 0;
    ((vu8 *) &reg_G2S_DB_MOSAIC)[1] = 0;
    GXx_SetMasterBrightness_(&reg_GXS_DB_MASTER_BRIGHT, 0);
}
