#include "exception_handler_and_timer_setup.h"

#include "autoload_3/system_init_and_exception_handler_state.h"
#include "autoload_3/tick_counter_state.h"
#include "thread_sync_and_console_info_5.h"
#include "protection_region_and_exception_handler.h"

void OSi_SetTimerReserved(u32 timerNum) {
    OSi_TimerReserved |= 1 << timerNum;
}

void OS_InitException(void) {
    u32 v = *(u32 *) 0x027ffd9c;
    u8 *b = (u8 *) 0x027e3000;

    if (v >= 0x2600000 && v < 0x2800000) {
        OSi_DebuggerHandler = v;
    } else {
        OSi_DebuggerHandler = 0;
    }
    if (OSi_DebuggerHandler == 0 || (OS_GetConsoleType() & 0x40000000) == 0) {
        *(u32 *) 0x027ffd9c = (u32) OSi_ExceptionHandler;
        *(u32 *) (b + 0xfdc) = (u32) OSi_ExceptionHandler;
    }
    OSi_UserExceptionHandler = 0;
}

void SetUserExceptionHandlerAndArg(u32 a, u32 b) {
    OSi_UserExceptionHandler = a;
    OSi_UserExceptionHandlerArg = b;
}
