#include "model_texture_bind_2.h"
#include "autoload_3/tick_counter_state.h"
#include "registers.h"
#include "wireless_system_commands.h"
#include "linked_list_ops.h"
#include "tick_counter_2.h"
#include "dma_copy_fill_wait_5.h"
#include "autoload_3/reset_and_vram_lock_state.h"
#include "count_zero_bits.h"

void OS_GetLowEntropyData(LowEntropyData *buffer) {
    u16 vcount;
    u8 *work;
    u8 *userInfo;
    u8 *macBytes;

    work = (u8 *) SYSTEM_WORK_PTR;
    userInfo = work + 0x80;
    macBytes = PTR_AT(u8, userInfo, 0x74);
    vcount = reg_GX_VCOUNT;
    buffer->mTickAndVcount = OS_GetTickLo() | (vcount << 16);
    buffer->mMacAddressAndTickOverflow = (*PTR_AT(u16, macBytes, 4) << 16) ^ (u32) OSi_TickCounter;
    buffer->mTickOverflowMacAddressVblankAndGxStat =
        *PTR_AT(u32, work, 0x3c) ^ ((OSi_TickCounter >> 32) ^ *(u32 *) macBytes);
    buffer->mTickOverflowMacAddressVblankAndGxStat = buffer->mTickOverflowMacAddressVblankAndGxStat ^ reg_G3X_GXSTAT;
    buffer->mRealTimeClockFirstWord = *PTR_AT(u32, work, 0x1e8);
    buffer->mClockSecond = *PTR_AT(u32, work, 0x1ec);
    buffer->mMicrophone = *PTR_AT(u32, work, 0x390) ^ (*PTR_AT(u16, work, 0x394) << 16);
    buffer->mTouchPanel = (*PTR_AT(u16, work, 0x3aa) << 16) | *PTR_AT(u16, work, 0x3ac);
    buffer->mWmRssiPoolAndButtons = reg_PAD_KEYINPUT | *HW_BUTTON_XY_BUF | (*PTR_AT(u16, work, 0x398) << 16);
}

void OSi_InitVramExclusive(void) {
    s32 bankIndex;

    OSi_vramExclusive = 0;
    for (bankIndex = 0; bankIndex < 9; bankIndex++) {
        OSi_vramLockId[bankIndex] = 0;
    }
}

void OSi_UnlockVram(u16 bank, u16 lockId) {
    u32 m;
    u32 s;
    s32 i;
    s = OS_DisableInterrupts();
    m = bank & OSi_vramExclusive & 0x1ff;
    for (;;) {
        u32 t;
        i = 31 - OsCountZeroBits(m);
        if (i < 0) {
            break;
        }
        t = ~(1 << i);
        m &= t;
        if (lockId == OSi_vramLockId[i]) {
            OSi_vramLockId[i] = 0;
            OSi_vramExclusive &= t;
        }
    }

    OS_RestoreInterrupts(s);
}
