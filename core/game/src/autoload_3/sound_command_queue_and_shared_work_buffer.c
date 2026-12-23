#include "autoload_3/sound_command_queue_and_shared_work_buffer.h"

u32 sFinishedTag;
u32 sCurrentTag;
SNDCommand *sFreeListEnd;
SNDCommand *sReserveList;
SNDCommand *sFreeList;
SNDCommand *sReserveListEnd;
s32 sWaitingCommandListQueue;
s32 sWaitingCommandListQueueWrite;
s32 sWaitingCommandListCount;
SNDCommand *sWaitingCommandListQueueRead[11];
u8 sSharedWork[640];
SNDCommand sCommandArray[256];
