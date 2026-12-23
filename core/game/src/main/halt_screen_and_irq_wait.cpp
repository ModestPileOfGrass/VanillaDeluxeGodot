#include "main/halt_screen_and_irq_wait.h"
#include "registers.h"
#include "main/system_init_and_sleep.h"
#include "main/key_history_main_loop.h"
#include "autoload_3/sleep_and_startup_state.h"
#include "autoload_3/halt_screen_state.h"
#include "autoload_3/irq_wait_and_sub_bg_scroll_state.h"
#include "main/connection_callback_queue.h"
#include "itcm/irq_wake.h"
#include "main/remembered_game_state.h"
#include "main/display_and_geometry_init.h"
#include "background_pointer_getters.h"
#include "vram_load_2d_graphics.h"
#include "dma_copy_fill_wait.h"
#include "interrupt_control.h"
#include "power_management_commands.h"
#include "wireless_system_commands.h"
#include "heap_block_free_and_resize.h"
#include "wireless_enable_and_fake_parent.h"
#include "vram_bank_display_setup.h"
#include "vram_bank_display_setup_4.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "uncompress_to_halfwords.h"
#include "thread_scheduler.h"
#include "dma_copy_fill_wait_5.h"
#include "main/halt_screen_text_dump.h"

u8 gSleepIrqsPerFrame = 1;
void (*gSleepEndHook)(void) = (void (*)(void)) NopHook;
s32 (*gAfterIrqWaitHook)(void) = NopHook;
void (*gSleepStartHook)(void) = (void (*)(void)) NopHook;
s32 (*gSleepInHook)(void) = NopHook;
s32 (*gSleepOutHook)(void) = NopHook;
void (*gMainInitFunctions[2])(void) = {InitOsCardCallbackAndMainHeap, InitOsCardCallbackAndMainHeap};
void (*gMainFunctions[2])(void) = {InitTickThenSystemAndMainLoop, InitAndRunMainLoop};
u16 gHaltScreenBgPalette[48] = {0x0, 0x0, 0x7fff, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                0x0, 0x0, 0x3c0,  0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0,
                                0x0, 0x0, 0x1f,   0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0, 0x0};

void FillHaltScreenMaps(void) {
    u16 *mainMap;
    u16 *subMap;

    mainMap = gHaltScreenMainMap;
    subMap = gHaltScreenSubMap;
    FillWordsFast(0x007f007f, mainMap, 0x800);
    FillWordsFast(0x007f007f, subMap, 0x800);
}

void InitHaltScreen(void) {
    u8 *charBase;

    ResetDisplayRegisters();
    reg_GX_POWCNT |= 1;
    reg_G2_BLDCNT = 0;
    reg_G2S_DB_BLDCNT = 0;
    GX_SetBankForBG(0x40);
    GX_SetBankForSubBG(0x80);
    reg_GX_DISPCNT = ((reg_GX_DISPCNT) & ~0x1f00) | 0x200;
    reg_GXS_DB_DISPCNT = ((reg_GXS_DB_DISPCNT) & ~0x1f00) | 0x200;
    reg_G2_BG1CNT = ((reg_G2_BG1CNT) & 0x43) | 0x400;
    reg_G2S_DB_BG1CNT = ((reg_G2S_DB_BG1CNT) & 0x43) | 0x400;
    charBase = BG1_CHAR_U8();
    UncompressToHalfwords(gBg1CharDataCompressed, charBase + 0x400);
    charBase = SUB_BG1_CHAR_U8();
    UncompressToHalfwords(gBg1CharDataCompressed, charBase + 0x400);
    GX_LoadBGPltt(gHaltScreenBgPalette, 0x1a0, 0x60);
    GXS_LoadBGPltt(gHaltScreenBgPalette, 0x1a0, 0x60);
    BG_PLTT_VU16[0] = 0x7c00;
    BG_PLTT_VU16[12] = 0x7c00;
    SUB_BG_PLTT_VU16[0] = 0x7c00;
    SUB_BG_PLTT_VU16[12] = 0x7c00;
    gHaltScreenMainMap = BG1_SCR_U16();
    gHaltScreenSubMap = SUB_BG1_SCR_U16();
    FillHaltScreenMaps();
    GX_DispOn();
    reg_GXS_DB_DISPCNT |= 0x10000;
}

void BusyLoopUntilVBlankStart(void) {
    while ((s32) reg_GX_VCOUNT >= 192) {
    }
    while ((s32) reg_GX_VCOUNT < 192) {
    }
}

void UpdateHaltScreen(void) {
    u16 rawInputBits;
    u32 newInputBits;
    u32 isSelectHeld;
    u8 state;
    u32 inputBits;
    u32 prevInputBits;

    rawInputBits = ((reg_PAD_KEYINPUT | SYSTEM_WORK_PTR->mButtonXY) ^ 0x2fff) & 0x2fff;
    state = gHaltScreenState;
    inputBits = rawInputBits & 0x3ff;
    prevInputBits = gHaltScreenPrevInputBits;
    gHaltScreenPrevInputBits = inputBits;
    newInputBits = inputBits & (prevInputBits ^ inputBits);
    switch (state) {
        case 0:
            if (newInputBits & 0x2000) {
                state = HALT_SCREEN_STATE_START_SCREEN;
            }
            if (inputBits == 0x321) {
                state++;
            }
            break;
        case 1:
            if (inputBits == 0) {
                state++;
            }
            break;
        case HALT_SCREEN_STATE_UNTIL_SECOND_COMBO:
            if (inputBits & ~0x82) {
                state = 0;
            } else if (inputBits == 0x82) {
                state++;
            }
            break;
        case HALT_SCREEN_STATE_UNTIL_SECOND_RELEASE:
            if (inputBits == 0) {
                state++;
            }
            break;
        case HALT_SCREEN_STATE_UNTIL_THIRD_COMBO:
            if (inputBits & ~0xc) {
                state = 0;
            } else if (inputBits == 0xc) {
                state++;
            }
            break;
        case HALT_SCREEN_STATE_START_SCREEN:
            InitHaltScreen();
            PrintHaltScreenInfo();
            state++;
        case HALT_SCREEN_STATE_SHOW_INFO:
            PrintHaltScreenInfo();
            PrintStackDumpToSubMap();
            isSelectHeld = inputBits & 4;
            if (isSelectHeld && (newInputBits & 1) && isSelectHeld) {
                if (OS_GetProcMode() == 31) {
                    Heap *mainHeap = gMainHeap;
                    Heap *currentHeap = gCurrentHeap;
                    Heap *processHeap = gProcessHeap;
                    if (inputBits & 0x20) {
                        CallHeapSlotTenLocked(mainHeap);
                    } else if (inputBits & 0x10) {
                        CallHeapSlotTenLocked(processHeap);
                    } else if (inputBits & 0x40) {
                        CallHeapSlotTenLocked(currentHeap);
                    }
                }
            }
            break;
    }
    BusyLoopUntilVBlankStart();
    gHaltScreenState = state;
}

void RunHaltScreenLoop(u32 *unusedRegisterSnapshot) {
    u16 imeBefore;

    imeBefore = reg_OS_IME;
    reg_OS_IME = 0;
    while (1) {
        UpdateHaltScreen();
    }
}

void ResetIrqQueuesAndSetWakeHandler(void) {
    gIrqCountCallback = NULL;
    gNextIrqThreadQueue.mTail = NULL;
    gNextIrqThreadQueue.mHead = NULL;
    gIrqCountThreadQueue.mTail = NULL;
    gIrqCountThreadQueue.mHead = NULL;
    OS_SetIrqFunction(1, (void (*)(u32)) IrqWakeThreads);
    gUnreadSetWithIrqFunction = 1;
}

void SetIrqWakeThreadsHandler(void) {
    OS_DisableInterrupts_IrqAndFiq();
    OS_SetIrqFunction(1, (void (*)(u32)) IrqWakeThreads);
    EnableIrqAndFiq();
}

void SetIrqStopOrResetDmaHandler(void) {
    OS_DisableInterrupts_IrqAndFiq();
    OS_SetIrqFunction(1, (void (*)(u32)) IrqWakeThreadsAndStopOrResetDma);
    EnableIrqAndFiq();
}

void SetIrqWriteScrollHandler(void) {
    OS_DisableInterrupts_IrqAndFiq();
    OS_SetIrqFunction(1, (void (*)(u32)) IrqWakeThreadsAndWriteScroll);
    EnableIrqAndFiq();
}

void CountIrqWakeThreadsUpdateSceneHooks(void) {
    u32 *wordBase;

    gIrqCount++;
    if (gIrqCount >= gIrqsPerFrame && gSuspendedUntilIrqCount != 0) {
        OS_WakeupThread(&gIrqCountThreadQueue);
        gIrqCount = 0;
        WriteVBlankRegisters();
    }
    OS_WakeupThread(&gNextIrqThreadQueue);
    wordBase = (u32 *) gWordBase;
    wordBase[0xffe] |= 1;
    UpdateSceneHooksOnVBlank();
}

void ResetIrqQueuesAndSetCountHandler(void) {
    gIrqCountCallback = NULL;
    gNextIrqThreadQueue.mTail = NULL;
    gNextIrqThreadQueue.mHead = NULL;
    gIrqCountThreadQueue.mTail = NULL;
    gIrqCountThreadQueue.mHead = NULL;
    OS_SetIrqFunction(1, (void (*)(u32)) CountIrqWakeThreadsUpdateSceneHooks);
    gUnreadSetWithIrqFunction = 1;
}

void SetIrqCount(s32 irqCount) {
    gIrqCount = irqCount;
}

void SuspendUntilNextIrq(void) {
    OS_SleepThread(&gNextIrqThreadQueue);
}

void SuspendUntilIrqCountReached(void) {
    OS_SleepThread(&gIrqCountThreadQueue);
}

void SuspendUntilIrqCountThenCallback(void) {
    void (*countCallback)(void);

    gSuspendedUntilIrqCount = 1;
    OS_EnableIrqMask(1);
    SuspendUntilIrqCountReached();
    gSuspendedUntilIrqCount = 0;
    countCallback = gIrqCountCallback;
    if (countCallback != NULL) {
        countCallback();
    }
}

void SetIrqCountCallback(void (*countCallback)(void)) {
    gIrqCountCallback = countCallback;
}

void ClearIrqCountCallbackPointer(void) {
    gIrqCountCallback = NULL;
}

// For each BG with its request flag set: stores the scroll pair in the sub-screen BG offset register, clears the flag.
void WriteRequestedSubBgScrolls(SubBgScrollRequests *requests) {
    if (requests->mRequested[0] != 0) {
        reg_G2S_DB_BG0OFS = (requests->mScrollX[0] & 0x1ff) | ((requests->mScrollY[0] << 16) & 0x01ff0000);
        requests->mRequested[0] = 0;
    }
    if (requests->mRequested[1] != 0) {
        reg_G2S_DB_BG1OFS = (requests->mScrollX[1] & 0x1ff) | ((requests->mScrollY[1] << 16) & 0x01ff0000);
        requests->mRequested[1] = 0;
    }
    if (requests->mRequested[2] != 0) {
        reg_G2S_DB_BG2OFS = (requests->mScrollX[2] & 0x1ff) | ((requests->mScrollY[2] << 16) & 0x01ff0000);
        requests->mRequested[2] = 0;
    }
    if (requests->mRequested[3] != 0) {
        reg_G2S_DB_BG3OFS = (requests->mScrollX[3] & 0x1ff) | ((requests->mScrollY[3] << 16) & 0x01ff0000);
        requests->mRequested[3] = 0;
    }
}

void WriteGlobalRequestedSubBgScrolls(void) {
    WriteRequestedSubBgScrolls(&gSubBgScrollRequests);
}

void StartSubBgScrollWrites(void) {
    MI_CpuFill8(gSubBgScrollRequests.mScrollX, 0, 16);
    MI_CpuFill8(gSubBgScrollRequests.mScrollY, 0, 16);
    MI_CpuFill8(gSubBgScrollRequests.mRequested, 0, 4);
    SetIrqCountCallback(WriteGlobalRequestedSubBgScrolls);
}

void StopSubBgScrollWrites(void) {
    if (gIrqCountCallback != WriteGlobalRequestedSubBgScrolls) {
        return;
    }
    ClearIrqCountCallbackPointer();
}

void RequestSubBgScroll(s32 bgIndex, u32 horizontal, u32 vertical) {
    gSubBgScrollRequests.mScrollX[bgIndex] = horizontal;
    gSubBgScrollRequests.mScrollY[bgIndex] = vertical;
    gSubBgScrollRequests.mRequested[bgIndex] = 1;
}

void RunMainInitFunction(void) {
    gMainInitFunctions[gMainFunctionIndex]();
}

void RunMainFunction(void) {
    gMainFunctions[gMainFunctionIndex]();
}

void SetMainFunctionIndex(u32 functionIndex) {
    gMainFunctionIndex = functionIndex;
}

BOOL GetMainFunctionIndex(void) {
    return gMainFunctionIndex;
}

void SetStartupScreenValue(u32 startupScreenValue) {
    gStartupScreenValue = startupScreenValue;
}

BOOL GetStartupScreenValue(void) {
    return gStartupScreenValue;
}

void SetStartupUnreadValue(u32 startupUnreadValue) {
    gStartupUnreadValue = startupUnreadValue;
}

s32 NopHook(void) {
    return 0;
}

void NopAfterSystemInit(void) {}

void SaveBacklight(void) {
    if (gBacklightSaved != 0) {
        return;
    }
    PM_GetBackLight(&gSavedTopBacklight, &gSavedBottomBacklight);
    PM_SetBackLight(2, 0);
    gBacklightSaved = 1;
}

void RestoreBacklightOrHalt(void) {
    s32 i;

    if (gBacklightSaved == 0) {
        return;
    }
    if (PM_SetBackLight(0, gSavedTopBacklight) == 0) {
        if (PM_SetBackLight(1, gSavedBottomBacklight) == 0) {
            gBacklightSaved = 0;
            return;
        }
    }
    for (i = 0; i < 10; i++) {
        SuspendUntilNextIrq();
        if (PM_SetBackLight(0, gSavedTopBacklight) == 0) {
            if (PM_SetBackLight(1, gSavedBottomBacklight) == 0) {
                gBacklightSaved = 0;
                return;
            }
        }
    }
    HaltWithRegisters();
}

void StopDmaByStartTiming(void) {
    u32 i;
    vu32 *controlPtr;
    u32 control;
    u32 startTimingBits;

    controlPtr = &reg_MI_DMA0CNT;
    for (i = 0; i < 3; i++, controlPtr += 3) {
        control = *controlPtr;
        if (control & 0x80000000) {
            startTimingBits = control & 0x38000000;
            if (startTimingBits == 0x08000000 || startTimingBits == 0x10000000) {
                MI_StopDma(i);
            }
        }
    }
}

void UpdateSleep(void) {
    u8 connectionState;
    u8 sleepState;
    s32 delayTimer;
    BOOL isConnectionOrWirelessActive;
    u8 flags;
    BOOL hasHighFlags;
    BOOL isLcdCutMode;
    u16 buttonXyBits;
    u8 amountPerCall;
    BOOL isConnectionStateNotZeroOrNine;
    BOOL hasButtonXyTopBit;
    connectionState = gConnectionState;
    sleepState = gSleepState;
    delayTimer = gSleepDelayTimer;
    isConnectionOrWirelessActive = TRUE;
    isConnectionStateNotZeroOrNine = FALSE;
    if (connectionState != 0) {
        isConnectionStateNotZeroOrNine = connectionState != CONNECTION_STATE_SHUT_DOWN;
    }
    if (!isConnectionStateNotZeroOrNine) {
        if (IsWirelessEnabled() == 0) {
            isConnectionOrWirelessActive = FALSE;
        }
    }
    if (isConnectionOrWirelessActive) {
        gSleepFlags |= 2;
    } else {
        gSleepFlags &= ~2;
    }
    flags = gSleepFlags;
    hasHighFlags = (flags & ~0x1f) != 0;
    isLcdCutMode = (flags & 0x1f) != 0;
    buttonXyBits = ((OSSystemWork *) 0x027ffc00)->mButtonXY;
    amountPerCall = gSleepIrqsPerFrame;
    hasButtonXyTopBit = (buttonXyBits & 0x8000) >> 15;
    if (sleepState == 0 && hasButtonXyTopBit != 0 && !hasHighFlags) {
        gSleepStartHook();
        SaveBacklight();
        sleepState = 1;
    }
    if (sleepState == 1) {
        delayTimer = gSleepInHook();
        sleepState = 2;
    }
    if (sleepState == 2) {
        if (!hasButtonXyTopBit) {
            RestoreBacklightOrHalt();
            sleepState = 5;
            delayTimer = 1;
        } else if (delayTimer <= 0) {
            if (isLcdCutMode) {
                PM_SetLCDPower(0);
            }
            sleepState = 3;
        } else {
            delayTimer -= amountPerCall;
        }
    }
    if (sleepState == 3) {
        gIsRecentlySlept = 1;
        gFramesSinceSleep = 0;
        if (!isLcdCutMode) {
            StopDmaByStartTiming();
            PM_GoSleepMode(12, 0, 0);
            sleepState = 4;
        } else if (!hasButtonXyTopBit) {
            sleepState = 4;
        }
    }
    if (sleepState == 4) {
        if (PM_GetLCDPower() == 1 || PM_SetLCDPower(1) == 1) {
            RestoreBacklightOrHalt();
            sleepState = 5;
            delayTimer = 1;
        }
    }
    if (sleepState == 5) {
        if (delayTimer <= 0) {
            if (!hasHighFlags) {
                delayTimer = gSleepOutHook();
                sleepState = 6;
            }
        } else {
            delayTimer -= amountPerCall;
        }
    }
    if (sleepState == 6) {
        if (delayTimer > 0) {
            delayTimer -= amountPerCall;
        } else {
            gSleepEndHook();
            sleepState = 0;
        }
    }
    if (gIsRecentlySlept != 0 && !hasButtonXyTopBit) {
        gFramesSinceSleep += amountPerCall;
        if (gFramesSinceSleep >= 30) {
            gIsRecentlySlept = 0;
            gFramesSinceSleep = 0;
        }
    }
    gSleepState = sleepState;
    gSleepDelayTimer = delayTimer;
}
