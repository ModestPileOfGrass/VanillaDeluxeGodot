    .text
    .extern OS_UnlockCartridge
    .arm

// Jumps to OS_UnlockCartridge with r0 unchanged; that routine returns to this one's caller.
    .global OS_UnLockCartridge
    .type OS_UnLockCartridge, @function
OS_UnLockCartridge:
    // r1 = the routine's address, then go there
    ldr r1, func_02063fec_target
    bx r1
func_02063fec_target:
    // the routine jumped to
    .word OS_UnlockCartridge
    .size OS_UnLockCartridge, . - OS_UnLockCartridge
