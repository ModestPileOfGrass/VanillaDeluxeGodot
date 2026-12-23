#pragma once

#include "types.h"
#include "card_removal_handling.h"

#ifdef __cplusplus
extern "C" {
#endif

u16 WM_GetDispersionScanPeriod(void);
u16 WM_GetDispersionBeaconPeriod(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u16 WM_GetLinkLevel(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

u16 WM_GetAllowedChannel(void);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WMMpRecvData {
    /* 00 */ u8 mLength[4];
    /* 04 */ u16 mAid;
} WMMpRecvData;

typedef struct WMMpRecvHeader {
    /* 00 */ u8 mUnk_00[4];
    /* 04 */ u16 mCount;
    /* 06 */ u16 mLength;
    /* 08 */ u8 mUnk_08[2];
    /* 0a */ WMMpRecvData mData;
} WMMpRecvHeader;

typedef struct Unk02070424 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u16 mUnk_10;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mUnk_14[6];
    /* 1a */ u16 mUnk_1a;
    /* 1c */ void *mUnk_1c;
    /* 20 */ u16 mUnk_20;
    /* 22 */ u16 mUnk_22;
    /* 24 */ u8 mUnk_24[0x20];
} Unk02070424;

typedef struct Unk02070658 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ void *mUnk_04;
    /* 08 */ u8 mUnk_08[24];
    /* 20 */ u32 mUnk_20;
    /* 24 */ u8 mUnk_24[2];
    /* 26 */ u16 mUnk_26;
} Unk02070658;

WMMpRecvData *WM_ReadMPData(WMMpRecvHeader *header, u32 aid);
s32 WM_GetMPReceiveBufferSize(void);
s32 WM_GetMPSendBufferSize(void);
s32 WM_ReadStatus(void *statusBuf);
s32 WM_SetPortCallback(u16 a, void (*b)(void *), void *c);
s32 WM_SetIndCallback(void (*callback)(void *));
s32 WM_Disconnect(void (*callback)(void *), u32 aid);
s32 WM_StartConnectEx(void (*a)(void *), u16 *b, void *c, u32 d, u16 e);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WirelessMessage WirelessMessage;

typedef enum WirelessRequest {
    WIRELESS_REQUEST_ID_POWER_UP_STACK = 0,
    WIRELESS_REQUEST_ID_RESTART = 1,
    WIRELESS_REQUEST_ID_CLOSE_STACK = 2,
    WIRELESS_REQUEST_ID_ACTIVATE = 3,
    WIRELESS_REQUEST_ID_DEACTIVATE = 4,
    WIRELESS_REQUEST_ID_RADIO_ON = 5,
    WIRELESS_REQUEST_ID_RADIO_OFF = 6,
    WIRELESS_REQUEST_ID_CONFIGURE_HOST = 7,
    WIRELESS_REQUEST_ID_OPEN_HOST = 8,
    WIRELESS_REQUEST_ID_CLOSE_HOST = 9,
    WIRELESS_REQUEST_ID_BEGIN_SEARCH = 10,
    WIRELESS_REQUEST_ID_STOP_SEARCH = 11,
    WIRELESS_REQUEST_ID_ENTER_HOST = 12,
    WIRELESS_REQUEST_ID_LEAVE = 13,
    WIRELESS_REQUEST_ID_BEGIN_EXCHANGE = 14,
    WIRELESS_REQUEST_ID_QUEUE_EXCHANGE_DATA = 15,
    WIRELESS_REQUEST_ID_STOP_EXCHANGE = 16,
    WIRELESS_REQUEST_ID_BEGIN_FRAME_MODE = 17,
    WIRELESS_REQUEST_ID_QUEUE_FRAME_DATA = 18,
    WIRELESS_REQUEST_ID_STOP_FRAME_MODE = 19,
    WIRELESS_REQUEST_ID_SET_BASIC_CIPHER_KEY = 20,
    WIRELESS_REQUEST_ID_BEGIN_KEY_SHARE = 21,
    WIRELESS_REQUEST_ID_STOP_KEY_SHARE = 22,
    WIRELESS_REQUEST_ID_SET_HOST_ADVERT = 24,
    WIRELESS_REQUEST_ID_WATCH_BEACONS = 25,
    WIRELESS_REQUEST_ID_SET_TIMEOUT = 29,
    WIRELESS_REQUEST_ID_MEASURE_CHANNEL = 30,
    WIRELESS_REQUEST_ID_SET_JOIN_ALLOWED = 33,
    WIRELESS_REQUEST_ID_SET_EXCHANGE_RATE = 35,
    WIRELESS_REQUEST_ID_BEGIN_SEARCH_CHANNELS = 38,
    WIRELESS_REQUEST_ID_SET_CIPHER_KEY = 39,
    WIRELESS_REQUEST_ID_COUNT = 42,
    WIRELESS_REQUEST_ID_EVENT_REPORT = 0x80,
    WIRELESS_REQUEST_ID_PORT_SENT = 0x81,
    WIRELESS_REQUEST_ID_PORT_DATA = 0x82
} WirelessRequest;

typedef void (*WirelessMessageCallback)(WirelessMessage *);

// The name part of UserGameDetails: mName.
typedef struct UserGameNameBlock {
    /* 00 */ u8 mUnk_00[2];
    /* 02 */ u8 mName[0x14];
    /* 16 */ u8 mUnk_16[0x16];
} UserGameNameBlock;

// The details of a game in a beacon: child count, language, ghost flag, kart index and mNameInfo.
typedef struct UserGameDetails {
    /* 00 */ u8 mUnk_00[6];
    /* 06 */ union {
        u8 mUnk_06;
        struct {
            u8 mChildCount : 4;
            u8 mLanguageIndex : 4;
        };
    };
    /* 07 */ union {
        u8 mUnk_07;
        struct {
            u8 mHasGhost : 1;
            u8 mKartIndex : 6;
        };
    };
    /* 08 */ u8 mUnk_08[2];
    /* 0a */ u8 mUnk_0a[4];
    /* 0e */ u8 mUnk_0e[0x28];
    /* 36 */ UserGameNameBlock mNameInfo;
} UserGameDetails;

// ghost's character, course and time.
typedef struct UserGameInfo {
    union {
        struct {
            /* 00 */ u8 mUnk_00[7];
            /* 07 */ u8 mKind;
            /* 08 */ u8 mUnk_08[2];
            /* 0a */ u8 mMemberCount;
            /* 0b */ u8 mUnk_0b[3];
            /* 0e */ UserGameDetails mGameInfoPart;
        };
        struct {
            /* 00 */ u8 mUnk_00_pad[0x18];
            /* 18 */ union {
                u32 mUnk_18;
                struct {
                    u32 mCharacterIndex : 4;
                    u32 mCupCourseIndex : 5;
                    u32 mMinute : 7;
                    u32 mSecond : 6;
                    u32 mMillisecond : 10;
                };
            };
            /* 1c */ u8 mUnk_1c[0x54];
        };
    };
} UserGameInfo;

typedef struct WMGameInfo {
    /* 00 */ u16 mMagicNumber;
    /* 02 */ u8 mVer;
    /* 03 */ u8 mPlatform;
    /* 04 */ u32 mGgid;
    /* 08 */ u16 mTgid;
    /* 0a */ u8 mUserGameInfoLength;
    /* 0b */ u8 mAttribute;
    /* 0c */ u16 mParentMaxSize;
    /* 0e */ u16 mChildMaxSize;
    /* 10 */ UserGameInfo mUserGameInfo;
} WMGameInfo;

enum {
    WIRELESS_UNIT_PHASE_DISABLED = 0,
    WIRELESS_UNIT_PHASE_ENABLED = 1,
    WIRELESS_UNIT_PHASE_POWERED_ON = 2,
    WIRELESS_UNIT_PHASE_SCAN_START_EXTRA = 3,
    WIRELESS_UNIT_PHASE_SCANNING = 5,
    WIRELESS_UNIT_PHASE_PARENT_STARTED = 7,
    WIRELESS_UNIT_PHASE_CHILD_CONNECTED = 8,
    WIRELESS_UNIT_PHASE_PARENT_WITH_MP = 9,
    WIRELESS_UNIT_PHASE_CHILD_WITH_MP = 10,
    WIRELESS_UNIT_PHASE_CHILD_WITH_DCF = 11,
};

struct WirelessMessage {
    // Command number; 0x80, 0x81 and 0x82 are indications and port messages. Bit 15 marks a ring message as free.
    /* 00 */ u16 mCommand;
    // 0 on success, otherwise an error number.
    /* 02 */ u16 mResultCode;
    /* 04 */ u16 mState;
    /* 06 */ u16 mPort;
    /* 08 */ union {
        struct {
            void *mRecvBuf;
            void *mData;
        };
        struct {
            u16 mReplyState;
            union {
                u16 mBusyRatio;
                u16 mOwnAid;
                u16 mAidBitmap;
                u16 mUnk_0a;
            };
            u16 mUnk_0c;
        };
        struct {
            u8 mUnk_08_b[2];
            u8 mMacAddress[6];
        };
    };
    /* 10 */ u16 mLength;
    /* 12 */ u16 mAid;
    union {
        /* 14 */ u8 mPeerBytes[6];
        struct {
            /* 14 */ u8 mUnk_14[2];
            /* 16 */ u16 mUnk_16;
            /* 18 */ u16 mUnk_18;
        };
    };
    /* 1a */ u16 mSeqNo;
    /* 1c */ void *mArg;
    /* 20 */ u16 mOwnIndex;
    /* 22 */ u8 mUnk_22[2];
    union {
        /* 24 */ u8 mSsid[0x12];
        struct {
            /* 24 */ u8 mUnk_24[8];
            /* 2c */ u16 mUnk_2c;
            /* 2e */ u16 mUnk_2e;
        };
    };
    /* 36 */ u16 mGameInfoLength;
    /* 38 */ WMGameInfo mGameInfo;
};

s32 WM_EndScan(WirelessMessageCallback callback);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct ScanParam ScanParam;

typedef struct Unk0207077cM {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u8 *mUnk_04;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a[6];
} Unk0207077cM;

s32 WM_StartScan(void (*a)(void *), ScanParam *b);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

s32 WM_EndParent(WirelessMessageCallback callback);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

s32 WM_StartParent(void (*a)(void *));
s32 WMi_StartParentEx(void (*a)(void *), u32 b);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

#define GAME_INFO_LENGTH_LIMIT 0x70

#define BEACON_PERIOD_MIN 10

#define BEACON_PERIOD_MAX 0x3e8

#define CHANNEL_NUMBER_LIMIT 0xe

// Parent parameters of WM_SetParentParameter.
typedef struct ParentParameter {
    /* 00 */ struct UserGameInfo *mUserGameInfo;
    /* 04 */ u16 mUserGameInfoLength;
    /* 06 */ u8 mUnk_06[2];
    /* 08 */ u32 mGgid;
    /* 0c */ u16 mTgid;
    /* 0e */ u16 mEntryFlag;
    /* 10 */ u16 mMaxEntry;
    /* 12 */ u16 mMultiBootFlag;
    /* 14 */ u16 mKsFlag;
    /* 16 */ u16 mCsFlag;
    /* 18 */ u16 mBeaconPeriod;
    /* 1a */ u8 mUnk_1a[0x18];
    /* 32 */ u16 mChannel;
    /* 34 */ u16 mParentMaxSize;
    /* 36 */ u16 mChildMaxSize;
} ParentParameter;

u32 WmCheckParentParameter(const ParentParameter *param);
s32 WM_SetParentParameter(WirelessMessageCallback callback, ParentParameter *pparaBuf);
s32 WM_End(WirelessMessageCallback callback);
s32 WM_Reset(WirelessMessageCallback callback);
s32 WM_Initialize(void *wmSysBuf, WirelessMessageCallback callback, u16 dmaNo);
s32 WM_Disable(WirelessMessageCallback callback);
s32 WM_Enable(WirelessMessageCallback callback);
s32 WM_EndMP(WirelessMessageCallback callback);

#ifdef __cplusplus
}
#endif

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk02070e48 {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a[0xc];
    /* 16 */ u16 mUnk_16;
    /* 18 */ u8 mUnk_18;
    /* 19 */ u8 mUnk_19;
    /* 1a */ u8 mUnk_1a;
    /* 1b */ u8 mUnk_1b;
} Unk02070e48;

typedef struct Unk02070e90 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ u8 mUnk_04[28];
} Unk02070e90;

typedef struct Unk0207101c {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ void *mUnk_04;
    /* 08 */ u32 mUnk_08;
    /* 0c */ u32 mUnk_0c;
    /* 10 */ u32 mUnk_10;
    /* 14 */ u8 mUnk_14[0x1c];
} Unk0207101c;

s32 WM_SetMPDataToPortEx(void (*a)(void *), void *b, void *c, s32 d, u16 e, u16 f, u16 g);
s32 SetMpParameterWithFrequency(void (*messageHandler)(void *), u16 mpFreq);
s32 SetMpParameterFromBlock(void (*messageHandler)(void *), void *parameterBlock);
s32 StartMpWithDefaultOptions(void (*messageHandler)(void *), void *recvBuf, u16 recvBufSize, u32 sendBuf,
                              u16 sendBufSize, u16 mpFreq);
s32 WM_StartMPEx(void (*callback)(void *), void *recvBuf, s32 recvBufSize, u32 sendBuf, u16 sendBufSize, u16 mpFreq,
                 u16 defaultRetryCount, s32 minPollBmpMode, s32 singlePacketMode, s32 fixFreqMode,
                 s32 ignoreFatalError);
s32 StartMpFromParameterBlock(void (*messageHandler)(void *), void *recvBuf, s32 recvBufSize, u32 sendBuf,
                              u16 sendBufSize, Unk02070e48 *parameterBlock);

#ifdef __cplusplus
}
#endif
