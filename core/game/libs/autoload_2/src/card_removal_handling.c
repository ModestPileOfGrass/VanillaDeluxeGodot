#include "card_removal_handling.h"
#include "fifo_callback_and_command_translation.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/cartridge_pulled_out_state.h"
#include "arm_fifo_messaging.h"
#include "main/halt_with_registers.h"
#include "card_request_and_task_thread.h"
#include "registers.h"
#include "power_management_commands.h"

u16 WM_GetAID(void) {
    u16 a;
    u32 b = OS_DisableInterrupts();

    if (wm9buf != 0) {
        a = wm9buf->mUnk_150;
    } else {
        a = 0;
    }
    OS_RestoreInterrupts(b);
    return a;
}

u16 WM_GetConnectedAIDs(void) {
    u32 a;
    u32 b = OS_DisableInterrupts();

    if (wm9buf != 0) {
        a = wm9buf->mUnk_14c;
    } else {
        a = 0;
    }
    OS_RestoreInterrupts(b);
    return a;
}

u16 GetMpAidBitmap(void) {
    WMStatus *a;
    u16 b;
    u32 c = OS_DisableInterrupts();

    if (wm9buf == 0) {
        b = 0;
    } else {
        a = wm9buf->mStatusArea;
        DC_InvalidateRange(&a->mMpReadyBitmap, 2);
        b = a->mMpReadyBitmap;
    }
    OS_RestoreInterrupts(c);
    return b;
}

void CARD_InitPulledOutCallback(void) {
    PXI_Init();
    PXI_SetFifoRecvCallback(14, (void (*)(u32 a, u32 b)) CARDi_PulledOutCallback);
    CARD_UserCallback = 0;
}

void CARDi_PulledOutCallback(u32 a, u32 b, s32 c) {
    s32 d;

    if ((b & 0x3f) == 17) {
        d = 1;
        CARDi_IsPulledOutFlag = d;
        if (CARD_UserCallback != 0) {
            d = CARD_UserCallback(d);
        }
        if (d != 0) {
            CARD_TerminateForPulledOut();
        }
    } else {
        HaltWithRegisters();
    }
}

void CARD_SetPulledOutCallback(s32 (*a)(s32 a)) {
    CARD_UserCallback = a;
}

s32 CARD_IsPulledOut(void) {
    return CARDi_IsPulledOutFlag;
}

s32 (*CARD_UserCallback)(s32 a);
s32 CARDi_IsPulledOutFlag;

void CARD_TerminateForPulledOut(void) {
    if (((s32) (*HW_BUTTON_XY_BUF & PAD_DETECT_FOLD_MASK)) >> 15 != 0) {
        PM_ForceToPowerOff();
    }
    CARDi_SendtoPxi(1, 1);
    HaltWithRegisters();
}
