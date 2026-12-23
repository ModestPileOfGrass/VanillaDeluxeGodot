#include "multiboot_cache_and_task_info.h"
#include "dma_copy_fill_wait_5.h"
#include "wireless_link_control.h"
#include "wireless_beacon_wep_settings.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "multiboot_beacon_and_game_info.h"

extern Unk02098048 *p_mbi_param;
#include "autoload_3/multiboot_task_work.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "multiboot_communication_2.h"
#include "multiboot_communication.h"

#include "main/halt_with_registers.h"

void MBi_InitTaskThread(Unk02098080 *workerQueue, u32 totalSize) {
    u32 c;
    u32 d;

    c = OS_DisableInterrupts();
    if (mbi_task_work == 0) {
        mbi_task_work = workerQueue;
        MBi_InitTaskInfo(&workerQueue->mUnk_c4);
        workerQueue->mUnk_c0 = 0;
        d = (totalSize - 0xe4) & ~3;
        OS_CreateThread(&workerQueue->mUnk_00, (void (*)(u32)) MBi_TaskThread, (u32) workerQueue,
                        (workerQueue->mUnk_e4 + d), d, 0);
        OS_WakeupThreadDirect(&workerQueue->mUnk_00);
    }
    OS_RestoreInterrupts(c);
}

s32 MBi_IsTaskAvailable(void) {
    return mbi_task_work != 0;
}

void MBi_InitTaskInfo(void *a) {
    MI_CpuFill8(a, 0, 0x20);
}

u32 MBi_IsTaskBusy(Unk0207a414 *a) {
    return a->mUnk_04a != 0;
}

void MBi_SetTask(Unk0207a414 *a, void *b, void (*c)(void), u32 d) {
    Unk02098080 *e;
    Unk0207a414 *g;
    u32 h;
    u32 i;
    Unk0207a414 *j;
    Unk0207a414 *k;
    e = mbi_task_work;
    if (MBi_IsTaskAvailable() == 0) {
        HaltWithRegisters();
    }
    if (a->mUnk_04a != 0) {
        HaltWithRegisters();
    }
    if (d > 31) {
        i = OS_GetThreadPriority(&e->mUnk_00);
        if (d == 32) {
            if (i != 0) {
                d = i - 1;
            } else {
                d = 0;
            }
        } else if (d == 33) {
            if (i < 31) {
                d = i + 1;
            } else {
                d = 31;
            }
        } else if (d == 34) {
            d = i;
        } else {
            d = 31;
        }
    }
    h = OS_DisableInterrupts();
    a->mUnk_04a = 1;
    a->mUnk_04b = d;
    a->mUnk_08 = b;
    a->mUnk_0c = c;
    if (e->mUnk_c0 == 0) {
        if (a == &e->mUnk_c4) {
            mbi_task_work = 0;
        }
        e->mUnk_c0 = a;
        OS_WakeupThreadDirect(&e->mUnk_00);
    } else {
        k = *((Unk0207a414 *volatile *) (&e->mUnk_c0));
        j = k;
        if (a == &e->mUnk_c4) {
            j = j;
            g = j->mUnk_00;
            while (g != 0) {
                j = g;
                g = g->mUnk_00;
            }

            j->mUnk_00 = a;
            mbi_task_work = 0;
        } else if (j->mUnk_04b > d) {
            j = j;
            e->mUnk_c0 = a;
            a->mUnk_00 = j;
        } else {
            j = j;
            while ((g = j->mUnk_00) != 0 && g->mUnk_04b <= d) {
                j = g;
                g = g->mUnk_00;
            }

            a->mUnk_00 = g;
            j->mUnk_00 = a;
        }
    }
    OS_RestoreInterrupts(h);
}

void MBi_EndTaskThread(void (*a)(void)) {
    u32 b;

    b = OS_DisableInterrupts();
    if (MBi_IsTaskAvailable() != 0) {
        MBi_SetTask(&mbi_task_work->mUnk_c4, 0, a, 0);
    }
    OS_RestoreInterrupts(b);
}

void MBi_InitCache(void *a) {
    MI_CpuFill8(a, 0, 0x70);
}

void MBi_AttachCacheBuffer(MBiCacheList *table, u32 offset, u32 size, u8 *data, u32 value) {
    u32 f;
    Unk0207a294E *g;
    Unk0207a294E *h;

    f = OS_DisableInterrupts();
    g = table->mList;
    h = table->mList + 4;
    for (;; g++) {
        if (g >= h) {
            HaltWithRegisters();
        }
        if (g->mUnk_0c == 0) {
            g->mUnk_00 = offset;
            g->mUnk_04 = size;
            g->mUnk_08 = data;
            g->mUnk_0c = value;
            break;
        }
    }
    OS_RestoreInterrupts(f);
}

u32 MBi_ReadFromCache(MBiCacheList *table, s32 offset, void *destination, u32 byteCount) {
    u32 f;
    u32 e;
    s32 g;
    Unk0207a294E *h;
    Unk0207a294E *i;

    f = 0;
    e = OS_DisableInterrupts();
    h = table->mList;
    i = table->mList + 4;
    for (; h < i; h++) {
        if (h->mUnk_0c >= 2 && (g = offset - h->mUnk_00) >= 0 && g + byteCount <= h->mUnk_04) {
            MI_CpuCopy8(h->mUnk_08 + g, destination, byteCount);
            table->mLifetime = 0;
            f = 1;
            break;
        }
    }
    OS_RestoreInterrupts(e);
    return f;
}

u32 changeScanChannel(WMscanParam *scanParams) {
    u16 b;
    u16 e;
    u16 d;
    u16 c;

    b = WM_GetAllowedChannel();
    if (b == 0) {
        return 0;
    }
    c = scanParams->mChannel;
    e = c;
    d = 0;
    do {
        if (b & (1 << (e - 1))) {
            if (c != e) {
                scanParams->mChannel = e;
                break;
            }
        }
        d++;
        e = e == 16 ? 1 : e + 1;
    } while (d < 16);
    return 1;
}

u32 MBi_IsSendEnabled(void) {
    Unk02098048 *a;
    s32 b;
    s32 c;
    s32 d;

    b = 0;
    c = b;
    d = b;
    a = p_mbi_param;
    if (a->mUnk_528 == 1) {
        if (a->mUnk_50c == 0) {
            d = 1;
        }
    }
    if (d != 0) {
        if (a->mEndStarted == 0) {
            c = 1;
        }
    }
    if (c != 0) {
        if (a->mUnk_52a != 0) {
            b = 1;
        }
    }
    return b;
}

void MBi_OnInitializeDone(void) {
    s32 a;

    a = WM_SetIndCallback((void (*)(void *)) MBi_ParentCallback);
    MBi_CheckWmErrcode(0x80, a);
    a = WM_SetLifeTime(MBi_ParentCallback, mbi_life_table_no, mbi_life_cam, mbi_life_frame, mbi_life_mp);
    MBi_CheckWmErrcode(0x1d, a);
}

Unk02098080 *mbi_task_work;
