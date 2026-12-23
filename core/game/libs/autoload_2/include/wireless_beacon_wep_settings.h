#pragma once

#include "types.h"
#include "wireless_link_control.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02071f88 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a[2];
} Unk02071f88;

s32 WM_MeasureChannel(void (*a)(void *), s32 b, s32 c, s32 d, u16 e);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int WM_SetLifeTime(WirelessMessageCallback callback, u32 tableNumber, u32 camLifeTime, u32 frameLifeTime,
                   u16 mpLifeTime);
int WM_SetBeaconIndication(WirelessMessageCallback callback, u16 flag);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

s32 WM_SetGameInfo(void (*callback)(void *), void *userGameInfo, u32 userGameInfoSize, u32 ggid, u16 tgid, u8 attr);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

int WM_SetWEPKey(WirelessMessageCallback callback, u32 wepmode, void *wepkey);

#ifdef __cplusplus
}
#endif
