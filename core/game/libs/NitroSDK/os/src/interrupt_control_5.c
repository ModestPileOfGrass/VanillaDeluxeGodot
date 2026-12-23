#include "interrupt_control_5.h"
#include "interrupt_control_4.h"

void OSi_IrqTimer0(void) {
    OSi_IrqCallback(4);
}

void OSi_IrqDma3(void) {
    OSi_IrqCallback(3);
}

void OSi_IrqDma2(void) {
    OSi_IrqCallback(2);
}
