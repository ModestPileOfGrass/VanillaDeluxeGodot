    .text
    .thumb

// Writes nine words at r0, three rows of three: 0x1000, 0, 0 / 0, r2, r1 / 0, -r1, r2.
    .global MTX_RotX33_
    .type MTX_RotX33_, @function
MTX_RotX33_:
    // r3 = 0x1000: the first word
    mov r3, #1
    lsl r3, r3, #12
    str r3, [r0, #0]
    // r3 = 0: the next three words
    mov r3, #0
    str r3, [r0, #4]
    str r3, [r0, #8]
    str r3, [r0, #12]
    // r2, then r1 in the middle row
    str r2, [r0, #16]
    str r1, [r0, #20]
    // zero, r1 negated and r2 in the last row
    str r3, [r0, #24]
    neg r1, r1
    str r1, [r0, #28]
    str r2, [r0, #32]
    bx lr
    .size MTX_RotX33_, . - MTX_RotX33_

// Writes nine words at r0, three rows of three: r2, 0, -r1 / 0, 0x1000, 0 / r1, 0, r2.
    .global MTX_RotY33_
    .type MTX_RotY33_, @function
MTX_RotY33_:
    // r2 in the first and last words
    str r2, [r0, #0]
    str r2, [r0, #32]
    // r3 = 0: the four zero words
    mov r3, #0
    str r3, [r0, #4]
    str r3, [r0, #12]
    str r3, [r0, #20]
    str r3, [r0, #28]
    // r2 = r1 negated, r3 = 0x1000
    neg r2, r1
    mov r3, #1
    lsl r3, r3, #12
    // store r1, its negative and 0x1000 in three of the words
    str r1, [r0, #24]
    str r2, [r0, #8]
    str r3, [r0, #16]
    bx lr
    .size MTX_RotY33_, . - MTX_RotY33_
