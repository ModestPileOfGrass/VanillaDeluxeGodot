#include "lock_word_and_bus_ownership_4.h"
#include "registers.h"
#include "cpu_clear_copy_fill_bytes.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/vram_bank_masks.h"
#include "autoload_3/thread_and_vram_state.h"
#include "wireless_system_commands.h"
#include "swap_word_with_lock.h"
#include "main/cpu_set_and_wait_loop.h"
#include "lock_id_release_and_owner.h"

void OS_InitLock(void) {
    OSLockWord *p;

    if (gLockInitialized != 0) {
        return;
    }
    gLockInitialized = 1;
    ((OSSystemWork *) HW_PTR(0x027ffc00))->mLockInit.mLockFlag = 0;
    OS_LockByWord(0x7e, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockInit, 0);
    p = &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockInit;
    if (p->mExtension != 0) {
        do {
            SVC_WaitByLoop(0x400);
        } while (p->mExtension != 0);
    }
    ((OSSystemWork *) HW_PTR(0x027ffc00))->mLockIdFlagMain[0] = -1;
    ((OSSystemWork *) HW_PTR(0x027ffc00))->mLockIdFlagMain[1] = -0x10000;
    MIi_CpuClear32(0, (u32 *)(&((OSSystemWork *) HW_PTR(0x027ffc00))->mLockVramC), 0x28);
    reg_MI_EXMEMCNT |= 0x800;
    reg_MI_EXMEMCNT |= 0x80;
    OS_UnlockByWord(0x7e, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockInit, 0);
    OS_LockByWord(0x7f, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockInit, 0);
}

s32 OSi_DoLockByWord(u16 a, OSLockWord *b, void (*c)(void), s32 d) {
    s32 r = OSi_DoTryLockByWord(a, b, c, d);

    if (r > 0) {
        do {
            SVC_WaitByLoop(0x400);
            r = OSi_DoTryLockByWord(a, b, c, d);
        } while (r > 0);
    }
    return r;
}

s32 OS_LockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void)) {
    return OSi_DoLockByWord(lockID, lockp, ctrlFuncp, 0);
}

s32 OSi_DoUnlockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void), s32 disableFiq) {
    u32 savedIrqState;

    if (lockID != lockp->mOwnerID) {
        return -2;
    }
    if (disableFiq != 0) {
        savedIrqState = OS_DisableInterrupts_IrqAndFiq();
    } else {
        savedIrqState = OS_DisableInterrupts();
    }
    lockp->mOwnerID = 0;
    if (ctrlFuncp != 0) {
        ctrlFuncp();
    }
    lockp->mLockFlag = 0;
    if (disableFiq != 0) {
        OS_RestoreInterrupts_IrqAndFiq(savedIrqState);
    } else {
        OS_RestoreInterrupts(savedIrqState);
    }
    return 0;
}

s32 OS_UnlockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void)) {
    return OSi_DoUnlockByWord(lockID, lockp, ctrlFuncp, 0);
}

s32 OSi_DoTryLockByWord(u16 lockID, OSLockWord *lockp, void (*ctrlFuncp)(void), s32 disableFiq) {
    u32 e;
    s32 r;

    if (disableFiq != 0) {
        e = OS_DisableInterrupts_IrqAndFiq();
    } else {
        e = OS_DisableInterrupts();
    }
    r = MI_SwapWord(lockID, lockp);
    if (r == 0) {
        if (ctrlFuncp != 0) {
            ctrlFuncp();
        }
        lockp->mOwnerID = lockID;
    }
    if (disableFiq != 0) {
        OS_RestoreInterrupts_IrqAndFiq(e);
    } else {
        OS_RestoreInterrupts(e);
    }
    return r;
}

s32 OS_UnlockCartridge(u16 lockID) {
    return OSi_DoUnlockByWord(lockID, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockCartridge, OSi_FreeCartridgeBus, 1);
}

s32 OS_TryLockCartridge(u16 lockID) {
    return OSi_DoTryLockByWord(lockID, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockCartridge, OSi_AllocateCartridgeBus, 1);
}

void OSi_AllocateCartridgeBus(void) {
    reg_MI_EXMEMCNT &= ~0x80;
}

void OSi_FreeCartridgeBus(void) {
    reg_MI_EXMEMCNT |= 0x80;
}

s32 OS_LockCard(u16 lockID) {
    return OS_LockByWord(lockID, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockCard, OSi_AllocateCardBus);
}

s32 OS_UnlockCard(u16 lockID) {
    return OS_UnlockByWord(lockID, &((OSSystemWork *) HW_PTR(0x027ffc00))->mLockCard, OSi_FreeCardBus);
}

void OSi_AllocateCardBus(void) {
    reg_MI_EXMEMCNT &= ~0x800;
}

void OSi_FreeCardBus(void) {
    reg_MI_EXMEMCNT |= 0x800;
}

u16 OS_ReadOwnerOfLockWord(OSLockWord *lockp) {
    return lockp->mOwnerID;
}
