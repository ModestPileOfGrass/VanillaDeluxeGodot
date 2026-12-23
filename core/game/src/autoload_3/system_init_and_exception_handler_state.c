#include "autoload_3/system_init_and_exception_handler_state.h"

u32 OSi_MainExArenaEnabled;
u32 OSi_Initialized;
u32 OSi_DebuggerHandler;
u32 OSi_UserExceptionHandler;
u32 OSi_UserExceptionHandlerArg;
u8 OSi_ExContext[0x80];
