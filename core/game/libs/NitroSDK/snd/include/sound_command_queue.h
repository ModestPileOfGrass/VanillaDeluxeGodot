#pragma once

#include "types.h"
#include "sound_command_requests.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct AlarmCallbackInfo {
    /* 00 */ SNDAlarmHandler mFunc;
    /* 04 */ void *mArg;
    /* 08 */ u8 mId;
} AlarmCallbackInfo;

extern AlarmCallbackInfo sCallbackTable[8];

void PxiFifoCallback(u32 tag, u32 data);
void SNDi_CallAlarmHandler(int alarmNo);

#ifdef __cplusplus
}
#endif
