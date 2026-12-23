    .text
    .arm

// Writes the 2x2 identity matrix at r0 (0x1000 is 1.0).
    .global MTX_Identity22_
    .type MTX_Identity22_, @function
MTX_Identity22_:
    // r1, r3 = 0; r2 = 1.0
    mov r1, #0
    mov r2, #4096
    mov r3, #0
    // row 0: 1, 0
    stmia r0!, {r2, r3}
    // row 1: 0, 1
    stmia r0!, {r1, r2}
    bx lr
    .size MTX_Identity22_, . - MTX_Identity22_

// Writes the 3x3 identity matrix at r0 (0x1000 is 1.0).
    .global MTX_Identity33_
    .type MTX_Identity33_, @function
MTX_Identity33_:
    // r2 = 1.0; the last element
    mov r2, #4096
    str r2, [r0, #32]
    // r3 = 0; elements 0 and 1: 1, 0
    mov r3, #0
    stmia r0!, {r2, r3}
    // r1 = 0; elements 2 and 3: 0, 0
    mov r1, #0
    stmia r0!, {r1, r3}
    // elements 4 and 5: 1, 0
    stmia r0!, {r2, r3}
    // elements 6 and 7: 0, 0
    stmia r0!, {r1, r3}
    bx lr
    .size MTX_Identity33_, . - MTX_Identity33_

// Copies the 3x3 matrix r0 into the first three rows of the 4x3 matrix r1 and clears the fourth row.
    .global MTX_Copy33To43_
    .type MTX_Copy33To43_, @function
MTX_Copy33To43_:
    // row 0
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // row 1
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // row 2
    ldmia r0!, {r2, r3, ip}
    stmia r1!, {r2, r3, ip}
    // row 3: zeros
    mov r2, #0
    str r2, [r1]
    str r2, [r1, #4]
    str r2, [r1, #8]
    bx lr
    .size MTX_Copy33To43_, . - MTX_Copy33To43_
