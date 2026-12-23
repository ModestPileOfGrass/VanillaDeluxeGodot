#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

void DC_StoreAll(void);
void InvalidateEntireDataCache(void);
void IC_InvalidateAll(void);
void DC_WaitWriteBufferEmpty(void);

void StartDmaTransferAndChannel0Dummy(u32 channelIndex, u32 source, u32 destination, u32 control);
void StartDmaTransferWithoutIrqDisable(u32 channelIndex, u32 source, u32 destination, u32 control);
void StartDmaTransferAndChannel0DummyWithoutIrqDisable(u32 channelIndex, u32 source, u32 destination, u32 control);
void WaitForResetThenReadCardAndBoot(void);
void ReadHeaderAndTwoRegionsFromCard(void);
void ReadCardBlocksToBuffer(u32 a, u8 *b, s32 c);
void OSi_CpuClear32(u32 a, void *b, u32 c);
void OSi_DoBoot(void);

#ifdef __cplusplus
}
#endif
