#pragma once

#include "types.h"
#include "wireless_link_control.h"
#include "multiboot_communication.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WMBssDesc {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ u8 mBssid[6];
    /* 0a */ u16 mSsidLength;
    /* 0c */ u16 mUnk_0c;
    /* 0e */ u16 mUnk_0e;
    /* 10 */ u16 mUnk_10;
    /* 12 */ u8 mUnk_12[0x2e];
    /* 40 */ u16 mUnk_40;
    /* 42 */ u8 mUnk_42[6];
    /* 48 */ u16 mUnk_48;
    /* 4a */ u8 mUnk_4a;
    /* 4b */ u8 mUnk_4b;
    /* 4c */ u8 mUnk_4c[0x74];
} WMBssDesc;

typedef struct GameInfoEntry {
    /* 000 */ u8 mIcon[0x220];
    /* 220 */ u8 mParent[0x16];
    /* 236 */ u8 mMaxPlayerNum;
    /* 237 */ u8 mUnk_237;
    /* 238 */ u16 mGameName[0x30];
    /* 298 */ u8 mGameIntroduction[0xc0];
    /* 358 */ u8 mNowPlayerNum;
    /* 359 */ u8 mUnk_359;
    /* 35a */ u16 mNowPlayerFlag;
    /* 35c */ u16 mChangePlayerFlag;
    /* 35e */ u8 mMember[0x14a];
    /* 4a8 */ u8 mUserVolatData[8];
    /* 4b0 */ u16 mBroadcastedPlayerFlag;
    /* 4b2 */ u8 mDataAttr;
    /* 4b3 */ u8 mSeqNoFixed;
    /* 4b4 */ u8 mSeqNoVolat;
    /* 4b5 */ u8 mFileNo;
    /* 4b6 */ u8 mPad[2];
    /* 4b8 */ u32 mGgid;
    /* 4bc */ struct GameInfoEntry *mNext;
    /* 4c0 */ WMBssDesc mUnk_4c0;
    /* 580 */ u32 mUnk_580;
    /* 584 */ u32 mUnk_584;
    /* 588 */ u16 mUnk_588;
    /* 58a */ s16 mUnk_58a;
    /* 58c */ u16 mUnk_58c;
    /* 58e */ u8 mUnk_58e;
    /* 58f */ u8 mUnk_58f;
} GameInfoEntry;

typedef struct Unk02077340G {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ s16 mUnk_08;
    /* 0a */ s16 mUnk_0a;
    /* 0c */ u16 mUnk_0c;
    /* 0e */ u8 mUnk_0e[2];
    /* 10 */ GameInfoEntry mUnk_10[16];
} Unk02077340G;

typedef struct Unk02097ee8 {
    /* 00 */ GameInfoEntry *mUnk_00;
    /* 04 */ GameInfoEntry *mUnk_04;
    /* 08 */ u8 *mUnk_08;
    /* 0c */ u8 mUnk_0c;
    /* 0d */ u8 mUnk_0d;
    /* 0e */ u8 mUnk_0e;
    /* 0f */ u8 mUnk_0f;
    /* 10 */ u8 mUnk_10;
    /* 11 */ u8 mUnk_11;
} Unk02097ee8;

typedef struct Unk02097f10 {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mUnk_01[0x15];
} Unk02097f10;

typedef struct MBGameRegistry {
    /* 00 */ u32 mRomFilePathp;
    /* 04 */ const u16 *mGameNamep;
    /* 08 */ const void *mGameIntroductionp;
    /* 0c */ const u8 *mIconCharPathp;
    /* 10 */ const u8 *mIconPalettePathp;
    /* 14 */ u32 mGgid;
    /* 18 */ u8 mMaxPlayerNum;
} MBGameRegistry;

typedef struct MBUserInfo {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mNameLength;
    /* 02 */ u16 mName[10];
} MBUserInfo;

typedef struct Unk02098048 {
    /* 000 */ ParentParameter mParentParameter;
    /* 038 */ u8 pad_38[8];
    /* 040 */ u8 mUnk_40[0x400];
    /* 440 */ u8 mUnk_440[0xc0];
    /* 500 */ u16 mSendDataSize;
    /* 502 */ u16 mReceiveDataSize;
    /* 504 */ void *mUnk_504;
    /* 508 */ WirelessMessageCallback mWirelessCallback;
    /* 50c */ u8 mUnk_50c;
    /* 50d */ u8 mUnk_50d;
    /* 50e */ u8 mUnk_50e[2];
    /* 510 */ u8 mUnk_510[8];
    /* 518 */ u16 mUnk_518;
    /* 51a */ u16 mUnk_51a;
    /* 51c */ void (*mUnk_51c)(u32 a, void *b);
    /* 520 */ u16 *mUnk_520;
    /* 524 */ u16 mUnk_524;
    /* 526 */ u16 mEndStarted;
    /* 528 */ u16 mUnk_528;
    /* 52a */ u16 mUnk_52a;
    /* 52c */ u16 mUnk_52c;
    /* 52e */ u8 mUnk_52e[2];
    /* 530 */ u16 mUnk_530[4];
    /* 538 */ u16 mGameName[16];
    /* 558 */ u8 mUnk_558[0x88];
    /* 5e0 */ u16 mUnk_5e0;
    /* 5e2 */ u16 mUnk_5e2;
    /* 5e4 */ u32 mUnk_5e4;
    /* 5e8 */ u32 mUnk_5e8;
    /* 5ec */ u32 mUnk_5ec;
    /* 5f0 */ u8 pad_5f0[0x10];
    /* 600 */ Unk02078f50E mUnk_600[16];
} Unk02098048;

u32 MBi_GetBeaconPeriodDispersion(void);
s32 MB_Init(u32 buffer, MBUserInfo *user, u32 ggid, u32 tgid, u32 dmaNo);
u32 MBi_IsCommSizeValid(u32 sendDataSize, u32 receiveDataSize, u32 maxChildren);
u32 MB_SetParentCommParam(s32 sendDataSize, s32 maxChildren);
s32 MBi_StartCommon(void);
s32 MBi_StartParentCore(u16 channel);
s32 MB_StartParent(u16 a);
s32 MBi_CallReset(void);
void MBi_OnReset(void);
u32 MBi_CommEnd(void);
void MB_EndToIdle(void);
void MB_DisconnectChild(u32 childIndex);
void MBi_SetMaxScanTime(u16 a);
s32 MBi_SetMPData(WirelessMessageCallback callback, u32 data, u16 dataSize, u16 unusedValue, u16 childMask);
u32 MBi_SendMP(u32 a, s32 b, s32 c);
s32 MBi_GetGgid(void);
u16 MBi_GetTgid(void);
u8 MBi_GetAttribute(void);
s32 MBi_IsStarted(void);
void MBi_CheckWmErrcode(u16 a, s32 b);
void MBi_SetBeaconRecvStatusBuffer(void *entryTable);
void SetScanLockFunctions(void (*lockFunction)(void *), void (*unlockFunction)(void));
void MBi_MakeGameInfo(GameInfoEntry *entry, MBGameRegistry *params, void *record);
u32 MBi_ReadIconInfo(const u8 *path, void *buffer, s32 isLarge);
void MB_UpdateGameInfoMember(GameInfoEntry *entry, const void *records, u32 recordMask, u16 value);
s32 mystrlen(const u16 *string);
void MB_AddGameInfo(GameInfoEntry *a);
void MB_InitSendGameInfoStatus(void);
void MBi_ClearSendStatus(void);
void MB_SendGameInfoBeacon(s32 ggid, u16 tgid, s32 attr);
u32 MBi_ReadyBeaconSendStatus(void);
void MBi_InitSendFixedBeacon(void);
void MBi_SendFixedBeacon(u32 ggid, u16 tgid, u32 attr);
void MBi_InitSendVolatBeacon(void);
void MBi_SendVolatBeacon(u32 ggid, u16 tgid, u32 attr);
void MB_InitRecvGameInfoStatus(void);
u32 MB_RecvGameInfoBeacon(u32 a, u16 b, void *c);
u32 MBi_CheckMBParent(WMBssDesc *scanBlock);
void MBi_SetSSIDToBssDesc(WMBssDesc *a, u32 b);
s32 MBi_GetStoreElement(WMBssDesc *a, void (*b)(s32, void *, s32));
void MBi_CheckCompleteGameInfoFlagments(s32 a, void (*b)(s32, void *, s32));
void MB_CountGameInfoLifetime(void (*a)(s32, s32, s32), s32 b);
void MBi_AnalyzeBeacon(WMBssDesc *scanBlock, s32 entryIndex, u16 value);
void MBi_CheckTGID(WMBssDesc *newBlock, s32 entryIndex);

#ifdef __cplusplus
}
#endif
