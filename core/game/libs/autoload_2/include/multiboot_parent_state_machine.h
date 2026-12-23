#pragma once

#include "types.h"

typedef struct Unk02072498 Unk02072498;
typedef struct Unk02072498B Unk02072498B;
typedef struct Unk02072498E Unk02072498E;

#ifdef __cplusplus
extern "C" {
#endif

typedef struct WBTBlockInfoList {
    /* 00 */ u32 mUnk_00;
    /* 04 */ s32 mUnk_04;
    /* 08 */ u8 mUnk_08[32];
    /* 28 */ struct WBTBlockInfoList *mUnk_28;
    /* 2c */ u8 *mUnk_2c;
    /* 30 */ u16 mUnk_30;
    /* 32 */ u16 mUnk_32;
} WBTBlockInfoList;

void WBTi_NotifyCompletionCallback(Unk02072498 *transfer, s32 event, s32 entryIndex);
void WBTi_NotifySystemCallback(Unk02072498 *a, s32 b, s32 c, u16 d);
s32 StoreReceivedChunk(Unk02072498B *a, s32 b, void *c);
s32 WBTi_FindBitmapIndex(Unk02072498B *bitmap);
void MarkChunkReceived(Unk02072498B *a, s32 b);
s32 IsChunkReceived(Unk02072498B *a, s32 b);
void WBTi_InitBitmap(Unk02072498B *bitmap, s32 size, u32 *chunkBitmap, u8 *buffer);
u8 *WBTi_GetPacketBuffer(u32 blockIdOrPosition, s32 chunkIndex);
s32 PickSendChunkIndex(u32 a, s32 b);
s32 WriteBytesReplyPacket(u8 *a, s32 b, u8 c);
s32 WriteBytesPacket(u8 *a, s32 b, u8 c, const void *d, u8 e);
s32 WriteNoMissingChunkReplyPacket(u8 *a, s32 b, u8 c, u32 d);
s32 WriteNoMissingChunkPacket(u8 *a, s32 b, u8 c, u32 d);
s32 WriteBlockNodePacket(u8 *a, s32 b, u8 c, u32 d, u32 e, const void *f, u32 g);
s32 WriteBlockNodeRequestPacket(u8 *a, s32 b, u8 c, u32 d, u32 e);
s32 WriteBlockDataPacket(u8 *a, s32 b, u8 c, u32 d, u32 e, const void *f, u32 g);
s32 WriteBlockDataRequestPacket(u8 *a, s32 b, u8 c, u32 d, u32 e);
s32 WriteBlockCountReplyPacket(u8 *a, s32 b, u8 c, s16 d, s16 e, s16 f);
s32 WriteBlockCountRequestPacket(u8 *a, s32 b, u8 c, u32 d, u32 e);
s32 WriteEmptyPacket(u8 *a, s32 b, u8 c);
void WBT_MpChildRecvHook(u8 *a, s32 b);
u32 WBT_MpChildSendHook(u8 *a, s32 b);
void WBT_MpParentRecvHook(u8 *a, s32 b, s32 c);
u32 WBT_MpParentSendHook(u8 *buffer, s32 bufferSize);
void WBT_End(void);
void SetupBlockTransferChild(u32 messageHandler);
void SetupBlockTransferParent(s32 sendPacketSize, s32 receivePacketSize, u32 messageHandler);
s32 BuildChildPacketUnchecked(u8 *a, s32 b);
void ReceiveParentPacket(u8 *a, s32 b);
void ReceivePacketFromIndex(s32 a, u8 *b, s32 c);
s32 BuildParentPacketUnchecked(u8 *a, s32 b);
s32 CancelRequestForAids(u16 targetBitmap);
s32 TrySendBytes(u16 targetBitmap, void *bytes, s32 byteCount, u32 messageHandler);
s32 TryRequestBlockData(s32 targetBitmap, s32 blockId, void *bufferTable, s32 blockSize, void *bitmapTable,
                        u32 messageHandler);
s32 TryRequestBlockNode(s32 targetBitmap, s32 blockId, void *bufferTable, u32 messageHandler);
s32 TryRequestBlockCount(s32 targetBitmap, u32 messageHandler);
WBTBlockInfoList *WBT_UnregisterBlock(u32 blockId);
s32 WBT_RegisterBlock(WBTBlockInfoList *node, u32 blockId, void *userId, void *data, u32 size, u16 permissionBmp);
s32 WBT_NumOfRegisteredBlock(void);
s32 WBT_SetPacketSize(s32 a, s32 b);
s32 WBT_CalcPacketbitmapSize(s32 a);
s32 WBT_AidbitmapToAid(s32 mask);
u32 WBT_GetOwnAid(void);
void WBT_SetOwnAid(u32 index);
WBTBlockInfoList *FindBlockById(u32 a);
void SetBlockListHead(WBTBlockInfoList *a);
WBTBlockInfoList *GetBlockListHead(void);
s32 TrySetNextRequest(Unk02072498E *a);
Unk02072498E *GetNextRequestAddress(void);
Unk02072498 *GetBlockTransfer(void);
void SetSendChunkSize(s32 a);
void SetReceiveChunkSize(s32 a);
s16 WBT_GetOwnPacketLength(void);
s16 WBT_GetPeerPacketLength(void);
void ResetRequestId(void);
void AdvanceRequestId(void);
u32 GetRequestId(void);
s32 MBi_CommCallParentError(u32 aid, u16 errcode);
u32 IsChildAidValid(u32 a);
u32 MBi_calc_nextsendblock(u32 first, u32 second);
void MBi_calc_sendblock(u32 a);
s32 MBi_CommParentSendData(void);

#ifdef __cplusplus
}
#endif
