    .text
    .extern _Z16HaltWithSnapshotPj
    .arm

// Builds a register snapshot on the stack (cpsr, r0-r14 with sp as it was before the call, -1 in the pc slot) and calls
// HaltWithSnapshot with it; when that returns, returns to the caller with the stack restored.
    .global HaltWithStackSnapshot
    .type HaltWithStackSnapshot, @function
HaltWithStackSnapshot:
    // push pc (the pc slot), then r0-r14
    stmfd sp!, {pc}
    stmfd sp!, {r0, r1, r2, r3, r4, r5, r6, r7, r8, r9, sl, fp, ip, sp, lr}
    // push the cpsr
    mrs r0, cpsr
    stmfd sp!, {r0}
    // r0 = the snapshot
    mov r0, sp
    // sp slot = sp before the 0x44 bytes pushed here
    add r1, sp, #68
    str r1, [sp, #56]
    // pc slot = -1
    mvn r2, #0
    str r2, [sp, #64]
    bl _Z16HaltWithSnapshotPj
    // r3 = the saved lr; drop the snapshot and return through it
    ldr r3, [sp, #60]
    add sp, sp, #68
    bx r3
    .size HaltWithStackSnapshot, . - HaltWithStackSnapshot
