#include "sound_init_and_mutex.h"
#include "thread_sync_and_console_info_8.h"
#include "thread_sync_and_console_info_7.h"

#include "autoload_3/sound_mutex_state.h"
#include "thread_scheduler_2.h"
#include "sound_command_queue_9.h"
#include "sound_alarm_and_shared_work_init.h"

void SND_Init(void) {
    if (sSndInitialized != 0) {
        return;
    }
    sSndInitialized = 1;
    OS_InitMutex(&sSndMutex);
    SND_CommandInit();
    SND_AlarmInit();
}

void SNDi_LockMutex(void) {
    OS_LockMutex(&sSndMutex);
}

void SNDi_UnlockMutex(void) {
    OS_UnlockMutex(&sSndMutex);
}

u32 sSndInitialized;
OSMutex sSndMutex;
