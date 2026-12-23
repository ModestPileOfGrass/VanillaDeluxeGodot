#include "card_enable_and_lock.h"
#include "card_backup_identify_and_requests.h"
#include "main/halt_with_registers.h"
#include "thread_scheduler_2.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/cartridge_common_state.h"
#include "lock_word_and_bus_ownership_4.h"

void CARD_CheckEnabled(void) {
    if (CARD_IsEnabled() != 0) {
        return;
    }
    HaltWithRegisters();
}

void CARD_Enable(u32 enable) {
    CARDi_EnableFlag = enable;
}

s32 CARDi_WaitAsync(void) {
    CARDiCommon *const p = &gAccessState;
    u32 a;

    a = OS_DisableInterrupts();

    while (p->mFlag & 4) {
        OS_SleepThread(&p->mBusyQ);
    }
    OS_RestoreInterrupts(a);
    return p->mCmd->mUnk_00 == 0;
}

void CARD_LockRom(u16 lockId) {
    CARDi_LockResource(lockId, 1);
    OS_LockCard(lockId);
}

void CARD_UnlockRom(u16 lockId) {
    OS_UnlockCard(lockId);
    CARDi_UnlockResource(lockId, 1);
}

void CARD_LockBackup(u16 lockId) {
    CARDi_LockResource(lockId, 2);
}

void CARD_UnlockBackup(u16 lockId) {
    CARDi_UnlockResource(lockId, 2);
}

s32 RTC_GetDayOfWeek(RTCDate *date) {
    s32 b = date->mYear + 2000;
    s32 c = date->mMonth - 2;
    s32 g = date->mDay;
    s32 d;
    s32 e;
    s32 f;

    if (c < 1) {
        b--;
        c += 12;
    }
    d = b / 100;
    e = b % 100;
    f = g + (26 * c - 2) / 10 + e + e / 4 + d / 4 + d * 5;
    return f % 7;
}
