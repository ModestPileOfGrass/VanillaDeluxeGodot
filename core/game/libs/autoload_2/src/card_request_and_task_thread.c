#include "card_request_and_task_thread.h"
#include "wireless_system_commands.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "thread_scheduler_2.h"
#include "cache_range_operations.h"
#include "dma_copy_fill_wait_5.h"

#include "autoload_3/cartridge_common_state.h"
#include "card_enable_and_lock.h"
#include "card_backup_identify_and_requests.h"
#include "arm_fifo_messaging.h"
#include "card_removal_handling.h"
#include "cache_all_ops_and_dma_start.h"

#include "main/cpu_set_and_wait_loop.h"

void CARDi_CheckPulledOutCore(u32 id) {
    volatile u32 b;
    u32 c;
    u32 *d;

    if (SYSTEM_WORK_PTR->mUnk_010 == 0) {
        d = (u32 *) HW_PTR(0x027ff800);
    } else {
        d = (u32 *) SYSTEM_WORK_PTR;
    }
    b = *d;
    if (id == b) {
        return;
    }
    c = OS_DisableInterrupts();
    CARDi_PulledOutCallback(14, 17, 0);
    OS_RestoreInterrupts(c);
}

void CARDi_SendtoPxi(u32 data, u32 wait) {
    if (PXI_SendWordByFifo(14, data, 0) == 0) {
        return;
    }
    do {
        SVC_WaitByLoop(wait);
    } while (PXI_SendWordByFifo(14, data, 0) != 0);
}

void CARDi_OnFifoRecv(u32 tag, u32 data, s32 err) {
    CARDiCommon *d;
    OSThread *e;
    CARDiCommon *f;
    if (tag != 11) {
        return;
    }
    if (err == 0) {
        return;
    }
    f = (CARDiCommon *) (&gAccessState);
    d = &gAccessState;
    f->mFlag &= ~0x20;
    e = f->mCurTh;
    OS_WakeupThreadDirect(e);
}

void CARDi_TaskThread(void *arg) {
    u32 f = 0;
    CARDiCommon *d = &gAccessState;
    u32 g;
    while (1) {
        g = OS_DisableInterrupts();
        if ((d->mFlag & 8) == 0) {
            do {
                OSThread *e = &d->mThread;
                d->mCurTh = e;
                OS_SleepThread((void *) f);
            } while ((d->mFlag & 8) == 0);
        }
        OS_RestoreInterrupts(g);
        d->mTaskFunc(d);
    }
}

s32 CARDi_Request(CARDiCommon *common, u32 reqType, s32 retryCount) {
    u32 d;
    u32 e;
    u32 f;
    u32 g;
    u32 h;
    u32 i;
    u32 j;

    if ((common->mFlag & 2) == 0) {
        common->mFlag |= 2;
        if (PXI_IsCallbackReady(11, 1) == 0) {
            d = 100;
            e = 11;
            f = 1;
            do {
                OS_SpinWait(d);
            } while (PXI_IsCallbackReady(e, f) == 0);
        }
        CARDi_Request(common, 0, 1);
    }
    DC_FlushRange(common->mCmd, 0x60);
    DC_WaitWriteBufferEmpty();
    g = 11;
    h = 1;
    i = 0;
    j = 0x60;
    do {
        common->mCommand = reqType;
        common->mFlag |= 0x20;
        while (PXI_SendWordByFifo(g, reqType, h) < 0) {
        }
        if (reqType == 0) {
            u32 k = (u32) common->mCmd;

            while (PXI_SendWordByFifo(g, k, h) < 0) {
            }
        }
        d = OS_DisableInterrupts();
        while (common->mFlag & 0x20) {
            OS_SleepThread((void *) i);
        }
        OS_RestoreInterrupts(d);
        DC_InvalidateRange(common->mCmd, j);
        if (common->mCmd->mUnk_00 != 4) {
            break;
        }
    } while (--retryCount > 0);
    return common->mCmd->mUnk_00 == 0;
}

s32 CARDi_ReadFromCache(CARDRomStat *romStat) {
    CARDiCommon *d = &gAccessState;
    u32 b = (u32) d->mSrc & -512;
    u32 c;
    u32 e;

    if (b == romStat->mCachePage) {
        c = (u32) d->mSrc - b;
        e = 0x200 - c;

        if (e > d->mLen) {
            e = d->mLen;
        }
        MI_CpuCopy8((u8 *) romStat->mCacheBuf + c, d->mDst, e);
        d->mSrc += e;
        d->mDst += e;
        d->mLen -= e;
    }
    return d->mLen != 0;
}
