#pragma once

#include "types.h"
#include "wireless_link_control.h"
#include "thread_scheduler_2.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct Unk0207b190 {
    /* 00 */ u8 mUnk_00[6];
} Unk0207b190;

typedef struct Unk0207a674Q {
    /* 00 */ struct Unk0207a674Q *mUnk_00;
    /* 04 */ u32 mUnk_04;
    /* 08 */ void (*mUnk_08)(struct Unk0207a674Q *a);
    /* 0c */ void (*mUnk_0c)(struct Unk0207a674Q *a);
} Unk0207a674Q;

typedef struct Unk0207a674 {
    /* 00 */ OSThread mUnk_00;
    /* c0 */ Unk0207a674Q *volatile mUnk_c0;
    /* c4 */ Unk0207a674Q mUnk_c4;
} Unk0207a674;

typedef struct Unk0207c0d4 {
    /* 00 */ u8 mUnk_00[0x4c];
    /* 4c */ u16 mUnk_4c;
    /* 4e */ u16 mUnk_4e;
    /* 50 */ u8 mUnk_50[0x70];
} Unk0207c0d4;

typedef struct Unk0207af04 {
    /* 000 */ u8 mUnk_000[0x4b5];
    /* 4b5 */ u8 mUnk_4b5;
    /* 4b6 */ u8 mUnk_4b6[2];
    /* 4b8 */ u32 mUnk_4b8;
    /* 4bc */ u8 mUnk_4bc[4];
    /* 4c0 */ Unk0207c0d4 mUnk_4c0;
} Unk0207af04;

typedef struct Unk0207c1e4 {
    /* 00 */ void (*mUnk_00)(s32 a, void *b);
    /* 04 */ void *mUnk_04;
    /* 08 */ void *mUnk_08;
    /* 0c */ s32 mUnk_0c;
    /* 10 */ u16 mUnk_10;
    /* 12 */ u16 mUnk_12;
    /* 14 */ u16 mUnk_14;
    /* 16 */ u16 mUnk_16;
    /* 18 */ u16 mUnk_18;
    /* 1a */ u16 mUnk_1a;
    /* 1c */ u16 mUnk_1c;
    /* 1e */ u16 mUnk_1e;
    /* 20 */ u16 mUnk_20;
    /* 22 */ u8 mUnk_22[2];
} Unk0207c1e4;

typedef struct Unk0207b6e4 {
    /* 0000 */ u8 mUnk_0000[0x20];
    /* 0020 */ u8 mUnk_0020[0x480];
    /* 04a0 */ u8 mChildSendBuffer[0x20];
    /* 04c0 */ Unk0207c0d4 mUnk_04c0;
    /* 0580 */ Unk0207c0d4 *mUnk_0580;
    /* 0584 */ u16 mUnk_0584;
    /* 0586 */ u16 mUnk_0586;
    /* 0588 */ Unk0207b190 mUnk_0588;
    /* 058e */ u8 mUnk_058e[0x12];
    /* 05a0 */ Unk0207c1e4 mUnk_05a0;
    /* 05c4 */ u8 mUnk_05c4[0x16];
    /* 05da */ u8 mUnk_05da[2];
    /* 05dc */ void (*mScanHandler)(s32 a, void *b);
    /* 05e0 */ void (*mChildStateCallback)(s32 a, void *b);
    /* 05e4 */ u32 mGameGroupId;
    /* 05e8 */ u8 mUnk_05e8[6];
    /* 05ee */ u16 mUnk_05ee;
    /* 05f0 */ u8 mUnk_05f0[0x5908];
    /* 5ef8 */ s32 mUnk_5ef8;
    /* 5efc */ s32 mUnk_5efc;
    /* 5f00 */ s32 mUnk_5f00;
    /* 5f04 */ s32 mEndStarted;
    /* 5f08 */ u32 mUnk_5f08;
    /* 5f0c */ u16 mUnk_5f0c;
    /* 5f0e */ u16 mChildState;
    /* 5f10 */ u8 mUnk_5f10[0x10];
} Unk0207b6e4;

typedef struct Unk0207b298 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
    /* 04 */ u16 mUnk_04;
    /* 06 */ u16 mUnk_06;
    /* 08 */ u16 mUnk_08;
    /* 0a */ u8 mUnk_0a[8];
    /* 12 */ u16 mUnk_12;
    /* 14 */ u8 mUnk_14[0x28];
    /* 3c */ u32 mUnk_3c;
} Unk0207b298;

typedef struct Unk0207b1ec {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
} Unk0207b1ec;

typedef struct Unk0207b238 {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u8 mUnk_02[2];
    /* 04 */ Unk0207af04 *mUnk_04;
    /* 08 */ Unk0207c0d4 *mUnk_08;
} Unk0207b238;

typedef struct WMPortRecvCallback {
    /* 00 */ u8 mApiid[0xc];
    /* 0c */ u8 *mData;
} WMPortRecvCallback;

typedef struct Unk0207abfc {
    /* 00 */ u16 mUnk_00;
    /* 02 */ u16 mUnk_02;
} Unk0207abfc;

typedef struct MBCommParentBlockHeader {
    /* 00 */ u8 mType;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u16 mFid;
    /* 04 */ u16 mSeqno;
} MBCommParentBlockHeader;

typedef struct Unk0207c474 {
    /* 00 */ u8 mUnk_00;
    /* 01 */ u8 mUnk_01;
    /* 02 */ u8 mUnk_02;
    /* 03 */ u8 mUnk_03[17];
} Unk0207c474;

typedef struct Unk0207c414E {
    /* 00 */ u8 mUnk_00[32];
} Unk0207c414E;

typedef struct MbRequestPieceBuf {
    /* 000 */ Unk0207c414E mUnk_000[15];
    /* 1e0 */ u32 mDataBmp[15];
} MbRequestPieceBuf;

typedef struct PieceSizes {
    /* 00 */ s32 mPieceSize;
    /* 04 */ s32 mPieceCount;
    /* 08 */ s32 mBufSize;
} PieceSizes;

typedef struct CTRDGLockByProc {
    /* 00 */ u32 mUnk_00;
    /* 04 */ u32 mUnk_04;
} CTRDGLockByProc;

void MBi_TaskThread(Unk0207a674 *argument);
s32 MB_FakeGetParentBssDesc(u32 index, void *destination);
s32 MB_FakeGetParentGameInfo(u32 a, void *b);
void MBFi_CommChildSendData(void);
void MBFi_CommChildRecvData(WMPortRecvCallback *a);
void MBFi_WMCallback(s32 a, Unk0207abfc *b);
s32 MB_FakeEntryToParent(u32 a);
void MBFi_StateOutEndScan(WirelessMessage *a);
void MBFi_StateInEndScan(void);
void MB_FakeEndScan(void);
s32 RotateChannel(void);
void MBFi_CommBeaconRecvCallback(s32 a, Unk0207af04 *b, u16 c);
void MBFi_ScanUnlock(void);
void MBFi_ScanLock(Unk0207b190 *a);
void MBFi_ScanErrorCallback(u16 a, u16 b);
void MBFi_ScanCallback(s32 a, Unk0207af04 *b, u16 c);
void MBFi_StateOutStartScanParent(Unk0207b298 *a);
void MBFi_StateInStartScan(void);
void StartFakeScan(void *stateHandler, u32 gameGroupId);
void MBFi_CommChangeChildState(s32 a, void *b);
void MB_FakeSetCStateCallback(void *a);
s32 MB_FakeGetWorkSize(void);
void MBFi_EndComplete(void);
void StartFakeChildEnd(void);
void SetupFakeChild(Unk0207b6e4 *workBuffer, void *userRecord);
void MBi_WMClearCallback(void);
void ProcessMpSendToParentMessage(Unk0207b298 *a);
s32 MBi_MPSendToParent(s32 a, u16 b, void *c);
void ChildPortCallback(Unk0207b298 *a);
s32 IsSendEnabled(void);
void MBi_WMStateOutReset(WirelessMessage *a);
void MBi_WMReset(void);
void MBi_WMStateOutDisconnect(WirelessMessage *a);
void MBi_WMStateInDisconnect(void);
void MBi_WMStateOutEndMP(WirelessMessage *a);
void MBi_WMDisconnect(void);
void ChildStateOutStartMP(Unk0207b298 *a);
void MBi_ChildStartMP(Unk0207b6e4 *a, void *b);
void MBi_WMStateOutStartConnect(Unk0207b298 *a);
void MBi_WMStartConnect(Unk0207c0d4 *a);
void MBi_WMSetCallback(void *a);
void MBi_WMSetBuffer(Unk0207c1e4 *a);
u8 *MBi_SetRecvBufferFromParent(MBCommParentBlockHeader *message, u8 *buffer);
u8 MBi_SendRequestDataPiece(void *output, void *pieces);
u8 *MBi_MakeChildSendBuffer(Unk0207c474 *message, u8 *buffer);
s32 IsGetAllRequestData(s32 child);
void *MBi_ReceiveRequestDataPiece(Unk0207c474 *message, s32 child);
void *MBi_SetRecvBufferFromChild(u8 *bytes, Unk0207c474 *message, s32 child);
u8 *MBi_MakeParentSendBuffer(MBCommParentBlockHeader *message, u8 *output);
void MBi_ClearParentPieceBuffer(s32 child);
void MBi_SetParentPieceBuffer(MbRequestPieceBuf *buffer);
void MBi_SetChildMPMaxSize(s32 packetSize);
void CTRDGi_SendtoPxi(u32 a);
void CTRDGi_UnlockByProcessor(u16 lockID, CTRDGLockByProc *info);
void CTRDGi_LockByProcessor(u16 lockID, CTRDGLockByProc *info);
void CTRDGi_RestoreAccessCycle(CTRDGLockByProc *a);
void CTRDGi_ChangeLatestAccessCycle(CTRDGLockByProc *a);

#ifdef __cplusplus
}
#endif
