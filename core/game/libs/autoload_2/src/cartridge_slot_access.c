#include "cartridge_slot_access.h"
#include "interrupt_control_3.h"
#include "wireless_system_commands.h"
#include "registers.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "fifo_callback_and_command_translation.h"
#include "multiboot_task_thread_and_fake_parent.h"
#include "cache_range_operations.h"
#include "lock_id_get.h"
#include "arm_fifo_messaging.h"
#include "dma_copy_fill_wait_6.h"

#include "main/cpu_set_and_wait_loop.h"
#include "data_cache_flush_all.h"
#include "main/halt_with_registers.h"

Unk020980c0 gCartridgeHeaderCopy __attribute__((aligned(32)));
u16 CTRDGi_Work[2];
s32 gModuleInfoInitStarted;
s32 ctrdg_already_pullout;
s32 (*CTRDG_UserCallback)(s32);

void CTRDG_Init(void) {
    if (ctrdg_already_pullout != 0) {
        return;
    }
    ctrdg_already_pullout = 1;
    CTRDGi_InitCommon();
    PXI_Init();
    while (!PXI_IsCallbackReady(13, 1)) {
    }
    PXI_SetFifoRecvCallback(13, (void (*)(u32 a, u32 b))CTRDGi_CallbackForInitModuleInfo);
    CTRDGi_InitModuleInfo();
    PXI_SetFifoRecvCallback(13, (void (*)(u32 a, u32 b))0);
    PXI_SetFifoRecvCallback(13, (void (*)(u32 a, u32 b))CTRDGi_PulledOutCallback);
    CTRDG_UserCallback = 0;
}

void CTRDGi_InitModuleInfo(void) {
    CTRDGLockByProc a;
    CTRDGLockByProc b;
    s32 i;
    u32 q;
    s32 x;
    u16 e;
    CTRDGModuleInfo *c;
    Unk020980c0 *d;
    if (gModuleInfoInitStarted != 0) {
        return;
    }
    gModuleInfoInitStarted = 1;
    if ((reg_OS_PAUSE & 1) == 0) {
        return;
    }
    q = OS_SetIrqMask(0x40000);
    e = reg_OS_IME;
    reg_OS_IME = 1;
    CTRDGi_LockByProcessor(CTRDGi_Work[1], &a);
    x = (reg_MI_EXMEMCNT & 0x8000) >> 15;
    CTRDGi_ChangeLatestAccessCycle(&b);
    reg_MI_EXMEMCNT &= ~0x8000;
    DC_InvalidateRange((u8 *) (&gCartridgeHeaderCopy) + 0x80, 0x40);
    MI_DmaCopy16(1, (void *) 0x08000080, (u8 *) (&gCartridgeHeaderCopy) + 0x80, 0x40);
    reg_MI_EXMEMCNT = reg_MI_EXMEMCNT & ~0x8000 | x << 15;
    CTRDGi_RestoreAccessCycle(&b);
    CTRDGi_UnlockByProcessor(CTRDGi_Work[1], &a);
    c = &((OSSystemWork *) 0x027ffc00)->mCartridgeModuleInfo;
    d = &gCartridgeHeaderCopy;
    c->mIdHalfword = d->mUnk_be;
    for (i = 0; i < 3; i++) {
        *((u8 *) (0x027ffc32 + i)) = d->mUnk_b5[i];
    }

    c->mMakerCode = d->mUnk_b0;
    c->mIdWord = d->mUnk_ac;
    MIi_CpuCopy32((void *) 0xffff0020, gCartridgeHeaderCopy.mUnk_04, 0x9c);
    DC_FlushAll();
    CTRDGi_SendtoPxi((u32) (&gCartridgeHeaderCopy) - 0x2000000 >> 5 << 6 | 1);
    while (CTRDGi_Work[0] != 1) {
        SVC_WaitByLoop(1);
    }

    reg_OS_IME;
    reg_OS_IME = e;
    OS_SetIrqMask(q);
}

void CTRDGi_CallbackForInitModuleInfo(s32 a, u32 b, s32 c) {
    if ((b & 0x3f) == 1) {
        CTRDGi_Work[0] = 1;
        return;
    }
    HaltWithRegisters();
}

void CTRDGi_PulledOutCallback(s32 a, u32 b, s32 c) {
    s32 r;

    if ((b & 0x3f) == 0x11) {
        r = 0;
        if (CTRDG_UserCallback != 0) {
            r = CTRDG_UserCallback(r);
        }
        if (r == 0) {
            return;
        }
        CTRDG_TerminateForPulledOut();
        return;
    }
    HaltWithRegisters();
}

void CTRDG_TerminateForPulledOut(void) {
    CTRDGi_SendtoPxi(2);
    HaltWithRegisters();
}

void CTRDGi_InitCommon(void) {
    u32 z;

    z = 0;
    SVC_CpuSet(&z, CTRDGi_Work, 0x05000001);
    CTRDGi_Work[1] = OS_GetLockID();
}

s32 CTRDG_IsExisting(void) {
    CTRDGLockByProc a;
    CTRDGLockByProc b;
    s32 r;
    u8 *c;
    CTRDGModuleInfo *m;

    r = 1;
    m = &((OSSystemWork *) 0x027ffc00)->mCartridgeModuleInfo;
    if (m->mIdHalfword == 0xffff) {
        return 0;
    }
    if (m->mDetectPullOut == 1) {
        return 0;
    }
    CTRDGi_LockByProcessor(CTRDGi_Work[1], &a);
    CTRDGi_ChangeLatestAccessCycle(&b);
    c = (u8 *) 0x08000000;
    if (c[0xb2] == 0x96 && m->mIdHalfword != *(u16 *) (c + 0xbe)) {
        goto bad;
    }
    if (c[0xb2] != 0x96 && m->mIdHalfword != *(u16 *) 0x0801fffe) {
        goto bad;
    }
    if (m->mIdWord != *(u32 *) (c + 0xac)
        && m->mIsAgbCartridge != 0) {
    bad:
        r = 0;
        m->mDetectPullOut = 1;
    }
    CTRDGi_RestoreAccessCycle(&b);
    CTRDGi_UnlockByProcessor(CTRDGi_Work[1], &a);
    return r;
}
