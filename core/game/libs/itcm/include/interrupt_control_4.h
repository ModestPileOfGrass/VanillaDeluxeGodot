#pragma once

#include "types.h"

#ifdef __cplusplus
extern "C" {
#endif

typedef struct OSIrqCallbackInfo {
    /* 00 */ void (*mFunc)(u32);
    /* 04 */ u32 mEnable;
    /* 08 */ u32 mArg;
} OSIrqCallbackInfo;

extern void (*gWordBase[0x1000])(void);  // PORT: the whole 0x4000 bytes of data TCM; code indexes past the table
extern OSIrqCallbackInfo OSi_IrqCallbackInfo[];
extern u16 OSi_IrqCallbackInfoIndex[];

void OSi_IrqCallback(int index);
void OSi_IrqDma0(void);
void OSi_IrqDma1(void);

#ifdef __cplusplus
}
#endif
