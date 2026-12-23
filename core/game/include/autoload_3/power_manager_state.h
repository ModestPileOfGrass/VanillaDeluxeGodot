#pragma once

#include "types.h"
#include "power_management_commands.h"

typedef struct PMSleepCallbackInfo PMSleepCallbackInfo;
typedef struct PMiWork PMiWork;

extern PMiWork PMi_Work;
extern PMSleepCallbackInfo *PMi_PostSleepCallbackList;
extern u32 PMi_LCDCount;
extern PMSleepCallbackInfo *PMi_PreSleepCallbackList;
extern volatile s32 PMi_SleepEndFlag;
extern volatile s32 PMi_SyncFlag;
extern u8 PMi_Mutex[24];
extern u16 PMi_IsInit;

extern Unk0206d2c4 PMi_RegisterBuffer[5];
