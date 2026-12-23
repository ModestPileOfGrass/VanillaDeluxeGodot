    .text
    .arm

// Signed 32-bit divide r0 / r1: quotient in r0, remainder (sign of the dividend) in r1. A zero divisor returns r0 unchanged and r1 = 0.
    .global _s32_div_f
    .type _s32_div_f, @function
_s32_div_f:
    // ip bit 31 = the sign of the quotient (dividend ^ divisor)
    eor ip, r0, r1
    and ip, ip, #-2147483648
    // negative dividend: make it positive, ip bit 0 = negate the remainder
    cmp r0, #0
    rsblt r0, r0, #0
    addlt ip, ip, #1
    // negative divisor: make it positive
    cmp r1, #0
    rsblt r1, r1, #0
    // divisor 0: no divide (r1 stays 0)
    beq _s32_div_f_apply_signs
    // dividend < divisor: quotient 0, remainder the dividend
    cmp r0, r1
    movcc r1, r0
    movcc r0, #0
    bcc _s32_div_f_apply_signs
    // r2 = 28: steps to skip; r3 = the dividend bits above the last 4
    mov r2, #28
    mov r3, r0, lsr #4
    // divisor <= dividend >> 16: 16 more quotient bits are needed, skip 16 fewer steps
    cmp r1, r3, lsr #12
    suble r2, r2, #16
    movle r3, r3, lsr #16
    // divisor <= what is left >> 8: skip 8 fewer steps
    cmp r1, r3, lsr #4
    suble r2, r2, #8
    movle r3, r3, lsr #8
    // divisor <= what is left >> 4: skip 4 fewer steps
    cmp r1, r3
    suble r2, r2, #4
    movle r3, r3, lsr #4
    // r3 = the starting partial remainder; r0 = the dividend bits still to bring in, moved to the top
    mov r0, r0, lsl r2
    // r1 = -divisor, so one adcs both shifts the remainder and subtracts
    rsb r1, r1, #0
    // carry = the first dividend bit to bring in
    adds r0, r0, r0
    // jump over r2 steps of 3 instructions (12 bytes each); pc reads 8 ahead, so the mov r0, r0 below is padding
    add r2, r2, r2, lsl #1
    add pc, pc, r2, lsl #2
    mov r0, r0
    // each step: r3 = (r3 << 1 | carry) - divisor (carry set: no borrow); a borrow undoes the subtract;
    // then the result bit (carry) goes into r0 and the next dividend bit comes out of it
    // step 1 of 32: quotient bit 31
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 2 of 32: quotient bit 30
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 3 of 32: quotient bit 29
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 4 of 32: quotient bit 28
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 5 of 32: quotient bit 27
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 6 of 32: quotient bit 26
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 7 of 32: quotient bit 25
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 8 of 32: quotient bit 24
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 9 of 32: quotient bit 23
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 10 of 32: quotient bit 22
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 11 of 32: quotient bit 21
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 12 of 32: quotient bit 20
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 13 of 32: quotient bit 19
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 14 of 32: quotient bit 18
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 15 of 32: quotient bit 17
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 16 of 32: quotient bit 16
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 17 of 32: quotient bit 15
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 18 of 32: quotient bit 14
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 19 of 32: quotient bit 13
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 20 of 32: quotient bit 12
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 21 of 32: quotient bit 11
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 22 of 32: quotient bit 10
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 23 of 32: quotient bit 9
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 24 of 32: quotient bit 8
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 25 of 32: quotient bit 7
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 26 of 32: quotient bit 6
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 27 of 32: quotient bit 5
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 28 of 32: quotient bit 4
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 29 of 32: quotient bit 3
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 30 of 32: quotient bit 2
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 31 of 32: quotient bit 1
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 32 of 32: quotient bit 0
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // r1 = the remainder
    mov r1, r3
_s32_div_f_apply_signs:
    // ip bit 31: negate the quotient; ip bit 0: negate the remainder
    ands r3, ip, #-2147483648
    rsbne r0, r0, #0
    ands r3, ip, #1
    rsbne r1, r1, #0
    bx lr
    .size _s32_div_f, . - _s32_div_f

// Unsigned 32-bit divide r0 / r1: quotient in r0, remainder in r1. A zero divisor returns at once (r0 unchanged, r1 = 0). _ll_udiv calls func_0207e344_divisor_nonzero, past the zero test.
    .global _u32_div_f
    .type _u32_div_f, @function
_u32_div_f:
    // divisor 0: return
    cmp r1, #0
    bxeq lr
func_0207e344_divisor_nonzero:
    // dividend < divisor: quotient 0, remainder the dividend
    cmp r0, r1
    movcc r1, r0
    movcc r0, #0
    bxcc lr
    // r2 = 28: steps to skip; r3 = the dividend bits above the last 4
    mov r2, #28
    mov r3, r0, lsr #4
    // divisor <= dividend >> 16: 16 more quotient bits are needed, skip 16 fewer steps
    cmp r1, r3, lsr #12
    suble r2, r2, #16
    movle r3, r3, lsr #16
    // divisor <= what is left >> 8: skip 8 fewer steps
    cmp r1, r3, lsr #4
    suble r2, r2, #8
    movle r3, r3, lsr #8
    // divisor <= what is left >> 4: skip 4 fewer steps
    cmp r1, r3
    suble r2, r2, #4
    movle r3, r3, lsr #4
    // r3 = the starting partial remainder; r0 = the dividend bits still to bring in, moved to the top
    mov r0, r0, lsl r2
    // r1 = -divisor, so one adcs both shifts the remainder and subtracts
    rsb r1, r1, #0
    // carry = the first dividend bit to bring in
    adds r0, r0, r0
    // jump over r2 steps of 3 instructions (12 bytes each); pc reads 8 ahead, so the mov r0, r0 below is padding
    add r2, r2, r2, lsl #1
    add pc, pc, r2, lsl #2
    mov r0, r0
    // each step: r3 = (r3 << 1 | carry) - divisor (carry set: no borrow); a borrow undoes the subtract;
    // then the result bit (carry) goes into r0 and the next dividend bit comes out of it
    // step 1 of 32: quotient bit 31
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 2 of 32: quotient bit 30
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 3 of 32: quotient bit 29
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 4 of 32: quotient bit 28
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 5 of 32: quotient bit 27
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 6 of 32: quotient bit 26
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 7 of 32: quotient bit 25
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 8 of 32: quotient bit 24
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 9 of 32: quotient bit 23
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 10 of 32: quotient bit 22
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 11 of 32: quotient bit 21
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 12 of 32: quotient bit 20
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 13 of 32: quotient bit 19
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 14 of 32: quotient bit 18
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 15 of 32: quotient bit 17
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 16 of 32: quotient bit 16
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 17 of 32: quotient bit 15
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 18 of 32: quotient bit 14
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 19 of 32: quotient bit 13
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 20 of 32: quotient bit 12
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 21 of 32: quotient bit 11
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 22 of 32: quotient bit 10
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 23 of 32: quotient bit 9
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 24 of 32: quotient bit 8
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 25 of 32: quotient bit 7
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 26 of 32: quotient bit 6
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 27 of 32: quotient bit 5
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 28 of 32: quotient bit 4
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 29 of 32: quotient bit 3
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 30 of 32: quotient bit 2
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 31 of 32: quotient bit 1
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // step 32 of 32: quotient bit 0
    adcs r3, r1, r3, lsl #1
    subcc r3, r3, r1
    adcs r0, r0, r0
    // r1 = the remainder
    mov r1, r3
    bx lr
    .size _u32_div_f, . - _u32_div_f
