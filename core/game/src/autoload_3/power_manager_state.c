#include "autoload_3/power_manager_state.h"
#include "sound_archive_stream.h"

PMiWork PMi_Work;
volatile s32 PMi_SleepEndFlag;
PMSleepCallbackInfo *PMi_PostSleepCallbackList;
volatile s32 PMi_SyncFlag;
PMSleepCallbackInfo *PMi_PreSleepCallbackList;
u32 PMi_LCDCount;
u8 PMi_Mutex[24];
u16 PMi_IsInit;
Unk0206d2c4 PMi_RegisterBuffer[5];
