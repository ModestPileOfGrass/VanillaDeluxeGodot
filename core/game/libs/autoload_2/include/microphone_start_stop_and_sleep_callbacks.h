#pragma once

#include "types.h"

typedef struct PMSleepCallbackInfo PMSleepCallbackInfo;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MICAutoParam {
    /* 00 */ u32 mType;
    /* 04 */ void *mBuffer;
    /* 08 */ u32 mSize;
    /* 0c */ u32 mRate;
    /* 10 */ u32 mLoopEnable;
    /* 14 */ void (*mFullCallback)(u32, u32);
    /* 18 */ u32 mFullArg;
} MICAutoParam;

void MicCommonCallback(u32 tag, u32 data, u32 err);
u32 MIC_GetLastSamplingAddress(void);
u32 MIC_StopAutoSampling(void);
u32 MIC_StopAutoSamplingAsync(void (*callback)(u32, u32), u32 arg);
u32 MIC_StartAutoSampling(MICAutoParam *param);
u32 MIC_StartAutoSamplingAsync(MICAutoParam *param, void (*callback)(u32, u32), u32 arg);
void MIC_Init(void);
void PM_DeletePostSleepCallback(PMSleepCallbackInfo *info);
void PM_DeletePreSleepCallback(PMSleepCallbackInfo *info);
void PM_AppendPostSleepCallback(PMSleepCallbackInfo *info);
void PM_PrependPreSleepCallback(PMSleepCallbackInfo *info);

#ifdef __cplusplus
}
#endif
