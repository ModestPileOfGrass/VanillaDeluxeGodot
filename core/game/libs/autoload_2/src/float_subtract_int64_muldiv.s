    .text
    .extern _s32_div_f
    .extern _u32_div_f
    .arm

// Unsigned 64-bit divide r1:r0 / r3:r2 (low word first), result in r1:r0. Three entry points: the first instruction
//   gives the quotient, the second stmfd (r4 = 1) the unsigned remainder, the third stmfd (r4 = dividend high | 1) the
//   signed remainder (sign of the dividend). A zero divisor returns the dividend. Both high words zero: a 32-bit divide
//   by _u32_div_f; otherwise the 64-bit loop of _ll_sdiv.
    .global _ll_udiv
    .type _ll_udiv, @function
_ll_udiv:
    // entry 1, quotient: r4 = 0 (bit 0: 0 = quotient, 1 = remainder; bit 31: negate the result)
    stmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    mov r4, #0
    b _ll_udiv_test_divisor
    // entry 2, unsigned remainder: r4 = 1
    stmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    mov r4, #1
_ll_udiv_test_divisor:
    // divisor 0: return the dividend unchanged
    orrs r5, r3, r2
    bne _ll_udiv_divisor_nonzero
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
_ll_udiv_divisor_nonzero:
    // a high word set: the 64-bit loop of _ll_sdiv (both values taken as positive)
    orrs r5, r1, r3
    bne _ll_sdiv_unsigned_divide
    // both fit in 32 bits: r0 / r2 by _u32_div_f (r0 quotient, r1 remainder), past its zero test
    mov r1, r2
    bl _u32_div_f+0x8
    // remainder wanted: return r1
    cmp r4, #0
    movne r0, r1
    // the high word of the result is 0
    mov r1, #0
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
    // entry 3, signed remainder: r4 = the dividend's sign in bit 31, bit 0 set (remainder)
    stmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    mov r4, r1
    orr r4, r4, #1
    b _ll_sdiv_test_divisor
    .size _ll_udiv, . - _ll_udiv

// Signed 64-bit divide r1:r0 / r3:r2 (low word first), quotient in r1:r0; also the shared body of the _ll_udiv
//   entries. r4 holds the mode: bit 0 set returns the remainder, bit 31 set negates the result. A zero divisor returns
//   the dividend; when both fit in signed 32 bits _s32_div_f does it; otherwise both are made positive and a 64-bit
//   shift-and-subtract loop runs (non-restoring: after a negative partial remainder the next step adds the divisor
//   instead).
    .global _ll_sdiv
    .type _ll_sdiv, @function
_ll_sdiv:
    stmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    // r4 = the sign of the quotient (dividend high ^ divisor high) in bit 31, bit 0 cleared (quotient)
    eor r4, r1, r3
    mov r4, r4, asr #1
    mov r4, r4, lsl #1
_ll_sdiv_test_divisor:
    // divisor 0: return the dividend unchanged
    orrs r5, r3, r2
    bne _ll_sdiv_divisor_nonzero
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
_ll_sdiv_divisor_nonzero:
    // (low >> 31) + high is 0 only when the value fits in a signed 32-bit word; test both
    mov r5, r0, lsr #31
    add r5, r5, r1
    mov r6, r2, lsr #31
    add r6, r6, r3
    orrs r6, r5, r6
    bne _ll_sdiv_make_dividend_positive
    // both fit: r0 / r2 by _s32_div_f (r0 quotient, r1 remainder)
    mov r1, r2
    bl _s32_div_f
    // remainder wanted: return r1
    ands r4, r4, #1
    movne r0, r1
    // sign-extend the 32-bit result into the high word
    mov r1, r0, asr #31
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
_ll_sdiv_make_dividend_positive:
    // negative dividend: negate r1:r0
    cmp r1, #0
    bge _ll_sdiv_make_divisor_positive
    rsbs r0, r0, #0
    rsc r1, r1, #0
_ll_sdiv_make_divisor_positive:
    // negative divisor: negate r3:r2
    cmp r3, #0
    bge _ll_sdiv_unsigned_divide
    rsbs r2, r2, #0
    rsc r3, r3, #0
_ll_sdiv_unsigned_divide:
    // dividend 0: the result is 0
    orrs r5, r1, r0
    beq _ll_sdiv_zero_dividend
    // r5 = how far the divisor is shifted up, r6 = the number of divide steps
    mov r5, #0
    mov r6, #1
    // divisor top bit already set: no shift
    cmp r3, #0
    bmi _ll_sdiv_shift_dividend
_ll_sdiv_shift_divisor_up:
    // shift r3:r2 left until bit 63 is set, one more step for each shift
    add r5, r5, #1
    adds r2, r2, r2
    adcs r3, r3, r3
    bpl _ll_sdiv_shift_divisor_up
    add r6, r6, r5
_ll_sdiv_shift_dividend:
    // dividend top bit already set: no shift
    cmp r1, #0
    blt _ll_sdiv_start_loop
_ll_sdiv_shift_dividend_up:
    // shift r1:r0 left while bit 63 is clear, one step fewer for each shift (those quotient bits are 0); keep at
    //   least one step
    cmp r6, #1
    beq _ll_sdiv_start_loop
    sub r6, r6, #1
    adds r0, r0, r0
    adcs r1, r1, r1
    bpl _ll_sdiv_shift_dividend_up
_ll_sdiv_start_loop:
    // r7 = the partial remainder's bits above r1:r0; fp:ip = the quotient, 0
    mov r7, #0
    mov ip, #0
    mov fp, #0
    b _ll_sdiv_subtract_divisor
_ll_sdiv_quotient_bit_set:
    // the partial remainder is not negative: quotient bit 1
    orr ip, ip, #1
    // last step done: finish
    subs r6, r6, #1
    beq _ll_sdiv_steps_done
    // shift the partial remainder r7:r1:r0 left one bit
    adds r0, r0, r0
    adcs r1, r1, r1
    adcs r7, r7, r7
_ll_sdiv_subtract_divisor:
    // partial remainder -= divisor; quotient fp:ip shifted left (new bit 0)
    subs r0, r0, r2
    sbcs r1, r1, r3
    sbcs r7, r7, #0
    adds ip, ip, ip
    adc fp, fp, fp
    // not negative: set the quotient bit
    cmp r7, #0
    bge _ll_sdiv_quotient_bit_set
_ll_sdiv_negative_remainder:
    // negative partial remainder (quotient bit 0); last step done: add the divisor back and finish
    subs r6, r6, #1
    beq _ll_sdiv_restore_remainder
    // shift left one bit and add the divisor instead of subtracting it
    adds r0, r0, r0
    adcs r1, r1, r1
    adc r7, r7, r7
    adds r0, r0, r2
    adcs r1, r1, r3
    adc r7, r7, #0
    // quotient fp:ip shifted left
    adds ip, ip, ip
    adc fp, fp, fp
    // not negative now: set the quotient bit; still negative: another step here
    cmp r7, #0
    bge _ll_sdiv_quotient_bit_set
    b _ll_sdiv_negative_remainder
_ll_sdiv_restore_remainder:
    // the remainder ended negative: add the divisor back
    adds r0, r0, r2
    adc r1, r1, r3
_ll_sdiv_steps_done:
    // quotient wanted: r1:r0 = fp:ip
    ands r7, r4, #1
    moveq r0, ip
    moveq r1, fp
    beq _ll_sdiv_apply_sign
    // remainder wanted: shift it back down by the divisor's shift r5; 32 or more: only the high word moves into r0
    subs r7, r5, #32
    movge r0, r1, lsr r7
    bge _ll_sdiv_zero_high_word
    // under 32: a 64-bit shift right of r1:r0 by r5
    rsb r7, r5, #32
    mov r0, r0, lsr r5
    orr r0, r0, r1, lsl r7
    mov r1, r1, lsr r5
    b _ll_sdiv_apply_sign
    // never reached (no branch comes here)
    mov r0, r1, lsr r7
    mov r1, #0
_ll_sdiv_apply_sign:
    // bit 31 of r4 set: negate the result
    cmp r4, #0
    blt _ll_sdiv_negate_result
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
_ll_sdiv_negate_result:
    // r1:r0 = -r1:r0
    rsbs r0, r0, #0
    rsc r1, r1, #0
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
_ll_sdiv_zero_dividend:
    // dividend 0: result 0
    mov r0, #0
_ll_sdiv_zero_high_word:
    // high word 0, then the sign
    mov r1, #0
    cmp r4, #0
    blt _ll_sdiv_negate_result
    ldmfd sp!, {r4, r5, r6, r7, fp, ip, lr}
    bx lr
    .size _ll_sdiv, . - _ll_sdiv
