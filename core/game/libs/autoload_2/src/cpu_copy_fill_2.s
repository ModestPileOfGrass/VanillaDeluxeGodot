    .text
    .arm

// Fills r2 bytes at r0 with the byte r1, with halfword and word stores only.
    .global MI_CpuFill8
    .type MI_CpuFill8, @function
MI_CpuFill8:
    // nothing to do
    cmp r2, #0
    bxeq lr
    // odd address: put the byte in the high half of its halfword
    tst r0, #1
    beq MI_CpuFill8_even
    ldrh ip, [r0, #-1]
    and ip, ip, #255
    orr r3, ip, r1, lsl #8
    strh r3, [r0, #-1]
    add r0, r0, #1
    subs r2, r2, #1
    bxeq lr
MI_CpuFill8_even:
    // under two bytes left: only a last byte
    cmp r2, #2
    bcc MI_CpuFill8_last_byte
    // r1 = the byte twice; on a halfword boundary only, store one halfword
    orr r1, r1, r1, lsl #8
    tst r0, #2
    beq MI_CpuFill8_words
    strh r1, [r0], #2
    subs r2, r2, #2
    bxeq lr
MI_CpuFill8_words:
    // r1 = the byte four times; r3 = the bytes in whole words
    orr r1, r1, r1, lsl #16
    bics r3, r2, #3
    beq MI_CpuFill8_last_half
    // r2 = the bytes after them, ip = their end
    sub r2, r2, r3
    add ip, r3, r0
MI_CpuFill8_word_loop:
    // store whole words up to ip
    str r1, [r0], #4
    cmp r0, ip
    bcc MI_CpuFill8_word_loop
MI_CpuFill8_last_half:
    // two or three bytes left: one halfword
    tst r2, #2
    strneh r1, [r0], #2
MI_CpuFill8_last_byte:
    // one byte left: replace the low half of the last halfword
    tst r2, #1
    bxeq lr
    ldrh r3, [r0]
    and r3, r3, #65280
    and r1, r1, #255
    orr r1, r1, r3
    strh r1, [r0]
    bx lr
    .size MI_CpuFill8, . - MI_CpuFill8

// Copies r2 bytes from r0 to r1, with halfword and word accesses only.
    .global MI_CpuCopy8
    .type MI_CpuCopy8, @function
MI_CpuCopy8:
    // nothing to do
    cmp r2, #0
    bxeq lr
    // odd output address: move one byte into the high half of its halfword
    tst r1, #1
    beq MI_CpuCopy8_even
    ldrh ip, [r1, #-1]
    and ip, ip, #255
    // r3 = that byte, from the high or low half of the source halfword
    tst r0, #1
    ldrneh r3, [r0, #-1]
    movne r3, r3, lsr #8
    ldreqh r3, [r0]
    // put the two bytes together and step everything by one byte
    orr r3, ip, r3, lsl #8
    strh r3, [r1, #-1]
    add r0, r0, #1
    add r1, r1, #1
    subs r2, r2, #1
    bxeq lr
MI_CpuCopy8_even:
    // do both addresses have the same parity?
    eor ip, r1, r0
    tst ip, #1
    beq MI_CpuCopy8_same_parity
    // no: r3 = the first byte, from the high half of the source halfword
    bic r0, r0, #1
    ldrh ip, [r0], #2
    mov r3, ip, lsr #8
    subs r2, r2, #2
    bcc MI_CpuCopy8_shift_last
MI_CpuCopy8_shift_loop:
    // each output halfword = the byte kept in r3 and the next low byte; keep the next high byte
    ldrh ip, [r0], #2
    orr ip, r3, ip, lsl #8
    strh ip, [r1], #2
    mov r3, ip, lsr #16
    subs r2, r2, #2
    bcs MI_CpuCopy8_shift_loop
MI_CpuCopy8_shift_last:
    // one byte left: replace the low half of the last halfword
    tst r2, #1
    bxeq lr
    ldrh ip, [r1]
    and ip, ip, #65280
    orr ip, ip, r3
    strh ip, [r1]
    bx lr
MI_CpuCopy8_same_parity:
    // same parity but two bytes apart: copy halfwords
    tst ip, #2
    beq MI_CpuCopy8_same_half
    bics r3, r2, #1
    beq MI_CpuCopy8_last_byte
    // r2 = what is left after them, ip = their end
    sub r2, r2, r3
    add ip, r3, r1
MI_CpuCopy8_half_loop:
    // copy whole halfwords up to ip
    ldrh r3, [r0], #2
    strh r3, [r1], #2
    cmp r1, ip
    bcc MI_CpuCopy8_half_loop
    b MI_CpuCopy8_last_byte
MI_CpuCopy8_same_half:
    // same word offset: under two bytes left goes to the last byte
    cmp r2, #2
    bcc MI_CpuCopy8_last_byte
    // on a halfword boundary only, copy one halfword
    tst r1, #2
    beq MI_CpuCopy8_words
    ldrh r3, [r0], #2
    strh r3, [r1], #2
    subs r2, r2, #2
    bxeq lr
MI_CpuCopy8_words:
    // r3 = the bytes in whole words, r2 = the bytes after them, ip = their end
    bics r3, r2, #3
    beq MI_CpuCopy8_last_half
    sub r2, r2, r3
    add ip, r3, r1
MI_CpuCopy8_word_loop:
    // copy whole words up to ip
    ldr r3, [r0], #4
    str r3, [r1], #4
    cmp r1, ip
    bcc MI_CpuCopy8_word_loop
MI_CpuCopy8_last_half:
    // two or three bytes left: one halfword
    tst r2, #2
    ldrneh r3, [r0], #2
    strneh r3, [r1], #2
MI_CpuCopy8_last_byte:
    // one byte left: replace the low half of the last output halfword
    tst r2, #1
    bxeq lr
    ldrh r2, [r1]
    ldrh r0, [r0]
    and r2, r2, #65280
    and r0, r0, #255
    orr r0, r2, r0
    strh r0, [r1]
    bx lr
    .size MI_CpuCopy8, . - MI_CpuCopy8
