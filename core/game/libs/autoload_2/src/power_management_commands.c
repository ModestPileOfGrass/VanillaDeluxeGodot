#include "power_management_commands.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/power_manager_state.h"
#include "wireless_system_commands.h"
#include "thread_sync_and_console_info_8.h"
#include "fifo_callback_and_command_translation.h"
#include "thread_scheduler_2.h"
#include "arm_fifo_messaging.h"
#include "registers.h"
#include "interrupt_control.h"
#include "interrupt_control_3.h"
#include "cartridge_slot_access.h"
#include "sound_archive_stream.h"

s32 PMi_Lock(void) {
    u32 a = OS_DisableInterrupts();

    if (PMi_Work.mUnk_00 != 0) {
        OS_RestoreInterrupts(a);
        return 0;
    }
    PMi_Work.mUnk_00 = 1;
    OS_RestoreInterrupts(a);
    return 1;
}

void PMi_WaitBusy(void) {
    volatile s32 *p = &PMi_Work.mUnk_00;

    while (*p != 0) {
    }
}

void PMi_DummyCallback(u32 result, void *arg) {
    *(u32 *) arg = result;
}

void PMi_CallCallbackAndUnlock(u32 result) {
    PMCallback cb;
    void *arg;
    s32 f;
    f = (&PMi_Work)->mUnk_00;
    cb = (&PMi_Work)->mUnk_04;
    arg = (&PMi_Work)->mUnk_08;
    if (f != 0) {
        (&PMi_Work)->mUnk_00 = 0;
    }
    if (cb == 0) {
        return;
    }
    (&PMi_Work)->mUnk_04 = 0;
    cb(result, arg);
}

void PM_Init(void) {
    s32 a;
    s32 b;
    s32 c;

    if (PMi_IsInit != 0) {
        return;
    }
    PMi_IsInit = 1;
    PMi_Work.mUnk_00 = 0;
    PMi_Work.mUnk_04 = 0;
    PXI_Init();
    a = 8;
    b = 1;
    while (PXI_IsCallbackReady(a, b) == 0) {
    }
    PXI_SetFifoRecvCallback(8, (void (*)(u32 a, u32 b))PMi_CommonCallback);
    for (c = 0; c < 5; c++) {
        PMi_RegisterBuffer[c].mUnk_00 = 0;
    }
    OS_InitMutex((OSMutex *)PMi_Mutex);
    PMi_LCDCount = SYSTEM_WORK_PTR->mVblankCount;
}

void PMi_CommonCallback(u32 tag, u32 data, s32 err) {
    u16 d;
    u16 e;
    u32 f;
    u16 *g;
    s32 h;
    if (err != 0) {
        PMi_CallCallbackAndUnlock(2);
        return;
    }
    d = (data & 0x7f00) >> 8;
    e = data & 0xff;
    if (d >= 0x70 && d <= 0x74) {
        f = d - 0x70;
        h = (u8) e;
        e = h;
        g = PMi_RegisterBuffer[f].mUnk_04;
        if (g != 0) {
            *g = e;
        }
        PMi_RegisterBuffer[f].mUnk_00 = 1;
        e = 0;
    } else if (d == 0x60) {
        PMi_SyncFlag = 1;
    } else if (d == 0x62) {
        PMi_SleepEndFlag = 1;
    } else if (d == 0x67) {
        if (PMi_Work.mUnk_0c != 0) {
            *PMi_Work.mUnk_0c = e;
        }
        e = 0;
    }
    PMi_CallCallbackAndUnlock(e);
}

s32 PMi_SendSleepStart(u32 trigger, u16 keyIntrData) {
    if (PMi_Lock() == 0) {
        return 1;
    }
    PMi_SyncFlag = 0;
    PMi_SendPxiData(0x03006000);
    do {
    } while (PMi_SyncFlag == 0);
    PMi_SyncFlag = 0;
    PMi_SleepEndFlag = 0;
    PMi_SetLCDPower(0, 2, 0, 0);
    PMi_SendPxiData((trigger & 0xff) | 0x02006100);
    PMi_SendPxiData((keyIntrData & 0xffff) | 0x01010000);
    return 0;
}

u32 PM_SendUtilityCommandAsync(u32 number, PMCallback callback, void *arg) {
    if (PMi_Lock() == 0) {
        return 1;
    }
    PMi_Work.mUnk_04 = callback;
    PMi_Work.mUnk_08 = arg;
    PMi_SendPxiData(((number >> 16) & 0xff) | 0x02006300);
    PMi_SendPxiData((number & 0xffff) | 0x01010000);
    return 0;
}

u32 PMi_ReadRegisterAsync(u32 registerAddr, u16 *buffer, PMCallback callback, void *arg) {
    if (PMi_Lock() == 0) {
        return 1;
    }
    PMi_RegisterBuffer[registerAddr].mUnk_00 = 0;
    PMi_Work.mUnk_04 = callback;
    PMi_Work.mUnk_08 = arg;
    PMi_RegisterBuffer[registerAddr].mUnk_04 = buffer;
    PMi_SendPxiData((registerAddr & 0xff) | 0x03006500);
    return 0;
}

// PMi_ReadRegisterAsync, then waits; returns the result.
u32 PMi_ReadRegister(u16 registerAddr, u16 *buffer) {
    u32 replyCode;
    u32 sendStatus;

    sendStatus = PMi_ReadRegisterAsync(registerAddr, buffer, PMi_DummyCallback, &replyCode);
    if (sendStatus != 0) {
        return sendStatus;
    }
    PMi_WaitBusy();
    return replyCode;
}

u32 PMi_WriteRegisterAsync(u32 registerAddr, u32 data, PMCallback callback, void *arg) {
    if (PMi_Lock() == 0) {
        return 1;
    }
    PMi_Work.mUnk_04 = callback;
    PMi_Work.mUnk_08 = arg;
    PMi_SendPxiData((registerAddr & 0xff) | 0x02006400);
    PMi_SendPxiData((data & 0xffff) | 0x01010000);
    return 0;
}

// PMi_WriteRegisterAsync, then waits; returns the result.
u32 PMi_WriteRegister(u16 registerAddr, u16 data) {
    u32 replyCode;
    u32 sendStatus;

    sendStatus = PMi_WriteRegisterAsync(registerAddr, data, PMi_DummyCallback, &replyCode);
    if (sendStatus != 0) {
        return sendStatus;
    }
    PMi_WaitBusy();
    return replyCode;
}

u32 PMi_SetLEDAsync(u32 status, PMCallback callback, void *arg) {
    u32 utilityCommand;

    switch (status) {
        case LED_STATUS_ARG_ON:
            utilityCommand = LED_COMMAND_ON;
            break;
        case LED_STATUS_ARG_THIRD:
            utilityCommand = LED_COMMAND_FOR_THIRD_STATUS;
            break;
        case LED_STATUS_ARG_SECOND:
            utilityCommand = LED_COMMAND_FOR_SECOND_STATUS;
            break;
        default:
            utilityCommand = 0;
            break;
    }
    if (utilityCommand == 0) {
        return 0xffff;
    }
    return PM_SendUtilityCommandAsync(utilityCommand, callback, arg);
}

u32 PMi_SetLED(u32 status) {
    u32 replyCode;
    u32 sendStatus;

    sendStatus = PMi_SetLEDAsync(status, PMi_DummyCallback, &replyCode);
    if (sendStatus != 0) {
        return sendStatus;
    }
    PMi_WaitBusy();
    return replyCode;
}

u32 PM_SetBackLightAsync(u32 target, u32 sw, PMCallback callback, void *arg) {
    u32 utilityCommand;

    utilityCommand = 0;
    if (target == 0) {
        if (sw == POWER_SWITCH_ARG_ON) {
            utilityCommand = 6;
        }
        if (sw == POWER_SWITCH_ARG_OFF) {
            utilityCommand = 7;
        }
    } else if (target == 1) {
        if (sw == POWER_SWITCH_ARG_ON) {
            utilityCommand = 4;
        }
        if (sw == POWER_SWITCH_ARG_OFF) {
            utilityCommand = 5;
        }
    } else if (target == 2) {
        if (sw == POWER_SWITCH_ARG_ON) {
            utilityCommand = 8;
        }
        if (sw == POWER_SWITCH_ARG_OFF) {
            utilityCommand = 9;
        }
    }
    if (utilityCommand == 0) {
        return 0xffff;
    }
    return PM_SendUtilityCommandAsync(utilityCommand, callback, arg);
}

u32 PM_SetBackLight(u32 target, u32 sw) {
    u32 replyCode;
    u32 sendStatus;

    sendStatus = PM_SetBackLightAsync(target, sw, PMi_DummyCallback, &replyCode);
    if (sendStatus != 0) {
        return sendStatus;
    }
    PMi_WaitBusy();
    return replyCode;
}

u32 PM_ForceToPowerOffAsync(PMCallback callback, void *arg) {
    return PM_SendUtilityCommandAsync(0xe, callback, arg);
}

// Sends the power-off utility command (14) and waits for the reply.
u32 PM_ForceToPowerOff(void) {
    u32 replyCode;
    u32 sendStatus;

    sendStatus = PM_ForceToPowerOffAsync(PMi_DummyCallback, &replyCode);
    if (sendStatus != 0) {
        return sendStatus;
    }
    PMi_WaitBusy();
    return replyCode;
}

// Writes register 2 and waits for the reply; start-up code passes 1 after initialising the microphone.
u32 PM_SetAmp(u32 status) {
    return PMi_WriteRegister(2, status);
}

// Writes register 3 and waits for the reply; the microphone set-up passes 3.
u32 PM_SetAmpGain(u32 gain) {
    return PMi_WriteRegister(3, gain);
}

// Reads register 0 and stores bit 0x8 through top and bit 0x4 through bottom as 0 or 1. Returns the read result.
u32 PM_GetBackLight(u32 *top, u32 *bottom) {
    u16 registerValue;
    u32 result;

    result = PMi_ReadRegister(0, &registerValue);
    if (result != 0) {
        return result;
    }
    if (top != 0) {
        *top = (registerValue & 8) != 0 ? 1 : 0;
    }
    if (bottom != 0) {
        *bottom = (registerValue & 4) != 0 ? 1 : 0;
    }
    return result;
}

// Sends one word on tag 8, retrying until the FIFO accepts it.
void PMi_SendPxiData(u32 data) {
    while (PXI_SendWordByFifo(8, data, 0) != 0) {
    }
}

static inline u32 func_0206ccf0_inline(void) {
    return SYSTEM_WORK_PTR->mVblankCount;
}

void PM_GoSleepMode(u32 trigger, u32 logic, u32 keyPattern) {
    u32 irq;
    u32 mask;
    u32 lcd;
    u32 top;
    u32 bottom;
    u32 h = 0;
    u32 d;
    u32 e;
    volatile u32 f;
    u32 g;
    u16 ime;

    PMi_ExecuteList(PMi_PreSleepCallbackList);
    ime = reg_OS_IME;
    reg_OS_IME = h;
    irq = OS_DisableInterrupts();
    mask = OS_DisableIrqMask(0x3fffff);
    OS_SetIrqMask(0x40000);
    OS_RestoreInterrupts(irq);
    reg_OS_IME;
    reg_OS_IME = 1;
    if (trigger & 8) {
        if (SYSTEM_WORK_PTR->mWmBootBuf.mBootType == 2) {
            trigger &= ~8;
        }
    }
    if (trigger & 0x10) {
        if (CTRDG_IsExisting() == 0) {
            trigger &= ~0x10;
        }
    }
    d = reg_GX_DISPCNT;
    e = reg_GXS_DB_DISPCNT;
    lcd = PM_GetLCDPower();
    PM_GetBackLight(&top, &bottom);
    PM_SetBackLight(2, 0);
    f = SYSTEM_WORK_PTR->mVblankCount;
    while (f == func_0206ccf0_inline()) {
    }
    f = SYSTEM_WORK_PTR->mVblankCount;
    reg_GX_DISPCNT &= ~0x30000;
    reg_GXS_DB_DISPCNT &= ~0x10000;
    while (f == func_0206ccf0_inline()) {
    }
    f = SYSTEM_WORK_PTR->mVblankCount;
    while (f == func_0206ccf0_inline()) {
    }
    g = (u16) (trigger | (top << 5) | (bottom << 6));
    logic = logic | keyPattern;
    while (PMi_SendSleepStart(g, logic) != 0) {
    }
    OS_Halt();
    OS_SpinWait(0x332340);
    if (trigger & 8) {
        if (reg_OS_IF & 0x100000) {
            h = 1;
        }
    }
    if (h == 0) {
        if (lcd == 1) {
            PMi_SetLCDPower(1, 1, 1, 0);
        } else {
            PMi_SetLED(1);
        }
        reg_GX_DISPCNT = d;
        reg_GXS_DB_DISPCNT = e;
    }
    OS_DisableInterrupts();
    OS_SetIrqMask(mask);
    OS_RestoreInterrupts(irq);
    reg_OS_IME;
    reg_OS_IME = ime;
    if (h != 0) {
        PM_ForceToPowerOff();
    }
    PMi_ExecuteList(PMi_PostSleepCallbackList);
}

u32 PMi_SetLCDPower(u32 sw, u32 led, u32 skip, u32 isSync) {
    switch (sw) {
        case 1:
            if (skip == 0) {
                if (((OSSystemWork *) HW_PTR(0x027ffc00))->mVblankCount - PMi_LCDCount <= 7) {
                    return 0;
                }
            }
            if (led != 0) {
                if (isSync != 0) {
                    PMi_SetLED(led);
                } else {
                    PMi_SetLEDAsync(led, 0, 0);
                }
            }
            reg_GX_POWCNT |= 1;
            break;
        case 0:
            reg_GX_POWCNT &= ~1;
            PMi_LCDCount = ((OSSystemWork *) HW_PTR(0x027ffc00))->mVblankCount;
            if (led != 0) {
                if (isSync != 0) {
                    PMi_SetLED(led);
                } else {
                    PMi_SetLEDAsync(led, 0, 0);
                }
            }
            break;
    }
    return 1;
}

BOOL PM_SetLCDPower(u32 sw) {
    if (sw != POWER_SWITCH_ARG_ON) {
        sw = POWER_SWITCH_ARG_OFF;
    }
    return PMi_SetLCDPower(sw, 0, 0, 1);
}

// Returns bit 0 of reg_GX_POWCNT: 1 while the screens are powered.
int PM_GetLCDPower(void) {
    return (reg_GX_POWCNT & 1) != 0 ? 1 : 0;
}

// Puts info first in *listp.
void PMi_PrependList(PMSleepCallbackInfo **listp, PMSleepCallbackInfo *info) {
    if (listp != 0) {
        info->mNext = *listp;
        *listp = info;
    }
}

// Puts info last in *listp.
void PMi_AppendList(PMSleepCallbackInfo **listp, PMSleepCallbackInfo *info) {
    PMSleepCallbackInfo *last;
    PMSleepCallbackInfo *next;

    if (listp == 0) {
        return;
    }
    last = *listp;
    if (last == 0) {
        info->mNext = 0;
        *listp = info;
        return;
    }
    next = last->mNext;
    while (next != 0) {
        last = next;
        next = next->mNext;
    }
    info->mNext = next;
    last->mNext = info;
}

// Unlinks info from *listp.
void PMi_DeleteList(PMSleepCallbackInfo **listp, PMSleepCallbackInfo *info) {
    PMSleepCallbackInfo *current;
    PMSleepCallbackInfo *previous;

    if (listp == 0) {
        return;
    }
    current = *listp;
    previous = current;
    if (current == 0) {
        return;
    }
    do {
        if (current == info) {
            if (current == previous) {
                *listp = current->mNext;
            } else {
                previous->mNext = current->mNext;
            }
            return;
        }
        previous = current;
        current = current->mNext;
    } while (current != 0);
}

// Calls PMSleepCallbackInfo.mCallback with mArg for each entry of the list.
void PMi_ExecuteList(PMSleepCallbackInfo *list) {
    if (list == 0) {
        return;
    }
    do {
        list->mCallback(list->mArg);
        list = list->mNext;
    } while (list != 0);
}
