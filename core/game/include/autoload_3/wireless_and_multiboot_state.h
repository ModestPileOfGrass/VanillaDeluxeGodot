#pragma once

#include "types.h"

class Heap;
struct Unk0204baf0;
struct Unk0208b7c4;

extern u16 gPickedChannel;
extern u16 gIndexBitMask;
extern u16 gScannedParentCount;
extern u16 gLowestMeasuredChannelMask;
extern u16 gUnreadStoredMessageField;
extern u16 gLowestMeasuredValue;
extern u16 gConnectMessageValue;
extern u16 gScanFixedChannel;
extern u16 gEndScanOnMatchFlag;
extern u16 gTickSeededValue;
extern s32 gWirelessResult;
extern u32 gMultiBootFileArgument;
extern Heap *gSavedCurrentHeap;
extern void (*gScanMatchCallback)(void *a);
extern u32 gMpParameterFlag;
extern void *(*gChildWepKeyCallback)(void *a, void *b);
extern s32 gBlockSessionActive;
extern u32 gUnreadSetByIndicationMessage;
extern u32 gUnreadClearedByWirelessInit;
extern s32 (*gConnectMessageCallback)(Unk0204baf0 *a);
extern u32 gWirelessSessionActive;
extern void *gFakeChildWorkBuffer;
extern u32 gMultiBootParentActive;
extern u32 gStartFirstArgument;
extern s32 gWirelessState;
extern s32 gUnreadClearedByBlockSessionInit;
extern s32 gUnreadClearedWithSendBufferSize;
extern u32 gLinkLevelAvailable;
extern u32 gSendBufferSize;
extern u32 gUnreadSetByScanGameInfoMatch;
extern u32 gScanGameInfoCheckFlag;
extern s32 gFakeScanActive;
extern s32 gConnectionKind;
extern u32 gUsesBlockSession;
extern u32 gChannelPickSeed;
extern s32 gFreeMultiBootBuffersFlag;
extern void *gMultiBootInitBuffer;
extern Unk0208b7c4 *gBlockSession;
extern u32 (*gParentWepKeyCallback)(void *a, void *b);
extern u32 gReceiveBufferSize;
extern s32 gWirelessEnabledFlag;
extern void *gMultiBootSegmentBuffer;
extern u64 gWirelessTimeoutTicks;
