    .text
    .extern OSi_SetExContext
    .extern OSi_DisplayExContext
    .arm

// Calls OSi_SetExContext with r0 unchanged, then OSi_DisplayExContext.
    .global OSi_GetAndDisplayContext
    .type OSi_GetAndDisplayContext, @function
OSi_GetAndDisplayContext:
    // save only the return address
    stmfd sp!, {lr}
    // the two calls, the first with r0 as it came in
    bl OSi_SetExContext
    bl OSi_DisplayExContext
    // restore it and return
    ldmfd sp!, {lr}
    bx lr
    .size OSi_GetAndDisplayContext, . - OSi_GetAndDisplayContext
