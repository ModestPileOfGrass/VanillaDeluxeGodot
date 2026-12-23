    .text
    .extern CPi_RestoreContext
    .arm

// Loads a context saved by OS_SaveContext and resumes it (does not return): passes the end of the context to
// CPi_RestoreContext, then loads the cpsr, r0-r14 (user/system bank), the supervisor sp, and jumps to the saved pc
// minus 4.
    .global OS_LoadContext
    .type OS_LoadContext, @function
OS_LoadContext:
    // pass the end of the context to CPi_RestoreContext (r0 kept)
    stmfd sp!, {r0, lr}
    add r0, r0, #72
    ldr r1, func_01ff8164_restore_cp_context
    blx r1
    ldmfd sp!, {r0, lr}
    // switch to supervisor mode with IRQ and FIQ off: mode bits = 0x13, plus 0xc0
    mrs r1, cpsr
    bic r1, r1, #31
    orr r1, r1, #211
    msr cpsr_c, r1
    // spsr = the saved cpsr; r0 = the register block after it
    ldr r1, [r0], #4
    msr spsr_fsxc, r1
    // supervisor sp = the word after r14; lr = the saved pc
    ldr sp, [r0, #64]
    ldr lr, [r0, #60]
    // r0-r14 of the user/system bank
    ldmia r0, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, sl, fp, ip, sp, lr}^
    // no-op after the banked ldm
    mov r0, r0
    // resume at the saved pc - 4 with cpsr = spsr
    subs pc, lr, #4
func_01ff8164_restore_cp_context:
    // the function called on the end of the context
    .word CPi_RestoreContext
    .size OS_LoadContext, . - OS_LoadContext
