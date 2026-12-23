#include "interrupt_control.h"
#include "registers.h"

// Sets the bits of intr in the interrupt enable mask and returns the previous mask.
OSIrqMask OS_EnableIrqMask(OSIrqMask intr) {
    u16 savedMasterEnable;
    OSIrqMask prev;

    savedMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    prev = reg_OS_IE;
    reg_OS_IE = prev | intr;
    reg_OS_IME;
    reg_OS_IME = savedMasterEnable;
    return prev;
}

// Clears the bits of intr in the interrupt enable mask and returns the previous mask.
OSIrqMask OS_DisableIrqMask(OSIrqMask intr) {
    u16 savedMasterEnable;
    OSIrqMask prev;

    savedMasterEnable = reg_OS_IME;
    reg_OS_IME = 0;
    prev = reg_OS_IE;
    reg_OS_IE = prev & ~intr;
    reg_OS_IME;
    reg_OS_IME = savedMasterEnable;
    return prev;
}
