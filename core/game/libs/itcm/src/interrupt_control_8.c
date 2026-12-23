#include "dma_copy_fill_wait_5.h"
#include "interrupt_control_4.h"

void (*OS_GetIrqFunction(u32 a))(u32) {
    s32 i;
    u32 *p;

    p = (u32 *) gWordBase;
    for (i = 0; i < 22; i++, a >>= 1, p++) {
        if ((a & 1) != 0) {
            if (i >= 8 && i <= 11) {
                return OSi_IrqCallbackInfo[i - 8].mFunc;
            }
            if (i >= 3 && i <= 6) {
                return OSi_IrqCallbackInfo[i + 1].mFunc;
            }
            return (void (*)(u32)) *p;
        }
    }
    return 0;
}
