    .text
    .arm

// Sets the bit of number r0 (64 to 127) in a pair of words.
    .global OS_ReleaseLockID
    .type OS_ReleaseLockID, @function
OS_ReleaseLockID:
    // r3 = first word: numbers 64 to 95
    ldr r3, OS_ReleaseLockID_words
    // 96 and up: second word, bit number r0 - 96; else bit number r0 - 64
    cmp r0, #96
    addpl r3, r3, #4
    subpl r0, r0, #96
    submi r0, r0, #64
    // r1 = the bit, counted from the top of the word
    mov r1, #-2147483648
    mov r1, r1, lsr r0
    // set it
    ldr r2, [r3]
    orr r2, r2, r1
    str r2, [r3]
    bx lr
OS_ReleaseLockID_words:
    .word 0x027fffb0
    .size OS_ReleaseLockID, . - OS_ReleaseLockID
