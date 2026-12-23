#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct MIiGXDmaParams {
    /* 00 */ vu32 mIsBusy;
    /* 04 */ u32 mDmaNo;
    /* 08 */ u8 *mSrc;
    /* 0c */ u32 mLength;
    /* 10 */ void (*mCallback)(u32 a);
    /* 14 */ u32 mArg;
    /* 18 */ u32 mFifoCond;
    /* 1c */ void (*mFifoFunc)(u32 a);
} MIiGXDmaParams;

extern MIiGXDmaParams MIi_GXDmaParams;
extern u8 gCaptureThreadStack[1024];
extern s32 sCurEffectInfo;
extern s32 sIsThreadCreated;
extern void (*FifoRecvCallbackTable[])(u32 a, u32 b, u32 c);

void PXIi_HandlerRecvFifoNotEmpty(void);
void OSi_IdleThreadProc(void);
void OS_SpinWait(u32 a);
void OSi_EnterDmaCallback(u32 dmaNo, void (*callback)(u32), u32 arg);
void OS_SetIrqFunction(u32 intrBit, void (*function)(u32));
u32 OS_RestoreInterrupts_IrqAndFiq(u32 a);
u32 OS_RestoreInterrupts(u32 a);
u32 OS_IsRunOnEmulator(void);
void OS_Halt(void);
u32 OS_GetProcMode(void);
void (*OS_GetIrqFunction(u32 a))(u32);
u32 OS_EnableInterrupts(void);
u32 OS_DisableInterrupts_IrqAndFiq(void);
u32 OS_DisableInterrupts(void);
void MIi_FIFOCallback(u32 a);
void StartDmaTransfer(u32 channelIndex, u8 *source, u32 destination, u32 control);
void MIi_DMACallback(u32 arg);

#ifdef __cplusplus
}
#endif
