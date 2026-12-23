#include "interrupt_control_3.h"
#include "registers.h"

// Writes the interrupt enable mask with interrupts off and returns the previous mask.
OSIrqMask OS_SetIrqMask(OSIrqMask intr) {
    u16 savedMasterEnable;
    OSIrqMask prev;

    savedMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    prev = reg_OS_IE;
    reg_OS_IE = intr;
    reg_OS_IME;
    reg_OS_IME = savedMasterEnable;
    return prev;
}
