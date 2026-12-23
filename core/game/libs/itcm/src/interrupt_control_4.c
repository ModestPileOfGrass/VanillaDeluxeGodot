#include "interrupt_control_4.h"
#include "interrupt_control.h"

void OSi_IrqDma1(void) {
    OSi_IrqCallback(1);
}

void OSi_IrqDma0(void) {
    OSi_IrqCallback(0);
}

void OSi_IrqCallback(int index) {
    void (*b)(u32);
    u32 c;
    u32 *d;
    c = 1 << OSi_IrqCallbackInfoIndex[index];
    b = OSi_IrqCallbackInfo[index].mFunc;
    OSi_IrqCallbackInfo[index].mFunc = 0;
    if (b != 0) {
        b(OSi_IrqCallbackInfo[index].mArg);
    }
    d = (u32 *) gWordBase + 0xc00;
    d[0x3fe] |= c;
    if (OSi_IrqCallbackInfo[index].mEnable == 0) {
        OS_DisableIrqMask(c);
    }
}
