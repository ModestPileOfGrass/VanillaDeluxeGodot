#pragma once

#include "types.h"
#include "wireless_link_control.h"

struct WMDataSharingInfo;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0204ae54 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u16 mUnk_0c;
    /* 0e */ u8 mUnk_0e[0x28];
    /* 36 */ u16 mUnk_36;
    /* 38 */ u8 mUnk_38[4];
    /* 3c */ u32 mUnk_3c;
    /* 40 */ u8 mUnk_40[3];
    /* 43 */ u8 mUnk_43;
} Unk0204ae54;

typedef struct Unk0204ae54C {
    /* 00 */ void *mUnk_00;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u16 mUnk_0a;
    /* 0c */ u16 mUnk_0c;
} Unk0204ae54C;

u16 MeasureNextAllowedChannel(u16 channel);
BOOL TryStartMeasureWithMacSeed(void);
s32 GetWirelessState(void);
void SetParentUserGameInfo(u32 userGameInfo, u16 length);
void SetParentGgid(u32 ggid);
void ProcessEndWirelessMessage(WirelessMessage *m);
void ProcessResetMessage(WirelessMessage *m);
void ProcessDisconnectMessage(WirelessMessage *m);
BOOL TryDisconnectFromParent(void);
void ProcessEndChildMpMessage(WirelessMessage *m);
BOOL TryStartChildKeySharing(void);
void ProcessChildSharingMessage(WirelessMessage *m);
BOOL TryStartChildKeySharingMp(void);
void ProcessStartConnectMessage(Unk0204ae54 *m);
void ProcessSetChildWepKeyMessage(WirelessMessage *m);
void ProcessEndScanMessage(WirelessMessage *m);
BOOL TryEndScan(void);
BOOL MoveWirelessStateTwoToThree(void);
void ProcessStartScanMessage(Unk0204ae54 *m);
BOOL TryStartScanOnNextChannel(void);
BOOL TryStartScanForParent(void (*messageHandler)(void *), u16 *b, u16 c);
void SetScanGameInfoCheckFlag(void);
void ProcessEndParentMessage(WirelessMessage *m);
BOOL TryEndParent(void);
void ProcessEndParentMpMessage(WirelessMessage *m);
BOOL TryEndParentMp(void);

extern WMDataSharingInfo gKeySharingInfo;

#ifdef __cplusplus
}
#endif
