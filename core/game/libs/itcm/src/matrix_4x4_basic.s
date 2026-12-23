    .text
    .arm

// Writes the 4x4 identity matrix at r0 (0x1000 is 1.0).
    .global MTX_Identity44_
    .type MTX_Identity44_, @function
MTX_Identity44_:
    // r2 = 1.0, r3 = 0; elements 0 and 1: 1, 0
    mov r2, #4096
    mov r3, #0
    stmia r0!, {r2, r3}
    // r1 = 0; elements 2 and 3: 0, 0
    mov r1, #0
    stmia r0!, {r1, r3}
    // elements 4 to 6: 0, 1, 0
    stmia r0!, {r1, r2, r3}
    // elements 7 and 8: 0, 0
    stmia r0!, {r1, r3}
    // elements 9 to 11: 0, 1, 0
    stmia r0!, {r1, r2, r3}
    // elements 12 and 13: 0, 0
    stmia r0!, {r1, r3}
    // elements 14 and 15: 0, 1
    stmia r0!, {r1, r2}
    bx lr
    .size MTX_Identity44_, . - MTX_Identity44_

// Copies the first three columns of the 4x4 matrix r0 into the 4x3 matrix r1.
    .global MTX_Copy44To43_
    .type MTX_Copy44To43_, @function
MTX_Copy44To43_:
    // row 0, stepping over the fourth column
    ldmia r0!, {r2, r3, ip}
    add r0, r0, #4
    stmia r1!, {r2, r3, ip}
    // row 1
    ldmia r0!, {r2, r3, ip}
    add r0, r0, #4
    stmia r1!, {r2, r3, ip}
    // row 2
    ldmia r0!, {r2, r3, ip}
    add r0, r0, #4
    stmia r1!, {r2, r3, ip}
    // row 3
    ldmia r0!, {r2, r3, ip}
    add r0, r0, #4
    stmia r1!, {r2, r3, ip}
    bx lr
    .size MTX_Copy44To43_, . - MTX_Copy44To43_
