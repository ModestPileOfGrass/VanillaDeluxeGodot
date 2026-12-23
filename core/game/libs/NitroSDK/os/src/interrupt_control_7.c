#include "interrupt_control_7.h"
#include "interrupt_control_4.h"

void OSi_IrqTimer3(void) {
    OSi_IrqCallback(7);
}
