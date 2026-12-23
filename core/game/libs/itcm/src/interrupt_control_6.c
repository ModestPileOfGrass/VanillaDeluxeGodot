#include "interrupt_control_6.h"
#include "interrupt_control_4.h"

void OSi_IrqTimer2(void) {
    OSi_IrqCallback(6);
}

void OSi_IrqTimer1(void) {
    OSi_IrqCallback(5);
}
