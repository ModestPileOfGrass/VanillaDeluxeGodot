#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

u32 RtcBCD2HEX(u32 bcd);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0206d788 {
    /* 00 */ volatile s32 mUnk_00;
    /* 04 */ void (*mUnk_04)();
    /* 08 */ s32 *mUnk_08;
    /* 0c */ s32 *mUnk_0c;
    /* 10 */ s32 mUnk_10;
    /* 14 */ s32 mUnk_14;
    /* 18 */ s32 mUnk_18;
    /* 1c */ void (*mUnk_1c)(void);
    /* 20 */ s32 mUnk_20;
} Unk0206d788;

extern Unk0206d788 rtcWork;

void RtcCommonCallback(s32 tag, u32 data, s32 err);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

s32 RTC_GetTime(void *time);
s32 RTC_GetTimeAsync(void *time, void (*callback)(s32 time), s32 arg);
void RTC_Init(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

BOOL RtcSendPxiCommand(u32 command);
BOOL RTCi_WriteRawStatus2Async(void);
BOOL RTCi_ReadRawTimeAsync(void);

#ifdef __cplusplus
}
#endif
