#include "dma_copy_fill_wait_5.h"
#include "interrupt_control.h"
#include "interrupt_control_2.h"
#include "interrupt_control_4.h"
#include "arm_fifo_messaging.h"
#include "registers.h"

void OS_SetIrqFunction(u32 intrBit, void (*function)(u32)) {
    s32 i;
    OSIrqCallbackInfo *p;

    for (i = 0; i < 22; i++, intrBit >>= 1) {
        if ((intrBit & 1) != 0) {
            p = 0;
            if (i >= 8 && i <= 11) {
                p = &OSi_IrqCallbackInfo[i - 8];
            } else if (i >= 3 && i <= 6) {
                p = &OSi_IrqCallbackInfo[i + 1];
            } else {
                ((void (**)(u32)) gWordBase)[i] = function;
            }
            if (p != 0) {
                p->mFunc = function;
                p->mArg = 0;
                p->mEnable = 1;
            }
        }
    }
}
