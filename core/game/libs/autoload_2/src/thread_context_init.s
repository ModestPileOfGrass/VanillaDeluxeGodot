    .text
    .arm

// Fills the block of words at r0 from r1 and r2.
    .global ThreadInitContext
    .type ThreadInitContext, @function
ThreadInitContext:
    // r1 plus 4 goes to one word
    add r1, r1, #4
    str r1, [r0, #64]
    // r2 goes to the next word, r2 minus 0x40 to another
    str r2, [r0, #68]
    sub r2, r2, #64
    str r2, [r0, #56]
    // bit 0 of r1 picks the first word: 0x3f when set, else 0x1f
    ands r1, r1, #1
    movne r1, #63
    moveq r1, #31
    str r1, [r0]
    // the other words are zero
    mov r1, #0
    str r1, [r0, #4]
    str r1, [r0, #8]
    str r1, [r0, #12]
    str r1, [r0, #16]
    str r1, [r0, #20]
    str r1, [r0, #24]
    str r1, [r0, #28]
    str r1, [r0, #32]
    str r1, [r0, #36]
    str r1, [r0, #40]
    str r1, [r0, #44]
    str r1, [r0, #48]
    str r1, [r0, #52]
    str r1, [r0, #60]
    // done
    bx lr
    .size ThreadInitContext, . - ThreadInitContext
