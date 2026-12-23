#include "wireless_init_and_command_send.h"
#include "thread_sync_and_console_info_6.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "fifo_callback_and_command_translation.h"
#include "dma_copy_fill_wait_6.h"
#include "clock_chip_access_2.h"
#include "wireless_system_commands.h"
#include "wireless_link_control.h"
#include "cache_range_operations.h"

#include "autoload_3/cartridge_pulled_out_state.h"
#include "autoload_3/wireless_manager_state.h"
#include "types.h"
#include "autoload_3/wireless_message_buffers.h"
#include "arm_fifo_messaging.h"

u32 tgid_bak = 0x10000;

u16 WM_GetNextTgid(void) {
    u32 b[3];
    u32 c;

    if (tgid_bak == 0x10000) {
        RTC_Init();
        if (RTC_GetTime(b) == 0) {
            tgid_bak = (u16) (b[2] + (b[1] << 8));
        }
    }
    c = (u16) (tgid_bak + 1);
    tgid_bak = c;
    return c;
}

// Sets up the system buffer for the DMA channel dmaNo and clears WMArm9Buf.mScanOnlyFlag.
s32 WM_Init(void *wmSysBuf, u16 dmaNo) {
    s32 result;

    result = WmInitCore(wmSysBuf, dmaNo, 0xf00);
    if (result == 0) {
        wm9buf->mScanOnlyFlag = 0;
    }
    return result;
}

s32 WmInitCore(void *wmSysBuf, u16 dmaNo, u32 bufSize) {
    s32 i;
    Unk0206fae4 *p;
    s32 d;
    if (wmInitialized != 0) {
        return 3;
    }
    wmInitialized = 1;
    if (wmSysBuf == 0) {
        wmInitialized = 0;
        return 6;
    }
    if (dmaNo > 3) {
        wmInitialized = 0;
        return 6;
    }
    if (((u32) wmSysBuf & 0x1f) != 0) {
        wmInitialized = 0;
        return 6;
    }
    PXI_Init();
    if (PXI_IsCallbackReady(10, 1) == 0) {
        wmInitialized = 0;
        return 4;
    }
    DC_InvalidateRange(wmSysBuf, bufSize);
    MI_DmaFill32(dmaNo, wmSysBuf, 0, bufSize);
    wm9buf = wmSysBuf;
    wm9buf->mWM7 = wmSysBuf + 0x200;
    wm9buf->mStatusArea = (wm9buf->mWM7 + 0x300);
    wm9buf->mRequestArea = (u8 *) wm9buf->mStatusArea + 0x800;
    wm9buf->mMessageArea = wm9buf->mRequestArea + 0x100;
    WmClearFifoRecvFlag();
    wm9buf->mDmaNo = dmaNo;
    wm9buf->mUnk_14c = 0;
    wm9buf->mUnk_150 = 0;
    for (d = 0; d < 16; d++) {
        WM_SetPortCallback(d, 0, 0);
    }

    OS_InitMessageQueue(&bufMsgQ, bufMsg, 10);
    for (p = fifoBuf, i = 0; i < 10; i++, p++) {
        p->mUnk_00 = 0x8000;
        DC_StoreRange(p, 2);
        OS_SendMessage(&bufMsgQ, p, 1);
    }

    PXI_SetFifoRecvCallback(10, (void (*)(u32 wmSysBuf, u32 dmaNo)) WmReceiveFifo);
    return 0;
}

s32 WM_Finish(void) {
    s32 r;

    if (WMi_CheckInitialized() != 0) {
        return 3;
    }
    r = WMi_CheckStateEx(1, 0);
    if (r != 0) {
        return r;
    }
    WmClearFifoRecvFlag();
    PXI_SetFifoRecvCallback(10, (void (*)(u32 a, u32 b))NULL);
    wm9buf = NULL;
    wmInitialized = 0;
    return 0;
}

void WMi_SetCallbackTable(u32 id, void (*callback)(void *)) {
    wm9buf->mCommandCallbacks[id] = callback;
}

Unk0206fae4 *WmGetCommandBuffer4Arm7(void) {
    Unk0206fae4 *m;

    if (OS_ReceiveMessage(&bufMsgQ, (OSMessage *) &m, 0) == 0) {
        return NULL;
    }
    DC_InvalidateRange(m, 2);
    if (m->mUnk_00 & 0x8000) {
        return m;
    }
    OS_JamMessage(&bufMsgQ, m, 1);
    return NULL;
}

s32 WMi_SendCommand(u32 id, u16 paramNum, ...) {
    u32 *args;
    s32 i;
    Unk0206fae4 *m;
    s32 r;

    m = WmGetCommandBuffer4Arm7();
    if (m == NULL) {
        return 8;
    }
    m->mUnk_00 = id;
    args = (u32 *) (((u32) &paramNum & ~3) + 4);
    for (i = 0; i < paramNum; i++) {
        args++;
        m->mUnk_04[i] = args[-1];
    }
    DC_StoreRange(m, 0x100);
    r = PXI_SendWordByFifo(10, (u32) m, 0);
    OS_SendMessage(&bufMsgQ, m, 1);
    if (r < 0) {
        return 8;
    }
    return 2;
}

s32 WMi_SendCommandDirect(void *data, u32 length) {
    void *m;
    s32 r;

    m = WmGetCommandBuffer4Arm7();
    if (m == NULL) {
        return 8;
    }
    MI_CpuCopy8(data, m, length);
    DC_StoreRange(m, length);
    r = PXI_SendWordByFifo(10, (u32) m, 0);
    OS_SendMessage(&bufMsgQ, m, 1);
    if (r < 0) {
        return 8;
    }
    return 2;
}

WMArm9Buf *WMi_GetSystemWork(void) {
    return wm9buf;
}

s32 WMi_CheckInitialized(void) {
    if (wmInitialized != 0) {
        return 0;
    }
    return 3;
}

// Returns 3 when the library is not set up or the state is 0 or 1, otherwise 0.
s32 WMi_CheckIdle(void) {
    s32 result;

    result = WMi_CheckInitialized();
    if (result != 0) {
        return result;
    }
    DC_InvalidateRange(wm9buf->mStatusArea, 2);
    if (wm9buf->mStatusArea->mState <= 1) {
        return 3;
    }
    return 0;
}

u32 gUnusedWordBeforeFifoBuf;
Unk0206fae4 fifoBuf[10];
