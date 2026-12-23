#pragma once

#include "types.h"
#include "sound_command_requests.h"

extern SNDCommand *sFreeList;
extern u32 sFinishedTag;
extern u32 sCurrentTag;
extern s32 sWaitingCommandListCount;
extern s32 sWaitingCommandListQueueWrite;
extern s32 sWaitingCommandListQueue;
extern SNDCommand *sFreeListEnd;
extern SNDCommand *sReserveListEnd;
extern SNDCommand *sReserveList;
extern SNDCommand *sWaitingCommandListQueueRead[11];
extern u8 sSharedWork[640];
extern SNDCommand sCommandArray[256];
