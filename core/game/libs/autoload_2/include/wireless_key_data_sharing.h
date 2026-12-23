#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

// Most data bytes of all stations in one data sharing set (WMDataSet.mData).
#define DATA_SET_BYTES_LIMIT 0x1fc

// One data set: the stations still expected and the stations whose data has arrived, then the data of every station.
typedef struct WMDataSet {
    // Stations whose data is still expected while the set fills; the stations of the share once it is finished.
    /* 00 */ u16 mAidBitmap;
    // Bit n is set when the data of station n has arrived in this set.
    /* 02 */ u16 mArrivedMembers;
    /* 04 */ u8 mData[DATA_SET_BYTES_LIMIT];
} WMDataSet;

typedef struct WMDataSharingInfo {
    /* 000 */ WMDataSet mDs[4];
    /* 800 */ u16 mSeqNum[4];
    /* 808 */ u16 mWriteIndex;
    /* 80a */ u16 mSendIndex;
    /* 80c */ u16 mReadIndex;
    // Stations taking part, bit n for station n; 0 when no sharing is running.
    /* 80e */ u16 mMemberMask;
    // Bytes of data per station.
    /* 810 */ u16 mMemberDataSize;
    /* 812 */ u16 mStationNumber;
    /* 814 */ u16 mDataSetLength;
    // Port the sharing uses.
    /* 816 */ u16 mPort;
    /* 818 */ u16 mDoubleMode;
    /* 81a */ u16 mCurrentSeqNum;
    /* 81c */ u16 mStatus;
    /* 81e */ u16 mReserved;
} WMDataSharingInfo;

u8 *WmGetSharedDataAddress(WMDataSharingInfo *dsInfo, u32 aidBitmap, u8 *receiveBuf, u32 aid);
u8 *WM_GetSharedDataAddress(WMDataSharingInfo *dsInfo, WMDataSet *receiveData, u32 aid);

#ifdef __cplusplus
}
#endif

typedef struct WMDataSharingInfo WMDataSharingInfo;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct PortSendCallbackMessage {
    /* 00 */ u8 mUnk_00[2];
    /* 02 */ u16 mResultCode;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u8 mUnk_06[4];
    /* 0a */ u16 mUnk_0a;
    /* 0c */ void *mUnk_0c;
    /* 10 */ u16 mUnk_10;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mUnk_14[6];
    /* 1a */ u16 mSeqNo;
    /* 1c */ WMDataSharingInfo *mUnk_1c;
    /* 20 */ WMDataSharingInfo *mDataSharingInfo;
} PortSendCallbackMessage;

s32 WM_EndKeySharing(WMDataSharingInfo *buf);
s32 WM_StartDataSharing(WMDataSharingInfo *dsInfo, u16 port, u32 aidBitmap, u32 dataLength, s32 doubleMode);
s32 WM_EndDataSharing(WMDataSharingInfo *dsInfo);
s32 WM_StepDataSharing(WMDataSharingInfo *dsInfo, void *sendData, void *receiveData);
void WmDataSharingSetDataCallback(PortSendCallbackMessage *a);
void WmDataSharingReceiveCallback_Parent(PortSendCallbackMessage *portMessage);
void WmDataSharingReceiveCallback_Child(PortSendCallbackMessage *a);
void WmDataSharingReceiveData(WMDataSharingInfo *dsInfo, u32 aid, void *data);
void WmDataSharingSendDataSet(WMDataSharingInfo *dsInfo, s32 delayed);

#ifdef __cplusplus
}
#endif
