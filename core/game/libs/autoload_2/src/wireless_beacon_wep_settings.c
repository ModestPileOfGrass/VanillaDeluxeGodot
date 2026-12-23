#include "wireless_beacon_wep_settings.h"
#include "wireless_init_and_command_send.h"
#include "cache_range_operations.h"
#include "cpu_copy_clear_16.h"
#include "autoload_3/game_info_buffer.h"
#include "wireless_system_commands.h"

int WM_SetWEPKey(WirelessMessageCallback callback, u32 wepmode, void *wepkey) {
    int result;

    result = WMi_CheckIdle();
    if (result != 0) {
        return result;
    }
    if (wepmode > 3) {
        return 6;
    }
    if (wepmode != 0) {
        if (wepkey == 0) {
            return 6;
        }
        DC_StoreRange(wepkey, 0x50);
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_SET_BASIC_CIPHER_KEY, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_SET_BASIC_CIPHER_KEY, 2, wepmode, wepkey);
    if (result == 0) {
        result = 2;
    }
    return result;
}

s32 WM_SetGameInfo(void (*callback)(void *), void *userGameInfo, u32 userGameInfoSize, u32 ggid, u16 tgid, u8 attr) {
    s32 r;

    r = WMi_CheckStateEx(2, 7, 9);
    if (r != 0) {
        return r;
    }
    if (userGameInfo == NULL) {
        return 6;
    }
    if (userGameInfoSize > 0x70) {
        return 6;
    }
    MIi_CpuCopy16(userGameInfo, tmpUserGameInfoBuf, userGameInfoSize);
    DC_StoreRange(tmpUserGameInfoBuf, userGameInfoSize);
    WMi_SetCallbackTable(24, callback);
    r = WMi_SendCommand(24, 5, tmpUserGameInfoBuf, userGameInfoSize, ggid, tgid, attr);
    if (r == 0) {
        r = 2;
    }
    return r;
}

u8 tmpUserGameInfoBuf[128];

int WM_SetBeaconIndication(WirelessMessageCallback callback, u16 flag) {
    int result;

    result = WMi_CheckIdle();
    if (result != 0) {
        return result;
    }
    if (flag != 0 && flag != 1) {
        return 6;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_WATCH_BEACONS, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_WATCH_BEACONS, 1, flag);
    if (result == 0) {
        result = 2;
    }
    return result;
}

// Sets the connection life times (command 29). Needs state 2 or later.
int WM_SetLifeTime(WirelessMessageCallback callback, u32 tableNumber, u32 camLifeTime, u32 frameLifeTime,
                   u16 mpLifeTime) {
    int result;

    result = WMi_CheckIdle();
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_SET_TIMEOUT, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_SET_TIMEOUT, 4, tableNumber, camLifeTime, frameLifeTime, mpLifeTime);
    if (result == 0) {
        result = 2;
    }
    return result;
}

s32 WM_MeasureChannel(void (*a)(void *), s32 b, s32 c, s32 d, u16 e) {
    Unk02071f88 m;
    s32 r;

    WMi_GetSystemWork();
    r = WMi_CheckStateEx(1, 2);
    if (r != 0) {
        return r;
    }
    WMi_SetCallbackTable(30, a);
    m.mUnk_00 = 30;
    m.mUnk_02 = b;
    m.mUnk_04 = c;
    m.mUnk_06 = d;
    m.mUnk_08 = e;
    r = WMi_SendCommandDirect(&m, 10);
    if (r == 0) {
        r = 2;
    }
    return r;
}
