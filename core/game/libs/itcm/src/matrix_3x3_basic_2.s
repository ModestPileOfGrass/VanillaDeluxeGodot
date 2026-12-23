    .text
    .thumb

// Writes the 3x3 rotation matrix about z at r0: r1 = sine, r2 = cosine (0x1000 is 1.0).
    .global MTX_RotZ33_
    .type MTX_RotZ33_, @function
MTX_RotZ33_:
    // element 0: cosine
    stmia r0!, {r2}
    // r3 = 0; elements 1 and 2: sine, 0
    mov r3, #0
    stmia r0!, {r1, r3}
    // elements 3 and 4: minus the sine, cosine
    neg r1, r1
    stmia r0!, {r1, r2}
    // r1 = 1.0; elements 5 to 7: zeros
    mov r1, #1
    lsl r1, r1, #12
    str r3, [r0, #0]
    str r3, [r0, #4]
    str r3, [r0, #8]
    // element 8: 1.0
    str r1, [r0, #12]
    bx lr
    .size MTX_RotZ33_, . - MTX_RotZ33_
