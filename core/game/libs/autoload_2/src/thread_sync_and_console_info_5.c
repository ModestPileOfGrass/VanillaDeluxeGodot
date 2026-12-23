#include "thread_sync_and_console_info_5.h"
#include "wireless_system_commands.h"
#include "thread_sync_and_console_info_4.h"
#include "dma_copy_fill_wait_5.h"

u32 OSi_ConsoleTypeCache = -1;

u32 OS_GetConsoleType(void) {
    u32 a;
    u32 b;

    if (OSi_ConsoleTypeCache == -1) {
        a = OSi_GetDeviceType();
        if (OS_IsRunOnEmulator() != 0) {
            b = a | 0x10000000;
        } else if (OSi_IsRunOnDebugger() != 0) {
            b = a | 0x40000000;
        } else if ((a & 0x1000000) != 0) {
            b = a | 0x20000000;
        } else {
            b = a | 0x80000000;
        }
        OSi_ConsoleTypeCache = b | ((OSSystemWork *) HW_PTR(0x027ffc00))->mMmemCheckerSub;
    }
    return OSi_ConsoleTypeCache;
}
