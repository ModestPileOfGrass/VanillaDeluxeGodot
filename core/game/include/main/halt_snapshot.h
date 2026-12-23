#pragma once

#include "types.h"
#include "dma_copy_fill_wait.h"
#include "main/halt_with_registers.h"

extern "C" {
void SVC_WaitByLoop(s32 a);
extern "C" OSIntrMode OS_DisableInterrupts(void);
void OS_Halt(void);
void HaltWithStackSnapshot(void);
}

void RunHaltScreenLoop(u32 *registerSnapshot);

void StoreSnapshotAndRunHaltScreen(u32 *registerSnapshot, void *unusedArgument);
void SendPxiWordWithRetry(s32 data, s32 waitArgument);
void HaltWithSnapshot(u32 *registerSnapshot);
void HaltSkippingHaltScreen(void);
