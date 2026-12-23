#include "key_sharing_start_and_entry.h"
#include "wireless_init_and_command_send.h"
#include "wireless_key_data_sharing.h"
#include "wireless_system_commands.h"

// Allows or refuses new children (command 33). Needs state 7 or 9.
int WM_SetEntry(WirelessMessageCallback callback, BOOL enabled) {
    int result;

    result = WMi_CheckStateEx(2, 7, 9);
    if (result != 0) {
        return result;
    }
    WMi_SetCallbackTable(WIRELESS_REQUEST_ID_SET_JOIN_ALLOWED, (void (*)(void *))callback);
    result = WMi_SendCommand(WIRELESS_REQUEST_ID_SET_JOIN_ALLOWED, 1, enabled);
    if (result == 0) {
        result = 2;
    }
    return result;
}

// Starts key sharing on port: data sharing of 2 bytes per station for all stations in double mode.
int WM_StartKeySharing(WMDataSharingInfo *buf, u16 port) {
    return WM_StartDataSharing(buf, port, 0xffff, 2, 1);
}
