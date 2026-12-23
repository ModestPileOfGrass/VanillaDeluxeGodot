    .text
    .arm

// Unsigned 32-bit integer r0 to float (round to nearest, ties to even), result in r0.
    .global _ffltu
    .type _ffltu, @function
_ffltu:
    // 0 converts to +0.0 (the same bits)
    cmp r0, #0
    bxeq lr
    // r3 = 158 = 127 + 31: the exponent of a value whose top bit is bit 31
    mov r3, #158
    // top bit already set: no shift needed
    bmi func_0207dea0_normalised
    // shift the highest set bit up to bit 31 and lower the exponent by the shift
    clz ip, r0
    movs r0, r0, lsl ip
    sub r3, r3, ip
func_0207dea0_normalised:
    // r2 = the low 8 bits, which do not fit in the 23-bit mantissa
    ands r2, r0, #255
    // drop the leading 1 (implicit in the float) and keep the next 23 bits
    add r0, r0, r0
    mov r0, r0, lsr #9
    // put the exponent in bits 23..30
    orr r0, r0, r3, lsl #23
    // no bits dropped: exact
    bxeq lr
    // dropped part below one half (bit 7 clear): round down
    tst r2, #128
    bxeq lr
    // above one half rounds up; exactly one half rounds up only when the mantissa is odd (ties to even)
    ands r1, r2, #127
    andeqs r1, r0, #1
    addne r0, r0, #1
    bx lr
    .size _ffltu, . - _ffltu

// Signed 32-bit integer r0 to float (round to nearest, ties to even), result in r0.
    .global _fflt
    .type _fflt, @function
_fflt:
    // r2 = the sign bit; work on the magnitude
    ands r2, r0, #-2147483648
    rsbmi r0, r0, #0
    // 0 converts to +0.0 (the same bits)
    cmp r0, #0
    bxeq lr
    // shift the highest set bit up to bit 31; exponent = 158 (127 + 31) - shift
    clz r3, r0
    movs r0, r0, lsl r3
    rsb r3, r3, #158
    // r1 = the low 8 bits, which do not fit in the 23-bit mantissa
    ands r1, r0, #255
    // drop the leading 1 (implicit in the float), keep the next 23 bits, add the sign
    add r0, r0, r0
    orr r0, r2, r0, lsr #9
    // put the exponent in bits 23..30
    orr r0, r0, r3, lsl #23
    // no bits dropped: exact
    bxeq lr
    // dropped part below one half (bit 7 clear): round down
    tst r1, #128
    bxeq lr
    // above one half rounds up; exactly one half rounds up only when the mantissa is odd (ties to even)
    ands r3, r1, #127
    andeqs r3, r0, #1
    addne r0, r0, #1
    bx lr
    .size _fflt, . - _fflt
