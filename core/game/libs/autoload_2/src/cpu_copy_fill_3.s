    .text
    .thumb

// Clears 36 bytes (9 words) at r0.
    .global MI_Zero36B
    .type MI_Zero36B, @function
MI_Zero36B:
    // three zeros
    mov r1, #0
    mov r2, #0
    mov r3, #0
    // words 0 to 2, 3 to 5 and 6 to 8
    stmia r0!, {r1, r2, r3}
    stmia r0!, {r1, r2, r3}
    stmia r0!, {r1, r2, r3}
    bx lr
    .size MI_Zero36B, . - MI_Zero36B
    .space 0x2
