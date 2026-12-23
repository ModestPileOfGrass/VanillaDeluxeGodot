    .text
    .arm

// Finds the highest set bit of the first of two 32-bit words (the second when the first is zero): returns 0x40 + bit
// for the first word, 0x60 + bit for the second, and clears that bit; -3 when both are zero.
    .global OS_GetLockID
    .type OS_GetLockID, @function
OS_GetLockID:
    // r3 = the first word
    ldr r3, OS_GetLockID_free_masks
    ldr r1, [r3]
    // r2 = index of its highest set bit, counted from bit 31 (32: none set)
    clz r2, r1
    cmp r2, #32
    // a bit set in the first word: results from 0x40
    movne r0, #64
    bne OS_GetLockID_take_bit
    // first word zero: try the second word
    add r3, r3, #4
    ldr r1, [r3]
    clz r2, r1
    cmp r2, #32
    // both zero: return -3
    ldr r0, OS_GetLockID_no_free_id
    bxeq lr
    // a bit set in the second word: results from 0x60
    mov r0, #96
OS_GetLockID_take_bit:
    // result = base + bit index
    add r0, r0, r2
    // r1 = 0x80000000 >> index: that bit; clear it in the word
    mov r1, #-2147483648
    mov r1, r1, lsr r2
    ldr r2, [r3]
    bic r2, r2, r1
    str r2, [r3]
    bx lr
OS_GetLockID_free_masks:
    // first of the two words
    .word 0x027fffb0
OS_GetLockID_no_free_id:
    // -3: no bit set
    .word 0xfffffffd
    .size OS_GetLockID, . - OS_GetLockID
