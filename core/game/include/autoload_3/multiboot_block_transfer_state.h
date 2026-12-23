#pragma once

#include "types.h"

extern u32 gBlockTransferSetupFlag;

typedef struct Unk02072498 Unk02072498;
typedef struct WBTBlockInfoList WBTBlockInfoList;

extern u8 gRequestId;
extern s16 gReceiveChunkSize;
extern s16 gSendChunkSize;
extern WBTBlockInfoList *gBlockListHead;
extern Unk02072498 gBlockTransfer;
