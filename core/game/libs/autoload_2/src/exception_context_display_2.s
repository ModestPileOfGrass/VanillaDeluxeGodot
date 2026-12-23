    .text
    .extern OSi_UserExceptionHandler
    .extern OSi_UserExceptionHandlerArg
    .extern OSi_ExContext
    .extern OS_EnableProtectionUnit
    .extern OS_DisableProtectionUnit
    .arm

// Saves the interrupted program's registers into the exception context at OSi_ExContext, from the block
// OSi_ExceptionHandler pushed (ip = that block: r0-r3, sp, lr) and the four words at sp on entry to the handler; r0 =
// bit 0 of that sp.
    .global OSi_SetExContext
    .type OSi_SetExContext, @function
OSi_SetExContext:
    // r1 = the context; store the cpsr now and r0 (bit 0 of sp on entry to the handler)
    ldr r1, func_020662e8_context
    mrs r2, cpsr
    str r2, [r1, #116]
    str r0, [r1, #108]
    // r0-r3 from the pushed block into the context
    ldr r0, [ip]
    str r0, [r1, #4]
    ldr r0, [ip, #4]
    str r0, [r1, #8]
    ldr r0, [ip, #8]
    str r0, [r1, #12]
    ldr r0, [ip, #12]
    str r0, [r1, #16]
    // r2 = sp on entry to the handler, from the block, bit 0 cleared
    ldr r2, [ip, #16]
    bic r2, r2, #1
    // r4-r11 (still untouched) into the context
    add r0, r1, #20
    stmia r0, {r4, r5, r6, r7, r8, r9, sl, fp}
    // store the block address
    str ip, [r1, #112]
    // the four words at that sp: the first stored as it is, then the interrupted cpsr (kept in r3), r12 and pc
    ldr r0, [r2]
    str r0, [r1, #100]
    ldr r3, [r2, #4]
    str r3, [r1]
    ldr r0, [r2, #8]
    str r0, [r1, #52]
    ldr r0, [r2, #12]
    str r0, [r1, #64]
    // switch to the interrupted mode (IRQ off: |0x80, ARM state: &~0x20), keeping the cpsr now in r0
    mrs r0, cpsr
    orr r3, r3, #128
    bic r3, r3, #32
    msr cpsr_fsxc, r3
    // that mode's sp, lr and spsr into the context
    str sp, [r1, #56]
    str lr, [r1, #60]
    mrs r2, spsr
    str r2, [r1, #124]
    // back to the exception mode
    msr cpsr_fsxc, r0
    bx lr
func_020662e8_context:
    // the exception context
    .word OSi_ExContext
    .size OSi_SetExContext, . - OSi_SetExContext

// Calls the user exception callback (OSi_UserExceptionHandler) with the context OSi_ExContext and the argument
//   OSi_UserExceptionHandlerArg, in system mode with IRQ off on the current stack, with the protection unit turned on around the
//   call; returns at once when no callback is set.
    .global OSi_DisplayExContext
    .type OSi_DisplayExContext, @function
OSi_DisplayExContext:
    stmfd sp!, {lr}
    sub sp, sp, #4
    // no callback (0): return
    ldr r0, func_02066378_callback
    ldr r0, [r0]
    cmp r0, #0
    addeq sp, sp, #4
    ldmeqfd sp!, {lr}
    bxeq lr
    // switch to system mode with IRQ off (cpsr = 0x9f) and keep the same stack
    mov r0, sp
    ldr r1, func_02066378_system_mode_irq_off
    msr cpsr_fsxc, r1
    mov sp, r0
    // protection unit on
    bl OS_EnableProtectionUnit
    // callback(context, argument)
    ldr r1, func_02066378_argument
    ldr r0, func_02066378_callback
    ldr r1, [r1]
    ldr r2, [r0]
    ldr r0, func_02066378_context
    blx r2
    // protection unit off
    bl OS_DisableProtectionUnit
    add sp, sp, #4
    ldmfd sp!, {lr}
    bx lr
func_02066378_callback:
    // the user exception callback (0: none)
    .word OSi_UserExceptionHandler
func_02066378_system_mode_irq_off:
    // cpsr: system mode (0x1f), IRQ disabled (0x80)
    .word 0x0000009f
func_02066378_argument:
    // the callback's second argument
    .word OSi_UserExceptionHandlerArg
func_02066378_context:
    // the exception context, the callback's first argument
    .word OSi_ExContext
    .size OSi_DisplayExContext, . - OSi_DisplayExContext
