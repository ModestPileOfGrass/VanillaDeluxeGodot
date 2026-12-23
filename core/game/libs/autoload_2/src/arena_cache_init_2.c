#include "arena_cache_init_2.h"
#include "thread_sync_and_console_info_5.h"
#include "protection_region_and_exception_handler.h"
#include "autoload_3/system_init_and_exception_handler_state.h"
#include "card_backup_identify_and_requests.h"
#include "thread_scheduler_2.h"
#include "arm_fifo_messaging.h"
#include "interrupt_table_init.h"
#include "vram_load_3d_graphics.h"
#include "exception_handler_and_timer_setup.h"
#include "decompression_context_and_init.h"
#include "tick_alarm_and_reset_init.h"
#include "model_texture_bind_2.h"
#include "cartridge_slot_access.h"
#include "power_management_commands.h"
#include "lock_word_and_bus_ownership_4.h"

void OS_InitArena(void) {
    if (OSi_Initialized != 0) {
        return;
    }
    OSi_Initialized = 1;
    OS_SetArenaHi(0, OS_GetInitArenaHi(0));
    OS_SetArenaLo(0, OS_GetInitArenaLo(0));
    OS_SetArenaLo(2, 0);
    OS_SetArenaHi(2, 0);
    OS_SetArenaHi(3, OS_GetInitArenaHi(3));
    OS_SetArenaLo(3, OS_GetInitArenaLo(3));
    OS_SetArenaHi(4, OS_GetInitArenaHi(4));
    OS_SetArenaLo(4, OS_GetInitArenaLo(4));
    OS_SetArenaHi(5, OS_GetInitArenaHi(5));
    OS_SetArenaLo(5, OS_GetInitArenaLo(5));
    OS_SetArenaHi(6, OS_GetInitArenaHi(6));
    OS_SetArenaLo(6, OS_GetInitArenaLo(6));
}

void OS_InitArenaEx(void) {
    OS_SetArenaHi(2, OS_GetInitArenaHi(2));
    OS_SetArenaLo(2, OS_GetInitArenaLo(2));
    if (OSi_MainExArenaEnabled != 0 && (OS_GetConsoleType() & 3) != 1) {
        return;
    }
    OS_SetProtectionRegion1(0x0200002b);
    OS_SetProtectionRegion2(0x023e0021);
}

void *OS_GetArenaHi(OSArenaId id) {
    return SYSTEM_WORK_PTR->mArenaInfo.hi[id];
}

// Returns the Lo bound of the arena.
void *OS_GetArenaLo(OSArenaId id) {
    return SYSTEM_WORK_PTR->mArenaInfo.lo[id];
}

extern u8 gWordBase[];
// PORT: the free memory of the main arena, as large as on the DS (0x021901e0 to 0x023e0000).
// The campaign for several players gets 384 KB more, see sys_boot.cpp.
extern u8 hw_main_arena[0x2afe20];
extern int coop_campaign(void);
enum { SDK_SYS_STACKSIZE = 0 };  // PORT: was a linker symbol
enum { SDK_IRQ_STACKSIZE = 0x600 };  // PORT: was a linker symbol

void *OS_GetInitArenaHi(s32 id) {
    switch (id) {
        case 0:
            return hw_main_arena + (coop_campaign() ? sizeof hw_main_arena : 0x24fe20);  // PORT: was 0x023e0000

        case 2:
            if (OSi_MainExArenaEnabled == 0 || (OS_GetConsoleType() & 3) == 1) {
                return NULL;
            }
            return (void *) 0x2700000;

        case 3:
            return NULL;  // PORT: no instruction TCM

        case 4: {
            u32 lo = (u32) gWordBase;
            u32 hi = lo + 0x3f80 - (u32) SDK_IRQ_STACKSIZE;
            s32 k = (s32) SDK_SYS_STACKSIZE;
            if (k == 0) {
                return (void *) (lo + 0x840);  // PORT: was 0x027e0840
            }
            if (k < 0) {
                return (void *) (lo + 0x840 - k);
            }
            return (void *) (hi - k);
        }

        case 5:
            return (void *) HW_PTR(0x027ff680);

        case 6:
            return NULL;  // PORT: no shared work RAM

        default:
            return NULL;
    }
}

void *OS_GetInitArenaLo(u32 id) {
    switch (id) {
    case 0:
        return hw_main_arena;  // PORT: was 0x021901e0
    case 2:
        if (OSi_MainExArenaEnabled == 0 || (OS_GetConsoleType() & 3) == 1) {
            return 0;
        }
        return (void *) 0x023e0000;
    case 3:
        return NULL;  // PORT
    case 4:
        return gWordBase + 0x840;  // PORT: was 0x027e0840
    case 5:
        return (void *) HW_PTR(0x027ff000);
    case 6:
        return NULL;  // PORT
    default:
        return 0;
    }
}

void OS_SetArenaHi(OSArenaId id, void *newHi) {
    SYSTEM_WORK_PTR->mArenaInfo.hi[id] = newHi;
}

// Stores the Lo bound of the arena.
void OS_SetArenaLo(OSArenaId id, void *newLo) {
    SYSTEM_WORK_PTR->mArenaInfo.lo[id] = newLo;
}

void *OS_AllocFromArenaLo(OSArenaId id, u32 size, u32 align) {
    u32 d = (u32) OS_GetArenaLo(id);
    u32 e;
    u32 f;

    if (d == 0) {
        return 0;
    }
    e = ~(align - 1) & (d + align - 1);
    f = e + size;
    f = ~(align - 1) & (f + align - 1);
    if (f > (u32) OS_GetArenaHi(id)) {
        return 0;
    }
    OS_SetArenaLo(id, (void *) f);
    return (void *) e;
}

void OS_Init(void) {
    OS_InitArena();
    PXI_Init();
    OS_InitLock();
    OS_InitArenaEx();
    OS_InitIrqTable();
    OS_SetIrqStackChecker();
    OS_InitException();
    MI_Init();
    OS_InitVAlarm();
    OSi_InitVramExclusive();
    OS_InitThread();
    OS_InitReset();
    CTRDG_Init();
    CARD_Init();
    PM_Init();
}
