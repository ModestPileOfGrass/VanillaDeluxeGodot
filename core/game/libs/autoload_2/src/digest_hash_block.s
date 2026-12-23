    .text
// The constants of the routine below: a mask of the even bytes and the added word of each group of 20 rounds.
DGTi_hash2_arm4_small_swap_mask:
    .word 0x00ff00ff
DGTi_hash2_arm4_small_round_word_1:
    .word 0x5a827999
DGTi_hash2_arm4_small_round_word_2:
    .word 0x6ed9eba1
DGTi_hash2_arm4_small_round_word_3:
    .word 0x8f1bbcdc
DGTi_hash2_arm4_small_round_word_4:
    .word 0xca62c1d6

    .arm

// Runs the five state words at r0 through the r2 bytes at r1, 64 at a time: 16 rounds on the byte-reversed input, then
// 64 rounds on words made from earlier ones, kept in a 32-word ring on the stack.
    .global DGTi_hash2_arm4_small
    .type DGTi_hash2_arm4_small, @function
DGTi_hash2_arm4_small:
    // load the five state words into r3, r9-r11 and ip; keep the byte count on the stack
    stmfd sp!, {r4, r5, r6, r7, r8, r9, sl, fp, ip, lr}
    ldmia r0, {r3, r9, sl, fp, ip}
    sub sp, sp, #132
    str r2, [sp, #128]
DGTi_hash2_arm4_small_block:
    // a new block: r8 = the first round word, r7 = the byte mask, r6 = the schedule, r5 = the byte counter
    ldr r8, DGTi_hash2_arm4_small_round_word_1
    ldr r7, DGTi_hash2_arm4_small_swap_mask
    mov r6, sp
    mov r5, #0
DGTi_hash2_arm4_small_load_round:
    // rounds 0-15: r2 = round word + last state word + first state word turned left by 5
    ldr r4, [r1], #4
    add r2, r8, ip
    add r2, r2, r3, ror #27
    // r4 = the next input word with its bytes reversed; store it at r6 and again 64 bytes further, step r6
    and lr, r4, r7
    and r4, r7, r4, ror #24
    orr r4, r4, lr, ror #8
    str r4, [r6, #64]
    str r4, [r6], #4
    // add the word and the choice of the second, third and fourth state words
    add r2, r2, r4
    eor r4, sl, fp
    and r4, r4, r9
    eor r4, r4, fp
    add r2, r2, r4
    // move the state words down by one; the second is turned right by 2, r2 becomes the first
    mov r9, r9, ror #2
    mov ip, fp
    mov fp, sl
    mov sl, r9
    mov r9, r3
    mov r3, r2
    // until 16 words are done; then r7 = 0, r6 = the schedule again
    add r5, r5, #4
    cmp r5, #64
    blt DGTi_hash2_arm4_small_load_round
    mov r7, #0
    mov r6, sp
DGTi_hash2_arm4_small_choice_round:
    // rounds 16-19: the next word is four earlier ones together, turned left by 1; store it twice and step r6
    ldr r2, [r6]
    ldr r5, [r6, #8]
    ldr r4, [r6, #32]
    ldr lr, [r6, #52]
    eor r2, r2, r5
    eor r4, r4, lr
    eor r2, r2, r4
    mov r2, r2, ror #31
    str r2, [r6, #64]
    str r2, [r6], #4
    // add the last state word, the round word and the first state word turned left by 5
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #27
    // add the choice of the second, third and fourth state words
    eor r4, sl, fp
    and r4, r4, r9
    eor r4, r4, fp
    add r2, r2, r4
    // move the state words down by one
    mov r9, r9, ror #2
    mov ip, fp
    mov fp, sl
    mov sl, r9
    mov r9, r3
    mov r3, r2
    add r7, r7, #4
    cmp r7, #16
    blt DGTi_hash2_arm4_small_choice_round
    // the second round word, the round counter back to 0
    ldr r8, DGTi_hash2_arm4_small_round_word_2
    mov r7, #0
DGTi_hash2_arm4_small_parity_round:
    // rounds 20-39, parity: the next word as above
    ldr r2, [r6]
    ldr r4, [r6, #8]
    ldr lr, [r6, #32]
    ldr r5, [r6, #52]
    eor r2, r2, r4
    eor lr, lr, r5
    eor r2, r2, lr
    mov r2, r2, ror #31
    str r2, [r6, #64]
    str r2, [r6], #4
    // add the last state word, the round word and the first state word turned left by 5
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #27
    // add this group's function of the second, third and fourth state words
    eor lr, r9, sl
    eor lr, lr, fp
    add r2, r2, lr
    // move the state words down by one
    mov r9, r9, ror #2
    mov ip, fp
    mov fp, sl
    mov sl, r9
    mov r9, r3
    mov r3, r2
    // count the round; go back to the start of the schedule when its end is reached
    add r7, r7, #1
    cmp r7, #12
    moveq r6, sp
    cmp r7, #20
    blt DGTi_hash2_arm4_small_parity_round
    // the third round word, the round counter back to 0
    ldr r8, DGTi_hash2_arm4_small_round_word_3
    mov r7, #0
DGTi_hash2_arm4_small_majority_round:
    // rounds 40-59, majority: the next word as above
    ldr r2, [r6]
    ldr lr, [r6, #8]
    ldr r5, [r6, #32]
    ldr r4, [r6, #52]
    eor r2, r2, lr
    eor r5, r5, r4
    eor r2, r2, r5
    mov r2, r2, ror #31
    str r2, [r6, #64]
    str r2, [r6], #4
    // add the last state word, the round word and the first state word turned left by 5
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #27
    // add this group's function of the second, third and fourth state words
    orr r5, r9, sl
    and r5, r5, fp
    and r4, r9, sl
    orr r5, r5, r4
    add r2, r2, r5
    // move the state words down by one
    mov r9, r9, ror #2
    mov ip, fp
    mov fp, sl
    mov sl, r9
    mov r9, r3
    mov r3, r2
    // count the round; go back to the start of the schedule when its end is reached
    add r7, r7, #1
    cmp r7, #8
    moveq r6, sp
    cmp r7, #20
    blt DGTi_hash2_arm4_small_majority_round
    // the fourth round word, the round counter back to 0
    ldr r8, DGTi_hash2_arm4_small_round_word_4
    mov r7, #0
DGTi_hash2_arm4_small_last_parity_round:
    // rounds 60-79, parity again: the next word as above
    ldr r2, [r6]
    ldr r5, [r6, #8]
    ldr r4, [r6, #32]
    ldr lr, [r6, #52]
    eor r2, r2, r5
    eor r4, r4, lr
    eor r2, r2, r4
    mov r2, r2, ror #31
    str r2, [r6, #64]
    str r2, [r6], #4
    // add the last state word, the round word and the first state word turned left by 5
    add r2, r2, ip
    add r2, r2, r8
    add r2, r2, r3, ror #27
    // add this group's function of the second, third and fourth state words
    eor r4, r9, sl
    eor r4, r4, fp
    add r2, r2, r4
    // move the state words down by one
    mov r9, r9, ror #2
    mov ip, fp
    mov fp, sl
    mov sl, r9
    mov r9, r3
    mov r3, r2
    // count the round; go back to the start of the schedule when its end is reached
    add r7, r7, #1
    cmp r7, #4
    moveq r6, sp
    cmp r7, #20
    blt DGTi_hash2_arm4_small_last_parity_round
    // add the five words at r0 and store the sums there
    ldmia r0, {r2, r4, r6, r7, lr}
    add r3, r3, r2
    add r9, r9, r4
    add sl, sl, r6
    add fp, fp, r7
    add ip, ip, lr
    stmia r0, {r3, r9, sl, fp, ip}
    // 64 bytes fewer; more left: the next block
    ldr lr, [sp, #128]
    subs lr, lr, #64
    str lr, [sp, #128]
    bgt DGTi_hash2_arm4_small_block
    // give back the ring and return
    add sp, sp, #132
    ldmfd sp!, {r4, r5, r6, r7, r8, r9, sl, fp, ip, pc}
    .size DGTi_hash2_arm4_small, . - DGTi_hash2_arm4_small
