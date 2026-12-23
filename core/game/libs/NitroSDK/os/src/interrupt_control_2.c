#include "interrupt_control_2.h"
#include "registers.h"

// Writes the interrupt request flags with interrupts off and returns the previous flags.
OSIrqMask OS_ResetRequestIrqMask(OSIrqMask intr) {
    u16 savedMasterEnable;
    OSIrqMask prev;

    savedMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    prev = reg_OS_IF;
    reg_OS_IF = prev & ~intr;  // PORT: on the DS writing 1 clears a request
    reg_OS_IME;
    reg_OS_IME = savedMasterEnable;
    return prev;
}
