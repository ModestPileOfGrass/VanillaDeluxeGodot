#include "autoload_3/wireless_and_multiboot_state.h"
#include "heap_block_free_and_resize.h"
#include "parent_start_and_heap_forwarding.h"
#include "block_request_state_types.h"

u16 gPickedChannel;
u16 gIndexBitMask;
u16 gScannedParentCount;
u16 gLowestMeasuredChannelMask;
u16 gUnreadStoredMessageField;
u16 gLowestMeasuredValue;
u16 gConnectMessageValue;
u16 gScanFixedChannel;
u16 gEndScanOnMatchFlag;
u16 gTickSeededValue;
s32 gWirelessResult;
u32 gMultiBootFileArgument;
Heap *gSavedCurrentHeap;
void (*gScanMatchCallback)(void *a);
u32 gMpParameterFlag;
void *(*gChildWepKeyCallback)(void *a, void *b);
s32 gBlockSessionActive;
u32 gUnreadSetByIndicationMessage;
u32 gUnreadClearedByWirelessInit;
s32 (*gConnectMessageCallback)(Unk0204baf0 *a);
u32 gWirelessSessionActive;
void *gFakeChildWorkBuffer;
u32 gMultiBootParentActive;
u32 gStartFirstArgument;
s32 gWirelessState;
s32 gUnreadClearedByBlockSessionInit;
s32 gUnreadClearedWithSendBufferSize;
u32 gLinkLevelAvailable;
u32 gSendBufferSize;
u32 gUnreadSetByScanGameInfoMatch;
u32 gScanGameInfoCheckFlag;
s32 gFakeScanActive;
s32 gConnectionKind;
u32 gUsesBlockSession;
u32 gChannelPickSeed;
s32 gFreeMultiBootBuffersFlag;
void *gMultiBootInitBuffer;
Unk0208b7c4 *gBlockSession;
u32 (*gParentWepKeyCallback)(void *a, void *b);
u32 gReceiveBufferSize;
s32 gWirelessEnabledFlag;
void *gMultiBootSegmentBuffer;
u64 gWirelessTimeoutTicks;
