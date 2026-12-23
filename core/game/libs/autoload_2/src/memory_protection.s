    .text
    .extern OSi_DebuggerHandler
    .extern OSi_GetAndDisplayContext
    .arm

// Returns the data TCM base address: the CP15 data TCM region register (c9, c1, 0) with its low 12 bits (size and
//   flags) cleared.
    .global OS_GetDTCMAddress
    .type OS_GetDTCMAddress, @function
OS_GetDTCMAddress:
    // r0 = CP15 c9, c1, 0: data TCM base and size
    mrc p15, 0, r0, c9, c1, 0
    // keep the base (bits 12..31)
    ldr r1, func_0206621c_base_mask
    and r0, r0, r1
    bx lr
func_0206621c_base_mask:
    // the base address bits of the region register
    .word 0xfffff000
    .size OS_GetDTCMAddress, . - OS_GetDTCMAddress

// Turns the protection unit on: sets bit 0 of the CP15 control register (c1, c0, 0).
    .global OS_EnableProtectionUnit
    .type OS_EnableProtectionUnit, @function
OS_EnableProtectionUnit:
    // read the control register, set bit 0 (protection unit on), write it back
    mrc p15, 0, r0, c1, c0, 0
    orr r0, r0, #1
    mcr p15, 0, r0, c1, c0, 0
    bx lr
    .size OS_EnableProtectionUnit, . - OS_EnableProtectionUnit

// Turns the protection unit off: clears bit 0 of the CP15 control register (c1, c0, 0).
    .global OS_DisableProtectionUnit
    .type OS_DisableProtectionUnit, @function
OS_DisableProtectionUnit:
    // read the control register, clear bit 0 (protection unit off), write it back
    mrc p15, 0, r0, c1, c0, 0
    bic r0, r0, #1
    mcr p15, 0, r0, c1, c0, 0
    bx lr
    .size OS_DisableProtectionUnit, . - OS_DisableProtectionUnit

// Sets protection region 1 (base, size and enable bit in r0) through CP15 c6, c1, 0.
    .global OS_SetProtectionRegion1
    .type OS_SetProtectionRegion1, @function
OS_SetProtectionRegion1:
    // CP15 c6, c1, 0: the protection region 1 register
    mcr p15, 0, r0, c6, c1, 0
    bx lr
    .size OS_SetProtectionRegion1, . - OS_SetProtectionRegion1

// Sets protection region 2 (base, size and enable bit in r0) through CP15 c6, c2, 0.
    .global OS_SetProtectionRegion2
    .type OS_SetProtectionRegion2, @function
OS_SetProtectionRegion2:
    // CP15 c6, c2, 0: the protection region 2 register
    mcr p15, 0, r0, c6, c2, 0
    bx lr
    .size OS_SetProtectionRegion2, . - OS_SetProtectionRegion2

// Exception handler (OS_InitException stores its address in a word of main RAM): calls the handler in
// OSi_DebuggerHandler first when one is set, saves r0-r3, sp and lr just below the start of main RAM and runs on that
// stack, calls OSi_GetAndDisplayContext (save the context, call the user callback) when in abort or undefined mode,
// then stops in an endless loop.
    .global OSi_ExceptionHandler
    .type OSi_ExceptionHandler, @function
OSi_ExceptionHandler:
    // a handler in OSi_DebuggerHandler: call it first (lr = the next instruction)
    ldr ip, func_02066260_first_handler
    ldr ip, [ip]
    cmp ip, #0
    movne lr, pc
    bxne ip
    // push r0-r3, sp and lr below the start of main RAM; ip = that block
    ldr ip, func_02066260_save_area_top
    stmdb ip!, {r0, r1, r2, r3, sp, lr}
    // r0 = bit 0 of sp on entry to the handler (passed on to the context save)
    and r0, sp, #1
    // run on the new block as the stack
    mov sp, ip
    // r1 = the processor mode (cpsr bits 0..4)
    mrs r1, cpsr
    and r1, r1, #31
    // 0x17: abort mode: save the context and call the user callback
    teq r1, #23
    bne func_02066260_check_undefined
    bl OSi_GetAndDisplayContext
    b func_02066260_stop
func_02066260_check_undefined:
    // 0x1b: undefined instruction mode: the same
    teq r1, #27
    bne func_02066260_stop
    bl OSi_GetAndDisplayContext
func_02066260_stop:
    // no handler in OSi_DebuggerHandler: loop here forever
    ldr ip, func_02066260_first_handler
    ldr ip, [ip]
    cmp ip, #0
func_02066260_hang_without_handler:
    beq func_02066260_hang_without_handler
func_02066260_hang_with_handler:
    // a handler: loop here forever (mov r0, r0 is a no-op)
    mov r0, r0
    b func_02066260_hang_with_handler
    // never reached: restore r0-r3, sp and lr and return
    ldmfd sp!, {r0, r1, r2, r3, ip, lr}
    mov sp, ip
    bx lr
func_02066260_first_handler:
    // the handler called before anything else (0: none)
    .word OSi_DebuggerHandler
func_02066260_save_area_top:
    // the saved registers go just below this address
    .word 0x02000000
    .size OSi_ExceptionHandler, . - OSi_ExceptionHandler
