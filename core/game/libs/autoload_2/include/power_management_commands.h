#pragma once

#include "types.h"

typedef struct PMSleepCallbackInfo PMSleepCallbackInfo;

#ifdef __cplusplus
extern "C" {
#endif

void PMi_ExecuteList(PMSleepCallbackInfo *list);
void PMi_DeleteList(PMSleepCallbackInfo **listp, PMSleepCallbackInfo *info);
void PMi_AppendList(PMSleepCallbackInfo **listp, PMSleepCallbackInfo *info);
void PMi_PrependList(PMSleepCallbackInfo **listp, PMSleepCallbackInfo *info);
int PM_GetLCDPower(void);
BOOL PM_SetLCDPower(u32 sw);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u32 PMi_SetLCDPower(u32 sw, u32 led, u32 skip, u32 isSync);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void PM_GoSleepMode(u32 trigger, u32 logic, u32 keyPattern);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef void (*PMCallback)(u32 result, void *arg);

void PMi_SendPxiData(u32 data);
u32 PM_GetBackLight(u32 *top, u32 *bottom);
u32 PM_SetAmpGain(u32 gain);
u32 PM_SetAmp(u32 status);
u32 PM_ForceToPowerOff(void);
u32 PM_ForceToPowerOffAsync(PMCallback callback, void *arg);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u32 PM_SetBackLight(u32 target, u32 sw);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Values of the sw argument of the power and backlight commands.
#define POWER_SWITCH_ARG_OFF 0

#define POWER_SWITCH_ARG_ON 1

u32 PM_SetBackLightAsync(u32 target, u32 sw, PMCallback callback, void *arg);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u32 PMi_SetLED(u32 status);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

// Values of the status argument of PMi_SetLEDAsync.
enum {
    LED_STATUS_ARG_ON = 1,
    LED_STATUS_ARG_SECOND,
    LED_STATUS_ARG_THIRD,
};

// Utility commands PMi_SetLEDAsync sends.
enum {
    LED_COMMAND_ON = 1,
    LED_COMMAND_FOR_THIRD_STATUS,
    LED_COMMAND_FOR_SECOND_STATUS,
};

u32 PMi_SetLEDAsync(u32 status, PMCallback callback, void *arg);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PMiWork {
    /* 00 */ volatile s32 mUnk_00;
    /* 04 */ PMCallback mUnk_04;
    /* 08 */ void *mUnk_08;
    /* 0c */ u32 *mUnk_0c;
} PMiWork;

typedef struct Unk0206d2c4 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ u16 *mUnk_04;
} Unk0206d2c4;

u32 PMi_WriteRegister(u16 registerAddr, u16 data);
u32 PMi_WriteRegisterAsync(u32 registerAddr, u32 data, PMCallback callback, void *arg);
u32 PMi_ReadRegister(u16 registerAddr, u16 *buffer);
u32 PMi_ReadRegisterAsync(u32 registerAddr, u16 *buffer, PMCallback callback, void *arg);
u32 PM_SendUtilityCommandAsync(u32 number, PMCallback callback, void *arg);
s32 PMi_SendSleepStart(u32 trigger, u16 keyIntrData);
void PMi_CommonCallback(u32 tag, u32 data, s32 err);
void PM_Init(void);
void PMi_CallCallbackAndUnlock(u32 result);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void PMi_DummyCallback(u32 result, void *arg);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

void PMi_WaitBusy(void);
s32 PMi_Lock(void);
void RtcWaitBusy(void);
void RtcGetResultCallback(s32 a);

#ifdef __cplusplus
}
#endif
